// Checks of stomata as distributed optimisers (stomata.hpp).
//
// - EC9's closed forms: the optimal conductance at its four deficits equals the values EC9 prints (0.240844, 0.143523,
//   0.084124, 0.041374 mol m⁻² s⁻¹, within 5e−7) and so do the assimilation and transpiration at D = 0.015.
// - EC9's guard-cell rule (forward Euler, η h = 400 in molar units, 1200 steps from 0.25) reaches the closed form to
//   1e−12 at every deficit.
// - Transpiration at the optimum peaks where the closed forms say: the deficit A_max/(6.4 λ K_m) = 1.808 kPa and the
//   peak A_max/(4λ) = 3.47 mmol m⁻² s⁻¹, held to Brent's maximisation of E*(D) (relative 1e−7); the optimum closes at
//   A_max/(1.6 λ K_m).
// - The monograph's A(g) is a linear demand supplied by diffusion: solving A = k(c_i − Γ*) = g(c_a − c_i) with k = K_m
//   and c_a − Γ* = A_max/K_m gives A_max g/(g + K_m) (relative 1e−13).
// - The electron-transport-limited leaf: its slope dA/dg equals central differences (relative 1e−6), and its optimum by
//   root finding equals Brent's direct maximisation of A − 1.6 λ D g (relative 1e−6).
// - Medlyn's c_i/c_a against the exact optimum: within 10% at the declared leaf (it overestimates), and the error halves (ratio 1.6–2.4) as
//   Γ* halves at fixed ξ.
// - A leaf of 6 × 6 areoles, its sunlit half twice as capable as its shaded half: the guard cells' local rule reaches
//   the centralised Newton optimum (relative 1e−8), Φ never falls on the way, and a random start reaches the same point.
// - At κ = 0 the leaf's optimum is each areole's closed form (relative 1e−10).
// - Brightening the sunlit half closes the shaded half a little when κ > 0 and not at all when κ = 0 (the monograph's
//   hydraulic bus).
// - Telling areoles apart pays: the optimum's Φ exceeds the best uniform conductance's and the uncoupled optima's.
// - The monograph's Jensen penalty: guard cells sensing D with 5% keyed noise lose ½ Σ |A''| (g − g*)² to within 15%.
// - The monograph's sunfleck plateau holds for short flecks (period 1e−3 τ_open: relative 1e−2).
// - Materials: biodegradable, no critical raw material.

#include <physical_computing/living/stomata.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;
using namespace physical_computing::living;

