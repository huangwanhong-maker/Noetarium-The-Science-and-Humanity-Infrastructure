// A single coverage period and its settlement tail. An occurrence consumes
// cover at booking. Only cash received by a due date can fund that date.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <vector>

namespace policy::liquidity {
using Day = std::uint32_t;

struct Need {
  Day day;
  double amount;
};
struct Occurrence {
  Day day;
  double index;
};
struct Year {
  Day horizon;                 // debt is repaid externally at this date, after all settlements
  std::optional<Day> unlocked; // absent if the line never opens
  std::vector<Need> needs;
  std::vector<Occurrence> occurrences;
  Day extra_delay = 0; // additional delay for this scenario only
};
struct Cover {
  double trigger = 0, exhaustion = 1;
  double limit = 0;        // initial capacity and per-occurrence limit
  double restoration = 0;  // total capacity available for automatic reinstatement
  double restore_rate = 0; // additional price per unit restored, paid at settlement
  double premium = 0;
  Day lag = 0;
};
struct Capacity {
  double reserve = 0, line = 0;
};
struct Costs {
  double holding = 0, commitment = 0;
  double draw = 0, extra_draw = 0; // base for all borrowing, additional for emergency draws
  double daily = 0, extra_daily = 0;
};
namespace detail {
inline void require(bool ok, const char* text) {
  if (!ok) throw std::invalid_argument(text);
}
inline double finite(double value) {
  if (!std::isfinite(value)) throw std::range_error("liquidity: nonfinite arithmetic");
  return value;
}
inline void nonnegative(double value) {
  require(value >= 0 && std::isfinite(value), "liquidity: expected nonnegative finite amount or rate");
}
inline void check(const Costs& c) {
  for (double x : {c.holding, c.commitment, c.draw, c.extra_draw, c.daily, c.extra_daily})
    nonnegative(x);
}
inline void check(const Cover& c) {
  for (double x : {c.limit, c.restoration, c.restore_rate, c.premium})
    nonnegative(x);
  require(std::isfinite(c.trigger) && c.trigger < c.exhaustion && std::isfinite(c.exhaustion - c.trigger),
          "liquidity: invalid index thresholds");
  require(c.limit > 0 || !c.restoration, "liquidity: no limit to restore");
  finite(c.limit + c.restoration);
}
} // namespace detail

struct Booking {
  Day day, settlement;
  double indicated, paid, restored, charge;
};
struct Date {
  Day day, duration;
  double need, receipt, charge;
  bool enabled;         // line available from this day onward
  double before, after; // positive cumulative net outlay peaks so far, before/after line access
};

class Schedule {
  double premium_, need_ = 0, receipt_ = 0, charge_ = 0, denied_ = 0;
  std::vector<Booking> bookings_;
  std::vector<Date> dates_;

public:
  Schedule(const Year& y, const Cover& c = {}) : premium_(c.premium) {
    using namespace detail;
    check(c);
    require(y.horizon > 0 && (!y.unlocked || *y.unlocked <= y.horizon), "liquidity: invalid horizon or access date");
    struct Move {
      double due = 0, paid = 0, charge = 0;
    };
    std::map<Day, Move> dated;
    dated[0] = {};
    for (auto x : y.needs) {
      nonnegative(x.amount);
      require(x.day <= y.horizon, "liquidity: obligation beyond horizon");
      auto& s = dated[x.day];
      s.due = finite(s.due + x.amount);
    }
    double available = c.limit, remaining = c.restoration;
    for (auto x : y.occurrences) {
      require(x.day <= y.horizon && std::isfinite(x.index), "liquidity: invalid occurrence");
      require(bookings_.empty() || x.day >= bookings_.back().day, "liquidity: occurrences must be in booking order");
      const double fraction = x.index <= c.trigger      ? 0.
                              : x.index >= c.exhaustion ? 1.
                                                        : (x.index - c.trigger) / (c.exhaustion - c.trigger);
      const auto indicated = c.limit * fraction;
      const auto paid = std::min(available, indicated);
      const auto restore = std::min(remaining, paid);
      const auto fee = finite(restore * c.restore_rate);
      available -= paid - restore;
      remaining -= restore;
      denied_ = finite(denied_ + (indicated - paid));
      // A rejected or zero claim has no outstanding cash movement.
      const auto delay = paid > 0 ? std::uint64_t(c.lag) + y.extra_delay : 0;
      require(delay <= y.horizon - x.day, "liquidity: extend the horizon through settlement");
      const Day day = static_cast<Day>(x.day + delay);
      bookings_.push_back({x.day, day, indicated, paid, restore, fee});
      if (paid > 0) {
        auto& s = dated[day];
        s.paid = finite(s.paid + paid);
        s.charge = finite(s.charge + fee);
      }
    }
    double before = 0, after = 0;
    long double net = 0;
    for (auto [day, s] : dated) {
      const bool enabled = y.unlocked && day >= *y.unlocked;
      need_ = finite(need_ + s.due);
      receipt_ = finite(receipt_ + s.paid);
      charge_ = finite(charge_ + s.charge);
      net += static_cast<long double>(s.due) + s.charge - s.paid;
      auto& peak = enabled ? after : before;
      peak = std::max(peak, finite(double(net)));
      if (!dates_.empty()) dates_.back().duration = day - dates_.back().day;
      dates_.push_back({day, y.horizon - day, s.due, s.paid, s.charge, enabled, before, after});
    }
  }
  double premium() const { return premium_; }
  double needs() const { return need_; }
  double payout() const { return receipt_; }
  double charges() const { return charge_; }
  double curtailed() const { return denied_; }
  const std::vector<Booking>& bookings() const { return bookings_; }
  const std::vector<Date>& dates() const { return dates_; }
};

struct Entry {
  Day day;
  double draw, emergency_draw, cash, line_outstanding, emergency_outstanding;
};
struct Account {
  std::vector<Entry> entries;
  double cash = 0, line = 0, emergency = 0, debt_days = 0, emergency_days = 0;
  double setup = 0, financing = 0, cost = 0;
};

// Causal replay. All receipts and obligations of a date clear together.
// Cash survives until maturity. No refinancing, principal repaid only at
// the horizon. Rates exclude principal, which is already in the outlays.
inline Account replay(const Schedule& s, Capacity x, Costs c) {
  using namespace detail;
  nonnegative(x.reserve);
  nonnegative(x.line);
  check(c);
  Account a;
  a.cash = x.reserve;
  for (auto d : s.dates()) {
    const auto net = finite(double(static_cast<long double>(a.cash) + d.receipt - d.need - d.charge));
    const auto shortfall = std::max(0., -net);
    const auto draw = d.enabled ? std::min(std::max(0., x.line - a.line), shortfall) : 0.;
    const auto extra = shortfall - draw;
    a.cash = std::max(0., net);
    a.line = finite(a.line + draw);
    a.emergency = finite(a.emergency + extra);
    a.debt_days = finite(a.debt_days + (a.line + a.emergency) * d.duration);
    a.emergency_days = finite(a.emergency_days + a.emergency * d.duration);
    a.entries.push_back({d.day, draw, extra, a.cash, a.line, a.emergency});
  }
  a.setup = finite(s.premium() + x.reserve * c.holding + x.line * c.commitment);
  a.financing = finite(c.draw * (a.line + a.emergency) + c.extra_draw * a.emergency + c.daily * a.debt_days +
                       c.extra_daily * a.emergency_days);
  a.cost = finite(double(static_cast<long double>(s.needs()) + s.charges() - s.payout() + a.setup + a.financing));
  return a;
}

// A supporting affine function of reserve and line, touching the
// scenario's convex cost at the proposed capacity.
struct Plane {
  double intercept, reserve, line;
  double operator()(Capacity x) const {
    return detail::finite(std::fma(reserve, x.reserve, std::fma(line, x.line, intercept)));
  }
};
inline Plane support(const Schedule& s, Capacity x, Costs c) {
  using namespace detail;
  check(c);
  nonnegative(x.reserve);
  nonnegative(x.line);
  long double intercept = static_cast<long double>(s.needs()) + s.charges() - s.payout() + s.premium();
  long double reserve = c.holding, line = c.commitment;
  for (const auto& d : s.dates()) {
    const bool final = &d == &s.dates().back();
    const auto rate = finite((final ? c.draw : 0.) + c.daily * d.duration);
    const auto spread = finite((final ? c.extra_draw : 0.) + c.extra_daily * d.duration);
    const auto peak = std::max(d.before, d.after);
    if (peak > x.reserve) {
      intercept += static_cast<long double>(rate) * peak;
      reserve -= rate;
    }
    const auto later = d.after - x.line;
    if (std::max(d.before, later) > x.reserve) {
      const bool post = later > d.before;
      intercept += static_cast<long double>(spread) * (post ? d.after : d.before);
      reserve -= spread;
      if (post) line -= spread;
    }
  }
  return {finite(double(intercept)), finite(double(reserve)), finite(double(line))};
}
} // namespace policy::liquidity
