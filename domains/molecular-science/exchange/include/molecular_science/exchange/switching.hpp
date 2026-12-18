// Discrete, isothermal switching with exact accounting of protocol and shadow work.
#pragma once

#include <molecular_science/dynamics/integrate.hpp>
#include <molecular_science/exchange/statistics.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::exchange::switching {

struct Dwell {
  double lambda;
  std::size_t steps;
};

struct Protocol {
  std::vector<Dwell> schedule; // first label is the initial Hamiltonian
  double kelvin;
  double dt;       // ps
  double friction; // 1/ps, zero gives velocity Verlet

  std::size_t steps() const {
    if (schedule.size() < 2 || !(kelvin > 0 && std::isfinite(kelvin) &&
         std::isfinite(1/(geometry::gas_constant*kelvin)) && dt/2 > 0 && std::isfinite(dt) &&
         friction >= 0 && std::isfinite(friction) && (!friction || friction*dt > 0)))
      throw std::invalid_argument("switching: invalid protocol");
    std::size_t count = 0;
    for (auto [lambda,n] : schedule) {
      if (!std::isfinite(lambda) || n > std::numeric_limits<std::size_t>::max()-schedule.size()-count)
        throw std::invalid_argument("switching: invalid coupling or step count");
      count += n;
    }
    return count;
  }

  Protocol reversed() const {
    Protocol reverse = *this;
    std::reverse(reverse.schedule.begin(),reverse.schedule.end());
    return reverse;
  }
};

struct Path {
  double initial_energy, final_energy; // Hamiltonian, kJ/mol
  double protocol_work, shadow_work;
  double heat; // positive into the system
  double kelvin;
  std::size_t steps, evaluations;

  double total_work() const { return protocol_work+shadow_work; }
  double reduced_work() const { return total_work()/(geometry::gas_constant*kelvin); }
  double balance_error() const { return (final_energy-initial_energy)-heat-total_work(); }
};

using ThermalDraws = std::vector<geometry::Positions>; // Maxwell velocities, nm/ps

struct Trace {
  ThermalDraws forward, reverse; // each in traversal order
  std::vector<Path> cumulative;  // following each dwell, including zero-length dwells
};

inline void reverse_momenta(dynamics::State& state) {
  state.validate();
  for (auto& v : state.v) v = -v;
}

namespace detail {

inline double checked(long double value) {
  if (!(std::abs(value) <= std::numeric_limits<double>::max()))
    throw std::range_error("switching: nonfinite path statistic");
  return static_cast<double>(value);
}

// Commit the state and optional trace only after a successful path. RNG and
// external field side effects are the caller's responsibility.
template<class Force, class Draw>
Path propagate(dynamics::State& state, Force& field, const Protocol& p, Draw draw, Trace* trace) {
  const auto steps = p.steps();
  state.validate();
  auto next = state;
  Trace records;
  const double c = std::exp(-p.friction*p.dt);
  const double sigma = std::sqrt(-std::expm1(-2*(p.friction*p.dt)));
  const auto particles = next.x.size();
  const auto evaluate = [&](double lambda) {
    next.validate();
    geometry::Evaluation value = field(std::as_const(next.x),lambda);
    geometry::check(value,particles);
    return value;
  };
  long double work = 0, shadow = 0, heat = 0;
  std::size_t completed = 0;
  double k = dynamics::kinetic(next);
  geometry::Evaluation value;
  Path result{};
  for (std::size_t j = 0; j < p.schedule.size(); ++j) {
    const auto [lambda,n] = p.schedule[j];
    const double previous = value.energy;
    value = evaluate(lambda);
    if (j == 0) result.initial_energy = checked(static_cast<long double>(value.energy)+k);
    else work += static_cast<long double>(value.energy)-previous;
    for (std::size_t i = 0; i < n; ++i) {
      const auto before = value.energy;
      dynamics::detail::kick(next,value,p.dt/2);
      dynamics::detail::drift(next,p.dt/2);
      long double q = 0;
      if (p.friction > 0) {
        const auto& noise = draw(completed);
        geometry::validate(noise,next.masses);
        if (trace) {
          records.forward.push_back(noise);
          records.reverse.emplace_back(particles);
        }
        for (std::size_t a = 0; a < particles; ++a) {
          const auto v = next.v[a];
          if (trace) {
            // -v = c*(-v') + sigma*(c*noise - sigma*v)
            const auto reverse = c*noise[a]-sigma*v;
            if (!finite(reverse)) throw std::overflow_error("switching: reverse velocity overflow");
            records.reverse.back()[a] = reverse;
          }
          next.v[a] = c*v+sigma*noise[a];
          q += .5L*next.masses[a]*dot(next.v[a]-v,next.v[a]+v);
        }
      }
      dynamics::detail::drift(next,p.dt/2);
      value = evaluate(lambda);
      dynamics::detail::kick(next,value,p.dt/2);
      const double after = dynamics::kinetic(next);
      heat += q;
      shadow += (static_cast<long double>(value.energy)-before)+(static_cast<long double>(after)-k)-q;
      k = after;
      const double time = next.time+p.dt;
      if (!(time > next.time && std::isfinite(time)))
        throw std::range_error("switching: unresolved integration time");
      next.time = time;
      ++completed;
    }
    result = {result.initial_energy,checked(static_cast<long double>(value.energy)+k),
              checked(work),checked(shadow),checked(heat),p.kelvin,completed,j+1+completed};
    checked(result.total_work());
    checked(result.reduced_work());
    if (trace) records.cumulative.push_back(result);
  }
  next.validate();
  if (completed != steps) throw std::logic_error("switching: step count mismatch");
  if (trace) {
    std::reverse(records.reverse.begin(),records.reverse.end());
    *trace = std::move(records);
  }
  state = std::move(next);
  return result;
}

} // namespace detail

