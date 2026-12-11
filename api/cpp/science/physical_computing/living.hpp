// The living family's experiments (substrates/living/; ADR 0223). Thirteen experiments, one for each of the family's
// simulators: engineered cells, tissues and whole organisms read as computers, and what each costs at the wall plug.
//
//   living.atp-ledger     cell_energy.hpp: the ATP a cell spends to write one bit as a protein, against physis's
//                         Landauer bound; ch. 50's printed figure for a 300-residue protein.
//   living.toggle-latch   toggle_switch.hpp: a genetic latch set by an inducer pulse, its least pulse, the exact mean
//                         time to flip by itself (a phase-type law) and what holding the bit costs.
//   living.repressilator  repressilator.hpp: the three-repressor ring as a clock, its Hopf boundary, its period in
//                         hours and the ATP a period spends.
//   living.gene-logic     gene_logic.hpp: an inverter cascade that restores logic levels, a shared guide pool's
//                         crosstalk, an integrase tape's states, and what one gate's output molecule costs.
//   living.bursting       bursting.hpp: a bursty promoter's protein law, the cells a threshold read needs at a
//                         declared error, and the burst size that spends least.
//   living.quorum         quorum.hpp: a consortium's collective switch, the cells one decision averages over, the
//                         time to unanimity against its bound, and the chance of the wrong consensus.
//   living.escape         escape.hpp: how long a population keeps a circuit that costs it something to carry, the
//                         closed form against EC8's unit-step map, and the threshold burden.
//   living.bioelectric    bioelectric.hpp: a pattern of membrane potential held on a ring of gap-junction-coupled
//                         cells, its pinning bound, its creep and when it is gone.
//   living.biosensor      biosensor.hpp: an encapsulated whole-cell sensor's bound on relative error, what binds it,
//                         and the header's own wall-plug account against a declared digital node.
//   living.physarum       physarum.hpp: Physarum's tube network foraging on a plate, its cost against the Steiner
//                         tree, EC9's printed share, and ch. 52's energy advantage at the wall plug.
//   living.stomata        stomata.hpp: a leaf's stomata solving for carbon gain against water by a local rule, held
//                         to the centralised optimum, with the hydraulic coupling that makes it collective.
//   living.microcosm      microcosm.hpp: a bank of chemostats driven as a reservoir, beside its linear twin and a
//                         delay line (tyche::learning::compare) on NARMA10, NARMA2 and the input's square.
//   living.mycelium       mycelium.hpp: a grown colony pruned by use, spikes travelling through it, and a volatile
//                         memristor's pinched loop.
//
// The adapter computes nothing of its own: the runs are the domain's, the readouts tyche's, the floors physis's.
// Living substrates use up medium and cells and are held at temperature: every profile books consumables, and books
// the incubator or thermostat at the drive, the reader at the control.
#pragma once

#include "experiment.hpp"

#include <physical_computing/living/bioelectric.hpp>
#include <physical_computing/living/biosensor.hpp>
#include <physical_computing/living/bursting.hpp>
#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/living/escape.hpp>
#include <physical_computing/living/gene_logic.hpp>
#include <physical_computing/living/microcosm.hpp>
#include <physical_computing/living/mycelium.hpp>
#include <physical_computing/living/physarum.hpp>
#include <physical_computing/living/quorum.hpp>
#include <physical_computing/living/repressilator.hpp>
#include <physical_computing/living/stomata.hpp>
#include <physical_computing/living/toggle_switch.hpp>

#include <calx/random/stream.hpp>
#include <morphe/combinatorics/shortest_paths.hpp>
#include <physis/chemistry/gene_expression.hpp>
#include <physis/dynamics/flows.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace science::physical_computing {

namespace living_detail {

inline constexpr double avogadro = 6.02214076e23;     // mol⁻¹, the SI's defining value
inline constexpr double boltzmann = 1.380649e-23;     // J/K, the SI's defining value
inline constexpr double water_latent_heat = 44.0e3;   // J/mol, the latent heat of vaporisation of water near 25 °C (declared)

inline std::string rounded(double x, int places = 3) {
  const double scale = std::pow(10.0, places);
  return Json::number_text(std::round(x * scale) / scale);
}

// A geometric sweep of `n` points from lo to hi.
inline std::vector<double> geometric(double lo, double hi, std::size_t n) {
  std::vector<double> x;
  for (std::size_t i = 0; i < n; i++) x.push_back(lo * std::pow(hi / lo, static_cast<double>(i) / static_cast<double>(n - 1)));
  return x;
}

inline std::vector<double> linear(double lo, double hi, std::size_t n) {
  std::vector<double> x;
  for (std::size_t i = 0; i < n; i++) x.push_back(lo + (hi - lo) * static_cast<double>(i) / static_cast<double>(n - 1));
  return x;
}

}  // namespace living_detail

