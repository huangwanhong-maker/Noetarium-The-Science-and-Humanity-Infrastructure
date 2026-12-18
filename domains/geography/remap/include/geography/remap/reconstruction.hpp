#pragma once
// Conservative piecewise linear fields in equal-area coordinates.
#include <geography/remap/overlap.hpp>

namespace geography::remap {
enum class Limiter { neighborhood, none };

namespace detail {
inline std::vector<Slope> slopes(const Plan& p, std::span<const double> value, std::span<const double> coverage,
                                 Limiter limiter) {
  std::vector<Slope> gradient(value.size());
  const auto n = p.source().columns(), m = p.source().rows();
  const bool periodic = p.source().cyclic();
  auto observed = [&](std::size_t i) { return coverage.empty() || coverage[i] > 0; };
  auto difference = [](long double v, long double dx, long double dv, long double dy) {
    // Interpolate the two secant slopes at the cell centre. The value
    // at the centre equals the source mean under linear reconstruction.
    if (dx == 0) return dy == 0 ? 0. : finite(dv / dy);
    if (dy == 0) return finite(v / dx);
    return finite((v / dx * dy + dv / dy * dx) / (dx + dy));
  };
  for (std::size_t r = 0; r < m; ++r)
    for (std::size_t c = 0; c < n; ++c) {
      const auto i = r * n + c;
      if (!observed(i)) continue;
      const auto west = c ? c - 1 : periodic ? n - 1 : c;
      const auto east = c + 1 < n ? c + 1 : periodic ? 0 : c;
      const auto south = r ? r - 1 : r;
      const auto north = r + 1 < m ? r + 1 : r;
      const double w = p.width(c), h = p.height(r);
      const long double v = value[i];
      auto secant = [&](std::size_t lo, std::size_t hi, double a, double b, double d) {
        if (lo == hi) return 0.;
        bool left = lo != i && observed(lo), right = hi != i && observed(hi);
        return difference(left ? v - value[lo] : 0, left ? .5L * (a + d) : 0, right ? value[hi] - v : 0,
                          right ? .5L * (b + d) : 0);
      };
      auto& g = gradient[i];
      g.x = secant(r * n + west, r * n + east, p.width(west), p.width(east), w);
      g.y = secant(south * n + c, north * n + c, p.height(south), p.height(north), h);
      if (limiter == Limiter::none) continue;
      // A linear field reaches its extrema at corners. Scale *both*
      // derivatives so every subset average stays in the local range.
      long double delta =
          .5L * (std::abs(static_cast<long double>(g.x)) * w + std::abs(static_cast<long double>(g.y)) * h);
      if (delta > 0) {
        double lo = value[i], hi = value[i];
        for (auto y : {south, r, north})
          for (auto x : {west, c, east}) {
            auto k = y * n + x;
            if (observed(k)) {
              lo = std::min(lo, value[k]);
              hi = std::max(hi, value[k]);
            }
          }
        long double theta = std::min(1.L, std::min(v - lo, hi - v) / delta);
        g.x = finite(g.x * theta);
        g.y = finite(g.y * theta);
      }
    }
  return gradient;
}
} // namespace detail

inline Transfer reconstruct(const Plan& p, std::span<const double> values, std::span<const double> coverage = {},
                            Limiter limiter = Limiter::neighborhood) {
  detail::validate(p.source().size(), values, coverage);
  if (limiter != Limiter::neighborhood && limiter != Limiter::none)
    throw std::invalid_argument("unknown geographic limiter");
  const auto gradient = detail::slopes(p, values, coverage, limiter);
  return detail::distribute(p, values, coverage, false, gradient);
}
} // namespace geography::remap
