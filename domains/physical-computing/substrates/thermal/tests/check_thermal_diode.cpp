// Checks of the thermal diode (thermal_diode.hpp).
//
// The lattice (Li, Wang and Casati's parameters, 16 + 16 sites, h = 0.05, relaxation 4000, measurement 40000, 20
// batches; errors by batch means):
// - Forward bias (the stiffly pinned segment's bath at θ = 0.3, the other at 0.05): the current is positive by more
//   than four standard errors.
// - Rectification: J₊ − 4σ₊ over |J₋| + 4σ₋ exceeds 2 (J₋ with the baths exchanged): the forward current is at
//   least twice the reverse even at the pessimistic ends of both intervals.
// - The forward branch is superlinear: J₊(0.3, 0.05) − 2.5 J₊(0.15, 0.05) exceeds four standard errors (a linear
//   conductor gives exactly zero, the biases being in the ratio 2.5; the second current measured over 120000).
// - Equilibrium (both baths at 0.175): the mean current is zero within four standard errors.
// - The harmonic counterpart (each potential replaced by its curvature) carries exactly opposite currents under
//   opposite biases (Green's function, relative 1e−12): no rectification without nonlinearity.
// The bulk junction (two 1 mm bars):
// - Separable (κ_A = 2 (T/300)^−1, κ_B = 0.5 (T/300)^−1 W/(m K), lengths 1 and 3 mm): J(T_R, T_L) = −J(T_L, T_R) to
//   the root finder's tolerance (relative 1e−10), the monograph's Kirchhoff-transform lemma.
// - Non-separable (κ_A = (T/300)^−1, κ_B = (T/300)^{+1}, 400 K and 300 K): the current in each direction agrees
//   with a finite-volume solution of ∂ₓ(κ ∂ₓT) = 0 by Picard iteration on 800 cells (relative 1e−4), and so
//   does the rectification ratio (absolute 1e−4).
// - No negative differential thermal resistance: J rises with T_A on a grid from 301 K to 600 K, separable or not.

#include <physical_computing/thermal/thermal_diode.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace physical_computing::thermal;

