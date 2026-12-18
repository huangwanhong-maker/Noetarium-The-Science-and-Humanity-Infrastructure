#include "common.hpp"
#include <economics/targeting/allocation.hpp>

static void lotteries(Suite& s) {
  calx::random::Stream rng(414, 1, 2, 3);
  Vector rates{0., .75, .25, .125, .5, .5, .5, .375, 1.};
  Labels groups{1, 1, 1, 2, 2, 2, 3, 3, 3};
  Vector counts(rates.size());
  bool valid = true;
  constexpr int trials = 50000;
  for (int j = 0; j < trials; ++j) {
    auto seats = draw(rates, groups, rng);
    int total = std::accumulate(seats.begin(), seats.end(), 0);
    int a = seats[0] + seats[1] + seats[2], b = seats[3] + seats[4] + seats[5];
    valid = valid && seats[0] == 0 && seats.back() == 1 && total == 4 && a == 1 && (b == 1 || b == 2);
    for (Index i = 0; i < rates.size(); ++i)
      counts[i] += seats[i];
  }
  s.require("every draw meets total and group quotas", valid);
  for (Index i = 0; i < rates.size(); ++i)
    s.check("marginal preserved", counts[i] / trials - rates[i], .009);
  auto same = rng;
  s.require("reproducible stream", draw(rates, groups, rng) == draw(rates, groups, same));
  bool fractional = true;
  double mean = 0;
  for (int j = 0; j < trials; ++j) {
    auto seats = draw({.1, .9, .3}, {2, 1, 3}, rng);
    auto n = std::accumulate(seats.begin(), seats.end(), 0);
    mean += n;
    fractional = fractional && (n == 1 || n == 2);
  }
  s.require("fractional total rounded to neighboring integers", fractional);
  s.check("fractional mean", mean / trials - 1.3, .009);
  rejects(s, "lottery labels", [&] { draw(rates, {}, rng); });
  rejects(s, "invalid probabilities", [&] { draw({NAN}, {3}, rng); });
}

static void shifts(Suite& s) {
  Evaluation e{{3., -5., 2., 0.}, {}, calx::linalg::Matrix(4), 0, 0, 0, {}};
  Vector l{0., .2, .1, .1}, u{.4, .5, .5, .2};
  for (auto v : e.estimates)
    e.bounds.push_back({{}, {v - 1, v + 2}});
  auto stress = composition(e, l, u);
  // Integral tenths: every vertex lies in the enumerated grid because
  // every coordinate but one must be fixed to a box endpoint.
  double lo = 1e9, hi = -1e9;
  for (int a = 0; a <= 4; ++a)
    for (int b = 2; b <= 5; ++b)
      for (int c = 1; c <= 5; ++c)
        for (int d = 1; d <= 2; ++d) {
          if (a + b + c + d != 10) continue;
          double score = (3. * a - 5. * b + 2. * c) / 10.;
          lo = std::min(lo, score);
          hi = std::max(hi, score);
        }
  s.check("worst mixture", stress.worst.value - lo, 1.e-14);
  s.check("best mixture", stress.best.value - hi, 1.e-14);
  s.check("propagated lower limit", stress.simultaneous.value().low - lo + 1., 1.e-14);
  s.check("propagated upper limit", stress.simultaneous.value().high - hi - 2., 1.e-14);
  s.check("minimizer mass", std::accumulate(stress.worst.shares.begin(), stress.worst.shares.end(), 0.) - 1., 1.e-14);
  s.check("worst group reaches upper cap", stress.worst.shares[1] - .5, 1.e-14);
  rejects(s, "empty simplex", [&] { composition(e, l, {.1, .2, .1, .2}); });
  rejects(s, "too many commitments", [&] { composition(e, u, u); });
  rejects(s, "out-of-range share", [&] { composition(e, {-.1, .2, .1, .1}, u); });
  e.bounds.clear();
  s.require("optional confidence propagation", !composition(e, l, u).simultaneous);
}

int main() {
  Suite s;
  lotteries(s);
  shifts(s);
  return s.done();
}
