#include "common.hpp"
#include <air_quality/receptor/ambiguity.hpp>
#include <numeric>

namespace {
const auto profiles = r({{1, 2, 1, 0}, {1, 1, .3, 2}});
Panel table() {
  auto x = r({{2, NAN, -1, 3}, {7, 2, 3, 5}, {9, 12, 5, 1}, {8, 0, 11, 2}, {INFINITY, 3, 6, 52}});
  auto u = r({{1, NAN, 1, .2}, {2, 1, 1, 1}, {.7, .6, 1, .5}, {1, .3, .8, 1}, {0, .2, .6, .5}});
  std::vector<bool> mask(x.a.size(), true);
  mask[1] = mask[16] = false;
  return {x, u, mask};
}

void oracle(Suite& s) {
  // Independent scipy.optimize.nnls alternating solves. For Huber,
  // multiply rows by sqrt(min(1,1.5/abs(r))) at each half-step.
  const auto data = table();
  const auto plain = factorize(data, profiles, {.sweeps = 2, .accelerate = false});
  const auto robust = factorize(data, profiles, {.sweeps = 2, .accelerate = false, .huber = 1.5});
  s.require("sweep limit reported", !plain.converged && !robust.converged && robust.losses.size() == 3);
  s.require("explicit mask", plain.diagnostics.count == 18 && robust.diagnostics.count == 18);
  s.require("robust outliers", robust.diagnostics.downweighted > 0 && !plain.diagnostics.downweighted);
  s.check("signed weighted objective", plain.diagnostics.q - 187.26332621238024, 1e-9);
  s.check("Huber objective", robust.diagnostics.objective - 82.06762916065378, 1e-9);
  s.check("retain unmodified Q", robust.diagnostics.q - 254.10946076619496, 1e-9);
  s.check(
      "profiles two sweeps",
      diff(plain.model.profiles.a, Values{.30173244431727303, .47498821959688725, .22327933608583975, 0,
                                          .49203248416992107, .02446239512829636, .05506863058899258, .42843649011279}),
      1e-11);
  s.check("contributions two sweeps",
          diff(plain.model.contributions.a,
               Values{0, 6.83931026423975, 4.785319494294011, 11.809318690746121, 25.057071845631153, 2.541044265543428,
                      .9513720761290992, 12.48687603614225, 0, 121.25848291792786}),
          1e-10);
  s.check(
      "robust profiles",
      diff(robust.model.profiles.a, Values{.3144766883490288, .48220800202778674, .20331530962318436, 0, .4294132945617421,
                                           .03286733472377075, .06773325460477671, .4699861161097106}),
      1e-11);
  s.check("robust contributions",
          diff(robust.model.contributions.a,
               Values{0, 6.248752439869716, 4.721097289511167, 11.281826541701273, 24.857220142494374, 2.299298093612897,
                      0, 8.15705040632217, 0, 103.30945480168226}),
          1e-10);
  s.check("species diagnostics sum",
          std::accumulate(plain.diagnostics.by_species.begin(), plain.diagnostics.by_species.end(), 0.) -
              plain.diagnostics.q,
          1e-11);
  const auto& model = robust.model;
  const auto rescaled = Factors{model.contributions, model.profiles};
  auto alt = rescaled;
  for (std::size_t i = 0; i < alt.contributions.rows; ++i)
    alt.contributions(i, 1) *= 1e6;
  for (std::size_t j = 0; j < alt.profiles.cols; ++j)
    alt.profiles(1, j) /= 1e6;
  const auto d = assess(data, alt, 1.5);
  s.check("KKT invariant to factor scaling", d.stationarity - robust.diagnostics.stationarity, 1e-12);
  s.check("Q invariant to factor scaling", d.q - robust.diagnostics.q, 1e-11);
}

void optimization(Suite& s) {
  const Panel one(r({{1, 2}, {2, 4}, {3, 6}}), r({{2, .6}, {.5, 1}, {.7, .9}}));
  const auto fit = factorize(one, r({{1, .5}}), {.tolerance = 1e-9});
  s.require("rank one fit stationary", fit.converged && !fit.diagnostics.inactive);
  s.check("recover unit-sum profile", diff(fit.model.profiles.a, Values{1. / 3, 2. / 3}), 1e-8);
  s.check("recover contributions", diff(fit.model.contributions.a, Values{3, 6, 9}), 1e-7);
  const auto exact = factorize(one, r({{1, 2}, {1, 2}}));
  s.require("inactive factor handled", exact.converged && exact.diagnostics.inactive == 1);
  const Panel blank(r({{-1, -2}, {0, 0}}), r({{2, .5}, {1, 1}}));
  const auto empty = factorize(blank, r({{1, 1}}));
  s.require("all negative and zero", empty.diagnostics.inactive == 1);
  s.check("signed data not clipped", empty.diagnostics.q - 16.25, 1e-12);

  const auto data = table();
  const auto reference = starts(data, 2, 4, 715, {.sweeps = 80, .huber = 2});
  const auto second = starts(data, 2, 4, 715, {.sweeps = 80, .huber = 2});
  bool ok = true, identical = true;
  double error = 0;
  for (std::size_t k = 0; k < reference.size(); ++k) {
    const auto& fit1 = reference[k];
    for (std::size_t i = 1; i < fit1.losses.size(); ++i)
      ok &= fit1.losses[i] <= fit1.losses[i - 1] + 1e-10;
    identical &= fit1.losses == second[k].losses;
    const auto& f = fit1.model.profiles;
    for (std::size_t j = 0; j < f.rows; ++j) {
      const auto row = f.row(j);
      if (detail::norm(row)) error = std::max(error, std::abs(1 - std::accumulate(row.begin(), row.end(), 0.)));
    }
  }
  s.require("monotone accelerated sweeps", ok);
  s.require("deterministic multiple starts", identical && reference.size() == 4);
  s.require("starts are distinct", reference[0].losses[0] != reference[1].losses[0]);
  s.check("normalization after acceleration", error, 1e-13);
}

void rotations(Suite& s) {
  // F(t)=(.75-.5t,.25+.5t), mixture fractions 1/4,1/2,3/4.
  const Factors model{r({{3, 1}, {2, 2}, {1, 3}, {0, 0}}), r({{.75, .25}, {.25, .75}})};
  Rotation pair(model, 0, 1);
  const auto& lim = pair.limits();
  s.check("geometric left lower", lim.left_min + .5, 1e-13);
  s.check("geometric left upper", lim.left_max - .25, 1e-13);
  s.check("geometric right lower", lim.right_min - .75, 1e-13);
  s.check("geometric right upper", lim.right_max - 1.5, 1e-13);
  const auto low = pair.minimum_right(), high = pair.maximum_right();
  s.check("same central sample can be 20 percent right", low.contributions(1, 1) - .8, 1e-13);
  s.check("or 80 percent right", high.contributions(1, 1) - 3.2, 1e-13);
  s.check("right endpoint can omit first tracer", low.profiles(1, 0), 1e-13);
  s.check("observational equivalence", diff((low.contributions * low.profiles).a, (high.contributions * high.profiles).a),
          1e-13);
  bool covered = true;
  double error = 0;
  for (int a = 0; a <= 20; ++a)
    for (int b = 0; b <= 20; ++b) {
      const auto m =
          pair.at(std::lerp(lim.left_min, lim.left_max, a / 20.), std::lerp(lim.right_min, lim.right_max, b / 20.));
      error = std::max(error, diff((m.contributions * m.profiles).a, (model.contributions * model.profiles).a));
      for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 2; ++j) {
          const auto part = [&](const Factors& v) { return v.contributions(i, 1) * v.profiles(1, j); };
          covered &= part(low) <= part(m) + 1e-13 && part(m) <= part(high) + 1e-13;
        }
    }
  s.require("simultaneous extrema of every chemical contribution", covered);
  s.check("441 rotations preserve data", error, 1e-13);
  auto mixed = model;
  mixed.contributions = r({{1, 2, 3}, {2, 3, 3}, {3, 2, 1}});
  mixed.profiles = r({{1.5, .5}, {.1, .2}, {.25, .75}});
  const auto alt = Rotation(mixed, 0, 2).maximum_right();
  s.check("unaltered products in a larger model",
          diff((mixed.contributions * mixed.profiles).a, (alt.contributions * alt.profiles).a), 1e-13);
  s.require("inadmissible rotation", refused([&] { pair.at(.26, .9); }));
  s.require("invalid factor indices", refused([&] { Rotation(model, 0, 2); }));
  s.require("same factor", refused([&] { Rotation(model, 0, 0); }));
  s.require("coincident profiles", refused([&] { Rotation({model.contributions, r({{.5, .5}, {.5, .5}})}, 0, 1); }));
  s.require("constant mixture fraction", refused([&] { Rotation({r({{1, 2}, {2, 4}}), model.profiles}, 0, 1); }));
}

