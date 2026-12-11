// The soft-matter family's experiments (substrates/soft-matter/; ADR 0218, ADR 0223).
//
//   soft_matter.liquid-crystal-cell   a planar nematic cell switched on past its Fréedericksz threshold and off again,
//                                     read between crossed polarisers; its steady state against the first integral's
//                                     quadrature, its relaxation rate and its threshold as a voltage.
//   soft_matter.active-nematic        three +1/2 defects in traps exchanged by protocols, their worldlines read as
//                                     braids by kinesis and compared by morphe; the reduced Burau numbers of EC4 and
//                                     ch. 27 from the braids read, the core-disc force and positional noise.
//   soft_matter.hydrogel              a Flory–Rehner gel as a latch: its swelling equilibria, critical point and
//                                     spinodal band, the uptake of a clamped slab against its series, and ch. 28's
//                                     claims on the band, the hysteresis law and the cooperative diffusivity.
//
// The adapter computes nothing of its own: the runs are the domain's, the braids kinesis's and morphe's, the director
// physis's, the spectral radius calx's. Every energy the headers do not compute is the profile's to declare
// (profiles/soft_matter.json).
#pragma once

#include "experiment.hpp"

#include <physical_computing/soft_matter/active_nematic.hpp>
#include <physical_computing/soft_matter/hydrogel.hpp>
#include <physical_computing/soft_matter/liquid_crystal_cell.hpp>

#include <calx/linalg/eigenvalues.hpp>
#include <calx/random/stream.hpp>
#include <kinesis/braids/trajectories.hpp>
#include <morphe/algebra/braid.hpp>
#include <physis/continuum/nematic.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace soft_matter_detail {

namespace sm = ::physical_computing::soft_matter;
namespace kb = ::kinesis::braids;
namespace ma = ::morphe::algebra;

// A number in a claim's detail, to a few figures.
inline std::string fig(double x, int digits = 4) {
  char b[64];
  std::snprintf(b, sizeof b, "%.*g", digits, x);
  return b;
}

// One exchange protocol on three +1/2 defects in traps at (−1, 0), (0, 0), (1, 0) (the check's braid_run).
struct BraidRun {
  ma::Braid braid{3};
  bool read = false;
  std::vector<std::size_t> occupants;
  kb::Samples rec;
  std::vector<sm::ActiveDefect> end;
  double time = 0;
};

inline BraidRun braid_run(const std::vector<std::pair<std::size_t, int>>& protocol, double trap, double D, std::uint64_t seed, std::uint32_t realisation,
                          double duration, double h) {
  sm::FilmParameters p;
  p.K = 1, p.drag = 1, p.v0 = 0, p.trap = trap, p.diffusion = D, p.seed = seed;
  sm::DefectFilm film(p);
  for (int i = -1; i <= 1; i++) film.add({static_cast<double>(i), 0, 0.5, 0});
  film.set_sites({{-1, 0}, {0, 0}, {1, 0}});
  film.set_realisation(realisation);
  BraidRun r;
  film.record(r.rec);
  film.hold(0.5, h, r.rec, 2);
  for (auto [site, sign] : protocol) {
    film.exchange(site, sign, duration, h, r.rec, 2);
    film.hold(0.5, h, r.rec, 2);
  }
  try {
    r.braid = kb::read(r.rec, 0).braid;
    r.read = true;
  } catch (const std::exception&) {
    r.read = false;  // worldlines too close to be read: counted as a braid not kept
  }
  r.occupants = {film.occupant(0), film.occupant(1), film.occupant(2)};
  r.end = film.defects();
  r.time = film.time();
  return r;
}

inline bool same(const BraidRun& a, const ma::Braid& b) {
  if (!a.read) return false;
  const auto e = ma::equal(a.braid, b);
  return e.has_value() && *e;
}

inline std::string word(const BraidRun& r) {
  if (!r.read) return "unread";
  std::string w;
  const std::size_t shown = std::min<std::size_t>(r.braid.word.size(), 12);
  for (std::size_t k = 0; k < shown; k++) {
    const int l = r.braid.word[k];
    w += (w.empty() ? "" : " ") + std::string(l > 0 ? "σ" : "σ⁻") + std::to_string(std::abs(l));
  }
  if (r.braid.word.size() > shown) w += " … (" + std::to_string(r.braid.word.size()) + " letters)";
  return w.empty() ? "1" : w;
}

// The spectral radius of a real 2 × 2 reduced Burau matrix (at t = −1 every entry is real), by calx.
inline double radius_at_minus_one(const ma::Braid& b) {
  const auto m = sm::reduced_burau(b, std::complex<double>(-1.0, 0.0));
  calx::linalg::Matrix M(m.size());
  for (std::size_t i = 0; i < m.size(); i++)
    for (std::size_t j = 0; j < m.size(); j++) M(i, j) = m[i][j].real();
  return calx::linalg::spectral_radius(M);
}

}  // namespace soft_matter_detail

