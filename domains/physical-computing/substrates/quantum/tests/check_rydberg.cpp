// Checks of physical_computing/quantum/rydberg.hpp against exact propagators, closed forms, brute force and the
// claims of ch. 42 of *Emerging Computing for Climate Changes* (Huang 2026).
//
// 1. The integrator, closed: three atoms under a held drive against exact diagonalisation (physis's spin_models):
//    the error at a step of 1 ns below the commutator bound of Childs et al. (2021) for this very splitting
//    (physis's product_formula_error_bound, the diagonal terms ordered before the drive), and of order 2 (the ratio
//    of errors at 2 ns and 1 ns within 0.3 of 4). Open: two atoms with decay and dephasing against the exact GKSL
//    propagator (physis's lindblad.hpp): below 10⁻⁴ at 1 ns, and of order 2.
// 2. Rabi oscillation and blockade: atoms far apart each oscillate as sin²(Ωt/2) (10⁻⁶); a pair at V = 1000 Ω
//    oscillates between |00⟩ and the symmetric single excitation as sin²(√2 Ωt/2), |11⟩ held below 10⁻⁴ (10⁻³).
// 3. Landau–Zener: one atom under a linear sweep of Δ from −D to D, D = 200 Ω, stays in |0⟩ with probability
//    exp(−πΩ²/(2v)) at three rates v (within 0.01: starting and reading in the diabatic basis at a finite D mixes in
//    the other adiabatic state with amplitude Ω/(2D) at each end, so the probability moves by at most about
//    2(Ω/D)√(P(1 − P)) ≤ Ω/D = 0.005).
// 4. Decay: four atoms prepared in |1111⟩, Ω = 0, decay γ₁ and dephasing: P(1111) = e^{−4γ₁T} and every ⟨n_i⟩ =
//    e^{−γ₁T}, at γ₁T = 0.5 (10⁻¹²): the global survival e^{−Nγ_BBR T} of ch. 42's analog precision wall.
// 5. Ch. 42's theorem on random unit-disk graphs (300 jittered subsets of a 4 × 4 grid, 7 to 11 atoms; brute force
//    over every bitstring): with ε_tail < Δ < C₆/R_edge⁶ every ground state is a maximal independent set, and with
//    ½ α ε_tail < Δ as well a maximum one. Counted: no failure, and both conditions met in some instances.
// 6. Ch. 42's lattice claims, against Σ_{(m,n)≠0}(m² + n²)⁻³ = 4ζ(3)β(3): at the centre of a 41 × 41 square grid
//    (edges between nearest neighbours) ε_tail/(C₆/a⁶) is 4ζ(3)β(3) − 4 = 0.659, and on the king's lattice (edges to
//    diagonals) ε_tail/(C₆/(√2a)⁶) is 8(4ζ(3)β(3) − 4.5) = 1.27 (each within 10⁻⁴, the truncated tail beyond
//    twenty spacings being below 2 × 10⁻⁵); on the 3 × 3 square grid no detuning meets both conditions, yet brute
//    force finds the ground state a maximum independent set throughout the window (a sufficient condition, not
//    necessary).
// 7. The adiabatic sweep on the 3 × 3 grid (a = 6 µm, Ω_max = 2π × 4 MHz, Δ from −2π × 16 to 2π × 12 MHz, ramps of
//    a tenth): the success (probability of reading a maximum independent set) rises with the sweep time over 0.1,
//    0.4, 1.6 and 6.4 µs, and at 6.4 µs (Ω_max T = 161) is within 0.01 of the adiabatic theorem's limit 1 (a slow
//    enough sweep ends in the final Hamiltonian's ground state, unique and the maximum independent set here, by
//    check 6).
// 8. Ch. 42's wall-plug law at its worked figures: 25 mW an atom; P(10⁴) = 10.25 kW and the ratio 24.4 to 25 W a
//    superconducting qubit; the crossover at P_base/(25 W − 25 mW) = 400.4 atoms below which the tweezers draw more
//    (computer::crossover); a sweep of 10⁵ shots at 5 Hz as 2.05 × 10⁸ J in the account, five of seven boundaries
//    missing; the marks of the platform.
// Findings printed after the checks: the success against sweep time with and without noise, the counts of check 5,
// the margins of check 6, and the text's ranges recomputed.