int main() {
  calx::verification::Suite s;
  const LinearDemandPatch ec9;
  const double lambda = 0.0018;

  // EC9's closed forms and guard-cell rule.
  {
    const double D[4] = {0.008, 0.015, 0.025, 0.040}, printed[4] = {0.240844, 0.143523, 0.084124, 0.041374};
    double worst = 0, rule = 0;
    for (int i = 0; i < 4; i++) {
      const double g = optimal_conductance(ec9, lambda, D[i]);
      worst = std::max(worst, std::fabs(g - printed[i]));
      rule = std::max(rule, std::fabs(guard_cell_rule(ec9, lambda, D[i], 0.25, 400.0, 1200, 0.01) - g));
    }
    s.check("EC9: the optimal conductance at its four deficits", worst, 5e-7);
    const double g = optimal_conductance(ec9, lambda, 0.015);
    s.check("EC9: assimilation 13.6158 µmol and transpiration 3.4446 mmol at D = 0.015",
            std::max(std::fabs(ec9.assimilation(g) * 1e6 - 13.6158), std::fabs(transpiration(g, 0.015) * 1e3 - 3.4446)), 5e-5);
    s.check("EC9: the guard-cell rule reaches the closed form", rule, 1e-12);
  }

  // The peak of transpiration and the closing deficit.
  {
    auto e_star = [&](double D) { return transpiration(optimal_conductance(ec9, lambda, D), D); };
    const auto m = calx::optimisation::brent_minimise([&](double D) { return -e_star(D); }, 0.005, 0.06, 1e-12);
    const double dp = peak_deficit(ec9, lambda), ep = peak_transpiration(ec9, lambda), dc = closing_deficit(ec9, lambda);
    s.check("peak: the deficit A_max/(6.4 λ K_m) = 1.808 kPa (Brent)", m.x / dp - 1.0, 1e-7, std::to_string(dp * 100) + " kPa");
    s.check("peak: the transpiration A_max/(4 λ) = 3.47 mmol (Brent)", -m.f / ep - 1.0, 1e-7, std::to_string(ep * 1e3) + " mmol/(m^2 s)");
    s.require("closing: the optimum closes at A_max/(1.6 λ K_m)", optimal_conductance(ec9, lambda, dc * 1.0001) == 0 && optimal_conductance(ec9, lambda, dc * 0.999) > 0,
              std::to_string(dc * 100) + " kPa");
  }

  // The monograph's curve as a linear demand supplied by diffusion.
  {
    const double k = ec9.k_m, range = ec9.implied_drawdown_range(), gamma = 42.75e-6, ca = gamma + range;
    double worst = 0;
    for (double g : {0.01, 0.05, 0.12, 0.3, 1.0}) {
      const double ci = (g * ca + k * gamma) / (g + k);  // k (c_i − Γ*) = g (c_a − c_i)
      worst = std::max(worst, std::fabs(k * (ci - gamma) / ec9.assimilation(g) - 1.0));
    }
    s.check("linear demand: A_max g/(g + K_m) is k(c_i − Γ*) with supply by diffusion", worst, 1e-13, "c_a − Γ* = " + std::to_string(range * 1e6) + " µmol/mol");
  }

  // The electron-transport-limited leaf and Medlyn's approximation.
  {
    const ElectronTransportLeaf leaf;
    double worst = 0;
    for (double g : {0.02, 0.1, 0.3}) {
      const double h = 1e-6 * g, fd = (leaf.assimilation(g + h) - leaf.assimilation(g - h)) / (2 * h);
      worst = std::max(worst, std::fabs(leaf.slope(g) / fd - 1.0));
    }
    s.check("electron transport: dA/dg equals central differences", worst, 1e-6);
    const double D = 0.015, gs = leaf.optimal_conductance(lambda, D);
    const auto m = calx::optimisation::brent_minimise([&](double g) { return -(leaf.assimilation(g) - 1.6 * lambda * D * g); }, 1e-4, 2.0, 1e-12);
    s.check("electron transport: the optimum by root finding equals direct maximisation", m.x / gs - 1.0, 1e-6, "g* = " + std::to_string(gs));

    auto medlyn_error = [&](double gamma, double lam) {
      ElectronTransportLeaf l = leaf;
      l.gamma_star = gamma;
      const double g = l.optimal_conductance(lam, D), exact = l.intercellular(g) / l.c_a;
      return medlyn_ratio(gamma, lam, D) / exact - 1.0;
    };
    const double e0 = medlyn_error(42.75e-6, lambda), e1 = medlyn_error(42.75e-6 / 2, lambda / 2), e2 = medlyn_error(42.75e-6 / 4, lambda / 4);
    s.require("Medlyn: c_i/c_a within 10% of the exact optimum at the declared leaf", std::fabs(e0) < 0.10, "relative error " + std::to_string(e0));
    s.require("Medlyn: the error halves as Γ* halves at fixed ξ", std::fabs(e0 / e1) > 1.6 && std::fabs(e0 / e1) < 2.4 && std::fabs(e1 / e2) > 1.6 && std::fabs(e1 / e2) < 2.4,
              std::to_string(e0) + ", " + std::to_string(e1) + ", " + std::to_string(e2));
  }

  // A leaf of 6 × 6 areoles.
  {
    const std::size_t rows = 6, cols = 6;
    auto [veins, supply] = leaf_lattice(rows, cols, 2.5e-13, 2.5e-12);
    std::vector<Areole> areoles(rows * cols + 1);
    areoles.back().area = 0;
    for (std::size_t v = 0; v < rows * cols; v++) areoles[v].patch.a_max = (v % cols < cols / 2) ? 25e-6 : 12.5e-6;
    const double kappa = 3e-9;
    HydraulicLeaf leaf(veins, supply, areoles, lambda, kappa);
    const auto g0 = leaf.uncoupled_optimum();
    const auto opt = leaf.centralised_optimum(g0);
    std::vector<double> trace;
    const double tau = leaf.response_time();
    const auto run = leaf.run(g0, 40 * tau, 0.1 * tau, 1e-3, nullptr, &trace);
    double worst = 0;
    for (std::size_t v : leaf.variables()) worst = std::max(worst, std::fabs(run[v] / opt[v] - 1.0));
    bool rising = true;
    for (std::size_t k = 1; k < trace.size(); k++) rising = rising && trace[k] >= trace[k - 1] - 1e-15 * std::fabs(trace[k]);
    const auto dd = leaf.drawdown(opt);
    double maxdraw = 0, mean = 0, total = 0, area = 0;
    const auto E = leaf.transpiration(opt);
    for (std::size_t v : leaf.variables()) maxdraw = std::max(maxdraw, dd[v]), mean += dd[v] * areoles[v].area, total += E[v], area += areoles[v].area;
    mean /= area;
    s.check("leaf: the guard cells' local rule reaches the centralised optimum", worst, 1e-8,
            "drawdown up to " + std::to_string(maxdraw / 1e6) + " MPa; leaf conductance " + std::to_string(total / area / (mean / 1e6) * 1e3) + " mmol/(m^2 s MPa)");
    s.require("leaf: Φ never falls under the local rule", rising);
    calx::random::Stream r(7, 53, 0, 0);
    std::vector<double> gr(leaf.vertices(), 0.0);
    for (std::size_t v : leaf.variables()) gr[v] = r.uniform(0.01, 0.6);
    const auto run2 = leaf.run(gr, 60 * tau, 0.1 * tau);
    double worst2 = 0;
    for (std::size_t v : leaf.variables()) worst2 = std::max(worst2, std::fabs(run2[v] / opt[v] - 1.0));
    s.check("leaf: a random start reaches the same optimum (no patches)", worst2, 1e-8);

    HydraulicLeaf free_leaf(veins, supply, areoles, lambda, 0.0);
    const auto opt0 = free_leaf.centralised_optimum(g0);
    double w0 = 0;
    for (std::size_t v : leaf.variables()) w0 = std::max(w0, std::fabs(opt0[v] / g0[v] - 1.0));
    s.check("leaf: at κ = 0 the optimum is each areole's closed form", w0, 1e-10);

    // Brighten the sunlit half by a fifth.
    auto bright = areoles;
    for (std::size_t v = 0; v < rows * cols; v++)
      if (v % cols < cols / 2) bright[v].patch.a_max *= 1.2;
    HydraulicLeaf leaf_b(veins, supply, bright, lambda, kappa), free_b(veins, supply, bright, lambda, 0.0);
    const auto ob = leaf_b.centralised_optimum(leaf_b.uncoupled_optimum()), ob0 = free_b.centralised_optimum(free_b.uncoupled_optimum());
    const std::size_t shaded = 2 * cols + cols - 1;  // a shaded areole
    s.require("leaf: brightening the sunlit half closes the shaded half when κ > 0, not when κ = 0",
              ob[shaded] < opt[shaded] && std::fabs(ob0[shaded] - opt0[shaded]) < 1e-15,
              std::to_string(opt[shaded]) + " → " + std::to_string(ob[shaded]));

    const double phi = leaf.objective(opt), uniform = leaf.best_uniform_objective(), uncoupled = leaf.objective(g0);
    s.require("leaf: telling areoles apart pays (Φ above the best uniform and the uncoupled optima)", phi > uniform && phi > uncoupled,
              "gain over uniform " + std::to_string(phi / uniform - 1.0) + ", over uncoupled " + std::to_string(phi / uncoupled - 1.0));
  }

  // The monograph's Jensen penalty for noisy sensing.
  {
    calx::random::Stream r(11, 53, 1, 0);
    const double D = 0.015, gs = optimal_conductance(ec9, lambda, D);
    auto L = [&](double g) { return ec9.assimilation(g) - lambda * transpiration(g, D); };
    double loss = 0, second = 0;
    const int n = 4000;
    for (int i = 0; i < n; i++) {
      const double sensed = D * (1 + 0.05 * r.normal());
      const double g = optimal_conductance(ec9, lambda, sensed);
      loss += L(gs) - L(g);
      second += 0.5 * std::fabs(ec9.curvature(gs)) * (g - gs) * (g - gs);
    }
    s.check("Jensen: the loss of noisy sensing is ½ |A''| Var(g) to second order", loss / second - 1.0, 0.15);
  }

  // The monograph's sunfleck plateau.
  {
    const double gh = 0.24, gl = 0.08, d = 0.3, to = 300, tc = 900;
    const double sim = sunfleck_mean_conductance(gh, gl, d, 1e-3 * to, to, tc, 40000);
    s.check("sunflecks: the asymmetric plateau for short flecks", sim / sunfleck_plateau(gh, gl, d, to, tc) - 1.0, 1e-2,
            std::to_string(sim) + " against the duty average " + std::to_string(d * gh + (1 - d) * gl));
  }

  {
    const auto [veins, supply] = leaf_lattice(2, 2, 1e-12, 1e-11);
    std::vector<Areole> a(5);
    a.back().area = 0;
    const auto dsc = HydraulicLeaf(veins, supply, a, lambda, 0).describe();
    s.require("materials: biodegradable, no critical raw material", dsc.materials.critical().empty() && dsc.materials.end_of_life == computer::EndOfLife::biodegradable);
  }
  return s.done();
}
