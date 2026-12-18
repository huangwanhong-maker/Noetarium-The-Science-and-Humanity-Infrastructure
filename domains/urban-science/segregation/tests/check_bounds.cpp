#include <urban/segregation/bounds.hpp>
#include "common.hpp"

namespace {
void simple(Suite& s) {
  Problem p{Table::from_rows({{4, 3}, {3, 4}}), Table::from_rows({{0, 1}, {1, 0}}), {4, 2}, {}};
  auto single = std::get<Range>(identify(p));
  s.require("using only residence totals",
            single.lower.total == 0 && single.upper.total == 5 && single.upper.mean == 5. / 6);
  p.work = {2, 4};
  auto r = std::get<Range>(identify(p));
  s.require("workplace totals tighten both endpoints", r.lower.total == 2 && r.upper.total == 4);
  s.require("prices certify both objectives", verify(p, r));
  auto bad = r;
  bad.lower.home_price[0] = 100;
  s.require("changed dual violates residual inequality", !verify(p, bad));
  bad = r;
  bad.lower.allocation(0, 0) += 1;
  s.require("wrong margin", !verify(p, bad));
  bad = r;
  bad.upper.allocation.a.pop_back();
  s.require("missing link", !verify(p, bad));
  bad = r;
  bad.lower.total = 10;
  s.require("false objective", !verify(p, bad));
  bad = r;
  bad.upper.work_price.pop_back();
  s.require("missing prices", !verify(p, bad));
  for (auto& a : p.score.a)
    a = 3 - 7 * a;
  auto shifted = std::get<Range>(identify(p));
  s.require("negative slope swaps extrema", shifted.lower.total == 18 - 7 * 4 && shifted.upper.total == 18 - 7 * 2);
  Problem disconnected{Table::from_rows({{1, 0}, {0, 1}}), Table(2, 2), {1, 0}, {0, 1}};
  auto cut = std::get<Impossible>(identify(disconnected));
  s.require("incompatible margins give deficient cut", cut.capacity == 0 && verify(disconnected, cut));
  cut.capacity = 1;
  s.require("tampered cut", !verify(disconnected, cut));
  p.work = {3, 4};
  s.require("inconsistent totals", refused([&] { identify(p); }));
  p.work.clear();
  p.home = {10, 0};
  s.require("target exceeds capacity", refused([&] { identify(p); }));
  p.home = {0, 0};
  s.require("no target group", refused([&] { identify(p); }));
  p.home = {4, 2};
  p.score(0, 0) = .1;
  s.require("fractions require a declared integer unit", refused([&] { identify(p); }));
  p.score(0, 0) = 0x1p51;
  s.require("guard exact score range", refused([&] { identify(p); }));
}

struct Oracle {
  double lo = std::numeric_limits<double>::infinity(), hi = -std::numeric_limits<double>::infinity();
};
// Enumerate all integral tables under capacities, retaining only those
// with the requested margins. No transportation solver in this oracle.
Oracle extrema(const Problem& p) {
  Oracle r;
  auto home = p.home, work = p.work;
  auto visit = [&](auto& self, Index k, double sum) -> void {
    if (k == p.score.a.size()) {
      if (total(home) == 0 && total(work) == 0) {
        r.lo = std::min(r.lo, sum);
        r.hi = std::max(r.hi, sum);
      }
      return;
    }
    Index i = k / p.score.cols, j = k % p.score.cols;
    for (int x = 0; x <= p.capacity.a[k] && x <= home[i] && (work.empty() || x <= work[j]); ++x) {
      home[i] -= x;
      if (!work.empty()) work[j] -= x;
      self(self, k + 1, sum + x * p.score.a[k]);
      home[i] += x;
      if (!work.empty()) work[j] += x;
    }
  };
  visit(visit, 0, 0);
  return r;
}

void enumeration(Suite& s) {
  std::mt19937 rng(15647);
  bool exact = true, verified = true, impossible = true;
  int one = 0, both = 0, blocked = 0;
  auto check = [&](const Problem& p) {
    auto oracle = extrema(p);
    auto result = identify(p);
    verified &= verify(p, result);
    if (!std::isfinite(oracle.lo)) {
      ++blocked;
      impossible &= std::holds_alternative<Impossible>(result);
    } else {
      if (p.work.empty())
        ++one;
      else
        ++both;
      auto& r = std::get<Range>(result);
      exact &= r.lower.total == oracle.lo && r.upper.total == oracle.hi;
    }
  };
  for (int mask = 0; mask < 81; ++mask) {
    Problem p{Table(2, 2), Table(2, 2), {}, {}};
    int z = mask;
    for (double& v : p.capacity.a) {
      v = z % 3;
      z /= 3;
    }
    for (double& v : p.score.a)
      v = int(rng() % 13) - 6;
    const auto& c = p.capacity;
    for (double a = 0; a <= c(0, 0) + c(0, 1); ++a)
      for (double b = 0; b <= c(1, 0) + c(1, 1); ++b)
        if (a + b > 0) {
          p.home = {a, b};
          p.work.clear();
          check(p);
          for (double l = 0; l <= std::min(a + b, c(0, 0) + c(1, 0)); ++l) {
            if (a + b - l > c(0, 1) + c(1, 1)) continue;
            p.work = {l, a + b - l};
            check(p);
          }
        }
  }
  for (int trial = 0; trial < 100; ++trial) {
    Problem p{Table(2, 3), Table(2, 3), Values(2), Values(3)};
    for (Index i = 0; i < 2; ++i)
      for (Index j = 0; j < 3; ++j) {
        int v = 1 + rng() % 3;
        p.capacity(i, j) = v;
        p.score(i, j) = int(rng() % 15) - 7;
        int x = (i == 0 && j == 0) ? 1 : static_cast<int>(rng() % (v + 1));
        p.home[i] += x;
        p.work[j] += x;
      }
    check(p);
  }
  s.require("hundreds of distinct home and paired margins covered", one > 500 && both > 500);
  s.require("all integral extrema match direct cell enumeration", exact);
  s.require("all infeasible margins identified", blocked > 0 && impossible);
  s.require("all positive and negative certificates verified", verified);
}
} // namespace
int main() {
  Suite s;
  simple(s);
  enumeration(s);
  return s.done();
}
