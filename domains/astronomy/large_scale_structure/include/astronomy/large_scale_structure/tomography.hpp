// Weak cosmic shear in a flat universe. E-mode tomographic spectra in the Born
// and first-order Limber approximations, with the spin-2 prefactor retained.
// Kilbinger et al. (2017), Kitching et al. (2017). See README for limitations.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/cosmology/inference.hpp>
#include <astronomy/cosmology/structure.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/solvers/roots.hpp>

namespace astronomy::large_scale_structure {

// The true redshift distribution for one tomographic bin. A plane, or a
// histogram of dN/dz (heights, not counts), normalised here to unit integral.
class SourceBin {
 public:
  explicit SourceBin(double plane) : edges_{plane} {
    if (!(plane > 0 && std::isfinite(plane))) throw std::invalid_argument("expected a positive source redshift");
  }
  SourceBin(std::vector<double> edges, std::vector<double> density)
      : edges_(std::move(edges)), density_(std::move(density)) {
    if (density_.empty() || edges_.size() != density_.size() + 1 || !(edges_.front() >= 0))
      throw std::invalid_argument("one source density per nonnegative redshift interval");
    double total = 0;
    for (std::size_t i = 0; i < density_.size(); ++i) {
      const double width = edges_[i + 1] - edges_[i];
      if (!(width > 0 && density_[i] >= 0)) throw std::invalid_argument("invalid source histogram");
      total += width * density_[i];
    }
    if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("expected positive finite source normalization");
    for (double& y : density_) y /= total;
  }
  const std::vector<double>& edges() const { return edges_; }
  bool is_plane() const { return density_.empty(); }
  double density(double z) const {
    if (is_plane()) throw std::domain_error("a point source plane has no density per unit redshift");
    if (!std::isfinite(z)) throw std::invalid_argument("nonfinite source redshift");
    if (z < edges_.front() || z >= edges_.back()) return 0;
    return density_[std::upper_bound(edges_.begin(), edges_.end(), z) - edges_.begin() - 1];
  }

  // g(z) = ∫_z^∞ n(z_s) [1 − χ(z)/χ(z_s)] dz_s. Only sources behind the lens contribute.
  double efficiency(const cosmology::Distances& d, double z) const {
    if (!(z >= 0 && std::isfinite(z)) || d.space().omega_curvature() != 0)
      throw std::invalid_argument("source efficiency requires a flat cosmology and a nonnegative lens redshift");
    if (z == 0) return 1;
    if (z >= edges_.back()) return 0;
    const double chi = d.comoving(z);
    const auto ratio = [&](double source) { return 1 - chi / d.comoving(source); };
    if (density_.empty()) return ratio(edges_.back());
    double result = 0;
    for (std::size_t i = 0; i < density_.size(); ++i) {
      const double lo = std::max(z, edges_[i]), hi = edges_[i + 1];
      if (lo >= hi || density_[i] == 0) continue;
      const auto integral = calx::quadrature::integrate(ratio, lo, hi, 1e-12 * (hi - lo), 1e-9);
      if (!integral.converged) throw std::runtime_error("source efficiency quadrature did not converge");
      result += density_[i] * integral.value;
    }
    return result;
  }