inline void add_soft_matter(Catalogue& c) {
  namespace sm = ::physical_computing::soft_matter;
  namespace kb = ::kinesis::braids;
  namespace ma = ::morphe::algebra;
  namespace pcn = ::physis::continuum;
  using soft_matter_detail::fig;
  const double pi = std::numbers::pi;

  // ---- the liquid-crystal cell ---------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "soft_matter.liquid-crystal-cell";
    e.family = "soft_matter", e.substrate = "planar nematic cell between crossed polarisers", e.title = "A liquid-crystal cell switched past its threshold";
    e.header = "substrates/soft-matter/include/physical_computing/soft_matter/liquid_crystal_cell.hpp";
    e.model = "the Fréedericksz cell in one elastic constant without backflow (physis continuum/nematic.hpp; de Gennes and Prost 1993), read by Jones calculus (Yeh and Gu)";
    e.about = "A planar nematic layer of a 5CB-like material is switched on at a voltage above or below its Fréedericksz threshold and then off, "
              "and its transmission between crossed polarisers is read. Its steady retardation is held to the torque balance's first integral, "
              "its relaxation to the rate 2/τ_off, and its threshold shown to be a voltage that does not depend on the thickness.";
    e.sources = {"de Gennes and Prost 1993, The Physics of Liquid Crystals, ch. 3", "Yeh and Gu, Optics of Liquid Crystal Displays",
                 "the family plan, substrates/soft-matter/README.md §2.1"};
    e.task = "an analogue light valve: a voltage carried to a transmission";
    e.profile = "soft_matter.liquid-crystal-cell";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"ratio", "voltage V/V_c", "", 2.0, 0.5, 5.0, false, false, "the drive over the Fréedericksz threshold; at or below 1 a tilt decays"},
        {"thickness", "cell thickness d", "m", 5e-6, 2e-6, 20e-6, false, true, "τ_off grows as d²; the threshold voltage does not change"},
        {"wavelength", "wavelength λ", "m", 633e-9, 400e-9, 1600e-9, false, true, "the light read"},
        {"points", "interior grid points", "", 99, 19, 199, true, false, "the director's grid across the cell; the check's standard case is 99"},
        {"on", "time switched on", "τ_on", 20, 2, 40, false, false, "in units of τ_on above threshold (the check settles in 20), of τ_off below it; at most 50 τ_off"},
        {"off", "time switched off", "τ_off", 4, 4, 10, false, false, "in units of τ_off; the off rate is read from 3 to 4 τ_off"},
        {"bits", "resolution of the converters", "bits", 8, 2, 12, true, false, "the voltage written and the transmission read; the baseline is int8"},
        {"light", "light on the pixel", "W", 1e-6, 1e-9, 1e-2, false, true, "declared: the light the valve modulates, booked at the drive"},
    };
    e.run = [pi](const Args& a) {
      const sm::NematicMaterial mat;
      const double d = a("thickness"), lambda = a("wavelength"), ratio = a("ratio");
      const std::size_t n = a.count("points");
      sm::LiquidCrystalCell cell(mat, d, lambda, n);
      const double Vc = cell.threshold_voltage(), V = ratio * Vc, toff = cell.off_time();
      const bool above = ratio > 1;
      const double ton = above ? cell.on_time(V) : toff;
      const double t_on = std::min(a("on") * (above ? ton : toff), 50 * toff), t_off = a("off") * toff;
      const bool settled = !above || t_on >= 20 * ton;
      // the check's seed: a sinusoidal tilt of 0.1, the first mode of the grid
      const double seed_tilt = 0.1;
      {
        auto& th = cell.tilt();
        for (std::size_t i = 0; i < th.size(); i++) th[i] = seed_tilt * std::sin(pi * (i + 1.0) / (th.size() + 1.0));
      }
      auto max_tilt = [&] {
        double m = 0;
        for (double x : cell.tilt()) m = std::max(m, std::fabs(x));
        return m;
      };
      const double d0 = cell.planar_retardation();
      const std::size_t chunks = 160;
      std::vector<double> t, T, rel, tilt_on, deficit_off;
      std::vector<double> field;
      std::size_t rows = 0;
      double time = 0;
      auto sample = [&](bool keep_row) {
        t.push_back(time), T.push_back(cell.transmission()), rel.push_back(cell.retardation() / d0);
        if (keep_row) {
          for (double x : cell.tilt()) field.push_back(x);
          rows++;
        }
      };
      sample(true);
      tilt_on.push_back(max_tilt());
      for (std::size_t k = 0; k < chunks; k++) {
        cell.apply(V, t_on / chunks), time += t_on / chunks;
        sample(k % 4 == 3);
        tilt_on.push_back(max_tilt());
      }
      const double delta_on = cell.retardation(), T_on = cell.transmission();
      deficit_off.push_back(d0 - cell.retardation());
      for (std::size_t k = 0; k < chunks; k++) {
        cell.apply(0, t_off / chunks), time += t_off / chunks;
        sample(k % 4 == 3);
        deficit_off.push_back(d0 - cell.retardation());
      }
      // the off rate over a fixed window, 3 to 4 τ_off after switching off, where the tilt is small but above rounding
      const std::size_t k3 = static_cast<std::size_t>(std::lround(3.0 * chunks / a("off"))), k4 = static_cast<std::size_t>(std::lround(4.0 * chunks / a("off")));
      const double tk3 = t_off * k3 / chunks, tk4 = t_off * k4 / chunks;
      const bool readable = above && deficit_off[k4] > 1e-9 * d0 && deficit_off[k3] > deficit_off[k4];
      const double rate = readable ? std::log(deficit_off[k3] / deficit_off[k4]) / (tk4 - tk3) : -1;
      // below the threshold: the tilt's decay over the second half of the hold, against (1 − (V/V_c)²)/τ_off
      const double lin = (1 - ratio * ratio) / toff;
      const double th_half = tilt_on[chunks / 2], th_end = tilt_on[chunks];
      const double decay = (!above && th_end > 0) ? std::log(th_half / th_end) / (t_on / 2) : -1;
      const bool linear_regime = !above && th_half * th_half < 1e-2 * (1 - ratio * ratio);
      const double steady = cell.steady_retardation(V);
      const double steady_error = std::fabs(delta_on / steady - 1);
      // the check's 5e−4 at 99 points and up to 3 V_c, scaled as the square of the grid and of the boundary layers' thinning with V/V_c
      const double tolerance = 5e-4 * std::pow(100.0 / (n + 1.0), 2) * std::max(1.0, std::pow(ratio / 3, 2));

      // the threshold as a voltage: cells of d and 2d (49 points) at 0.97 and 1.05 V_c for 80 τ_off (the check's case)
      bool threshold_ok = true;
      std::string threshold_detail;
      for (double dd : {d, 2 * d}) {
        for (double r : {0.97, 1.05}) {
          sm::LiquidCrystalCell c2(mat, dd, lambda, 49);
          auto& th = c2.tilt();
          for (std::size_t i = 0; i < th.size(); i++) th[i] = 1e-2 * std::sin(pi * (i + 1.0) / (th.size() + 1.0));
          c2.apply(r * c2.threshold_voltage(), 80 * c2.off_time());
          const bool tilted = c2.planar_retardation() - c2.retardation() > 1e-3 * c2.planar_retardation();
          threshold_ok = threshold_ok && (tilted == (r > 1));
          threshold_detail += (threshold_detail.empty() ? "" : "; ") + fig(dd * 1e6, 3) + " μm at " + fig(r, 3) + " V_c: " + (tilted ? "tilted" : "planar");
        }
      }

      // the steady transmission against the voltage (the quadrature)
      std::vector<double> vr, Ts;
      for (int k = 0; k <= 120; k++) {
        const double r = 0.5 + 4.5 * k / 120.0;
        const double dl = cell.steady_retardation(r * Vc);
        vr.push_back(r), Ts.push_back(std::sin(dl / 2) * std::sin(dl / 2));
      }

      Result res;
      res.summary = above ? "Switched on at " + fig(ratio, 3) + " V_c the director tilts and the transmission moves from " + fig(T.front(), 3) + " to " + fig(T_on, 3) +
                                "; switched off it relaxes back to the planar state."
                          : "Below the Fréedericksz threshold the tilt decays: the voltage holds nothing, and switched off the transmission ends at " + fig(T.back(), 3) + ".";
      res.values = {value("vc", "threshold voltage V_c", Vc, "V", "π√(K/ε_a), physis"), value("ton", "switch-on time τ_on", above ? ton : -1, "s", above ? "" : "none below threshold"),
                    value("toff", "switch-off time τ_off", toff, "s", "γ₁d²/(Kπ²)"), value("delta0", "planar retardation δ₀", d0, "rad"),
                    value("delta", "retardation at the end of the on phase", delta_on, "rad"), value("steady", "steady retardation (first integral)", steady, "rad"),
                    value("T", "transmission at the end of the on phase", T_on, ""),
                    value("rate", above ? "off rate × τ_off / 2" : "decay rate × τ_off / (1 − (V/V_c)²)", above ? (rate > 0 ? rate * toff / 2 : -1) : (decay > 0 ? decay / lin : -1), "",
                          "1 is the linear mode's rate")};
      res.series.push_back(series("switching", "switched on, then off: the transmission and the retardation over δ₀", "time", "s", t, "", "", {"transmission", "δ/δ₀"}, {T, rel}));
      res.series.push_back(series("steady", "steady transmission against the voltage (the first integral's quadrature)", "V/V_c", "", vr, "transmission", "", {"T"}, {Ts}));
      Field f;
      f.id = "tilt", f.title = "the director's tilt across the cell (columns) over time (rows), on then off", f.unit = "rad";
      f.rows = rows, f.cols = n, f.values = field;
      f.note = "rows sampled every fourth of 160 steps of each phase";
      res.fields.push_back(f);

      if (!above) {
        if (linear_regime && decay > 0)
          res.claims.push_back(claim("lc.planar", "Below the Fréedericksz threshold the planar state is stable: a tilt decays at (1 − (V/V_c)²)/τ_off", "de Gennes and Prost 1993, §3.2",
                                     std::fabs(decay / lin - 1) < 2e-2,
                                     "the largest tilt decays at " + fig(decay, 5) + " /s over the hold's second half against " + fig(lin, 5) + " /s; from " + fig(seed_tilt, 2) + " to " +
                                         fig(th_end, 3) + " rad"));
        else
          res.claims.push_back(undecided("lc.planar", "Below the Fréedericksz threshold the planar state is stable: a tilt decays at (1 − (V/V_c)²)/τ_off", "de Gennes and Prost 1993, §3.2",
                                         "too near the threshold for the linear rate: the tilt " + fig(th_half, 3) + " rad is not small against √(1 − (V/V_c)²) = " +
                                             fig(std::sqrt(std::max(0.0, 1 - ratio * ratio)), 3)));
      } else if (settled) {
        res.claims.push_back(claim("lc.steady", "Above threshold the steady tilt is the torque balance's first integral", "de Gennes and Prost 1993, §3.2",
                                   steady_error < tolerance,
                                   "simulated " + fig(delta_on, 8) + " rad against the quadrature's " + fig(steady, 8) + " (relative " + fig(steady_error, 3) +
                                       "; the tolerance at " + std::to_string(n) + " points and " + fig(ratio, 3) + " V_c, the check's 5e−4 scaled as (100/(n+1))² and (V/3V_c)², is " +
                                       fig(tolerance, 2) + ")"));
      } else {
        res.claims.push_back(undecided("lc.steady", "Above threshold the steady tilt is the torque balance's first integral", "de Gennes and Prost 1993, §3.2",
                                       "the cell was switched on for " + fig(t_on / ton, 3) + " τ_on (at most 50 τ_off); the check settles it in 20"));
      }
      if (rate > 0)
        res.claims.push_back(claim("lc.off", "Switched off, the optical signal relaxes at 2/τ_off with τ_off = γ₁d²/(Kπ²)", "de Gennes and Prost 1993, §5.2; the family plan",
                                   std::fabs(rate * toff / 2 - 1) < 1e-2,
                                   "the retardation's deficit decays at " + fig(rate, 5) + " /s from 3 to 4 τ_off after switching off, against 2/τ_off = " + fig(2 / toff, 5) + " /s"));
      else
        res.claims.push_back(undecided("lc.off", "Switched off, the optical signal relaxes at 2/τ_off with τ_off = γ₁d²/(Kπ²)", "de Gennes and Prost 1993, §5.2; the family plan",
                                       above ? "the tilt left 3 τ_off after switching off is too small to read a rate from" : "below the threshold the cell was never switched"));
      res.claims.push_back(claim("lc.threshold", "The Fréedericksz threshold is a voltage, independent of the thickness", "de Gennes and Prost 1993, §3.2", threshold_ok, threshold_detail));

      oh::Workload& w = res.workload;
      w.duration = t_on + t_off;
      w.core_energy = -1;  // the cell's electrical energy is not computed by the header (LiquidCrystalCell exposes none): the profile declares it
      w.operations = 1;    // one write: the cell switched on and off once
      const double bits = a("bits");
      w.samples_in = 1, w.samples_out = 1, w.bits_in = bits, w.bits_out = bits;
      w.delivered_power = a("light");  // the light the valve modulates over the run
      w.memory_bits = 2 * bits;        // the value fetched and the reading stored
      // a digital machine doing the same: one multiply of the light's value by a weight of `bits` bits
      w.digital_operations = 1;
      w.digital_memory_bits = 2 * bits;
      w.source = "soft_matter.liquid-crystal-cell, deterministic";
      res.limits = {"one elastic constant, a uniform field, no backflow, no ions, strong anchoring, normal incidence (the header's limits)",
                    "the material is declared of the order of 5CB, from memory, to be checked",
                    "the electrical energy of switching is not computed: liquid_crystal_cell.hpp exposes no energy, so the profile declares it",
                    "a real cell is driven by alternating voltage to avoid ionic drift; the driver's draw is the profile's declared control power"};
      return res;
    };
    c.add(std::move(e));
  }

  // ---- active nematic defects as braid strands ------------------------------------------------------------------
  {
    Experiment e;
    e.id = "soft_matter.active-nematic";
    e.family = "soft_matter", e.substrate = "active nematic film with defects held and exchanged by traps", e.title = "Defects of an active nematic braided by traps";
    e.header = "substrates/soft-matter/include/physical_computing/soft_matter/active_nematic.hpp";
    e.model = "overdamped ±1/2 point defects with physis's Coulomb-like elastic forces, harmonic traps and positional noise, their worldlines read by kinesis braids and compared by morphe";
    e.about = "Three +1/2 defects sit in traps; the traps exchange neighbours by half-turns, and the worldlines are read back as braid words. The run realises the braid "
              "relation by trajectories, reads the alternating protocol σ1σ2⁻¹ whose reduced Burau matrix at t = −1 gives the stretch ch. 27 claims, and tests EC4's "
              "numbers on the braids read rather than on matrices alone.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 27 and suite EC4", "Simha and Ramaswamy 2002, Phys. Rev. Lett. 89, 058101",
                 "Sanchez et al. 2012, Nature 491, 431"};
    e.task = "a braid word written by trap protocols and read back from the worldlines";
    e.profile = "soft_matter.active-nematic";
    e.baseline = "digital.int8-45nm";
    e.rule = "success";
    e.params = {
        {"trap", "trap stiffness k", "ζ/τ", 200, 5, 1000, false, true, "per unit drag; the check uses 200 for clean runs and 20 for noisy ones"},
        {"diffusion", "positional noise D", "ℓ²/τ", 0.0, 0.0, 2.0, false, false, "the rms spread in a trap is √(D/k)"},
        {"realisations", "noisy repeats", "", 10, 1, 40, true, false, "repeats of the protocol (12)(23)(12) with independent noise"},
        {"cycles", "cycles of σ1σ2⁻¹", "", 1, 1, 6, true, false, "the alternating protocol's length; ch. 27 counts six"},
        {"exchange", "time per exchange", "τ", 2.0, 0.5, 10.0, false, false, "a half-turn of two traps about their midpoint"},
        {"step", "time step", "τ", 0.005, 0.001, 0.02, false, true, "Runge–Kutta step of the drift"},
        {"phase", "Burau parameter arg t", "rad", pi / 3, 0.05, pi, false, false, "t = e^{i·phase}; EC4 uses π/3"},
        {"tau", "time unit τ = ζℓ²/K", "s", 10, 0.1, 1000, false, true, "declared: turns the model's time into seconds"},
        {"seed", "seed", "", 2701, 0, 100000, true, false, "the noise's keyed stream"},
    };
    e.run = [pi](const Args& a) {
      using soft_matter_detail::braid_run;
      using soft_matter_detail::same;
      using soft_matter_detail::word;
      const double trap = a("trap"), D = a("diffusion"), T_ex = a("exchange"), h = a("step"), phase = a("phase");
      const std::uint64_t seed = a.count("seed");
      const std::size_t cycles = a.count("cycles"), reps = a.count("realisations");
      const ma::Braid s121(3, {1, 2, 1}), s212(3, {2, 1, 2});
      const auto A = braid_run({{0, 1}, {1, 1}, {0, 1}}, trap, D, seed, 0, T_ex, h);
      const auto B = braid_run({{1, 1}, {0, 1}, {1, 1}}, trap, D, seed, 1, T_ex, h);
      const auto C = braid_run({{0, 1}, {1, 1}}, trap, D, seed, 2, T_ex, h);
      const auto Dr = braid_run({{1, 1}, {0, 1}}, trap, D, seed, 3, T_ex, h);
      std::vector<std::pair<std::size_t, int>> alternating;
      std::vector<int> alt_word;
      for (std::size_t k = 0; k < cycles; k++) alternating.push_back({0, 1}), alternating.push_back({1, -1}), alt_word.push_back(1), alt_word.push_back(-2);
      const auto P = braid_run(alternating, trap, D, seed, 4, T_ex, h);
      const ma::Braid alt(3, alt_word);
      std::size_t kept = 0;
      for (std::uint32_t r = 0; r < reps; r++)
        if (same(braid_run({{0, 1}, {1, 1}, {0, 1}}, trap, D, seed, 100 + r, T_ex, h), s121)) kept++;

      const bool relation = same(A, s121) && same(B, s212) && A.occupants == B.occupants;
      // EC4's commutator from the braids read: (12)(23) and (23)(12) at t = e^{iπ/3}, and at the run's t
      const std::complex<double> t3 = std::polar(1.0, pi / 3), tr = std::polar(1.0, phase);
      const bool cd_read = C.read && Dr.read;
      const double comm = cd_read ? sm::frobenius_distance(sm::reduced_burau(C.braid, t3), sm::reduced_burau(Dr.braid, t3)) : -1;
      const double comm_t = cd_read ? sm::frobenius_distance(sm::reduced_burau(C.braid, tr), sm::reduced_burau(Dr.braid, tr)) : -1;
      const double phi = (1 + std::sqrt(5.0)) / 2;
      const bool alt_read = same(P, alt);
      const double rho = P.read ? soft_matter_detail::radius_at_minus_one(P.braid) : -1;
      const double stretch_claimed = std::pow(phi, 2.0 * static_cast<double>(cycles));
      // the core-disc force: a −1/2 against a +1/2 (α = 1.3, S = 0.8, R = 0.7, θ₀ = 0.3, the check's case)
      const auto fm = sm::core_force({{0, 0, -0.5}}, 0, 1.3, 0.8, 0.7, 256, 0.3);
      const double minus_force = std::hypot(fm[0], fm[1]) / (1.3 * pi * 0.8 * 0.7);
      const double v05 = sm::self_propulsion_speed(1, 1, 1, 0.5), v1 = sm::self_propulsion_speed(1, 1, 1, 1), v2 = sm::self_propulsion_speed(1, 1, 1, 2);

      Result res;
      res.summary = relation ? "The traps' protocols (12)(23)(12) and (23)(12)(23) were read as one braid: the braid relation realised by trajectories."
                             : "The worldlines did not read as the braid relation: the noise or the traps let the defects leave their protocol.";
      res.values = {value("kept", "noisy repeats keeping σ1σ2σ1", reps ? static_cast<double>(kept) / static_cast<double>(reps) : -1, "", "of " + std::to_string(reps)),
                    value("spread", "rms spread in a trap", std::sqrt(D / trap), "ℓ", "√(D/k), against the half-spacing 0.5"),
                    value("comm", "‖ρ(C) − ρ(D)‖_F at e^{iπ/3}", comm, "", "C = (12)(23), D = (23)(12), as read"),
                    value("comm_t", "‖ρ(C) − ρ(D)‖_F at the run's t", comm_t, ""),
                    value("rho", "spectral radius of the alternating braid at t = −1", rho, "", std::to_string(cycles) + " cycles"),
                    value("entropy", "entropy per cycle ln ρ / cycles", rho > 0 ? std::log(rho) / static_cast<double>(cycles) : -1, ""),
                    value("minus", "core-disc force on a −1/2 over απSR", minus_force, ""),
                    value("duration", "protocol (12)(23)(12)", A.time * a("tau"), "s")};
      // the worldlines of protocol A
      std::vector<double> tt, x0, x1, x2, y0, y1, y2;
      for (std::size_t k = 0; k < A.rec.times.size(); k++) {
        tt.push_back(A.rec.times[k]);
        x0.push_back(A.rec.at[k][0].x), x1.push_back(A.rec.at[k][1].x), x2.push_back(A.rec.at[k][2].x);
        y0.push_back(A.rec.at[k][0].y), y1.push_back(A.rec.at[k][1].y), y2.push_back(A.rec.at[k][2].y);
      }
      res.series.push_back(series("x", "worldlines of (12)(23)(12): x of each defect", "time", "τ", tt, "x", "ℓ", {"defect 1", "defect 2", "defect 3"}, {x0, x1, x2}));
      res.series.push_back(series("y", "worldlines of (12)(23)(12): y of each defect", "time", "τ", tt, "y", "ℓ", {"defect 1", "defect 2", "defect 3"}, {y0, y1, y2}));
      Series bars;
      bars.id = "dilatation", bars.title = "spectral radius of each braid read, reduced Burau at t = −1", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"ρ"};
      bars.ys = {{A.read ? soft_matter_detail::radius_at_minus_one(A.braid) : -1, C.read ? soft_matter_detail::radius_at_minus_one(C.braid) : -1, rho}};
      bars.x_label = "(12)(23)(12) · (12)(23) · (σ1σ2⁻¹)^cycles", bars.y_label = "ρ";
      res.series.push_back(bars);
      // the director of the defects where protocol A left them (physis)
      {
        std::vector<pcn::Defect> pd;
        for (const auto& d : A.end) pd.push_back({d.x, d.y, d.q});
        Field f;
        f.id = "director", f.title = "the director's angle modulo π where (12)(23)(12) left the defects", f.unit = "rad";
        f.rows = 49, f.cols = 81;
        for (std::size_t i = 0; i < f.rows; i++)
          for (std::size_t j = 0; j < f.cols; j++) {
            const double x = -2 + 4.0 * j / (f.cols - 1), y = -1.2 + 2.4 * i / (f.rows - 1);
            const double th = pcn::defect_field(pd, x, y, 0);
            f.values.push_back(th - pi * std::floor(th / pi));
          }
        f.note = "the one-constant director θ = Σ q_k atan2(y − y_k, x − x_k) (physis); x from −2 to 2, y from −1.2 to 1.2, in trap spacings";
        res.fields.push_back(f);
      }

      res.claims.push_back(claim("ec4.relation", "Exchanges realise the braid relation σ1σ2σ1 = σ2σ1σ2", "Huang 2026, ch. 27; suite EC4", relation,
                                 "(12)(23)(12) read " + word(A) + "; (23)(12)(23) read " + word(B) + (A.occupants == B.occupants ? "; same final sites" : "; different final sites")));
      if (cd_read)
        res.claims.push_back(claim("ec4.commutator", "‖[ρ(σ1), ρ(σ2)]‖_F = 2√2 at t = e^{iπ/3}", "Huang 2026, suite EC4", std::fabs(comm - 2 * std::sqrt(2.0)) < 1e-9,
                                   "from the braids read, (12)(23) as " + word(C) + " and (23)(12) as " + word(Dr) + ": " + fig(comm, 12) + " against 2√2 = " + fig(2 * std::sqrt(2.0), 12)));
      else
        res.claims.push_back(undecided("ec4.commutator", "‖[ρ(σ1), ρ(σ2)]‖_F = 2√2 at t = e^{iπ/3}", "Huang 2026, suite EC4", "a worldline set could not be read as a braid"));
      if (P.read)
        res.claims.push_back(claim("ch27.stretch", "Each cycle of σ1σ2⁻¹ stretches by φ² (six cycles by φ¹² ≈ 322)", "Huang 2026, ch. 27, its pseudo-Anosov lemma",
                                   alt_read && std::fabs(rho / stretch_claimed - 1) < 1e-9,
                                   "the protocol read " + word(P) + "; ρ at t = −1 is " + fig(rho, 10) + " against φ^" + std::to_string(2 * cycles) + " = " + fig(stretch_claimed, 10)));
      else
        res.claims.push_back(undecided("ch27.stretch", "Each cycle of σ1σ2⁻¹ stretches by φ² (six cycles by φ¹² ≈ 322)", "Huang 2026, ch. 27", "the alternating protocol could not be read"));
      res.claims.push_back(claim("ec4.speed", "A +1/2 defect self-propels at v_d = 0.42 ζ/γ, fixed by the material", "Huang 2026, suite EC4; ch. 27's c_d",
                                 std::fabs(v05 - v2) < 1e-12 * v1,
                                 "the core-disc balance gives v = αS/(γ_s R): " + fig(v05, 3) + ", " + fig(v1, 3) + ", " + fig(v2, 3) +
                                     " at R = 0.5, 1, 2 (α = S = γ_s = 1), so the speed turns on the radius over which the force is taken, not on ζ/γ alone"));
      res.claims.push_back(claim("ch27.minus", "A −1/2 defect feels no active force", "Huang 2026, ch. 27", minus_force < 1e-12,
                                 "core-disc force over απSR: " + fig(minus_force, 3)));

      oh::Workload& w = res.workload;
      w.duration = A.time * a("tau");
      w.core_energy = -1;  // the motors' ATP turnover is not computed by the point-defect model
      w.operations = 3;    // three exchanges
      w.samples_in = 3, w.bits_in = 6;  // three letters, each a site and a sign
      w.samples_out = 6.0 * static_cast<double>(A.rec.times.size());  // two coordinates of three defects in each frame read
      w.bits_out = 8 * w.samples_out;
      w.memory_bits = w.bits_out;  // the frames stored for the braid's reading
      if (reps > 0 && kept > 0) w.success = static_cast<double>(kept) / static_cast<double>(reps);
      // a digital machine writing the same braid word: one operation for each of its three letters
      w.digital_operations = 3;
      w.digital_memory_bits = 6;
      w.source = "soft_matter.active-nematic, seed " + std::to_string(seed);
      res.limits = {"point defects with fixed headings; no Q-tensor, flow, or pair nucleation (the header's limits)",
                    "units are the model's (K = ζ = 1, the trap spacing ℓ); the time unit τ is declared",
                    "the traps are harmonic and their source is not modelled; the braid's reading by kinesis is a digital program whose energy is not booked"};
      if (reps > 0 && kept == 0) res.limits.push_back("no noisy repeat kept the braid: the run gives no probability of success, so no repetitions are booked");
      return res;
    };
    c.add(std::move(e));
  }

  // ---- the hydrogel latch ---------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "soft_matter.hydrogel";
    e.family = "soft_matter", e.substrate = "Flory–Rehner hydrogel slab as a volume-transition latch", e.title = "A hydrogel latch and its poroelastic time";
    e.header = "substrates/soft-matter/include/physical_computing/soft_matter/hydrogel.hpp";
    e.model = "the Flory–Rehner chemical potential in Peppas and Merrill's form with ideal counterions (ch. 28's eq. ch28_dimless_mu), and cooperative diffusion of a clamped slab (Tanaka and Fillmore 1979) by Crank–Nicolson";
    e.about = "A gel's swelling equilibria in a bath, its critical point and its spinodal band say whether it can hold one of two states, a latch. "
              "Its uptake as a clamped slab sets how fast the latch switches, held to Crank's series; ch. 28's claims on the band's width, the hysteresis "
              "law, its time table and the vanishing of the cooperative diffusivity are tested on the run's gel.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 28", "Tanaka and Fillmore 1979, J. Chem. Phys. 70, 1214",
                 "Crank, The Mathematics of Diffusion"};
    e.task = "a one-bit latch switched by the bath's chemical potential";
    e.profile = "soft_matter.hydrogel";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"chi", "Flory–Huggins χ", "", 0.9, 0.3, 2.0, false, false, "ch. 28's example uses 0.9"},
        {"phi0", "polymer fraction at cross-linking φ₀", "", 0.08, 0.01, 0.3, false, false, ""},
        {"nu0", "cross-link density ν₀ = N v_s", "", 0.002, 1e-4, 0.02, false, true, ""},
        {"f", "counterions per monomer f", "", 0.006, 0.0, 0.05, false, false, "the effective multiplicity at low salt"},
        {"mu", "bath chemical potential μ̃_ext", "kT", 0.0, -0.05, 0.05, false, false, "the latch's input"},
        {"thickness", "slab thickness L", "m", 100e-6, 1e-6, 1e-2, false, true, "τ = L²/(π²D)"},
        {"diffusivity", "cooperative diffusivity D", "m²/s", 2.5e-11, 1e-12, 1e-9, false, true, "ch. 28's PNIPAM value is 2.5e−11"},
        {"cells", "interior grid points", "", 199, 49, 399, true, false, "Crank–Nicolson with D Δt/h² = 1, as in the check"},
    };
    e.run = [pi](const Args& a) {
      sm::FloryRehnerGel gel;
      gel.chi = a("chi"), gel.phi0 = a("phi0"), gel.nu0 = a("nu0"), gel.f = a("f");
      const double mu_ext = a("mu"), L = a("thickness"), D = a("diffusivity");
      const std::size_t n = a.count("cells");
      const auto eq = gel.equilibria(mu_ext);
      std::vector<double> stable;
      for (double p : eq)
        if (gel.stable(p)) stable.push_back(p);
      const bool bistable = stable.size() >= 2;
      const auto crit = gel.critical();
      const auto band = gel.spinodal_band();
      const double hysteresis = gel.hysteresis_width();

      // the uptake of the clamped slab against Crank's series
      const double tau = sm::slab_time(L, D), hgrid = L / (n + 1.0);
      std::vector<double> times;
      for (int k = 1; k <= 80; k++) times.push_back(4 * tau * k / 80.0);
      const auto M = sm::slab_uptake(L, D, n, hgrid * hgrid / D, times);
      std::vector<double> series_M;
      double worst = 0;
      for (std::size_t k = 0; k < times.size(); k++) {
        series_M.push_back(sm::slab_uptake_series(times[k], L, D));
        worst = std::max(worst, std::fabs(M[k] - series_M[k]));
      }
      double t95 = times.back();
      for (std::size_t k = 0; k < times.size(); k++)
        if (M[k] >= 0.95) {
          const double t0 = k ? times[k - 1] : 0, m0 = k ? M[k - 1] : 0;
          t95 = t0 + (times[k] - t0) * (0.95 - m0) / (M[k] - m0);
          break;
        }

      // the free sphere at the swollen state
      double slowdown = -1, x1 = -1;
      if (!stable.empty()) {
        const double K = gel.bulk_modulus(stable.front()), G = gel.shear_modulus(stable.front());
        if (K > 0) x1 = sm::free_sphere_root(G / (K + 4 * G / 3)), slowdown = pi * pi / (x1 * x1);
      }

      // the chemical potential against φ
      std::vector<double> phis, mus, bath;
      for (int k = 0; k <= 300; k++) {
        const double p = 1e-4 * std::pow(0.6 / 1e-4, k / 300.0);
        phis.push_back(p), mus.push_back(gel.mu(p)), bath.push_back(mu_ext);
      }

      Result res;
      res.summary = bistable ? "The gel has two stable states in this bath, swollen at φ = " + fig(stable.front(), 4) + " and collapsed at φ = " + fig(stable.back(), 4) +
                                   ": a latch, switching in about " + fig(t95, 3) + " s as a slab."
                             : (stable.empty() ? "The gel has no stable state in this bath." : "The gel has one stable state in this bath (φ = " + fig(stable.front(), 4) + "): no latch.");
      res.values = {value("swollen", "swollen equilibrium φ", stable.empty() ? -1 : stable.front(), ""),
                    value("collapsed", "collapsed equilibrium φ", bistable ? stable.back() : -1, ""),
                    value("phic", "critical φ_c", crit ? crit->phi : -1, "", crit ? "" : "none: the gel swells continuously"),
                    value("chic", "critical χ_c", crit ? crit->chi : -1, ""),
                    value("hysteresis", "hysteresis width in μ̃", hysteresis, "kT", "0 outside the spinodal band"),
                    value("tau", "slab time L²/(π²D)", tau, "s"), value("t95", "time to 95% uptake", t95, "s"),
                    value("slowdown", "free sphere's slowing at the swollen state", slowdown, "", "π²/x₁² against a²/(π²D)")};
      res.series.push_back(series("mu", "the solvent's chemical potential in the gel, and the bath", "φ", "", phis, "μ̃", "kT", {"μ̃(φ)", "bath"}, {mus, bath}));
      res.series.back().log_x = true;
      std::vector<double> tt;
      for (double x : times) tt.push_back(x);
      res.series.push_back(series("uptake", "a clamped slab's uptake: Crank–Nicolson against the series", "time", "s", tt, "M(t)/M(∞)", "", {"simulated", "series"}, {M, series_M}));
      Series bars;
      bars.id = "states", bars.title = "the equilibria in the bath, their slopes ∂μ̃/∂φ (negative is stable)", bars.kind = "bars";
      for (std::size_t k = 0; k < eq.size(); k++) bars.x.push_back(eq[k]);
      bars.names = {"∂μ̃/∂φ"};
      std::vector<double> slopes;
      for (double p : eq) slopes.push_back(gel.dmu(p));
      bars.ys = {slopes};
      bars.x_label = "φ", bars.y_label = "∂μ̃/∂φ";
      if (!eq.empty()) res.series.push_back(bars);

      // ch. 28's example
      {
        sm::FloryRehnerGel ex;
        const auto r = ex.equilibria(0);
        const double quoted[3] = {0.0134, 0.2616, 0.4325};
        double err = r.size() == 3 ? 0 : 1;
        for (std::size_t i = 0; i < r.size() && i < 3; i++) err = std::max(err, std::fabs(r[i] - quoted[i]));
        std::string got;
        for (double p : r) got += (got.empty() ? "" : ", ") + fig(p, 6);
        res.claims.push_back(claim("ch28.example", "The example gel (φ₀ = 0.08, ν₀ = 0.002, f = 0.006, χ = 0.9) has equilibria 0.0134, 0.2616, 0.4325", "Huang 2026, ch. 28",
                                   err < 5e-5, "computed " + got));
      }
      if (crit) {
        sm::FloryRehnerGel at = gel;
        at.chi = crit->chi;
        const double r1 = std::fabs(at.dmu(crit->phi)), r2 = std::fabs(at.d2mu(crit->phi));
        res.claims.push_back(claim("ch28.critical", "The critical point is the upper root of h(φ) = (f + ν₀/2)/φ₀, where ∂μ̃/∂φ and ∂²μ̃/∂φ² vanish", "Huang 2026, ch. 28, its volume-phase bistability theorem",
                                   r1 < 1e-9 && r2 < 1e-9, "at (" + fig(crit->phi, 6) + ", " + fig(crit->chi, 6) + "): |∂μ̃/∂φ| = " + fig(r1, 2) + ", |∂²μ̃/∂φ²| = " + fig(r2, 2)));
        // the band near χ_c and the hysteresis law
        const double delta = 1e-6;
        sm::FloryRehnerGel g1 = gel, g4 = gel;
        g1.chi = crit->chi + delta, g4.chi = crit->chi + 4 * delta;
        const auto b1 = g1.spinodal_band();
        if (b1) {
          const double half = 0.5 * (b1->second - b1->first), cs2 = gel.chi_spinodal_second(crit->phi);
          const double monograph = 2 * std::sqrt(delta / cs2), ours = std::sqrt(2 * delta / cs2);
          res.claims.push_back(claim("ch28.band", "Near χ_c the spinodal band has half-width 2√((χ − χ_c)/χ_s″)", "Huang 2026, ch. 28", std::fabs(monograph / half - 1) < 1e-2,
                                     "at χ_c + 1e−6 the band's half-width is " + fig(half, 6) + "; the chapter's formula gives " + fig(monograph, 6) + " (ratio " + fig(monograph / half, 5) +
                                         "), √(2(χ − χ_c)/χ_s″) gives " + fig(ours, 6)));
          const double w1 = g1.hysteresis_width(), w4 = g4.hysteresis_width();
          const double exponent = (w1 > 0 && w4 > 0) ? std::log(w4 / w1) / std::log(4.0) : -1;
          res.claims.push_back(claim("ch28.hysteresis", "The hysteresis width grows as (χ − χ_c)^{3/2}", "Huang 2026, ch. 28", std::fabs(exponent - 1.5) < 1e-2,
                                     "exponent from χ_c + 1e−6 and χ_c + 4e−6: " + fig(exponent, 5)));
        } else {
          res.claims.push_back(undecided("ch28.band", "Near χ_c the spinodal band has half-width 2√((χ − χ_c)/χ_s″)", "Huang 2026, ch. 28", "no band found just above χ_c for this network"));
        }
        // D_coop at the transition: K vanishes where ∂μ̃/∂φ does, K + 4G/3 does not
        const double ps = band ? band->first : crit->phi;
        sm::FloryRehnerGel g = gel;
        if (!band) g.chi = crit->chi;
        const double K = g.bulk_modulus(ps), Mlong = K + 4 * g.shear_modulus(ps) / 3;
        res.claims.push_back(claim("ch28.dcoop", "K + 4G/3 passes through zero at the transition, so that D_coop → 0", "Huang 2026, ch. 28, its poroelastic bandwidth wall",
                                   Mlong <= 1e3 * std::fabs(K) + 1e-15,
                                   std::string(band ? "at the swollen spinodal φ = " : "at the critical point φ = ") + fig(ps, 6) + ": K = " + fig(K + 0.0, 3) + " but K + 4G/3 = " + fig(Mlong, 4) +
                                       " kT/v_s; a clamped slab does not slow there, a free sphere does (its rate → 15K/(ζa²))"));
      } else {
        res.claims.push_back(undecided("ch28.critical", "The gel has a critical point, below which it swells continuously", "Huang 2026, ch. 28",
                                       "(f + ν₀/2)/φ₀ does not exceed min h for this network: no critical point, no latch"));
      }
      {
        const double Ls[4] = {10e-6, 100e-6, 1e-3, 1e-2}, quoted[4] = {0.405, 40.5, 4053, 4.05e5};
        double err = 0;
        for (int i = 0; i < 4; i++) err = std::max(err, std::fabs(sm::slab_time(Ls[i], 2.5e-11) / quoted[i] - 1));
        res.claims.push_back(claim("ch28.table", "At D = 2.5e−11 m²/s, τ is 0.405 s, 40.5 s, 4053 s and 4.05e5 s for slabs of 10 μm to 1 cm", "Huang 2026, ch. 28, its τ table",
                                   err < 1.5e-3, "τ = L²/(π²D) agrees to " + fig(err, 2) + " (relative); at the run's L the slab's simulated uptake follows the series to " + fig(worst, 2)));
      }

      oh::Workload& w = res.workload;
      w.duration = t95;    // one switch: the slab's uptake to 95%
      w.core_energy = -1;  // the free energy of the volume transition per switch is not computed by hydrogel.hpp
      w.operations = 1;
      w.samples_in = 1, w.bits_in = 1, w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 1;  // the latch's previous state is overwritten
      w.memory_bits = 2;
      // a digital machine doing the same: one write of one bit to a register
      w.digital_operations = 1;
      w.digital_memory_bits = 1;
      w.source = "soft_matter.hydrogel, deterministic";
      res.limits = {"linear kinetics about an equilibrium: the large-strain swelling and the transition's front are not modelled (the header's limits)",
                    "χ constant in φ, one solvent, no salt; the shear modulus is an affine network's, from memory, to be checked",
                    "the switch is the slab's linear uptake to 95%, not the transition's own front",
                    "the core's energy is not computed and no source known to us gives it per area: the core is missing from the account"};
      return res;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
