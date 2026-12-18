// Multimode harmonic absorption with Duschinsky rotation, hot bands and an
// optional linear transition dipole. See vibronic.md for the normalization.
#pragma once

#include <molecular_science/spectra/duschinsky.hpp>
#include <calx/linalg/cholesky.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::spectra {

namespace vibronic_detail {
namespace si = physis::units::si;
inline constexpr double kelvin = 100 * si::speed_of_light * si::planck / si::boltzmann;
inline constexpr double hartree_cm = geometry::hartree_kj_mol * 1000 /
    (si::avogadro * si::planck * 100 * si::speed_of_light);
} // namespace vibronic_detail

using Dipole = std::array<double, 3>;

struct TransitionDipole {
  Dipole value;  // at the initial equilibrium, in e bohr
  std::vector<Dipole> derivatives{};  // per dimensionless initial oscillator coordinate
};

struct VibronicOptions {
  unsigned initial_quanta = 0, final_quanta = 6;  // total occupations, summed over all modes
  double temperature = 0.;                       // K, zero selects the initial vacuum
  std::size_t pair_limit = 250'000;
};

struct VibrationalState {
  std::vector<unsigned> quanta;
  double excitation_cm;
};

struct VibronicLine {
  double wavenumber_cm;          // signed final minus initial energy
  double overlap;                // signed Franck-Condon amplitude
  double franck_condon;          // squared overlap
  Dipole transition;             // vibronic transition dipole in e bohr
  double oscillator_strength;    // population weighted, zero for nonpositive energy
};

struct VibronicSpectrum {
  std::vector<VibrationalState> initial, final;
  std::vector<double> population;
  std::vector<VibronicLine> lines; // initial state major, final state minor
  double initial_population = 0.; // retained thermal mass
  double captured_probability = 0.; // includes nonpositive transition energies
  double captured_dipole_square = 0., exact_dipole_square = 0.; // thermal sum rules

  const VibronicLine& at(std::size_t i, std::size_t j) const {
    if (i >= initial.size() || j >= final.size()) throw std::out_of_range("vibronic state index");
    return lines.at(i * final.size() + j);
  }

  const VibronicLine& transition(std::span<const unsigned> from, std::span<const unsigned> to) const {
    const auto index = [](const auto& states, auto key) {
      for (std::size_t i = 0; i < states.size(); ++i) {
        const auto& a = states[i].quanta;
        if (std::equal(a.begin(), a.end(), key.begin(), key.end())) return i;
      }
      throw std::out_of_range("occupation outside the calculated vibronic basis");
    };
    return at(index(initial, from), index(final, to));
  }

  double total_oscillator_strength() const {
    long double sum = 0.;
    for (const auto& line : lines) sum += line.oscillator_strength;
    return double(sum);
  }

  // Unit-area Gaussian per positive absorption line. The output integrates
  // to the retained oscillator strength in an infinite spectral window.
  std::vector<double> gaussian(std::span<const double> wavenumbers, double sigma_cm) const {
    if (!(sigma_cm > 0. && std::isfinite(sigma_cm))) throw std::invalid_argument("invalid spectral width");
    std::vector<double> profile;
    profile.reserve(wavenumbers.size());
    for (double x : wavenumbers) {
      if (!std::isfinite(x)) throw std::invalid_argument("nonfinite wavenumber");
      long double sum = 0.;
      for (const auto& line : lines) {
        if (line.oscillator_strength == 0.) continue;
        const auto z = (x - line.wavenumber_cm) / sigma_cm;
        sum += line.oscillator_strength * std::exp(-.5 * z * z);
      }
      const double value = double(sum / std::sqrt(2 * std::numbers::pi) / sigma_cm);
      if (!std::isfinite(value)) throw std::range_error("unresolved spectral width");
      profile.push_back(value);
    }
    return profile;
  }
};

