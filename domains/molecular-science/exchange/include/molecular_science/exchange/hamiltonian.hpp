// Hamiltonian exchange, exact small-ladder assignments and canonical local HMC.
#pragma once

#include <molecular_science/dynamics/integrate.hpp>
#include <molecular_science/exchange/statistics.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::exchange::hamiltonian {

using Matrix = std::vector<Values>;
using Permutation = std::vector<std::size_t>;

namespace detail {

inline void square(const Matrix& u) {
  if (u.size() < 2) throw std::invalid_argument("Hamiltonian exchange: need at least two slots");
  for (const auto& row : u) {
    if (row.size() != u.size()) throw std::invalid_argument("Hamiltonian exchange: nonsquare reduced energies");
    sampling::detail::valid(row);
  }
}

inline double checked(long double x) {
  if (!(std::abs(x) <= std::numeric_limits<double>::max()))
    throw std::range_error("Hamiltonian exchange: unresolved energy or observable");
  return static_cast<double>(x);
}

inline double log_swap(const Matrix& u, std::size_t i, std::size_t j) {
  return checked((static_cast<long double>(u[i][i])-u[i][j])+
                 (static_cast<long double>(u[j][j])-u[j][i]));
}

template<class Rng>
bool accept(double log_ratio, Rng& rng) {
  return log_ratio >= 0 || std::log1p(-std::uniform_real_distribution<double>{}(rng)) <= log_ratio;
}

} // namespace detail

// u[i][j] = U_i(x_j)/(R*T_i). The current assignment is the diagonal.
inline double swap_log_ratio(const Matrix& u, std::size_t i, std::size_t j) {
  detail::square(u);
  if (i >= u.size() || j >= u.size() || i == j) throw std::invalid_argument("Hamiltonian exchange: invalid pair");
  return detail::log_swap(u,i,j);
}

// The conditional probability of a permutation p is proportional to
// exp(-sum_i u[i][p[i]]). Solve its weighted assignment problem by subset DP.
// Each subset stores a minimum cost and a partition sum relative to that
// minimum. This preserves multiplicities even with very large energy gaps.
class Assignments {
 public:
  static constexpr std::size_t maximum_size = 20;

  explicit Assignments(const Matrix& u) : k_(u.size()) {
    detail::square(u);
    if (k_ > maximum_size) throw std::invalid_argument("Hamiltonian exchange: exact assignment limit exceeded");
    cost_.resize(k_,std::vector<long double>(k_));
    // Row and column shifts leave every permutation probability invariant.
    for (std::size_t i = 0; i < k_; ++i) {
      const long double low = *std::min_element(u[i].begin(),u[i].end());
      for (std::size_t j = 0; j < k_; ++j) cost_[i][j] = u[i][j]-low;
    }
    for (std::size_t j = 0; j < k_; ++j) {
      long double low = cost_[0][j];
      for (std::size_t i = 1; i < k_; ++i) low = std::min(low,cost_[i][j]);
      for (auto& row : cost_) row[j] -= low;
    }
    table_.resize(std::size_t{1} << k_);
    table_[0] = {0,1};
    for (std::size_t mask = 1; mask < table_.size(); ++mask) {
      auto& node = table_[mask];
      node.minimum = std::numeric_limits<long double>::infinity();
      choices(mask,[&](std::size_t, std::size_t, long double energy) {
        node.minimum = std::min(node.minimum,energy);
      });
      choices(mask,[&](std::size_t, std::size_t child, long double energy) {
        node.sum += std::exp(node.minimum-energy)*table_[child].sum;
      });
      if (!(std::isfinite(node.minimum) && std::isfinite(node.sum) && node.sum >= 1))
        throw std::range_error("Hamiltonian exchange: unresolved assignment costs");
    }
  }

  std::size_t size() const { return k_; }

  double log_probability(const Permutation& p) const {
    if (p.size() != k_) throw std::invalid_argument("Hamiltonian exchange: permutation size");
    std::size_t mask = table_.size()-1;
    long double logp = -std::log(table_.back().sum);
    for (std::size_t i = 0; i < k_; ++i) {
      const auto j = p[i];
      if (j >= k_ || !(mask & bit(j))) throw std::invalid_argument("Hamiltonian exchange: invalid permutation");
      const auto child = mask^bit(j);
      logp += table_[mask].minimum-(cost_[i][j]+table_[child].minimum);
      mask = child;
    }
    return detail::checked(logp);
  }

  template<class Rng>
  Permutation draw(Rng& rng) const {
    Permutation p(k_);
    std::size_t mask = table_.size()-1;
    for (auto& selected : p) {
      long double target = std::uniform_real_distribution<long double>{}(rng)*table_[mask].sum;
      // At roundoff on an end point retain the last positive-weight choice.
      choices(mask,[&](std::size_t j, std::size_t child, long double energy) {
        if (target < 0) return;
        const auto weight = std::exp(table_[mask].minimum-energy)*table_[child].sum;
        if (weight > 0) selected = j;
        target -= weight;
      });
      mask ^= bit(selected);
    }
    return p;
  }