template<class Force, class Rng>
Path run(dynamics::State& state, Force&& field, const Protocol& p, Rng& rng, Trace* trace = nullptr) {
  auto draw = [&](std::size_t) { return dynamics::maxwell(state.masses,p.kelvin,rng,false); };
  return detail::propagate(state,field,p,draw,trace);
}

template<class Force>
Path replay(dynamics::State& state, Force&& field, const Protocol& p,
            const ThermalDraws& draws, Trace* trace = nullptr) {
  const auto steps = p.steps();
  if (draws.size() != (p.friction > 0 ? steps : 0))
    throw std::invalid_argument("switching: one thermal draw per stochastic step required");
  auto draw = [&](std::size_t i) -> const geometry::Positions& { return draws[i]; };
  return detail::propagate(state,field,p,draw,trace);
}

// Two-label expanded ensemble with symmetric label proposals. A momentum
// flip at acceptance makes the forward path and its conjugate an involution.
enum class Endpoint { a, b };
struct Proposal {
  Path path;
  double log_ratio; // unclipped log Metropolis ratio
  bool accepted;
};

template<class Force, class Rng>
Proposal attempt(dynamics::State& state, Endpoint& label, Force&& field,
                 const Protocol& ab, Rng& rng, double log_bias_b_minus_a = 0) {
  if ((label != Endpoint::a && label != Endpoint::b) || !std::isfinite(log_bias_b_minus_a))
    throw std::invalid_argument("switching: invalid expanded ensemble");
  const bool forward = label == Endpoint::a;
  auto trial = state;
  const auto path = forward ? run(trial,field,ab,rng) : run(trial,field,ab.reversed(),rng);
  const double ratio = detail::checked((forward ? log_bias_b_minus_a : -log_bias_b_minus_a)-path.reduced_work());
  const bool accept = std::log1p(-std::uniform_real_distribution<double>{}(rng)) <= ratio;
  if (accept) {
    reverse_momenta(trial);
    trial.time = state.time;
    state = std::move(trial);
    label = forward ? Endpoint::b : Endpoint::a;
  }
  return {path,ratio,accept};
}

enum class Pairing { independent, paired };
struct Blocks {
  std::size_t count;
  Pairing pairing = Pairing::independent;
  double minimum_overlap = 0;
};

struct Direction {
  Estimate jarzynski; // oriented as f_B - f_A for BOTH directions
  double dissipation;
  double exponential_effective, bennett_effective; // weight concentration only
};

struct WorkStatistics {
  Estimate bennett;
  Direction forward, reverse;
  double overlap, weakest_overlap;
};