namespace vibronic_detail {
inline long double squared(const Dipole& dipole) {
  long double sum = 0.;
  for (double x : dipole) {
    if (!std::isfinite(x)) throw std::invalid_argument("nonfinite transition dipole");
    sum += static_cast<long double>(x) * x;
  }
  return sum;
}

inline std::size_t basis_size(std::size_t modes, unsigned cap, std::size_t limit) {
  if (cap > 256 || !limit || limit > 1'000'000)
    throw std::invalid_argument("vibronic budget outside supported range");
  std::size_t size = 1;
  for (unsigned k = 1; k <= cap; ++k) {
    size = size * (modes + k) / k;
    if (size > limit || size * modes > 2'000'000)
      throw std::length_error("vibrational basis exceeds the occupation budget");
  }
  return size;
}

// Increasing total occupation guarantees all single decrements exist
// before the current state. Cache their indices once for the entire band.
struct Basis {
  std::vector<VibrationalState> states;
  std::vector<std::size_t> lower;
  Basis(const std::vector<double>& frequencies, unsigned cap, std::size_t count) {
    const auto n = frequencies.size();
    states.reserve(count);
    lower.resize(count * n);
    std::map<std::vector<unsigned>, std::size_t> index;
    std::vector<unsigned> a(n);
    auto generate = [&](auto&& self, std::size_t start, unsigned left) -> void {
      if (left) {
        for (std::size_t j = start; j < n; ++j) {
          ++a[j];
          self(self, j, left - 1);
          --a[j];
        }
        return;
      }
      double energy = 0.;
      const auto i = states.size();
      for (std::size_t j = 0; j < n; ++j) {
        if (a[j] == 0) continue;
        energy += a[j] * frequencies[j];
        --a[j];
        lower[i * n + j] = index.at(a);
        ++a[j];
      }
      if (!std::isfinite(energy)) throw std::range_error("vibrational energy overflow");
      index.emplace(a, i);
      states.push_back({a, energy});
    };
    for (unsigned k = 0; k <= cap; ++k) generate(generate, 0, k);
  }
};

// Hermite functions in oscillator coordinates, omitting the common pi^(-1/4).
// Splitting the Gaussian delays underflow when high polynomials restore part
// of a small tail. The normalized functions stay bounded during quadrature.
inline void hermite_functions(long double x, std::vector<long double>& values) {
  const auto scale = std::exp(-.25L * x * x);
  values[0] = scale;
  if (values.size() > 1) values[1] = std::numbers::sqrt2_v<long double> * x * scale;
  for (std::size_t i = 2; i < values.size(); ++i) {
    const auto inv = 1.L / i;
    values[i] = std::sqrt(2 * inv) * x * values[i - 1] - std::sqrt(1 - inv) * values[i - 2];
  }
  for (auto& value : values) value *= scale;
}

// One-mode overlaps with y = a*x+d. For unequal frequencies raising the
// two occupations against each other can amplify roundoff exponentially.
// Integrate their product in the common Gaussian coordinate. Each node
// contributes a rank-one matrix of bounded oscillator functions.
inline void single_mode_overlaps(std::vector<long double>& overlap, std::size_t ni, std::size_t nf,
                                 long double a, long double d) {
  const auto order = (ni + nf) / 2;  // largest polynomial degree is ni + nf - 2
  calx::linalg::Matrix jacobi(order);
  for (std::size_t k = 1; k < order; ++k) jacobi(k, k - 1) = std::sqrt(.5 * k);
  const auto roots = calx::linalg::symmetric_eigen(jacobi).values;
  const auto norm = std::hypot(1.L, a);
  const auto c = 1 / norm, s = a / norm;
  const auto factor = std::sqrt(2 * c * std::abs(s));
  std::vector<long double> h(order + 1), left(ni), right(nf);
  for (std::size_t k = 0; k < (order + 1) / 2; ++k) {
    const bool middle = 2 * k + 1 == order;
    long double z = middle ? 0.L : roots[k];
    // Refine the polynomial root once. Evaluate the Christoffel weight
    // times exp(z^2) directly instead of rescaling tiny eigenvector entries.
    hermite_functions(z, h);
    z -= h[order] / (std::sqrt(2.L * order) * h[order - 1]);
    hermite_functions(z, h);
    const auto weight = factor / (order * h[order - 1] * h[order - 1]);
    for (int side = 0; side < (middle ? 1 : 2); ++side) {
      const auto t = std::numbers::sqrt2_v<long double> * (side ? -z : z);
      hermite_functions(c * (t - s * d), left);
      hermite_functions(s * t + c * c * d, right);
      for (std::size_t i = 0; i < ni; ++i) {
        const auto p = weight * left[i];
        for (std::size_t j = 0; j < nf; ++j) overlap[i * nf + j] += p * right[j];
      }
    }
  }
}
} // namespace vibronic_detail

