// Open station with a fixed number of working docks. Independent Poisson
// streams make requests, possibly in batches. An overflow is partly served.
#pragma once
#include <calx/linalg/dense.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::bikeshare {
using Series = std::vector<double>;
using Matrix = calx::linalg::Matrix;
struct Rates {
  double pickups = 0, returns = 0;
};
struct Batch {
  std::size_t size;
  Rates per_hour; // rates of *groups*, one direction at a time
};
struct Period {
  double hours;
  std::vector<Batch> streams;
};
struct Outcome {
  double stock = 0, empty = 0, full = 0;  // endpoint mean and probabilities
  double empty_hours = 0, full_hours = 0; // expected occupation times
  double any_denial = 0;
  double lost_pickups = 0, lost_returns = 0;
  double variance_pickups = 0, variance_returns = 0, covariance = 0;
  double lost() const { return lost_pickups + lost_returns; }
  double variance() const { return std::max(0., variance_pickups + variance_returns + 2 * covariance); }
};
struct Curve {
  double hours = 0;
  Rates attempted{};          // expected number of individual requests over the horizon
  std::vector<Outcome> start; // indexed by initial bike count
};

namespace detail {
using Real = long double;
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline double number(Real x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("bikeshare: nonfinite result");
  return static_cast<double>(x);
}
inline double probability(Real x) {
  if (!(x >= -1e-10L && x <= 1 + 1e-10L)) throw std::domain_error("bikeshare: invalid probability");
  return std::clamp(number(x), 0., 1.);
}
inline void rates(Rates r) {
  require(std::isfinite(r.pickups) && r.pickups >= 0 && std::isfinite(r.returns) && r.returns >= 0,
          "bikeshare: need finite nonnegative rates");
}
inline void capacity(std::size_t c) {
  require(c > 0 && c < Series{}.max_size() && c + 1 <= Series{}.max_size() / (c + 1),
          "bikeshare: invalid or oversized capacity");
}

inline bool same_horizon(double x, double y) {
  return x > 0 && y > 0 && std::isfinite(x) && std::isfinite(y) &&
         std::abs(x - y) <= 128 * std::numeric_limits<double>::epsilon() * std::max(x, y);
}
inline void validate(const Curve& c) {
  rates(c.attempted);
  require(c.hours > 0 && std::isfinite(c.hours) && c.start.size() > 1, "bikeshare: invalid forecast");
  for (const auto& x : c.start) {
    for (double v : {x.stock, x.empty, x.full, x.empty_hours, x.full_hours, x.any_denial, x.lost_pickups, x.lost_returns,
                     x.variance_pickups, x.variance_returns})
      require(std::isfinite(v) && v >= 0, "bikeshare: invalid forecast statistic");
    require(x.stock <= (c.start.size() - 1) * (1 + 1e-10) && x.empty + x.full <= 1 + 1e-10 && x.any_denial <= 1 &&
                x.empty_hours + x.full_hours <= c.hours * (1 + 1e-10) && std::isfinite(x.covariance) &&
                x.lost_pickups <= c.attempted.pickups * (1 + 1e-10) && x.lost_returns <= c.attempted.returns * (1 + 1e-10),
            "bikeshare: forecast outside feasible range");
  }
}

struct Move {
  std::size_t count;
  bool up;
  Real p;
};
struct Step {
  std::size_t to;
  Real lost_pickups, lost_returns;
};
inline Step step(const Move& m, std::size_t i, std::size_t c) {
  auto n = std::min(m.count, m.up ? c - i : i);
  Real rejected = m.count - n;
  return {m.up ? i + n : i - n, m.up ? 0 : rejected, m.up ? rejected : 0};
}

struct Clock {
  std::vector<Move> moves;
  Real events = 0;
  Rates requests{};
  explicit Clock(const Period& period) {
    require(period.hours > 0 && std::isfinite(period.hours), "bikeshare: positive finite duration in hours required");
    Real lambda = 0, pickups = 0, returns = 0;
    for (auto m : period.streams) {
      require(m.size > 0, "bikeshare: nonempty batches required");
      rates(m.per_hour);
      Real a = m.per_hour.pickups, b = m.per_hour.returns;
      lambda += a + b;
      pickups += a * m.size;
      returns += b * m.size;
      if (a) moves.push_back({m.size, false, a});
      if (b) moves.push_back({m.size, true, b});
    }
    requests = {number(pickups * period.hours), number(returns * period.hours)};
    events = number(lambda * period.hours);
    for (auto& m : moves)
      m.p /= lambda;
  }
};

inline int terms(Real mean) {
  // The mean is at most 32 in each slice. Retain even very small tails
  // because the second moments grow quadratically with the event count.
  return static_cast<int>(std::ceil(mean + 12 * std::sqrt(mean) + 32));
}
inline void normalize(Matrix& p) {
  for (std::size_t i = 0; i < p.n; ++i) {
    Real sum = 0;
    for (std::size_t j = 0; j < p.n; ++j)
      sum += p(i, j);
    if (!(sum > 0)) throw std::domain_error("bikeshare: vanished row mass");
    for (std::size_t j = 0; j < p.n; ++j)
      p(i, j) = probability(p(i, j) / sum);
  }
}

// Backward propagation computes all initial inventories together. Use raw
// moments internally. The future includes every subsequent calendar period.
struct Reward {
  Real stock = 0, empty = 0, full = 0, empty_hours = 0, full_hours = 0;
  Real any = 0, a = 0, b = 0, aa = 0, bb = 0, ab = 0;
  void add(const Reward& v, Real p, Real x = 0, Real y = 0) {
    stock += p * v.stock;
    empty += p * v.empty;
    full += p * v.full;
    empty_hours += p * v.empty_hours;
    full_hours += p * v.full_hours;
    any += p * ((x || y) ? 1 : v.any);
    a += p * (v.a + x);
    b += p * (v.b + y);
    aa += p * (v.aa + 2 * x * v.a + x * x);
    bb += p * (v.bb + 2 * y * v.b + y * y);
    ab += p * (v.ab + x * v.b + y * v.a + x * y);
  }
  void add(const Outcome& v, Real p) {
    add(Reward{v.stock, v.empty, v.full, v.empty_hours, v.full_hours, v.any_denial, v.lost_pickups, v.lost_returns,
               v.variance_pickups + Real(v.lost_pickups) * v.lost_pickups,
               v.variance_returns + Real(v.lost_returns) * v.lost_returns,
               v.covariance + Real(v.lost_pickups) * v.lost_returns},
        p);
  }
  Outcome finish() const {
    return {number(stock),
            probability(empty),
            probability(full),
            number(empty_hours),
            number(full_hours),
            probability(any),
            number(a),
            number(b),
            std::max(0., number(aa - a * a)),
            std::max(0., number(bb - b * b)),
            number(ab - a * b)};
  }
};

inline void propagate(std::vector<Reward>& value, const Clock& clock, double hours) {
  auto c = value.size() - 1;
  if (clock.events == 0) {
    value.front().empty_hours += hours;
    value.back().full_hours += hours;
    return;
  }
  require(clock.events <= 1e6L, "bikeshare: split periods above one million expected arrivals");
  auto slices = static_cast<std::size_t>(std::ceil(clock.events / 32));
  Real mean = clock.events / slices;
  // A null event for very small rates avoids ever dividing occupation
  // rewards by a tiny rate. The underlying continuous-time law is unchanged.
  const Real mu = std::max(Real(1), mean), active = mean / mu, dt = Real(hours) / (slices * mu);
  int last = terms(mu);
  std::vector<Reward> next(c + 1), sum(c + 1);
  for (std::size_t s = 0; s < slices; ++s) {
    Real mass = std::exp(-mu);
    std::fill(sum.begin(), sum.end(), Reward{});
    for (int k = 0; k <= last; ++k) {
      for (std::size_t i = 0; i <= c; ++i)
        sum[i].add(value[i], mass);
      if (k == last) break;
      for (std::size_t i = 0; i <= c; ++i) {
        Reward t;
        if (active < 1) t.add(value[i], 1 - active);
        for (const auto& m : clock.moves) {
          const auto x = step(m, i, c);
          t.add(value[x.to], active * m.p, x.lost_pickups, x.lost_returns);
        }
        if (i == 0) t.empty_hours += dt;
        if (i == c) t.full_hours += dt;
        next[i] = t;
      }
      value.swap(next);
      mass *= mu / (k + 1);
    }
    value.swap(sum);
  }
}
} // namespace detail

