// Checks of hierarchical chemical computation (hierarchical.hpp).
//
// - The manuscript's module at δ = 0 lumps strongly (physis), its lumped rates equal the macro generator (within
//   10⁻¹⁵), and the closure error vanishes from the skewed start (0.9, 0.1, 0, 0, 0, 0) and from every vertex for
//   t ≤ 10 (within 10⁻¹³).
// - The macro generator: stationary law (11, 10, 14)/35 and eigenvalues −1.55 ± 0.217945i (within 10⁻⁶); its
//   Dobrushin rate is 1 and the defect's row norm 2δ (within 10⁻¹⁴).
// - The manuscript's sweep from the skewed start, read on its grid t = 0.1, 0.2, …, 2: max ‖e‖∞ = 0.002662,
//   0.005278, 0.010378 (δ = 0.05, 0.1, 0.2, original family) and max ‖e‖₁ = 0.035391, 0.049242 (δ = 0.35, 0.5,
//   re-balanced), within 10⁻⁶.
// - The uniform bound ½‖e(t)‖₁ ≤ (‖Q_δV − VQ_M‖_row/2α)(1 − e^{−αt}) holds from every vertex for t in (0, 20], for
//   δ = 0.05 … 0.2 (original) and 0.05 … 0.5 (re-balanced).
// - Composition: the twelve-state finer level lumps onto the six microstates and onto the three macrostates, its
//   lumped rates equal to the micro and macro generators (within 10⁻¹⁴).
// - The bond with vibrations: the aggregated two-state chain has k̄₀₁/k̄₁₀ = e^{−βF} at ε = 0.1, 0.01, 0.001
//   (within 10⁻¹²): the statics of the elimination are exact.
// - Its relaxation rate approaches the full chain's slow eigenvalue at first order in ε: the relative error falls by
//   a factor between 8 and 12 for each tenfold fall of ε.
// - The Ising ring: Z_{2N}(K) = A^N Z_N(K′) for N = 4, 8, 16 and K = 0.3, 1.2 (within 10⁻¹²), and K falls from 1.2
//   below 0.05 in eight decimations (the engine's assertion).

#include <physical_computing/chemical/hierarchical.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace physical_computing;
namespace sm = physis::statistical_mechanics;