 private:
  std::vector<double> edges_, density_;
};

// Log-linear interpolation of positive spectra in log(1+z), for example from
// cosmology::linear_power(...).matter. No extrapolation beyond the common k band.
class MatterHistory {
 public:
  MatterHistory(std::vector<double> redshifts, std::vector<cosmology::MatterPower> power)
      : redshifts_(std::move(redshifts)), power_(std::move(power)) {
    if (redshifts_.size() < 2 || redshifts_.size() != power_.size()) throw std::invalid_argument("expected at least two matched power spectra");
    for (std::size_t i = 0; i < power_.size(); ++i) {
      if (!(std::isfinite(redshifts_[i]) && redshifts_[i] >= 0 && (i == 0 || redshifts_[i] > redshifts_[i - 1])))
        throw std::invalid_argument("expected increasing nonnegative redshifts");
      first_ = std::max(first_, power_[i].first());
      last_ = std::min(last_, power_[i].last());
    }
    if (!(last_ > first_ && first_ > 0 && std::isfinite(last_))) throw std::invalid_argument("no common matter power band");
  }
  double first() const { return first_; }
  double last() const { return last_; }
  double operator()(double k, double z) const {
    if (!(k >= first_ && k <= last_ && z >= redshifts_.front() && z <= redshifts_.back()))
      throw std::out_of_range("matter history queried outside the sampled domain");
    const auto high = std::lower_bound(redshifts_.begin() + 1, redshifts_.end(), z);
    const std::size_t i = static_cast<std::size_t>(high - redshifts_.begin());
    const double a = std::log1p(redshifts_[i - 1]);
    const double t = (std::log1p(z) - a) / (std::log1p(*high) - a);
    return std::exp(std::lerp(std::log(power_[i - 1](k)), std::log(power_[i](k)), t));
  }

 private:
  std::vector<double> redshifts_;
  std::vector<cosmology::MatterPower> power_;
  double first_ = 0, last_ = std::numeric_limits<double>::infinity();
};

class ShearTomography {
 public:
  // Cache radial nodes and all efficiencies once. Split at each source edge or
  // plane and subdivide so no panel in lens redshift exceeds max_step.
  ShearTomography(const cosmology::Contents& c, std::vector<SourceBin> sources, double max_step = 0.05)
      : sources_(std::move(sources)), distances_(c, last_source(sources_)) {
    if (distances_.space().omega_curvature() != 0 || !(max_step > 0 && std::isfinite(max_step)))
      throw std::invalid_argument("ShearTomography requires flat geometry and a positive radial step");
    const double omega = cosmology::matter_density_parameter(c) / (c.h * c.h);
    const double hubble_length = distances_.along(0);  // c/H₀, Mpc
    amplitude_ = 1.5 * omega / (hubble_length * hubble_length);
    std::vector<double> edges{0};
    for (const auto& bin : sources_) edges.insert(edges.end(), bin.edges().begin(), bin.edges().end());
    std::sort(edges.begin(), edges.end());
    edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
    for (std::size_t i = 1; i < edges.size(); ++i) {
      const double pieces = std::max(1., std::ceil((edges[i] - edges[i - 1]) / max_step));
      if (pieces > panels_.max_size()) throw std::length_error("too many radial panels");
      const auto count = static_cast<std::size_t>(pieces);
      double a = edges[i - 1];
      for (std::size_t j = 1; j <= count; ++j) {
        const double b = std::lerp(edges[i - 1], edges[i], j / pieces);
        panels_.push_back({a, b, nodes(a, b)});
        a = b;
      }
    }
  }

  double efficiency(std::size_t bin, double z) const { return sources_.at(bin).efficiency(distances_, z); }
  double kernel(std::size_t bin, double z) const {  // W_i(χ) in 1/Mpc
    const double g = efficiency(bin, z);
    return g == 0 ? 0 : amplitude_ * (1 + z) * distances_.comoving(z) * g;
  }

  // C_ℓ^ij = (ℓ+2)! / [(ℓ−2)! ν⁴] ∫ dχ W_i W_j P(ν/χ,z) / χ², ν = ℓ + 1/2.
  // Optional wavenumber limits in 1/Mpc truncate the integral at the corresponding
  // distances. Reintegrate the clipped boundary panels instead of dropping nodes.
  template <class Power>
  calx::linalg::Matrix spectrum(int ell, const Power& power, double k_min = 0,
                                double k_max = std::numeric_limits<double>::infinity()) const {
    const double l = ell, spin = std::sqrt((l - 1) * l * (l + 1) * (l + 2)) / std::pow(l + 0.5, 2);
    return project(ell, power, [=](std::size_t, double, double, double lens, double) { return spin * lens; }, k_min, k_max);
  }

