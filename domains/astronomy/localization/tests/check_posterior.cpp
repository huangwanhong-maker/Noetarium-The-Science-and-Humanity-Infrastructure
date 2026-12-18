#include "common.hpp"
#include <astronomy/localization/volume.hpp>
namespace {
void radial(Suite& s) {
  Distance d(0, 2);
  const double pi = std::numbers::pi;
  s.check("Maxwell mean", d.mean() - 4 * std::sqrt(2 / pi), 1e-13);
  s.check("Maxwell variance", std::pow(d.standard_deviation(), 2) - 4 * (3 - 8 / pi), 1e-13);
  s.check("Maxwell normalization", std::exp(d.log_normalization()) - .5, 1e-14);
  for (double x : {1., 2., 3., 8., 16.}) {
    const double z = x / 2;
    s.check("Maxwell CDF", d.cdf(x) - std::erf(z / std::sqrt(2.)) + z * std::sqrt(2 / pi) * std::exp(-.5 * z * z), 5e-15);
    s.check("Maxwell density", d.density(x) - .5 * std::sqrt(2 / pi) * z * z * std::exp(-.5 * z * z), 5e-15);
  }
  // Independent adaptive integration of the rescaled radial kernel.
  for (auto [mu, mean, sd, cdf, log_norm] : std::array<std::array<double, 5>, 5>{
           {{-100, .02998801078669987, .017310128222211067, .5767763570581831, 5014.0419016408305},
            {-6, .4549283791179806, .2519323225892277, .5698745572651628, 23.75057614043528},
            {-2, .943700763448707, .47119777394307955, .5538202933573009, 5.155303896207511},
            {1, 2.1257212688375335, .7791215284211314, .520947379561688, -.6547494413319452},
            {27, 27.073972602739723, .9986329556303807, .5000134235906848, -6.593044534142445}}}) {
    Distance x(mu, 1);
    s.check("scaled mean", x.mean() - mean, 1e-12);
    s.check("central SD", x.standard_deviation() - sd, 1e-12);
    s.check("CDF at mean", x.cdf(mean) - cdf, 2e-13);
    s.check("log normalization", x.log_normalization() - log_norm, 2e-12);
    s.check("support", x.probability(0, INFINITY) - 1, 1e-15);
    for (double p : {1.e-9, .02, .5, .9, 1. - 1.e-9})
      s.check("inverse CDF", x.cdf(x.quantile(p)) - p, 1e-13);
  }
  s.require("direct tail above 10 sigma", d.probability(20., 21.) > 1e-22 && d.cdf(20.) > 1 - 1e-14);
  s.require("bad scale", rejects([] { Distance(1, 0); }));
  s.require("not finite", rejects([] { Distance(INFINITY, 1); }));
  s.require("ordered shell", rejects([&] { d.probability(1, 0); }));
  s.require("no negative distances", rejects([&] { d.cdf(-1); }));
  s.require("invalid probability", rejects([&] { d.quantile(NAN); }));
  s.require("support endpoints", d.quantile(0) == 0 && std::isinf(d.quantile(1)));
}
void volume(Suite& s) {
  std::vector<Tile> t;
  Distance radial(0, 2);
  for (auto c : Coverage::sky().cells())
    t.push_back({c, 1 / (4 * std::numbers::pi), radial});
  Posterior all(t);
  for (double f : {.001, .3, .5, .99}) {
    auto z = credible_volume(all, f);
    s.check("Maxwell ball", z.volume / (4 * std::numbers::pi / 3 * std::pow(radial.quantile(f), 3)) - 1, 1e-11);
    s.check("enclosed mass", z.mass - f, 2e-14);
    s.require("all directions", z.sectors.size() == 12);
  }
  for (double mu : {-100., -5., -.25, 2., 100.}) {
    Distance d(mu, 1);
    auto [a, b] = d.interval(1.8);
    s.check("log drop at outer edge", std::log(d.density(b) / (b * b)) - d.log_volume_peak() + 1.8, 1e-11);
    if (a > 0)
      s.check("log drop at inner edge", std::log(d.density(a) / (a * a)) - d.log_volume_peak() + 1.8, 1e-11);
    else
      s.require("truncated at zero", mu < 2.);
  }
  auto z = credible_volume(Posterior(sample()), .9);
  s.check("conditional on measured subset", z.mass - .675, 1e-13);
  s.check("measured fraction", z.represented - .75, 1e-15);
  for (auto& x : t)
    x.distance.reset();
  s.require("no direction modeled", rejects([&] { credible_volume(Posterior(t), .9); }));
  s.require("invalid mass", rejects([&] { credible_volume(all, 1); }));
}
void maps(Suite& s) {
  auto t = sample();
  std::reverse(t.begin(), t.end());
  Posterior sky(t);
  double a = face(0).area();
  auto c = sky.credible(.6);
  s.check("tied bin", c.above, 0);
  s.check("all tied", c.through - .75, 1e-15);
  s.check("fractional area", c.area(.6) - 1.2 * a, 1e-15);
  s.check("threshold including ties", sky.region(c.density).area() - 1.5 * a, 1e-15);
  s.require("strict threshold", sky.region(c.density, false).empty());
  s.check("mass in subcells", sky.mass(face(1)) - .25, 1e-15);
  auto cut = Coverage(std::array{Cell(4).child(0), Cell(4).child(3)});
  s.check("mask has two holes in one map cell", sky.mass(cut) - .25, 1e-15);
  s.check("mixed coverage", sky.mass((face(0) - cut) | face(1) | face(2)) - .75, 1e-15);
  s.require("ancestor lookup", sky.locate(Cell(5).child(2).child(1)).cell == Cell(5).child(2));
  s.require("ambiguous cell", rejects([&] { sky.locate(Cell(5)); }));
  s.require("empty input", rejects([] { Posterior p({}); }));
  auto f = sky.radial(Coverage::sky());
  s.check("valid distances", f.represented - .75, 1e-15);
  s.check("unlocated distances", f.unknown - .25, 1e-15);
  auto r = sky.shell(Coverage::sky(), 1., 4.);
  s.check("bounds", r.upper - r.lower - .25, 1e-15);
  s.check("shell lower", r.lower - .5 * Distance(3, .5).probability(1, 4) - .25 * Distance(0, 1).probability(1, 4), 1e-15);
  s.check("whole support", sky.shell(Coverage::sky(), 0, INFINITY).lower - 1, 1e-15);
  s.check("empty support", sky.shell(Coverage::sky(), 0, 0).upper, 0);
  auto x = sample();
  x[0].density = 0;
  x.back().density = .5 / a;
  Posterior other(x);
  auto similarity = compare(sky, other);
  s.check("overlap", similarity.overlap - .5, 1e-15);
  s.check("affinity", similarity.affinity - .5, 1e-15);
  s.check("JS divergence", similarity.js - .5 * std::log(2.), 1e-15);
  x.erase(x.begin());
  s.require("missing cells", rejects([&] { Posterior p(x); }));
  x = sample();
  x.push_back(x.front());
  s.require("repeated cells", rejects([&] { Posterior p(x); }));
  x = sample();
  x[1].density = 1;
  s.require("mass drift", rejects([&] { Posterior p(x); }));
  x[1].density = -1;
  s.require("negative probability", rejects([&] { Posterior p(x); }));
  s.require("invalid rank", rejects([&] { sky.credible(0); }));
}
} // namespace
int main() {
  Suite s;
  radial(s);
  maps(s);
  volume(s);
  return s.done();
}
