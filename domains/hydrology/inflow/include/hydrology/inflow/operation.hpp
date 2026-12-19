#pragma once

#include <hydrology/inflow/forecast.hpp>
#include <hydrology/water_security.hpp>

namespace hydrology::inflow {

using water_security::Reservoir;
using water_security::Service;
using water_security::Step;

struct Needs {
  double demand_m3, environmental_m3 = 0, evaporation_m3 = 0;
};

struct Criteria {
  double downstream_weight = 1;
  double terminal_target_m3 = 0, terminal_weight = 0;
};

struct Risk {
  double mix = 0;        // weight of the conditional upper tail
  double tail_mass = .1; // probability, not a quantile level
};

namespace detail {
inline void check(const Reservoir& r) {
  if (!valid(r.capacity_m3) || r.capacity_m3 == 0 || !valid(r.initial_m3) || r.initial_m3 > r.capacity_m3 ||
      !valid(r.reserve_m3) || r.reserve_m3 > r.capacity_m3 || !(r.leakage_fraction >= 0 && r.leakage_fraction < 1) ||
      !(r.withdrawal_limit_m3 >= 0))
    throw std::invalid_argument("inflow: invalid storage or delivery constraints");
}
inline void check(Needs n) {
  if (!valid(n.demand_m3) || !valid(n.environmental_m3) || !valid(n.evaporation_m3))
    throw std::invalid_argument("inflow: need finite nonnegative requirements");
}
inline void check(Risk r) {
  if (!(r.mix >= 0 && r.mix <= 1 && r.tail_mass > 0 && r.tail_mass <= 1))
    throw std::invalid_argument("inflow: need mix in [0,1] and upper tail mass in (0,1]");
}

struct Atom {
  double loss, probability;
};
inline double conditional(std::vector<Atom>& x, Risk r, long double total) {
  long double expected = 0;
  for (auto a : x)
    expected += (a.probability / total) * a.loss;
  if (r.mix == 0 || r.tail_mass == 1) return number(expected);
  std::sort(x.begin(), x.end(), [](auto a, auto b) { return a.loss > b.loss; });
  long double tail = 0, left = r.tail_mass;
  for (auto a : x) {
    const long double take = std::min(left, a.probability / total);
    tail += take / r.tail_mass * a.loss;
    left -= take;
    if (left <= 0) break;
  }
  return number((1 - r.mix) * expected + r.mix * tail);
}

// Same priority as water_security::simulate. Requests here are caps
// decided *before* inflow. The realized delivery can be smaller still.
inline Step ledger(const Reservoir& r, Needs n, double storage, double q, double cap) {
  const long double start = static_cast<long double>(storage) + q;
  const double evap = number(std::min<long double>(start, n.evaporation_m3));
  const long double remaining = std::max(0.L, start - evap);
  const double environment = number(std::min<long double>(remaining, n.environmental_m3));
  const long double usable = std::max(0.L, remaining - environment - r.reserve_m3);
  const long double limit = std::min<long double>(usable, r.withdrawal_limit_m3);
  const long double efficiency = 1.L - r.leakage_fraction;
  const double possible = number(std::min<long double>(n.demand_m3, limit * efficiency));
  const double delivered = std::min(possible, cap * n.demand_m3);
  const double take = number(std::min(limit, delivered / efficiency));
  const long double rest = std::max(0.L, remaining - environment - take);
  return {number(std::min<long double>(rest, r.capacity_m3)),
          evap,
          environment,
          take,
          std::max(0., take - delivered),
          delivered,
          n.demand_m3 - delivered,
          possible - delivered,
          number(std::max(0.L, rest - r.capacity_m3))};
}
inline double deficit(double target, double actual) {
  const double d = actual < target ? (target - actual) / target : 0.;
  return d * d;
}
inline double loss(Needs n, const Step& s, const Criteria& c) {
  return deficit(n.demand_m3, s.delivered_m3) + c.downstream_weight * deficit(n.environmental_m3, s.environmental_m3);
}
} // namespace detail

inline Step allocate(const Reservoir& plant, Needs needs, double storage_m3, double inflow_m3, double fraction) {
  detail::check(plant);
  detail::check(needs);
  if (!detail::valid(storage_m3) || storage_m3 > plant.capacity_m3 || !detail::valid(inflow_m3) ||
      !(fraction >= 0 && fraction <= 1))
    throw std::invalid_argument("inflow: invalid state or request");
  return detail::ledger(plant, needs, storage_m3, inflow_m3, fraction);
}

// Conditional risk of a list of losses with this forecast's branch weights.
// A partial atom at the upper-tail boundary counts only its required mass.
inline double risk_value(std::span<const Branch> distribution, std::span<const double> loss, Risk risk) {
  detail::check(risk);
  auto total = detail::mass(distribution);
  if (loss.size() != distribution.size()) throw std::invalid_argument("inflow: mismatched losses");
  std::vector<detail::Atom> values;
  for (std::size_t i = 0; i < loss.size(); i++) {
    if (!std::isfinite(loss[i])) throw std::invalid_argument("inflow: nonfinite loss");
    values.push_back({loss[i], distribution[i].probability});
  }
  return detail::conditional(values, risk, total);
}

struct Decision {
  double fraction; // fraction of user demand authorized, before observing inflow
  double value;    // Bellman loss with the commitment
  double preview;  // would be attainable with this step's inflow revealed
};

// Finite-horizon stochastic control over one seasonal cycle. A policy
// may be reused in later cycles, always carrying physical storage forward.
class Policy {
  Reservoir plant_;
  Seasonal law_;
  std::vector<Needs> needs_;
  Criteria objective_;
  Risk risk_;
  std::size_t intervals_;
  std::vector<double> actions_;
  // At each t, a value surface indexed by previous regime and storage node.
  std::vector<std::vector<double>> cost_;
  double terminal(double s) const {
    return objective_.terminal_weight * detail::deficit(objective_.terminal_target_m3, s);
  }
  double continuation(std::size_t t, std::size_t state, double storage) const {
    if (t == needs_.size()) return terminal(storage);
    const double x = (storage / plant_.capacity_m3) * intervals_;
    const auto low = std::min(static_cast<std::size_t>(x), intervals_ - 1);
    const auto index = state * (intervals_ + 1) + low;
    return std::lerp(cost_[t][index], cost_[t][index + 1], x - low);
  }
  Decision solve(std::size_t t, std::size_t state, double storage, bool preview) const {
    const auto& f = law_.row(t, state);
    const auto n = needs_[t];
    const auto total = detail::mass(f);
    std::vector<detail::Atom> work(f.size()), perfect;
    if (preview) perfect.resize(f.size());
    Decision result{0, std::numeric_limits<double>::infinity(), 0};
    for (const auto cap : actions_) {
      for (std::size_t j = 0; j < f.size(); j++) {
        const auto& branch = f[j];
        const auto s = detail::ledger(plant_, n, storage, branch.inflow_m3, cap);
        double penalty = detail::loss(n, s, objective_) + continuation(t + 1, branch.next, s.end_m3);
        if (!std::isfinite(penalty)) throw std::overflow_error("inflow: unrepresentable continuation loss");
        work[j] = {penalty, branch.probability};
        if (preview && (cap == actions_.front() || penalty < perfect[j].loss)) perfect[j] = work[j];
      }
      const double value = detail::conditional(work, risk_, total);
      if (value < result.value) {
        result.fraction = cap;
        result.value = value;
      }
    }
    if (preview) result.preview = detail::conditional(perfect, risk_, total);
    return result;
  }

public:
  Policy(Reservoir plant, Seasonal law, std::vector<Needs> needs, std::vector<double> fractions, std::size_t intervals,
         Criteria objective = {}, Risk risk = {})
      : plant_(plant), law_(std::move(law)), needs_(std::move(needs)), objective_(objective), risk_(risk),
        intervals_(intervals), actions_(std::move(fractions)) {
    detail::check(plant_);
    detail::check(risk_);
    for (auto n : needs_)
      detail::check(n);
    if (needs_.size() != law_.periods() || actions_.empty() || !intervals_ ||
        !detail::valid(objective_.downstream_weight) || !detail::valid(objective_.terminal_target_m3) ||
        objective_.terminal_target_m3 > plant_.capacity_m3 || !detail::valid(objective_.terminal_weight))
      throw std::invalid_argument("inflow: invalid schedule, grid or objective");
    for (double a : actions_)
      if (!(a >= 0 && a <= 1)) throw std::invalid_argument("inflow: request fractions in [0,1] required");
    // On ties the least restrictive action is preferred.
    std::sort(actions_.rbegin(), actions_.rend());
    if (intervals_ >= std::vector<double>().max_size() / law_.states()) throw std::length_error("inflow: grid too large");
    cost_.resize(needs_.size());
    for (std::size_t t = needs_.size(); t-- > 0;) {
      cost_[t].resize((intervals_ + 1) * law_.states());
      for (std::size_t state = 0; state < law_.states(); state++)
        for (std::size_t node = 0; node <= intervals_; node++) {
          const double s = plant_.capacity_m3 * (static_cast<double>(node) / intervals_);
          cost_[t][state * (intervals_ + 1) + node] = solve(t, state, s, false).value;
        }
    }
  }
  // Reoptimize at the continuous realized storage. Only future cost is
  // interpolated. The actual inventory is never projected to a grid.
  Decision choose(std::size_t t, double storage_m3, double previous_m3) const {
    if (!detail::valid(storage_m3) || storage_m3 > plant_.capacity_m3)
      throw std::invalid_argument("inflow: storage outside capacity");
    return solve(t, law_.previous(t, previous_m3), storage_m3, true);
  }
  const Reservoir& plant() const { return plant_; }
  const Seasonal& law() const { return law_; }
  const Criteria& objective() const { return objective_; }
  Needs needs(std::size_t t) const { return needs_.at(t); }
  double terminal_loss(double storage_m3) const {
    if (!detail::valid(storage_m3) || storage_m3 > plant_.capacity_m3)
      throw std::invalid_argument("inflow: storage outside capacity");
    return terminal(storage_m3);
  }
};

struct Record {
  Decision decision;
  Score forecast;
  Step actual;
  double loss, terminal_loss;
};

struct Trial {
  std::vector<Record> records;
  Service supply, environment;
  double water_error_m3, mean_crps_m3, loss;
};

// Chronological replay starting at phase 0. The yearly boundary charges
// the terminal objective but does not refill or otherwise reset the pool.
inline Trial replay(const Policy& policy, double previous_m3, std::span<const double> observed) {
  const auto& r = policy.plant();
  const auto& law = policy.law();
  if (observed.empty() || observed.size() % law.periods() != 0)
    throw std::invalid_argument("inflow: need complete evaluation cycles");
  Trial out;
  double storage = r.initial_m3;
  long double budget = storage, crps = 0, loss = 0;
  std::vector<double> demands, delivered, targets, released;
  for (std::size_t i = 0; i < observed.size(); i++) {
    const auto t = i % law.periods();
    const auto decision = policy.choose(t, storage, previous_m3);
    const auto n = policy.needs(t);
    const auto forecast = score(law.forecast(t, previous_m3), observed[i]);
    const auto s = allocate(r, n, storage, observed[i], decision.fraction);
    const double penalty = detail::loss(n, s, policy.objective());
    const double boundary = t + 1 == law.periods() ? policy.terminal_loss(s.end_m3) : 0;
    loss += penalty;
    loss += boundary;
    crps += forecast.crps_m3;
    budget += static_cast<long double>(observed[i]) - s.evaporation_m3 - s.environmental_m3 - s.delivered_m3 -
              s.leakage_m3 - s.spill_m3;
    storage = s.end_m3;
    previous_m3 = observed[i];
    out.records.push_back({decision, forecast, s, penalty, boundary});
    demands.push_back(n.demand_m3);
    delivered.push_back(s.delivered_m3);
    targets.push_back(n.environmental_m3);
    released.push_back(s.environmental_m3);
  }
  out.mean_crps_m3 = detail::number(crps / observed.size());
  out.loss = detail::number(loss);
  out.water_error_m3 = detail::number(budget - storage);
  out.supply = water_security::assess(demands, delivered);
  out.environment = water_security::assess(targets, released);
  return out;
}

} // namespace hydrology::inflow