#include <physical_computing/quantum/rydberg.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <physis/quantum/lindblad.hpp>
#include <physis/quantum/spin_models.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace physical_computing::quantum;
namespace pq = physis::quantum;
namespace pc = physical_computing::computer;

namespace {
constexpr double pi = std::numbers::pi;
constexpr double MHz = 2 * pi * 1e6;  // rad/s
constexpr double um = 1e-6, us = 1e-6;

std::vector<Atom> grid(std::size_t rows, std::size_t columns, double a) {
  std::vector<Atom> out;
  for (std::size_t r = 0; r < rows; r++)
    for (std::size_t c = 0; c < columns; c++) out.push_back({c * a, r * a});
  return out;
}
double vector_error(const std::vector<Complex>& x, const std::vector<Complex>& y) {
  double e = 0;
  for (std::size_t i = 0; i < x.size(); i++) e += std::norm(x[i] - y[i]);
  return std::sqrt(e);
}
double matrix_error(const pq::Operator& x, const pq::Operator& y) {
  double e = 0;
  for (std::size_t i = 0; i < x.a.size(); i++) e = std::max(e, std::abs(x.a[i] - y.a[i]));
  return e;
}
// 4ζ(3)β(3): ζ(3) (Apéry's constant) and β(3) = π³/32.
double square_lattice_sum() { return 4 * 1.2020569031595942854 * pi * pi * pi / 32; }
}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. The integrator.
  {
    const std::vector<Atom> atoms{{0, 0}, {6 * um, 0}, {3 * um, 5 * um}};
    const double Omega = 4 * MHz, Delta = 3 * MHz, t = 0.5 * us;
    const auto sp = pq::diagonalise(pq::rydberg(atoms, rubidium_70s_c6, Omega, Delta));
    std::vector<Complex> psi0(8, Complex(0, 0));
    psi0[0] = 1;
    const auto exact = pq::evolve_exactly(sp, psi0, t);
    double err[2];
    for (int k = 0; k < 2; k++) {
      RydbergArray r({atoms, rubidium_70s_c6, 0, 0, k == 0 ? 2e-9 : 1e-9, 1});
      const double in[2] = {Omega, Delta};
      r.apply(in, t);
      err[k] = vector_error(r.amplitudes(), exact);
    }
    const double bound = pq::product_formula_error_bound(pq::rydberg(atoms, rubidium_70s_c6, Omega, Delta), t, 500);
    std::printf("closed integrator: error %.3e at 2 ns, %.3e at 1 ns (commutator bound %.3e), ratio %.3f\n", err[0], err[1], bound, err[0] / err[1]);
    s.check("rydberg: closed splitting within the commutator bound at 1 ns (error − bound)", std::max(0.0, err[1] - bound), 1e-12);
    s.check("rydberg: closed splitting of order 2 (error ratio − 4)", err[0] / err[1] - 4, 0.3);

    const std::vector<Atom> pair{{0, 0}, {7 * um, 0}};
    const double g1 = 2e5, gphi = 5e5, Om2 = 3 * MHz, De2 = 1 * MHz, t2 = 1 * us;
    const auto h = pq::rydberg(pair, rubidium_70s_c6, Om2, De2);
    const pq::OpenSpinEvolution forms(h, {{g1, gphi}, {g1, gphi}}, 1e-9);
    const auto L = pq::lindbladian(pq::dense(h), forms.jump_operators());
    const pq::Operator exact_rho = pq::evolved(L, pq::basis_state(4, 0), t2);
    double oerr[2];
    for (int k = 0; k < 2; k++) {
      RydbergArray r({pair, rubidium_70s_c6, g1, gphi, k == 0 ? 2e-9 : 1e-9, 1});
      const double in[2] = {Om2, De2};
      r.apply(in, t2);
      oerr[k] = matrix_error(r.density(), exact_rho);
    }
    std::printf("open integrator: error %.3e at 2 ns, %.3e at 1 ns, ratio %.3f\n", oerr[0], oerr[1], oerr[0] / oerr[1]);
    s.check("rydberg: open splitting against the exact GKSL propagator at 1 ns", oerr[1], 1e-4);
    s.check("rydberg: open splitting of order 2 (error ratio − 4)", oerr[0] / oerr[1] - 4, 0.3);
  }

  // 2. Rabi oscillation and blockade.
  {
    const double Omega = 2 * MHz, Rb = pq::blockade_radius(rubidium_70s_c6, Omega);
    double free_err = 0, block_err = 0, double_max = 0;
    RydbergArray apart({{{0, 0}, {20 * Rb, 0}}, rubidium_70s_c6, 0, 0, 1e-9, 1});
    RydbergArray close({{{0, 0}, {Rb / std::pow(1000.0, 1.0 / 6), 0}}, rubidium_70s_c6, 0, 0, 0.2e-9, 1});
    const double in[2] = {Omega, 0}, dt = 0.05 * us;
    for (int k = 1; k <= 20; k++) {
      apart.apply(in, dt), close.apply(in, dt);
      const double t = k * dt;
      for (double n : apart.read()) free_err = std::max(free_err, std::fabs(n - std::pow(std::sin(Omega * t / 2), 2)));
      const auto P = close.probabilities();  // |00⟩, |01⟩, |10⟩, |11⟩
      block_err = std::max(block_err, std::fabs(P[1] + P[2] - std::pow(std::sin(std::sqrt(2.0) * Omega * t / 2), 2)));
      double_max = std::max(double_max, P[3]);
    }
    std::printf("blockade: free error %.2e, blockaded error %.2e, largest P(11) %.2e\n", free_err, block_err, double_max);
    s.check("rydberg: atoms far apart oscillate as sin²(Ωt/2)", free_err, 1e-6);
    s.check("rydberg: a blockaded pair oscillates as sin²(√2Ωt/2)", block_err, 1e-3);
    s.check("rydberg: a blockaded pair's |11⟩ stays empty", double_max, 1e-4);
  }

  // 3. Landau–Zener.
  {
    const double Omega = 1 * MHz, D = 200 * Omega;
    double worst = 0;
    for (double factor : {0.5, 1.0, 3.0}) {
      const double v = factor * Omega * Omega, T = 2 * D / v;
      RydbergArray r({{{0, 0}}, rubidium_70s_c6, 0, 0, 0.1 / D, 1});
      const auto g = unit_disk_graph({{0, 0}}, 1);
      const auto o = r.sweep({Omega, -D, D, T, 0}, g);
      const double lz = std::exp(-pi * Omega * Omega / (2 * v));
      std::printf("Landau-Zener: v = %.1f Omega^2: stays %.4f, exp(-pi Omega^2/2v) = %.4f\n", factor, o.probabilities[0], lz);
      worst = std::max(worst, std::fabs(o.probabilities[0] - lz));
    }
    s.check("rydberg: a linear sweep leaves |0⟩ with Landau–Zener's probability", worst, 0.01);
  }

  // 4. Decay.
  {
    const double g1 = 1e4, T = 50 * us;
    RydbergArray r({grid(1, 4, 20 * um), rubidium_70s_c6, g1, 3e4, 1e-7, 1});
    r.prepare(15);
    const double in[2] = {0, 0};
    r.apply(in, T);
    double worst = std::fabs(r.probabilities()[15] - std::exp(-4 * g1 * T));
    for (double n : r.read()) worst = std::max(worst, std::fabs(n - std::exp(-g1 * T)));
    s.check("rydberg: decay leaves |1111⟩ with e^{−4γ₁T} and each atom with e^{−γ₁T}", worst, 1e-12);
  }

  // 5. Ch. 42's theorem on random unit-disk graphs.
  std::size_t instances = 0, windows = 0, maximum_windows = 0, failures = 0, counterexamples = 0, tested = 0;
  {
    calx::random::Stream rng(7, 0x4D495300u, 0, 0);
    for (int trial = 0; trial < 300; trial++) {
      const std::size_t n = 7 + static_cast<std::size_t>(rng.uniform(0, 5));
      std::vector<std::size_t> sites(16);
      for (std::size_t k = 0; k < 16; k++) sites[k] = k;
      for (std::size_t k = 0; k < n; k++) std::swap(sites[k], sites[k + static_cast<std::size_t>(rng.uniform(0, static_cast<double>(16 - k)))]);
      std::vector<Atom> atoms;
      for (std::size_t k = 0; k < n; k++) atoms.push_back({(sites[k] % 4) + rng.uniform(-0.15, 0.15), (sites[k] / 4) + rng.uniform(-0.15, 0.15)});
      const auto g = unit_disk_graph(atoms, 1.25);
      const auto w = mis_window(g, 1.0);
      const auto W = interaction_energies(atoms, 1.0);
      instances++;
      if (!w.window()) continue;
      windows++;
      if (w.maximum_window()) maximum_windows++;
      bool counter = false;
      for (double f : {0.02, 0.25, 0.5, 0.75, 0.98}) {
        const double Delta = w.tail + f * (w.edge - w.tail);
        for (double D : {Delta, std::max(w.tail, 0.5 * w.alpha * w.tail) + f * (w.edge - std::max(w.tail, 0.5 * w.alpha * w.tail))}) {
          if (!w.maximal_guaranteed(D)) continue;
          tested++;
          for (std::size_t b : ground_states(W, D)) {
            if (!maximal(g, b)) failures++;
            if (static_cast<std::size_t>(std::popcount(b)) != w.alpha) {
              if (w.maximum_guaranteed(D)) failures++;
              else counter = true;
            }
          }
        }
      }
      counterexamples += counter;
    }
    s.require("rydberg: ch. 42's theorem holds on every random unit-disk graph tested", failures == 0 && maximum_windows > 0 && windows > maximum_windows);
  }

  // 6. Ch. 42's lattice claims.
  double square_ratio = 0, king_ratio = 0, grid_threshold = 0;
  {
    const double S = square_lattice_sum();
    const auto big = grid(41, 41, 1.0);
    square_ratio = tail_energy(big, 1.2, 1.0) / 1.0;
    king_ratio = tail_energy(big, 1.5, 1.0) / (1.0 / 8);
    s.check("rydberg: square lattice ε_tail/(C₆/a⁶) is 4ζ(3)β(3) − 4", square_ratio - (S - 4), 1e-4);
    s.check("rydberg: king's lattice ε_tail/(C₆/(√2a)⁶) is 8(4ζ(3)β(3) − 4.5)", king_ratio - 8 * (S - 4.5), 1e-4);
    const auto g = unit_disk_graph(grid(3, 3, 1.0), 1.2);
    const auto w = mis_window(g, 1.0);
    const auto W = interaction_energies(g.atoms, 1.0);
    bool all = true;
    for (int k = 1; k < 50; k++) {
      const double D = w.tail + (w.edge - w.tail) * k / 50.0;
      for (std::size_t b : ground_states(W, D)) all = all && std::popcount(b) == static_cast<int>(w.alpha);
    }
    // The least detuning (on a grid of 10⁻⁴ C₆/a⁶) from which the ground states are maximum sets.
    for (int k = 10000; k >= 1; k--) {
      bool ok = true;
      for (std::size_t b : ground_states(W, k * 1e-4)) ok = ok && std::popcount(b) == static_cast<int>(w.alpha);
      if (!ok) break;
      grid_threshold = k * 1e-4;
    }
    std::printf("3 x 3 grid: alpha %zu, tail %.4f, window (%.4f, %.4f), alpha tail/2 = %.4f; maximum sets from Delta = %.4f C6/a^6\n", w.alpha,
                w.tail, w.tail, w.edge, 0.5 * w.alpha * w.tail, grid_threshold);
    s.require("rydberg: on the 3 × 3 grid no detuning meets both conditions, yet the ground state is the MIS throughout the window", !w.maximum_window() && all);
  }

  // 7. The adiabatic sweep on the 3 × 3 grid.
  std::vector<double> success;
  const std::vector<double> durations{0.1 * us, 0.4 * us, 1.6 * us, 6.4 * us};
  {
    const auto atoms = grid(3, 3, 6 * um);
    const auto g = unit_disk_graph(atoms, 7 * um);
    RydbergArray r({atoms, rubidium_70s_c6, 0, 0, 1e-9, 1});
    for (double T : durations) success.push_back(r.sweep({4 * MHz, -16 * MHz, 12 * MHz, T, 0.1 * T}, g).maximum);
    bool rising = true;
    for (std::size_t k = 1; k < success.size(); k++) rising = rising && success[k] > success[k - 1];
    std::printf("adiabatic sweep, 3 x 3 grid: success");
    for (double p : success) std::printf(" %.4f", p);
    std::printf(" at T = 0.1, 0.4, 1.6, 6.4 us\n");
    s.require("rydberg: the success rises with the sweep time", rising);
    s.check("rydberg: a sweep of 6.4 µs reads a maximum independent set (1 − success)", 1 - success.back(), 0.01);
  }

  // 8. Ch. 42's wall-plug law.
  {
    const TweezerPower f;
    const double sc = 25;  // W a superconducting physical qubit (ch. 42, Part 1 of the proof: p_cryo)
    double worst = std::fabs(f.marginal() - 0.025) / 0.025;
    worst = std::max(worst, std::fabs(f.power(10000) - 10250) / 10250);
    const double ratio = sc * 1e4 / f.power(10000);
    const auto c = pc::crossover({f.base, f.marginal()}, {0, sc});
    worst = std::max(worst, std::fabs(c.threshold - f.base / (sc - f.marginal())) / 400);
    const auto acc = sweep_account(f, 10000, 1e5);
    worst = std::max(worst, std::fabs(acc.total() - 2.05e8) / 2.05e8);
    const auto missing = acc.missing();
    const RydbergArray tiny({{{0, 0}}, rubidium_70s_c6, 0, 0, 1e-9, 1});
    bool gallium = false, helium = false;
    for (const auto& m : tiny.describe().materials.materials) gallium = gallium || m.raw_material == "gallium", helium = helium || m.raw_material == "helium";
    std::printf("wall plug: %.4f W an atom, P(1e4) = %.1f W, ratio %.3f, crossover %.2f atoms, sweep %.4g J (%.4f MWh), core share %.2f\n", f.marginal(),
                f.power(10000), ratio, c.threshold, acc.total(), acc.total() / 3.6e9, acc.core_share());
    s.check("rydberg: ch. 42's worked figures, crossover and sweep energy recomputed (relative)", worst, 1e-12);
    s.check("rydberg: the ratio to 25 W a qubit at 10⁴ atoms is the text's 24.4", ratio - 24.4, 0.05);
    s.require("rydberg: the account leaves five boundaries missing; the platform marks gallium and no helium",
              missing.size() == 5 && c.kind == pc::CrossoverKind::beyond && gallium && !helium);
  }

  // Findings.
  {
    std::printf("\nfindings\n");
    std::printf("theorem on random unit-disk graphs: %zu instances, %zu with a window, %zu with a detuning meeting both conditions, %zu detunings tested, "
                "%zu instances whose ground state in the window is maximal but not maximum\n",
                instances, windows, maximum_windows, tested, counterexamples);
    std::printf("square lattice: window ratio (C6/a^6)/eps_tail = %.3f (the text's '8x margin' is the ratio of one diagonal pair); "
                "optimality needs alpha < %.2f\n", 1 / square_ratio, 2 / square_ratio);
    std::printf("king's lattice (Ebadi et al. 2022's graphs): eps_tail/(C6/R_edge^6) = %.3f > 1: the window is empty in the bulk\n", king_ratio);

    // Convergence of the sweep in the step.
    {
      const auto atoms = grid(3, 3, 6 * um);
      const auto g = unit_disk_graph(atoms, 7 * um);
      RydbergArray r({atoms, rubidium_70s_c6, 0, 0, 0.5e-9, 1});
      std::printf("sweep at 1.6 us with a step of 0.5 ns: success %.4f (1 ns: %.4f)\n", r.sweep({4 * MHz, -16 * MHz, 12 * MHz, 1.6 * us, 0.16 * us}, g).maximum, success[2]);
    }
    // Noise on a 2 x 3 grid (alpha = 3), at a step of 2 ns.
    {
      const auto atoms = grid(2, 3, 6 * um);
      const auto g = unit_disk_graph(atoms, 7 * um);
      std::printf("2 x 3 grid, success (valid) at T = 0.4, 1.6, 4.8 us:\n");
      const double rates[3][2] = {{0, 0}, {1 / (100 * us), 0}, {1 / (100 * us), 1 / (5 * us)}};
      const char* names[3] = {"closed", "decay 1/(100 us)", "decay 1/(100 us), dephasing 1/(5 us)"};
      for (int k = 0; k < 3; k++) {
        std::printf("  %-40s", names[k]);
        for (double T : {0.4 * us, 1.6 * us, 4.8 * us}) {
          if (k == 1 && T < 4 * us) {
            std::printf(" %16s", "-");
            continue;
          }
          RydbergArray r({atoms, rubidium_70s_c6, rates[k][0], rates[k][1], 2e-9, 1});
          const auto o = r.sweep({4 * MHz, -16 * MHz, 12 * MHz, T, 0.1 * T}, g);
          std::printf(" %.4f (%.4f)", o.maximum, o.independent);
        }
        std::printf("\n");
      }
    }
    // Ch. 42's analog precision wall: N gamma T = 1 at gamma_BBR = 1e4 /s, T = 5 us.
    std::printf("N at which N gamma_BBR T = 1 (gamma = 1e4/s, T = 5 us): %.1f (the text: ~1e3); at N = 1e3, N gamma T = %.1f\n", 1 / (1e4 * 5 * us), 1e3 * 1e4 * 5 * us);
    // The text's ranges recomputed from its declared intervals.
    {
      const double lo = 1e-3 / 0.20, hi = 5e-3 / 0.05;
      std::printf("marginal power an atom over the declared ranges: [%.3f, %.3f] W (the text: 0.02-0.05 W); ratio to 25 W: [%.0f, %.0f] (the text: 500-1250)\n",
                  lo, hi, 25 / hi, 25 / lo);
      const double e_lo = 3e3 * 1e5 / 10, e_hi = 15e3 * 1e5 / 1;
      std::printf("energy of 1e5 shots over P_base in [3, 15] kW and f_rep in [1, 10] Hz: [%.4f, %.4f] MWh (the text: 0.001-0.05 MWh; its worked "
                  "example 0.0556 MWh)\n", e_lo / 3.6e9, e_hi / 3.6e9);
      TweezerPower f;
      std::printf("power at 100 atoms: %.1f W against %.1f W for 100 superconducting qubits at 25 W\n", f.power(100), 2500.0);
    }
  }
  return s.done();
}