int main() {
  calx::verification::Suite s;
  const auto blocks = chemical::HierarchicalModule::blocks();
  const auto M = chemical::HierarchicalModule::macro();

  {
    const auto k = chemical::HierarchicalModule{}.micro();
    const auto L = sm::strongly_lumpable(k, blocks);
    const auto lumped = sm::lumped(k, blocks);
    double worst = L.lumpable ? L.discrepancy : INFINITY;
    for (std::size_t a = 0; a < 3; a++)
      for (std::size_t b = 0; b < 3; b++)
        if (a != b) worst = std::max(worst, std::fabs(lumped(a, b) - M(a, b)));
    s.check("module: lumps strongly at delta = 0 onto the manuscript's macro generator", worst, 1e-15);
    double closure = 0;
    std::vector<std::vector<double>> starts = {{0.9, 0.1, 0, 0, 0, 0}};
    for (std::size_t i = 0; i < 6; i++) {
      std::vector<double> e(6, 0.0);
      e[i] = 1;
      starts.push_back(e);
    }
    for (const auto& p0 : starts)
      for (double t : {0.1, 0.5, 2.0, 10.0})
        for (double x : chemical::closure_error(k, blocks, M, p0, t)) closure = std::max(closure, std::fabs(x));
    s.check("module: closure error vanishes at delta = 0 from every start", closure, 1e-13);
  }

  {
    const auto pi = sm::stationary(M);
    const auto ev = calx::linalg::eigenvalues(sm::generator(M));
    double worst = std::max({std::fabs(pi[0] - 11.0 / 35), std::fabs(pi[1] - 10.0 / 35), std::fabs(pi[2] - 14.0 / 35)});
    for (const auto& z : ev)
      if (std::abs(z) > 1e-9) worst = std::max({worst, std::fabs(z.real() + 1.55), std::fabs(std::fabs(z.imag()) - 0.217945)});
    const double k05 = chemical::defect_row_norm(chemical::HierarchicalModule{0.05}.micro(), blocks, M);
    const double extra = std::max(std::fabs(chemical::dobrushin_rate(M) - 1), std::fabs(k05 - 0.1));
    s.check("module: macro law (11, 10, 14)/35, eigenvalues -1.55 +- 0.217945i; Dobrushin rate 1, defect 2 delta", worst + 1e5 * extra, 1e-6);
  }

  {
    const std::vector<double> p0{0.9, 0.1, 0, 0, 0, 0};
    struct Row { double delta; bool rebalanced; bool l1; double want; };
    const std::vector<Row> rows = {{0.05, false, false, 0.002662}, {0.10, false, false, 0.005278}, {0.20, false, false, 0.010378},
                                   {0.35, true, true, 0.035391},   {0.50, true, true, 0.049242}};
    double worst = 0;
    for (const auto& r : rows) {
      const auto k = chemical::HierarchicalModule{r.delta, r.rebalanced}.micro();
      double best = 0;
      for (int i = 1; i <= 20; i++) {
        double l1 = 0, li = 0;
        for (double x : chemical::closure_error(k, blocks, M, p0, 0.1 * i)) l1 += std::fabs(x), li = std::max(li, std::fabs(x));
        best = std::max(best, r.l1 ? l1 : li);
      }
      worst = std::max(worst, std::fabs(best - r.want));
    }
    s.check("module: the manuscript's leakage sweep reproduced on its grid", worst, 1e-6);
  }

  {
    double worst = 0;
    for (bool rb : {false, true})
      for (double d : {0.05, 0.1, 0.2, 0.35, 0.5}) {
        if (!rb && d > 0.2) continue;
        const auto k = chemical::HierarchicalModule{d, rb}.micro();
        for (std::size_t i = 0; i < 6; i++) {
          std::vector<double> p0(6, 0.0);
          p0[i] = 1;
          for (double t = 0.05; t <= 20; t *= 1.25) {
            double l1 = 0;
            for (double x : chemical::closure_error(k, blocks, M, p0, t)) l1 += std::fabs(x);
            worst = std::max(worst, 0.5 * l1 / chemical::leakage_bound(k, blocks, M, t));
          }
        }
      }
    s.check("module: uniform Duhamel-Dobrushin bound holds from every vertex (largest ratio)", worst, 1.0);
  }

  {
    const chemical::HierarchicalModule H{0.0};
    const auto f = H.finer();
    std::vector<std::size_t> to6(12), to3(12);
    for (std::size_t i = 0; i < 12; i++) to6[i] = i / 2, to3[i] = blocks[i / 2];
    const auto L6 = sm::strongly_lumpable(f, to6), L3 = sm::strongly_lumpable(f, to3);
    const auto l6 = sm::lumped(f, to6), l3 = sm::lumped(f, to3), k = H.micro();
    double worst = (L6.lumpable && L3.lumpable) ? std::max(L6.discrepancy, L3.discrepancy) : INFINITY;
    for (std::size_t a = 0; a < 6; a++)
      for (std::size_t b = 0; b < 6; b++)
        if (a != b) worst = std::max(worst, std::fabs(l6(a, b) - k(a, b)));
    for (std::size_t a = 0; a < 3; a++)
      for (std::size_t b = 0; b < 3; b++)
        if (a != b) worst = std::max(worst, std::fabs(l3(a, b) - M(a, b)));
    s.check("composition: the finer level lumps onto the micro and the macro generators", worst, 1e-14);
  }

  {
    double worst = 0;
    std::vector<double> err;
    for (double e : {1e-1, 1e-2, 1e-3}) {
      chemical::BondWithVibrations B;
      B.epsilon = e;
      const auto c = B.bond_chain();
      worst = std::max(worst, std::fabs(c(0, 1) / c(1, 0) / std::exp(-B.beta * B.effective_free_energy()) - 1));
      err.push_back(std::fabs((c(0, 1) + c(1, 0)) / B.slow_rate() - 1));
    }
    s.check("bond: the aggregated chain has the effective free energy exactly at every epsilon", worst, 1e-12);
    const double r1 = err[0] / err[1], r2 = err[1] / err[2];
    s.require("bond: its relaxation rate approaches the slow eigenvalue at first order in epsilon", r1 > 8 && r1 < 12 && r2 > 8 && r2 < 12,
              "relative errors " + std::to_string(err[0]) + ", " + std::to_string(err[1]) + ", " + std::to_string(err[2]));
  }

  {
    double worst = 0;
    for (std::size_t N : {4u, 8u, 16u})
      for (double K : {0.3, 1.2}) {
        using I = chemical::IsingDecimation;
        const double lhs = I::ring_partition(2 * N, K), rhs = std::pow(I::factor(K), static_cast<double>(N)) * I::ring_partition(N, I::next(K));
        worst = std::max(worst, std::fabs(lhs / rhs - 1));
      }
    double K = 1.2;
    for (int i = 0; i < 8; i++) K = chemical::IsingDecimation::next(K);
    s.check("Ising: decimation exact, Z_2N(K) = A^N Z_N(K'); K below 0.05 after eight steps", K < 0.05 ? worst : INFINITY, 1e-12);
  }
  return s.done();
}
