// The geophysical family's experiments (substrates/geophysical/; ADR 0223), after the photonics adapter.
//
//   geophysical.seismic-coda  a layered crust whose coda carries the change of a deep stratum's shear speed, read by a
//                             ridge readout beside the direct window and a delay line on the source (ch. 57, EC10)
//   geophysical.weathering    crushed rock weathering on a field against the energy of grinding it, the monograph's
//                             closures beside the shrinking core and Bond's law (ch. 58, EC10)
//   geophysical.observer      an unstable medium watched by a few point sensors: greedy placement, an observer of the
//                             unstable modes and the chapter's contraction bound under a change of unit (ch. 61)
//
// These media exist for purposes of their own (the crust, a farmed field, a site's monitoring): the profiles say
// which energy is already spent for that purpose and is not booked. The adapter computes nothing of its own: the
// runs are the domain's, the readouts tyche's, the optimisation calx's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/geophysical/observer.hpp>
#include <physical_computing/geophysical/seismic_reservoir.hpp>
#include <physical_computing/geophysical/weathering.hpp>

#include <calx/linalg/rectangular.hpp>
#include <calx/optimisation/minimise.hpp>
#include <calx/random/stream.hpp>
#include <physis/continuum/layered_waves.hpp>
#include <physis/dynamics/observers.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <future>
#include <limits>
#include <string>
#include <thread>
#include <vector>