// Group a fraction of *individual* requests in each direction, preserving
// the mean number of requests. A group of three arrives at 1/3 the rate.
inline Period period(double hours, Rates r, double batched_share = 0, std::size_t size = 3) {
  detail::rates(r);
  detail::require(hours > 0 && std::isfinite(hours) && batched_share >= 0 && batched_share <= 1 && size > 0,
                  "bikeshare: invalid duration or batch specification");
  return {hours,
          {{1, {r.pickups * (1 - batched_share), r.returns * (1 - batched_share)}},
           {size, {r.pickups * batched_share / size, r.returns * batched_share / size}}}};
}

// Endpoint transition law, one row per starting stock. Nonnegative
// uniformization avoids cancellation for rare observations. Scaling and
// squaring bound the Poisson mean even over long periods.
inline Matrix transition(std::size_t capacity, const Period& input) {
  using namespace detail;
  detail::capacity(capacity);
  const std::size_t n = capacity + 1;
  Clock clock(input);
  auto power = Matrix::identity(n);
  if (clock.events == 0) return power;
  Real mean = clock.events;
  int squares = 0;
  while (mean > 32) {
    mean /= 2;
    ++squares;
  }
  Real prob = std::exp(-mean);
  Matrix result(n), next(n);
  const auto last = capacity + static_cast<std::size_t>(terms(mean));
  for (std::size_t k = 0; k <= last; ++k) {
    double mass = number(prob);
    if (mass == 0) break;
    for (std::size_t i = 0; i < result.a.size(); ++i)
      result.a[i] += mass * power.a[i];
    if (k == last) break;
    std::fill(next.a.begin(), next.a.end(), 0.);
    for (std::size_t i = 0; i < n; ++i)
      for (const auto& m : clock.moves) {
        auto j = step(m, i, capacity).to;
        auto p = number(m.p);
        for (std::size_t start = 0; start < n; ++start)
          next(start, j) += p * power(start, i);
      }
    std::swap(power, next);
    prob *= mean / (k + 1);
  }
  normalize(result);
  for (int s = 0; s < squares; ++s) {
    result = result * result;
    normalize(result);
  }
  return result;
}

