// Finite visit design. A source keeps one sky location and distance for
// every visit. Only the recovery trials are conditionally independent.
#pragma once
#include <astronomy/localization/posterior.hpp>
#include <bit>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::localization {
struct Visit {
  Coverage footprint;
  double horizon;        // same units as radial map. +infinity for a sky-only visit
  double efficiency = 1; // conditional on being in reach
  unsigned slot = 0;     // at most one visit per slot in the optimizer
};
struct Plan {
  Index visits;
  Bounds detection;
  double optimistic; // maximum achievable upper endpoint, possibly for another plan
  std::size_t enumerated;
};

class Campaign {
  // Integrate once over disjoint visibility patterns. A mask contains
  // every visit that reaches a source, prior to random recovery losses.
  std::map<Index, long double> known_, far_, near_;
  std::vector<double> efficiencies_;
  std::map<unsigned, Index> slots_;
  Index full_ = 0;
  struct Event {
    Index position, flip;
  };
  double tail(Index visible, unsigned required) const {
    if (required == 0) return 1;
    if (static_cast<unsigned>(std::popcount(visible)) < required) return 0;
    double pmf[65]{1.};
    while (visible) {
      double p = efficiencies_[std::countr_zero(visible)];
      visible &= visible - 1;
      // State "required" is absorbing. Direct upper-tail recursion
      // avoids subtracting a large failure probability from one.
      pmf[required] += p * pmf[required - 1];
      for (unsigned j = required - 1; j > 0; --j)
        pmf[j] = pmf[j] * (1 - p) + pmf[j - 1] * p;
      pmf[0] *= 1 - p;
    }
    return std::clamp(pmf[required], 0., 1.);
  }

public:
  Campaign(const Posterior& posterior, std::span<const Visit> choices) {
    if (choices.empty() || choices.size() > 64) throw std::invalid_argument("campaign supports 1 through 64 visits");
    std::vector<Event> events;
    Index always = 0;
    std::map<double, Index> horizons;
    for (std::size_t i = 0; i < choices.size(); ++i) {
      auto bit = Index{1} << i;
      auto& v = choices[i];
      if (!(v.horizon > 0 && v.efficiency >= 0 && v.efficiency <= 1))
        throw std::invalid_argument("invalid visit sensitivity");
      if (std::isinf(v.horizon))
        always |= bit;
      else
        horizons[v.horizon] |= bit;
      efficiencies_.push_back(v.efficiency);
      slots_[v.slot] |= bit;
      full_ |= bit;
      for (auto r : v.footprint.ranges()) {
        events.push_back({r.lo, bit});
        events.push_back({r.hi, bit});
      }
    }
    std::sort(events.begin(), events.end(), [](auto a, auto b) { return a.position < b.position; });
    auto it = events.begin();
    Index visible = 0;
    for (const auto& t : posterior.tiles()) {
      auto [lo, hi] = t.cell.range();
      while (lo < hi) {
        while (it != events.end() && it->position == lo) {
          visible ^= it->flip;
          ++it;
        }
        auto next = it == events.end() ? hi : std::min(hi, it->position);
        if (visible && t.density > 0) {
          const auto mass = static_cast<double>(next - lo) * pixel_area * t.density;
          if (t.distance) {
            double start = 0;
            auto mask = visible;
            for (auto [r, bits] : horizons) {
              if (!(mask & bits)) continue;
              known_[mask] += mass * t.distance->probability(start, r);
              start = r;
              mask &= ~bits;
            }
            if (mask) known_[mask] += mass * t.distance->probability(start, std::numeric_limits<double>::infinity());
          } else {
            far_[visible & always] += mass;
            near_[visible] += mass;
          }
        }
        lo = next;
      }
    }
  }

  // Can also score a counterfactual selection with a different slot rule.
  Bounds evaluate(Index selected, unsigned required = 1) const {
    if (selected & ~full_) throw std::invalid_argument("unknown visit index");
    if (!required) return {1., 1.};
    auto probability = [&](const auto& bins) {
      long double p = 0;
      for (auto [mask, mass] : bins)
        p += mass * tail(mask & selected, required);
      return p;
    };
    const auto p = probability(known_);
    return {std::clamp(double(p + probability(far_)), 0., 1.), std::clamp(double(p + probability(near_)), 0., 1.)};
  }

  // Exact finite search including empty slots. Minimize the number of
  // visits in an exact tie, then select the lowest integer mask.
  Plan optimize(unsigned budget, unsigned required = 1, std::span<const std::pair<unsigned, unsigned>> conflicts = {},
                std::size_t max_plans = 1000000) const {
    std::vector<Index> forbid(efficiencies_.size());
    for (auto [i, j] : conflicts) {
      if (i >= forbid.size() || j >= forbid.size() || i == j) throw std::invalid_argument("invalid incompatible visits");
      forbid[i] |= Index{1} << j;
      forbid[j] |= Index{1} << i;
    }
    Plan best{};
    auto search = [&](auto&& recur, auto slot, Index chosen, Index excluded, unsigned room) -> void {
      if (!room || slot == slots_.end()) {
        if (best.enumerated >= max_plans) throw std::length_error("campaign search limit");
        auto score = evaluate(chosen, required);
        ++best.enumerated;
        best.optimistic = std::max(best.optimistic, score.upper);
        if (score.lower > best.detection.lower ||
            (score.lower == best.detection.lower &&
             std::pair{std::popcount(chosen), chosen} < std::pair{std::popcount(best.visits), best.visits})) {
          best.visits = chosen;
          best.detection = score;
        }
        return;
      }
      auto possible = slot->second & ~excluded;
      ++slot;
      recur(recur, slot, chosen, excluded, room);
      while (possible) {
        const auto i = std::countr_zero(possible);
        possible &= possible - 1;
        recur(recur, slot, chosen | (Index{1} << i), excluded | forbid[i], room - 1);
      }
    };
    search(search, slots_.begin(), 0, 0, budget);
    if (best.visits == 0) best.detection = evaluate(0, required);
    return best;
  }
};
} // namespace astronomy::localization