  // Forward propagation of subset probabilities yields P(p[i] == j).
  Matrix marginals() const {
    Matrix result(k_,Values(k_));
    std::vector<long double> reach(table_.size());
    reach.back() = 1;
    for (std::size_t mask = table_.size()-1; mask > 0; --mask) {
      if (reach[mask] == 0) continue;
      const auto i = k_-std::popcount(mask);
      choices(mask,[&](std::size_t j, std::size_t child, long double energy) {
        const auto flow = reach[mask]*(std::exp(table_[mask].minimum-energy)*table_[child].sum/table_[mask].sum);
        result[i][j] += static_cast<double>(flow);
        reach[child] += flow;
      });
    }
    return result;
  }

  // Rao-Blackwellized slot observables conditional on the unordered configurations.
  Values conditional_means(Series y) const {
    if (y.size() != k_) throw std::invalid_argument("Hamiltonian exchange: observable count");
    sampling::detail::valid(y);
    Values result;
    for (const auto& row : marginals()) {
      long double mean = 0;
      for (std::size_t j = 0; j < k_; ++j) mean += static_cast<long double>(row[j])*y[j];
      result.push_back(detail::checked(mean));
    }
    return result;
  }

 private:
  struct Node { long double minimum = 0, sum = 0; };
  std::size_t k_;
  std::vector<std::vector<long double>> cost_;
  std::vector<Node> table_;

  static constexpr std::size_t bit(std::size_t j) { return std::size_t{1} << j; }

  template<class F>
  void choices(std::size_t mask, F visitor) const {
    const auto i = k_-std::popcount(mask);
    for (auto rest = mask; rest; rest &= rest-1) {
      const auto j = std::countr_zero(rest);
      const auto child = mask^bit(j);
      visitor(j,child,cost_[i][j]+table_[child].minimum);
    }
  }
};

struct Slot {
  double lambda, kelvin;
  double thermal_energy() const { return geometry::gas_constant*kelvin; }
  void validate() const {
    if (!(std::isfinite(lambda) && kelvin > 0 && std::isfinite(kelvin) && std::isfinite(1/thermal_energy())))
      throw std::invalid_argument("Hamiltonian exchange: invalid coupling or temperature");
  }
};

enum class Kernel { neighbors, conditional };
struct Hmc {
  double dt;
  std::size_t steps;
};
struct Decision {
  double log_ratio;
  bool accepted;
};
struct Swap {
  std::size_t left, right;
  Decision decision;
};
struct Frame {
  std::size_t sweep, evaluations;
  Permutation origin, walker; // pre-exchange slot and persistent walker at each final slot
  Matrix reduced;             // row i on every post-exchange configuration
  std::vector<Decision> local; // HMC decisions before assignment, in fixed slot order
  std::vector<Swap> swaps;     // disjoint neighbor proposals, empty for conditional assignment
};

class Ladder {
 public:
  Ladder(std::vector<Slot> slots, std::vector<dynamics::State> states)
      : slots_(std::move(slots)), states_(std::move(states)), labels_(slots_.size()) {
    if (slots_.size() < 2 || slots_.size() != states_.size())
      throw std::invalid_argument("Hamiltonian exchange: need one state per slot");
    for (const auto& slot : slots_) slot.validate();
    for (const auto& state : states_) {
      state.validate();
      if (state.time != states_.front().time || state.masses != states_.front().masses)
        throw std::invalid_argument("Hamiltonian exchange: masses and clocks must match");
    }
    std::iota(labels_.begin(),labels_.end(),std::size_t{0});
  }

  const std::vector<Slot>& slots() const { return slots_; }
  const dynamics::State& at(std::size_t i) const { return states_.at(i); }
  const Permutation& labels() const { return labels_; }
  std::size_t sweeps() const { return sweeps_; }

  // Pure assignment at fixed phase points, with temperature scaling of velocities.
  template<class Force, class Rng>
  Frame exchange_only(Force&& field, Kernel kernel, Rng& rng) {
    return update(field,nullptr,kernel,rng);
  }

  // Refresh velocities, make a Metropolized Verlet proposal within each
  // Hamiltonian, then update the assignment. State clocks remain fixed in MC.
  template<class Force, class Rng>
  Frame sweep(Force&& field, Hmc move, Kernel kernel, Rng& rng) {
    if (!(move.steps && move.dt/2 > 0 && std::isfinite(move.dt*move.steps)))
      throw std::invalid_argument("Hamiltonian exchange: invalid HMC trajectory");
    return update(field,&move,kernel,rng);
  }

 private:
  std::vector<Slot> slots_;
  std::vector<dynamics::State> states_;
  Permutation labels_;
  std::size_t sweeps_ = 0, parity_ = 0;

