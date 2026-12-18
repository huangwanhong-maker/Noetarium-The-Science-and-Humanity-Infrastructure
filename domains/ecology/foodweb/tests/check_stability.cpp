#include "common.hpp"
#include <ecology/foodweb/stability.hpp>

namespace {
void transient(Suite& s) {
  const auto j = matrix(2, {-1, 4, 0, -1});
  const auto r = stability(j);
  s.require("stable Jordan block", r.regime == Regime::stable);
  s.check("asymptotic decay", r.abscissa + 1, 1e-14);
  s.check("e-folding time", *r.return_time - 1, 1e-14);
  s.check("positive reactivity", r.reactivity - 1, 1e-14);
  s.check("fastest direction", std::abs(r.fastest_direction[0]) - std::sqrt(.5), 1e-13);
  const auto g = pulse_gain(j, 1.);
  s.check("Jordan block exponential", error((std::exp(1.) * g.propagator).a, {1, 4, 0, 1}), 1e-12);
  s.check("closed-form singular value", g.amplification - (2 + std::sqrt(5.)) / std::exp(1.), 1e-13);
  s.check("unit shock", norm(g.pulse) - 1, 1e-14);
  s.check("attains reported gain", norm(g.response) - g.amplification, 1e-13);
  s.check("small-time gain derivative", (pulse_gain(j, 1e-6).amplification - 1) / 1e-6 - r.reactivity, 1e-6);
  s.check("zero duration", pulse_gain(j, 0).amplification - 1, 1e-14);
  s.check("long term decay", pulse_gain(j, 40).amplification, 1e-14);
  s.check("finite pulse", error(response(j, {0, 1}, {0, 0}, 1), {4 / std::exp(1.), 1 / std::exp(1.)}), 1e-13);
  s.check("press equilibrium", error(press(j).a, {1, 4, 0, 1}), 1e-13);
  s.check("persistent forcing limit", error(response(j, {1, -1}, {1, 1}, 60), {5, 1}), 1e-12);
  s.check("singular finite press", error(response(Matrix(2), {1, 0}, {1, 2}, 3), {4, 6}), 1e-13);
  s.check("superposition at two horizons",
          error(response(j, {1, 3}, {.2, -.1}, 2), response(j, response(j, {1, 3}, {.2, -.1}, .4), {.2, -.1}, 1.6)),
          1e-12);
}

void noise(Suite& s) {
  const auto j = matrix(2, {-1, 0, 0, -2});
  const auto q = matrix(2, {2, 1, 1, 4});
  const auto v = variability(j, q);
  s.check("diagonal drift covariance", error(v.covariance.a, {1, 1. / 3, 1. / 3, 1}), 1e-12);
  s.check("sum of variances", v.total_variance - 2, 1e-12);
  s.check("variance of sum", v.aggregate_variance - 8. / 3, 1e-12);
  s.check("synchrony", *v.synchrony - 2. / 3, 1e-12);
  s.check("maximum trace susceptibility", v.worst_per_unit - .5, 1e-13);
  s.check("largest forcing on slower mode", std::abs(v.worst_direction[0]) - 1, 1e-13);
  s.require("inactive forcing", !variability(j, Matrix(2)).synchrony);
  const auto damp = (-1.) * Matrix::identity(2);
  const auto opposing = variability(damp, matrix(2, {1, -1, -1, 1}));
  s.check("anticorrelated forcing cancels in total", opposing.aggregate_variance, 1e-12);
  s.check("zero synchrony", *opposing.synchrony, 1e-12);
  s.check("perfect synchrony", *variability(damp, matrix(2, {1, 1, 1, 1})).synchrony - 1, 1e-13);
}

void reference(Suite& s) {
  const auto j = matrix(3, {-1.2, -.35, .25, .45, -.65, -.7, .1, .9, -.3});
  const auto q = matrix(3, {1, .1, .2, .1, 2, 0, .2, 0, .7});
  const auto r = stability(j);
  s.check("complex spectrum abscissa", r.abscissa + .6101782178768, 1e-12);
  double frequency = 0;
  for (auto z : r.spectrum)
    frequency = std::max(frequency, z.imag());
  s.check("oscillation frequency", frequency - .768561016344, 1e-12);
  s.check("SciPy reactivity", r.reactivity + .23898589396365333, 1e-12);
  s.check("SciPy SVD", pulse_gain(j, 1.4).amplification - .6823496818485169, 1e-12);
  s.check("SciPy press",
          error(press(j).a, {.9215302987992, .1340407707344, .4551801172857, .0726054174812, .3741971516336,
                             -.8126221725775, .5249930187099, 1.1672717118123, 1.0471935213627}),
          1e-12);
  const auto v = variability(j, q);
  s.check("SciPy Lyapunov",
          error(v.covariance.a, {.5303319298642, -.1630033440175, .3173885817239, -.1630033440175, 1.2865904470261,
                                 .1290924351788, .3173885817239, .1290924351788, 1.659740166111}),
          1e-12);
  s.check("SciPy adjoint", v.worst_per_unit - 1.4387172298122823, 1e-12);
  s.check("Lyapunov residual", v.residual, 1e-13);
  Matrix unit(3);
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t k = 0; k < 3; ++k)
      unit(i, k) = v.worst_direction[i] * v.worst_direction[k];
  s.check("rank-one noise attains maximum", variability(j, unit).total_variance - v.worst_per_unit, 1e-12);
  s.require("given noise bounded by worst trace", v.total_variance <= 3.7 * v.worst_per_unit);
}

void cases(Suite& s) {
  const auto unstable = matrix(2, {1, 0, 0, -1});
  const auto j = matrix(2, {-1, 0, 0, -1e-12});
  s.require("unstable", stability(unstable).regime == Regime::unstable);
  s.require("no unstable return time", !stability(unstable).return_time);
  s.require("near-zero unresolved", stability(j).regime == Regime::unresolved);
  s.require("explicit resolution", stability(j, 1e-14).regime == Regime::stable);
  s.require("zero spectrum", stability(Matrix(2)).regime == Regime::unresolved);
  s.check("small units", stability((-1e-15) * Matrix::identity(1)).abscissa + 1e-15, 1e-27);
  s.require("invalid tolerance", rejects([&] { stability(j, inf); }));
  s.require("unstable press", rejects([&] { press(unstable); }));
  s.require("unstable noise", rejects([&] { variability(unstable, Matrix(2)); }));
  s.require("invalid horizon", rejects([&] { pulse_gain(j, -1); }));
  s.require("missing horizon", rejects([&] { response(j, {1, 1}, {0, 0}, missing); }));
  s.require("bad initial", rejects([&] { response(j, {1}, {0, 0}, 1); }));
  s.require("bad noise dimension", rejects([&] { variability(j, Matrix(1)); }));
  s.require("asymmetric noise", rejects([] { variability((-1.) * Matrix::identity(2), matrix(2, {1, 1, 0, 1})); }));
  s.require("indefinite noise", rejects([] { variability((-1.) * Matrix::identity(2), matrix(2, {1, 2, 2, 1})); }));
  s.require("nonfinite coefficient", rejects([] { stability(matrix(1, {missing})); }));
}
} // namespace

int main() {
  Suite s;
  transient(s);
  noise(s);
  reference(s);
  cases(s);
  return s.done();
}