namespace detail {

inline Values leaving_out(Series work, std::size_t block, std::size_t count) {
  const auto n = work.size()/count;
  const auto prefix = work.first(n*block), suffix = work.subspan(n*(block+1));
  Values out;
  out.reserve(work.size()-n);
  out.insert(out.end(),prefix.begin(),prefix.end());
  out.insert(out.end(),suffix.begin(),suffix.end());
  return out;
}

inline Direction direction(Series work, Estimate one_sided, double delta, double log_ratio) {
  const double base = *std::min_element(work.begin(),work.end());
  long double sum = 0, exp_w = 0, exp_w2 = 0, bar_w = 0, bar_w2 = 0;
  for (double w : work) {
    const double e = std::exp(base-w);
    const double b = sampling::detail::fermi(w-delta+log_ratio);
    exp_w += e;
    exp_w2 += e*e;
    bar_w += b;
    bar_w2 += b*b;
    sum += w;
  }
  return {one_sided,checked(sum/work.size()-delta),checked(exp_w*exp_w/exp_w2),checked(bar_w*bar_w/bar_w2)};
}

} // namespace detail

// Raw, signed reduced work in each direction. Independent block ensembles
// contribute additive variances. Paired blocks must be removed together.
inline WorkStatistics path_bar(Series forward, Series reverse, Blocks blocks) {
  const auto n = blocks.count;
  if (n < 2 || forward.size() < n || reverse.size() < n || forward.size()%n || reverse.size()%n ||
      !(blocks.minimum_overlap >= 0 && std::isfinite(blocks.minimum_overlap)) ||
      (blocks.pairing != Pairing::independent && blocks.pairing != Pairing::paired))
    throw std::invalid_argument("switching: need complete blocks and valid overlap settings");
  // A constant energy shift between endpoints translates the work laws in
  // opposite directions. Center once for all fits so that the BAR root and
  // the spread of block estimates are resolved at the scale of fluctuations.
  sampling::detail::valid(forward);
  sampling::detail::valid(reverse);
  const auto [fmin,fmax] = std::minmax_element(forward.begin(),forward.end());
  const auto [rmin,rmax] = std::minmax_element(reverse.begin(),reverse.end());
  // Choose the nearest endpoint to zero if the whole range is displaced.
  // A single high-work outlier must never swamp the central fluctuations.
  const double shift = std::clamp(0.,std::min(*fmin,-*rmax),std::max(*fmax,-*rmin));
  Values centered_f(forward.begin(),forward.end()), centered_r(reverse.begin(),reverse.end());
  for (double& x : centered_f) x -= shift;
  for (double& x : centered_r) x += shift;
  forward = centered_f;
  reverse = centered_r;
  double weakest = std::numeric_limits<double>::infinity();
  const auto fit = [&](Series a, Series b) {
    const auto result = sampling::bar(a,b);
    if (result.overlap < blocks.minimum_overlap)
      throw std::domain_error("switching: insufficient path overlap");
    weakest = std::min(weakest,result.overlap);
    return result;
  };
  const auto full = fit(forward,reverse);
  exchange::detail::Scatter jf, jr, one, two;
  for (std::size_t block = 0; block < n; ++block) {
    const auto a = detail::leaving_out(forward,block,n);
    const auto b = detail::leaving_out(reverse,block,n);
    jf.add(sampling::exponential_average(a));
    jr.add(-sampling::exponential_average(b));
    if (blocks.pairing == Pairing::paired) one.add(fit(a,b).delta);
    else {
      one.add(fit(a,reverse).delta);
      two.add(fit(forward,b).delta);
    }
  }
  auto bar = one.jackknife(full.delta);
  if (blocks.pairing == Pairing::independent)
    bar.standard_error = detail::checked(std::hypot(bar.standard_error,two.jackknife(full.delta).standard_error));
  const double m = std::log(double(forward.size())/reverse.size());
  auto a = detail::direction(forward,jf.jackknife(sampling::exponential_average(forward)),full.delta,m);
  auto b = detail::direction(reverse,jr.jackknife(-sampling::exponential_average(reverse)),-full.delta,-m);
  for (auto* estimate : {&bar,&a.jarzynski,&b.jarzynski})
    estimate->value = detail::checked(static_cast<long double>(shift)+estimate->value);
  return {bar,a,b,full.overlap,weakest};
}

} // namespace molecular_science::exchange::switching