inline void add_living(Catalogue& c) {
  namespace lv = ::physical_computing::living;
  namespace tl = ::tyche::learning;
  namespace pdd = ::physis::discretisation;
  namespace pch = ::physis::chemistry;
  namespace pdy = ::physis::dynamics;
  namespace mcb = ::morphe::combinatorics;
  namespace ld = living_detail;

  // ---- 1. the ATP ledger ---------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.atp-ledger";
    e.family = "living";
    e.substrate = "an engineered bacterium's ATP budget";
    e.title = "What a cell pays to write one bit in protein";
    e.header = "substrates/living/include/physical_computing/living/cell_energy.hpp";
    e.model = "ch. 50's ledger of primitives — ΔG per hydrolysis, ATP per amino acid and per nucleotide, and a resting "
              "cell's maintenance power — read against physis's Landauer bound";
    e.about = "A genetic bit is a protein present or absent, so writing one costs the synthesis of its copies. The run "
              "books those copies on the family's ledger, states the bit's Landauer minimum at the cell's temperature, "
              "and tests ch. 50's printed figures: the free energy of hydrolysis, its multiple of k_BT, the cost of a "
              "300-residue protein and a resting second in Landauer minima.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 50", "Milo and Phillips 2015, Cell Biology by the Numbers"};
    e.task = "one bit written and held as a protein's presence";
    e.profile = "living.atp-ledger";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"amino_acids", "residues of the protein", "", 300, 50, 3000, true, false, "ch. 50's row: a transcription factor of 300 residues"},
        {"nucleotides", "nucleotides of its messenger", "", 1000, 100, 10000, true, false, "ch. 50's row: 1 kb"},
        {"per_amino_acid", "ATP a residue", "", 4.5, 3, 6, false, false, "translation with proofreading (4 to 5)"},
        {"per_nucleotide", "ATP a nucleotide", "", 2, 1, 4, false, false, "transcriptional elongation"},
        {"free_energy", "ΔG of one hydrolysis", "J", 8.3027e-20, 5e-20, 1.2e-19, false, true, "8.3027e-20 J is 50 kJ/mol"},
        {"temperature", "temperature", "K", 300, 280, 320, false, false, ""},
        {"maintenance", "a resting cell's power", "W", 1.660539e-12, 1e-13, 1e-11, false, true, "2 × 10⁷ hydrolyses a second"},
        {"copies", "copies of the protein a bit", "molecules", 1000, 1, 1e6, true, true, "declared"},
    };
    e.run = [](const Args& a) {
      lv::AtpLedger led;
      led.free_energy = a("free_energy"), led.per_amino_acid = a("per_amino_acid"), led.per_nucleotide = a("per_nucleotide");
      led.maintenance_power = a("maintenance"), led.temperature = a("temperature");
      const double aa = a("amino_acids"), nt = a("nucleotides"), copies = a("copies");
      const double protein = led.energy_per_protein(aa), transcript = led.energy_per_transcript(nt);
      const double bit = copies * protein;
      const double rate = led.hydrolyses_per_second_at_rest();
      const double seconds = copies * aa * led.per_amino_acid / rate;  // the time the whole budget needs for the copies
      const double per_mole = led.free_energy * ld::avogadro;
      const double kt = ld::boltzmann * led.temperature;

      Result r;
      r.summary = "One bit of " + Json::number_text(copies) + " copies costs " + ld::rounded(bit / 1e-15, 3) + " fJ, " +
                  ld::rounded(led.landauer_multiple(bit) / 1e6, 3) + " million Landauer minima.";
      r.values = {value("hydrolysis", "free energy of one hydrolysis", led.free_energy, "J"),
                  value("per_mole", "the same per mole", per_mole / 1e3, "kJ/mol"),
                  value("in_kt", "the same in k_BT", led.free_energy / kt),
                  value("protein", "energy of one protein", protein, "J"),
                  value("transcript", "energy of one messenger", transcript, "J"),
                  value("bit", "energy of one bit's copies", bit, "J"),
                  value("landauer", "the Landauer minimum at this temperature", led.landauer_bound(), "J"),
                  value("multiple", "the bit in Landauer minima", led.landauer_multiple(bit))};
      const auto lengths = ld::geometric(50, 3000, 40);
      std::vector<double> multiples;
      for (double n : lengths) multiples.push_back(led.landauer_multiple(led.energy_per_protein(n)));
      r.series.push_back(series("per_protein", "one protein in Landauer minima, against its length", "residues", "", lengths,
                                "multiple of k_BT ln 2", "", {"a protein"}, {multiples}));
      auto& s1 = r.series.back();
      s1.log_x = true, s1.log_y = true;
      const auto rates = ld::geometric(1, 1e6, 40);
      std::vector<double> shares;
      for (double n : rates) shares.push_back(led.share_of_maintenance(n * protein));
      r.series.push_back(series("share", "the share of a resting cell's power that making proteins takes", "proteins a second", "s⁻¹",
                                rates, "share of maintenance", "", {"synthesis"}, {shares}));
      auto& s2 = r.series.back();
      s2.log_x = true, s2.log_y = true;

      r.claims.push_back(claim("ch50.dg", "ΔG of ATP hydrolysis is 50 kJ/mol", "Huang 2026, ch. 50, Table of primitives",
                               std::fabs(per_mole / 1e3 - 50) < 0.5, ld::rounded(per_mole / 1e3, 3) + " kJ/mol at the declared ΔG"));
      r.claims.push_back(claim("ch50.kt", "which is about 20 k_BT", "Huang 2026, ch. 50", std::fabs(led.free_energy / kt - 20) < 1,
                               ld::rounded(led.free_energy / kt, 3) + " k_BT at " + Json::number_text(led.temperature) + " K"));
      r.claims.push_back(claim("ch50.protein", "a 300-residue protein costs about 0.11 pJ", "Huang 2026, ch. 50",
                               std::fabs(led.energy_per_protein(300) / 1e-12 - 0.11) < 0.02,
                               "the ledger gives " + Json::number_text(led.energy_per_protein(300)) + " J, that is " +
                                   ld::rounded(led.energy_per_protein(300) / 1e-15, 4) + " fJ: the printed figure is a thousand times too large"));
      const double resting = led.landauer_multiple(led.maintenance_power * 1.0);
      r.claims.push_back(claim("ch50.resting", "a resting second is 10⁸ to 10⁹ Landauer minima", "Huang 2026, ch. 50",
                               resting > 1e8 && resting < 1e9, ld::rounded(resting / 1e8, 3) + " × 10⁸ minima a second"));

      oh::Workload& w = r.workload;
      w.duration = seconds;
      w.core_energy = bit;
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 1, w.bits_out = 1;
      w.erased_bits = 1;  // the bit is overwritten: one logical erasure
      w.memory_bits = 1;
      w.digital_operations = 1;   // one write of one bit on a digital machine
      w.digital_memory_bits = 1;
      w.source = "living.atp-ledger";
      r.limits = {"a ledger, not a simulation: no transcription, translation or degradation is stepped in time",
                  "every figure of the ledger is declared and may be replaced by a caller",
                  "the duration is the time a cell's whole resting budget would need for the copies, which is the fastest it could write them"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 2. the genetic latch ------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.toggle-latch";
    e.family = "living";
    e.substrate = "a mutually repressing pair of genes in a bacterium";
    e.title = "A genetic latch: the pulse that sets it and the time it keeps the bit";
    e.header = "substrates/living/include/physical_computing/living/toggle_switch.hpp";
    e.model = "Gardner, Cantor and Collins's (2000) toggle in Hill form, its equilibria found from the residual, with "
              "the exact mean time to flip as a phase-type law of the master equation (physis's first passage)";
    e.about = "Two genes repressing each other hold one bit. The run finds the latch's stable states, measures the "
              "shortest inducer pulse that sets it and checks that half that pulse does not, takes the exact mean time "
              "the bit survives the cell's own noise from the master equation, and books what holding the repressor "
              "costs against a resting cell's budget. Ch. 46's printed bistability threshold is tested.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 46", "Gardner, Cantor and Collins 2000, Nature 403, 339"};
    e.task = "one bit written, held and read";
    e.profile = "living.toggle-latch";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"drive", "drive of each promoter α̃", "", 5, 1, 20, false, false, "the check's symmetric latch"},
        {"hill", "cooperativity n", "", 2, 1.2, 4, false, false, ""},
        {"leak", "basal leak α₀", "", 0.02, 0, 0.2, false, false, ""},
        {"inducer", "the inducer's relief ι", "", 8, 1, 50, false, true, "the pulse relieves the repression of u"},
        {"volume", "the cell's volume Ω", "", 5, 1, 8, false, false, "sets the noise of the counts"},
        {"cap", "truncation of each count", "molecules", 30, 10, 34, true, false, "the master equation's state space is (cap + 1)²"},
        {"copies", "repressor copies held", "molecules", 1000, 1, 1e6, true, true, "declared"},
        {"doubling", "the cell's doubling time", "s", 1800, 600, 7200, false, true, "dilution at ln 2 over it"},
    };
    e.run = [](const Args& a) {
      lv::Toggle t;
      t.drive_u = t.drive_v = a("drive"), t.hill_on_u = t.hill_on_v = a("hill"), t.leak = a("leak");
      const auto eq = t.equilibria();
      const bool bistable = eq.size() >= 3;
      const double iu = a("inducer");
      lv::HoldingCost cost;
      cost.copies = a("copies"), cost.dilution_rate = std::log(2.0) / a("doubling");
      const double unit = cost.seconds_per_time_unit();

      double least = std::numeric_limits<double>::infinity();
      bool set_by_pulse = false, reset_by_half = false;
      std::array<double, 2> low{0, 0};
      if (bistable) {
        low = {eq.front()[0], eq.front()[1]};
        least = t.flip_time(low, iu, 1);
        if (std::isfinite(least)) {
          set_by_pulse = lv::Toggle::set_high(t.pulse(low, iu, 1, 2 * least, 200));
          reset_by_half = !lv::Toggle::set_high(t.pulse(low, iu, 1, 0.5 * least, 200));
        }
      }
      double mean_flip = -1;
      if (bistable) {
        lv::ToggleCounts counts;
        counts.law = t, counts.volume = a("volume"), counts.cap = static_cast<long long>(a.count("cap"));
        const auto high = counts.high_state();
        if (high[0] > high[1]) mean_flip = counts.flip_law(high[0], high[1]).moment(1);
      }
      const double printed = lv::Toggle::critical_drive_as_printed(t.hill_on_u), exact = lv::Toggle::critical_drive(t.hill_on_u);
      const double minutes = std::isfinite(least) ? least * unit / 60 : -1;

      Result r;
      r.summary = bistable ? (std::isfinite(least) ? "The latch holds two states; the shortest pulse that sets it is " + ld::rounded(minutes, 2) +
                                                         " min, and the bit survives its own noise for " + ld::rounded(mean_flip * unit / 3600, 3) + " h."
                                                   : "The latch holds two states, but this inducer never sets it.")
                           : "At this drive the latch has one state only: it holds no bit.";
      r.values = {value("states", "stable states", static_cast<double>(bistable ? 2 : 1)),
                  value("least_pulse", "the shortest pulse that sets it", minutes, "min"),
                  value("mean_flip", "the exact mean time to flip by itself", mean_flip > 0 ? mean_flip * unit : -1, "s"),
                  value("holding_power", "power spent holding the repressor", cost.holding_power(), "W"),
                  value("share", "its share of a resting cell's power", cost.share_of_maintenance()),
                  value("printed_threshold", "ch. 46's printed bistability threshold", printed),
                  value("threshold", "the threshold the model gives", exact),
                  value("time_unit", "one unit of the model's time", unit, "s")};
      const auto drives = ld::linear(1, std::max(6.0, 1.5 * a("drive")), 36);
      std::vector<double> lowest, highest;
      for (double d : drives) {
        lv::Toggle q = t;
        q.drive_u = q.drive_v = d;
        const auto ee = q.equilibria();
        lowest.push_back(ee.front()[0]), highest.push_back(ee.back()[0]);
      }
      r.series.push_back(series("equilibria", "the latch's states against the drive: two branches where it holds a bit", "drive α̃", "",
                                drives, "repressor u at rest", "", {"the lower state", "the upper state"}, {lowest, highest}));
      if (std::isfinite(least)) {
        const auto fractions = ld::linear(0.1, 3.0, 30);
        std::vector<double> outcome;
        for (double f : fractions) outcome.push_back(lv::Toggle::set_high(t.pulse(low, iu, 1, f * least, 200)) ? 1 : 0);
        r.series.push_back(series("pulse", "whether a pulse sets the latch, against its length", "pulse, in units of the shortest that works", "",
                                  fractions, "set (1) or reset (0)", "", {"after the inducer is gone"}, {outcome}));
        r.series.back().kind = "steps";
      }

      r.claims.push_back(claim("ch46.threshold", "the bistability threshold is n(n − 1)^{−(n−1)/n}", "Huang 2026, ch. 46",
                               std::fabs(printed / exact - 1) < 1e-12,
                               "printed " + ld::rounded(printed, 5) + " against the model's " + ld::rounded(exact, 5) +
                                   " at n = " + Json::number_text(t.hill_on_u) + " (the two agree only at n = 2)"));
      r.claims.push_back(claim("ch46.pulse", "setting the latch needs an inducer pulse of 30 to 120 min", "Huang 2026, ch. 46",
                               minutes > 30 && minutes < 120, ld::rounded(minutes, 2) + " min at the declared dilution"));
      r.claims.push_back(claim("latch.holds", "the state survives the inducer's removal, and half the pulse does not set it",
                               "Huang 2026, ch. 46", set_by_pulse && reset_by_half,
                               set_by_pulse ? (reset_by_half ? "set by the pulse and reset by half of it" : "set, but half the pulse also sets it")
                                            : "the pulse did not set the latch"));
      r.claims.push_back(claim("latch.cheap", "holding the bit takes under a thousandth of a cell's resting power", "declared",
                               cost.share_of_maintenance() < 1e-3, ld::rounded(cost.share_of_maintenance(), 6) + " of maintenance"));

      oh::Workload& w = r.workload;
      w.duration = std::isfinite(least) ? 2 * least * unit : 2 * unit;
      w.core_energy = a("copies") * cost.energy_per_protein() + cost.holding_power() * w.duration;
      w.samples_in = 1, w.samples_out = 1, w.bits_in = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.memory_bits = 1;
      w.digital_operations = 1;   // one write of one bit; a digital latch holds it with no further operation
      w.digital_memory_bits = 1;
      w.source = "living.toggle-latch";
      r.limits = {"a deterministic latch with a stochastic flip time: the pulse is not simulated with noise",
                  "the counts are truncated, so the flip time is exact for the truncated master equation",
                  "the inducer's own cost and the reader's optics are not booked at the core"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 3. the clock --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.repressilator";
    e.family = "living";
    e.substrate = "a ring of three repressors in a bacterium";
    e.title = "A genetic clock: its Hopf boundary, its period and what a period costs";
    e.header = "substrates/living/include/physical_computing/living/repressilator.hpp";
    e.model = "Elowitz and Leibler's (2000) ring with messengers, its Jacobian's spectrum by calx, and the period "
              "measured from a run with parabolic refinement of the peaks";
    e.about = "Three genes repressing one another in a ring oscillate above a Hopf boundary in the loop gain. The run "
              "places the ring against that boundary, measures its period from a trajectory, converts it to hours at a "
              "declared messenger half-life, and books the ATP a period spends against a resting cell's power.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 46", "Elowitz and Leibler 2000, Nature 403, 335"};
    e.task = "one period of a clock";
    e.profile = "living.repressilator";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"drive", "drive α", "", 100, 1, 1e4, false, true, "the check's declared clock"},
        {"hill", "cooperativity n", "", 2, 1.2, 4, false, false, ""},
        {"ratio", "β = γ_p/γ_m", "", 0.1, 0.05, 2, false, true, "a 20 min protein against a 2 min messenger"},
        {"leak", "basal leak α₀", "", 0, 0, 1, false, false, ""},
        {"duration", "window measured", "1/γ_m", 2000, 500, 8000, false, false, ""},
        {"discard", "transient discarded", "1/γ_m", 2000, 500, 8000, false, false, ""},
        {"step", "step of the integrator", "1/γ_m", 0.004, 0.001, 0.01, false, true, ""},
        {"half_life", "messenger half-life", "s", 120, 30, 600, false, true, "sets the model's unit of time"},
        {"copies", "protein copies at the peak", "molecules", 1000, 1, 1e6, true, true, "declared"},
    };
    e.run = [](const Args& a) {
      lv::Repressilator rep;
      rep.drive = a("drive"), rep.hill = a("hill"), rep.ratio = a("ratio"), rep.leak = a("leak");
      const auto o = rep.measure(a("duration"), a("discard"), a("step"));
      lv::ClockCost cost;
      cost.copies = a("copies"), cost.messenger_decay = std::log(2.0) / a("half_life");
      const double unit = cost.seconds_per_time_unit();
      const double hours = o.period > 0 ? cost.period_seconds(o.period) / 3600 : -1;
      const double gain = rep.loop_gain(), hopf = lv::Repressilator::hopf_gain(rep.ratio);
      const double share = o.period > 0 ? cost.share_of_maintenance(o.period) : -1;

      // One window of the trajectory, for the figure: the same declaration, integrated with a callback.
      pdy::State x{1.0, 0.5, 0.2, 0.9, 0.4, 0.1};
      pdy::integrate(rep, 0.0, a("discard"), x, a("step"));
      const double span = o.period > 0 ? 3 * o.period : 60.0;
      std::vector<double> ts, p1, p2, p3;
      pdy::integrate(rep, 0.0, span, x, a("step"), [&](double tt, const pdy::State& y) {
        ts.push_back(tt), p1.push_back(y[3]), p2.push_back(y[4]), p3.push_back(y[5]);
      });

      Result r;
      r.summary = o.peaks >= 3 ? "The ring oscillates with a period of " + ld::rounded(hours, 3) + " h, its loop gain " +
                                     ld::rounded(gain, 3) + " above the Hopf boundary " + ld::rounded(hopf, 3) + "."
                               : "The ring settles: its loop gain " + ld::rounded(gain, 3) + " is below the Hopf boundary " + ld::rounded(hopf, 3) + ".";
      r.values = {value("period", "the period measured", o.period, "1/γ_m"),
                  value("hours", "the same in hours", hours, "h"),
                  value("amplitude", "half the range of one protein", o.amplitude),
                  value("peaks", "peaks counted in the window", static_cast<double>(o.peaks)),
                  value("gain", "the loop gain χ", gain),
                  value("hopf", "the Hopf boundary at this β", hopf),
                  value("energy", "the ATP a period spends", cost.energy_per_period(), "J"),
                  value("share", "its share of a resting cell's power", share)};
      r.series.push_back(series("trajectory", "the three repressors over three periods", "time", "1/γ_m", ts, "protein", "",
                                {"p₁", "p₂", "p₃"}, {p1, p2, p3}));
      const auto drives = ld::geometric(1, std::max(1e3, 2 * a("drive")), 40);
      std::vector<double> gains, boundary;
      for (double d : drives) {
        lv::Repressilator q = rep;
        q.drive = d;
        gains.push_back(q.loop_gain()), boundary.push_back(hopf);
      }
      r.series.push_back(series("boundary", "the loop gain against the drive, with the Hopf boundary", "drive α", "", drives,
                                "loop gain χ", "", {"the ring", "the boundary"}, {gains, boundary}));
      r.series.back().log_x = true;

      r.claims.push_back(claim("ch46.hopf", "the ring oscillates exactly above the Hopf boundary χ(β)", "Huang 2026, ch. 46, eq. hopf",
                               rep.oscillates() == (o.peaks >= 3),
                               std::string(rep.oscillates() ? "predicted to oscillate" : "predicted to settle") + ", and the run " +
                                   (o.peaks >= 3 ? "oscillates" : "settles") + " (χ = " + ld::rounded(gain, 4) + ", boundary " + ld::rounded(hopf, 4) + ")"));
      r.claims.push_back(claim("ch46.period", "the clock's period is 1.5 to 4 h", "Huang 2026, ch. 46, Table of primitives",
                               hours > 1.5 && hours < 4, ld::rounded(hours, 3) + " h at a messenger half-life of " + Json::number_text(a("half_life")) + " s"));
      r.claims.push_back(claim("ch46.cost", "the clock spends between a millionth and a thousandth of a cell's power", "declared",
                               share > 1e-6 && share < 1e-3, ld::rounded(share, 8) + " of maintenance"));

      oh::Workload& w = r.workload;
      w.duration = o.period > 0 ? cost.period_seconds(o.period) : unit;
      w.core_energy = cost.energy_per_period();
      w.samples_in = 0, w.bits_in = 0;   // a clock takes no input: it is driven by its own metabolism
      w.samples_out = 1, w.bits_out = 8;  // one phase read a period, to 8 bits
      w.erased_bits = 0;
      w.memory_bits = 8;
      w.digital_operations = 1;   // a digital clock's period: one counter increment
      w.digital_memory_bits = 8;
      w.source = "living.repressilator";
      r.limits = {"a deterministic ring: no intrinsic noise, so no phase diffusion and no coherence time",
                  "the period is measured from one trajectory with one set of initial conditions",
                  "the unit of time, the copies and the translations a messenger carries are declared"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 4. gene logic -------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.gene-logic";
    e.family = "living";
    e.substrate = "promoters, guide RNAs and an integrase tape in a bacterium";
    e.title = "Logic in a cell: restoration, a shared pool and a tape of states";
    e.header = "substrates/living/include/physical_computing/living/gene_logic.hpp";
    e.model = "ch. 46's Hill gates: an inverter cascade with its restoration lemma, a shared guide pool as a "
              "competitive-binding equilibrium, and a serine-integrase tape whose acts invert or excise what lies "
              "between their sites (Siuti, Yazbek and Lu 2013)";
    e.about = "Three obstacles to logic in a cell, each from its own simulator: whether a cascade of inverters "
              "restores its levels (the lemma asks n > 2(R + 1)/(R − 1)), how much a shared pool of guides lets one "
              "gate derepress another, and how many states a tape of integrases can reach. The run also books what "
              "one output molecule of a gate costs.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 46", "Siuti, Yazbek and Lu 2013, Nature Biotechnology 31, 448"};
    e.task = "one gate's output, and a tape's state";
    e.profile = "living.gene-logic";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"low", "the low level y_LO", "molecules", 1, 0.1, 10, false, true, ""},
        {"high", "the high level y_HI", "molecules", 25, 2, 1000, false, true, ""},
        {"hill", "cooperativity n_H", "", 2.5, 1.2, 6, false, false, ""},
        {"depth", "stages of the cascade", "", 10, 1, 50, true, false, ""},
        {"guides", "guides sharing the pool", "", 3, 1, 20, true, false, ""},
        {"load", "each guide's load g/K", "", 0.05, 0.01, 1, false, true, "the check's pool of three guides sits at 0.17 occupancy in all"},
        {"integrases", "integrases on the tape", "", 3, 1, 5, true, false, ""},
        {"copies", "output molecules a gate", "molecules", 1000, 1, 1e6, true, true, "declared"},
        {"time_unit", "one unit of the model's time", "s", 2596.5, 600, 10000, false, true, "1/dilution at a 30 min doubling"},
    };
    e.run = [](const Args& a) {
      lv::InverterCascade cas;
      cas.low = a("low"), cas.high = a("high"), cas.hill = a("hill");
      const double needed = lv::InverterCascade::least_hill(cas.range());
      const auto levels = cas.logical_levels();
      const double after = cas.after(cas.midpoint() * 0.9, a.count("depth"));

      lv::CrisprPool pool;
      pool.total = 1, pool.loads = std::vector<double>(a.count("guides"), a("load"));

      const int k = static_cast<int>(a.count("integrases"));
      const auto reach_interleaved = lv::IntegraseTape::interleaved(k).reachable(k, static_cast<std::size_t>(2 * k + 2)).size();
      const auto reach_disjoint = lv::IntegraseTape::disjoint(k).reachable(k, static_cast<std::size_t>(2 * k + 2)).size();
      const auto ordered = lv::IntegraseTape::ordered_subsets(k);

      lv::GateCost gate;

      Result r;
      r.summary = std::string(cas.restores() ? "The cascade restores its levels" : "The cascade does not restore its levels") +
                  " (n = " + ld::rounded(cas.hill, 3) + " against the lemma's " + ld::rounded(needed, 3) + "); the tape reaches " +
                  std::to_string(reach_interleaved) + " of the " + std::to_string(ordered) + " ordered subsets of its integrases.";
      r.values = {value("range", "the cascade's range R", cas.range()),
                  value("needed_hill", "the cooperativity the lemma asks", needed),
                  value("slope", "|Φ'| at the midpoint", std::fabs(cas.slope_at_midpoint())),
                  value("margin", "the noise margin", cas.noise_margin()),
                  value("low_level", "the low level it settles to", levels.first),
                  value("high_level", "and the high level", levels.second),
                  value("occupancy", "the guides' occupancy of the pool", pool.occupancy()),
                  value("crosstalk", "derepression of one gate when the others are off", pool.crosstalk(0)),
                  value("tape_states", "states the interleaved tape reaches", static_cast<double>(reach_interleaved)),
                  value("gate_cost", "one output molecule, in k_BT", gate.boltzmann_multiple_per_output_molecule()),
                  value("after_depth", "the level after the declared stages, from just below the midpoint", after)};

      const auto hills = ld::linear(1.2, 6, 40);
      std::vector<double> slopes, unity;
      for (double n : hills) {
        lv::InverterCascade q = cas;
        q.hill = n;
        slopes.push_back(std::fabs(q.slope_at_midpoint())), unity.push_back(1.0);
      }
      r.series.push_back(series("restoration", "the gain at the midpoint against the cooperativity: above one it restores",
                                "cooperativity n_H", "", hills, "|Φ'| at the midpoint", "", {"the cascade", "restoration"}, {slopes, unity}));
      const auto counts = ld::linear(1, 20, 20);
      std::vector<double> occupancies, cross;
      for (double g : counts) {
        lv::CrisprPool q;
        q.total = 1, q.loads = std::vector<double>(static_cast<std::size_t>(g), a("load"));
        occupancies.push_back(q.occupancy()), cross.push_back(q.crosstalk(0));
      }
      r.series.push_back(series("pool", "the shared pool as guides are added", "guides", "", counts, "", "",
                                {"occupancy", "derepression of gate 1"}, {occupancies, cross}));

      r.claims.push_back(claim("ch46.restoration", "a cascade restores its levels exactly when n > 2(R + 1)/(R − 1)",
                               "Huang 2026, ch. 46, restoration lemma", cas.restores() == (cas.hill > needed),
                               "n = " + ld::rounded(cas.hill, 4) + ", bound " + ld::rounded(needed, 4) + "; the levels " +
                                   (std::fabs(levels.second - levels.first) > 1e-6 ? "stay apart" : "collapse into one")));
      r.claims.push_back(claim("ch46.tape", "a tape of k integrases reaches every ordered subset, ⌊e·k!⌋ states",
                               "Huang 2026, ch. 46", reach_interleaved == static_cast<std::size_t>(ordered),
                               std::to_string(reach_interleaved) + " states reached against ⌊e·k!⌋ = " + std::to_string(ordered) +
                                   " at k = " + std::to_string(k) + "; the interleaved array reaches k² + 1 = " + std::to_string(k * k + 1) +
                                   ", and a disjoint one only 2^k = " + std::to_string(reach_disjoint)));
      r.claims.push_back(claim("ch46.gate", "one gate's output molecule costs about 10⁵ k_BT", "Huang 2026, ch. 46, Table of primitives",
                               gate.boltzmann_multiple_per_output_molecule() > 1e5 / 1.5 && gate.boltzmann_multiple_per_output_molecule() < 1e5 * 1.5,
                               ld::rounded(gate.boltzmann_multiple_per_output_molecule() / 1e4, 3) + " × 10⁴ k_BT"));
      r.claims.push_back(claim("ch46.budget", "a shared pool holds its crosstalk while occupancy stays under 0.2",
                               "Huang 2026, ch. 46", pool.within_budget(0.2),
                               "occupancy " + ld::rounded(pool.occupancy(), 4) + ", derepression " + ld::rounded(pool.crosstalk(0), 4)));

      oh::Workload& w = r.workload;
      w.duration = a("time_unit");  // one dilution time: the gate's output settles in about that
      w.core_energy = a("copies") * gate.energy_per_output_molecule();
      w.samples_in = 2, w.bits_in = 2;    // a NOR gate's two inputs, each a bit
      w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.memory_bits = 1;
      w.digital_operations = 1;   // one NOR on a digital machine
      w.digital_memory_bits = 1;
      w.source = "living.gene-logic";
      r.limits = {"the cascade's iterate is deterministic: the noise margin is a width, not a probability of error",
                  "the pool is an equilibrium of competitive binding, with no dynamics",
                  "the tape's reachable set is computed for words no longer than 2k + 2",
                  "the cascade's depth parameter reports the iterate after that many stages and does not change the bit's cost"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 5. bursting ---------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.bursting";
    e.family = "living";
    e.substrate = "a bursty promoter read across a population of cells";
    e.title = "Bursts and the cells a read needs";
    e.header = "substrates/living/include/physical_computing/living/bursting.hpp";
    e.model = "physis's telegraph model of expression with its two-stage moments, read as ch. 47 reads it, with keyed "
              "simulation of single cells and a threshold readout pooled over them";
    e.about = "A promoter that switches on and off makes proteins in bursts, so one cell's count is a poor reading of "
              "one bit. The run takes the exact messenger and protein laws from physis, draws cells on keyed streams "
              "and holds them to those moments, then asks how many cells a threshold read needs at a declared error, "
              "and which burst size spends least for a given noise.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 47", "Elowitz et al. 2002, Science 297, 1183"};
    e.task = "one bit read from a population at a declared error";
    e.profile = "living.bursting";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"k_on", "promoter on-rate", "γ_m", 1, 0.05, 10, false, true, ""},
        {"k_off", "promoter off-rate", "γ_m", 4, 0.05, 20, false, true, ""},
        {"k_m", "transcription rate", "γ_m", 20, 1, 40, false, true, ""},
        {"k_p", "translation rate", "γ_m", 5, 0.5, 10, false, true, ""},
        {"gamma_p", "protein decay γ_p", "γ_m", 0.5, 0.05, 5, false, true, ""},
        {"cells", "cells drawn", "", 400, 50, 800, true, false, ""},
        {"settle", "time each cell settles", "1/γ_m", 60, 10, 100, false, false, ""},
        {"seed", "seed of the draws", "", 21, 1, 1e6, true, false, ""},
        {"target", "the error a read must reach", "", 0.01, 1e-3, 0.2, false, true, ""},
        {"time_unit", "one unit of the model's time", "s", 173.1, 60, 600, false, true, "1/γ_m at a 2 min messenger half-life"},
    };
    e.run = [](const Args& a) {
      lv::BurstyGene g;
      g.law.promoter = {a("k_on"), a("k_off"), a("k_m"), 1.0};
      g.law.k_p = a("k_p"), g.law.gamma_p = a("gamma_p");
      const auto moments = pch::two_stage_moments(g.law);
      const std::size_t cells = a.count("cells");
      const auto counts = g.sample_proteins(static_cast<std::uint64_t>(a("seed")), cells, a("settle"));
      double mean = 0;
      for (long long x : counts) mean += static_cast<double>(x);
      mean /= static_cast<double>(cells);
      double variance = 0;
      for (long long x : counts) variance += (static_cast<double>(x) - mean) * (static_cast<double>(x) - mean);
      variance /= static_cast<double>(cells - 1);
      const double fano_drawn = mean > 0 ? variance / mean : -1;

      lv::ThresholdReadout read;
      read.low_mean = std::max(1.0, 0.5 * moments.p), read.high_mean = std::max(2.0, moments.p), read.fano = moments.protein_fano();
      const double need = read.cells_needed(a("target"));

      lv::BurstEconomy econ;
      const double best = econ.optimal_burst(), burst = g.translational_burst();

      Result r;
      r.summary = "The promoter gives a Fano factor of " + ld::rounded(moments.protein_fano(), 3) + " in protein, so a read at " +
                  ld::rounded(a("target"), 4) + " error needs " + ld::rounded(std::ceil(need), 0) + " cells.";
      r.values = {value("messenger_mean", "messengers a cell", moments.m),
                  value("messenger_fano", "their Fano factor", moments.mrna_fano()),
                  value("protein_mean", "proteins a cell", moments.p),
                  value("protein_fano", "their Fano factor", moments.protein_fano()),
                  value("fano_drawn", "the drawn cells' Fano factor", fano_drawn),
                  value("silence", "the chance a cell holds no messenger", g.silence(200)),
                  value("poisson_silence", "the same for a Poisson of that mean", g.poisson_silence()),
                  value("single_error", "one cell's error at the threshold", read.single_cell_error()),
                  value("cells_needed", "cells a read needs at the target", std::ceil(need)),
                  value("optimal_burst", "the burst size that spends least", best)};

      const std::size_t cap = 60;
      const auto law = g.messenger_law(cap);
      std::vector<double> support, pmf;
      for (std::size_t m = 0; m <= cap; m++) support.push_back(static_cast<double>(m)), pmf.push_back(law[m]);
      r.series.push_back(series("messengers", "the messenger law: the chance a cell holds m", "messengers", "", support,
                                "probability", "", {"the telegraph law"}, {pmf}));
      r.series.back().kind = "bars";
      const auto pool = ld::geometric(1, std::max(1e3, 2 * need), 40);
      std::vector<double> errors, target;
      for (double n : pool) errors.push_back(read.pooled_error(n)), target.push_back(a("target"));
      r.series.push_back(series("pooling", "the error of a threshold read against the cells pooled", "cells", "", pool,
                                "error", "", {"the read", "the target"}, {errors, target}));
      auto& sp = r.series.back();
      sp.log_x = true, sp.log_y = true;

      r.claims.push_back(claim("ch47.silence", "bursting makes silence commoner than a Poisson of the same mean",
                               "Huang 2026, ch. 47", g.silence(200) > g.poisson_silence(),
                               ld::rounded(g.silence(200), 5) + " against " + ld::rounded(g.poisson_silence(), 5)));
      const double fano_error = moments.protein_fano() * std::sqrt(2.0 / static_cast<double>(cells - 1));
      r.claims.push_back(claim("ch47.moments", "the drawn cells reproduce the exact protein moments",
                               "Huang 2026, ch. 47, eq. prot_fano", std::fabs(fano_drawn - moments.protein_fano()) < 4 * fano_error,
                               "drawn Fano " + ld::rounded(fano_drawn, 4) + " against the exact " + ld::rounded(moments.protein_fano(), 4) +
                                   " (four standard errors is " + ld::rounded(4 * fano_error, 4) + ")"));
      r.claims.push_back(claim("ch47.pooling", "one cell cannot read the bit at the target error, and a pool can",
                               "Huang 2026, ch. 47", read.single_cell_error() > a("target") && need > 1,
                               "one cell errs at " + ld::rounded(read.single_cell_error(), 4) + "; " + ld::rounded(std::ceil(need), 0) +
                                   " cells reach " + ld::rounded(read.pooled_error(std::ceil(need)), 5)));
      r.claims.push_back(claim("ch47.burst", "the cheapest burst is √(E_mRNA/E_prot), and no other burst spends less",
                               "Huang 2026, ch. 47", econ.noise_shape(0.5 * best) > econ.least_noise_shape() &&
                                                         econ.noise_shape(2 * best) > econ.least_noise_shape(),
                               "the cheapest burst is " + ld::rounded(best, 4) + " proteins a messenger, where the cost is " +
                                   Json::number_text(econ.least_noise_shape()) + " J; half and twice that burst cost " +
                                   Json::number_text(econ.noise_shape(0.5 * best)) + " J and " + Json::number_text(econ.noise_shape(2 * best)) +
                                   " J. This gene's own burst is " + ld::rounded(burst, 3)));

      oh::Workload& w = r.workload;
      const double read_cells = std::ceil(need);
      w.duration = a("settle") * a("time_unit");
      w.core_energy = read_cells * lv::AtpLedger{}.maintenance_power * w.duration;  // the cells read, at rest, over the read
      w.samples_in = 1, w.bits_in = 1;
      w.samples_out = read_cells, w.bits_out = 8 * read_cells;  // each cell's count read to 8 bits
      w.erased_bits = 1;
      w.memory_bits = 8 * read_cells;
      w.run_error = read.pooled_error(read_cells);
      w.precision = read.pooled_error(read_cells);
      w.digital_operations = read_cells;  // one compare a cell, then a majority: counted as one operation a cell
      w.digital_memory_bits = 8 * read_cells;
      w.source = "living.bursting, seed " + Json::number_text(a("seed"));
      r.limits = {"one gene with no feedback; the extrinsic state is not drawn here",
                  "the readout's thresholds are taken from the exact protein mean, not fitted",
                  "the cells' metabolism is their resting power: the gene's own synthesis is booked in living.gene-logic"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 6. the quorum -------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.quorum";
    e.family = "living";
    e.substrate = "a quorum-sensing consortium in a film or a bead";
    e.title = "A population deciding: its switch, the cells it averages over and the time to unanimity";
    e.header = "substrates/living/include/physical_computing/living/quorum.hpp";
    e.model = "ch. 48's quorum field with a Hill response and a Yukawa kernel of screening length ℓ_Q, and the "
              "three-state consensus dynamics with its closed-form bound on the time to unanimity";
    e.about = "A consortium decides by a signal each cell makes and senses. The run finds the collective switch and "
              "its critical signal, counts the cells one decision averages over within a screening length, follows the "
              "population to unanimity and tests the time against ch. 48's bound and the chance of the wrong decision "
              "against its exponent.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 48"};
    e.task = "one bit decided by a population";
    e.profile = "living.quorum";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"lambda", "the signal's strength Λ", "", 3, 0.5, 20, false, false, ""},
        {"hill", "cooperativity n_H", "", 2, 1.2, 4, false, false, ""},
        {"leak", "basal signal ε₀", "", 0.01, 0, 0.3, false, false, ""},
        {"density", "cell density ρ", "cells/µm²", 0.1, 1e-3, 10, false, true, "ch. 48's declared film"},
        {"length", "screening length ℓ_Q", "µm", 200, 50, 500, false, false, "ch. 48's 100 to 500 µm"},
        {"margin", "the starting margin Δ₀", "", 0.05, 0.01, 0.5, false, false, ""},
        {"epsilon", "the minority at unanimity ε", "", 0.01, 1e-3, 0.1, false, true, ""},
        {"single_noise", "one cell's relative variance", "", 0.055, 1e-3, 1, false, true, "11/200 from the bursting law"},
        {"shared_noise", "the shared part of the noise", "", 0.04, 0, 0.5, false, false, ""},
        {"time_unit", "one unit of the model's time", "s", 600, 60, 3600, false, true, "1/k_c, declared"},
    };
    e.run = [](const Args& a) {
      lv::QuorumField q;
      q.lambda = a("lambda"), q.leak = a("leak"), q.hill = a("hill");
      const auto states = q.states();
      lv::QuorumAveraging film;
      film.dimension = 2, film.length = a("length"), film.density = a("density");
      const double neff = film.effective_cells();
      const double collective = film.collective_noise(a("single_noise"), a("shared_noise"));
      const lv::Consensus con;
      const double margin = a("margin"), eps = a("epsilon");
      const double reached = con.time_to(margin, eps);
      const double bound = lv::Consensus::time_bound(margin, eps);
      const double wrong = lv::Consensus::error_bound(margin, neff);
      const double wrong_exp = lv::Consensus::error_bound_exponential(margin, neff);
      const double printed_exponent = 1e4 * 0.05 * 0.05 / (3 * 4.0 / 9);  // ch. 48's own numbers, at the header's jump variance

      Result r;
      r.summary = std::string(q.switched() ? "The consortium switches collectively" : "The consortium does not switch") +
                  "; one decision averages over " + ld::rounded(neff, 0) + " cells and reaches unanimity in " +
                  ld::rounded(reached * a("time_unit") / 60, 2) + " min.";
      r.values = {value("states", "stationary states of the signal", static_cast<double>(states.size())),
                  value("critical_lambda", "the signal at which the switch appears", lv::QuorumField::critical_lambda(q.hill)),
                  value("critical_state", "the signal at the saddle-node", lv::QuorumField::critical_state(q.hill)),
                  value("cusp_leak", "the leak at which the switch is lost", lv::QuorumField::cusp_leak(q.hill)),
                  value("effective_cells", "cells one decision averages over", neff),
                  value("collective_noise", "the collective relative variance", collective),
                  value("time", "time to unanimity", reached * a("time_unit"), "s"),
                  value("bound", "ch. 48's bound on it", bound * a("time_unit"), "s"),
                  value("wrong", "the chance of the wrong decision", wrong),
                  value("wrong_exponential", "its exponential form, which ch. 48 writes", wrong_exp)};

      auto state = lv::Consensus::from_margin(margin);
      const double dt = std::max(reached, 1.0) / 30;
      std::vector<double> ts, xa, xb, xu;
      ts.push_back(0), xa.push_back(state[0]), xb.push_back(state[1]), xu.push_back(state[2]);
      for (std::size_t i = 0; i < 45; i++) {
        state = con.run(state, dt);
        ts.push_back(static_cast<double>(i + 1) * dt), xa.push_back(state[0]), xb.push_back(state[1]), xu.push_back(state[2]);
      }
      r.series.push_back(series("consensus", "the population coming to unanimity", "time", "1/k_c", ts, "share of the population", "",
                                {"for A", "for B", "undecided"}, {xa, xb, xu}));
      const auto cells = ld::geometric(10, 1e6, 40);
      std::vector<double> gaussian, exponential;
      for (double n : cells)
        gaussian.push_back(lv::Consensus::error_bound(margin, n)), exponential.push_back(lv::Consensus::error_bound_exponential(margin, n));
      r.series.push_back(series("error", "the chance of the wrong decision against the cells averaged over", "effective cells", "",
                                cells, "probability", "", {"the bound", "its exponential form"}, {gaussian, exponential}));
      auto& se = r.series.back();
      se.log_x = true, se.log_y = true;

      r.claims.push_back(claim("ch48.neff", "a film at the declared density averages over 10³ to 10⁶ cells",
                               "Huang 2026, ch. 48", neff > 1e3 && neff < 1e6,
                               ld::rounded(neff, 0) + " cells at ρ = " + Json::number_text(a("density")) + " µm⁻² and ℓ_Q = " +
                                   Json::number_text(a("length")) + " µm"));
      r.claims.push_back(claim("ch48.time", "unanimity is reached within 4 ln(1/2Δ₀) + 2 ln(1/ε)", "Huang 2026, ch. 48, eq. consensus_time",
                               reached <= bound, ld::rounded(reached, 4) + " against the bound " + ld::rounded(bound, 4) + " (1/k_c)"));
      r.claims.push_back(claim("ch48.exponent", "the error exponent at N_eff = 10⁴ and Δ₀ = 0.05 is 6.25",
                               "Huang 2026, ch. 48, eq. am_error_bound", std::fabs(printed_exponent - 6.25) < 0.05,
                               "the header's jump variance 4/9 gives " + ld::rounded(printed_exponent, 3) +
                                   "; the printed 6.25 needs a jump variance of 4/3"));
      r.claims.push_back(claim("ch48.averaging", "averaging over the population removes the cells' own noise and leaves the shared part",
                               "Huang 2026, ch. 48", collective < a("single_noise") && collective >= a("shared_noise"),
                               "one cell " + ld::rounded(a("single_noise"), 5) + ", the population " + ld::rounded(collective, 5) +
                                   ", of which " + ld::rounded(a("shared_noise"), 5) + " is shared"));

      oh::Workload& w = r.workload;
      w.duration = reached * a("time_unit");
      w.core_energy = neff * lv::AtpLedger{}.maintenance_power * w.duration;  // the cells within one screening length, at rest
      w.samples_in = 1, w.bits_in = 1;
      w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.memory_bits = 1;
      w.run_error = wrong;
      w.digital_operations = neff;  // a digital vote: one addition for each participant
      w.digital_memory_bits = 32;
      w.source = "living.quorum";
      r.limits = {"a mean-field consensus: the cells are not placed, and the kernel enters only through N_eff",
                  "the chance of the wrong decision is the bound, not a measured rate",
                  "the cells' metabolism is their resting power; making the signal is not booked",
                  "ch. 48's exponential form of the error is not a probability above N_eff ln 2/Δ², where it exceeds a half"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 7. keeping the circuit ----------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.escape";
    e.family = "living";
    e.substrate = "a growing population carrying an engineered circuit";
    e.title = "How long a population keeps the circuit it is given";
    e.header = "substrates/living/include/physical_computing/living/escape.hpp";
    e.model = "ch. 48's replicator–mutator equation for the share of cells whose circuit still works, solved in "
              "closed form by physis, with EC8's own unit-step map beside it";
    e.about = "A circuit costs its host something to carry, so cells that lose it grow faster and the working share "
              "falls. The run follows that share in closed form, states the burden at which nothing holds it, and "
              "compares EC8's unit-step map with the exact solution. It is a limit on how long a living computer "
              "stays the computer it was programmed to be.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 48"};
    e.task = "a circuit held for one generation";
    e.profile = "living.escape";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"rescue", "the safeguard's rescue r", "generation⁻¹", 0.045, 0, 0.2, false, false, "EC8's value"},
        {"burden", "the circuit's burden s", "generation⁻¹", 0.015, 0, 0.3, false, false, ""},
        {"mutation", "the rate the circuit is lost μ", "generation⁻¹", 1e-4, 1e-6, 1e-2, false, true, ""},
        {"start", "the share working at the start", "", 0.999, 0.5, 1, false, false, ""},
        {"generations", "generations followed", "", 250, 10, 2000, false, false, "EC8's horizon"},
        {"step", "step of EC8's map", "generations", 1, 0.01, 2, false, true, ""},
        {"copies", "protein copies the circuit holds", "molecules", 1000, 1, 1e6, true, true, "declared"},
        {"generation_time", "one generation", "s", 1800, 600, 7200, false, true, ""},
    };
    e.run = [](const Args& a) {
      const lv::Burden b{a("rescue"), a("burden"), a("mutation")};
      const double x0 = a("start"), gens = a("generations");
      const double exact = b.fraction(x0, gens), map = b.euler_fraction(x0, gens, a("step"));
      const double critical = b.critical_burden();
      const lv::Burden at_rescue{a("rescue"), a("rescue"), a("mutation")};
      lv::CircuitCost cost;
      cost.generation_time = a("generation_time");
      const double copies = a("copies"), transcripts = copies / 20;  // 20 proteins a messenger (declared, as the clock's)
      const double per_generation = cost.energy_per_generation(copies, 300, transcripts, 1000);
      const double implied = cost.burden(copies, 300, transcripts, 1000);
      const double half = b.half_collapse(x0);

      Result r;
      r.summary = "After " + ld::rounded(gens, 0) + " generations " + ld::rounded(100 * exact, 2) + "% of the cells still carry it" +
                  (b.held() ? ", and it is held above " + ld::rounded(100 * b.balance(), 2) + "%." : ", and nothing holds it.");
      r.values = {value("fraction", "the share still working", exact),
                  value("map", "EC8's unit-step map at the same horizon", map),
                  value("balance", "the share it is held at", b.balance()),
                  value("critical", "the burden above which nothing is held", critical, "generation⁻¹"),
                  value("half", "generations to half the starting share", std::isinf(half) ? -1 : half),
                  value("printed_half", "ch. 48's printed horizon for it", b.printed_half_collapse(x0)),
                  value("energy", "the circuit's energy a generation", per_generation, "J"),
                  value("implied_burden", "the burden that energy implies", implied, "generation⁻¹")};

      const auto gs = ld::linear(0, gens, 60);
      std::vector<double> closed, euler;
      for (double g : gs) closed.push_back(b.fraction(x0, g)), euler.push_back(b.euler_fraction(x0, g, a("step")));
      r.series.push_back(series("decay", "the working share over the generations", "generations", "", gs, "share working", "",
                                {"the closed form", "EC8's map"}, {closed, euler}));
      const auto burdens = ld::linear(0, std::max(0.1, 2 * a("burden")), 40);
      std::vector<double> at_horizon, balances;
      for (double s : burdens) {
        const lv::Burden q{a("rescue"), s, a("mutation")};
        at_horizon.push_back(q.fraction(x0, gens)), balances.push_back(q.balance());
      }
      r.series.push_back(series("burden", "the share at the horizon against the burden", "burden s", "generation⁻¹", burdens,
                                "share working", "", {"at the horizon", "the share it is held at"}, {at_horizon, balances}));

      r.claims.push_back(claim("ch48.threshold", "the circuit is kept whenever its burden is below the rescue",
                               "Huang 2026, ch. 48", at_rescue.held(),
                               "at s = r the balance is " + ld::rounded(at_rescue.balance(), 6) + " and the growth rate " +
                                   ld::rounded(at_rescue.growth(), 8) + ": the threshold is r − μ = " + ld::rounded(critical, 6) +
                                   ", not r"));
      r.claims.push_back(claim("ch48.printed", "EC8's printed share at its horizon is the model's",
                               "Huang 2026, ch. 48, suite EC8", std::fabs(map - exact) / exact < 1e-4,
                               "the unit-step map gives " + ld::rounded(map, 6) + " and the closed form " + ld::rounded(exact, 6) +
                                   ", a relative difference of " + ld::rounded(std::fabs(map - exact) / exact, 6)));
      r.claims.push_back(claim("ch48.shift", "a safeguard only shifts the burden: x(g; r, s) = x(g; 0, s − r)",
                               "Huang 2026, ch. 48", std::fabs(exact - b.without_rescue().fraction(x0, gens)) < 1e-12,
                               "the two agree to " + Json::number_text(std::fabs(exact - b.without_rescue().fraction(x0, gens)))));

      oh::Workload& w = r.workload;
      w.duration = a("generation_time");
      w.core_energy = per_generation;
      w.samples_in = 0, w.bits_in = 0;
      w.samples_out = 0, w.bits_out = 0;
      w.erased_bits = 0;
      w.memory_bits = 1;          // the circuit itself: one bit of programme held
      w.digital_operations = 1;   // declared: one refresh of one bit a generation, the digital counterpart of holding it
      w.digital_memory_bits = 1;
      w.source = "living.escape";
      r.limits = {"two types only: working and lost, with one rate between them",
                  "the burden and the rescue are declared, not measured from the circuit",
                  "a holding cost, not a computation: the digital counterpart is declared as one refresh a generation",
                  "the implied burden is reported and does not replace the declared one"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 8. the bioelectric pattern ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.bioelectric";
    e.family = "living";
    e.substrate = "a ring of gap-junction-coupled non-neural cells";
    e.title = "A pattern of membrane potential held on a ring of cells";
    e.header = "substrates/living/include/physical_computing/living/bioelectric.hpp";
    e.model = "ch. 49's cubic cable: three resting potentials, a cubic ionic rate and gap-junction coupling, with "
              "the Goldman–Hodgkin–Katz resting potential beside it and the straight-forward Euler loop EC8 used";
    e.about = "Tissues hold patterns of membrane potential, and a pattern is a stored word if the walls between "
              "domains are pinned. The run writes a domain of depolarised cells, follows it, measures how much of it "
              "creeps away and when it is gone, and tests ch. 49's pinning bound — which as printed is empty for "
              "every parameter — against the threshold measured here.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 49", "Hodgkin and Katz 1949, Journal of Physiology 108, 37"};
    e.task = "a pattern of cells written and held";
    e.profile = "living.bioelectric";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"hyperpolarised", "the low resting potential", "mV", -65, -90, -40, false, false, "EC8's values"},
        {"threshold", "the middle root", "mV", -38, -60, -20, false, false, ""},
        {"depolarised", "the high resting potential", "mV", -15, -40, 0, false, false, ""},
        {"cubic_scale", "the ionic rate's scale g̃_eff", "mV⁻² per unit time", 1.2e-4, 1e-5, 1e-3, false, true, ""},
        {"coupling", "the gap-junction rate g̃_gj", "per unit time", 0.08, 0.001, 0.5, false, true, ""},
        {"cells", "cells in the ring", "", 20, 6, 60, true, false, ""},
        {"width", "cells written depolarised", "", 10, 2, 30, true, false, ""},
        {"duration", "time followed", "unit of time", 40, 1, 500, false, true, "EC8's own run is 40"},
        {"time_unit", "one unit of the model's time", "s", 1, 0.01, 100, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      lv::CubicCable cable;
      cable.hyperpolarised = a("hyperpolarised"), cable.threshold = a("threshold"), cable.depolarised = a("depolarised");
      cable.cubic_scale = a("cubic_scale"), cable.coupling = a("coupling"), cable.cells = a.count("cells"), cable.ring = true;
      const std::size_t width = std::min(a.count("width"), cable.cells >= 4 ? cable.cells - 2 : std::size_t{1});
      const auto start = cable.step_pattern(width);
      const auto after = cable.euler_run(start, a("duration"), 0.05);
      const double w0 = cable.domain_width(start), w1 = cable.domain_width(after);
      const double bound = lv::CubicCable::pinning_bound(cable.alpha());
      const double printed = lv::CubicCable::printed_pinning_bound(cable.alpha());
      const double horizon = cable.retention_horizon(w0);

      // When the domain is gone, scanned on a coarser step (the pattern's loss is slow).
      double lost_at = std::numeric_limits<double>::infinity(), before_loss = 0;
      std::vector<double> ts, widths;
      const auto scan = ld::geometric(std::max(1.0, a("duration")), 40 * std::max(1.0, a("duration")), 14);
      for (double t : scan) {
        const double wt = cable.domain_width(cable.run(start, t, 0.25));
        ts.push_back(t), widths.push_back(wt);
        if (std::isinf(lost_at) && wt <= 0) lost_at = t;
        if (std::isinf(lost_at)) before_loss = t;
      }

      lv::GhkMembrane membrane;

      Result r;
      r.summary = w1 > 0 ? "The written domain of " + ld::rounded(w0, 1) + " cells is " + ld::rounded(w1, 1) + " cells wide after " +
                               ld::rounded(a("duration"), 1) + " units of time" +
                               (std::isinf(lost_at) ? " and still stands at the end of the scan." : ", and is gone by " + ld::rounded(lost_at, 0) + ".")
                         : "The written domain is already gone.";
      r.values = {value("alpha", "the asymmetry α of the three roots", cable.alpha()),
                  value("gamma", "the relaxation rate Γ", cable.gamma(), "per unit time"),
                  value("epsilon", "the coupling in units of Γ", cable.epsilon()),
                  value("bound", "ch. 49's pinning bound at this α", bound),
                  value("printed_bound", "the printed reading of that bound", printed),
                  value("width_before", "the domain written", w0, "cells"),
                  value("width_after", "the domain after the run", w1, "cells"),
                  value("lost_at", "when the domain is gone", std::isinf(lost_at) ? -1 : lost_at, "unit of time"),
                  value("horizon", "ch. 49's retention horizon", horizon, "unit of time"),
                  value("resting", "the GHK resting potential of a cell", membrane.resting(), "mV")};

      std::vector<double> index, before, afterv;
      for (std::size_t i = 0; i < cable.cells; i++)
        index.push_back(static_cast<double>(i)), before.push_back(start[i]), afterv.push_back(after[i]);
      r.series.push_back(series("profile", "the potential around the ring, as written and after the run", "cell", "", index,
                                "potential", "mV", {"as written", "after the run"}, {before, afterv}));
      r.series.push_back(series("creep", "the domain's width as it creeps away", "time", "unit of time", ts, "width", "cells",
                                {"the domain"}, {widths}));
      r.series.back().log_x = true;

      r.claims.push_back(claim("ch49.printed_bound", "ch. 49's pinning bound as printed assures a pattern for some coupling",
                               "Huang 2026, ch. 49, eq. pinning", printed > 1e-8,
                               "the printed reading gives " + Json::number_text(printed) + " at α = " + ld::rounded(cable.alpha(), 4) +
                                   ": it is empty for every α, where the bound taken the other way round is " + ld::rounded(bound, 6)));
      r.claims.push_back(claim("ch49.retained", "the written pattern is retained at this coupling", "Huang 2026, ch. 49",
                               cable.pinning_assured() && w1 >= w0 - 1e-9,
                               "ε = " + ld::rounded(cable.epsilon(), 4) + " against the sufficient bound " + ld::rounded(bound, 4) +
                                   "; the domain went from " + ld::rounded(w0, 2) + " to " + ld::rounded(w1, 2) + " cells"));
      r.claims.push_back(undecided("ch49.horizon", "ch. 49's retention horizon is the time the pattern lasts",
                                   "Huang 2026, ch. 49", "the domain did not disappear within the scan, so the horizon is not tested"));
      if (std::isfinite(lost_at))
        r.claims.back() = claim("ch49.horizon", "ch. 49's retention horizon is the time the pattern lasts", "Huang 2026, ch. 49",
                                horizon > 0.67 * lost_at && horizon < 1.4 * lost_at,
                                "the horizon is " + ld::rounded(horizon, 0) + " and the domain is gone between " +
                                    ld::rounded(before_loss, 0) + " and " + ld::rounded(lost_at, 0) + " units of time");

      oh::Workload& w = r.workload;
      w.duration = a("duration") * a("time_unit");
      w.core_energy = -1;  // no metabolic model in the header: the profile declares the tissue's power
      w.samples_in = static_cast<double>(cable.cells), w.bits_in = static_cast<double>(cable.cells);
      w.samples_out = static_cast<double>(cable.cells), w.bits_out = static_cast<double>(cable.cells);
      w.erased_bits = static_cast<double>(cable.cells);
      w.memory_bits = static_cast<double>(cable.cells);
      w.digital_operations = static_cast<double>(cable.cells);  // one write a cell, the pattern's digital counterpart
      w.digital_memory_bits = static_cast<double>(cable.cells);
      w.source = "living.bioelectric";
      r.limits = {"one ring of cells, each a single potential: no ion species, pumps or channels in time",
                  "the pattern's loss is measured on the declared steps, not extrapolated",
                  "the tissue's metabolic power is declared in the profile, not computed by the simulator",
                  "the unit of time is declared: the header's rates are per unit time"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 9. the encapsulated sensor ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.biosensor";
    e.family = "living";
    e.substrate = "cells encapsulated in beads, read optically";
    e.title = "A whole-cell sensor: what binds its precision, and what it costs at the wall";
    e.header = "substrates/living/include/physical_computing/living/biosensor.hpp";
    e.model = "ch. 51's capsule — a diffusion delay R²/(π²D) and a reporter's maturation — with the joint "
              "Berg–Purcell, thermodynamic-uncertainty and reporter bound on the relative error, and the domain's own "
              "wall-plug account of the array";
    e.about = "An array of encapsulated cells reads a concentration. Three terms bound its relative error: the "
              "molecules that arrive, the free energy the cells spend, and the reporter's own counting noise. The run "
              "says which binds, where the bound stops meaning anything (fewer than one molecule a cell), and what "
              "the array costs at the wall against a declared digital node.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 51", "Berg and Purcell 1977, Biophysical Journal 20, 193"};
    e.task = "one concentration read at a declared error";
    e.profile = "living.biosensor";
    e.baseline = "digital.int8-45nm";
    e.rule = "averaging";
    e.params = {
        {"radius", "the capsule's radius", "m", 200e-6, 50e-6, 1e-3, false, true, ""},
        {"diffusivity", "the analyte's diffusivity", "m²/s", 1e-9, 1e-11, 1e-8, false, true, ""},
        {"maturation", "the reporter's maturation time", "s", 600, 60, 3600, false, true, ""},
        {"capsules", "capsules in the array", "", 1e4, 1, 1e7, true, true, ""},
        {"cells_per_capsule", "cells in a capsule", "", 1e3, 1, 1e6, true, true, ""},
        {"concentration", "the analyte's concentration", "mol/L", 1e-9, 1e-12, 1e-6, false, true, "a nanomolar is ch. 51's claim"},
        {"window", "the reading's window", "s", 3600, 60, 86400, false, true, "shorter than τ₉₀ is refused"},
        {"read_power", "the reader's power", "W", 1e-3, 1e-6, 1, false, true, "ch. 51's declared read-out"},
        {"duty", "the reader's duty cycle", "", 1, 0.01, 1, false, true, ""},
    };
    e.run = [](const Args& a) {
      lv::Ensemble ensemble;
      ensemble.capsule = {a("radius"), a("diffusivity"), 0.0, 1.0 / a("maturation")};
      ensemble.capsules = a("capsules"), ensemble.cells_per_capsule = a("cells_per_capsule");
      const double tau90 = ensemble.capsule.response_time();
      const double window = std::max(a("window"), 1.01 * tau90);
      const double conc = a("concentration") * 1e3 * ld::avogadro;  // mol/L to molecules a cubic metre
      const double error = ensemble.relative_error(conc, window);
      const double limit = ensemble.detection_limit(window);
      const double arrivals = ensemble.arrivals_per_cell(conc, window);
      const double floor = ensemble.one_molecule_floor(window);
      const double needed_atp = ensemble.atp_rate_for(1e-3, window);

      lv::SensingArray array;
      array.cells = ensemble.cells(), array.read_power = a("read_power"), array.duty = a("duty"), array.window = window;
      const double node = 70e-3;  // a declared always-on digital node (the header's own comparison)
      const auto account = array.account();

      Result r;
      r.summary = "At " + Json::number_text(a("concentration")) + " mol/L the array reads to a relative error of " +
                  ld::rounded(error, 5) + " in " + ld::rounded(window, 0) + " s, and costs " +
                  ld::rounded(array.wall_energy(), 4) + " J at the wall.";
      r.values = {value("tau90", "the capsule's response time τ₉₀", tau90, "s"),
                  value("diffusion", "its diffusion delay", ensemble.capsule.diffusion_time(), "s"),
                  value("error", "the relative error of the read", error),
                  value("arrival_term", "the arrivals' share of the variance", ensemble.arrival_term(conc, window)),
                  value("thermodynamic_term", "the free energy's share", ensemble.thermodynamic_term(window)),
                  value("reporter_term", "the reporter's share", ensemble.reporter_term(window)),
                  value("limit", "the concentration at which the error reaches one", limit / (1e3 * ld::avogadro), "mol/L"),
                  value("arrivals", "molecules reaching one cell in the window", arrivals),
                  value("core_power", "the cells' own metabolism", array.core_power(), "W"),
                  value("advantage", "the array's advantage against a declared 70 mW node", array.advantage_against(node)),
                  value("account_core_share", "the cells' share of the array's own wall-plug account", account.core_share()),
                  value("account_missing", "boundaries that account has no term for", static_cast<double>(account.missing().size()))};

      const auto cs = ld::geometric(1e-15, 1e-5, 40);
      std::vector<double> errs, arrival, reporter;
      for (double m : cs) {
        const double x = m * 1e3 * ld::avogadro;
        errs.push_back(ensemble.relative_error(x, window));
        arrival.push_back(ensemble.arrival_term(x, window)), reporter.push_back(ensemble.reporter_term(window));
      }
      r.series.push_back(series("error_by_concentration", "the error of the read, and the terms that bound it",
                                "concentration", "mol/L", cs, "relative error or term", "", {"the error", "arrivals", "the reporter"},
                                {errs, arrival, reporter}));
      auto& s1 = r.series.back();
      s1.log_x = true, s1.log_y = true;
      const auto windows = ld::geometric(1.01 * tau90, 1e5 * 1.01 * tau90, 40);
      std::vector<double> by_window;
      for (double t : windows) by_window.push_back(ensemble.relative_error(conc, t));
      r.series.push_back(series("error_by_window", "the error against the window the reader averages over", "window", "s",
                                windows, "relative error", "", {"the error"}, {by_window}));
      auto& s2 = r.series.back();
      s2.log_x = true, s2.log_y = true;

      r.claims.push_back(claim("ch51.subnanomolar", "the array reads at a nanomolar and below", "Huang 2026, ch. 51",
                               error < 1, "a relative error of " + ld::rounded(error, 6) + " at " + Json::number_text(a("concentration")) + " mol/L"));
      r.claims.push_back(claim("ch51.thermodynamics", "the free energy the cells spend never binds the precision",
                               "Huang 2026, ch. 51", needed_atp < 1e-6 * lv::AtpLedger{}.hydrolyses_per_second_at_rest(),
                               "a precision of 10⁻³ needs " + Json::number_text(needed_atp) + " hydrolyses a second a cell, against a resting " +
                                   Json::number_text(lv::AtpLedger{}.hydrolyses_per_second_at_rest())));
      r.claims.push_back(claim("ec14.advantage", "the array beats a digital node by 4200×", "Huang 2026, suite EC14",
                               array.advantage_against(node) > 4200 / 1.2 && array.advantage_against(node) < 4200 * 1.2,
                               ld::rounded(array.advantage_against(node), 1) + "× at a duty of " + Json::number_text(a("duty")) +
                                   "; 4200× leaves " + Json::number_text(array.allowed_read_power(node, 4200.0)) +
                                   " W for the whole read-out chain, less than the cells' own " + Json::number_text(array.core_power()) + " W"));
      r.claims.push_back(claim("ch51.bound_meaning", "the detection limit is a concentration at which molecules still reach the cells",
                               "Huang 2026, ch. 51", limit >= floor,
                               "at the limit a cell counts " + Json::number_text(ensemble.arrivals_per_cell(limit, window)) +
                                   " molecules, and one molecule needs " + Json::number_text(floor / (1e3 * ld::avogadro)) + " mol/L"));

      oh::Workload& w = r.workload;
      w.duration = window;
      w.core_energy = array.core_power() * window;  // the cells' metabolism over the read, from the header's account
      w.samples_in = 0, w.bits_in = 0;   // the analyte is the input: nothing is written into the substrate
      w.samples_out = 1;
      w.bits_out = std::max(0.0, std::log2(1 / std::max(error, 1e-12)));
      w.erased_bits = 0;
      w.memory_bits = w.bits_out;
      w.run_error = error;
      w.precision = error;
      w.digital_operations = 1;   // one conversion and compare on a digital sensor node
      w.digital_memory_bits = 16;
      w.source = "living.biosensor";
      r.limits = {"a bound, not a simulation: the three terms are added as independent sources, as the theorem adds them",
                  "a window shorter than τ₉₀ is refused, so the run lengthens it and says so",
                  "the reader's power is a parameter here and is declared again in the profile's control stage",
                  "the array's own account books five boundaries it has no term for, and says so"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 10. Physarum --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.physarum";
    e.family = "living";
    e.substrate = "Physarum polycephalum on an agar plate";
    e.title = "A slime mould's tubes finding a network between food sources";
    e.header = "substrates/living/include/physical_computing/living/physarum.hpp";
    e.model = "Tero, Kobayashi and Nakagaki's (2007) adaptation of tube conductance on a Kirchhoff network (physis's "
              "adaptive network), with the foraging protocol of Tero et al. (2010) and EC9's own graph and cut";
    e.about = "The organism thickens the tubes that carry flow and lets the others wither, so the network it keeps is "
              "a solution. The run forages between food sources on a plate, compares what it keeps with the minimum "
              "spanning tree and the minimum Steiner tree, and books the whole plate at the wall plug against ch. 52's "
              "figure for a digital shortest-path solve.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 52", "Tero, Kobayashi and Nakagaki 2007, Journal of Theoretical Biology 244, 553",
                 "Tero et al. 2010, Science 327, 439"};
    e.task = "a network joining six food sources";
    e.profile = "living.physarum";
    e.baseline = "digital.fp32-45nm";
    e.rule = "none";
    e.params = {
        {"current", "the flux between food sources I₀", "", 0.3, 0.01, 10, false, true, "low flux gives a tree, high flux loops"},
        {"mu", "the adaptation's exponent µ", "", 1.8, 0.5, 3, false, false, ""},
        {"duration", "remodelling times run", "1/γ", 100, 10, 300, false, true, ""},
        {"step", "step of the integrator", "1/γ", 0.1, 0.02, 0.5, false, true, ""},
        {"seed", "seed of the loads' order", "", 9, 1, 1e6, true, false, ""},
        {"tube_radius", "a tube's radius", "m", 50e-6, 1e-5, 2e-4, false, true, "ch. 52's declared scales"},
        {"remodelling", "one remodelling time", "s", 1e3, 10, 1e5, false, true, ""},
    };
    e.run = [](const Args& a) {
      const std::size_t side = 7;             // the check's plate; the food sources below are its vertices
      const auto edges = lv::plate_lattice(side);
      const std::size_t n = side * side;
      const std::vector<std::size_t> food{1, side + 5, 3 * side + 3, 5 * side, 6 * side + 4, 4 * side + 6};
      const auto net = lv::forage(n, edges, food, a("current"), a("mu"), a("duration"), a("step"), static_cast<std::uint64_t>(a("seed")));

      lv::PhysarumScales scales;
      scales.tube_radius = a("tube_radius"), scales.remodelling_time = a("remodelling");
      lv::Physarum plate(n, edges, pdd::saturating_response(a("mu")), 1.0, scales);
      plate.network().set_source_sink(food.front(), food.back(), a("current"));
      plate.network().run(a("duration"), a("step"));
      const double power = plate.hydraulic_power();
      const auto account = plate.wallplug(a("duration"));
      const double digital = 1e-6;  // ch. 52's declared figure for a digital shortest-path solve
      const double ratio = digital / std::max(account.total(), 1e-300);

      const auto ec9 = lv::run_ec9(true, true);
      lv::Physarum rested(8, lv::ec9_edges(), pdd::saturating_response(1.4), 0.5);
      rested.network().set_source_sink(0, 7, 1.0);
      rested.network().run(100.0, 0.05);
      const double share_at_rest = rested.path_share({0, 1, 2});

      Result r;
      r.summary = "The organism keeps " + std::to_string(net.kept.size()) + " tubes of length " + ld::rounded(net.cost, 3) +
                  ", against a Steiner tree of " + ld::rounded(net.steiner, 3) + ", and the plate costs " +
                  ld::rounded(account.total(), 1) + " J at the wall against " + Json::number_text(digital) + " J for a digital solve.";
      r.values = {value("kept", "tubes kept", static_cast<double>(net.kept.size())),
                  value("cost", "their total length", net.cost),
                  value("steiner", "the minimum Steiner tree", net.steiner),
                  value("mst", "the food sources' minimum spanning tree", net.mst),
                  value("transport", "mean distance through the network, in units of the lattice's", net.transport),
                  value("fault_tolerance", "the share of tubes whose loss leaves the food joined", net.fault_tolerance),
                  value("hydraulic_power", "the streaming's hydraulic power", power, "W"),
                  value("wall_energy", "the plate's energy over the run", account.total(), "J"),
                  value("core_share", "the organism's own work as a share of it", account.core_share()),
                  value("ratio", "the digital solve's energy over the plate's", ratio)};

      std::vector<double> rank, conductivity;
      auto cond = plate.network().conductivity();
      std::sort(cond.begin(), cond.end(), std::greater<double>());
      for (std::size_t i = 0; i < cond.size(); i++) rank.push_back(static_cast<double>(i + 1)), conductivity.push_back(std::max(cond[i], 1e-12));
      r.series.push_back(series("tubes", "the tubes' conductance, largest first", "tube", "", rank, "conductance", "",
                                {"after the run"}, {conductivity}));
      r.series.back().log_y = true;
      r.series.push_back(series("lengths", "what the organism keeps against the two benchmarks", "network", "", {1, 2, 3},
                                "total length", "", {"length"}, {{net.cost, net.mst, net.steiner}}));
      auto& sb = r.series.back();
      sb.kind = "bars", sb.note = "1 the tubes kept, 2 the minimum spanning tree of the food sources, 3 the minimum Steiner tree";

      r.claims.push_back(claim("ch52.network", "the organism's network joins the food sources and is no shorter than the Steiner tree",
                               "Huang 2026, ch. 52", net.joined && net.cost >= net.steiner - 1e-9,
                               std::string(net.joined ? "joined" : "not joined") + ", length " + ld::rounded(net.cost, 4) +
                                   " against the Steiner tree's " + ld::rounded(net.steiner, 4)));
      r.claims.push_back(claim("ec9.share", "EC9's corridor carries 0.9625 of the flux at rest", "Huang 2026, suite EC9",
                               std::fabs(share_at_rest - 0.962505) < 5e-4,
                               "at rest the corridor carries " + ld::rounded(share_at_rest, 6) +
                                   "; EC9's printed 0.962505 comes from its forward-Euler loop, which this run reproduces as " +
                                   ld::rounded(ec9.share_a_before, 6)));
      r.claims.push_back(claim("ch52.energy", "the organism solves the problem for less energy than a processor",
                               "Huang 2026, ch. 52", ratio > 1,
                               "the plate costs " + ld::rounded(account.total(), 1) + " J against the declared " + Json::number_text(digital) +
                                   " J: a ratio of " + Json::number_text(ratio) + ", and the organism's own work is only " +
                                   Json::number_text(account.core_share()) + " of the plate's energy"));

      oh::Workload& w = r.workload;
      w.duration = a("duration") * a("remodelling");
      w.core_energy = power * w.duration;
      w.delivered_power = power;  // the metabolism that drives the streaming; its efficiency is in the profile
      w.samples_in = static_cast<double>(food.size()), w.bits_in = static_cast<double>(food.size()) * std::ceil(std::log2(static_cast<double>(n)));
      w.samples_out = static_cast<double>(edges.size()), w.bits_out = static_cast<double>(edges.size());  // one bit a tube, read from an image
      w.erased_bits = 0;
      w.memory_bits = 32 * static_cast<double>(edges.size());
      w.digital_operations = static_cast<double>(edges.size()) * std::ceil(std::log2(static_cast<double>(n)));  // Dijkstra, O(E log V)
      w.digital_memory_bits = 32 * static_cast<double>(n);
      w.source = "living.physarum, seed " + Json::number_text(a("seed"));
      r.limits = {"a lattice of tubes with declared scales: no growth, no chemotaxis and no light",
                  "the food sources are fixed, and the plate is the check's 7 × 7",
                  "the consumables (agar and oats) are missing from the header's own account and declared in the profile",
                  "ch. 52's digital figure of 10⁻⁶ J is declared, not measured here"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 11. the leaf --------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.stomata";
    e.family = "living";
    e.substrate = "the stomata of a leaf on its veins";
    e.title = "A leaf solving for carbon against water, stoma by stoma";
    e.header = "substrates/living/include/physical_computing/living/stomata.hpp";
    e.model = "Cowan and Farquhar's (1977) optimum with a linear demand patch, coupled through the veins as a "
              "Kirchhoff network (physis's conductance network), the guard cells following a local gradient rule";
    e.about = "Each stoma opens on what it senses, and the veins couple them because water drawn at one place lowers "
              "the potential at another. The run finds the uncoupled optimum, the centralised optimum of the whole "
              "leaf, and what the local rule reaches, and reports the drawdown and the gain from telling the sunlit "
              "and shaded halves apart. It is a distributed optimisation carried out by a plant.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 52", "Cowan and Farquhar 1977, Symposia of the Society for Experimental Biology 31, 471"};
    e.task = "the conductances of a leaf's areoles";
    e.profile = "living.stomata";
    e.baseline = "digital.fp32-45nm";
    e.rule = "none";
    e.params = {
        {"lambda", "the price of water λ", "mol CO₂ per mol H₂O", 0.0018, 1e-4, 0.01, false, true, ""},
        {"deficit", "the air's water deficit D", "mol/mol", 0.015, 0.002, 0.06, false, true, ""},
        {"a_max", "the sunlit patch's capacity", "mol m⁻² s⁻¹", 25e-6, 5e-6, 50e-6, false, true, "the shaded half is given half of it"},
        {"k_m", "the demand's curvature k_m", "mol/mol", 0.12, 0.02, 0.5, false, true, ""},
        {"kappa", "the price of hydraulic dissipation κ", "", 3e-9, 0, 3e-9, false, false, "the check's value; zero is the uncoupled leaf, and a higher price makes the whole leaf's Newton solve diverge"},
        {"rows", "areoles across", "", 6, 2, 10, true, false, ""},
        {"cols", "areoles along", "", 6, 2, 10, true, false, ""},
        {"duration", "response times run", "τ", 40, 5, 120, false, false, ""},
        {"time_unit", "one response time τ", "s", 600, 60, 3600, false, true, ""},
    };
    e.run = [](const Args& a) {
      const std::size_t rows = a.count("rows"), cols = a.count("cols");
      auto lattice = lv::leaf_lattice(rows, cols, 2.5e-13, 2.5e-12);
      std::vector<lv::Areole> areoles(rows * cols + 1);
      areoles.back().area = 0;
      for (std::size_t v = 0; v < rows * cols; v++) {
        areoles[v].patch.a_max = (v % cols < cols / 2) ? a("a_max") : 0.5 * a("a_max");
        areoles[v].patch.k_m = a("k_m"), areoles[v].deficit = a("deficit");
      }
      lv::HydraulicLeaf leaf(lattice.first, lattice.second, areoles, a("lambda"), a("kappa"));
      leaf.set_response_time(a("time_unit"));
      const double tau = leaf.response_time();
      const auto g0 = leaf.uncoupled_optimum();
      const auto opt = leaf.centralised_optimum(g0);
      std::vector<double> trace;
      const auto local = leaf.run(g0, a("duration") * tau, 0.1 * tau, 1e-3, nullptr, &trace);
      double worst = 0;
      for (std::size_t v : leaf.variables()) worst = std::max(worst, std::fabs(local[v] / opt[v] - 1.0));
      bool rising = true;
      for (std::size_t k = 1; k < trace.size(); k++) rising = rising && trace[k] >= trace[k - 1] - 1e-15 * std::fabs(trace[k]);
      const auto draw = leaf.drawdown(opt);
      const auto flux = leaf.transpiration(opt);
      double deepest = 0, total_e = 0, area = 0;
      for (std::size_t v : leaf.variables()) deepest = std::max(deepest, draw[v]), total_e += flux[v], area += leaf.areoles()[v].area;
      const double phi = leaf.objective(opt), uniform = leaf.best_uniform_objective(), uncoupled = leaf.objective(g0);

      Result r;
      r.summary = "The guard cells' local rule reaches the whole leaf's optimum to " + Json::number_text(worst) +
                  " relative, at a drawdown of " + ld::rounded(deepest / 1e6, 3) + " MPa.";
      r.values = {value("phi", "carbon gain net of water's price", phi, "mol CO₂ s⁻¹"),
                  value("uniform", "the best one conductance everywhere can do", uniform, "mol CO₂ s⁻¹"),
                  value("uncoupled", "what each stoma alone would do", uncoupled, "mol CO₂ s⁻¹"),
                  value("gain", "the gain over the best uniform opening", phi / uniform - 1),
                  value("worst", "the local rule's worst relative distance from the optimum", worst),
                  value("drawdown", "the deepest water potential drawn", deepest / 1e6, "MPa"),
                  value("transpiration", "the leaf's transpiration", total_e, "mol H₂O s⁻¹"),
                  value("stomata", "areoles that open", static_cast<double>(leaf.variables().size()))};

      std::vector<double> steps;
      for (std::size_t k = 0; k < trace.size(); k++) steps.push_back(static_cast<double>(k) * 0.1);
      r.series.push_back(series("objective", "the leaf's objective under the local rule", "time", "τ", steps,
                                "carbon gain net of water", "mol CO₂ s⁻¹", {"Φ"}, {trace}));
      const auto deficits = ld::geometric(0.002, 0.06, 40);
      std::vector<double> conductances;
      lv::LinearDemandPatch patch;
      patch.a_max = a("a_max"), patch.k_m = a("k_m");
      for (double d : deficits) conductances.push_back(lv::optimal_conductance(patch, a("lambda"), d));
      r.series.push_back(series("by_deficit", "the optimal opening against the air's dryness", "deficit D", "mol/mol", deficits,
                                "conductance", "mol m⁻² s⁻¹", {"the sunlit patch"}, {conductances}));
      r.series.back().log_x = true;

      Field f;
      f.id = "openings", f.title = "the conductance of each areole at the optimum", f.unit = "mol m⁻² s⁻¹";
      f.rows = rows, f.cols = cols;
      for (std::size_t v = 0; v < rows * cols; v++) f.values.push_back(opt[v]);
      f.note = "the left half is sunlit, the right half shaded at half the capacity";
      r.fields.push_back(f);

      r.claims.push_back(claim("ch52.local", "the guard cells' local rule reaches the whole leaf's optimum",
                               "Huang 2026, ch. 52", worst < 1e-6,
                               "worst relative distance " + Json::number_text(worst) + " after " + ld::rounded(a("duration"), 0) + " response times"));
      r.claims.push_back(claim("ch52.monotone", "the leaf's objective never falls under that rule", "Huang 2026, ch. 52", rising,
                               std::to_string(trace.size()) + " steps, each at least the one before"));
      r.claims.push_back(claim("ch52.heterogeneity", "telling the patches apart gains over the best uniform opening",
                               "Huang 2026, ch. 52", phi > uniform && phi > uncoupled,
                               "a gain of " + ld::rounded(100 * (phi / uniform - 1), 4) + "% over the best uniform opening and " +
                                   ld::rounded(100 * (phi / uncoupled - 1), 4) + "% over the uncoupled optima"));

      oh::Workload& w = r.workload;
      const double vars = static_cast<double>(leaf.variables().size());
      w.duration = a("duration") * tau;
      w.core_energy = -1;              // the guard cells' metabolism is not modelled: the profile declares the leaf's power
      w.delivered_power = total_e * ld::water_latent_heat;  // the water the leaf evaporates, at its latent heat
      w.samples_in = vars, w.bits_in = 8 * vars;    // each areole senses its own deficit
      w.samples_out = vars, w.bits_out = 8 * vars;  // and sets its own opening
      w.erased_bits = 0;
      w.memory_bits = 32 * vars;
      w.digital_operations = static_cast<double>(trace.size()) * vars * 10;  // the same rule on a processor: ten operations an areole a step
      w.digital_memory_bits = 32 * vars;
      w.source = "living.stomata";
      r.limits = {"a linear demand patch, not a photosynthesis model; the electron-transport leaf is not run here",
                  "the hydraulics are a Kirchhoff network with a quadratic price on dissipation",
                  "the water evaporated is booked at the drive as its latent heat, which the Sun supplies",
                  "the leaf's own metabolic power is declared in the profile, not computed"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 12. the bank of chemostats ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.microcosm";
    e.family = "living";
    e.substrate = "a bank of microbial chemostats";
    e.title = "Microbial communities as a reservoir, against their linear twin and a delay line";
    e.header = "substrates/living/include/physical_computing/living/microcosm.hpp";
    e.model = "chemostats of a consumer on a substrate (Monod kinetics) at different dilution rates, driven by the "
              "input's modulation of the inflow, with tyche's ridge readout and its comparison against a linear twin "
              "and a tapped delay line";
    e.about = "A bank of vessels at different dilution rates is a reservoir: each holds the input's history for a "
              "different time. The run drives the bank and its linear twin with the same input, fits a readout on "
              "part of the record and tests it on the rest, and reports the comparison on NARMA10, NARMA2 and the "
              "input's square beside the bank's memory capacity.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 55", "Jaeger 2001, GMD Report 148",
                 "Fussmann et al. 2000, Science 290, 1358"};
    e.task = "NARMA2, NARMA10 and the input's square";
    e.profile = "living.microcosm";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"vessels", "vessels in the bank", "", 8, 2, 16, true, false, ""},
        {"d_min", "the lowest dilution rate", "1/hold", 0.1, 0.02, 0.5, false, false, ""},
        {"d_max", "the highest", "1/hold", 0.7, 0.3, 1.5, false, false, ""},
        {"s0", "the inflow's substrate", "", 5, 1, 20, false, false, ""},
        {"depth", "the input's modulation", "", 0.5, 0.05, 2, false, false, ""},
        {"hold", "each input held", "days", 1, 0.1, 10, false, true, ""},
        {"inputs", "inputs driven", "", 1200, 300, 3000, true, false, ""},
        {"noise", "relative observation noise", "", 0, 0, 0.2, false, false, ""},
        {"seed", "seed of the input and the noise", "", 9, 1, 1e6, true, false, ""},
        {"step", "step of the integrator", "hold", 0.05, 0.01, 0.2, false, true, ""},
    };
    e.run = [](const Args& a) {
      lv::ChemostatBank bank(a.count("vessels"), a("d_min"), a("d_max"), a("s0"), a("depth"), a("hold"));
      if (a("noise") > 0) bank.set_observation_noise(a("noise"), static_cast<std::uint64_t>(a("seed")));
      calx::random::Stream r0(5, 54, static_cast<std::uint64_t>(a("seed")), 0);
      std::vector<double> u(a.count("inputs"));
      for (auto& x : u) x = 0.5 * r0.uniform();
      const auto X = bank.drive(u, false, a("step")), XL = bank.drive(u, true, a("step"));
      const tl::Split split{u.size() / 12, 2 * u.size() / 3};
      const auto n10 = tl::narma(u, 10), n2 = tl::narma(u, 2);
      std::vector<double> square(u.size());
      for (std::size_t t = 0; t < u.size(); t++) square[t] = u[t] * u[t];
      const auto c10 = tl::compare(X, XL, u, n10.y, split, 16);
      const auto c2 = tl::compare(X, XL, u, n2.y, split, 16);
      const auto cs = tl::compare(X, XL, u, square, split, 16);
      const auto mc = tl::memory_capacity(X, u, split, 10);
      const auto mcd = tl::memory_capacity(tl::tapped_delay(u, 16), u, split, 10);

      Result r;
      r.summary = "On NARMA2 the bank reaches " + ld::rounded(c2.system, 4) + " against the better baseline's " +
                  ld::rounded(c2.best_baseline(), 4) + "; on NARMA10 it reaches " + ld::rounded(c10.system, 4) +
                  " against " + ld::rounded(c10.best_baseline(), 4) + ".";
      r.values = {value("narma2", "NARMA2, the bank's held-out error", c2.system),
                  value("narma2_best", "the better baseline on it", c2.best_baseline()),
                  value("narma10", "NARMA10, the bank's error", c10.system),
                  value("narma10_best", "the better baseline on it", c10.best_baseline()),
                  value("square", "the input's square, the bank's error", cs.system),
                  value("square_best", "the better baseline on it", cs.best_baseline()),
                  value("memory", "the bank's memory capacity", mc.total),
                  value("memory_delay", "a delay line's", mcd.total)};

      r.series.push_back(series("tasks", "held-out error on three tasks: the bank, its linear twin and a delay line",
                                "task", "", {1, 2, 3}, "NRMSE", "", {"the bank", "its linear twin", "a delay line"},
                                {{c2.system, c10.system, cs.system},
                                 {c2.linear_twin, c10.linear_twin, cs.linear_twin},
                                 {c2.delay_line, c10.delay_line, cs.delay_line}}));
      auto& sb = r.series.back();
      sb.kind = "bars", sb.note = "1 NARMA2, 2 NARMA10, 3 the input's square";
      std::vector<double> delays, by_delay, delay_line;
      for (std::size_t k = 0; k < mc.by_delay.size(); k++)
        delays.push_back(static_cast<double>(k + 1)), by_delay.push_back(mc.by_delay[k]),
            delay_line.push_back(k < mcd.by_delay.size() ? mcd.by_delay[k] : 0.0);
      r.series.push_back(series("memory", "how much of each past input the bank still holds", "delay", "inputs", delays,
                                "fraction recovered", "", {"the bank", "a delay line"}, {by_delay, delay_line}));

      r.claims.push_back(claim("ch55.narma10", "the bank computes NARMA10 better than a delay line of the same inputs",
                               "Huang 2026, ch. 55", n10.bounded && c10.system_wins(),
                               ld::rounded(c10.system, 4) + " against the delay line's " + ld::rounded(c10.delay_line, 4) +
                                   " and the linear twin's " + ld::rounded(c10.linear_twin, 4)));
      r.claims.push_back(claim("ch55.nonlinear", "it beats both baselines where the task is a short nonlinearity",
                               "Huang 2026, ch. 55", c2.system_wins() && cs.system_wins(),
                               "NARMA2 " + ld::rounded(c2.system, 4) + " against " + ld::rounded(c2.best_baseline(), 4) +
                                   "; the square " + ld::rounded(cs.system, 4) + " against " + ld::rounded(cs.best_baseline(), 4)));
      r.claims.push_back(claim("ch55.memory", "its memory reaches as far back as a delay line's", "Huang 2026, ch. 55",
                               mc.total >= mcd.total, ld::rounded(mc.total, 3) + " against " + ld::rounded(mcd.total, 3)));

      oh::Workload& w = r.workload;
      const double vessels = static_cast<double>(a.count("vessels"));
      w.duration = a("hold") * 86400;  // one input held, in seconds (the header's declared time scale)
      w.core_energy = -1;              // no metabolic model: the profile declares the bank's power
      w.samples_in = 1, w.bits_in = 8;
      w.samples_out = 2 * vessels, w.bits_out = 8 * 2 * vessels;
      w.erased_bits = 0;
      w.memory_bits = 32 * 2 * vessels;  // the readout's weights, read once an input
      w.run_error = c2.system;
      w.digital_operations = 12 * 2 * vessels;  // NARMA's recurrence and the readout, about twelve operations a state
      w.digital_memory_bits = 2 * 32 * 2 * vessels;
      w.source = "living.microcosm, seed " + Json::number_text(a("seed"));
      r.limits = {"two species in each vessel, no light and no temperature: the pumps and lighting are not modelled",
                  "the readout is fitted and tested on one record, and the task is NARMA2 for the workload's error",
                  "the bank's metabolic and plant power is declared in the profile, not computed by the simulator"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- 13. the mycelium ----------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "living.mycelium";
    e.family = "living";
    e.substrate = "a cord-forming fungal colony";
    e.title = "A colony pruned by use, the spikes that cross it and its memristance";
    e.header = "substrates/living/include/physical_computing/living/mycelium.hpp";
    e.model = "a colony grown on a lattice by a keyed walk with branching and fusion, pruned by the same adaptive "
              "conductance law as Physarum, with FitzHugh–Nagumo excitability on its cords and a volatile memristor "
              "for the electrical reading (Adamatzky's measurements as the declared model)";
    e.about = "A fungal colony grows, then keeps the cords that carry flow between its inoculum and its baits. The "
              "run grows one, prunes it, checks that the cords kept join every bait and cost no less than the Steiner "
              "tree, sends a spike from the centre and tests whether arrival times follow the graph's distances, and "
              "measures how the memristor's pinched loop shrinks as the drive quickens.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 53", "Adamatzky 2018, Biosystems 171, 1",
                 "Fricker et al. 2017, in The Fungal Community"};
    e.task = "a network joining an inoculum to four baits";
    e.profile = "living.mycelium";
    e.baseline = "digital.fp32-45nm";
    e.rule = "none";
    e.params = {
        {"side", "the lattice's side", "", 21, 9, 31, true, false, ""},
        {"steps", "steps of growth", "", 60, 20, 200, true, false, ""},
        {"p_turn", "the chance a tip turns", "", 0.15, 0, 0.5, false, false, ""},
        {"p_branch", "the chance a tip branches", "", 0.12, 0, 0.5, false, false, ""},
        {"mu", "the pruning exponent µ", "", 1.8, 0.5, 3, false, false, ""},
        {"duration", "remodelling times pruned", "1/γ", 100, 10, 200, false, true, ""},
        {"step", "step of the integrator", "1/γ", 0.1, 0.05, 0.5, false, true, ""},
        {"epsilon", "the excitability's ε", "", 0.02, 0.005, 0.1, false, true, ""},
        {"omega", "the memristor's drive frequency", "rad/s", 1, 0.01, 100, false, true, ""},
        {"seed", "seed of the growth", "", 4, 1, 1e6, true, false, ""},
    };
    e.run = [](const Args& a) {
      const std::size_t side = a.count("side");
      const auto colony = lv::grow_mycelium(side, a.count("steps"), a("p_turn"), a("p_branch"), static_cast<std::uint64_t>(a("seed")));
      auto graph = colony.graph();
      const auto& edges = graph.first;
      const auto& index = graph.second;
      const std::size_t centre = (side / 2) * side + side / 2;

      std::vector<std::size_t> baits;
      for (int q = 0; q < 4; q++) {  // the vertex reached farthest from the inoculum in each quadrant
        std::size_t best = centre;
        long far = -1;
        for (std::size_t v : colony.vertices) {
          const long row = static_cast<long>(v / side) - static_cast<long>(side / 2), col = static_cast<long>(v % side) - static_cast<long>(side / 2);
          if ((row < 0) * 2 + (col < 0) != q) continue;
          if (std::labs(row) + std::labs(col) > far) far = std::labs(row) + std::labs(col), best = v;
        }
        if (best != centre) baits.push_back(best);
      }
      std::vector<std::size_t> terminals{index.at(centre)};
      for (std::size_t b : baits) terminals.push_back(index.at(b));
      const double steiner = lv::steiner_tree_length(colony.vertices.size(), edges, terminals);
      const auto pruned = lv::prune_by_use(colony, centre, baits, a("mu"), a("duration"), a("step"));
      const auto kept = pruned.active_edges();
      double cost = 0;
      for (std::size_t k : kept) cost += edges[k].length;
      const bool joined = lv::joins(colony.vertices.size(), edges, kept, terminals);

      lv::FitzHughNagumoUnit unit;
      unit.epsilon = a("epsilon");
      std::vector<std::tuple<std::size_t, std::size_t, double>> cords;
      for (const auto& edge : edges) cords.push_back({edge.a, edge.b, 50.0});
      lv::ExcitableNetwork excitable(colony.vertices.size(), cords, unit);
      const std::size_t root = index.at(centre);
      excitable.v()[root] = 2.0;
      excitable.clamp(root, 2.0);
      const auto arrivals = excitable.arrivals(10.0, 0.004, 0.0);
      mcb::WeightedAdjacency adjacency(colony.vertices.size());
      for (const auto& edge : edges) adjacency[edge.a].push_back({edge.b, 1.0}), adjacency[edge.b].push_back({edge.a, 1.0});
      const auto paths = mcb::dijkstra(adjacency, root);
      double sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0, count = 0;
      std::vector<double> distance_of, arrival_of;
      for (std::size_t v = 0; v < arrivals.size(); v++) {
        if (std::isnan(arrivals[v]) || v == root) continue;
        const double x = paths.distance[v], y = arrivals[v];
        sx += x, sy += y, sxx += x * x, sxy += x * y, syy += y * y, count += 1;
        distance_of.push_back(x), arrival_of.push_back(y);
      }
      const double cov = sxy / count - sx * sy / (count * count), vx = sxx / count - sx * sx / (count * count),
                   vy = syy / count - sy * sy / (count * count);
      const double r2 = (vx > 0 && vy > 0) ? cov * cov / (vx * vy) : 0.0;
      const double reached = (count + 1) / static_cast<double>(arrivals.size());

      lv::VolatileMemristor memristor;
      const auto loop_here = memristor.loop(1.0, a("omega"));
      const auto loop_faster = memristor.loop(1.0, 10 * a("omega"));

      Result r;
      r.summary = "The colony of " + std::to_string(colony.vertices.size()) + " vertices keeps " + std::to_string(kept.size()) +
                  " of its " + std::to_string(edges.size()) + " cords, of length " + ld::rounded(cost, 2) +
                  " against the Steiner tree's " + ld::rounded(steiner, 2) + ".";
      r.values = {value("vertices", "lattice vertices reached", static_cast<double>(colony.vertices.size())),
                  value("hyphae", "cords grown", static_cast<double>(edges.size())),
                  value("fusions", "fusions, each a loop", static_cast<double>(colony.fusions)),
                  value("kept", "cords kept after pruning", static_cast<double>(kept.size())),
                  value("cost", "their total length", cost),
                  value("steiner", "the minimum Steiner tree of the baits", steiner),
                  value("loops_kept", "loops among the cords kept", static_cast<double>(pruned.cycle_rank(kept))),
                  value("reached", "the share of the colony a spike reaches", reached),
                  value("r2", "arrival times against graph distance, R²", r2),
                  value("lobe", "the memristor's lobe at this frequency", loop_here.lobe)};

      r.series.push_back(series("spikes", "when the spike arrives, against the distance through the cords", "distance", "cords",
                                distance_of, "arrival", "time", {"a vertex"}, {arrival_of}));
      r.series.back().kind = "points";
      const auto omegas = ld::geometric(0.01, 100, 20);
      std::vector<double> lobes;
      for (double om : omegas) lobes.push_back(memristor.loop(1.0, om, 8, 800).lobe);
      r.series.push_back(series("memristance", "the pinched loop's lobe as the drive quickens", "frequency", "rad/s", omegas,
                                "lobe", "", {"the memristor"}, {lobes}));
      auto& sm = r.series.back();
      sm.log_x = true, sm.log_y = true;

      Field f;
      f.id = "colony", f.title = "the colony on its lattice: grown, and the cords kept", f.unit = "";
      f.rows = side, f.cols = side;
      f.values.assign(side * side, 0.0);
      for (std::size_t v : colony.vertices) f.values[v] = 1.0;
      for (std::size_t k : kept) {
        f.values[colony.vertices[edges[k].a]] = 2.0;
        f.values[colony.vertices[edges[k].b]] = 2.0;
      }
      f.values[centre] = 3.0;
      for (std::size_t b : baits) f.values[b] = 3.0;
      f.note = "0 bare, 1 grown, 2 on a cord kept, 3 the inoculum and the baits";
      r.fields.push_back(f);

      r.claims.push_back(claim("ch53.pruning", "the cords kept join every bait and cost no less than the Steiner tree",
                               "Huang 2026, ch. 53", joined && cost >= steiner - 1e-9,
                               std::string(joined ? "joined" : "not joined") + ", length " + ld::rounded(cost, 4) +
                                   " against " + ld::rounded(steiner, 4) + ", with " + std::to_string(pruned.cycle_rank(kept)) +
                                   " loops of the colony's " + std::to_string(colony.cycle_rank())));
      r.claims.push_back(claim("ch53.spikes", "spikes travel at a speed, so arrival times follow the distance through the cords",
                               "Huang 2026, ch. 53", r2 > 0.9 && reached > 0.95,
                               "R² = " + ld::rounded(r2, 4) + " over " + ld::rounded(100 * reached, 1) + "% of the colony"));
      r.claims.push_back(claim("ch53.memristance", "the pinched loop shrinks as the drive quickens", "Huang 2026, ch. 53",
                               loop_faster.lobe < loop_here.lobe,
                               ld::rounded(loop_here.lobe, 6) + " at " + Json::number_text(a("omega")) + " rad/s against " +
                                   ld::rounded(loop_faster.lobe, 6) + " ten times faster"));

      oh::Workload& w = r.workload;
      w.duration = a("duration") * 86400;  // the colony's declared time scale: growth and pruning over days
      w.core_energy = -1;                  // no metabolic model: the profile declares the colony's power
      w.samples_in = static_cast<double>(baits.size() + 1);
      w.bits_in = static_cast<double>(baits.size() + 1) * std::ceil(std::log2(static_cast<double>(std::max<std::size_t>(colony.vertices.size(), 2))));
      w.samples_out = static_cast<double>(edges.size()), w.bits_out = static_cast<double>(edges.size());
      w.erased_bits = 0;
      w.memory_bits = 32 * static_cast<double>(edges.size());
      w.digital_operations = static_cast<double>(edges.size()) *
                             std::ceil(std::log2(static_cast<double>(std::max<std::size_t>(colony.vertices.size(), 2))));  // Dijkstra, O(E log V)
      w.digital_memory_bits = 32 * static_cast<double>(colony.vertices.size());
      w.source = "living.mycelium, seed " + Json::number_text(a("seed"));
      r.limits = {"growth on a lattice with declared probabilities: no nutrients, no competition and no three dimensions",
                  "the spikes are FitzHugh–Nagumo units on the cords, not measured potentials",
                  "the memristor's parameters are declared, and its loop is one sinusoid at one amplitude",
                  "the colony's metabolic power is declared in the profile, not computed by the simulator"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