namespace {

template <class... A>
std::string numbers(const char* format, A... a) {
  char text[256];
  std::snprintf(text, sizeof text, format, a...);
  return text;
}

// Steady ∂ₓ(κ(x, T) ∂ₓT) = 0 on [0, ℓ_A + ℓ_B] by finite volumes (faces' conductance the two half cells in
// series, the ends held through half a cell) and Picard iteration; returns the current from the A end.
double finite_volume_current(const BulkJunction& b, double Ta, double Tb, int cells) {
  const double L = b.length_a + b.length_b, dx = L / cells;
  std::vector<double> T(cells);
  for (int i = 0; i < cells; i++) T[i] = Ta + (Tb - Ta) * (i + 0.5) / cells;
  auto kappa = [&](int i, double t) {
    const double x = (i + 0.5) * dx;
    return x < b.length_a ? b.conductivity_a * std::pow(t / b.reference_temperature, b.exponent_a) : b.conductivity_b * std::pow(t / b.reference_temperature, b.exponent_b);
  };
  double J = 0;
  for (int it = 0; it < 500; it++) {
    std::vector<double> k(cells), g(cells + 1);
    for (int i = 0; i < cells; i++) k[i] = kappa(i, T[i]);
    g[0] = k[0] / (0.5 * dx), g[cells] = k[cells - 1] / (0.5 * dx);
    for (int f = 1; f < cells; f++) g[f] = 1 / (0.5 * dx / k[f - 1] + 0.5 * dx / k[f]);
    // Tridiagonal: (g_f + g_{f+1}) T_i − g_f T_{i−1} − g_{f+1} T_{i+1} = boundary terms.
    std::vector<double> a(cells), d(cells), c(cells), r(cells, 0.0);
    for (int i = 0; i < cells; i++) a[i] = -g[i], c[i] = -g[i + 1], d[i] = g[i] + g[i + 1];
    r[0] += g[0] * Ta, r[cells - 1] += g[cells] * Tb;
    for (int i = 1; i < cells; i++) {
      const double m = a[i] / d[i - 1];
      d[i] -= m * c[i - 1], r[i] -= m * r[i - 1];
    }
    std::vector<double> x(cells);
    x[cells - 1] = r[cells - 1] / d[cells - 1];
    for (int i = cells - 2; i >= 0; i--) x[i] = (r[i] - c[i] * x[i + 1]) / d[i];
    double change = 0;
    for (int i = 0; i < cells; i++) change = std::fmax(change, std::fabs(x[i] - T[i]));
    T = x;
    J = g[0] * (Ta - T[0]);
    if (change < 1e-11) break;
  }
  return J;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  const LatticeDiode diode;
  const LatticeDiode::Run run;
  LatticeDiode::Run longer = run;
  longer.measure = 120000;
  const auto forward = diode.current(0.3, 0.05, 11, run), reverse = diode.current(0.05, 0.3, 12, run), half = diode.current(0.15, 0.05, 13, longer);
  s.require("lattice: forward current positive by more than 4 standard errors", forward.flux > 4 * forward.flux_error, numbers("J₊ = %.3e ± %.2e", forward.flux, forward.flux_error));
  {
    const double low = (forward.flux - 4 * forward.flux_error) / (std::fabs(reverse.flux) + 4 * reverse.flux_error);
    s.require("lattice: rectification, (J₊ − 4σ₊)/(|J₋| + 4σ₋) > 2", low > 2, numbers("J₋ = %.3e ± %.2e, bound %.3f", reverse.flux, reverse.flux_error, low));
    const double excess = forward.flux - 2.5 * half.flux, excess_error = std::hypot(forward.flux_error, 2.5 * half.flux_error);
    s.require("lattice: superlinear forward branch, J₊(0.3) − 2.5 J₊(0.15) > 4σ", excess > 4 * excess_error, numbers("J₊(0.15) = %.3e ± %.2e, excess %.3e ± %.2e", half.flux, half.flux_error, excess, excess_error));
  }
  {
    const auto eq = diode.current(0.175, 0.175, 14, run);
    s.check("lattice in equilibrium: mean current zero, within 4 standard errors", eq.flux, 4 * eq.flux_error);
  }
  s.check("harmonic counterpart: J(θ_R, θ_L) = −J(θ_L, θ_R) exactly (relative)", (diode.harmonic_current(0.3, 0.05) + diode.harmonic_current(0.05, 0.3)) / diode.harmonic_current(0.3, 0.05), 1e-12);

  {
    BulkJunction sep;
    sep.length_a = 1e-3, sep.length_b = 3e-3, sep.conductivity_a = 2, sep.conductivity_b = 0.5, sep.exponent_a = -1, sep.exponent_b = -1;
    const double jf = sep.current(400, 300).first, jr = sep.current(300, 400).first;
    s.check("bulk junction, separable κ = f(x) g(T): J(T_R, T_L) = −J(T_L, T_R) (relative; Brent's tolerance)", (jf + jr) / jf, 1e-10);
    BulkJunction ns;
    ns.exponent_a = -1, ns.exponent_b = 1;
    const double fvf = finite_volume_current(ns, 400, 300, 800), fvr = finite_volume_current(ns, 300, 400, 800);
    const double ef = ns.current(400, 300).first, er = ns.current(300, 400).first;
    s.check("bulk junction, non-separable: Kirchhoff current = finite volumes, both directions (relative)", std::fmax(std::fabs(fvf / ef - 1), std::fabs(fvr / er - 1)), 1e-4);
    s.check("bulk junction, non-separable: rectification (J₊ − |J₋|)/|J₋| = finite volumes'", ns.rectification(300, 100) - (fvf - std::fabs(fvr)) / std::fabs(fvr), 1e-4);
    bool rising = true;
    for (const BulkJunction* b : {&sep, &ns}) {
      double last = -1e300;
      for (double Ta = 301; Ta <= 600; Ta += 1) {
        const double J = b->current(Ta, 300).first;
        rising = rising && J > last;
        last = J;
      }
    }
    s.require("bulk junction: J rises with T_A from 301 to 600 K, separable or not (no NDTR)", rising);
  }
  return s.done();
}