  template<class Force, class Rng>
  Frame update(Force& field, const Hmc* move, Kernel kernel, Rng& rng) {
    const auto k = slots_.size();
    if ((kernel != Kernel::neighbors && kernel != Kernel::conditional) ||
        (kernel == Kernel::conditional && k > Assignments::maximum_size))
      throw std::invalid_argument("Hamiltonian exchange: invalid or oversized kernel");
    const auto limit = std::numeric_limits<std::size_t>::max();
    if (k > limit/k || (move && move->steps > limit/k-k) || sweeps_ == limit)
      throw std::overflow_error("Hamiltonian exchange: counter overflow");
    auto next = states_;
    Matrix u(k,Values(k));
    Frame frame{sweeps_+1,0,Permutation(k),Permutation(k),Matrix(k,Values(k)),{},{}};
    if (move) {
      for (std::size_t i = 0; i < k; ++i) {
        const auto& slot = slots_[i];
        const auto evaluate = [&](const geometry::Positions& x) {
          ++frame.evaluations;
          return field(x,slot.lambda);
        };
        auto& state = next[i];
        state.v = dynamics::maxwell(state.masses,slot.kelvin,rng,false);
        auto trial = state;
        trial.time = 0;
        dynamics::Energy initial{};
        const auto observe = [&](std::size_t step, const dynamics::State&, const dynamics::Energy& e) {
          if (step == 0) initial = e;
        };
        const auto final = dynamics::verlet(trial,evaluate,dynamics::Step{move->dt},move->steps,observe);
        const auto log_ratio = detail::checked(((static_cast<long double>(initial.potential)-final.potential)+
                                              (static_cast<long double>(initial.kinetic)-final.kinetic))/slot.thermal_energy());
        const bool accepted = detail::accept(log_ratio,rng);
        frame.local.push_back({log_ratio,accepted});
        if (accepted) {
          for (auto& v : trial.v) v = -v;
          trial.time = state.time;
          state = std::move(trial);
        }
        u[i][i] = detail::checked((accepted ? final.potential : initial.potential)/slot.thermal_energy());
      }
    }
    // All accepted and rejected local moves are resolved before any
    // cross evaluation. The diagonal is already available after HMC.
    for (std::size_t i = 0; i < k; ++i) {
      for (std::size_t j = 0; j < k; ++j) {
        if (move && i == j) continue;
        const auto e = field(std::as_const(next[j].x),slots_[i].lambda);
        ++frame.evaluations;
        geometry::check(e,next[j].x.size());
        u[i][j] = detail::checked(e.energy/slots_[i].thermal_energy());
      }
    }
    if (kernel == Kernel::conditional) frame.origin = Assignments(u).draw(rng);
    else {
      std::iota(frame.origin.begin(),frame.origin.end(),std::size_t{0});
      for (std::size_t i = parity_; i+1 < k; i += 2) {
        const auto score = detail::log_swap(u,i,i+1);
        const bool accepted = detail::accept(score,rng);
        if (accepted) std::swap(frame.origin[i],frame.origin[i+1]);
        frame.swaps.push_back({i,i+1,{score,accepted}});
      }
    }
    std::vector<dynamics::State> assigned;
    assigned.reserve(k);
    for (std::size_t i = 0; i < k; ++i) {
      const auto j = frame.origin[i];
      auto& state = next[j];
      const double scale = std::sqrt(slots_[i].kelvin)/std::sqrt(slots_[j].kelvin);
      if (!(scale > 0 && std::isfinite(scale))) throw std::range_error("Hamiltonian exchange: velocity scale");
      for (auto& v : state.v) v *= scale;
      dynamics::kinetic(state);
      assigned.push_back(std::move(state));
      frame.walker[i] = labels_[j];
      for (std::size_t row = 0; row < k; ++row) frame.reduced[row][i] = u[row][j];
    }
    auto labels = frame.walker;
    labels_.swap(labels);
    states_.swap(assigned);
    ++sweeps_;
    if (kernel == Kernel::neighbors && k > 2) parity_ = 1-parity_;
    return frame;
  }
};

// One observable and one target reduced potential per saved configuration.
// Preserve post-exchange slot order and delete entire sweep blocks in MBAR.
class Samples {
 public:
  std::size_t sweeps() const { return count_; }

  void append(const Frame& frame, Series target, Series observable) {
    const auto k = frame.reduced.size();
    detail::square(frame.reduced);
    if ((count_ && k != u_.size()) || target.size() != k || observable.size() != k ||
        frame.sweep <= previous_ || (count_ >= 2 && frame.sweep-previous_ != stride_))
      throw std::invalid_argument("Hamiltonian exchange: inconsistent slots, observable or sweep spacing");
    sampling::detail::valid(target);
    sampling::detail::valid(observable);
    if (!count_) u_.resize(k);
    for (std::size_t i = 0; i < k; ++i)
      u_[i].insert(u_[i].end(),frame.reduced[i].begin(),frame.reduced[i].end());
    target_.insert(target_.end(),target.begin(),target.end());
    observable_.insert(observable_.end(),observable.begin(),observable.end());
    stride_ = frame.sweep-previous_;
    previous_ = frame.sweep;
    ++count_;
  }

  Multistate estimate(std::size_t sweeps_per_block, MbarOptions options = {}) const {
    return block_mbar(u_,target_,observable_,sweeps_per_block,options);
  }

 private:
  Matrix u_;
  Values target_, observable_;
  std::size_t count_ = 0, previous_ = 0, stride_ = 0;
};

} // namespace molecular_science::exchange::hamiltonian