inline Curve forecast(std::size_t capacity, std::span<const Period> schedule) {
  using namespace detail;
  detail::capacity(capacity);
  require(!schedule.empty(), "bikeshare: missing forecast horizon");
  Curve curve;
  std::vector<Reward> value(capacity + 1);
  for (std::size_t i = 0; i <= capacity; ++i)
    value[i].stock = i;
  value.front().empty = value.back().full = 1;
  for (auto it = schedule.rbegin(); it != schedule.rend(); ++it) {
    Clock clock(*it);
    propagate(value, clock, it->hours);
    curve.hours = number(Real(curve.hours) + it->hours);
    curve.attempted.pickups = number(Real(curve.attempted.pickups) + clock.requests.pickups);
    curve.attempted.returns = number(Real(curve.attempted.returns) + clock.requests.returns);
  }
  for (auto& v : value)
    curve.start.push_back(v.finish());
  return curve;
}

// Mixtures over alternative rate histories, including between-history
// uncertainty in the variance. All members use one capacity and horizon.
inline Curve mixture(std::span<const Curve> branches, std::span<const double> masses) {
  using namespace detail;
  require(!branches.empty() && branches.size() == masses.size(), "bikeshare: one weight per scenario required");
  Curve c;
  c.hours = branches.front().hours;
  Real total = 0, a = 0, b = 0;
  for (auto p : masses) {
    require(p >= 0 && std::isfinite(p), "bikeshare: invalid mixture weight");
    total += p;
  }
  require(total > 0 && std::isfinite(total), "bikeshare: zero or invalid mixture mass");
  std::vector<Reward> value(branches.front().start.size());
  require(c.hours > 0 && std::isfinite(c.hours) && value.size() > 1, "bikeshare: invalid forecast");
  for (std::size_t j = 0; j < branches.size(); ++j) {
    const auto& branch = branches[j];
    require(branch.start.size() == value.size() && same_horizon(branch.hours, c.hours),
            "bikeshare: incompatible forecasts");
    validate(branch);
    Real p = masses[j] / total;
    a += p * branch.attempted.pickups;
    b += p * branch.attempted.returns;
    for (std::size_t i = 0; i < value.size(); ++i)
      value[i].add(branch.start[i], p);
  }
  c.attempted = {number(a), number(b)};
  for (auto& v : value)
    c.start.push_back(v.finish());
  return c;
}
} // namespace urban::bikeshare
