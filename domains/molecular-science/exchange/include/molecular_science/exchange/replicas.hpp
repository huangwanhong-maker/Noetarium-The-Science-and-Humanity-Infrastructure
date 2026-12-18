// Temperature replica exchange with a common potential in kJ/mol.
// Temperature slots are fixed. Walkers exchange states and scaled velocities.
#pragma once

#include <molecular_science/dynamics/integrate.hpp>
#include <molecular_science/exchange/statistics.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::exchange {

struct Edge {
  std::size_t attempts = 0, accepted = 0;
  double acceptance() const { return attempts ? static_cast<double>(accepted)/attempts : 0.; }
};

struct Walker {
  std::size_t cold_samples = 0, hot_samples = 0;
  std::size_t round_trips = 0, completed_sweeps = 0;
  double mean_trip_sweeps() const { return round_trips ? static_cast<double>(completed_sweeps)/round_trips : 0.; }
};

struct Frame {
  std::size_t sweep;
  Values potential, kinetic;
  std::vector<std::size_t> walker;  // post-exchange walker id at each temperature
};

class Ladder {
 public:
  Ladder(Values kelvin, std::vector<dynamics::State> states, bool fix_momentum = false)
      : kelvin_(std::move(kelvin)), states_(std::move(states)), fix_momentum_(fix_momentum) {
    detail::temperatures(kelvin_);
    const auto k = kelvin_.size();
    if (states_.size() != k) throw std::invalid_argument("exchange: need one state per temperature");
    for (auto& s : states_) {
      s.validate();
      if (s.masses != states_.front().masses || s.time != states_.front().time)
        throw std::invalid_argument("exchange: inconsistent masses or replica times");
      if (fix_momentum_) {
        if (s.x.size() < 2) throw std::invalid_argument("exchange: need two particles to remove drift");
        dynamics::remove_drift(s);
        s.validate();
      }
    }
    labels_.resize(k);
    std::iota(labels_.begin(),labels_.end(),std::size_t{0});
    reset_statistics();
  }

  template<class Rng>
  static Ladder from_positions(Values kelvin, const geometry::Positions& x, const Values& masses,
                               Rng& rng, bool fix_momentum = false) {
    detail::temperatures(kelvin);
    geometry::validate(x,masses);
    std::vector<dynamics::State> start;
    start.reserve(kelvin.size());
    for (double t : kelvin)
      start.push_back({x,dynamics::maxwell(masses,t,rng,fix_momentum),masses});
    return Ladder(std::move(kelvin),std::move(start),fix_momentum);
  }

  const dynamics::State& at(std::size_t slot) const { return states_.at(slot); }
  const Values& temperatures() const { return kelvin_; }
  const std::vector<std::size_t>& labels() const { return labels_; }
  const std::vector<Edge>& edges() const { return edges_; }
  const std::vector<Walker>& walkers() const { return visits_; }
  std::size_t sweeps() const { return sweeps_; }

  // Retain state, walker identities and even/odd schedule across burn-in.
  void reset_statistics() {
    sweeps_ = 0;
    edges_.assign(kelvin_.size()-1,{});
    visits_.assign(kelvin_.size(),{});
    progress_.assign(kelvin_.size(),{});
    endpoints();
  }

  // Unconstrained BAOAB propagation at each fixed temperature, then one
  // even or odd set of disjoint nearest-neighbour exchange proposals.
  template<class Force, class Rng>
  Frame sweep(Force&& field, double dt, std::size_t steps, double friction, Rng& rng) {
    if (!steps || !(dt > 0 && friction > 0 && std::isfinite(dt*friction) && dt*friction > 0))
      throw std::invalid_argument("exchange: need positive steps, timestep and Langevin friction");
    auto next = states_;
    Values u(next.size());
    for (std::size_t i = 0; i < next.size(); ++i) {
      const dynamics::Bath bath{kelvin_[i],friction,fix_momentum_};
      u[i] = dynamics::langevin(next[i],field,dt,steps,bath,rng).potential;
      if (!(next[i].time > states_[i].time && std::isfinite(next[i].time)))
        throw std::range_error("exchange: unresolved integration time");
    }
    return propose(std::move(next),std::move(u),rng);
  }

  // Pure exchange kernel for fixed configurations. Re-evaluate the field to
  // keep energies tied to the current slots. This alone cannot explore new x.
  template<class Force, class Rng>
  Frame exchange_only(Force&& field, Rng& rng) {
    Values u;
    u.reserve(states_.size());
    for (const auto& s : states_) {
      const auto e = field(s.x);
      geometry::check(e,s.x.size());
      u.push_back(e.energy);
    }
    return propose(states_,std::move(u),rng);
  }

 private:
  struct Progress {
    bool started = false, reached_hot = false;
    std::size_t start = 0;
  };

  Values kelvin_;
  std::vector<dynamics::State> states_;
  bool fix_momentum_;
  std::vector<std::size_t> labels_;
  std::vector<Edge> edges_;
  std::vector<Walker> visits_;
  std::vector<Progress> progress_;
  std::size_t sweeps_ = 0, parity_ = 0;

  void endpoints() {
    const auto cold = labels_.front(), hot = labels_.back();
    auto& p = progress_[cold];
    auto& v = visits_[cold];
    ++v.cold_samples;
    ++visits_[hot].hot_samples;
    if (p.reached_hot) {
      ++v.round_trips;
      v.completed_sweeps += sweeps_-p.start;
    }
    if (!p.started || p.reached_hot) p = {true,false,sweeps_};
    if (progress_[hot].started) progress_[hot].reached_hot = true;
  }

  template<class Rng>
  Frame propose(std::vector<dynamics::State> next, Values u, Rng& rng) {
    const auto k = kelvin_.size();
    auto labels = labels_;
    auto edges = edges_;
    for (std::size_t i = parity_; i+1 < k; i += 2) {
      const std::size_t j = i+1;
      ++edges[i].attempts;
      const double beta_i = 1/(geometry::gas_constant*kelvin_[i]);
      const double beta_j = 1/(geometry::gas_constant*kelvin_[j]);
      const double log_ratio = (beta_i-beta_j)*(u[i]-u[j]);
      if (!std::isfinite(log_ratio)) throw std::range_error("exchange: unresolved swap ratio");
      if (log_ratio < 0 && std::log(std::uniform_real_distribution<double>(0,1)(rng)) >= log_ratio) continue;
      // The two velocity Jacobians cancel. Each walker's K/(RT) is invariant.
      const double scale = std::sqrt(kelvin_[j])/std::sqrt(kelvin_[i]);
      if (!std::isfinite(scale)) throw std::range_error("exchange: unresolved velocity scale");
      std::swap(next[i],next[j]);
      std::swap(labels[i],labels[j]);
      std::swap(u[i],u[j]);
      for (auto& v : next[i].v) v /= scale;
      for (auto& v : next[j].v) v *= scale;
      ++edges[i].accepted;
    }
    Values kinetic(k);
    for (std::size_t i = 0; i < k; ++i) {
      kinetic[i] = dynamics::kinetic(next[i]);
      if (!std::isfinite(kinetic[i])) throw std::range_error("exchange: nonfinite kinetic energy");
    }
    Frame frame{sweeps_+1,std::move(u),std::move(kinetic),labels};
    states_.swap(next);
    labels_.swap(labels);
    edges_.swap(edges);
    ++sweeps_;
    if (k > 2) parity_ = 1-parity_;
    endpoints();
    return frame;
  }
};

} // namespace molecular_science::exchange
