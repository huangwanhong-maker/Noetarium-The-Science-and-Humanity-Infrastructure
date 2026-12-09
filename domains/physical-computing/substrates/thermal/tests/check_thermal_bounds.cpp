// Checks of the floors and ceilings of computing with heat (thermal_bounds.hpp), held to the monograph's ch16 and ch17,
// to closed forms and to independent methods.
//
// - The bandwidth table (EC1; α_Si = 8.8e−5, α_PCM = 1.4e−7 m²/s): its eight f_max and eight d²/α entries, the
//   −8.69 dB cutoff, the ratio 628.57 and the latch's 9.7 mHz, each within half a unit of its last printed digit; the
//   text's "4.0 µHz" is the sealed file's six-decimal rounding of 4.456 µHz, as the text itself says.
// - The Fourier wall by simulation: a PCM half-space driven sinusoidally at its wall (physis's CattaneoSlab at τ = 0,
//   Crank–Nicolson) has at d = 1 mm the amplitude e^{−1} at f_max and e^{−2} at 4 f_max, lagging 1 and 2 rad.
// - The capacity: −Li₃(−S) equals ∫₀^∞ u ln(1 + S e^{−u}) du by calx's quadrature for S from 0.5 to 10⁶, Li₃(−1) =
//   −3ζ(3)/4, the series and the inversion agree across −1; the monograph's elementary bound holds for every S ≥ 1.
//   By the inversion its excess over the exact capacity is (ln 2/2)L² + (1 − π²/6)L + 1 + Li₃(−1/S), L = ln S; since
//   Li₃(−x) ≥ −x on (0, 1] the excess is at least g(L) = (ln 2/2)L² + (1 − π²/6)L + 1 − e^{−L}, which vanishes at 0 with
//   slope 2 − π²/6 > 0 and g'' = ln 2 − e^{−L} ≥ −0.31, so g > 0 for L > 0; at S = 1 the excess is 1 − 3ζ(3)/4 =
//   0.0985. The bound is tightest there (1.109 times the capacity) and loose by 1.20 at S = 10³, 1.13 at 10⁶.
// - The packet: ΔS = 4.761905e−10 J/K, ε² = 5.798726e−14, ε = 2.40805e−7, ΔΣ = 3.44903e13 (EC1), the aJ packet's
//   34.5 k_B and 24.1 %, the fJ packet's 0.76 %.
// - The TUR table's six rows (η_C, ΔS, ε², B_max), the bits' inversion, and 288 k_B T_C/η_C = 8.35e−18 and 7.28e−17 J;
//   the "10⁻⁶ error rate" at a 6σ margin is a rate of 9.9e−10, and 10⁻⁶ needs 4.75σ, 181 k_B T_C/η_C (a remark: the
//   monograph's figure is conservative by 1.59).
// - The thermal Landauer bound: 2.010e−20, 6.029e−20, 8.613e−21 J, the factor 21 and the "3×".
// - The heat conveyor exactly: its entropy production is J̄ times its affinity E/(k_B T_C) − E/(k_B T_H); its TUR ratio
//   is at least 1 for gaps from 0.01 to 100 k_B T_C, tends to 1 near equilibrium, and multiplies the floor exactly.
// - The conveyor by simulation: Gillespie's algorithm on calx's keyed streams gives its J̄ and D₂ within four standard
//   errors of the tilted generator's.
// - Cattaneo's correction: the decay rate equals the monograph's closed form, its expansion 1 − u/2 + O(u²) and its
//   limit 1/(2√(ατ)); d_coh = 133 nm and f_Cat = 3.18 GHz; and a silicon wall driven at f_Cat (physis's exact
//   characteristics) decays and turns at Re and Im √((iω − τω²)/α).
// - The wall plug (ch17): 12 W against 50 µW + f E_read gives 12,000× at f_break = 0.0475 Hz (one frame every 21 s),
//   with no share at the core; a 10 mW sleep caps it at 1,200×; carrying the skin's embodied carbon (6.2 kg CO₂e per
//   m², EC15) onto the ledger at the monograph's 0.45 kg/kWh over its 20 years leaves 15.2× (a finding), and the
//   11.04-day payback rests on 52 W per m², 43 times the control power the 12,000× rests on (478 days on that).