namespace science::physical_computing {

namespace geophysical_detail {

// Four significant figures, for summaries and the details of claims (the values keep every digit).
inline std::string text(double x) {
  char b[32];
  std::snprintf(b, sizeof b, "%.4g", x);
  return b;
}

// The rate of decay of an observer's error between two times of its run (1/s), read from the run.
inline double decay_rate(const ::physical_computing::geophysical::ObserverRun& run, double t1, double t2) {
  auto at = [&](double t) {
    const auto it = std::lower_bound(run.time.begin(), run.time.end(), t - 1e-9);
    return run.error[std::min<std::size_t>(static_cast<std::size_t>(it - run.time.begin()), run.error.size() - 1)];
  };
  return -std::log(at(t2) / at(t1)) / (t2 - t1);
}

}  // namespace geophysical_detail

inline void add_geophysical(Catalogue& c) {
  namespace gp = ::physical_computing::geophysical;
  namespace tl = ::tyche::learning;
  using geophysical_detail::text;

  // ---- the seismic coda --------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "geophysical.seismic-coda";
    e.family = "geophysical", e.substrate = "layered crust read by its seismic coda", e.title = "A crust tells a borehole how a deep stratum softened";
    e.header = "substrates/geophysical/include/physical_computing/geophysical/seismic_reservoir.hpp";
    e.model = "SH waves at vertical incidence in EC10's five strata over a half-space, exact by the Thomson–Haskell propagator and one FFT (Aki and Richards 2002, ch. 7); a ridge readout of θ";
    e.about = "A Ricker source at the surface, a receiver at 100 m. The third stratum's shear speed changes by θ = δc/c; the "
              "readout learns θ from noisy coda samples over many shots. The same readout on the direct window and a delay "
              "line on the source are its baselines; causality makes the direct window blind.";
    e.sources = {"Huang 2026, ch. 57; suite EC10", "Aki and Richards 2002, Quantitative Seismology, ch. 7"};
    e.task = "θ = δc₃/c₃ estimated from one shot";
    e.profile = e.id;
    e.params = {
        {"theta", "change of shear speed θ", "", -220.0 / 2600.0, -0.2, 0.2, false, false, "EC10's −220 m/s on 2600 m/s; for the coda change and the trace"},
        {"densities", "densities", "", 2, 0, 2, true, false, "0 declared (sediments over rock); 1 uniform density (the chapter's coefficients); 2 uniform modulus (EC10's scheme)"},
        {"frequency", "Ricker peak frequency", "Hz", 12, 4, 30, false, false, ""},
        {"spread", "prior half-width of θ", "", 0.01, 1e-3, 0.1, false, true, "θ drawn uniform in ±spread for each shot"},
        {"gamma", "linear bound's gain Γ", "", 100, 2, 1e4, false, true, "sets the sensor noise: the best linear readout's error is the prior's over Γ"},
        {"shots", "shots", "", 400, 100, 800, true, false, "three quarters train the readout"},
        {"samples", "samples per trace", "", 220, 120, 400, true, false, "at 5 ms; the direct window is the first 60"},
        {"seed", "stream", "", 2, 0, 1000, true, false, "the shots' θ and noise (the check's is 2)"},
    };
    e.run = [](const Args& a) {
      const int dens = static_cast<int>(a.count("densities"));
      const auto choice = dens == 0 ? gp::Densities::declared : dens == 1 ? gp::Densities::uniform_density : gp::Densities::uniform_modulus;
      const gp::SeismicReservoir crust(gp::ec10_column(choice), a("frequency"));
      const std::size_t samples = a.count("samples"), split = 60, coda = samples - split, shots = a.count("shots"), train = shots * 3 / 4;
      const double theta = a("theta"), st = a("spread"), gamma = a("gamma");
      const auto u0 = crust.trace(0, samples), u1 = crust.trace(theta, samples), g = crust.jacobian(0, samples);
      double peak = 0, direct = 0, g2 = 0;
      for (double x : u0) peak = std::max(peak, std::fabs(x));
      for (std::size_t j = 0; j < split; j++) direct = std::max(direct, std::fabs(u1[j] - u0[j]));
      for (std::size_t j = split; j < samples; j++) g2 += g[j] * g[j];
      const double delta = crust.relative_change(theta, split, samples);
      const double se = std::sqrt((st * st / 3) * g2 / (gamma - 1));  // the bound's Γ for the uniform prior
      calx::random::Stream rng(20261209, 10, static_cast<std::uint32_t>(a.count("seed")), 0);
      calx::linalg::Rectangular Xc(shots, coda), Xd(shots, split);
      std::vector<double> y(shots), src(shots);
      // The draws are taken in the order of the check (each shot's θ, then its noise); the traces are synthesised on
      // several threads, which changes nothing of the result.
      std::vector<double> noise(shots * samples);
      for (std::size_t k = 0; k < shots; k++) {
        y[k] = rng.uniform(-st, st);
        for (std::size_t j = 0; j < samples; j++) noise[k * samples + j] = se * rng.normal();
        src[k] = crust.ricker(0.12);  // the source is the same for every shot
      }
      const std::size_t workers = std::max<std::size_t>(1, std::min<std::size_t>(8, std::thread::hardware_concurrency()));
      std::vector<std::future<void>> jobs;
      for (std::size_t w0 = 0; w0 < workers; w0++)
        jobs.push_back(std::async(std::launch::async, [&, w0] {
          for (std::size_t k = w0; k < shots; k += workers) {
            const auto u = crust.trace(y[k], samples);
            for (std::size_t j = 0; j < samples; j++) {
              const double v = u[j] + noise[k * samples + j];
              if (j < split) Xd(k, j) = v;
              else Xc(k, j - split) = v;
            }
          }
        }));
      for (auto& j : jobs) j.get();
      const tl::Split sp{0, train};
      const double ridge = se * se / (st * st / 3);
      const double e_coda = tl::readout_error(Xc, y, sp, ridge), e_direct = tl::readout_error(Xd, y, sp, ridge);
      const double e_delay = tl::readout_error(tl::tapped_delay(src, 4), y, sp, ridge);
      const double bound = std::sqrt(1 / gamma);
      // The chapter's reflection coefficients at uniform density, before and after the change (θ = −220/2600).
      auto R = [](std::size_t i, double c3) {
        const auto st_ = gp::SeismicReservoir(gp::ec10_column(gp::Densities::uniform_density)).stack(c3 / 2600.0 - 1);
        return physis::continuum::interface_reflection(st_[i].impedance(), st_[i + 1].impedance());
      };
      const double r23 = R(1, 2600), r23p = R(1, 2380), r34 = R(2, 2600), r34p = R(2, 2380);
      std::vector<double> t, gg;
      for (std::size_t j = 0; j < samples; j++) t.push_back(static_cast<double>(j) * crust.step()), gg.push_back(g[j]);

      Result r;
      r.summary = "The coda carries θ: its readout errs " + text(e_coda) + " (NRMSE) where the direct window errs " + text(e_direct) + " and a delay line " + text(e_delay) +
                  "; the linear bound is " + text(bound) + ".";
      r.values = {value("causal", "causal time of the fracture zone", crust.causal_time(), "s"), value("delta", "coda's relative change at θ", delta),
                  value("direct", "direct window's largest change / peak", direct / peak), value("coda_nrmse", "readout from the coda (NRMSE)", e_coda),
                  value("direct_nrmse", "readout from the direct window", e_direct), value("delay_nrmse", "readout from a delay line on the source", e_delay),
                  value("bound", "the linear bound √(1/Γ)", bound), value("noise", "sensor noise per sample", se, "m per unit traction")};
      r.series.push_back(series("trace", "the receiver's displacement before and after the change", "time", "s", t, "u", "m per unit traction", {"θ = 0", "θ"}, {u0, u1}));
      r.series.push_back(series("jacobian", "the trace's sensitivity ∂u/∂θ: zero before the causal time", "time", "s", t, "∂u/∂θ", "m per unit traction", {"g"}, {gg}));
      Series bars;
      bars.id = "readouts", bars.title = "held-out error of θ: the coda against its baselines and the linear bound", bars.kind = "bars";
      bars.x = {0, 1, 2, 3}, bars.names = {"NRMSE"}, bars.ys = {{e_coda, e_direct, e_delay, bound}};
      bars.x_label = "coda · direct window · delay line · linear bound", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      const double tc = 2 * (600.0 / 2200 + 600.0 / 3100) - 100.0 / 2200;
      r.claims.push_back(claim("ec10.causal", "The fracture zone's change reaches the receiver at 0.8871 s", "Huang 2026, ch. 57; suite EC10", std::fabs(crust.causal_time() - 0.8871) < 5e-5,
                               "2(600/2200 + 600/3100) − 100/2200 = " + Json::number_text(tc) + " s"));
      r.claims.push_back(claim("ec10.direct", "The direct window carries no sensitivity to the deep stratum", "Huang 2026, ch. 57; suite EC10", direct / peak < 1e-12,
                               "its largest change is " + text(direct / peak) + " of the trace's peak (zero by causality)"));
      r.claims.push_back(claim("ec10.coda", "The coda changes by δ = 0.078713 for θ = −0.0846", "Huang 2026, ch. 57; suite EC10", std::fabs(delta - 0.078713) < 5e-7,
                               "the exact synthesis gives δ = " + text(delta) + " at θ = " + text(theta) + " with the densities chosen"));
      const double ratio = direct > 0 ? delta / (direct / peak) : std::numeric_limits<double>::infinity();
      r.claims.push_back(claim("ec10.amplification", "The coda amplifies the change 7.8713 × 10⁷ times over the direct window", "Huang 2026, ch. 57; suite EC10",
                               std::fabs(ratio / 7.8713e7 - 1) < 1e-4,
                               "the direct window's change is " + text(direct / peak) + " of the peak, so the ratio is " + text(ratio) +
                                   "; 0.078713 / 7.8713e7 = 1e−9, a floor placed under a zero"));
      r.claims.push_back(claim("ec10.reflection", "At the fracture zone R₂₃ goes from 0.0877 to 0.1314 and R₃₄ from −0.1875 to −0.2298", "Huang 2026, ch. 57",
                               std::fabs(r23 - 0.0877) < 5e-5 && std::fabs(r23p - 0.1314) < 5e-5 && std::fabs(r34 + 0.1875) < 5e-5 && std::fabs(r34p + 0.2298) < 5e-5,
                               "at uniform density: " + text(r23) + " → " + text(r23p) + " and " + text(r34) + " → " + text(r34p) + "; at uniform modulus each changes sign"));
      r.claims.push_back(claim("ch57.readout", "θ can be read from the coda by a linear readout where the direct signal carries nothing", "Huang 2026, ch. 57",
                               e_coda < e_direct && e_coda < e_delay,
                               "coda " + text(e_coda) + ", direct " + text(e_direct) + ", delay line " + text(e_delay) + " on " + std::to_string(shots - train) + " held-out shots"));
      oh::Workload& w = r.workload;
      w.duration = static_cast<double>(samples) * crust.step();
      w.core_energy = -1;  // the model is per unit traction: the source's energy is declared in the profile, per shot
      w.operations = 1;    // one shot per estimate
      w.samples_in = 0, w.samples_out = static_cast<double>(coda), w.bits_out = 24.0 * static_cast<double>(coda);
      w.memory_bits = 24.0 * static_cast<double>(coda);
      w.digital_operations = -1;  // a measurement of the medium's own parameter: no digital computation yields it
      w.source = "geophysical.seismic-coda, stream " + std::to_string(a.count("seed"));
      r.limits = {"vertical incidence, SH only, no attenuation, no lateral heterogeneity: the coda is the column's reverberation",
                  "the record ends at the samples given; the source is the same for every shot, so the delay line sees a constant"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- weathering --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "geophysical.weathering";
    e.family = "geophysical", e.substrate = "crushed silicate weathering in soil", e.title = "Rock dust on a field draws down carbon, and grinding it costs some back";
    e.header = "substrates/geophysical/include/physical_computing/geophysical/weathering.hpp";
    e.model = "the reaction-limited shrinking core (Levenspiel 1999, ch. 25) at a recession speed from the monograph's closure or Palandri and Kharaka's (2004) rate law for forsterite, and Bond's law of comminution (Bond 1952)";
    e.about = "A hectare is spread with ground rock; over the years given a fraction dissolves and draws down CO₂, while "
              "grinding it to the grain size emitted CO₂ at the grid's intensity. The monograph's own closures and the "
              "physical laws are swept side by side; the chapter calls this a medium, not a computer.";
    e.sources = {"Huang 2026, ch. 58; suite EC10", "Palandri and Kharaka 2004, USGS Open-File Report 2004-1068", "Bond 1952, Trans. AIME 193, 484–494"};
    e.task = "the net drawdown of one hectare";
    e.profile = e.id;
    e.params = {
        {"diameter", "grain diameter d", "μm", 20, 2, 2000, false, true, ""},
        {"years", "years", "yr", 10, 1, 50, false, false, ""},
        {"application", "application", "t/ha", 40, 5, 100, false, false, "EC10's"},
        {"yield", "CO₂ yield", "t CO₂ per t", 0.28, 0.1, 1.25, false, false, "EC10's 0.28; forsterite's stoichiometry gives 1.25"},
        {"work_index", "Bond work index", "kWh/t", 20, 10, 30, false, false, "declared in weathering.hpp for basalt"},
        {"grid", "grid intensity", "t CO₂/kWh", 0.35e-3, 0, 1e-3, false, false, "EC10's"},
        {"rate", "recession speed", "", 0, 0, 1, true, false, "0: the monograph's closure (d_c = 32 μm in ten years); 1: forsterite's laboratory rate"},
        {"temperature", "soil temperature", "K", 298.15, 278, 308, false, false, "for the laboratory rate"},
        {"ph", "soil pH", "", 6, 4, 8, false, false, "for the laboratory rate"},
    };
    e.run = [](const Args& a) {
      const auto fo = gp::forsterite();
      const double v_mono = 32e-6 / (6 * 10 * gp::seconds_per_year), v_lab = fo.recession_speed(a("temperature"), a("ph"));
      const double v = a.count("rate") == 1 ? v_lab : v_mono, years = a("years"), d = a("diameter");
      const double M = a("application"), gam = a("yield"), grid = a("grid");
      const gp::Weathering w(v, gam, M, a("work_index"), 2000.0, grid);
      const auto acc = w.account(d, years);
      // The monograph's closures, its own optima (EC10's M = 40 t/ha, γ = 0.28, grid 0.35 kg/kWh, α = 0.65).
      const double Mm = 40, gm = 0.28, gridm = 0.35e-3;  // α = 0.65 is inside the domain's closures
      auto gross_m = [&](double dd) { return Mm * gm * gp::monograph_dissolution(dd); };
      auto grind_m = [&](double dd) { return Mm * gp::monograph_grinding(dd) * gridm; };
      const auto eff = calx::optimisation::brent_maximise([&](double dd) { return 1 - grind_m(dd) / gross_m(dd); }, 12.0, 400.0, 1e-12);
      const auto net_m = calx::optimisation::brent_maximise([&](double dd) { return gross_m(dd) - grind_m(dd); }, 2.0, 100.0, 1e-12);
      // The physical laws at the speed and with the parameters chosen.
      const auto net_p = calx::optimisation::brent_maximise([&](double dd) { return w.account(dd, years).net; }, 2.0, 200.0, 1e-10);
      const double full = 2 * v * years * gp::seconds_per_year * 1e6;
      const double eta20 = w.account(20, years).net / w.account(20, years).gross, eta50 = w.account(50, years).net / w.account(50, years).gross,
                   eta100 = w.account(100, years).net / w.account(100, years).gross;
      std::vector<double> ds, net_phys, net_mono, x_phys, x_mono;
      for (int i = 0; i <= 60; i++) {
        const double dd = 2 * std::pow(1000.0, i / 60.0);
        const auto ai = w.account(dd, years);
        ds.push_back(dd), net_phys.push_back(ai.net), net_mono.push_back(gross_m(dd) - grind_m(dd)), x_phys.push_back(ai.dissolved),
            x_mono.push_back(gp::monograph_dissolution(dd));
      }

      Result r;
      r.summary = "At " + text(d) + " μm, " + text(100 * acc.dissolved) + "% dissolves in " + text(years) + " years: " + text(acc.gross) + " t CO₂/ha drawn down, " + text(acc.grinding) +
                  " emitted by grinding, " + text(acc.net) + " net; the net optimum lies at " + text(net_p.x) + " μm.";
      r.values = {value("dissolved", "fraction dissolved", acc.dissolved), value("gross", "gross drawdown", acc.gross, "t CO₂/ha"),
                  value("grinding", "grinding's emissions", acc.grinding, "t CO₂/ha"), value("net", "net drawdown", acc.net, "t CO₂/ha"),
                  value("energy", "grinding energy", acc.energy_kwh_per_t, "kWh/t"), value("optimum", "net optimum under the physical laws", net_p.x, "μm"),
                  value("full", "largest grain dissolved fully, 2vt", full, "μm"), value("lab_dc", "forsterite's laboratory d_c = 6vt₁₀", 6 * v_lab * 10 * gp::seconds_per_year * 1e6, "μm")};
      Series s1 = series("net", "net drawdown against grain size", "grain diameter", "μm", ds, "net", "t CO₂/ha", {"physical laws", "the monograph's closures"}, {net_phys, net_mono});
      s1.log_x = true;
      r.series.push_back(s1);
      Series s2 = series("dissolved", "fraction dissolved against grain size", "grain diameter", "μm", ds, "X", "", {"shrinking core", "the monograph's closure"}, {x_phys, x_mono});
      s2.log_x = true;
      r.series.push_back(s2);
      r.claims.push_back(claim("ec10.efficiency", "The net efficiency peaks at x* = 0.807518, d* = 39.628 μm", "Huang 2026, ch. 58; suite EC10",
                               std::fabs(eff.x / 39.628 - 1) < 1.5e-5, "the monograph's own closures give d* = " + text(eff.x) + " μm"));
      r.claims.push_back(claim("ec10.net", "The net drawdown peaks at d_sat = 10.682 μm with C_net = 9.7413 t/ha", "Huang 2026, ch. 58; suite EC10",
                               std::fabs(net_m.x / 10.682 - 1) < 5e-4 && std::fabs(net_m.f / 9.7413 - 1) < 5e-4,
                               "the monograph's own closures give " + text(net_m.x) + " μm and " + text(net_m.f) + " t/ha"));
      r.claims.push_back(claim("ec10.physical-optimum", "The net optimum lies at d_sat = 10.682 μm", "Huang 2026, ch. 58; suite EC10", std::fabs(net_p.x / 10.682 - 1) < 1e-2,
                               "under the shrinking core and Bond's law it lies at " + text(net_p.x) + " μm (" + text(net_p.f) + " t/ha), against 2vt = " + text(full) + " μm"));
      r.claims.push_back(claim("ec10.peak-50", "The net efficiency peaks near 50 μm (93.78%)", "Huang 2026, ch. 58; suite EC10", eta50 >= eta20 && eta50 >= eta100,
                               "under the physical laws η = " + text(eta20) + " at 20 μm, " + text(eta50) + " at 50 μm and " + text(eta100) + " at 100 μm"));
      r.claims.push_back(claim("ec10.closure-rate", "Grains dissolve with d_c = 32 μm in ten years", "Huang 2026, ch. 58; suite EC10",
                               std::fabs(6 * v_lab * 10 * gp::seconds_per_year * 1e6 / 32 - 1) < 0.1,
                               "forsterite's laboratory rate at " + text(a("temperature")) + " K and pH " + text(a("ph")) + " gives d_c = " +
                                   text(6 * v_lab * 10 * gp::seconds_per_year * 1e6) + " μm (field rates are commonly lower)"));
      oh::Workload& wl = r.workload;
      wl.duration = years * gp::seconds_per_year;
      wl.core_energy = 0;  // the rock dissolves by its own free energy
      wl.delivered_power = M * acc.energy_kwh_per_t * 3.6e6 / wl.duration;  // the mill's energy for one hectare, spread over the years
      wl.samples_in = 0, wl.samples_out = 0;
      wl.digital_operations = -1;  // a medium, not a computer: there is no digital counterpart
      wl.source = "geophysical.weathering, deterministic";
      r.limits = {"far from equilibrium, monodisperse spheres, reaction-limited, laboratory rates; Bond's law extrapolated below 75 μm",
                  "the grinding energy is booked as drive (computed); quarrying, transport, spreading and verification are not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the observer ------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "geophysical.observer";
    e.family = "geophysical", e.substrate = "unstable medium watched by point sensors", e.title = "A few sensors keep track of a medium that grows";
    e.header = "substrates/geophysical/include/physical_computing/geophysical/observer.hpp";
    e.model = "u_t = κu_xx + ru on 100 m with Dirichlet ends at 29 points; the unstable subspace's Gramian, greedy placement, a Luenberger observer of the unstable modes (Ackermann, physis) and the scalar Kalman–Bucy filter";
    e.about = "Sensors are placed one by one where they add most information about the unstable modes; an observer of those "
              "modes alone, its poles placed, follows the field from one sensor. The chapter's contraction bound is set "
              "against the optimal filter's rate with the field in two units.";
    e.sources = {"Huang 2026, ch. 61", "Nemhauser, Wolsey and Fisher 1978, Math. Programming 14, 265–294"};
    e.task = "an estimate of the field's unstable part";
    e.profile = e.id;
    e.params = {
        {"growth", "growth rate r", "1/s", 5e-3, 1.5e-3, 1.2e-2, false, true, "2.5e−3, 5e−3, 1e−2: one, two, three unstable modes"},
        {"sensors", "sensors placed", "", 2, 1, 3, true, false, "the best set is found by enumeration beside greedy"},
        {"horizon", "Gramian horizon T", "s", 300, 10, 3000, false, true, ""},
        {"pole", "placed decay rate", "1/s", 0.01, 0.002, 0.05, false, true, "poles at −p, −2p, …"},
        {"duration", "observation time", "s", 3000, 500, 6000, false, true, ""},
        {"unit", "change of the field's unit", "", 1000, 2, 1e6, false, true, "for the contraction bound"},
        {"sample", "sensor sampling interval", "s", 0.5, 0.1, 5, false, true, "the observer's step"},
    };
    e.run = [](const Args& a) {
      const gp::UnstableMedium m(100, 1, a("growth"), 29);
      const std::size_t d = m.unstable(), M = a.count("sensors");
      if (d == 0) throw std::domain_error("no unstable mode at this growth rate");
      const double T = a("horizon"), eps0 = 1e-2, dt = a("sample"), tend = a("duration"), p = a("pole");
      const auto greedy = m.greedy_placement(M, T, eps0);
      const double fg = m.information(greedy, T, eps0);
      double best = -1;
      for (std::size_t i = 0; i < 29; i++) {
        if (M == 1) best = std::max(best, m.information({i}, T, eps0));
        for (std::size_t j = i + 1; M >= 2 && j < 29; j++) {
          if (M == 2) best = std::max(best, m.information({i, j}, T, eps0));
          for (std::size_t k = j + 1; M == 3 && k < 29; k++) best = std::max(best, m.information({i, j, k}, T, eps0));
        }
      }
      std::vector<std::complex<double>> poles;
      for (std::size_t k = 1; k <= d; k++) poles.push_back({-p * static_cast<double>(k), 0});
      const std::size_t site = greedy.front();
      const auto L = m.gain(site, poles);
      std::vector<double> clean(29, 0.0), mixed(29, 0.0);
      for (std::size_t i = 0; i < 29; i++) {
        for (std::size_t k = 1; k <= d; k++) clean[i] += m.mode(k, i);
        mixed[i] = clean[i] + m.mode(d + 1, i) + m.mode(d + 2, i);
      }
      const auto rc = m.observe({site}, L, clean, tend, dt), rm = m.observe({site}, L, mixed, tend, dt);
      const double r_clean = geophysical_detail::decay_rate(rc, tend * 2 / 3, tend), r_mixed = geophysical_detail::decay_rate(rm, tend * 2 / 3, tend);
      const double slowest = -m.eigenvalue(d + 1), expected = std::min(p, slowest);
      // The chapter's contraction bound for the first unstable mode, read by a sensor at the centre.
      const std::size_t centre = 14;
      const double c1 = m.mode(1, centre), lambda = m.eigenvalue(1), q = 0.04, rr = 1;
      double printed1 = 0, printedU = 0, truth = 0, correctedU = 0;
      for (double unit : {1.0, a("unit")}) {
        const double qs = q / (unit * unit), rs = rr / (unit * unit);
        const physis::dynamics::ScalarKalmanBucy kb{lambda, c1, qs, rs};
        const double gO = m.unstable_gramian({centre}, 10.0)(0, 0) / rs;
        const double printed = std::log1p(gO / kb.steady_variance()) / 20.0 - lambda;
        (unit == 1.0 ? printed1 : printedU) = printed;
        if (unit != 1.0) correctedU = std::log1p(gO * kb.steady_variance()) / 20.0 - lambda;
        truth = kb.gamma();
      }
      std::vector<double> tt, ec, em;
      for (std::size_t k = 0; k < rc.time.size(); k++) tt.push_back(rc.time[k]), ec.push_back(rc.error[k]), em.push_back(rm.error[k]);
      std::vector<double> kk, info;
      for (std::size_t mm = 1; mm <= 6; mm++) kk.push_back(static_cast<double>(mm)), info.push_back(m.information(m.greedy_placement(mm, T, eps0), T, eps0));

      Result r;
      r.summary = "Greedy placement found " + text(fg) + " nats of " + text(best) + " possible with " + std::to_string(M) + " sensor(s); the observer's error decays at " +
                  text(r_mixed) + " /s with stable content, the slower of the placed " + text(p) + " and |λ_" + std::to_string(d + 1) + "| = " + text(slowest) + ".";
      r.values = {value("unstable", "unstable modes", static_cast<double>(d)), value("rate", "least data rate Σλ₊/ln 2", m.data_rate(), "bit/s"),
                  value("info", "information of the greedy set", fg, "nat"), value("best", "best by enumeration", best, "nat"),
                  value("r_clean", "error's decay, unstable content only", r_clean, "1/s"), value("r_mixed", "error's decay with stable content", r_mixed, "1/s"),
                  value("kb", "optimal (Kalman–Bucy) rate, first mode", truth, "1/s"), value("printed", "the chapter's bound in the larger unit", printedU, "1/s")};
      Series s1 = series("errors", "the observer's error from one sensor", "time", "s", tt, "‖u − û‖", "field unit", {"unstable content only", "with stable content"}, {ec, em});
      s1.log_y = true;
      r.series.push_back(s1);
      r.series.push_back(series("information", "information of greedy sets by their size", "sensors", "", kk, "f(S)", "nat", {"greedy"}, {info}));
      r.claims.push_back(claim("ch61.greedy", "Greedy placement reaches at least 1 − 1/e of the best set", "Huang 2026, ch. 61 (Nemhauser, Wolsey and Fisher 1978)", fg >= (1 - std::exp(-1.0)) * best,
                               "ratio " + text(fg / best) + " for " + std::to_string(M) + " sensor(s)"));
      r.claims.push_back(claim("ch61.data-rate", "No link slower than Σλ₊/ln 2 keeps the estimate bounded; the rate is the unstable eigenvalues'", "Huang 2026, ch. 61",
                               std::fabs(physis::dynamics::minimum_data_rate(m.generator()) / m.data_rate() - 1) < 1e-10,
                               "from the generator's eigenvalues and from the closed form: " + text(m.data_rate()) + " bit/s (the theorem itself is cited, not simulated)"));
      r.claims.push_back(claim("ch61.net-rate", "An observer of the unstable modes contracts the error at its placed rate", "Huang 2026, ch. 61", std::fabs(r_mixed / p - 1) < 1e-2,
                               "with stable content the error decays at " + text(r_mixed) + " /s, the slower of the placed " + text(p) + " and |λ_" + std::to_string(d + 1) + "| = " +
                                   text(slowest) + " (expected " + text(expected) + ")"));
      r.claims.push_back(claim("ch61.contraction", "κ_O ≥ (1/2T) ln(1 + γ_O/α_u) bounds the error's decay rate", "Huang 2026, ch. 61", printed1 <= truth && printedU <= truth,
                               "at T = 10 s the bound is " + text(printed1) + " /s in the field's unit and " + text(printedU) + " /s in a unit " + text(a("unit")) +
                                   " times larger, against the optimal filter's " + text(truth) + " /s; with γ_O α_u it is " + text(correctedU) + " /s, unit-free"));
      oh::Workload& w = r.workload;
      w.duration = tend;
      w.core_energy = 0;  // the medium evolves for its own purpose: nothing is spent to make it compute
      const double reads = std::round(tend / dt);
      w.samples_out = reads * static_cast<double>(M), w.bits_out = 16 * reads * static_cast<double>(M);  // every sensor read at every step
      w.memory_bits = 32.0 * static_cast<double>(d) * reads;
      w.digital_operations = -1;  // the estimate is of the medium itself: no digital computation stands in for the medium
      w.source = "geophysical.observer, deterministic";
      r.limits = {"one dimension, linear, constant coefficients, point sensors; the observer covers the unstable modes only",
                  "the observer's arithmetic runs on the controller declared in the profile; the contraction bound is tested on the first mode's scalar filter"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
