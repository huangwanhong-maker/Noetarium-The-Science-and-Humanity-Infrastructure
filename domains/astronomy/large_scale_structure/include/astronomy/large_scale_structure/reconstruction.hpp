// BAO reconstruction in a periodic comoving cube at a single epoch.
// See reconstruction.md for signs, the CIC window and plane-parallel limits.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/large_scale_structure/pairs.hpp>
#include <physis/gravitation/particle_mesh.hpp>

namespace astronomy::large_scale_structure {

enum class ReconstructionConvention { RecSym, RecIso };
enum class MeshWindow { none, cic };

struct ReconstructionSettings {
  double bias = 1;        // Eulerian linear tracer bias
  double growth = 0;      // f = d ln D / d ln a
  double smoothing = 15;  // Gaussian radius, comoving Mpc
  physis::analysis::Point3 line_of_sight{0, 0, 1};
};

struct ReconstructedBox {
  std::vector<Tracer> displaced, shifted;  // galaxies, uniform reference
  std::vector<double> contrast;            // CIC(displaced) - CIC(shifted), each normalized
};

struct CrossBand {
  double lower = 0, upper = 0, k = 0;  // [lower, upper), mean wave number in Mpc^-1
  std::size_t modes = 0;               // includes both signs of k
  Multipoles signal{}, reference{}, cross{}; // P_AA, P_BB, Re(P_AB), in Mpc^3
  std::array<Multipoles, 3> window{};        // sampled directions mix even multipoles

  // Predict a shell for input moments approximately constant over its radial width.
  Multipoles project(const Multipoles& theory) const {
    Multipoles result{};
    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 3; ++j) result[i] += window[i][j] * theory[j];
    return result;
  }
  std::optional<double> correlation() const {
    if (!(signal[0] > 0 && reference[0] > 0)) return std::nullopt;
    const double r = (cross[0] / std::sqrt(signal[0])) / std::sqrt(reference[0]);
    return std::clamp(r, -1., 1.);
  }
  std::optional<double> propagator() const {
    if (!(reference[0] > 0)) return std::nullopt;
    const double g = cross[0] / reference[0];
    if (!std::isfinite(g)) throw std::overflow_error("box spectrum: propagator overflow");
    return g;
  }
};

class PeriodicReconstruction {
 public:
  using Cube = physis::analysis::PeriodicCube;
  using Point = physis::analysis::Point3;
  using Field = std::vector<double>;
  using Displacement = std::array<Field, 3>;
  using Pool = calx::scheduler::ThreadPool;

  explicit PeriodicReconstruction(Cube cube, ReconstructionSettings settings = {})
      : cube_(cube), model_(settings) {
    if (cube.n < 4 || cube.n % 2 || !(cube.length > 0 && std::isnormal(cube.volume())))
      throw std::invalid_argument("BAO: expected even n >= 4 and positive normal cube volume");
    if (cube.n > physis::analysis::Coefficients{}.max_size() / cube.n / cube.n)
      throw std::length_error("BAO: grid too large");
    if (!(model_.bias > 0 && model_.growth >= 0 && std::isfinite(model_.bias + model_.growth)
          && model_.smoothing >= 0 && std::isfinite(model_.smoothing)))
      throw std::invalid_argument("BAO: expected finite b > 0, f >= 0 and radius >= 0");
    auto& axis = model_.line_of_sight;
    const double norm = std::hypot(axis[0], axis[1], axis[2]);
    if (!(norm > 0 && std::isnormal(norm))) throw std::invalid_argument("BAO: invalid sightline");
    for (double& x : axis) x /= norm;
  }

  Cube cube() const { return cube_; }
  const ReconstructionSettings& settings() const { return model_; }

  // Deterministic quadrature for the uniform selection in a complete periodic box.
  std::vector<Tracer> uniform_reference(std::size_t per_side) const {
    std::vector<Tracer> out;
    if (!per_side || per_side > out.max_size() / per_side / per_side)
      throw std::length_error("BAO: invalid reference lattice size");
    out.reserve(per_side * per_side * per_side);
    const double dx = cube_.length / static_cast<double>(per_side);
    for (std::size_t i = 0; i < per_side; ++i)
      for (std::size_t j = 0; j < per_side; ++j)
        for (std::size_t k = 0; k < per_side; ++k)
          out.push_back({{(i + .5) * dx, (j + .5) * dx, (k + .5) * dx}});
    return out;
  }