#include <physical_computing/thermal/thermal_bounds.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>

#include <physis/continuum/hyperbolic_heat.hpp>

using namespace physical_computing::thermal;
using physis::continuum::CattaneoCharacteristics;
using physis::continuum::CattaneoMedium;
using physis::continuum::CattaneoSlab;

namespace {

std::string text(const char* format, double a, double b = 0, double c = 0, double d = 0, double e = 0, double f = 0) {
  char buffer[320];
  std::snprintf(buffer, sizeof buffer, format, a, b, c, d, e, f);
  return buffer;
}

// |value − printed| in units of half the last printed digit.
double digits(double value, double printed, double unit) { return std::fabs(value - printed) / (0.5 * unit); }
// The same for a figure printed with `sig` significant figures.
double significant(double value, double printed, int sig) {
  const double unit = std::pow(10.0, std::floor(std::log10(std::fabs(printed))) - (sig - 1));
  return digits(value, printed, unit);
}

struct Response {
  double amplitude, lag;  // relative to the drive's amplitude; radians
};

// Lock-in of samples x(t) = A sin(ωt − φ) over whole periods: A cos φ = (2/N)Σ x sin ωt, −A sin φ = (2/N)Σ x cos ωt.
struct LockIn {
  double omega, s = 0, c = 0;
  long n = 0;
  void add(double t, double x) { s += x * std::sin(omega * t), c += x * std::cos(omega * t), n++; }
  Response result(double drive) const {
    const double as = 2 * s / static_cast<double>(n), ac = 2 * c / static_cast<double>(n);
    return {std::hypot(as, ac) / drive, std::atan2(-ac, as)};
  }
};

// A Fourier half-space (κ, C with κ/C = α) driven at x = 0 by a sin 2πft, read at depth d (a cell centre), after
// `settle` periods, over `window` periods; 400 steps a period, cells of d/40.5, the far end beyond 10δ + d.
Response fourier_wall(double alpha, double d, double f, int settle, int window) {
  const double a = 1, kappa = 0.2, omega = 2 * std::numbers::pi * f;
  const CattaneoMedium m{kappa, kappa / alpha, 0.0};
  const double delta = std::sqrt(alpha / (std::numbers::pi * f)), dx = d / 40.5;
  const auto cells = static_cast<std::size_t>(std::ceil((10 * delta + d) / dx));
  CattaneoSlab slab(m, static_cast<double>(cells) * dx, cells, CattaneoSlab::Ends::wall, 0, [=](double t) { return a * std::sin(omega * t); });
  const double dt = 1 / (400 * f);
  for (int i = 0; i < 400 * settle; i++) slab.step(dt);
  LockIn lock{omega};
  for (int i = 0; i < 400 * window; i++) {
    slab.step(dt);
    lock.add(slab.time(), slab.temperature(40));
  }
  return lock.result(a);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double kB = boltzmann, pi = std::numbers::pi;

  // 1. The bandwidth table and the figures around it (ch16, Table "Exact Verified Carnot–Fourier Bandwidth Wall").
  {
    const double aSi = 8.8e-5, aPCM = 1.4e-7;
    const double d[4] = {1e-7, 1e-5, 1e-3, 1e-1};
    const double si[4] = {2801126998.4174, 280112.6998, 28.0113, 0.0028}, si_unit[4] = {1e-4, 1e-4, 1e-4, 1e-4};
    const double pcm[4] = {4456338.406573, 445.633841, 0.044563, 0.000004}, pcm_unit = 1e-6;
    const double tsi[4] = {1.14e-10, 1.14e-6, 1.14e-2, 1.14e2}, tpcm[4] = {7.14e-8, 7.14e-4, 7.14e0, 7.14e4};
    double worst = 0;
    for (int i = 0; i < 4; i++) {
      worst = std::fmax(worst, digits(fourier_bandwidth(aSi, d[i]), si[i], si_unit[i]));
      worst = std::fmax(worst, digits(fourier_bandwidth(aPCM, d[i]), pcm[i], pcm_unit));
      worst = std::fmax(worst, significant(d[i] * d[i] / aSi, tsi[i], 3));
      worst = std::fmax(worst, significant(d[i] * d[i] / aPCM, tpcm[i], 3));
    }
    const double dB = 20 * std::log10(fourier_gain(aSi, 1e-3, fourier_bandwidth(aSi, 1e-3)));
    worst = std::fmax(worst, digits(dB, -8.69, 0.01));
    worst = std::fmax(worst, digits(aSi / aPCM, 628.57, 0.01));
    worst = std::fmax(worst, digits(1e3 / 103.0303, 9.7, 0.1));  // the 2 mm Stefan latch as a rate, mHz
    const double wall = fourier_bandwidth(aPCM, 0.1);
    s.check(text("the bandwidth table (eight f_max, eight d²/α), −8.69 dB, 628.57 and 9.7 mHz: |error| ÷ half the last printed digit; "
                 "PCM at 10 cm is %.4e Hz, printed \"4.0 µHz\" (the file's six-decimal %.6f)",
                 wall, wall),
            worst, 1.0);
  }

  // 2. The Fourier wall by simulation: a PCM half-space driven at its wall, read 1 mm in.
  {
    const double aPCM = 1.4e-7, d = 1e-3, fmax = fourier_bandwidth(aPCM, d);
    const Response at1 = fourier_wall(aPCM, d, fmax, 60, 10), at4 = fourier_wall(aPCM, d, 4 * fmax, 60, 10);
    const Response early = fourier_wall(aPCM, d, fmax, 40, 10);
    const double e1 = std::fabs(at1.amplitude / std::exp(-1.0) - 1), e4 = std::fabs(at4.amplitude / std::exp(-2.0) - 1);
    const double p1 = std::fabs(at1.lag - 1), p4 = std::fabs(at4.lag - 2);
    const double settled = std::fabs(at1.amplitude / early.amplitude - 1);
    // Crank–Nicolson with 400 steps a period and 40.5 (20.25) cells a skin depth: errors of order (k Δx)² ≈ 1e−3.
    s.check(text("the Fourier wall simulated (PCM, d = 1 mm, f_max = %.6f Hz): |H| = %.6f (e⁻¹ %.6f), %.6f at 4 f_max (e⁻² %.6f), lag %.5f rad; "
                 "largest relative error",
                 fmax, at1.amplitude, std::exp(-1.0), at4.amplitude, std::exp(-2.0), at1.lag) +
                text(" (lag at 4 f_max %.5f; 40 against 60 periods of settling %.1e)", at4.lag, settled),
            std::fmax(std::fmax(e1, e4), std::fmax(p1, p4 / 2)), 2e-3);
  }

  // 3. The capacity: the trilogarithm against quadrature, and the monograph's bound.
  {
    double worst_q = 0;
    for (double S : {0.5, 1.0, 10.0, 1e3, 1e6}) {
      const double top = std::fmax(std::log(S), 0.0) + 60;
      const auto q = calx::quadrature::integrate([S](double u) { return u * std::log1p(S * std::exp(-u)); }, 0.0, top, 1e-13, 1e-13, 4000);
      worst_q = std::fmax(worst_q, std::fabs(-trilogarithm(-S) / q.value - 1));
    }
    const double zeta3 = 1.2020569031595942854;
    // At −1 the series runs its 4·10⁵ terms, so rounding of order √N ε ≈ 7e−14 bounds the agreement.
    const double at_minus_one = std::fabs(trilogarithm(-1) + 0.75 * zeta3);
    const double across = std::fabs(trilogarithm(-1 - 1e-9) - trilogarithm(-1 + 1e-9));  // slope ln 2 ≈ 0.69: 1.4e−9 expected
    double worst_excess = 1e300, worst_identity = 0;
    for (double L = 0; L <= 60; L += 0.25) {
      const double S = std::exp(L), exact = -trilogarithm(-S);
      const double bound = fourier_capacity_bound(1, 1, S) / (fourier_bandwidth(1, 1) / (2 * std::numbers::ln2));
      const double excess = std::numbers::ln2 / 2 * L * L + (1 - pi * pi / 6) * L + 1 + trilogarithm(-1 / S);
      worst_excess = std::fmin(worst_excess, bound - exact);
      worst_identity = std::fmax(worst_identity, std::fabs(bound - exact - excess) / bound);
    }
    const double loose3 = fourier_capacity_bound(1, 1, 1e3) / fourier_capacity(1, 1, 1e3);
    const double loose6 = fourier_capacity_bound(1, 1, 1e6) / fourier_capacity(1, 1, 1e6);
    s.require("the capacity: −Li₃(−S) equals the integral, Li₃(−1) = −3ζ(3)/4, the inversion meets the series at −1, and the bound holds for every S ≥ 1",
              worst_q < 1e-11 && at_minus_one < 1e-13 && across < 2e-9 && worst_excess > 0 && worst_identity < 1e-12,
              text("quadrature %.1e; ζ(3) %.1e; across −1 %.1e; least excess %.4f; identity %.1e; bound ÷ exact %.4f at S = 10³, %.4f at 10⁶",
                   worst_q, at_minus_one, across, worst_excess, worst_identity, loose3) +
                  text(" (10⁶: %.4f)", loose6));
  }

  // 4. The EC1 packet.
  {
    const double dS = packet_entropy(1e-6, 350, 300), eps2 = tur_floor(1e-6, 350, 300);
    double worst = 0;
    worst = std::fmax(worst, significant(dS, 4.761905e-10, 7));
    worst = std::fmax(worst, significant(eps2, 5.798726e-14, 7));
    worst = std::fmax(worst, significant(std::sqrt(eps2), 2.40805e-7, 6));
    worst = std::fmax(worst, significant(dS / kB, 3.44903e13, 6));
    worst = std::fmax(worst, significant(packet_entropy(1e-18, 350, 300) / kB, 34.5, 3));
    worst = std::fmax(worst, significant(100 * std::sqrt(tur_floor(1e-18, 350, 300)), 24.1, 3));
    worst = std::fmax(worst, significant(100 * std::sqrt(tur_floor(1e-15, 350, 300)), 0.76, 2));
    s.check(text("the EC1 packet: ΔS = %.7e J/K, ε² = %.7e, ε = %.6e, ΔΣ = %.6e k_B; |error| ÷ half the last printed digit", dS, eps2, std::sqrt(eps2), dS / kB), worst, 1.0);
  }

  // 5. The TUR table, the bits' inversion and the binary gate.
  {
    struct Row {
      double Q, TH, eta, dS, eps2, B;
    };
    const Row rows[6] = {{1e-18, 350, 14.29, 4.7619e-22, 5.7987e-2, 0.47},   {1e-15, 350, 14.29, 4.7619e-19, 5.7987e-5, 5.45},
                         {1e-12, 350, 14.29, 4.7619e-16, 5.7987e-8, 10.43},  {1e-6, 350, 14.29, 4.7619e-10, 5.7987e-14, 20.40},
                         {1e-3, 315, 4.76, 1.5873e-7, 1.7396e-16, 24.59},    {1e-3, 450, 33.33, 1.1111e-6, 2.4852e-17, 25.99}};
    double worst = 0, inversion = 0;
    for (const auto& r : rows) {
      worst = std::fmax(worst, digits(100 * (1 - 300 / r.TH), r.eta, 0.01));
      worst = std::fmax(worst, significant(packet_entropy(r.Q, r.TH, 300), r.dS, 5));
      worst = std::fmax(worst, significant(tur_floor(r.Q, r.TH, 300), r.eps2, 5));
      worst = std::fmax(worst, digits(resolvable_bits(r.Q, r.TH, 300), r.B, 0.01));
      inversion = std::fmax(inversion, std::fabs(packet_for_bits(resolvable_bits(r.Q, r.TH, 300), r.TH, 300) / r.Q - 1));
    }
    // Two levels with a 6σ margin to the threshold between them: ε ≤ 1/12, ΔS ≥ 288 k_B, Q ≥ 288 k_B T_C/η_C (a margin
    // of 12 at B = 0 in packet_for_bits). For an error rate r the margin is z(r), ε ≤ 1/(2z), Q ≥ 8z² k_B T_C/η_C.
    const double gate = packet_for_bits(0, 350, 300, 12), gate_bldg = packet_for_bits(0, 305, 300, 12);
    worst = std::fmax(worst, significant(gate, 8.35e-18, 3));
    worst = std::fmax(worst, significant(gate_bldg, 7.28e-17, 3));
    worst = std::fmax(worst, significant(std::sqrt(tur_floor(1e-3, 315, 300)), 1.32e-8, 3));
    const double rate6 = 0.5 * std::erfc(6 / std::sqrt(2.0));
    const double z = calx::solvers::brent([](double m) { return 0.5 * std::erfc(m / std::sqrt(2.0)) - 1e-6; }, 3.0, 7.0).x;
    s.check(text("the TUR table (η_C, ΔS, ε², B_max), 288 k_B T_C/η_C = %.4e and %.4e J: |error| ÷ half the last printed digit (inversion %.1e; "
                 "a 6σ margin errs at %.2e, 10⁻⁶ needs %.3fσ, %.1f k_B T_C/η_C)",
                 gate, gate_bldg, inversion, rate6, z, 8 * z * z),
            std::fmax(worst, inversion * 1e12), 1.0);
  }

  // 6. The thermal Landauer bound.
  {
    double worst = 0;
    worst = std::fmax(worst, significant(thermal_landauer(350, 300), 2.010e-20, 4));
    worst = std::fmax(worst, significant(thermal_landauer(315, 300), 6.029e-20, 4));
    worst = std::fmax(worst, significant(thermal_landauer(450, 300), 8.613e-21, 4));
    const double factor = thermal_landauer(315, 300) / physis::statistical_mechanics::landauer_bound(300);
    const double three = thermal_landauer(315, 300) / thermal_landauer(350, 300);
    worst = std::fmax(worst, digits(factor, 21, 1));
    worst = std::fmax(worst, digits(three, 3, 1));
    s.check(text("the thermal Landauer bound k_B T_C ln 2/η_C: %.4e, %.4e, %.4e J, %.4f times physis's Landauer bound, %.4f times the 50 K lift's; "
                 "|error| ÷ half the last printed digit",
                 thermal_landauer(350, 300), thermal_landauer(315, 300), thermal_landauer(450, 300), factor, three),
            worst, 1.0);
  }

  // 7. The heat conveyor exactly.
  {
    double worst_sigma = 0, least = 1e300, worst_identity = 0, near = 0, far = 0;
    for (double g = 0.01; g <= 100.0001; g *= std::pow(10.0, 0.25)) {
      const HeatConveyor c{g * kB * 300};
      const auto st = c.heat_current();
      const double affinity = c.gap / (kB * 300) - c.gap / (kB * 350);
      worst_sigma = std::fmax(worst_sigma, std::fabs(st.entropy_production / (st.mean_rate * affinity) - 1));
      least = std::fmin(least, st.tur_ratio);
      worst_identity = std::fmax(worst_identity, std::fabs(c.relative_variance(1e-6) / (tur_floor(1e-6, 350, 300) * st.tur_ratio) - 1));
      if (g < 0.011) near = st.tur_ratio;
      far = st.tur_ratio;
    }
    s.require("the heat conveyor: σ = J̄ A, its TUR ratio ≥ 1 for gaps of 0.01 to 100 k_B T_C and → 1 near equilibrium, and ε² = floor × ratio",
              worst_sigma < 1e-10 && least >= 1 - 1e-12 && near - 1 < 1e-4 && worst_identity < 1e-12,
              text("σ ÷ J̄A − 1: %.1e; least ratio %.8f; at 0.01 k_B T_C %.8f, at 100 k_B T_C %.4f; identity %.1e", worst_sigma, least, near, far, worst_identity));
  }

  // 8. The conveyor by simulation (Gillespie's algorithm).
  {
    const HeatConveyor c{2 * kB * 300};
    const auto k = c.rates();
    const auto st = c.heat_current();
    calx::random::Stream rng(20261209, 8, 0, 0);
    const int runs = 4000;
    const double horizon = 400, burn = 20;
    double sum = 0, sum2 = 0;
    for (int r = 0; r < runs; r++) {
      int state = 0;
      double t = -burn, n = 0;
      for (;;) {
        double out = 0;
        for (int j = 0; j < 3; j++)
          if (j != state) out += k(state, j);
        t += rng.exponential() / out;
        if (t > horizon) break;
        double pick = rng.uniform() * out;
        int next = -1;
        for (int j = 0; j < 3; j++)
          if (j != state) {
            pick -= k(state, j);
            next = j;
            if (pick < 0) break;
          }
        if (t > 0) n += (state == 0 && next == 1) ? 1 : (state == 1 && next == 0) ? -1 : 0;
        state = next;
      }
      sum += n, sum2 += n * n;
    }
    const double mean = sum / (runs * horizon), var = (sum2 / runs - (sum / runs) * (sum / runs)) / horizon;
    const double se_mean = std::sqrt(st.variance_rate / (runs * horizon)), se_var = std::sqrt(2.0 / (runs - 1));
    const double zm = (mean - st.mean_rate) / se_mean, zv = (var / st.variance_rate - 1) / se_var;
    s.check(text("the conveyor by Gillespie (E = 2 k_B T_C, 4000 runs of 400 s): J̄ %.5f against %.5f, D₂ %.5f against %.5f; largest |z|", mean, st.mean_rate, var, st.variance_rate),
            std::fmax(std::fabs(zm), std::fabs(zv)), 4.0);
  }

  // 9. Cattaneo's correction to the Fourier wall.
  {
    const double aSi = 8.8e-5, tau = 5e-11, fcat = 1 / (2 * pi * tau);
    double worst_form = 0;
    for (double u : {1e-3, 0.1, 1.0, 10.0, 1e3}) {
      const double f = u * fcat, delta = std::sqrt(aSi / (pi * f));
      // The monograph's 2γ² = (ω/α)(√(1 + u²) − u), written as (ω/α)/(√(1 + u²) + u) to avoid cancellation at large u.
      const double closed = std::sqrt(2 * pi * f / (2 * aSi) / (std::sqrt(1 + u * u) + u));
      worst_form = std::fmax(worst_form, std::fabs(cattaneo_decay_rate(aSi, tau, f) * delta / (closed * delta) - 1));
    }
    // 1 − u/2 is the expansion to first order; its remainder is u²/8 + O(u³) relative.
    const double u = 1e-2, f = u * fcat;
    const double first = cattaneo_decay_rate(aSi, tau, f) * std::sqrt(aSi / (pi * f)) - (1 - u / 2);
    const double limit = cattaneo_decay_rate(aSi, tau, 1e6 * fcat) * 2 * std::sqrt(aSi * tau);
    const double fourier = std::fabs(cattaneo_decay_rate(aSi, 0, 1e3) / std::sqrt(pi * 1e3 / aSi) - 1);
    const double dcoh = 2 * std::sqrt(aSi * tau);
    double worst_digits = std::fmax(significant(dcoh * 1e9, 133, 3), significant(fcat * 1e-9, 3.18, 3));

    // A silicon wall driven at f_Cat, read 100 and 200 nm in (exact characteristics, Δt = P/400); the phase difference is
    // taken modulo 2π (it is 1.66 rad).
    const CattaneoMedium m{148.0, 148.0 / aSi, tau};
    const double omega = 2 * pi * fcat, period = 1 / fcat, dx = m.wave_speed() * period / 400;
    CattaneoCharacteristics ch(m, 2000 * dx, 2000, 0, CattaneoCharacteristics::Left::temperature, [=](double t) { return std::sin(omega * t); },
                               CattaneoCharacteristics::Right::transparent);
    for (int i = 0; i < 400 * 40; i++) ch.step();
    const std::size_t j1 = static_cast<std::size_t>(std::lround(100e-9 / dx)), j2 = static_cast<std::size_t>(std::lround(200e-9 / dx));
    LockIn l1{omega}, l2{omega};
    for (int i = 0; i < 400 * 10; i++) {
      ch.step();
      l1.add(ch.time(), ch.temperature(j1)), l2.add(ch.time(), ch.temperature(j2));
    }
    const Response r1 = l1.result(1), r2 = l2.result(1);
    const double span = ch.node(j2) - ch.node(j1);
    const double gamma = std::log(r1.amplitude / r2.amplitude) / span, wave = std::remainder(r2.lag - r1.lag, 2 * pi) / span;
    const auto root = std::sqrt(std::complex<double>(-tau * omega * omega, omega) / aSi);
    const double eg = std::fabs(gamma / root.real() - 1), ek = std::fabs(wave / root.imag() - 1);
    s.require("Cattaneo's correction: the closed form, 1 − u/2 + O(u²), the limit 1/(2√(ατ)), d_coh = 133 nm, f_Cat = 3.18 GHz, and a silicon wall driven at f_Cat",
              worst_form < 1e-12 && std::fabs(first / (u * u / 8) - 1) < 0.05 && std::fabs(limit - 1) < 1e-3 && fourier < 1e-14 && worst_digits <= 1 && eg < 1e-3 && ek < 1e-3,
              text("closed form %.1e; remainder ÷ u²/8 %.4f; limit %.6f; d_coh %.2f nm, f_Cat %.4f GHz; simulated decay and wavenumber errors %.1e, %.1e",
                   worst_form, first / (u * u / 8), limit, dcoh * 1e9, fcat * 1e-9, eg) +
                  text(" (%.1e)", ek));
  }

  // 10. The wall plug of ch17's W8 zone, and the skin's embodied carbon on the ledger.
  {
    const double day = 86400, P_cmos = 12.0, P_sleep = 50e-6, E_read = 20e-3, A = 12000;
    const double f_break = break_even_polling(P_cmos, A, P_sleep, E_read);
    const auto digital = digital_zone_account(day, P_cmos);
    const auto passive = passive_zone_account(day, P_sleep, f_break, E_read);
    const auto adv = physical_computing::computer::advantage(passive, digital, 1 / f_break, 15 * 60);
    const auto wifi = passive_zone_account(day, 10e-3, 0, E_read);
    const double wifi_ratio = digital.total() / wifi.total();
    const auto missing = passive.missing();
    // The skin's embodied carbon (EC15: 6.2 kg CO₂e per m², a 20-year life) as grid energy at 0.45 kg/kWh, 10 m².
    const double embodied = carbon_as_grid_energy(10 * 6.2, 0.45), life_days = 20 * 365;
    const auto whole = passive_zone_account(day, P_sleep, f_break, E_read, embodied, life_days);
    const double whole_ratio = digital.total() / whole.total();
    const double payback = carbon_payback_days(6.2, 0.45, 0.052), payback_control = carbon_payback_days(6.2, 0.45, P_cmos / 10 / 1000);
    const bool ok = digits(f_break, 0.0475, 1e-4) <= 1 && std::fabs(adv.ratio / A - 1) < 1e-12 && adv.latency_met && passive.core_share() == 0 &&
                    passive.dominant() == physical_computing::computer::Boundary::conversion && missing.size() == 3 && std::fabs(wifi_ratio / 1200 - 1) < 1e-12 &&
                    break_even_polling(P_cmos, A, 10e-3, E_read) < 0 && whole.dominant() == physical_computing::computer::Boundary::consumables &&
                    whole_ratio > 1 && whole_ratio < 20 && digits(payback, 11.04, 0.01) <= 1;
    s.require("the wall plug of W8: 12,000× at f_break with no share at the core, capped at 1,200× by a 10 mW sleep; with the skin's embodied carbon "
              "the advantage is about 15× (a finding), and the 11.04-day payback needs the HVAC trim",
              ok,
              text("f_break %.6f Hz (a frame every %.2f s); ratio %.2f; core share %.0f; ratio with a 10 mW sleep %.2f; embodied %.4e J",
                   f_break, 1 / f_break, adv.ratio, passive.core_share(), wifi_ratio, embodied) +
                  text("; daily embodied %.1f J against %.1f J of supervision", embodied / life_days, passive.total()) +
                  text("; payback %.2f days at 52 W/m², %.1f days at the zone's 1.2 W/m²; ratio %.4f", payback, payback_control, whole_ratio) +
                  text("; embodied mean power %.4f W", embodied / life_days / day));
  }

  return s.done();
}