void invalid(Suite& s) {
  auto f = profiles;
  s.require("empty panel", refused([] { Panel({}, {}); }));
  s.require("nonfinite data", refused([] { Panel(r({{INFINITY}}), r({{1}})); }));
  s.require("zero observed uncertainty", refused([] { Panel(r({{0}}), r({{0}})); }));
  s.require("negative uncertainty", refused([] { Panel(r({{0}}), r({{-1}})); }));
  s.require("fully missing row", refused([] { Panel(r({{0}}), r({{1}}), {false}); }));
  s.require("invalid mask", refused([&] { Panel(f, f, {true}); }));
  s.require("missing tracer",
            refused([&] { factorize(Panel(f, f, {true, true, true, false, true, true, true, false}), f); }));
  s.require("invalid rank", refused([] { starts(table(), 5, 1, 0); }));
  s.require("invalid starts", refused([] { starts(table(), 2, 0, 0); }));
  s.require("invalid sweep count", refused([&] { factorize(table(), f, {.sweeps = 0}); }));
  s.require("nonpositive stopping tolerance", refused([&] { factorize(table(), f, {.tolerance = 0}); }));
  s.require("nonpositive Huber cutoff", refused([&] { factorize(table(), f, {.huber = 0}); }));
  s.require("incompatible diagnostic dimensions", refused([&] { assess(table(), {f, f}); }));
  s.require("empty initial profile", refused([&] { factorize(table(), Rectangular(1, 4)); }));
  f(0, 2) = -1;
  s.require("negative start", refused([&] { factorize(table(), f); }));
}
} // namespace
int main() {
  Suite s;
  oracle(s);
  optimization(s);
  rotations(s);
  invalid(s);
  return s.done();
}
