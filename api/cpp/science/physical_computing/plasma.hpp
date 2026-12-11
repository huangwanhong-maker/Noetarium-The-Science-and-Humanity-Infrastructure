// The plasma family's experiments (substrates/plasma/; ADR 0223), after the photonics adapter.
//
//   plasma.alfven-waveguide   a coronal loop as a delay line for shear Alfvén waves: an impulse at one footpoint read
//                             at the other by physis's exact layered lattice, the loop's eigenperiods against a
//                             uniform corona's; ch. 59's waveguide tested.
//   plasma.tearing-mode       a neoclassical tearing mode grown by the modified Rutherford equation, read by coils
//                             and answered by current drive after a latency; ch. 60's and suite EC11's deadlines
//                             tested.
//
// Both headers hold one substrate each; nothing is skipped. alfven_waveguide.hpp's toroidal continuum and vacuum
// attenuation are closed forms with no run of their own.
//
// The adapter computes nothing of its own: the runs are the domain's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/plasma/alfven_waveguide.hpp>
#include <physical_computing/plasma/tearing_mode.hpp>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace plasma_detail {

// v to `digits` significant figures, as a sentence shows it.
inline std::string text(double v, int digits = 4) {
  std::ostringstream o;
  o << std::setprecision(digits) << v;
  return o.str();
}

}  // namespace plasma_detail

