// Checks of tearing_mode.hpp.
//
// - The monograph's EC11 reproduced: with its added +c_lock w the quadratures give the precursor at 10.34 ms, the
//   wall at 35.28 ms and the lead time 24.94 ms (0.03 ms: its suite samples w on a grid of 0.01 ms after an
//   integration with a relative tolerance of 10⁻³).
// - An independent method: RK4 at 1 μs, sampling the coils every 1 μs without noise, detects at the quadrature's
//   warning time and reaches the wall at its sum with the lead time (2 μs: one sample and one step), in both forms.
// - The standard form (no added term): the stable island lies beyond the wall (the bootstrap-only closed form gives
//   21.53 cm), so the wall is still reached; the lead time is reported and exceeds every latency the monograph
//   declares (0.18, 6.5 and 34 ms), so its "the cloud misses the disruption" rests on the added term.
// - Both forms have the same small seed threshold below the 1.6 cm seed (the added term is negligible there), found
//   as the unstable zero of the bracket; reported.
// - The monograph's own envelope (its eq. on the lead-time bounds): (1/(k c)) ln((c w_crit + M)/(c w_det + M)) ≤
//   Δt ≤ the same with m, M and m the bracket's largest and smallest values without the added term on [4, 12] cm,
//   holds for the exact lead time.
// - Healing with a declared current drive (a_cd = 0.279 m, w_dep = 2 cm, chosen so that the standard form heals
//   from below 8 cm): a controller whose latency after detection is 0.95 of latency_budget() heals the island in the
//   RK4 run, one at 1.05 of it does not (the driven island then settles at a width of its own, above the heal
//   width); with the added term the same drive cannot heal it even at detection.

#include <physical_computing/plasma/tearing_mode.hpp>

#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <string>

using namespace physical_computing::plasma;

namespace {

std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.5g", x);
  return b;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const TearingMode mono = TearingMode::ec11(true), standard = TearingMode::ec11(false);

  {
    const double tw = mono.warning_time(), tl = mono.lead_time();
    const double err = std::max({std::fabs(tw * 1e3 - 10.34), std::fabs((tw + tl) * 1e3 - 35.28), std::fabs(tl * 1e3 - 24.94)});
    s.check("monograph's EC11 with its added term: 10.34, 35.28 and 24.94 ms (ms)", err, 0.03, "ms");
  }
  {
    double worst = 0;
    for (const auto* m : {&mono, &standard}) {
      const auto run = m->simulate(1e-6, 1.0, std::numeric_limits<double>::infinity(), 0, 1e-6);
      worst = std::max({worst, std::fabs(run.detected - m->warning_time()), std::fabs(run.disrupted - m->warning_time() - m->lead_time())});
    }
    s.check("RK4 detects and disrupts at the quadratures' times, both forms (s)", worst, 2e-6, "s");
  }
  {
    const auto z = standard.equilibria();
    const auto bs = physis::continuum::bootstrap_widths(standard.mre.delta0, standard.mre.a_bs, standard.mre.w_d);
    double ws = 0;
    for (const auto& e : z)
      if (e.stable) ws = e.width;
    const double lead = standard.lead_time();
    s.require("standard form: the stable island lies beyond the wall and the lead time exceeds 34 ms", ws > standard.wall && lead > 0.034,
              "stable island " + str(ws * 100) + " cm (bootstrap only " + str(bs.saturated * 100) + " cm); lead time " + str(lead * 1e3) + " ms against the monograph's " +
                  str(mono.lead_time() * 1e3) + "; margins " + str((lead - 0.18e-3) * 1e3) + ", " + str((lead - 6.5e-3) * 1e3) + ", " + str((lead - 34e-3) * 1e3) + " ms");
  }
  {
    auto threshold = [](const TearingMode& m) {
      for (const auto& e : m.equilibria(m.seed))
        if (!e.stable) return e.width;
      return std::nan("");
    };
    const double a = threshold(mono), b = threshold(standard);
    s.require("both forms have a seed threshold below the 1.6 cm seed", a < mono.seed && b < standard.seed,
              "thresholds " + str(a * 100) + " cm (with the added term) and " + str(b * 100) + " cm (standard)");
  }
  {
    // The monograph's envelope: M and m are the extremes of the bracket without c_lock w on [w_det, w_crit].
    double M = -1e300, mn = 1e300;
    for (int i = 0; i <= 8000; i++) {
      const double w = mono.detection + (mono.wall - mono.detection) * i / 8000.0, g = standard.bracket(w);
      M = std::max(M, g), mn = std::min(mn, g);
    }
    const double k = mono.mre.rate_coefficient, c = mono.added_linear;
    const double lo = std::log((c * mono.wall + M) / (c * mono.detection + M)) / (k * c);
    const double hi = std::log((c * mono.wall + mn) / (c * mono.detection + mn)) / (k * c);
    const double t = mono.lead_time();
    s.require("the monograph's envelope contains the exact lead time", lo <= t && t <= hi, str(lo * 1e3) + " ≤ " + str(t * 1e3) + " ≤ " + str(hi * 1e3) + " ms");
  }
  {
    TearingMode m = standard, ml = mono;
    m.mre.a_cd = ml.mre.a_cd = 0.279, m.mre.w_dep = ml.mre.w_dep = 0.02;
    const double budget = m.latency_budget();
    const auto fast = m.simulate(1e-6, 2.0, 0.95 * budget, 0, 1e-6), slow = m.simulate(1e-6, 2.0, 1.05 * budget, 0, 1e-6);
    const bool lock_hopeless = ml.latency_budget() == 0.0;
    s.require("drive within the latency budget heals, beyond it fails; with the added term it cannot heal at detection",
              fast.healed && !slow.healed && slow.width.back() > m.heal_width() && lock_hopeless,
              "heal width " + str(m.heal_width() * 100) + " cm, latency budget " + str(budget * 1e3) + " ms; too late, the driven island settles at " +
                  str(slow.width.back() * 100) + " cm; with the added term " +
                  (std::isnan(ml.heal_width()) ? std::string("no heal width") : "heal width " + str(ml.heal_width() * 100) + " cm"));
  }
  {
    // k_R = 95 cm²/s as a resistivity, and the Spitzer temperature with that resistivity (lnΛ = 17, Z = 1).
    const double eta = mono.mre.rate_coefficient * physis::continuum::vacuum_permeability / 1.22;
    const double T = calx::solvers::brent([&](double T) { return physis::continuum::spitzer_resistivity(T) - eta; }, 10.0, 1e5, 1e-10).x;
    s.require("k_R = 95 cm²/s is a resistivity of a hot plasma (Spitzer temperature above 100 eV)", T > 100,
              "η = " + str(eta) + " Ω m, Spitzer temperature " + str(T) + " eV");
  }

  return s.done();
}
