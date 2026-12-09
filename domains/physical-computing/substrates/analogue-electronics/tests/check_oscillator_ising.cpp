// Checks of the oscillator Ising machine (oscillator_ising.hpp) against brute force, closed forms and quadrature,
// and of the claims of the monograph's ch. 37 that can be decided by computation.
//
// - MAX-CUT on random graphs of 12 vertices, against the exact maximum cut: the protocol's ramp of the injection
//   finds it far more often than a constant injection above the freezing ceiling from the start (a two-proportion z
//   above 5); every anneal ends locked at a strict local minimum; a frequency spread within the Adler margin leaves
//   every anneal locked, one beyond it does not (reported).
// - Thresholds at a vertex (the proposition on SHIL ramping): above K D_max every vertex is a strict local minimum;
//   the exact threshold lies below K D_max (its ratio reported); every vertex that is not a one-flip minimum is
//   unstable below the monograph's one-flip bound (its exact threshold is at least the bound, over all 2^10 vertices).
// - Detuning (the theorem on locking): the locked shift is H⁻¹Δω + O(|Δω|³), the residual's slope in |Δω| between
//   2.9 and 3.1 (E is even about a vertex, so no quadratic term); the box of half-width π/8 about the ground state is
//   positively invariant at 0.95 of the Adler margin from all 256 of its corners, with an equilibrium inside; a single
//   oscillator detuned beyond K_s + K|h| slips at no less than √(Δω² − (K_s + K|h|)²) (quadrature of the period, 60
//   detunings), and its simulated mean frequency matches the quadrature (relative 2e-3).
// - Noise (the theorem's part 2): Euler–Maruyama samples of a three-oscillator network occupy the quadrants of the
//   vertices as the Gibbs density exp(−E/D) does by quadrature (each |z| < 4.5 by batch means); as K_s/D grows at fixed
//   K/D, the quadrant masses approach the Ising law at β = K/D, and the Laplace law with det(H)^(−1/2) is closer.
// - The coupled-phase grammar: the parity of unsatisfied edges round every fundamental cycle is the same in every
//   state; a state satisfying every edge exists iff every fundamental cycle has an even number of antiferromagnetic
//   edges iff the spanning forest finds one (200 graphs by brute force); H(s) = −Σ|J_e|(1 − 2u_e) − Σ h_i s_i.
// - QUBO with one reference oscillator: E at each of the 2^8 vertices equals K(xᵀQx − offset) − (N + 1)K_s/2 with
//   either sign of the reference; the machine's best of 40 anneals is the exact optimum.
// - The q = 3 Potts machine: the affine identity E = (3K/2)H_Potts + (K/4)ΣJ − N K_3/3 at every vertex; but only the 3
//   uniform colourings of a random network are equilibria (the monograph's "every q-phase-locked vertex is an exact
//   equilibrium" fails for q = 3), and the equilibrium near a vertex lies at f/(3K_3) + O(1/K_3²), its error halving
//   as K_3 doubles (ratio in [0.4, 0.6]).
// - Time and energy to solution: N₉₉ from the measured success; the monograph's ETS₉₉ example (100 mW for 50 anneals
//   of 2 µs is 10 µJ) as a wall-plug account, its missing boundaries and its advantage over its own digital figures
//   reported.
#include <physical_computing/analogue/oscillator_ising.hpp>
#include <physical_computing/computer/wallplug.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace physical_computing;
using namespace physical_computing::analogue;
namespace sm = physis::statistical_mechanics;
namespace dyn = physis::dynamics;