inline void add_plasma(Catalogue& c) {
  namespace pl = ::physical_computing::plasma;
  namespace pcn = ::physis::continuum;

  {
    Experiment e;
    e.id = "plasma.alfven-waveguide";
    e.family = "plasma", e.substrate = "magnetic flux tube (coronal loop)", e.title = "A coronal loop as a delay line";
    e.header = "substrates/plasma/include/physical_computing/plasma/alfven_waveguide.hpp";
    e.model = "shear Alfvén waves ρ(z) ξ_tt = (B²/μ₀) ξ_zz along a uniform field in segments of uniform density, impedance Z = B√(ρ/μ₀), absorbing "
              "ends for the delay line and line-tied ends for the eigenperiods (physis::continuum::magnetohydrodynamics and layered_waves)";
    e.about = "A transverse traction held for one step at one footpoint launches a wave along the loop; the velocity at the other footpoint is "
              "the delay line's output. In a uniform tube the pulse arrives whole after the transit time; dense footpoints reflect part of it at "
              "each interface, so the first arrival carries the product of the interfaces' transmissions and the rest arrives later as echoes. "
              "The line-tied loop's eigenperiods are set beside a uniform corona's of the same length.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 59", "Goupillaud 1961, Geophysics 26, 754"};
    e.task = "a delay line (filter)";
    e.profile = "plasma.coronal-loop";
    e.rule = "none";  // the lattice is exact: no noise to average
    e.params = {
        {"B", "magnetic field B", "T", 0.01, 1e-3, 0.1, false, true, "uniform along the tube"},
        {"n_corona", "proton density of the corona", "1/m³", 1e15, 1e13, 1e17, false, true, ""},
        {"n_foot", "proton density of the footpoints", "1/m³", 1e17, 1e13, 1e19, false, true, "equal to the corona's: a uniform tube"},
        {"L_corona", "length of the corona", "Mm", 96, 10, 300, false, false, ""},
        {"L_foot", "length of each footpoint", "Mm", 2, 0.1, 10, false, false, ""},
        {"dt", "lattice step", "s", 0.005, 2e-3, 0.5, false, true, "segments are rounded to whole steps; at most 10,000 cells"},
        {"transits", "record length", "transits", 4, 1.5, 10, false, false, "in units of the loop's transit time"},
        {"traction", "traction of the impulse", "Pa", 1e-4, 1e-8, 1, false, true, "declared: sets the energy launched, not the shape"},
        {"area", "cross-section of the tube", "m²", 1e12, 1e8, 1e16, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      constexpr double proton_mass = 1.67262192369e-27;  // kg, CODATA 2018
      const double B = a("B"), rho_c = a("n_corona") * proton_mass, rho_f = a("n_foot") * proton_mass;
      const double Lc = a("L_corona") * 1e6, Lf = a("L_foot") * 1e6, L = Lc + 2 * Lf, dt = a("dt");
      const std::vector<double> len{Lf, Lc, Lf}, rho{rho_f, rho_c, rho_f};
      const pl::AlfvenWaveguide loop(len, rho, B);
      const std::vector<double> ulen{L}, urho{rho_c};
      const pl::AlfvenWaveguide uniform(ulen, urho, B);
      const pcn::LayeredLattice probe(loop.segments(), dt, pcn::LayeredLattice::Boundary::absorbing, pcn::LayeredLattice::Boundary::absorbing);
      const std::size_t cells = probe.cells();
      if (cells > 10000)
        throw std::invalid_argument("the loop would take " + std::to_string(cells) + " cells at this step (at most 10,000): raise dt or shorten the tube");
      const double transit = loop.transit_time();
      const auto steps = static_cast<std::size_t>(std::ceil(a("transits") * transit / dt));
      const std::vector<double> force{a("traction")};
      const auto v = loop.delay_line(force, dt, steps);
      const double Z0 = loop.segments().front().impedance(), launched = a("traction") / Z0;
      std::size_t first = v.size();
      for (std::size_t k = 0; k < v.size(); k++)
        if (std::fabs(v[k]) > 0) {
          first = k;
          break;
        }
      double total = 0;
      for (double x : v) total += x * x;
      const bool arrived = first < v.size();
      const double first_share = arrived && total > 0 ? v[first] * v[first] / total : 0.0;
      const double ratio = arrived ? v[first] / launched : 0.0;
      // eigenperiods, line-tied, against a uniform corona of the loop's length
      const double vc = pcn::alfven_speed(B, rho_c), w_uniform = std::numbers::pi * vc / L;
      const auto wl = loop.eigenfrequencies(12 * w_uniform), wu = uniform.eigenfrequencies(12 * w_uniform);
      const bool dense = a("n_foot") > a("n_corona");

      Result r;
      if (!arrived)
        r.summary = "Nothing reached the far footpoint within the record.";
      else if (first_share >= 0.999)
        r.summary = "The impulse arrives whole at the far footpoint after " + plasma_detail::text(first * dt) + " s, as through a delay line.";
      else
        r.summary = "The impulse reaches the far footpoint after " + plasma_detail::text(first * dt) + " s carrying " + plasma_detail::text(100 * first_share, 3) +
                    "% of what arrives within the record; the rest follows as echoes.";
      r.values = {value("transit", "transit time of the loop", transit, "s"), value("arrival", "first arrival", arrived ? first * dt : -1, "s", "−1: none within the record"),
                  value("ratio", "first arrival / velocity launched", ratio), value("transmission", "product of the interfaces' transmissions", loop.direct_transmission()),
                  value("share", "share of the output's energy in the first arrival", first_share),
                  value("period", "fundamental period of the loop", wl.empty() ? -1 : 2 * std::numbers::pi / wl.front(), "s"),
                  value("period_uniform", "fundamental period of a uniform corona", wu.empty() ? -1 : 2 * std::numbers::pi / wu.front(), "s"),
                  value("rounding", "largest rounding of a segment to whole steps", loop.rounding_error())};
      // the far-end velocity, its largest magnitude in each of 400 bins, relative to the velocity launched
      const std::size_t bins = std::min<std::size_t>(400, v.size());
      std::vector<double> tb(bins), vb(bins, 0.0);
      for (std::size_t b = 0; b < bins; b++) {
        const std::size_t k0 = b * v.size() / bins, k1 = (b + 1) * v.size() / bins;
        double m = 0;
        std::size_t at = k0;
        for (std::size_t k = k0; k < k1; k++)
          if (std::fabs(v[k]) > m) m = std::fabs(v[k]), at = k;
        tb[b] = static_cast<double>(at) * dt, vb[b] = m / launched;
      }
      r.series.push_back(series("response", "the far footpoint's velocity after an impulse (largest in each bin)", "time", "s", tb, "|v| / v launched", "", {"far end"}, {vb}));
      Series bars;
      bars.id = "periods", bars.title = "eigenperiods: the loop against a uniform corona of its length", bars.kind = "bars";
      const std::size_t modes = std::min<std::size_t>(6, std::min(wl.size(), wu.size()));
      std::vector<double> pl_, pu_;
      for (std::size_t k = 0; k < modes; k++)
        bars.x.push_back(static_cast<double>(k + 1)), pl_.push_back(2 * std::numbers::pi / wl[k]), pu_.push_back(2 * std::numbers::pi / wu[k]);
      bars.names = {"loop", "uniform corona"}, bars.ys = {pl_, pu_}, bars.x_label = "mode", bars.y_label = "period", bars.y_unit = "s";
      r.series.push_back(bars);
      if (arrived)
        r.claims.push_back(claim("ch59.delay", "A flux tube is a delay line without dispersion: an impulse arrives whole after the transit time",
                                 "Huang 2026, ch. 59", first_share >= 0.99,
                                 "the first arrival at " + plasma_detail::text(first * dt) + " s carries " + plasma_detail::text(first_share) + " of the output's energy within " +
                                     plasma_detail::text(a("transits"), 3) + " transits (taken to hold from 0.99); its amplitude is " + plasma_detail::text(ratio) + " of the launched"));
      else
        r.claims.push_back(undecided("ch59.delay", "A flux tube is a delay line without dispersion: an impulse arrives whole after the transit time", "Huang 2026, ch. 59",
                                     "nothing arrived within the record"));
      if (dense && !wl.empty() && !wu.empty())
        r.claims.push_back(claim("ch59.footpoints", "Dense footpoints lower a loop's fundamental below that of a uniform corona", "Huang 2026, ch. 59", wl.front() < wu.front(),
                                 "fundamental period " + plasma_detail::text(2 * std::numbers::pi / wl.front()) + " s against " + plasma_detail::text(2 * std::numbers::pi / wu.front()) + " s"));
      else
        r.claims.push_back(undecided("ch59.footpoints", "Dense footpoints lower a loop's fundamental below that of a uniform corona", "Huang 2026, ch. 59",
                                     dense ? "no mode below the scan's ceiling" : "the footpoints are not denser than the corona in this run"));
      // the workload of one sample of the delay line
      oh::Workload& w = r.workload;
      w.duration = dt;
      w.core_energy = a("traction") * launched * a("area") * dt;  // the energy one step's wave carries into the tube, τ²/Z₀ · A · dt
      w.samples_in = 1, w.samples_out = 1;
      w.bits_in = 8, w.bits_out = 8;
      w.memory_bits = 8;  // the sample kept
      // a digital machine running the same lattice: each cell's junction scatters two waves, two multiply–adds each
      // with the coefficients precomputed (6 flops); the 2·cells wave values read and written once a step
      w.digital_operations = 6.0 * static_cast<double>(cells);
      w.digital_memory_bits = 2 * 2 * 64.0 * static_cast<double>(cells);
      w.source = "plasma.alfven-waveguide";
      r.limits = {"ideal MHD: no resistivity, no phase mixing across field lines; a uniform field along a straight tube",
                  "the traction and cross-section are declared; the Sun's work in holding the field is not booked",
                  "a natural loop has no instruments: encoding, readout and control are left missing, not zero"};
      return r;
    };
    c.add(std::move(e));
  }

  {
    Experiment e;
    e.id = "plasma.tearing-mode";
    e.family = "plasma", e.substrate = "neoclassical tearing mode in a tokamak, read by magnetic coils", e.title = "An island, its coils and the time left to act";
    e.header = "substrates/plasma/include/physical_computing/plasma/tearing_mode.hpp";
    e.model = "the modified Rutherford equation dw/dt = k_R G(w) with the bootstrap drive, Fitzpatrick's threshold and the regularised polarisation term "
              "(Rutherford 1973; Fitzpatrick 1995), optionally suite EC11's added +c_lock w, current drive switched on a latency after the coils "
              "detect the island; RK4 at 1 µs";
    e.about = "The island grows from its seed; the coils' signal (∝ w², 1 at the 4 cm detection width) is sampled with optional noise and "
              "detection declared after a run of samples above 1. A controller then drives current at the island after its latency: within the "
              "plasma's latency budget it heals the island, beyond it the island reaches the wall or settles. Suite EC11's lead time and ch. 60's "
              "latencies are tested against the run's form of the equation.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 60, suite EC11", "Rutherford 1973, Phys. Fluids 16, 1903", "Fitzpatrick 1995, Phys. Plasmas 2, 825"};
    e.task = "detect a tearing mode and act before the wall";
    e.profile = "plasma.tokamak-coils";
    e.rule = "none";
    e.params = {
        {"form", "suite EC11's added term (1) or the standard form (0)", "", 1, 0, 1, true, false, "EC11 adds +c_lock w, c_lock = 0.38 cm⁻²"},
        {"latency", "controller latency after detection", "s", 0.18e-3, 0.0, 0.3, false, false, "ch. 60's latencies: 0.18 ms, 6.5 ms (edge), 34 ms (cloud)"},
        {"a_cd", "current-drive strength a_cd", "m", 0.279, 0.0, 0.6, false, false, "declared; 0: no drive"},
        {"w_dep", "current-drive deposition width", "m", 0.02, 0.005, 0.05, false, false, "declared"},
        {"noise", "noise of the coils' signal", "", 0.0, 0.0, 0.5, false, false, "standard deviation, relative to the detection level"},
        {"persistence", "samples above threshold to detect", "", 1, 1, 50, true, false, ""},
        {"sample", "coils' sampling interval", "s", 1e-5, 1e-6, 1e-3, false, true, ""},
        {"t_end", "longest simulated time", "s", 1.0, 0.05, 2.0, false, false, "the run stops at the wall or on healing"},
        {"seed", "seed of the noise", "", 0, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      pl::TearingMode m = pl::TearingMode::ec11(a.count("form") == 1);
      m.mre.a_cd = a("a_cd"), m.mre.w_dep = a("w_dep");
      const double dt = 1e-6;
      const auto run = m.simulate(dt, a("t_end"), a("latency"), a("noise"), a("sample"), static_cast<int>(a.count("persistence")), a.count("seed"));
      const double warning = m.warning_time(), lead = m.lead_time(), budget = m.latency_budget(), heal = m.heal_width();
      const auto eq = m.equilibria();
      double saturated = -1;
      for (const auto& q : eq)
        if (q.width > m.seed && q.stable) {
          saturated = q.width;
          break;
        }
      const bool detected = std::isfinite(run.detected), disrupted = std::isfinite(run.disrupted);
      const double end = run.time.back();

      Result r;
      if (disrupted)
        r.summary = "The island reached the wall " + plasma_detail::text(1e3 * (run.disrupted - (detected ? run.detected : 0))) + " ms after the coils detected it.";
      else if (run.healed)
        r.summary = "The drive, on " + plasma_detail::text(1e3 * a("latency")) + " ms after detection, healed the island at " + plasma_detail::text(1e3 * end) + " ms.";
      else
        r.summary = "The island neither healed nor reached the wall: at " + plasma_detail::text(1e3 * end) + " ms it stands at " + plasma_detail::text(100 * run.width.back()) + " cm.";
      r.values = {value("warning", "time from seed to detection (quadrature)", warning, "s"), value("lead", "lead time from detection to the wall (quadrature)", lead, "s"),
                  value("detected", "detection in the run", detected ? run.detected : -1, "s", "−1: not detected"),
                  value("disrupted", "the wall reached in the run", disrupted ? run.disrupted : -1, "s", "−1: not reached"),
                  value("healed", "healed (1) or not (0)", run.healed ? 1 : 0),
                  value("final", "width at the end of the run", run.width.back(), "m")};
      if (std::isfinite(budget)) r.values.push_back(value("budget", "latency budget of the drive", budget, "s"));
      if (std::isfinite(heal)) r.values.push_back(value("heal", "heal width of the drive", heal, "m"));
      if (saturated > 0) r.values.push_back(value("saturated", "stable island without drive", saturated, "m"));
      std::vector<double> tms(run.time.size()), wcm(run.width.size());
      for (std::size_t k = 0; k < run.time.size(); k++) tms[k] = 1e3 * run.time[k], wcm[k] = 100 * run.width[k];
      r.series.push_back(series("width", "island width", "time", "ms", tms, "w", "cm", {"w"}, {wcm}));
      std::vector<double> ws, g0, g1;
      for (int k = 0; k <= 240; k++) {
        const double wv = 0.002 + (0.25 - 0.002) * k / 240.0;
        ws.push_back(100 * wv), g0.push_back(100 * m.rate(wv, false)), g1.push_back(100 * m.rate(wv, true));
      }
      r.series.push_back(series("rate", "growth rate of the island, undriven and driven", "w", "cm", ws, "dw/dt", "cm/s", {"undriven", "driven"}, {g0, g1}));
      r.claims.push_back(claim("ec11.lead", "From detection at 4 cm to the wall at 12 cm the island leaves a lead time of 24.94 ms",
                               "Huang 2026, suite EC11 (ch. 60)", std::fabs(lead - 24.94e-3) <= 0.03e-3,
                               "the run's form gives " + plasma_detail::text(1e3 * lead) + " ms" + (a.count("form") == 1 ? " with the added term" : " in the standard form")));
      r.claims.push_back(claim("ch60.cloud", "A cloud controller at 34 ms misses the disruption", "Huang 2026, ch. 60", lead < 34e-3,
                               "lead time " + plasma_detail::text(1e3 * lead) + " ms against 34 ms"));
      r.claims.push_back(claim("ch60.fpga", "A controller on an FPGA at 0.18 ms acts within the lead time", "Huang 2026, ch. 60", lead > 0.18e-3,
                               "lead time " + plasma_detail::text(1e3 * lead) + " ms against 0.18 ms"));
      // the workload of one discharge's watch: the coils sampled from the seed to the end of the run
      oh::Workload& w = r.workload;
      w.duration = end;
      w.samples_in = 0, w.bits_in = 0;  // nothing is written into the plasma but the drive, booked as the tokamak's
      w.samples_out = std::floor(end / a("sample")) + 1;
      w.bits_out = 16 * w.samples_out;  // at the profile's declared 16 bits
      w.memory_bits = w.bits_out;
      // a digital machine integrating the same equation by RK4 at 1 µs: four evaluations of the bracket a step (about
      // 25 flops with its bootstrap, polarisation, drive and added terms) and the stages' combination (about 10)
      const double steps = std::ceil(end / dt);
      w.digital_operations = steps * (4 * 25 + 10);
      w.digital_memory_bits = 64 * w.samples_out;  // the width kept at the coils' samples
      w.source = "plasma.tearing-mode, seed " + std::to_string(a.count("seed"));
      r.limits = {"one island; no rotation, locking or mode coupling; the Rutherford regime only; the drive acts at once at full strength",
                  "the plasma, its coils, heating and current drive serve the tokamak: the readout books none of their power (declared zero)",
                  "the island's own magnetic energy is not modelled: the core is left missing"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
