// Two-plane energy decomposition on a one-dimensional asymptotic channel grid.
// See quantum_dynamics/wavepackets.md for Fourier conventions and validity checks.
#pragma once

#include "split_operator.hpp"
#include <array>

namespace molecular_science::quantum_dynamics::packet {

struct Detectors {
  std::size_t left, right;                 // grid indices, ordered
  Coordinates left_hartree, right_hartree; // channel thresholds in the fixed basis
  double tolerance_hartree = 1.e-10;       // absolute component tolerance in each exterior region
};
struct DirectionalAmplitude {
  bool open = false;
  double momentum_au = 0;
  Complex positive{}, negative{}; // energy-normalized amplitudes travelling in +/- x
};
struct ScatteringColumn {
  double energy_hartree;
  double incident_density;     // probability per hartree
  double other_incident_ratio; // unwanted intensity relative to chosen incoming channel
  std::vector<DirectionalAmplitude> left, right;
  Channel reflected, transmitted;                 // ratios of energy-normalized amplitudes, incident from the left
  double reflection, transmission, closure_error; // closure_error = R + T - 1
};

class Scattering {
  struct Field {
    Complex wave, derivative;
  };
  struct Plane {
    double x = 0;
    Coordinates threshold;
    std::vector<Field> trace; // [sample][channel]
  };
  Plane left_, right_;
  double mass_, dx_, dt_;
  std::size_t m_, samples_;
  Evolution evolution_;

  // Composite Simpson on pairs with a final trapezoid for an odd number of intervals.
  double weight(std::size_t i) const {
    const auto end = (samples_ - 1) / 2 * 2;
    const double simpson = i > end ? 0. : (i == 0 || i == end ? 1. : (i % 2 ? 4. : 2.)) / 3.;
    return dt_ * (simpson + ((samples_ - 1) % 2 && i >= end ? .5 : 0.));
  }
  void record(const Hamiltonian& h, const Detectors& d, const State& state) {
    const double scale = 1. / std::sqrt(dx_);
    for (const auto& c : state) {
      auto derivative = c;
      h.grid().transform(derivative);
      for (std::size_t p = 0; p < c.size(); ++p)
        derivative[p] *= Complex(0, h.grid().momentum(0, p));
      h.grid().transform(derivative, true);
      const auto append = [&](Plane& plane, std::size_t index) {
        const auto wave = c[index] * scale, gradient = derivative[index] * scale;
        if (!detail::finite(wave) || !detail::finite(gradient))
          throw std::domain_error("scattering: nonfinite detector sample");
        plane.trace.push_back({wave, gradient});
      };
      append(left_, d.left);
      append(right_, d.right);
    }
  }
  Coordinates integrated_current(const Plane& plane) const {
    Coordinates out(m_);
    for (std::size_t c = 0; c < m_; ++c) {
      long double sum = 0;
      for (std::size_t t = 0; t < samples_; ++t) {
        const auto& z = plane.trace[t * m_ + c];
        sum += static_cast<long double>(weight(t)) * std::imag(std::conj(z.wave) * z.derivative) / mass_;
      }
      out[c] = detail::checked(sum);
    }
    return out;
  }
  std::vector<DirectionalAmplitude> transform(const Plane& plane, double energy) const {
    std::vector<DirectionalAmplitude> out(m_);
    for (std::size_t c = 0; c < m_; ++c) {
      if (energy <= plane.threshold[c]) continue;
      const double k = detail::checked(std::sqrt(2.L * mass_ * (static_cast<long double>(energy) - plane.threshold[c])));
      if (!(k > 0 && k * dx_ < std::numbers::pi)) throw std::domain_error("scattering: outgoing momentum unresolved");
      std::complex<long double> f{}, g{};
      for (std::size_t t = 0; t < samples_; ++t) {
        const auto& z = plane.trace[t * m_ + c];
        const auto w = weight(t) * detail::phase(energy * dt_ * t);
        f += w * z.wave;
        g += w * z.derivative;
      }
      const auto a = .5 * std::sqrt(k / mass_ / (2 * std::numbers::pi));
      const auto b = detail::phase(k * plane.x);
      const Complex value(f), slope = Complex(g) / Complex(0, k);
      out[c] = {true, k, a * std::conj(b) * (value + slope), a * b * (value - slope)};
      if (!detail::finite(out[c].positive) || !detail::finite(out[c].negative))
        throw std::domain_error("scattering: unresolved Fourier amplitude");
    }
    return out;
  }

public:
  // Place the source packet to the left of the first detector. Each trace must
  // start and finish with negligible amplitude at both planes.
  Scattering(const Hamiltonian& h, State initial, Step step, std::size_t steps, const Detectors& d, std::size_t stride = 1)
      : mass_(h.grid().axis(0).mass_me), dx_(h.grid().axis(0).spacing_bohr), dt_(step.time_au * stride), m_(h.channels()),
        samples_(0) {
    const auto& grid = h.grid();
    if (grid.dimensions() != 1 || d.left >= d.right || d.right >= grid.size() || d.left == 0 ||
        d.right + 1 == grid.size() || d.left_hartree.size() != m_ || d.right_hartree.size() != m_ ||
        !(d.tolerance_hartree >= 0 && std::isfinite(d.tolerance_hartree)))
      throw std::invalid_argument("scattering: two interior detectors and one threshold per channel required");
    if (!stride || steps % stride || steps / stride < 2 || steps >= std::numeric_limits<std::size_t>::max() ||
        !detail::positive(dt_) || !std::isfinite(step.time_au * steps))
      throw std::invalid_argument("scattering: forward uniform sampling required");
    if (step.absorber && (step.absorber->lower_width_bohr > d.left * dx_ ||
                          step.absorber->upper_width_bohr > (grid.size() - 1 - d.right) * dx_))
      throw std::invalid_argument("scattering: detector in absorbing layer");
    samples_ = steps / stride + 1;
    h.validate(initial);
    const auto setup = [&](Plane& plane, std::size_t index, std::size_t begin, std::size_t end,
                           const Coordinates& levels) {
      plane.x = grid.coordinate(0, index);
      plane.threshold = levels;
      for (auto v : levels)
        if (!std::isfinite(v)) throw std::invalid_argument("scattering: nonfinite threshold");
      for (std::size_t p = begin; p < end; ++p)
        for (std::size_t i = 0; i < m_; ++i)
          for (std::size_t j = 0; j < m_; ++j)
            if (std::abs(h.potential(p)(i, j) - (i == j ? levels[i] : 0.)) > d.tolerance_hartree)
              throw std::invalid_argument("scattering: exterior must match uncoupled channel thresholds");
      plane.trace.reserve(detail::product(samples_, m_));
    };
    setup(left_, d.left, 0, d.left + 1, d.left_hartree);
    setup(right_, d.right, d.right, grid.size(), d.right_hartree);
    evolution_ = SplitOperator(h, step).evolve(
        std::move(initial), steps, [&](std::size_t, double, const State& state) { record(h, d, state); }, stride);
  }
  const Evolution& evolution() const { return evolution_; }
  std::size_t samples() const { return samples_; }
  double sample_interval_au() const { return dt_; }
  Coordinates left_current() const { return integrated_current(left_); } // positive rightwards on both planes
  Coordinates right_current() const { return integrated_current(right_); }
  std::array<double, 2> endpoint_density() const {
    // Sum over both detectors and channels at initial and final times, per bohr.
    std::array<double, 2> out{};
    for (std::size_t k = 0; k < 2; ++k)
      for (std::size_t c = 0; c < m_; ++c) {
        const auto i = k * (samples_ - 1) * m_ + c;
        out[k] += std::norm(left_.trace[i].wave) + std::norm(right_.trace[i].wave);
      }
    return out;
  }

