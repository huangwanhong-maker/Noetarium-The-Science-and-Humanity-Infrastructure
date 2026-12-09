// Checks of physical_computing::memristive::Crossbar and its non-idealities (crossbar.hpp).
//
// Wires (physis's Kirchhoff solver against closed forms):
// - on a random 8 × 8 tile the error against Gᵀ V is first order in r_w: halving r_w halves it (ratio 2 within
//   10 η, η = N² r_w g_max the monograph's stiffness, the size of the second-order term);
// - on a uniform 6 × 9 tile driven at one end, the worst column's error over r_w G, extrapolated to r_w → 0 by
//   Richardson, equals the derived N(N + 1)/2 + (M + 1)(2M + 1)/6 (relative 1e-6);
// - on a uniform 11 × 11 tile driven at both ends, it equals ½[c(N + 1 − c) + (M + 1)(M + 2)/6] (relative 1e-6);
//   the monograph's dual-sided bound N²/4 fails at N = 11 and holds at N = 128 (closed form), a finding;
// - on ten random tiles with signed inputs, the error lies within the monograph's single-sided bound;
// - a selectorless read of a uniform 5 × 7 tile with floating lines equals the sneak-path closed form (1e-12);
// - the power dissipated equals the power the drivers deliver, and the drivers' currents the columns' (Tellegen;
//   relative 1e-9).
// Faults (Monte Carlo, four standard errors):
// - a single-branch stuck-at fault is absorbed by the differential pair with probability (1 + P(W = 0))/2, for a
//   symmetric, a skewed and a pruned law of weights;
// - after Weibull wear to the monograph's 0.046 N₆₃ (k = 1.5), the fraction of weights that cannot be realised is the
//   monograph's p_hard = p_f(1 − p_f) + p_f² = 0.01;
// - the characteristic life equals N_ref at the reference write energy and temperature, and falls with both.
// Spread, drift, noise, conversion:
// - lognormal spread: a column's mean and variance against e^{σ²/2} Σ G V and (e^{σ²} − 1) e^{σ²} Σ G² V²;
// - drift: the monograph's 27.6 % loss over 10⁷ s at ν = 0.02; the mean factor over spread exponents against
//   exp(−ν̄L + σ²L²/2); ratiometric compensation exact for a homogeneous exponent (1e-12);
// - Johnson noise: the variance of a column read at zero bias against 4 k_B T B Σ G;
// - the ADC: the error within LSB/2 in range, and its mean square against LSB²/12.
// Printed: the exact first-order IR error at the monograph's design points, the read margin of a 64 × 64
// selectorless tile, the EC6 tile's wall-plug account against HBM3, and its crossover per weight written (ch. 40).

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "calx/random/stream.hpp"
#include "calx/verification/check.hpp"
#include "physical_computing/computer/wallplug.hpp"
#include "physical_computing/memristive/crossbar.hpp"

using namespace physical_computing;
using memristive::Crossbar;
using memristive::CrossbarParameters;
using memristive::Stuck;

namespace {
Crossbar random_tile(CrossbarParameters p, calx::random::Stream& rng) {
  Crossbar t(p);
  for (std::size_t r = 0; r < p.rows; r++)
    for (std::size_t c = 0; c < p.columns; c++) t.program(r, c, rng.uniform(p.g_min, p.g_max));
  return t;
}
Crossbar uniform_tile(CrossbarParameters p) {
  Crossbar t(p);
  for (std::size_t r = 0; r < p.rows; r++)
    for (std::size_t c = 0; c < p.columns; c++) t.program(r, c, p.g_max);
  return t;
}
double max_abs_dev(const Crossbar& t, const std::vector<double>& v) {
  const auto a = t.solve(v).currents, b = t.ideal(v);
  double e = 0;
  for (std::size_t c = 0; c < a.size(); c++) e = std::max(e, std::abs(a[c] - b[c]));
  return e;
}
// The worst column's error over r_w G for a uniform tile at r_w, relative to M G V.
double uniform_coefficient(CrossbarParameters p, double rw) {
  p.wire_resistance = rw;
  const auto t = uniform_tile(p);
  const std::vector<double> v(p.rows, 0.2);
  return max_abs_dev(t, v) / (static_cast<double>(p.rows) * p.g_max * 0.2) / (rw * p.g_max);
}
}  // namespace

