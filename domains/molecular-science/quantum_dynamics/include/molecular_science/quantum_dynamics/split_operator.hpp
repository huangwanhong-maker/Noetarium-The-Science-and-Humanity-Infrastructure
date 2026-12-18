// Unitary split operators for fixed coupled surfaces, plus channel-resolved
// complex absorbing boundaries. See quantum_dynamics/wavepackets.md.
#pragma once

#include "wavepackets.hpp"
#include <optional>

namespace molecular_science::quantum_dynamics::packet {

struct Absorber {
  std::size_t axis;
  double lower_width_bohr, upper_width_bohr, height_hartree;
  unsigned power = 3;
};

struct Step {
  double time_au;
  unsigned order = 2;
  std::optional<Absorber> absorber = {};
};

struct Evolution {
  State state;
  double initial_probability, remaining_probability, balance_error;
  Coordinates lower_loss, upper_loss; // integrated probabilities in the diabatic basis
  double time_au;
};

class SplitOperator {
  struct Local {
    Channel potential; // packed [point][output channel][input channel]
    Channel kinetic;
  };
  struct Damping {
    double amplitude, loss;
    bool lower;
  };
  Grid grid_;
  std::size_t m_;
  Step step_;
  Local outer_, inner_;
  std::vector<Damping> damping_;

  // For S2(h) use local h/2 and kinetic h. For S2(rh) S2(qh) S2(rh)
  // use r/2 on the two outer local factors and (r+q)/2 at the joins.
  static Local compile(const Hamiltonian& h, double local_time, double kinetic_time) {
    const auto n = h.grid().size(), m = h.channels();
    Local out{Channel(n * m * m), Channel(n)};
    for (std::size_t p = 0; p < n; ++p) {
      out.kinetic[p] = detail::phase(-kinetic_time * h.grid().kinetic(p));
      const auto& e = h.spectrum(p);
      for (std::size_t k = 0; k < m; ++k) {
        const auto phase = detail::phase(-local_time * e.values[k]);
        for (std::size_t i = 0; i < m; ++i)
          for (std::size_t j = 0; j < m; ++j)
            out.potential[(p * m + i) * m + j] += phase * e.vectors[k][i] * std::conj(e.vectors[k][j]);
      }
    }
    return out;
  }
  void potential(State& state, const Local& local, Channel& buffer) const {
    for (std::size_t p = 0; p < grid_.size(); ++p) {
      for (std::size_t i = 0; i < m_; ++i) {
        Complex v{};
        for (std::size_t j = 0; j < m_; ++j)
          v += local.potential[(p * m_ + i) * m_ + j] * state[j][p];
        buffer[i] = v;
      }
      for (std::size_t i = 0; i < m_; ++i)
        state[i][p] = buffer[i];
    }
  }
  void kinetic(State& state, const Local& local) const {
    for (auto& c : state) {
      grid_.transform(c);
      for (std::size_t p = 0; p < c.size(); ++p)
        c[p] *= local.kinetic[p];
      grid_.transform(c, true);
    }
  }
  void absorb(Evolution& out) const {
    for (std::size_t p = 0; p < damping_.size(); ++p) {
      const auto& a = damping_[p];
      if (!a.loss) continue;
      auto& loss = a.lower ? out.lower_loss : out.upper_loss;
      for (std::size_t c = 0; c < m_; ++c) {
        auto& z = out.state[c][p];
        loss[c] += a.loss * std::norm(z);
        z *= a.amplitude;
      }
    }
  }

public:
  explicit SplitOperator(const Hamiltonian& h, Step config) : grid_(h.grid()), m_(h.channels()), step_(config) {
    const double dt = config.time_au;
    if (!std::isnormal(dt) || (config.order != 2 && config.order != 4))
      throw std::invalid_argument("wavepacket: nonzero normal step and order 2 or 4 required");
    if (config.absorber) {
      const auto& a = *config.absorber;
      if (config.order != 2 || dt < 0)
        throw std::invalid_argument("wavepacket: absorbing boundaries require forward second order");
      if (a.axis >= grid_.dimensions()) throw std::invalid_argument("wavepacket: invalid absorber axis");
      const auto& axis = grid_.axis(a.axis);
      const double length = axis.spacing_bohr * (axis.points - 1);
      if (!(a.lower_width_bohr >= 0 && a.upper_width_bohr >= 0 && a.lower_width_bohr + a.upper_width_bohr > 0 &&
            a.lower_width_bohr + a.upper_width_bohr < length && a.power > 0 && detail::positive(a.height_hartree)))
        throw std::invalid_argument("wavepacket: invalid absorbing boundary");
      for (std::size_t p = 0; p < grid_.size(); ++p) {
        const auto x = grid_.coordinate(a.axis, p) - axis.origin_bohr;
        const bool lower = x < a.lower_width_bohr;
        const double width = lower ? a.lower_width_bohr : a.upper_width_bohr;
        const double distance = lower ? x : length - x;
        const double fraction = width > 0 ? std::clamp(1. - distance / width, 0., 1.) : 0.;
        const auto attenuation =
            detail::checked(static_cast<long double>(dt) * a.height_hartree * std::pow(fraction, a.power));
        damping_.push_back({std::exp(-.5 * attenuation), -std::expm1(-attenuation), lower});
      }
    }
    if (config.order == 2)
      outer_ = compile(h, .5 * dt, dt);
    else {
      const double r = 1 / (2 - std::cbrt(2.)), q = 1 - 2 * r;
      outer_ = compile(h, .5 * r * dt, r * dt);
      inner_ = compile(h, .5 * (r + q) * dt, q * dt);
    }
  }
  const Grid& grid() const { return grid_; }
  const Step& step() const { return step_; }

