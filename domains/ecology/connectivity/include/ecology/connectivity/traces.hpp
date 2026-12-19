#pragma once

#include <ecology/connectivity/passage.hpp>

namespace ecology::connectivity {

// Each successful trace records its origin and the labels of the arcs
// actually taken. Parallel arcs retain their distinct reference probabilities.
struct Trace {
  std::size_t origin;
  std::vector<std::size_t> moves;
};

struct PassageFit {
  double beta, log_likelihood, information;
  double lower, upper; // within the specified log likelihood drop and cap
  bool flat;
};

// Condition on success, including selection of the origins. All traces
// must come from the same proposal, time budget and target set.
inline PassageFit fit_passage(const Passage& p, std::span<const Trace> observations, double cap, double drop) {
  if (observations.empty() || !(cap > 0 && drop >= 0 && std::isfinite(cap) && std::isfinite(drop)))
    throw std::invalid_argument("empty sample, invalid penalty limit or likelihood drop");
  const passage_detail::Table reference(p, 0, false);
  long double sum = 0, log_proposal = 0;
  for (const auto& trace : observations) {
    auto i = trace.origin;
    if (i >= p.start.size() || !(p.start[i] > 0) || trace.moves.size() > p.deadline)
      throw std::invalid_argument("impossible origin or trace duration");
    log_proposal += std::log(p.start[i]);
    for (auto k : trace.moves) {
      if (reference.end[i] || k >= p.moves.size() || p.moves[k].from != i || !(p.moves[k].probability > 0))
        throw std::invalid_argument("broken, zero-mass or already absorbed path");
      const auto& e = p.moves[k];
      sum += e.cost;
      log_proposal += std::log(e.probability);
      i = e.to;
    }
    if (!reference.end[i]) throw std::invalid_argument("trace failed to reach a target");
  }
  const double n = static_cast<double>(observations.size());
  const double mean = static_cast<double>(sum / n);
  if (!std::isfinite(mean)) throw std::overflow_error("trace cost");
  auto profile = [&](double x) {
    const double ll = static_cast<double>(log_proposal - x * sum - n * log_arrival(p, x));
    if (!std::isfinite(ll)) throw std::overflow_error("trace log likelihood");
    return ll;
  };
  auto stats = [&](double x) {
    auto r = passage(p, x);
    if (!r) throw std::runtime_error("unexpected empty trace support");
    return *r;
  };
  // Compare the extreme path costs directly. A small variance alone
  // can result from a rare alternative that the proposal almost never takes.
  auto extreme = [&](double sign) {
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<double> d(p.start.size(), inf), next;
    for (auto g : p.targets)
      d[g] = 0;
    for (std::size_t t = 0; t < p.deadline; ++t) {
      next = d;
      for (auto e : p.moves)
        if (!reference.end[e.from] && e.probability > 0 && d[e.to] != inf)
          next[e.from] = std::min(next[e.from], d[e.to] + sign * e.cost);
      d.swap(next);
    }
    double best = inf;
    for (std::size_t i = 0; i < d.size(); ++i)
      if (p.start[i] > 0) best = std::min(best, d[i]);
    if (!std::isfinite(best)) throw std::overflow_error("trace support costs");
    return best * sign;
  };
  if (extreme(1) == extreme(-1)) return {0, profile(0), 0, 0, cap, true};
  auto boundary = [](double a, double b, auto left) {
    for (int j = 0; j < 80; ++j) {
      const double m = std::midpoint(a, b);
      if (m == a || m == b) break;
      if (left(m))
        a = m;
      else
        b = m;
    }
    return std::midpoint(a, b);
  };
  double optimum = 0;
  if (stats(0).cost > mean) {
    if (stats(cap).cost >= mean)
      optimum = cap;
    else
      optimum = boundary(0, cap, [&](double x) { return stats(x).cost > mean; });
  }
  const double ll = profile(optimum);
  const double low = drop == 0                 ? optimum
                     : profile(0) >= ll - drop ? 0
                                               : boundary(0, optimum, [&](double x) { return profile(x) < ll - drop; });
  const double high = drop == 0 ? optimum
                      : profile(cap) >= ll - drop
                          ? cap
                          : boundary(optimum, cap, [&](double x) { return profile(x) >= ll - drop; });
  const double info = n * stats(optimum).cost_variance;
  if (!std::isfinite(info)) throw std::overflow_error("nonfinite passage information");
  return {optimum, ll, info, low, high, false};
}

} // namespace ecology::connectivity