int main() {
  calx::verification::Suite s;
  calx::random::Stream rng(2026, 0x4378, 1, 0);

  // Wires.
  {
    CrossbarParameters p;  // 8 × 8, g_max 2.5 µS, r_w 1.5 Ω
    const auto base = random_tile(p, rng);
    std::vector<double> v(p.rows);
    for (auto& x : v) x = rng.uniform(0.0, 0.2);
    auto at = [&](double rw) {
      CrossbarParameters q = p;
      q.wire_resistance = rw;
      Crossbar t(q);
      for (std::size_t r = 0; r < p.rows; r++)
        for (std::size_t c = 0; c < p.columns; c++) t.program(r, c, base.conductance(r, c));
      return max_abs_dev(t, v);
    };
    const double eta = 64 * p.wire_resistance * p.g_max;
    const double ratio = at(p.wire_resistance) / at(p.wire_resistance / 2);
    std::printf("      random 8 × 8 tile: error ratio at r_w and r_w/2 = %.6f (η = %.2e)\n", ratio, eta);
    s.check("wires: the error against Gᵀ V is first order in r_w (ratio 2)", ratio - 2, 10 * eta);
  }
  {
    CrossbarParameters p;
    p.rows = 6, p.columns = 9;
    const double a1 = uniform_coefficient(p, 1.5), a2 = uniform_coefficient(p, 0.75), rich = 2 * a2 - a1;
    const double want = Crossbar::ir_coefficient(6, 9, false);
    std::printf("      uniform 6 × 9 single-sided: coefficient %.6f (Richardson), derived %.6f\n", rich, want);
    s.check("wires: single-sided first-order IR coefficient of a uniform 6 × 9 tile", rich / want - 1, 1e-6);
  }
  {
    CrossbarParameters p;
    p.rows = 11, p.columns = 11, p.dual_sided = true;
    const double a1 = uniform_coefficient(p, 1.5), a2 = uniform_coefficient(p, 0.75), rich = 2 * a2 - a1;
    const double want = Crossbar::ir_coefficient(11, 11, true);
    std::printf("      uniform 11 × 11 dual-sided: coefficient %.6f (Richardson), derived %.6f, the monograph's bound N²/4 = %.2f\n", rich, want,
                Crossbar::monograph_dual_bound(11));
    s.check("wires: dual-sided first-order IR coefficient of a uniform 11 × 11 tile", rich / want - 1, 1e-6);
    std::size_t first = 0;
    for (std::size_t n = 2; n <= 512; n++)
      if (Crossbar::ir_coefficient(n, n, true) > Crossbar::monograph_dual_bound(n)) first = n + 1;
    std::printf("      the dual-sided bound N²/4 holds at first order from N = %zu; at N = 128 the coefficient is %.1f against %.0f\n", first,
                Crossbar::ir_coefficient(128, 128, true), Crossbar::monograph_dual_bound(128));
    s.require("wires: the monograph's dual-sided bound fails at N = 11 and holds at N = 128 (first order)",
              Crossbar::ir_coefficient(11, 11, true) > Crossbar::monograph_dual_bound(11) &&
                  Crossbar::ir_coefficient(128, 128, true) < Crossbar::monograph_dual_bound(128));
    const double c128s = Crossbar::ir_coefficient(128, 128, false), c128d = Crossbar::ir_coefficient(128, 128, true);
    const double c256d = Crossbar::ir_coefficient(256, 256, true);
    std::printf("      ch. 39 design N = 128, r_w 1.5 Ω, g_max 2.5 µS: dual-sided first order %.3f %% (the monograph's bound 1.54 %%); "
                "single over dual %.3f\n",
                100 * c128d * 1.5 * 2.5e-6, c128s / c128d);
    std::printf("      ch. 38 table EC6 point N = 256, r_w 1.5 Ω, R_on 640 kΩ: dual-sided first order %.3f %% (the table's 3.84 %%)\n",
                100 * c256d * 1.5 / 640e3);
  }
  {
    CrossbarParameters p;
    double worst = 0;
    for (int k = 0; k < 10; k++) {
      const auto t = random_tile(p, rng);
      std::vector<double> v(p.rows);
      for (auto& x : v) x = rng.uniform(-0.2, 0.2);
      const double eta = 64 * p.wire_resistance * p.g_max;
      worst = std::max(worst, t.ir_error(v) / (Crossbar::monograph_single_bound(8, eta) * p.wire_resistance * p.g_max));
    }
    std::printf("      ten random 8 × 8 tiles, signed inputs: largest error over the monograph's single-sided bound %.4f\n", worst);
    s.require("wires: random tiles lie within the monograph's single-sided bound", worst <= 1);
  }
  {
    CrossbarParameters p;
    p.rows = 5, p.columns = 7, p.wire_resistance = 0;
    auto t = uniform_tile(p);
    t.program(2, 3, p.g_min);
    const double exact = t.floating_read(2, 3), closed = Crossbar::sneak_conductance(5, 7, p.g_max, p.g_min);
    s.check("sneak paths: a floating-line read of a uniform 5 × 7 tile equals the closed form", exact / closed - 1, 1e-12);
    const double on = Crossbar::sneak_conductance(64, 64, p.g_max, p.g_max), off = Crossbar::sneak_conductance(64, 64, p.g_max, p.g_min);
    std::printf("      64 × 64 selectorless tile, every other cell on: read margin G_eff(on)/G_eff(off) = %.4f (cell ratio %.0f)\n", on / off,
                p.g_max / p.g_min);
  }
  {
    CrossbarParameters p;
    p.dual_sided = true;
    const auto t = random_tile(p, rng);
    std::vector<double> v(p.rows);
    for (auto& x : v) x = rng.uniform(-0.2, 0.2);
    const auto sol = t.solve(v);
    double delivered = 0, in = 0, out = 0;
    for (std::size_t r = 0; r < p.rows; r++) delivered += v[r] * sol.driver_currents[r], in += sol.driver_currents[r];
    for (double i : sol.currents) out += i;
    s.check("Tellegen: dissipation equals the power the drivers deliver", sol.power / delivered - 1, 1e-9);
    double scale = 0;
    for (double i : sol.driver_currents) scale += std::abs(i);
    s.check("Kirchhoff: the drivers' currents leave through the columns", (in - out) / scale, 1e-9);
  }

  // Faults.
  {
    const int trials = 400000;
    auto absorbed = [&](double p_zero, double p_positive) {
      int ok = 0;
      for (int i = 0; i < trials; i++) {
        double w = 0;
        if (rng.uniform() >= p_zero) w = (rng.uniform() < p_positive ? 1 : -1) * rng.uniform();
        const Stuck kind = rng.uniform() < 0.5 ? Stuck::high : Stuck::low;
        const bool plus = rng.uniform() < 0.5;
        const auto st = memristive::program_pair(w, 1.0, 2.5e-7, 2.5e-6, plus ? kind : Stuck::none, plus ? Stuck::none : kind);
        ok += st.exact;
      }
      return static_cast<double>(ok) / trials;
    };
    const double se = 0.5 / std::sqrt(static_cast<double>(trials));
    const double sym = absorbed(0, 0.5), skew = absorbed(0, 0.8), pruned = absorbed(0.3, 0.5);
    std::printf("      absorbed single-branch faults: symmetric %.4f, skewed (80 %% positive) %.4f, pruned (30 %% zero) %.4f\n", sym, skew, pruned);
    s.check("stuck-at: half of single-branch faults absorbed, symmetric and skewed weights", std::max(std::abs(sym - 0.5), std::abs(skew - 0.5)), 4 * se);
    s.check("stuck-at: (1 + P(W = 0))/2 absorbed for pruned weights", pruned - 0.65, 4 * se);
  }
  {
    const double n63 = 1e8, shape = 1.5, pf = 0.01;
    const double n = memristive::cycles_to_failure(pf, n63, shape);
    std::printf("      Weibull k = 1.5: p_f = 0.01 at %.5f N₆₃ (the monograph's 0.046)\n", n / n63);
    CrossbarParameters p;
    p.rows = 400, p.columns = 500, p.wire_resistance = 0;
    Crossbar plus(p), minus(p);
    const std::size_t worn = plus.wear(n, n63, shape, 0.5, rng) + minus.wear(n, n63, shape, 0.5, rng);
    std::size_t hard = 0;
    for (std::size_t r = 0; r < p.rows; r++)
      for (std::size_t c = 0; c < p.columns; c++) {
        const double w = rng.uniform(-1.0, 1.0);
        hard += !memristive::program_pair(w, 1.0, p.g_min, p.g_max, plus.stuck(r, c), minus.stuck(r, c)).exact;
      }
    const double cells = static_cast<double>(p.rows * p.columns), frac = static_cast<double>(hard) / cells;
    std::printf("      after wear: %.5f of cells stuck, %.5f of weights unrecoverable (p_hard = %.5f)\n", worn / (2 * cells), frac,
                memristive::hard_fault_probability(pf));
    s.check("endurance: unrecoverable weights after wear to F = 0.01 equal p_hard = p_f",
            frac - memristive::hard_fault_probability(pf), 4 * std::sqrt(pf * (1 - pf) / cells));
    const double ref = memristive::characteristic_life(1e8, 1e-12, 1e-12, 2, 0.5 * 1.602176634e-19, 400, 400);
    const double hot = memristive::characteristic_life(1e8, 1e-12, 1e-12, 2, 0.5 * 1.602176634e-19, 700, 400);
    const double hard_write = memristive::characteristic_life(1e8, 2e-12, 1e-12, 2, 0.5 * 1.602176634e-19, 400, 400);
    s.require("endurance: N₆₃ is N_ref at the reference and falls with temperature and write energy",
              std::abs(ref / 1e8 - 1) < 1e-14 && hot < ref && std::abs(hard_write / ref - 0.25) < 1e-14);
  }

  // Spread, drift, noise, conversion.
  {
    CrossbarParameters p;
    p.rows = 16, p.columns = 1, p.wire_resistance = 0;
    Crossbar t(p);
    std::vector<double> g(16), v(16);
    double sgv = 0, sg2v2 = 0;
    for (int r = 0; r < 16; r++) {
      g[r] = p.g_min + (p.g_max - p.g_min) * (r + 1) / 17.0, v[r] = 0.2 * std::sin(1.0 + r);
      sgv += g[r] * v[r], sg2v2 += g[r] * g[r] * v[r] * v[r];
    }
    const double sigma = 0.2;
    const int n = 40000;
    std::vector<double> xs(n);
    for (int k = 0; k < n; k++) {
      for (std::size_t r = 0; r < 16; r++) t.set_conductance(r, 0, g[r]);
      t.spread(sigma, rng);
      xs[k] = t.ideal(v)[0];
    }
    double m = 0;
    for (double x : xs) m += x;
    m /= n;
    double m2 = 0, m4 = 0;
    for (double x : xs) m2 += (x - m) * (x - m), m4 += std::pow(x - m, 4);
    m2 /= n - 1, m4 /= n;
    const double mean_want = std::exp(sigma * sigma / 2) * sgv, var_want = (std::exp(sigma * sigma) - 1) * std::exp(sigma * sigma) * sg2v2;
    s.check("spread: a column's mean is e^{σ²/2} Σ G V", (m - mean_want) / std::sqrt(m2 / n), 4);
    s.check("spread: a column's variance is (e^{σ²} − 1) e^{σ²} Σ G² V²", (m2 - var_want) / std::sqrt((m4 - m2 * m2) / n), 4);
  }
  {
    const double loss = 1 - memristive::drift_factor(1e7, 1, 0.02);
    std::printf("      drift over 10⁷ s at ν = 0.02: loss %.4f (the monograph's 27.6 %%)\n", loss);
    s.check("drift: the monograph's 27.6 % loss over 10⁷ s at ν = 0.02", loss - 0.276, 5e-4);
    CrossbarParameters p;
    p.rows = 400, p.columns = 500, p.wire_resistance = 0;
    Crossbar t(p);
    for (std::size_t r = 0; r < p.rows; r++)
      for (std::size_t c = 0; c < p.columns; c++) t.set_conductance(r, c, 1.0);
    t.drift(1e7, 1, 0.02, 0.005, rng);
    double m = 0, m2 = 0;
    const double cells = static_cast<double>(p.rows * p.columns);
    for (std::size_t r = 0; r < p.rows; r++)
      for (std::size_t c = 0; c < p.columns; c++) m += t.conductance(r, c), m2 += t.conductance(r, c) * t.conductance(r, c);
    m /= cells, m2 = m2 / cells - m * m;
    s.check("drift: the mean factor over spread exponents is exp(−ν̄L + σ²L²/2)", (m - memristive::mean_drift_factor(1e7, 1, 0.02, 0.005)) / std::sqrt(m2 / cells), 4);
    // Ratiometric compensation with a homogeneous exponent: a reference column at a known conductance.
    CrossbarParameters q;
    q.rows = 8, q.columns = 5, q.wire_resistance = 0;
    auto tile = random_tile(q, rng);
    std::vector<double> v(q.rows, 0.2);
    const auto before = tile.ideal(v);
    tile.drift(1e7, 1, 0.02, 0.0, rng);
    const auto after = tile.ideal(v);
    double worst = 0;
    for (std::size_t c = 0; c < 4; c++) worst = std::max(worst, std::abs((after[c] / after[4]) / (before[c] / before[4]) - 1));
    s.check("drift: ratiometric compensation is exact for a homogeneous exponent", worst, 1e-12);
  }
  {
    CrossbarParameters p;
    p.rows = 16, p.columns = 1, p.wire_resistance = 0, p.johnson_noise = true;
    Crossbar t(p);
    for (std::size_t r = 0; r < 16; r++) t.program(r, 0, p.g_max);
    memristive::CrossbarBackend b(t);
    b.reset(7);
    const std::vector<double> zero(16, 0.0);
    const int n = 20000;
    double m2 = 0;
    for (int k = 0; k < n; k++) b.apply(zero, p.read_time), m2 += b.read()[0] * b.read()[0];
    m2 /= n;
    const double want = std::pow(b.tile().johnson_sigma(0), 2);
    std::printf("      Johnson noise of a 16-cell column over %.0f ns: σ = %.3e A (full scale at 0.2 V: %.3e A)\n", 1e9 * p.read_time, std::sqrt(want), 16 * p.g_max * 0.2);
    s.check("noise: Johnson variance at the virtual ground is 4 k_B T B Σ G", m2 / want - 1, 4 * std::sqrt(2.0 / n));
  }
  {
    const memristive::Adc adc{8, 1e-6};
    const int n = 100000;
    double worst = 0, ms = 0;
    for (int k = 0; k < n; k++) {
      const double x = rng.uniform(-adc.full_scale, adc.full_scale * (1 - 2.0 / 256));
      const double e = adc.quantise(x) - x;
      worst = std::max(worst, std::abs(e)), ms += e * e;
    }
    ms /= n;
    const double q = adc.lsb();
    s.require("ADC: the error within LSB/2 in range", worst <= q / 2 * (1 + 1e-12));
    s.check("ADC: the mean-square error is LSB²/12", ms / (q * q / 12) - 1, 4 * 12 * std::sqrt((1.0 / 80 - 1.0 / 144) / n));
  }

  // The EC6 tile's wall-plug account against HBM3, every figure declared by the monograph's ch. 38 table (pJ/MAC).
  {
    using computer::Basis;
    using computer::Boundary;
    computer::WallPlugAccount tile(1.0, 1.0), hbm(1.0, 1.0);
    const char* src = "monograph ch. 38, table of wall-plug energy per MAC (EC6)";
    tile.add({"array", Boundary::core, 0.025e-12, Basis::declared, src});
    tile.add({"DAC", Boundary::conversion, 0.035e-12, Basis::declared, src});
    tile.add({"TIA and ADC", Boundary::conversion, 0.095e-12, Basis::declared, src});
    tile.add({"shift-add", Boundary::control, 0.025e-12, Basis::declared, src});
    hbm.add({"FP16 ALU", Boundary::core, 0.7e-12, Basis::declared, src});
    hbm.add({"HBM3 traffic", Boundary::memory_io, 24.3e-12, Basis::declared, src});
    const auto adv = computer::advantage(tile, hbm, 0, 1);
    std::printf("      EC6 tile against HBM3: ratio %.1f on the declared terms; core share %.3f; declared share %.0f %%; boundaries missing: %zu "
                "(memory/IO, drive, cooling, consumables)\n",
                adv.ratio, tile.core_share(), 100 * tile.declared_share(), tile.missing().size());
    // The crossover (ch. 40) per weight: writing it costs c₀ b E_w (ch. 39's VCM figures: c₀ = 2 pulses per bit, b = 6, E_w = 10 pJ),
    // each MAC then 0.18 pJ against HBM3's 25 pJ with no setup.
    const computer::Affine substrate{2 * 6 * 10e-12, 0.18e-12}, baseline{0, 25e-12};
    const auto x = computer::crossover(substrate, baseline);
    std::printf("      per weight written (2 × 6 pulses of 10 pJ): the tile wins beyond %.2f MACs (kind %s); ch. 39's 5 %% write share needs %.0f reads\n",
                x.threshold, x.kind == computer::CrossoverKind::beyond ? "beyond" : "other", 20 * 2 * 6 * 10e-12 / 0.18e-12);
  }
  return s.done();
}
