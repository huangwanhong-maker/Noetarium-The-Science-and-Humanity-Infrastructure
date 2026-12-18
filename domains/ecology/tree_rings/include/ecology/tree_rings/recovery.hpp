// Growth around externally declared episodes. Dates must come from an
// independent event definition, not the outcome being studied.
#pragma once
#include "chronology.hpp"
#include <calx/random/stream.hpp>

namespace ecology::tree_rings {
struct Spell {
  Years years;
  bool left_censored, right_censored;
};
inline std::vector<Spell> low_spells(Years years, std::span<const double> driver, double threshold) {
  detail::require(years.size() == driver.size() && std::isfinite(threshold), "tree_rings: invalid stress calendar");
  for (double v : driver)
    detail::require(!std::isinf(v), "tree_rings: infinite stress");
  std::vector<Spell> out;
  int n = static_cast<int>(driver.size());
  for (int i = 0; i < n;) {
    if (!(driver[i] <= threshold)) {
      ++i;
      continue;
    }
    const int first = i;
    while (i < n && driver[i] <= threshold)
      ++i;
    out.push_back({{years.first + first, years.first + (i - 1)},
                   first == 0 || std::isnan(driver[first - 1]),
                   i == n || std::isnan(driver[i])});
  }
  return out;
}
struct Settings {
  int before = 3, after = 3, horizon = 5, sustain = 2;
  double threshold = 1; // fraction of own pre-event mean
};
struct Response {
  std::string tree;
  double pre, event, post;
  double resistance, recovery, resilience, relative_resilience;
  std::vector<double> trajectory;         // event mean then post years, relative to pre
  std::optional<int> possible, confirmed; // earliest completion lags
};
struct Recovery {
  std::size_t observed = 0;                // observed at lag, regardless of previous gaps
  std::size_t confirmed = 0, possible = 0; // attained by lag
  double lower = missing, upper = missing;
};
struct Episode {
  Years years;
  std::size_t incomplete = 0, zero_base = 0, post_complete = 0;
  std::vector<Response> trees;
  std::vector<Recovery> by_lag; // element zero describes the end of post year 1
};

// End follow-up before a competing disturbance with observe_until. All
// later growth is unknown for this episode, even if rings are present.
inline Episode episode(const Stand& stand, Years event, Settings config = {}, std::optional<int> observe_until = {}) {
  detail::validate(stand);
  auto [before, after, horizon, sustain, threshold] = config;
  const int begin = detail::offset(stand.years, event);
  const int end = begin + static_cast<int>(event.size()); // exclusive offset
  const int stop = observe_until.value_or(stand.years.last);
  detail::require(before > 0 && before <= begin && after > 0 && horizon >= after && sustain > 0 && sustain <= horizon &&
                      threshold > 0 && std::isfinite(threshold) && stop >= event.last && stop <= stand.years.last,
                  "tree_rings: invalid event window, recovery level or censoring date");
  const int follow = std::min(stop - event.last, horizon);
  Episode out{event, 0, 0, 0, {}, std::vector<Recovery>(horizon)};
  for (const auto& tree : stand.trees) {
    std::span<const double> g = tree.growth;
    const auto pre = detail::mean(g.subspan(begin - before, before));
    const auto during = detail::mean(g.subspan(begin, event.size()));
    if (std::isnan(pre) || std::isnan(during)) {
      ++out.incomplete;
      continue;
    }
    if (pre == 0) {
      ++out.zero_base;
      continue;
    }
    const auto post = after <= follow ? detail::mean(g.subspan(end, after)) : missing;
    Response r{tree.id, pre, during, post, detail::checked(during / pre), missing, missing, missing, {}, {}, {}};
    if (!std::isnan(post)) {
      ++out.post_complete;
      if (during > 0) r.recovery = detail::checked(post / during);
      r.resilience = detail::checked(post / pre);
      r.relative_resilience = detail::checked((post - during) / pre);
    }
    r.trajectory.push_back(r.resistance);
    // Two sharp completions of a monotone run event. Every unknown can
    // be above the threshold, or every unknown can be below it.
    int best = 0, worst = 0;
    for (int j = 0; j < horizon; ++j) {
      auto& counts = out.by_lag[j];
      if (j < follow && !std::isnan(g[end + j])) {
        ++counts.observed;
        const auto ratio = detail::checked(g[end + j] / pre);
        r.trajectory.push_back(ratio);
        if (ratio >= threshold) {
          ++best;
          ++worst;
        } else
          best = worst = 0;
      } else {
        r.trajectory.push_back(missing);
        ++best;
        worst = 0;
      }
      if (best >= sustain && !r.possible) r.possible = j + 1;
      if (worst >= sustain && !r.confirmed) r.confirmed = j + 1;
      counts.confirmed += r.confirmed.has_value();
      counts.possible += r.possible.has_value();
    }
    out.trees.push_back(std::move(r));
  }
  if (!out.trees.empty())
    for (auto& lag : out.by_lag) {
      lag.lower = static_cast<double>(lag.confirmed) / out.trees.size();
      lag.upper = static_cast<double>(lag.possible) / out.trees.size();
    }
  return out;
}

// All coordinates on the same complete trees. Resample their vectors as
// units, and take a maximum over years within each bootstrap replicate.
struct Band {
  std::size_t trees = 0;
  std::vector<double> mean, standard_error;
  double half_width = missing;
};
inline Band simultaneous(const Episode& event, int post_years, std::size_t draws, double coverage, std::uint64_t seed) {
  detail::require(post_years >= 0 && static_cast<std::size_t>(post_years) <= event.by_lag.size() && draws >= 2 &&
                      coverage > 0 && coverage < 1,
                  "tree_rings: invalid bootstrap settings");
  const std::size_t n = static_cast<std::size_t>(post_years) + 1;
  std::vector<std::span<const double>> paths;
  std::set<std::string> ids;
  for (const auto& t : event.trees) {
    detail::require(!t.tree.empty() && ids.insert(t.tree).second && t.trajectory.size() >= n,
                    "tree_rings: invalid trajectory or duplicate tree");
    auto path = std::span<const double>(t.trajectory).first(n);
    detail::check_growth(path);
    if (std::none_of(path.begin(), path.end(), [](double x) { return std::isnan(x); })) paths.push_back(path);
  }
  detail::require(paths.size() >= 2, "tree_rings: need two complete trajectories");
  Band out{paths.size(), std::vector<double>(n), std::vector<double>(n)};
  for (std::size_t j = 0; j < n; ++j) {
    long double total = 0, ss = 0;
    for (auto x : paths)
      total += x[j];
    const auto avg = total / paths.size();
    out.mean[j] = detail::checked(avg);
    for (auto x : paths)
      ss += (x[j] - avg) * (x[j] - avg);
    out.standard_error[j] = detail::checked(std::sqrt(ss / paths.size() / (paths.size() - 1)));
  }
  calx::random::Stream rng(seed, 0, 0, 0);
  std::vector<double> deviations(draws);
  std::vector<long double> total(n);
  for (auto& maxdev : deviations) {
    std::fill(total.begin(), total.end(), 0.L);
    for (std::size_t i = 0; i < paths.size(); ++i) {
      auto x = paths[rng.below(paths.size())];
      for (std::size_t j = 0; j < n; ++j)
        total[j] += x[j];
    }
    for (std::size_t j = 0; j < n; ++j)
      maxdev = std::max(maxdev, std::abs(detail::checked(total[j] / paths.size()) - out.mean[j]));
  }
  const auto rank = std::min(draws, static_cast<std::size_t>(std::ceil(coverage * draws)));
  auto q = deviations.begin() + (rank - 1);
  std::nth_element(deviations.begin(), q, deviations.end());
  out.half_width = *q;
  return out;
}
} // namespace ecology::tree_rings