class FranckCondon {
 public:
  explicit FranckCondon(const Duschinsky& model)
      : initial_(model.initial_cm), final_(model.final_cm) {
    using calx::linalg::Matrix;
    model.validate();
    const auto n = initial_.size();
    // In dimensionless oscillator coordinates, y = A x + d. The product
    // of the two vacuum wavefunctions is Gaussian in x with precision C.
    Matrix a(n), precision(n);
    std::vector<double> d(n), rhs(n);
    long double log_constant = .5L * n * std::log(2.L);
    for (std::size_t i = 0; i < n; ++i) {
      const auto scale = oscillator_scale(final_[i]);
      d[i] = scale * model.shift[i];
      log_constant += .25L * (std::log(final_[i]) - std::log(initial_[i]));
      delta_zpe_ += .5 * (final_[i] - initial_[i]);
      relaxation_ += .5 * final_[i] * d[i] * d[i];
      for (std::size_t j = 0; j < n; ++j)
        a(i, j) = model.rotation(i, j) * scale / oscillator_scale(initial_[j]);
    }
    if (!std::isfinite(delta_zpe_) || !std::isfinite(relaxation_))
      throw std::range_error("vibronic energy scale outside double precision");
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t k = 0; k < n; ++k) rhs[i] -= a(k, i) * d[k];
      for (std::size_t j = 0; j <= i; ++j) {
        precision(i, j) = double(i == j);
        for (std::size_t k = 0; k < n; ++k) precision(i, j) += a(k, i) * a(k, j);
      }
    }
    const auto factor = calx::linalg::cholesky(precision);
    const auto center = calx::linalg::cholesky_solve(factor, rhs);
    linear_.resize(2 * n);
    for (std::size_t i = 0; i < n; ++i) {
      double y = d[i];
      for (std::size_t j = 0; j < n; ++j) y += a(i, j) * center[j];
      linear_[i] = std::numbers::sqrt2 * center[i];
      linear_[n + i] = std::numbers::sqrt2 * y;
      log_constant -= std::log(factor.l(i, i)) + .5L * (center[i] * center[i] + y * y);
    }
    if (!(std::isfinite(log_constant) && log_constant <= 1.e-9 &&
          log_constant > std::log(std::numeric_limits<long double>::min())))
      throw std::range_error("unresolved zero-quantum overlap");
    log_vacuum_ = std::min(0.L, log_constant);

    // D stacks I over A. Precompute K = 2 D C^{-1} D^T - I by triangular
    // solves and inner products. K and the linear term drive the recurrence.
    std::vector<double> rows(2 * n * n);
    kernel_ = Matrix(2 * n);
    for (std::size_t i = 0; i < 2 * n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        double z = i < n ? double(i == j) : a(i - n, j);
        for (std::size_t k = 0; k < j; ++k) z -= factor.l(j, k) * rows[i * n + k];
        rows[i * n + j] = z / factor.l(j, j);
      }
      for (std::size_t j = 0; j <= i; ++j) {
        double z = -double(i == j);
        for (std::size_t k = 0; k < n; ++k) z += 2 * rows[i * n + k] * rows[j * n + k];
        if (!std::isfinite(z)) throw std::range_error("unresolved oscillator transform");
        kernel_(i, j) = kernel_(j, i) = z;
      }
    }
    if (n == 1) {
      single_scale_ = a(0, 0);
      single_shift_ = d[0];
    }
    if (n == 1 && initial_[0] == final_[0]) {
      // Equal frequencies give a pure displacement, optionally reflected.
      // Use its exact linear and mixed coefficients on both coordinate axes.
      displacement_sign_ = std::copysign(1., model.rotation(0, 0));
      linear_[1] = d[0] / std::numbers::sqrt2;
      linear_[0] = -displacement_sign_ * linear_[1];
      kernel_(0, 0) = kernel_(1, 1) = 0.;
      kernel_(1, 0) = kernel_(0, 1) = displacement_sign_;
      log_vacuum_ = -.5L * linear_[1] * linear_[1];
    }
    // K is a reflection because C = D^T D. Loss of that invariant
    // diagnoses a numerically singular combination of mode frequencies.
    for (std::size_t i = 0; i < 2 * n; ++i)
      for (std::size_t j = 0; j <= i; ++j) {
        double defect = -double(i == j);
        for (std::size_t k = 0; k < 2 * n; ++k) defect += kernel_(i, k) * kernel_(j, k);
        if (!(std::abs(defect) < 1e-8)) throw std::domain_error("ill-conditioned vibronic kernel");
      }
  }

  double log_vacuum_overlap() const { return double(log_vacuum_); }
  double zero_point_shift_cm() const { return delta_zpe_; }
  double relaxation_cm() const { return relaxation_; }
  double origin_from_vertical_cm(double vertical_cm) const { return vertical_cm - relaxation_ + delta_zpe_; }

  // A response::Root supplies a vertical excitation energy in hartree and
  // a transition dipole in e bohr. This adapter assumes the Condon limit.
  template<class ElectronicRoot>
  VibronicSpectrum from_root(const ElectronicRoot& root, VibronicOptions options = {}) const {
    if (!(root.energy > 0 && std::isfinite(root.energy))) throw std::invalid_argument("invalid vertical energy");
    return absorption(origin_from_vertical_cm(root.energy * vibronic_detail::hartree_cm),
                      TransitionDipole{root.dipole}, options);
  }

  VibronicSpectrum absorption(double origin_cm, const TransitionDipole& dipole, VibronicOptions options = {}) const {
    using namespace vibronic_detail;
    const auto n = initial_.size();
    const auto t = options.temperature;
    if (!(origin_cm > 0. && std::isfinite(origin_cm) && t >= 0. && std::isfinite(t)) ||
        (!dipole.derivatives.empty() && dipole.derivatives.size() != n))
      throw std::invalid_argument("invalid 0-0 origin, temperature or dipole derivative count");
    const auto ni = basis_size(n, options.initial_quanta, options.pair_limit);
    const auto nf = basis_size(n, options.final_quanta, options.pair_limit);
    if (ni > options.pair_limit / nf) throw std::length_error("vibronic transition count exceeds budget");
    Basis initial(initial_, options.initial_quanta, ni), final(final_, options.final_quanta, nf);
    VibronicSpectrum result;
    result.initial = std::move(initial.states);
    result.final = std::move(final.states);
    result.lines.reserve(ni * nf);
    result.population.reserve(ni);

    // For a dipole affine in x, Gaussian integration gives an affine
    // prefactor multiplying the same generating function as the overlaps.
    Dipole intercept = dipole.value;
    std::vector<Dipole> slope(2 * n);
    long double exact_square = squared(dipole.value), log_ground = 0.;
    for (std::size_t i = 0; i < n; ++i) {
      const long double x = t == 0 ? std::numeric_limits<long double>::infinity()
                                   : static_cast<long double>(kelvin) * initial_[i] / t;
      if (!(x > 0.)) throw std::range_error("unresolved reduced oscillator frequency");
      log_ground += x < .5L ? std::log(-std::expm1(-x)) : std::log1p(-std::exp(-x));
      if (dipole.derivatives.empty()) continue;
      const auto& derivative = dipole.derivatives[i];
      exact_square += .5L * squared(derivative) / std::tanh(x / 2);
      for (int a = 0; a < 3; ++a) {
        intercept[a] += derivative[a] * linear_[i] / std::numbers::sqrt2;
        for (std::size_t j = 0; j < 2 * n; ++j)
          slope[j][a] += derivative[a] * (kernel_(i, j) + double(i == j)) / std::numbers::sqrt2;
      }
    }
    result.exact_dipole_square = double(exact_square);
    if (!std::isfinite(result.exact_dipole_square)) throw std::range_error("transition dipole overflow");

    long double retained = 0., captured = 0., strength = 0.;
    std::vector<long double> overlap(ni * nf);
    const bool integrated = n == 1 && !displacement_sign_ && ni > 1 && nf > 1;
    if (integrated) single_mode_overlaps(overlap, ni, nf, single_scale_, single_shift_);
    for (std::size_t i = 0; i < ni; ++i) {
      const auto& a = result.initial[i];
      const long double population = t == 0 ? (i == 0 ? 1.L : 0.L)
          : std::exp(log_ground - static_cast<long double>(kelvin) * a.excitation_cm / t);
      retained += population;
      result.population.push_back(double(population));
      long double row_probability = 0.;
      for (std::size_t j = 0; j < nf; ++j) {
        const auto& b = result.final[j];
        const auto id = i * nf + j;
        if (!integrated && !id) overlap[id] = std::exp(log_vacuum_);
        else if (displacement_sign_ && i && j) {
          // The normalized associated-Laguerre recurrence follows a diagonal
          // of fixed |i-j|. It avoids cancellation between successively
          // raised displacement amplitudes at high simultaneous occupations.
          const auto stride = nf + 1;
          long double value = displacement_sign_ * (i + j - 1 + 2 * log_vacuum_) * overlap[id - stride];
          if (i > 1 && j > 1)
            value -= std::sqrt(static_cast<long double>((i - 1) * (j - 1))) * overlap[id - 2 * stride];
          overlap[id] = value / std::sqrt(static_cast<long double>(i * j));
        } else if (!integrated) {
          // Lower a maximally occupied mode, using this pair's already
          // computed one- and two-step predecessors in row-major order.
          std::size_t pivot = 0;
          unsigned count = 0;
          for (std::size_t k = 0; k < n; ++k) {
            if (a.quanta[k] > count) { pivot = k; count = a.quanta[k]; }
            if (b.quanta[k] > count) { pivot = n + k; count = b.quanta[k]; }
          }
          const auto p = pivot < n ? initial.lower[i * n + pivot] : i;
          const auto q = pivot < n ? j : final.lower[j * n + pivot - n];
          long double value = linear_[pivot] * overlap[p * nf + q];
          for (std::size_t k = 0; k < n; ++k) {
            const auto u = result.initial[p].quanta[k], v = result.final[q].quanta[k];
            if (u) value += kernel_(pivot, k) * std::sqrt(double(u)) * overlap[initial.lower[p * n + k] * nf + q];
            if (v) value += kernel_(pivot, n + k) * std::sqrt(double(v)) * overlap[p * nf + final.lower[q * n + k]];
          }
          overlap[id] = value / std::sqrt(double(count));
        }

        Dipole transition{};
        for (int axis = 0; axis < 3; ++axis) {
          long double value = intercept[axis] * overlap[id];
          if (!dipole.derivatives.empty())
            for (std::size_t k = 0; k < n; ++k) {
              const auto u = a.quanta[k], v = b.quanta[k];
              if (u) value += slope[k][axis] * std::sqrt(double(u)) * overlap[initial.lower[i * n + k] * nf + j];
              if (v) value += slope[n + k][axis] * std::sqrt(double(v)) * overlap[i * nf + final.lower[j * n + k]];
            }
          transition[axis] = double(value);
        }
        const auto energy = origin_cm + b.excitation_cm - a.excitation_cm;
        const auto square = squared(transition);
        const auto fc = overlap[id] * overlap[id];
        const auto f = (2.L / 3) * std::max(energy, 0.) / hartree_cm * population * square;
        if (!(std::isfinite(energy) && std::isfinite(double(f)) && std::isfinite(double(fc))))
          throw std::range_error("nonfinite vibronic line");
        row_probability += fc;
        strength += population * square;
        result.lines.push_back({energy, double(overlap[id]), double(fc), transition, double(f)});
      }
      if (row_probability > 1. + 1e-8) throw std::runtime_error("Franck-Condon closure violated");
      captured += population * row_probability;
    }
    if (!(strength <= (1. + 1e-8) * exact_square && retained <= 1. + 1e-8))
      throw std::runtime_error("vibronic sum rule violated");
    result.initial_population = double(retained);
    result.captured_probability = double(captured);
    result.captured_dipole_square = double(strength);
    return result;
  }

 private:
  std::vector<double> initial_, final_, linear_;
  calx::linalg::Matrix kernel_;
  long double log_vacuum_;
  double single_scale_ = 0., single_shift_ = 0.;
  double delta_zpe_ = 0., relaxation_ = 0., displacement_sign_ = 0.;
};

} // namespace molecular_science::spectra