  // Observe the incoming state, every stride and the final state. No renormalization.
  // Time is relative to the input, and the observer sees an immutable view.
  template <typename Observer>
  Evolution evolve(State state, std::size_t steps, Observer observe, std::size_t stride = 1) const {
    if (!stride || steps >= std::numeric_limits<std::size_t>::max() || steps > 0x1p52 ||
        !std::isfinite(step_.time_au * steps))
      throw std::invalid_argument("wavepacket: invalid sampling schedule");
    detail::validate(state, m_, grid_.size());
    const double initial = probability(state);
    if (!detail::positive(initial)) throw std::domain_error("wavepacket: no initial amplitude");
    Evolution out{std::move(state), initial, initial, 0, Coordinates(m_), Coordinates(m_), step_.time_au * steps};
    Channel buffer(m_);
    observe(std::size_t{0}, 0., std::as_const(out.state));
    for (std::size_t n = 1; n <= steps; ++n) {
      if (!damping_.empty()) absorb(out);
      potential(out.state, outer_, buffer);
      kinetic(out.state, outer_);
      if (step_.order == 4) {
        potential(out.state, inner_, buffer);
        kinetic(out.state, inner_);
        potential(out.state, inner_, buffer);
        kinetic(out.state, outer_);
      }
      potential(out.state, outer_, buffer);
      if (!damping_.empty()) absorb(out);
      detail::validate(out.state, m_, grid_.size());
      if (n % stride == 0 || n == steps) observe(n, n * step_.time_au, std::as_const(out.state));
    }
    out.remaining_probability = probability(out.state);
    long double difference = static_cast<long double>(initial) - out.remaining_probability;
    for (auto x : out.lower_loss)
      difference -= x;
    for (auto x : out.upper_loss)
      difference -= x;
    out.balance_error = detail::checked(difference);
    return out;
  }
  Evolution evolve(State state, std::size_t steps) const {
    return evolve(std::move(state), steps, [](std::size_t, double, const State&) {}, steps ? steps : 1);
  }
};

struct TimeComparison {
  std::size_t fine_steps;
  double fine_step_au;
  double state_change; // phase-sensitive Hilbert distance divided by initial norm
  double loss_change;  // L1 change of the full absorption ledger divided by initial probability
};
struct TimeRefinement {
  Evolution finest;
  std::vector<TimeComparison> history;
  bool converged = false;
};

// Repeat a fixed-duration experiment with successively halved steps, comparing
// each final state and both channel ledgers. The stopping test uses two actual
// differences. It makes no assumption about entering an asymptotic error regime.
inline TimeRefinement refine_time(const Hamiltonian& h, const State& input, Step step, std::size_t steps, double tolerance,
                                  std::size_t max_halvings) {
  if (!steps || !detail::positive(tolerance) || max_halvings < 2)
    throw std::invalid_argument("wavepacket: invalid refinement request");
  TimeRefinement result{SplitOperator(h, step).evolve(input, steps), {}, false};
  bool previous = false;
  for (std::size_t level = 0; level < max_halvings; ++level) {
    steps = detail::product(steps, 2);
    step.time_au *= .5;
    auto finer = SplitOperator(h, step).evolve(input, steps);
    const auto& coarse = result.finest;
    long double distance = 0, loss = 0;
    for (std::size_t c = 0; c < h.channels(); ++c) {
      for (std::size_t p = 0; p < h.grid().size(); ++p)
        distance += std::norm(finer.state[c][p] - coarse.state[c][p]);
      loss += std::abs(finer.lower_loss[c] - coarse.lower_loss[c]);
      loss += std::abs(finer.upper_loss[c] - coarse.upper_loss[c]);
    }
    const double state_change = detail::checked(std::sqrt(distance / finer.initial_probability));
    const double loss_change = detail::checked(loss / finer.initial_probability);
    result.history.push_back({steps, step.time_au, state_change, loss_change});
    result.finest = std::move(finer);
    const bool ok = std::max(state_change, loss_change) <= tolerance;
    if (ok && previous) {
      result.converged = true;
      break;
    }
    previous = ok;
  }
  return result;
}

} // namespace molecular_science::quantum_dynamics::packet
