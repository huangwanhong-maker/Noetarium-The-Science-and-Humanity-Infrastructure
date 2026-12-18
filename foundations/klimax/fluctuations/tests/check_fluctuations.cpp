#include "examples.hpp"

namespace {
using namespace examples;

void modes(Suite& s) {
  Graph g(4, {{0, 1, .5}, {0, 1, .5}, {1, 2}, {2, 3}, {3, 0}});
  s.require("connected ring", g.components() == 1 && g.size() == 4);
  const double exact[]{0, 2, 2, 4};
  for (std::size_t k = 0; k < 4; ++k)
    s.check("ring mode", g.eigenvalues()[k] - exact[k], 2e-14);
  Vector x{1, 2, 3, -1, 0, .25, .1, .2};
  auto recovered = g.transform(g.transform(x, 2), 2, true);
  for (std::size_t i = 0; i < x.size(); ++i)
    s.check("site and modal transform round trip", recovered[i] - x[i], 1e-14);
  auto j = pair(-1, 4, 0, -1);
  Dynamics shear(g, j, Vector{.2, .2});
  const auto& m = shear.modes()[0];
  s.check("stable defective leading mode", shear.growth() + 1, 2e-14);
  s.check("instantaneous transient growth", m.reactivity - 1, 2e-14);
  s.check("finite transient norm", m.gain(1) - (2 + std::sqrt(5.)) * std::exp(-1.), 2e-14);
  s.check("long time decay", m.gain(40), 1e-14);
  s.check("identity at zero", m.gain(0) - 1, 2e-14);
  auto noise = Stationary(shear, {Matrix::identity(2), Matrix(2), {}});
  auto c = noise.modal_covariance(0, 0);
  s.check("same decay as scalar OU, amplified variance", c(0, 0) - 4.5, 1e-12);
  s.check("cross covariance", c(0, 1) - 1, 1e-12);
  Dynamics spiral(g, pair(-1, -3, 3, -1), Vector{0, 0});
  s.check("oscillation frequency", std::abs(spiral.modes()[0].leading.imag()) - 3, 2e-14);
  s.require("undamped neutral graph is not diffusion-unstable", !Dynamics(g, Matrix(1), Vector{1}).diffusion_unstable());
}

void slow(Suite& s) {
  Graph g(2, {{0, 1}});
  auto system = [&](double d) { return Dynamics(g, pair(.8, 1, -1.8, -1), Vector{.1, d}); };
  auto process = [&](double d) { return Stationary(system(d), {Matrix::identity(2), Matrix(2), {}}); };
  auto before = process(.95), near = process(.99999);
  s.require("the contrast is the slowing mode", near.dynamics().fastest() == 1 && near.dynamics().growth() < 0);
  s.require("a positive nonuniform growth destabilizes the pair", system(1.01).diffusion_unstable());
  s.require("uniform instability is different", !Dynamics(g, scalar(1), Vector{.1}).diffusion_unstable());
  rejected(s, "stationary statistics undefined at onset", [&] { process(1.); });
  rejected(s, "stationary statistics undefined above onset", [&] { process(1.01); });
  auto report = [](const Stationary& f) { return spatial_moments(f, Vector{1, 0}); };
  auto a = report(before), b = report(near);
  s.check("mean sensor misses all of the divergent mode", a.mean_variance - b.mean_variance, 1.e-11);
  s.require("spatial variance diverges", b.dispersion > 1000 * a.dispersion);
  s.check("one contrast mode", b.roughness / b.dispersion - 2, 1.e-12);
  const Vector contrast{.5, 0, -.5, 0};
  auto ac = [&](const Stationary& f) { return f.covariance(contrast, contrast, 5) / f.covariance(contrast, contrast); };
  s.require("contrast decorrelation slows", ac(near) > .999 && ac(before) < .95);
  auto common = Stationary(system(.99999), {Matrix(2), Matrix(2), {{1, 0, 1, 0}}});
  s.check("uniform drive cannot excite the divergent contrast", report(common).dispersion, 1.e-20);
  s.check("shared source remains visible in mean", report(common).mean_variance - common.modal_covariance(0, 0)(0, 0) / 2,
          1.e-12);
}

void forcing(Suite& s) {
  Graph g(3, {{0, 1, 2}});
  s.require("one disconnected site", g.components() == 2);
  auto d = Dynamics(g, scalar(-1), Vector{.5});
  auto edge = Stationary(d, {scalar(0), scalar(.6), {}});
  const auto w = spatial_moments(edge, Vector{1});
  s.check("conservative link noise vanishes in the spatial average", w.mean_variance, 1.e-15);
  s.check("contrast rate and edge-noise strength", w.within_components - .4 / 3, 2.e-15);
  s.check("energy of the edge", w.roughness - 1.6 / 3, 1.e-14);
  s.check("zero uniform covariance", edge.modal_covariance(0, 1)(0, 0), 0.);
  auto local = Stationary(d, {scalar(2), scalar(0), {}});
  auto m = spatial_moments(local, Vector{1});
  s.check("mean for disconnected graph", m.mean_variance - 1. / 3, 1.e-14);
  s.check("about global mean", m.dispersion - 4. / 9, 1.e-14);
  s.check("about separate component means", m.within_components - 1. / 9, 1.e-14);
  auto all = Stationary(d, {scalar(2), scalar(.6), {{.2, -.4, .5}}});
  auto drive = Stationary(d, {scalar(0), scalar(0), {{.2, -.4, .5}}});
  const Vector x{1., -1., 0}, y{0, 0, 1.};
  s.check("shared source across the disconnected site", drive.covariance(x, y) - .6 * .5 / 4, 2.e-15);
  s.check("positive lag applies the contrast rate", drive.covariance(x, y, .4) - .075 * std::exp(-1.2), 2.e-15);
  s.check("negative lag applies the isolated-site rate", drive.covariance(x, y, -.4) - .075 * std::exp(-.4), 2.e-15);
  const Complex expected = .6 * .5 / (Complex{3, 1.3} * Complex{1, -1.3});
  s.check("complex cross spectrum, including phase", std::abs(drive.spectrum(x, y, 1.3) - expected), 2.e-14);
  for (double omega : {-3., -.1, 0., .1, 3.}) {
    auto xy = all.spectrum(x, y, omega);
    s.check("Hermitian spectrum", std::abs(xy - std::conj(all.spectrum(y, x, omega))), 1.e-14);
    s.check("frequency reflection", std::abs(xy - std::conj(all.spectrum(x, y, -omega))), 1.e-14);
    s.require("spectral Cauchy-Schwarz",
              std::norm(xy) <= all.spectrum(x, x, omega).real() * all.spectrum(y, y, omega).real() + 1.e-13);
    s.check("independent forcing is additive",
            std::abs(all.spectrum(x, x, omega) - local.spectrum(x, x, omega) - edge.spectrum(x, x, omega) -
                     drive.spectrum(x, x, omega)),
            1.e-14);
  }
}

void invalid(Suite& s) {
  auto f = field();
  rejected(s, "empty graph", [] { Graph(0, {}); });
  rejected(s, "self-link", [] { Graph(2, {{0, 0}}); });
  rejected(s, "bad endpoint", [] { Graph(2, {{2, 1}}); });
  rejected(s, "negative weight", [] { Graph(2, {{1, 0, -1}}); });
  rejected(s, "unresolved weak link", [] { Graph(3, {{0, 1, 1.e-19}, {2, 1, 1}}); });
  rejected(s, "nonfinite drift", [] { Dynamics(Graph(1, {}), scalar(NAN), Vector{1}); });
  rejected(s, "negative diffusion", [] { Dynamics(Graph(1, {}), scalar(-1), Vector{-.1}); });
  rejected(s, "invalid coordinate count", [] { Dynamics(Graph(1, {}), scalar(-1), Vector{}); });
  rejected(s, "asymmetric covariance", [&] { Stationary(f.dynamics(), {pair(1, 0, 1, 1), Matrix(2), {}}); });
  rejected(s, "indefinite covariance", [&] { Stationary(f.dynamics(), {Matrix(2), pair(1, 2, 2, 1), {}}); });
  rejected(s, "malformed forcing", [&] { Stationary(f.dynamics(), {Matrix(2), Matrix(2), {{1, 2}}}); });
  rejected(s, "incompatible sensor", [&] { f.covariance(Vector(4), Vector(10)); });
  rejected(s, "invalid lag", [&] { f.covariance(Vector(10), Vector(10), INFINITY); });
  rejected(s, "invalid frequency", [&] { f.spectrum(Vector(10), Vector(10), NAN); });
  rejected(s, "invalid mode", [&] { f.modal_covariance(0, 5); });
  rejected(s, "invalid gain time", [&] { f.dynamics().modes()[0].gain(-1); });
}
} // namespace

int main() {
  calx::verification::Suite suite;
  modes(suite);
  slow(suite);
  forcing(suite);
  invalid(suite);
  return suite.done();
}
