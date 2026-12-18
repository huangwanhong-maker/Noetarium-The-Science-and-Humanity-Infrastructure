#include "common.hpp"

#include <functional>
#include <random>

namespace {
void remap(Suite& s) {
  const Grid coarse({100000, 70000, 40000, 0});
  const auto hybrid = Grid::hybrid(Values{0., 5000., 20000., 0.}, Values{1., .75, .3, 0.}, 100000.);
  s.check("hybrid levels", difference(hybrid.interfaces(), Values{100000., 80000., 50000., 0.}), 1.e-11);
  const auto x = Values{3., 6., 8.};
  const Overlap map(coarse, hybrid);
  const auto y = map.apply(x);
  s.check("split crosses source levels", difference(y.partial, Values{2., 5., 10.}), 1.e-13);
  s.check("preserve total", sum(y.partial) - sum(x), 1.e-13);
  s.check("no background supplied", sum(y.added), 0.);
  s.check("no truncation", y.omitted, 0.);
  const auto a = Column::affine(10., Values{2., 5., 10.}, Values{.5, 1., 1.5});
  s.check("recovers prior", a(y.partial) - 10., 1.e-12);
  s.check("affine composition", a.on_source(map)(x) - 10., 1.e-12);
  const Grid gap({95000, 80000, 50000, 10000});
  const Overlap incomplete(gap, coarse);
  s.require("no silent surface or top fill", refused([&] { incomplete.apply(x); }));
  s.check("pressure fractions", difference(incomplete.target_coverage(), Values{5. / 6, 1., .75}), 1.e-13);
  const Values prior{6., 12., 20.};
  const auto fill = incomplete.apply(x, prior);
  s.check("explicit background", difference(fill.added, Values{1., 0., 5.}), 1.e-13);
  s.check("filled mass", sum(fill.partial) - sum(fill.added) - sum(x), 1.e-12);
  s.check("kernel intercept carries background", a.on_source(incomplete, prior)(x) - a(fill.partial), 1.e-12);
  const auto trimmed = Overlap(coarse, gap).apply(prior);
  s.check("discarded pressure outside target", trimmed.omitted - 6., 1.e-12);
  s.check("truncated mass", sum(trimmed.partial) + trimmed.omitted - sum(prior), 1.e-12);
  const auto disjoint = Overlap(Grid({80000., 70000.}), Grid({50000., 0.})).apply(Values{7.}, Values{3.});
  s.require("disjoint column fully explicit", disjoint.omitted == 7. && disjoint.partial == Values{3.});
  const Grid g({100000, 80000, 40000});
  const auto dry = partial_columns(g, Values{1.e-9, 2.e-9}, Values{0., .25}, 10., .025);
  s.check("hydrostatic mole fractions", difference(dry, Values{8.e-5, 2.4e-4}), 1.e-18);
}
void refinement(Suite& s) {
  // Density 2p in normalized pressure, integrated exactly on source
  // layers. Interpolation of its cumulative p^2 on a uniform grid
  // at p=1/3 has error 2/(9 n^2) whenever n is a power of two.
  const Grid target({100000., 100000. / 3, 0.});
  for (int n = 2; n <= 256; n *= 2) {
    Values edges{100000.}, amount;
    for (int i = 1; i <= n; ++i) {
      const double p = 1. - double(i) / n;
      edges.push_back(100000. * p);
      amount.push_back((2. * (n - i) + 1.) / (n * n));
    }
    const auto upper = Overlap(Grid(edges), target).apply(amount).partial[1];
    s.check("second-order cumulative convergence", upper - 1. / 9. - 2. / (9. * n * n), 1.e-14);
  }
}

void properties(Suite& s) {
  std::mt19937 rng(2168);
  const auto draw = [&]() {
    Values edges{100000., 0.};
    for (int i = 0; i < 9; ++i)
      edges.push_back(double(rng() % 99990 + 1));
    std::sort(edges.begin(), edges.end(), std::greater<>());
    edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
    return Grid(edges);
  };
  for (int trial = 0; trial < 50; ++trial) {
    const auto a = draw(), b = draw();
    const Overlap w(a, b);
    Values x(a.layers()), k(b.layers());
    for (auto& v : x)
      v = double(rng() % 1000) / 500.;
    for (auto& v : k)
      v = double(rng() % 1000) / 250. - 2.;
    const auto y = w.apply(x);
    s.check("conservation under irregular layers", sum(y.partial) - sum(x), 1.e-12);
    s.check("adjoint identity", dot(w.pullback(k), x) - dot(k, y.partial), 1.e-12);
    Values reference;
    Values cumulative{0.};
    for (double v : x)
      cumulative.push_back(cumulative.back() + v);
    const auto mass = [&](double p) {
      const auto& levels = a.interfaces();
      auto i = std::lower_bound(levels.begin(), levels.end(), p, std::greater<>()) - levels.begin();
      if (!i) return 0.;
      return cumulative[i] - (p - levels[i]) * x[i - 1] / a.depth(i - 1);
    };
    for (std::size_t j = 0; j < b.layers(); ++j)
      reference.push_back(mass(b.interfaces()[j + 1]) - mass(b.interfaces()[j]));
    s.check("independent cumulative interpolation", difference(reference, y.partial), 1.e-12);
  }
}
void retrieval(Suite& s) {
  const Troposphere op(Values{.25, .5, 1., 1.2}, 2., 1., 2);
  const Values partial{6., 3., 1., 500.};
  const auto result = op.compare(8., partial);
  s.check("exclude levels above tropopause", result.model - 10., 1.e-14);
  s.check("kernel includes uppermost layer", result.simulated - 8., 1.e-14);
  s.check("new air mass factor", result.adjusted.air_mass_factor - .8, 1.e-14);
  s.check("model-observation match under alternative prior", result.adjusted.vertical - 10., 1.e-14);
  s.check("slant invariant", result.adjusted.vertical * result.adjusted.air_mass_factor - 8., 1.e-14);
  s.check("retrieved profile scale invariance", dot(result.gradient, partial), 1.e-14);
  s.check("same shape, same adjustment", op.compare(8., Values{12., 6., 2., 0.}).adjusted.vertical - 10., 1.e-14);
  s.check("signed observed column stays signed", op.compare(-1., partial).adjusted.vertical + 1.25, 1.e-14);
  s.check("offset from stripe and stratosphere", separate(47., 3., 20., 2., .5) - 8., 1.e-14);
  s.check("retain a negative residual", separate(42., 3., 20., 2., .5) + 2., 1.e-14);
  for (std::size_t j = 0; j < 4; ++j) {
    auto plus = partial, minus = partial;
    plus[j] += 1.e-5;
    minus[j] -= 1.e-5;
    const double finite = (op.compare(8., plus).adjusted.vertical - op.compare(8., minus).adjusted.vertical) / 2.e-5;
    s.check("shape derivative", finite - result.gradient[j], 1.e-9);
  }
  s.check("common shape scale has zero first-order uncertainty", Errors{Values(4), {partial}}.variance(result.gradient),
          1.e-23);
  const Troposphere insensitive(Values{0., 0., 1.}, 1., 1., 1);
  s.check("zero model prediction valid", insensitive.observation()(Values{1., 1., 1.}), 0.);
  s.require("zero response cannot define new AMF", refused([&] { insensitive.compare(0., Values{1., 1., 1.}); }));
}
void errors(Suite& s) {
  s.require("invalid pressure order", refused([] { Grid g({50000., 100000.}); }));
  s.require("no repeated edge", refused([] { Grid g({5., 5.}); }));
  s.require("negative pressure", refused([] { Grid g({10., -1.}); }));
  s.require("invalid hybrid dimensions", refused([] { Grid::hybrid(Values{0.}, Values{1., 0.}, 100000.); }));
  s.require("invalid humidity", refused([] { partial_columns(Grid({10., 0.}), Values{.2}, Values{1.}); }));
  s.require("fraction units checked", refused([] { partial_columns(Grid({10., 0.}), Values{2.}, Values{0.}); }));
  s.require("invalid top", refused([] { Troposphere t(Values{1.}, 1., 1., 1); }));
  s.require("zero AMF", refused([] { replace_amf(1., 0., 1.); }));
  s.require("negative shape", refused([] { Troposphere(Values{1.}, 1., 1., 0).compare(1., Values{-1.}); }));
  s.require("missing profile", refused([] { Column{Values{.5}}(Values{NAN}); }));
  s.require("missing kernel", refused([] { Column{Values{NAN}}(Values{1.}); }));
  s.require("negative noise sd", refused([] { Errors{Values{-1.}}.variance(Values{1.}); }));
  s.require("shared pattern size mismatch", refused([] { Errors{Values{1.}, {Values{1., 2.}}}.variance(Values{1.}); }));
}
} // namespace
int main() {
  Suite s;
  remap(s);
  properties(s);
  refinement(s);
  retrieval(s);
  errors(s);
  return s.done();
}