  // A response receives (bin, z, k, W/χ, n(z)/(χ dχ/dz)). The last argument
  // is zero for a source plane, usable only for pure lensing.
  template <class Power, class Response>
  calx::linalg::Matrix project(int ell, const Power& power, const Response& response, double k_min, double k_max) const {
    if (!(ell >= 2 && k_min >= 0 && k_max > k_min)) throw std::invalid_argument("expected ell >= 2 and a positive-width k band");
    const double nu = ell + 0.5;
    const double lo = redshift(nu / k_max), hi = k_min == 0 ? panels_.back().upper : redshift(nu / k_min);
    const auto n = sources_.size();
    calx::linalg::Matrix result(n);
    std::vector<double> kernel(n);
    const auto accumulate = [&](const std::vector<Node>& grid) {
      for (const auto& node : grid) {
        const double p = power(nu / node.chi, node.z);
        if (!(p >= 0 && std::isfinite(p))) throw std::domain_error("expected finite nonnegative matter power");
        const double weight = p * node.weight;
        for (std::size_t i = 0; i < n; ++i) {
          kernel[i] = response(i, node.z, nu / node.chi, node.lens[i], node.density[i]);
          if (!std::isfinite(kernel[i])) throw std::domain_error("nonfinite projection kernel");
        }
        for (std::size_t i = 0; i < n; ++i)
          for (std::size_t j = 0; j <= i; ++j) result(i, j) += weight * kernel[i] * kernel[j];
      }
    };
    for (const auto& panel : panels_) {
      const double a = std::max(panel.lower, lo), b = std::min(panel.upper, hi);
      if (a >= b) continue;
      if (a == panel.lower && b == panel.upper) accumulate(panel.grid);
      else accumulate(nodes(a, b));
    }
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < i; ++j) result(j, i) = result(i, j);
    return result;
  }

 private:
  struct Node { double z, chi, weight; std::vector<double> lens, density; };
  struct Panel { double lower, upper; std::vector<Node> grid; };
  std::vector<SourceBin> sources_;
  cosmology::Distances distances_;
  double amplitude_ = 0;
  std::vector<Panel> panels_;

  static double last_source(const std::vector<SourceBin>& bins) {
    if (bins.empty()) throw std::invalid_argument("at least one source bin required");
    double last = 0;
    for (const auto& bin : bins) last = std::max(last, bin.edges().back());
    return last;
  }

  double redshift(double chi) const {
    const double top = panels_.back().upper;
    if (chi >= distances_.comoving(top)) return top;
    if (chi == 0) return 0;
    const auto root = calx::solvers::brent([&](double z) { return distances_.comoving(z) - chi; }, 0, top);
    if (!root.converged) throw std::runtime_error("failed to map wave number to distance");
    return root.x;
  }

  std::vector<Node> nodes(double a, double b) const {
    static const auto rule = calx::quadrature::gauss_legendre(8);
    std::vector<Node> grid;
    for (std::size_t j = 0; j < rule.x.size(); ++j) {
      // If n(0) is nonzero, g(z) has a z log z term. Resolve the first
      // panel with z = b t² so its derivative at the observer stays finite.
      const double t = (1 + rule.x[j]) / 2;
      const double z = a == 0 ? b * t * t : a + (b - a) * t;
      const double dz = a == 0 ? b * t : (b - a) / 2;
      const double w = amplitude_ * (1 + z);
      const double radial = distances_.along(z);
      Node node{z, distances_.comoving(z), dz * rule.w[j] * radial, {}, {}};
      for (const auto& bin : sources_) {
        node.lens.push_back(w * bin.efficiency(distances_, z));
        node.density.push_back(bin.is_plane() ? 0. : bin.density(z) / (radial * node.chi));
      }
      grid.push_back(std::move(node));
    }
    return grid;
  }
};

}  // namespace astronomy::large_scale_structure