  ScatteringColumn column(double energy_hartree, std::size_t incident_channel, double minimum_incident_density) const {
    if (incident_channel >= m_ || !detail::positive(minimum_incident_density) ||
        !(energy_hartree > left_.threshold[incident_channel]) || !(std::abs(energy_hartree * dt_) < std::numbers::pi))
      throw std::invalid_argument("scattering: open, resolved incident channel and positive spectral floor required");
    ScatteringColumn out{};
    out.energy_hartree = energy_hartree;
    out.left = transform(left_, energy_hartree);
    out.right = transform(right_, energy_hartree);
    const auto incoming = out.left[incident_channel].positive;
    out.incident_density = std::norm(incoming);
    if (!(out.incident_density >= minimum_incident_density && std::isfinite(out.incident_density)))
      throw std::domain_error("scattering: weak incident spectrum");
    for (std::size_t c = 0; c < m_; ++c) {
      out.reflected.push_back(out.left[c].negative / incoming);
      out.transmitted.push_back(out.right[c].positive / incoming);
      out.reflection += std::norm(out.reflected.back());
      out.transmission += std::norm(out.transmitted.back());
      out.other_incident_ratio += std::norm(out.right[c].negative / incoming);
      if (c != incident_channel) out.other_incident_ratio += std::norm(out.left[c].positive / incoming);
    }
    out.closure_error = detail::checked(out.reflection + out.transmission - 1);
    detail::checked(out.other_incident_ratio);
    return out;
  }
};

} // namespace molecular_science::quantum_dynamics::packet
