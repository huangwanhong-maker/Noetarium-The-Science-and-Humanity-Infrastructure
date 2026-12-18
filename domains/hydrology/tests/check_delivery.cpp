#include <hydrology/delivery.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <stdexcept>

using namespace hydrology::response;
using namespace hydrology::response::delivery;
using calx::verification::Suite;

namespace {
bool valid(const Vector& source, const Record& obs, const Schedule& p, Limits limits, double radius) {
  const std::size_t n = source.size();
  Vector matched(n), released(n);
  double balance = 0, peak = 0;
  std::size_t lag = 0, last = 0;
  for (auto [i, j, v] : p.matching) {
    if (i >= n || j < i || j - i < limits.minimum || j - i > limits.maximum || j < last || v <= 0) return false;
    matched[i] += v;
    if (j < n) released[j] += v;
    last = j;
    lag = std::max(lag, j - i);
  }
  constexpr double tol = 1e-11;
  for (std::size_t i = 0; i < n; ++i) {
    balance += source[i] - released[i];
    peak = std::max(peak, balance);
    if (std::abs(matched[i] - source[i]) > tol || std::abs(released[i] - p.delivered[i]) > tol ||
        std::abs(p.stored[i] - balance) > tol || balance > limits.storage + tol || balance < -tol)
      return false;
    if (obs[i] && std::abs(released[i] - obs[i]->measured) > radius * obs[i]->scale + tol) return false;
  }
  return std::abs(peak - p.peak_storage) <= tol && lag == p.max_lag;
}

// Enumerate integer parcel assignments, including non-FIFO ones. For
// integer bounds the cumulative inequalities have integral vertices.
struct Reference {
  bool any = false;
  std::array<int, 4> low{99, 99, 99, 99}, high{};
  int peak = 99;
  std::size_t wait = 99;
};

void enumerate(const Vector& x, const Record& y, Limits lim, int radius, std::array<int, 4> feeds, std::size_t i,
               std::size_t lag, Reference& ref) {
  if (i == x.size()) {
    std::array<int, 4> prefix{};
    int volume = 0, delivered = 0, peak = 0;
    for (std::size_t t = 0; t < x.size(); ++t) {
      volume += static_cast<int>(x[t]) - feeds[t];
      if (volume > lim.storage || (y[t] && std::abs(feeds[t] - y[t]->measured) > radius)) return;
      delivered += feeds[t];
      prefix[t] = delivered;
      peak = std::max(peak, volume);
    }
    for (std::size_t t = 0; t < x.size(); ++t) {
      ref.low[t] = std::min(ref.low[t], prefix[t]);
      ref.high[t] = std::max(ref.high[t], prefix[t]);
    }
    ref.any = true;
    ref.peak = std::min(peak, ref.peak);
    ref.wait = std::min(lag, ref.wait);
    return;
  }
  if (x[i] == 0) return enumerate(x, y, lim, radius, feeds, i + 1, lag, ref);
  for (std::size_t d = lim.minimum; d <= lim.maximum; ++d) {
    auto next = feeds;
    if (i + d < x.size()) ++next[i + d];
    enumerate(x, y, lim, radius, next, i + 1, std::max(lag, d), ref);
  }
}

void compare(Suite& s) {
  unsigned cases = 0, wrong = 0, witness = 0, bounds = 0, optimal = 0;
  for (int a = 0; a < 16; ++a)
    for (int b = 0; b < 81; ++b) {
      Vector x(4);
      Record obs(4);
      int code = b;
      for (std::size_t i = 0; i < 4; ++i, code /= 3) {
        x[i] = (a >> i) & 1;
        if (code % 3 < 2) obs[i] = Reading{double(code % 3)};
      }
      for (std::size_t min = 0; min <= 2; ++min)
        for (std::size_t max = min; max <= 2; ++max)
          for (int cap : {1, 2})
            for (int radius : {0, 1}) {
              Limits limits{min, max, double(cap)};
              Reference ref;
              enumerate(x, obs, limits, radius, {}, 0, 0, ref);
              auto trial = assess(x, obs, limits, radius);
              auto pair = std::get_if<Envelope>(&trial);
              ++cases;
              if (ref.any != (pair != nullptr)) {
                ++wrong;
                continue;
              }
              if (!pair) continue;
              auto& early = pair->earliest;
              auto& late = pair->latest;
              if (!valid(x, obs, early, limits, radius) || !valid(x, obs, late, limits, radius)) ++witness;
              if (early.peak_storage != ref.peak || early.max_lag != ref.wait) ++optimal;
              double l = 0, h = 0;
              for (std::size_t i = 0; i < 4; ++i) {
                l += late.delivered[i];
                h += early.delivered[i];
                if (l != ref.low[i] || h != ref.high[i]) ++bounds;
              }
            }
    }
  s.require("all 31104 discrete cases", cases == 31104);
  s.check("feasibility versus parcel enumeration", wrong, 0);
  s.check("all cumulative endpoints", bounds, 0);
  s.check("FIFO source and sink witnesses", witness, 0);
  s.check("joint minimum of storage and worst lag", optimal, 0);
}

void cases(Suite& s) {
  Vector x{3, 0, 0};
  Record y{Reading{1}, Reading{.5}, Reading{.75}};
  auto f = std::get<Conflict>(assess(x, y, {0, 2}));
  s.require("deadline falls in last bin", f.first == 0 && f.end == 3 && f.cause == Cause::too_late);
  s.check("missing volume", f.gap - .75, 0);
  auto a = std::get<Tolerance>(minimum_tolerance(x, y, {0, 2}));
  s.check("least possible maximum error", a.upper - .25, 5e-16);
  s.check("tight feasibility bracket", a.upper - a.lower, 1e-15);
  s.require("bracket has a lower witness",
            a.below.has_value() && std::holds_alternative<Conflict>(assess(x, y, {0, 2}, a.lower)));
  s.require("volume can still be in transit", std::get<Tolerance>(minimum_tolerance(x, y)).upper == 0);
  y = {Reading{1, 0}, Reading{.5, 2}, Reading{.75, 1}};
  a = std::get<Tolerance>(minimum_tolerance(x, y, {0, 2}));
  s.check("exact and scaled readings", a.upper - .25, 5e-16);
  s.require("fractional witness", valid(x, y, a.solution.earliest, {0, 2}, a.upper));
  f = std::get<Conflict>(assess(x, Record{Reading{2.}, Reading{1.1}, {}}, {}));
  s.require("too early", f.cause == Cause::too_early && f.end == 2);
  s.check("overdraw", f.gap - .1, 1e-15);
  f = std::get<Conflict>(assess(x, Record{Reading{-.1}, {}, {}}, {}));
  s.require("negative upper limit", f.cause == Cause::negative_upper && f.first == 0 && f.end == 1);
  s.require("incompatible exact reading",
            std::holds_alternative<Conflict>(minimum_tolerance(Vector{0}, Record{Reading{1, 0}})));
  s.require("storage too small before first permitted release",
            std::holds_alternative<Conflict>(minimum_tolerance(x, Record(3), {1, 2, 2})));
  auto c = std::get<Envelope>(assess(x, Record{{}, Reading{2, 0}, Reading{.5, 0}}, {0, 2}));
  s.check("late measurement restricts earliest delivery", c.earliest.delivered[0] - .5, 0);
  s.check("deadline restricts latest delivery", c.latest.delivered[0] - .5, 0);
  auto b = std::get<Tolerance>(minimum_tolerance(Vector{1}, Record{Reading{-1.e-100}}, {}));
  s.check("tiny measured deficit despite large supply", b.upper / 1.e-100 - 1, 1e-14);
  s.require("upper witness attainable", valid(Vector{1}, Record{Reading{-1.e-100}}, b.solution.earliest, {}, b.upper));
  auto bad = [&](const char* name, auto fn) {
    bool caught = false;
    try {
      fn();
    } catch (const std::invalid_argument&) {
      caught = true;
    }
    s.require(name, caught);
  };
  bad("no bins", [] { assess({}, {}); });
  bad("size mismatch", [&] { assess(x, Record(4)); });
  bad("negative source", [] { assess(Vector{-1}, Record(1)); });
  bad("impossible lag interval", [&] { assess(x, y, {2, 1}); });
  bad("negative radius", [&] { assess(x, y, {}, -.1); });
  bad("negative capacity", [&] { assess(x, y, {0, 1, -1}); });
  bad("scale sign", [] { assess(Vector{1}, Record{Reading{0, -1}}); });
}
} // namespace

int main() {
  Suite s;
  compare(s);
  cases(s);
  return s.done();
}
