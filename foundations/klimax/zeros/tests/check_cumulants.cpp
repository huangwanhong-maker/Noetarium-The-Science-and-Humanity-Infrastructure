#include <klimax/zeros/cumulants.hpp>
#include <klimax/zeros/contour.hpp>
#include <klimax/criticality/ising.hpp>
#include "expect.hpp"

using namespace klimax::zeros;
int main() {
  calx::verification::Suite s;
  Probe field{Axis::field, 0};
  auto ex = expand(Transform({1, 0, {{0, 0, 7}, {0, 1, 3}}}, field), 0, 12);
  const long double p = .3L, v = p * (1 - p);
  s.check("Bernoulli variance", ex.cumulant(2) - v, 1e-15);
  s.check("Bernoulli skew cumulant", ex.cumulant(3) - v * (1 - 2 * p), 1e-15);
  s.check("Bernoulli fourth cumulant", ex.cumulant(4) - v * (1 - 6 * v), 1e-15);
  s.check("Bernoulli fifth cumulant", ex.cumulant(5) - v * (1 - 2 * p) * (1 - 12 * v), 1e-15);
  s.check("Bernoulli sixth cumulant", ex.cumulant(6) - v * (1 + v * (-30 + 120 * v)), 1e-14);
  s.check("order independent effective fraction", ex.effective_fraction - 1, 1e-15);
  auto spins = Transform({1, 0, {{0, -1}, {0, 1}}}, field);
  auto series = expand(spins, 0, 48);
  s.check("log cosh order 8", series.cumulant(8) + 272, 1e-12);
  s.check("log cosh order 12", series.cumulant(12) + 353792, 1e-9);
  s.check("vanishing odd order", series.cumulant(37), 0);
  s.check("isolated closest pair at high order",
          std::abs(nearest_pair(series, 40).upper - Complex(0, std::numbers::pi_v<long double> / 2)), 1e-14);
  s.require("odd prediction is uninformative", !nearest_pair(series, 19).prediction_error);
  s.require("increasing order separates farther roots",
            *nearest_pair(series, 18).prediction_error < *nearest_pair(series, 6).prediction_error);
  auto scaled = expand(Transform({1, 0, {{0, 97}, {0, 103}}}, field), 0, 36);
  s.check("shift and scale of field", std::abs(nearest_pair(scaled, 28).upper * 3.L - nearest_pair(series, 28).upper),
          1e-14);
  s.check("scale of variance", scaled.cumulant(2) - 9, 1e-14);
  auto off = expand(spins, .47L, 36);
  s.check("nonzero expansion origin",
          std::abs(nearest_pair(off, 28).upper - Complex(0, std::numbers::pi_v<long double> / 2)), 1e-11);

  const auto bc = .5L * std::asinh(1.L);
  for (int L : {2, 3, 5, 7}) {
    auto h = klimax::criticality::ising_torus(L, L);
    auto beta = Transform(h, {Axis::beta, 0});
    auto field = Transform(h, {Axis::field, bc});
    auto a = expand(beta, bc, 28), b = expand(field, 0, 28);
    auto r = klimax::criticality::reweight(h, bc);
    std::string name = std::to_string(L) + " x " + std::to_string(L);
    s.check(name + " heat capacity", a.cumulant(2) * bc * bc / (L * L) - r.heat_capacity, 1e-14);
    s.check(name + " fluctuation response", b.cumulant(2) * bc / (L * L) - r.susceptibility, 3e-14);
    s.check(name + " Binder from cumulants", -b.cumulant(4) / (3 * b.cumulant(2) * b.cumulant(2)) - *r.binder, 1e-14);
    auto fisher = isolate(beta, {.15L, .56L, .5L / L, 1.16L / L});
    auto estimate = nearest_pair(a, 24);
    s.check(name + " thermal root from high cumulants", std::abs(estimate.upper - fisher.z), 3e-6);
    s.require(name + " smaller thermal prediction error",
              *estimate.prediction_error < *nearest_pair(a, 4).prediction_error);
    auto field_zero = isolate(field, {-.8L / (L * L), .8L / (L * L), 1.L / (L * L), 3.L / (L * L)});
    s.check(name + " field root from high cumulants", std::abs(nearest_pair(b, 24).upper - field_zero.z), 4e-10);
    s.require(name + " field prediction error below tolerance", *nearest_pair(b, 24).prediction_error < 1e-9);
  }
  rejects<std::invalid_argument>(s, "missing holdout", [&] { nearest_pair(ex, 9); });
  rejects<std::invalid_argument>(s, "out-of-range pair index", [&] { nearest_pair(ex, SIZE_MAX); });
  rejects<std::invalid_argument>(s, "too high order", [&] { expand(spins, 0, 49); });
  rejects<std::invalid_argument>(s, "no variance order", [&] { expand(spins, 0, 1); });
  rejects<std::out_of_range>(s, "mean not retained", [&] { ex.cumulant(1); });
  rejects<std::out_of_range>(s, "uncomputed order", [&] { ex.cumulant(13); });
  rejects<std::domain_error>(s, "constant conjugate", [&] { expand(Transform({1, 0, {{0, 1}, {2, 1}}}, field), 0, 8); });
  rejects<std::domain_error>(s, "fully collapsed tilt", [&] { expand(spins, 1e6, 8); });
  rejects<std::domain_error>(s, "singular recurrence", [&] { nearest_pair({0, 1, 1, {0, 0, 1, 1, 1, 1, 1}}, 2); });
  rejects<std::domain_error>(s, "real inverse roots", [&] { nearest_pair({0, 1, 1, {0, 0, 0, 1, 3, 8, 21}}, 2); });
  rejects<std::domain_error>(s, "no signal", [&] { nearest_pair({0, 1, 1, {0, 0, 0, 0, 0, 0, 0}}, 2); });
  return s.done();
}