  // Apply the distant-observer mapping to *real-space* tracers. Velocities
  // are physical peculiar km/s, H is in km/s/Mpc. Weights are unchanged.
  std::vector<Tracer> in_redshift_space(std::span<const Tracer> sample, std::span<const Point> velocities,
                                        double a, double H) const {
    if (velocities.size() != sample.size() || !(a > 0 && H > 0 && std::isnormal(a * H)))
      throw std::invalid_argument("BAO: expected one velocity per tracer and positive finite aH");
    weight_scale(sample);
    std::vector<Tracer> out(sample.begin(), sample.end());
    for (std::size_t i = 0; i < out.size(); ++i) {
      const double shift = along(velocities[i]) / (a * H);
      for (std::size_t j = 0; j < 3; ++j)
        out[i].position[j] = wrap(wrap(sample[i].position[j]) + shift * model_.line_of_sight[j]);
    }
    return out;
  }

  // Weighted cloud in cell. Nodes are (i,j,k)*L/n, last index fastest,
  // exactly as for physis::analysis::read_field with order two.
  Field contrast(std::span<const Tracer> sample) const {
    const double scale = weight_scale(sample);
    Field field(cube_.cells());
    const auto n = cube_.n;
    long double sum = 0;
    for (const auto& tracer : sample) {
      const double weight = tracer.weight / scale;
      sum += weight;
      std::array<std::array<std::size_t, 2>, 3> index;
      std::array<std::array<double, 2>, 3> share;
      for (std::size_t j = 0; j < 3; ++j) {
        const double x = wrap(tracer.position[j]) * (1 / cube_.cell()), i = std::floor(x);
        const auto lo = static_cast<std::size_t>(i) % n;
        index[j] = {lo, (lo + 1) % n};
        share[j] = {1 - (x - i), x - i};
      }
      for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j)
          for (int k = 0; k < 2; ++k)
            field[(index[0][i] * n + index[1][j]) * n + index[2][k]]
              += weight * share[0][i] * share[1][j] * share[2][k];
    }
    const double normalization = static_cast<double>(cube_.cells() / sum);
    for (double& x : field) x = x * normalization - 1;
    return field;
  }

  // Positive Zel'dovich displacement, S(k) = i k δ_s(k) exp(-k²R²/2) / [k²(b+fμ²)].
  // No deconvolution in this solve. A mesh input need not originate from a catalogue.
  Displacement displacement(const Field& density, Pool* threads = nullptr) const {
    Pool serial(1);
    auto& pool = threads ? *threads : serial;
    auto waves = coefficients(density, &pool);
    physis::analysis::each_wave(cube_, pool, [&](std::size_t i, std::size_t j, std::size_t l, std::size_t at) {
      // An oblique line of sight makes μ² ambiguous on Nyquist faces. Drop
      // the entire faces so conjugate modes always receive identical weights.
      if (!at || i == cube_.n / 2 || j == cube_.n / 2 || l == cube_.n / 2) {
        waves[at] = 0;
        return;
      }
      const Point wave{cube_.wave(i), cube_.wave(j), cube_.wave(l)};
      const double k = std::hypot(wave[0], wave[1], wave[2]), mu = along(wave) / k;
      const double r = k * model_.smoothing, smooth = r > 40 ? 0 : std::exp(-.5 * r * r);
      // inverse_laplacian_slopes returns -i k/k² times its argument.
      waves[at] *= -smooth / (model_.bias + model_.growth * mu * mu);
    });
    auto S = physis::gravitation::inverse_laplacian_slopes(waves, cube_, pool);
    for (const auto& component : S) check_field(component);
    return S;
  }

  // Reuse a displacement estimate for both conventions or for another catalogue.
  ReconstructedBox apply(const Displacement& S, std::span<const Tracer> galaxies,
                         std::span<const Tracer> uniform,
                         ReconstructionConvention convention = ReconstructionConvention::RecSym) const {
    if (convention != ReconstructionConvention::RecSym && convention != ReconstructionConvention::RecIso)
      throw std::invalid_argument("BAO: unknown reconstruction convention");
    for (const auto& component : S) check_field(component);
    auto move = [&](std::span<const Tracer> input, bool rsd) {
      weight_scale(input);
      std::vector<Tracer> out(input.begin(), input.end());
      for (auto& tracer : out) {
        auto& x = tracer.position;
        for (double& u : x) u = wrap(u);
        Point delta{};
        for (std::size_t i = 0; i < 3; ++i)
          delta[i] = physis::analysis::read_field(S[i], x, cube_, 2);
        const double correction = rsd ? model_.growth * along(delta) : 0;
        for (std::size_t i = 0; i < 3; ++i)
          x[i] = wrap(x[i] - (delta[i] + correction * model_.line_of_sight[i]));
      }
      return out;
    };
    ReconstructedBox out;
    out.displaced = move(galaxies, true);
    out.shifted = move(uniform, convention == ReconstructionConvention::RecSym);
    out.contrast = contrast(out.displaced);
    const auto background = contrast(out.shifted);
    for (std::size_t i = 0; i < out.contrast.size(); ++i) out.contrast[i] -= background[i];
    return out;
  }

  ReconstructedBox reconstruct(std::span<const Tracer> galaxies, std::span<const Tracer> uniform,
                               ReconstructionConvention convention = ReconstructionConvention::RecSym,
                               Pool* threads = nullptr) const {
    return apply(displacement(contrast(galaxies), threads), galaxies, uniform, convention);
  }

  // Power of the two fields and their real cross spectrum. Directional
  // projection uses actual box modes. No subtraction of discreteness noise.
  std::vector<CrossBand> power(const Field& signal, const Field& reference,
                              std::span<const double> edges, MeshWindow first = MeshWindow::none,
                              MeshWindow second = MeshWindow::none, Pool* threads = nullptr) const {
    if (edges.size() < 2) throw std::invalid_argument("box spectrum: expected at least two edges");
    for (std::size_t i = 0; i < edges.size(); ++i)
      if (!(edges[i] >= 0 && std::isfinite(edges[i]) && (!i || edges[i] > edges[i - 1])))
        throw std::invalid_argument("box spectrum: expected increasing nonnegative edges");
    const auto valid = [](MeshWindow w) { return w == MeshWindow::none || w == MeshWindow::cic; };
    if (!valid(first) || !valid(second)) throw std::invalid_argument("box spectrum: invalid mesh window");
    const auto A = coefficients(signal, threads);
    const auto B = &signal == &reference ? physis::analysis::Coefficients{}
                                         : coefficients(reference, threads);
    std::vector<double> sinc(cube_.n);
    for (std::size_t i = 0; i < cube_.n; ++i)
      sinc[i] = physis::analysis::cell_window(cube_.wave(i), cube_);
    using Wide = std::array<long double, 3>;
    struct Sums {
      Wide aa{}, bb{}, ab{};
      std::array<Wide, 3> gram{};
      long double k = 0;
      std::size_t count = 0;
    };
    std::vector<Sums> sums(edges.size() - 1);
    const long double norm = static_cast<long double>(cube_.volume()) / cube_.cells() / cube_.cells();
    const auto squared_mode = [&](std::size_t i) {
      const auto m = std::min(i, cube_.n - i);
      return m * m;
    };
    // Use the integer lattice radii so every permutation of a mode falls
    // on the same side of both the Nyquist sphere and radial bin edges.
    const auto cutoff = squared_mode(cube_.n / 2);
    for (std::size_t i = 0; i < cube_.n; ++i)
      for (std::size_t j = 0; j < cube_.n; ++j)
        for (std::size_t l = 0; l < cube_.n / 2; ++l) {
          const auto radius2 = squared_mode(i) + squared_mode(j) + l*l;
          if (!radius2 || radius2 >= cutoff) continue;
          const Point wave{cube_.wave(i), cube_.wave(j), cube_.wave(l)};
          const double k = cube_.fundamental() * std::sqrt(static_cast<double>(radius2));
          if (k < edges.front() || k >= edges.back()) continue;
          auto& s = sums[std::upper_bound(edges.begin(), edges.end(), k) - edges.begin() - 1];
          const auto at = (i * cube_.n + j) * cube_.half() + l;
          const int copies = l ? 2 : 1;
          const double w = sinc[i] * sinc[j] * sinc[l];
          const std::complex<long double> a = A[at] / (first == MeshWindow::cic ? w*w : 1.);
          const std::complex<long double> b = (B.empty() ? A[at] : B[at]) / (second == MeshWindow::cic ? w*w : 1.);
          const auto legendre = legendre_even(along(wave) / k);
          s.k += copies * k;
          s.count += copies;
          for (std::size_t h = 0; h < 3; ++h) {
            const long double weight = (4*h + 1) * copies * legendre[h];
            s.aa[h] += weight * std::norm(a);
            s.bb[h] += weight * std::norm(b);
            s.ab[h] += weight * (a * std::conj(b)).real();
            for (std::size_t m = 0; m < 3; ++m) s.gram[h][m] += weight * legendre[m];
          }
        }
    std::vector<CrossBand> out;
    for (std::size_t n = 0; n < sums.size(); ++n) {
      const auto& s = sums[n];
      if (!s.count) continue;
      CrossBand band{edges[n], edges[n + 1], narrow(s.k / s.count), s.count};
      for (std::size_t h = 0; h < 3; ++h) {
        band.signal[h] = narrow(norm * s.aa[h] / s.count);
        band.reference[h] = narrow(norm * s.bb[h] / s.count);
        band.cross[h] = narrow(norm * s.ab[h] / s.count);
        for (std::size_t m = 0; m < 3; ++m) band.window[h][m] = narrow(s.gram[h][m] / s.count);
      }
      out.push_back(band);
    }
    return out;
  }

 private:
  Cube cube_;
  ReconstructionSettings model_;

  static double narrow(long double x) {
    if (!(std::abs(x) <= std::numeric_limits<double>::max()))
      throw std::overflow_error("box spectrum: unrepresentable power");
    return static_cast<double>(x);
  }
  double along(const Point& x) const {
    const auto& u = model_.line_of_sight;
    return u[0]*x[0] + u[1]*x[1] + u[2]*x[2];
  }
  double wrap(double x) const {
    if (!(std::abs(x / cube_.length) < 0x1p40))
      throw std::invalid_argument("BAO: unresolved or nonfinite position");
    if (x >= 0 && x < cube_.length) return x;
    x = std::fmod(x, cube_.length);
    if (x < 0) x += cube_.length;
    return x < cube_.length ? x : 0;
  }
  static double weight_scale(std::span<const Tracer> catalogue) {
    double peak = 0;
    for (const auto& t : catalogue) {
      if (!(t.weight >= 0 && std::isfinite(t.weight)))
        throw std::invalid_argument("BAO: expected nonnegative finite weights");
      peak = std::max(peak, t.weight);
    }
    if (!peak) throw std::invalid_argument("BAO: zero total weight");
    return peak;
  }
  physis::analysis::Coefficients coefficients(const Field& field, Pool* threads) const {
    check_field(field);
    // The DC component is never used. A constant field must have zero
    // power even when a non-radix-two FFT would introduce tiny sidebands.
    if (std::all_of(field.begin(), field.end(), [&](double x) { return x == field.front(); }))
      return physis::analysis::Coefficients(cube_.n * cube_.n * cube_.half());
    return calx::transforms::real_to_half(field, cube_.shape(), threads);
  }
  void check_field(const Field& field) const {
    if (field.size() != cube_.cells()) throw std::invalid_argument("BAO: wrong field size");
    for (double x : field)
      if (!std::isfinite(x)) throw std::invalid_argument("BAO: nonfinite field");
  }
};

}  // namespace astronomy::large_scale_structure