namespace {

calx::linalg::Matrix random_graph(std::size_t n, double p, calx::random::Stream& rng) {
  calx::linalg::Matrix w(n);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++)
      if (rng.uniform() < p) w(i, j) = w(j, i) = 1;
  return w;
}
IsingModel random_signed(std::size_t n, double p, bool fields, calx::random::Stream& rng) {
  IsingModel m(n);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++)
      if (rng.uniform() < p) m.couple(i, j, rng.uniform(-1, 1));
  if (fields)
    for (double& h : m.h) h = rng.uniform(-0.5, 0.5);
  return m;
}
double largest(const std::vector<double>& v) {
  double m = 0;
  for (double x : v) m = std::max(m, std::fabs(x));
  return m;
}
double norm2(const std::vector<double>& v) {
  double s = 0;
  for (double x : v) s += x * x;
  return std::sqrt(s);
}
bool positive_definite(const calx::linalg::Matrix& H) { return calx::linalg::symmetric_eigen(H).values.front() > 0; }

}  // namespace

int main() {
  calx::verification::Suite s;
  constexpr double pi = std::numbers::pi;

  // ---- MAX-CUT: the ramp against a frozen start ------------------------------------------------------------------
  double p_success_ramp = 0;
  {
    const std::size_t n = 12, runs = 60, graphs = 4;
    std::size_t hit_ramp = 0, hit_frozen = 0, unlocked = 0, not_minimum = 0;
    for (std::uint64_t g = 1; g <= graphs; g++) {
      calx::random::Stream rng(g, 0x6d6178u, 0, 0);
      const auto w = random_graph(n, 0.5, rng);
      const auto m = sm::max_cut_model(w);
      const auto exact = sm::ground_states(m);
      const double best = (sm::total_weight(w) - exact.energy) / 2;
      double ratio[2] = {0, 0};
      std::size_t hits[2] = {0, 0};
      for (int frozen = 0; frozen < 2; frozen++) {
        OimOptions o;
        o.seed = 100 * g + frozen;
        if (frozen) o.ramp_time = 0, o.settle_time = 40;
        OscillatorIsingMachine oim(m, o);
        const auto net = ising_network(m, 1.0, oim.final_injection());
        for (const auto& r : oim.anneals(runs)) {
          const double cut = sm::cut_value(w, r.spins);
          hits[frozen] += std::fabs(cut - best) < 1e-9;
          ratio[frozen] += cut / best / runs;
          unlocked += r.distance_to_lock > 1e-3;
          not_minimum += !positive_definite(dyn::vertex_hessian(net, r.spins));
        }
      }
      hit_ramp += hits[0], hit_frozen += hits[1];
      std::printf("note  graph %llu: maximum cut %.0f; ramp found it in %zu of %zu (mean ratio %.4f), frozen start in %zu (mean ratio %.4f); random cut ratio %.4f\n",
                  static_cast<unsigned long long>(g), best, hits[0], runs, ratio[0], hits[1], ratio[1], sm::total_weight(w) / 2 / best);
    }
    const double N = static_cast<double>(runs * graphs);
    const double p1 = hit_ramp / N, p2 = hit_frozen / N, pp = (hit_ramp + hit_frozen) / (2 * N);
    const double z = (p1 - p2) / std::sqrt(pp * (1 - pp) * 2 / N);
    p_success_ramp = p1;
    s.check("the ramp finds the maximum cut more often than a frozen start (5 − z, two-proportion)", std::max(0.0, 5 - z), 0);
    s.require("every anneal ends locked within 1e-3 rad of a vertex", unlocked == 0, std::to_string(unlocked) + " unlocked");
    s.require("every anneal ends at a strict local minimum of E", not_minimum == 0, std::to_string(not_minimum) + " not minima");
  }

  // ---- frequency spread ---------------------------------------------------------------------------------------------
  {
    calx::random::Stream rng(1, 0x6d6178u, 0, 0);
    const auto w = random_graph(12, 0.5, rng);
    const auto m = sm::max_cut_model(w);
    const double best = (sm::total_weight(w) - sm::ground_states(m).energy) / 2;
    const double Ks = 1.5 * freezing_ceiling(m, 1.0), delta = pi / 8;
    double margin = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < m.size(); i++) margin = std::min(margin, adler_margin(m, i, 1.0, Ks, delta));
    bool within_all_locked = true;
    for (double sigma : {0.0, 0.3, 1.0, 3.0, 10.0}) {
      OimOptions o;
      o.detuning_spread = sigma, o.seed = 7;
      OscillatorIsingMachine oim(m, o);
      const bool within = largest(oim.detunings()) < margin;
      std::size_t hit = 0, unlocked = 0;
      double ratio = 0;
      const std::size_t runs = 60;
      for (const auto& r : oim.anneals(runs)) {
        const double cut = sm::cut_value(w, r.spins);
        hit += std::fabs(cut - best) < 1e-9, ratio += cut / best / runs, unlocked += r.distance_to_lock > delta;
      }
      if (within && unlocked) within_all_locked = false;
      std::printf("note  spread σ = %.1f K (largest |Δω| %.2f, Adler margin %.2f at δ = π/8): maximum cut in %zu of %zu, mean ratio %.4f, %zu ended outside the box\n",
                  sigma, largest(oim.detunings()), margin, hit, runs, ratio, unlocked);
    }
    s.require("every anneal ends within π/8 of a vertex while the spread is within the Adler margin", within_all_locked);
  }

  // ---- thresholds at a vertex -----------------------------------------------------------------------------------------
  {
    calx::random::Stream rng(3, 0x7468u, 0, 0);
    const auto m = random_signed(10, 0.6, true, rng);
    const double K = 1.0, ceiling = freezing_ceiling(m, K);
    std::size_t pd = 0, worst_count = 0;
    double bound_gap = std::numeric_limits<double>::infinity(), tight = 0, exact = 0, ground_threshold = 0, flip_min_threshold = 0;
    const auto g = sm::ground_states(m);
    const auto net = ising_network(m, K, ceiling * (1 + 1e-9));
    for (std::uint64_t k = 0; k < 1024; k++) {
      const auto sp = sm::spins_of(k, 10);
      pd += positive_definite(dyn::vertex_hessian(net, sp));
      const double t = vertex_threshold(m, sp, K);
      exact = std::max(exact, t);
      if (!is_one_flip_minimum(m, sp)) {
        const double b = one_flip_bound(m, sp, K);
        bound_gap = std::min(bound_gap, t - b);
        tight = std::max(tight, b / t);
        worst_count++;
      } else {
        flip_min_threshold = std::max(flip_min_threshold, t);
      }
      if (k == g.states.front()) ground_threshold = t;
    }
    s.require("above K D_max every vertex is a strict local minimum (Gershgorin)", pd == 1024, std::to_string(pd) + " of 1024");
    s.check("the exact freezing threshold does not exceed K D_max (excess)", std::max(0.0, exact - ceiling), 1e-12);
    s.check("a vertex that is not a one-flip minimum is unstable below the one-flip bound (shortfall of its exact threshold)", std::max(0.0, -bound_gap), 1e-12);
    std::printf("note  thresholds (K = 1): Gershgorin ceiling %.4f, exact freezing threshold %.4f (ratio %.3f); one-flip minima stable above at most %.4f, the ground state above %.4f; the one-flip bound reaches at most %.3f of the exact threshold over %zu vertices\n",
                ceiling, exact, exact / ceiling, flip_min_threshold, ground_threshold, tight, worst_count);
  }

  // ---- detuning: the locked shift and the Adler box ---------------------------------------------------------------
  {
    calx::random::Stream rng(5, 0x6465u, 0, 0);
    const auto m = random_signed(8, 0.7, true, rng);
    const double K = 1.0, Ks = 1.5 * freezing_ceiling(m, K);
    const auto g = sm::spins_of(sm::ground_states(m).states.front(), 8);
    auto net = ising_network(m, K, Ks);
    std::vector<double> u(8);
    for (double& x : u) x = rng.normal();
    std::vector<double> eps{0.02, 0.04, 0.08}, res;
    for (double e : eps) {
      std::vector<double> dw(8);
      for (std::size_t i = 0; i < 8; i++) dw[i] = e * u[i];
      net.detuning = dw;
      const auto eq = dyn::equilibrium_near(net, dyn::phases_of(g));
      const auto lin = linear_shift(net, g, dw);
      const auto v = dyn::phases_of(g);
      std::vector<double> r(8);
      for (std::size_t i = 0; i < 8; i++) r[i] = std::remainder(eq[i] - v[i], 2 * pi) - lin[i];
      res.push_back(norm2(r));
    }
    const double slope = std::log(res[2] / res[0]) / std::log(eps[2] / eps[0]);
    s.check("the locked shift is H⁻¹Δω + O(|Δω|³): residual slope − 3", slope - 3, 0.1);

    // The Adler box at 0.95 of the margin, from every corner.
    const double delta = pi / 8, Ks2 = 2 * freezing_ceiling(m, K);
    net = ising_network(m, K, Ks2);
    net.detuning.assign(8, 0.0);
    for (std::size_t i = 0; i < 8; i++) net.detuning[i] = 0.95 * adler_margin(m, i, K, Ks2, delta) * (rng.uniform() < 0.5 ? -1 : 1);
    const auto v = dyn::phases_of(g);
    double excursion = 0;
    for (unsigned c = 0; c < 256; c++) {
      dyn::State th = v;
      for (std::size_t i = 0; i < 8; i++) th[i] += (c >> i & 1u ? delta : -delta);
      for (int k = 0; k < 600; k++) {
        dyn::rk4_step(net, 0, th, 0.01);
        for (std::size_t i = 0; i < 8; i++) excursion = std::max(excursion, std::fabs(std::remainder(th[i] - v[i], 2 * pi)));
      }
    }
    s.check("the box of half-width π/8 is positively invariant at 0.95 of the Adler margin (excess over π/8)", std::max(0.0, excursion - delta), 1e-9);
    const auto eq = dyn::equilibrium_near(net, v);
    double off = 0;
    for (std::size_t i = 0; i < 8; i++) off = std::max(off, std::fabs(std::remainder(eq[i] - v[i], 2 * pi)));
    s.require("it holds a stable locked equilibrium", off < delta && positive_definite(dyn::phase_hessian(net, eq)), "largest shift " + std::to_string(off) + " rad");

    // A single oscillator, biased at K h and injected at K_s, detuned beyond G = K_s + K|h|.
    dyn::PhaseNetwork one;
    one.couplings = calx::linalg::Matrix(1), one.bias = {0.7}, one.bias_coupling = 1.0, one.harmonic = 2, one.injection = 1.2;
    const double G = 1.2 + 0.7;
    double shortfall = 0;
    auto mean_frequency = [&](double w) {
      const int M = 20000;
      double T = 0;
      for (int k = 0; k < M; k++) {
        const double ph = 2 * pi * (k + 0.5) / M;
        T += 1 / (w - 0.7 * std::sin(ph) - 1.2 * std::sin(2 * ph));
      }
      return 2 * pi / (T * 2 * pi / M);
    };
    for (int k = 0; k < 60; k++) {
      const double w = G * (1.001 + 4.0 * k / 59);
      shortfall = std::max(shortfall, std::sqrt(w * w - G * G) - mean_frequency(w));
    }
    s.check("detuned beyond K_s + K|h| it slips at no less than √(Δω² − (K_s + K|h|)²) (shortfall)", std::max(0.0, shortfall), 0);
    one.detuning = {2.5};
    dyn::State th{0.0};
    const double T = 400;
    for (int k = 0; k < 40000; k++) dyn::rk4_step(one, 0, th, T / 40000);
    s.check("its simulated mean frequency matches the quadrature (relative)", calx::verification::relative(th[0] / T, mean_frequency(2.5)), 2 * pi / T / mean_frequency(2.5));
  }

  // ---- noise: the Gibbs density on the torus and its concentration ------------------------------------------------
  {
    IsingModel m(3);
    m.couple(0, 1, 1.0), m.couple(1, 2, 1.0), m.couple(0, 2, -0.5);
    m.h = {0.3, 0.0, -0.2};
    const double K = 1.0, D = 0.5;
    const int G = 128;
    std::vector<double> c(G), sn(G);
    for (int k = 0; k < G; k++) c[k] = std::cos(-pi + (k + 0.5) * 2 * pi / G), sn[k] = std::sin(-pi + (k + 0.5) * 2 * pi / G);
    auto masses = [&](double Ks) {
      std::vector<double> mass(8, 0.0);
      double emin = std::numeric_limits<double>::infinity();
      std::vector<double> E(static_cast<std::size_t>(G) * G * G);
      for (int a = 0; a < G; a++)
        for (int b = 0; b < G; b++)
          for (int d = 0; d < G; d++) {
            const int ix[3] = {a, b, d};
            double e = 0;
            for (int i = 0; i < 3; i++) {
              for (int j = i + 1; j < 3; j++) e -= K * m.J(i, j) * (c[ix[i]] * c[ix[j]] + sn[ix[i]] * sn[ix[j]]);
              e -= K * m.h[i] * c[ix[i]] + Ks / 2 * (2 * c[ix[i]] * c[ix[i]] - 1);
            }
            E[(static_cast<std::size_t>(a) * G + b) * G + d] = e;
            emin = std::min(emin, e);
          }
      double total = 0;
      for (int a = 0; a < G; a++)
        for (int b = 0; b < G; b++)
          for (int d = 0; d < G; d++) {
            const double wgt = std::exp(-(E[(static_cast<std::size_t>(a) * G + b) * G + d] - emin) / D);
            const unsigned idx = (c[a] >= 0 ? 1u : 0u) | (c[b] >= 0 ? 2u : 0u) | (c[d] >= 0 ? 4u : 0u);
            mass[idx] += wgt, total += wgt;
          }
      for (double& x : mass) x /= total;
      return mass;  // indexed by the bits of s_i = +1, as sm::spins_of
    };
    // Euler–Maruyama samples at K_s = 1 against the quadrature.
    const double Ks = 1.0;
    const auto want = masses(Ks);
    auto net = ising_network(m, K, Ks);
    calx::random::Stream rng(11, 0x6e6fu, 0, 0);
    const int batches = 20;
    const double h = 0.01, batch_time = 1000;
    std::vector<std::vector<double>> occ(batches, std::vector<double>(8, 0.0));
    dyn::State th{0.1, 0.2, 0.3};
    for (int k = 0; k < 20000; k++) dyn::noisy_step(net, 0, th, h, D, rng);
    const int per = static_cast<int>(batch_time / h);
    for (int bt = 0; bt < batches; bt++)
      for (int k = 0; k < per; k++) {
        dyn::noisy_step(net, 0, th, h, D, rng);
        const unsigned idx = (std::cos(th[0]) >= 0 ? 1u : 0u) | (std::cos(th[1]) >= 0 ? 2u : 0u) | (std::cos(th[2]) >= 0 ? 4u : 0u);
        occ[bt][idx] += 1.0 / per;
      }
    double worst_z = 0;
    for (int q = 0; q < 8; q++) {
      double mean = 0, var = 0;
      for (int bt = 0; bt < batches; bt++) mean += occ[bt][q] / batches;
      for (int bt = 0; bt < batches; bt++) var += (occ[bt][q] - mean) * (occ[bt][q] - mean) / (batches - 1);
      worst_z = std::max(worst_z, std::fabs(mean - want[q]) / std::sqrt(var / batches));
    }
    s.check("Euler–Maruyama samples occupy the vertices' quadrants as exp(−E/D) does (largest |z|, batch means)", worst_z, 4.5);

    // Concentration: the quadrant masses against the Ising law at β = K/D and the Laplace law.
    std::vector<double> tv_b, tv_l;
    for (double ks : {4.0, 8.0, 16.0, 32.0}) {
      const auto mass = masses(ks);
      const auto law = sm::exact_law(m, K / D);
      const auto nk = ising_network(m, K, ks);
      std::vector<double> lap(8);
      double z = 0;
      for (unsigned k = 0; k < 8; k++) {
        const auto sp = sm::spins_of(k, 3);
        const double det = std::exp([&] {
          double l = 0;
          for (double ev : calx::linalg::symmetric_eigen(dyn::vertex_hessian(nk, sp)).values) l += std::log(ev);
          return l;
        }());
        lap[k] = std::exp(-K * m.energy(sp) / D) / std::sqrt(det), z += lap[k];
      }
      for (double& x : lap) x /= z;
      tv_b.push_back(sm::total_variation(mass, law.probability));
      tv_l.push_back(sm::total_variation(mass, lap));
    }
    bool falling = true;
    for (std::size_t k = 1; k < tv_b.size(); k++) falling = falling && tv_b[k] < tv_b[k - 1];
    s.require("as K_s/D grows at fixed K/D the quadrant masses approach the Ising law at β = K/D", falling);
    s.require("the Laplace law with det(H)^(−1/2) is closer than the Ising law at every K_s", [&] {
      for (std::size_t k = 0; k < tv_b.size(); k++)
        if (!(tv_l[k] < tv_b[k])) return false;
      return true;
    }());
    std::printf("note  TV of the quadrant masses (K/D = 2) from the Ising law at K_s/D = 8, 16, 32, 64: %.4f %.4f %.4f %.4f; from the Laplace law: %.4f %.4f %.4f %.4f\n",
                tv_b[0], tv_b[1], tv_b[2], tv_b[3], tv_l[0], tv_l[1], tv_l[2], tv_l[3]);
  }

  // ---- the coupled-phase grammar ----------------------------------------------------------------------------------------
  {
    calx::random::Stream rng(13, 0x6772u, 0, 0);
    std::size_t violations = 0, cycles = 0;
    for (int gr = 0; gr < 20; gr++) {
      const auto m = random_signed(8, 0.5, false, rng);
      const auto E = edges_of(m);
      for (const auto& cy : fundamental_cycles(m)) {
        cycles++;
        int sigma = 0;
        for (std::size_t e : cy) sigma += sign_cochain(E[e]);
        for (std::uint64_t k = 0; k < 256; k++) {
          const auto sp = sm::spins_of(k, 8);
          int un = 0;
          for (std::size_t e : cy) un += unsatisfied(E[e], sp);
          violations += (un - sigma) % 2 != 0;
        }
      }
    }
    s.require("the parity of unsatisfied edges round every fundamental cycle is the same in every state", violations == 0,
              std::to_string(cycles) + " cycles × 256 states, " + std::to_string(violations) + " violations");
    std::size_t agree = 0, free_random = 0, free_gauge = 0;
    for (int gr = 0; gr < 200; gr++) {
      auto m = random_signed(8, 0.4, false, rng);
      if (gr % 2) {  // a gauge transform of a ferromagnet: J_e = |J_e| t_i t_j
        std::vector<int> t(8);
        for (int& x : t) x = rng.uniform() < 0.5 ? -1 : 1;
        for (std::size_t i = 0; i < 8; i++)
          for (std::size_t j = 0; j < 8; j++) m.J(i, j) = std::fabs(m.J(i, j)) * t[i] * t[j];
      }
      const auto E = edges_of(m);
      bool brute = false;
      for (std::uint64_t k = 0; k < 256 && !brute; k++) {
        const auto sp = sm::spins_of(k, 8);
        bool all = true;
        for (const auto& e : E) all = all && !unsatisfied(e, sp);
        brute = all;
      }
      bool even = true;
      for (const auto& cy : fundamental_cycles(m)) {
        int sigma = 0;
        for (std::size_t e : cy) sigma += sign_cochain(E[e]);
        even = even && sigma % 2 == 0;
      }
      const bool forest = frustration_free_state(m).has_value();
      agree += brute == even && even == forest;
      (gr % 2 ? free_gauge : free_random) += brute;
    }
    s.require("frustration-free iff every fundamental cycle is even iff the spanning forest satisfies every edge", agree == 200,
              std::to_string(agree) + " of 200; frustration-free: " + std::to_string(free_gauge) + " of 100 gauge graphs, " + std::to_string(free_random) + " of 100 random");
    const auto m = random_signed(9, 0.6, true, rng);
    const auto E = edges_of(m);
    double worst = 0;
    for (std::uint64_t k = 0; k < 512; k++) {
      const auto sp = sm::spins_of(k, 9);
      double h = 0;
      for (const auto& e : E) h -= std::fabs(e.weight) * (1 - 2 * unsatisfied(e, sp));
      for (std::size_t i = 0; i < 9; i++) h -= m.h[i] * sp[i];
      worst = std::max(worst, std::fabs(h - m.energy(sp)));
    }
    s.check("H(s) = −Σ|J_e|(1 − 2u_e) − Σ h_i s_i at every state", worst, 1e-12);
  }

  // ---- QUBO with one reference oscillator ------------------------------------------------------------------------
  {
    calx::random::Stream rng(17, 0x7175u, 0, 0);
    const std::size_t N = 8;
    calx::linalg::Matrix Q(N);
    for (std::size_t i = 0; i < N; i++)
      for (std::size_t j = 0; j < N; j++) Q(i, j) = std::round(rng.uniform(-4, 4));
    const auto rq = qubo_with_reference(Q);
    const double K = 1.0, Ks = 1.5 * freezing_ceiling(rq.model, K);
    const auto net = ising_network(rq.model, K, Ks);
    double worst = 0, best = std::numeric_limits<double>::infinity();
    for (std::uint64_t k = 0; k < (1u << N); k++)
      for (int ref : {1, -1}) {
        Spins sp = sm::spins_of(k, N);
        for (int& x : sp) x *= ref;
        sp.push_back(ref);
        const auto x = decode_with_reference(sp);
        const double want = K * (sm::qubo_value(Q, x) - rq.offset) - (N + 1) * Ks / 2;
        worst = std::max(worst, std::fabs(net.lyapunov(dyn::phases_of(sp)) - want));
        best = std::min(best, sm::qubo_value(Q, x));
      }
    s.check("QUBO with a reference: E = K(xᵀQx − offset) − (N + 1)K_s/2 at every vertex, either sign of the reference", worst, 1e-11);
    OimOptions o;
    o.seed = 23;
    OscillatorIsingMachine oim(rq.model, o);
    double found = std::numeric_limits<double>::infinity();
    std::size_t hits = 0;
    for (const auto& r : oim.anneals(40)) {
      const double v = sm::qubo_value(Q, decode_with_reference(r.spins));
      found = std::min(found, v), hits += std::fabs(v - best) < 1e-9;
    }
    s.check("the machine's best of 40 anneals is the exact QUBO optimum (gap)", found - best, 0);
    std::printf("note  QUBO of 8 variables with integer entries in [−4, 4]: optimum %.0f found in %zu of 40 anneals\n", best, hits);
  }

  // ---- the three-state Potts machine ----------------------------------------------------------------------------------
  {
    calx::random::Stream rng(19, 0x706fu, 0, 0);
    const std::size_t n = 6;
    calx::linalg::Matrix J(n);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = i + 1; j < n; j++) J(i, j) = J(j, i) = rng.uniform(-1, 1);
    const double K = 1.0, K3 = 5.0;
    const auto net = potts_network(J, K, K3);
    double sumJ = 0;
    for (double x : J.a) sumJ += x;
    double worst = 0;
    std::size_t equilibria = 0, total = 1;
    for (std::size_t i = 0; i < n; i++) total *= 3;
    for (std::size_t k = 0; k < total; k++) {
      std::vector<unsigned> col(n);
      std::size_t r = k;
      for (std::size_t i = 0; i < n; i++) col[i] = static_cast<unsigned>(r % 3), r /= 3;
      const auto th = potts_phases(col);
      worst = std::max(worst, std::fabs(net.lyapunov(th) - (1.5 * K * potts_energy(J, col) + K / 4 * sumJ - n * K3 / 3)));
      dyn::State f(n);
      net(0, th, f);
      equilibria += largest(f) < 1e-12;
    }
    s.check("q = 3: E = (3K/2) H_Potts + (K/4) ΣJ − N K_3/3 at every vertex", worst, 1e-12);
    s.require("q = 3: only the 3 uniform colourings are equilibria (the claim that every vertex is one fails)", equilibria == 3,
              std::to_string(equilibria) + " of " + std::to_string(total) + " vertices");
    const std::vector<unsigned> col{0, 1, 2, 0, 1, 2};
    const auto v = potts_phases(col);
    dyn::State f(n);
    potts_network(J, K, 1.0)(0, v, f);  // the coupling's field at the vertex (the injection's vanishes there)
    std::vector<double> err;
    for (double k3 : {200.0, 400.0}) {
      const auto pn = potts_network(J, K, k3);
      const auto eq = dyn::equilibrium_near(pn, v);
      std::vector<double> d(n);
      for (std::size_t i = 0; i < n; i++) d[i] = k3 * std::remainder(eq[i] - v[i], 2 * pi) - f[i] / 3;
      err.push_back(norm2(d) / norm2(f) * 3);
    }
    s.check("the equilibrium near a vertex is f/(3K_3) + O(1/K_3²): the relative error's ratio as K_3 doubles − 0.5", err[1] / err[0] - 0.5, 0.1);
    std::printf("note  q = 3: field at the vertex (0,1,2,0,1,2) of size %.3f; relative error of f/(3K_3) at K_3 = 200, 400: %.2e, %.2e\n", norm2(f), err[0], err[1]);
  }

  // ---- time and energy to solution -----------------------------------------------------------------------------------
  {
    const double n99 = runs_for_99(p_success_ramp);
    std::printf("note  MAX-CUT of 12 vertices: success %.3f per anneal of 40/K, N99 = %.0f anneals, TTS99 = %.0f/K\n", p_success_ramp, n99, n99 * 40);
    // The monograph's example (ch. 37, §ETS99): a 1,000-oscillator tile at 100 mW, 50 anneals of 2 µs; nothing else declared.
    Ets99Figures f;
    f.oscillators = 1000, f.oscillator_power = 1e-4, f.source = "monograph ch. 37, §ETS99 (upper end: 100 mW per 1,000 oscillators, 2 µs, 50 runs)";
    const auto acc = ets99_account(f, 2e-6, 50);
    s.check("the monograph's ETS99 example: 100 mW × 50 × 2 µs = 10 µJ (relative)", calx::verification::relative(acc.total(), 1e-5), 1e-12);
    computer::WallPlugAccount digital;
    digital.add({"simulated annealing on a CPU", computer::Boundary::core, 2e-4, computer::Basis::declared, "monograph ch. 37: 0.2–5 mJ per 1,000-variable instance (lower end)"});
    const auto adv = computer::advantage(acc, digital, 0, 1);
    Ets99Figures low = f;
    low.oscillator_power = 1e-5;
    computer::WallPlugAccount digital_high;
    digital_high.add({"simulated annealing on a CPU", computer::Boundary::core, 5e-3, computer::Basis::declared, "monograph ch. 37 (upper end)"});
    const auto adv_high = computer::advantage(ets99_account(low, 1e-7, 50), digital_high, 0, 1);
    std::printf("note  ETS99 at the monograph's figures: %.1e J, core share %.2f, %zu boundaries with no figure; advantage %.0f× (its dearest OIM against its cheapest CPU) to %.0f× (cheapest against dearest), against the 11–22× it states\n",
                acc.total(), acc.core_share(), acc.missing().size(), adv.ratio, adv_high.ratio);
  }

  return s.done();
}
