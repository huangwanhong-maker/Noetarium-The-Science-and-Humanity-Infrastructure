// Checks of the energy of a verified result with every overhead (overheads.hpp).
//
// - The floors: k_B T ln 2 = 2.870979 × 10⁻²¹ J at 300 K; an 8-bit conversion's 8 k_B T · 1.5 · 4⁸ = 3.2575 × 10⁻¹⁵ J;
//   the shot-noise floor of 8 bits at 1550 nm, 98,304 photons; Carnot's 74 J to lift 1 J from 4 K to 300 K.
// - The repetitions: ⌈(σ/τ)²⌉ for averaging (9 for σ = 3τ, 7 for σ = 2.5τ, 1 for σ ≤ τ), ⌈ln δ / ln(1 − p)⌉ for
//   success (7 for p = 1/2 at 99%), never fewer than one.
// - A worked account, every stage summed by hand: PUE on the electrical stages and not on consumables or embodied
//   energy, repetitions on the per-run stages and not on calibration or verification, idle energy (1 − u)/u of the
//   active time, embodied energy over the results of a lifetime, the cold stage's heat lifted at a fraction of Carnot.
// - A stage with nothing declared is missing, a stage declared zero keeps its reason, a declared energy below its
//   floor is a fault.
// - Proposition 1: on 300 random profiles of up to eleven intervals, the account's total equals the least and the
//   greatest total over every corner of the box, and contains 200 random interior points; each stage likewise.
// - The tornado ranks a parameter that spans three decades above one that spans one; the verdict against a baseline
//   is superior, inferior or undecided by the interval of the ratio, and latency missed over its ceiling.
// - The wall-plug account of chapter 5 made from the account agrees with its total at both ends.

#include <physical_computing/computer/overheads.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace physical_computing::computer::overheads;
using physical_computing::computer::lift_work;
using Stage = physical_computing::computer::overheads::Stage;
using Verdict = physical_computing::computer::overheads::Verdict;

namespace {

Parameter P(double v, Grade g = Grade::C, std::string source = "declared for the check") { return {Interval{v}, "", g, std::move(source), ""}; }
Parameter I(double lo, double hi, Grade g = Grade::C) { return {Interval{lo, hi}, "", g, "declared for the check", ""}; }

double rel(double a, double b) { return std::abs(a - b) / std::max(std::abs(b), 1e-300); }

}  // namespace

int main() {
  calx::verification::Suite s;
  constexpr double k = 1.380649e-23;

  // ---- floors ----
  s.check("floor: k_B T ln 2 at 300 K", rel(shannon_floor(300, 1), 2.870979e-21), 1e-6);
  s.check("floor: 8 k_B T SNR for an 8-bit conversion at 300 K", rel(adc_floor(300, 8), 8 * k * 300 * 1.5 * 65536), 1e-14);
  s.check("floor: the 8-bit conversion is 3.2575e-15 J", rel(adc_floor(300, 8), 3.2575e-15), 1e-4);
  const double hv1550 = 6.62607015e-34 * 299792458.0 / 1550e-9;
  s.check("floor: shot noise of 8 bits at 1550 nm is 98,304 photons", rel(shot_noise_floor(hv1550, 8) / hv1550, 98304), 1e-14);
  s.check("floor: Carnot lifts 1 J from 4 K to 300 K for 74 J", carnot_work(1, 4, 300) - 74, 1e-12);
  s.check("floor: Carnot agrees with the wall-plug account's lift", carnot_work(2.5, 0.01, 300) - lift_work(2.5, 0.01, 300, 1.0), 1e-9);

  // ---- repetitions ----
  s.check("repetitions: σ = 3τ needs 9 runs", repetitions_averaging(0.3, 0.1) - 9, 0);
  s.check("repetitions: σ = 2.5τ needs 7 runs", repetitions_averaging(0.25, 0.1) - 7, 0);
  s.check("repetitions: σ = τ needs one", repetitions_averaging(0.1, 0.1) - 1, 0);
  s.check("repetitions: σ below τ needs one", repetitions_averaging(0.01, 0.1) - 1, 0);
  s.check("repetitions: p = 1/2 at 99% needs 7 runs", repetitions_success(0.5, 0.99) - 7, 0);
  s.check("repetitions: a certain run needs one", repetitions_success(1.0, 0.999) - 1, 0);

  // ---- a worked account, by hand ----
  Profile p;
  p.set(Key::pue, P(1.5));
  p.set(Key::dac_bits, P(8));
  p.set(Key::dac_fom, P(1e-15));       // 2.56e-13 J a sample
  p.set(Key::input_energy, P(1e-12));
  p.set(Key::input_efficiency, P(0.5));
  p.set(Key::core_power, P(2e-3));
  p.set(Key::adc_bits, P(6));
  p.set(Key::adc_fom, P(5e-15));       // 3.2e-13 J a sample
  p.set(Key::detector_energy, P(2e-12));
  p.set(Key::detector_efficiency, P(0.8));
  p.set(Key::memory_bits, P(4096));
  p.set(Key::memory_energy_per_bit, P(1e-12));
  p.set(Key::drive_power, P(1e-2));
  p.set(Key::drive_efficiency, P(0.2));
  p.set(Key::control_power, P(5e-3));
  p.set(Key::calibration_energy, P(10.0));
  p.set(Key::results_per_calibration, P(1e4));
  p.set(Key::consumable_energy, P(0.3));
  p.set(Key::reuse_runs, P(10));
  p.set(Key::idle_power, P(1e-3));
  p.set(Key::utilisation, P(0.25));
  p.set(Key::verification_energy, P(1e-6));
  p.set(Key::fabrication_energy, P(3.6e9));
  p.set(Key::materials_energy, P(0.4e9));
  p.set(Key::lifetime, P(1e8));
  p.set(Key::target_error, P(0.1));
  Workload w;
  w.duration = 1e-3;
  w.samples_in = 100;
  w.samples_out = 50;
  w.bits_in = 800;
  w.run_error = 0.2;  // 4 repetitions at τ = 0.1
  const Account a = account(p, w, Rule::averaging);
  const double n = 4, pue = 1.5, t = 1e-3;
  const double enc = pue * n * 100 * (1e-15 * 256 + 1e-12 / 0.5);
  const double core = pue * n * 2e-3 * t;
  const double rd = pue * n * 50 * (5e-15 * 64 + 2e-12 / 0.8);
  const double mem = pue * n * 4096 * 1e-12;
  const double drv = pue * n * 1e-2 * t / 0.2;
  const double ctl = pue * (n * 5e-3 * t + 10.0 / 1e4);
  const double cons = n * 0.3 / 10;
  const double idle = pue * 1e-3 * n * t * 3;  // (1 − 0.25)/0.25 = 3
  const double ver = pue * 1e-6;
  const double results = 1e8 * 0.25 / (n * t);
  const double emb = 4e9 / results;
  const double by_hand = enc + core + rd + mem + drv + ctl + cons + idle + ver + emb;
  s.check("account: four repetitions for σ = 2τ", a.repetitions.lo - 4, 0);
  s.check("account: encoding by hand", rel(a.at(Stage::encoding).energy.lo, enc), 1e-12);
  s.check("account: core by hand", rel(a.at(Stage::core).energy.lo, core), 1e-12);
  s.check("account: readout by hand", rel(a.at(Stage::readout).energy.lo, rd), 1e-12);
  s.check("account: memory and I/O by hand", rel(a.at(Stage::memory_io).energy.lo, mem), 1e-12);
  s.check("account: drive at its efficiency, by hand", rel(a.at(Stage::drive).energy.lo, drv), 1e-12);
  s.check("account: control, calibration not repeated, by hand", rel(a.at(Stage::control).energy.lo, ctl), 1e-12);
  s.check("account: consumables without PUE, by hand", rel(a.at(Stage::consumables).energy.lo, cons), 1e-12);
  s.check("account: idle (1 − u)/u of the active time, by hand", rel(a.at(Stage::idle).energy.lo, idle), 1e-12);
  s.check("account: verification once a result, by hand", rel(a.at(Stage::verification).energy.lo, ver), 1e-12);
  s.check("account: embodied over the results of a lifetime, by hand", rel(a.at(Stage::embodied).energy.lo, emb), 1e-12);
  s.check("account: the total by hand", rel(a.total.lo, by_hand), 1e-12);
  s.require("account: a point profile gives a point total", a.total.point());
  s.check("account: the core's share", rel(a.core_share.lo, core / by_hand), 1e-12);
  s.check("account: the overhead factor", rel(a.overhead_factor.lo, by_hand / core), 1e-12);
  s.require("account: cooling is missing (no cold stage declared), not zero", a.missing.size() == 1 && a.missing[0] == Stage::cooling);
  {
    std::size_t best = 0;
    const double es[] = {enc, core, rd, mem, drv, ctl, 0, cons, idle, ver, emb};
    for (std::size_t i = 0; i < 11; i++)
      if (es[i] > es[best]) best = i;
    s.require("account: the dominant stage is the largest by hand", a.dominant == all_stages[best]);
  }
  s.require("account: every grade is C, so the whole rests on declared figures", std::abs(a.declared_share - 1) < 1e-12);
  s.check("account: the encoding floor, k_B T ln 2 per bit, repeated", rel(a.at(Stage::encoding).floor->lo, n * 800 * shannon_floor(300, 1)), 1e-9);
  s.check("account: the readout floor at the declared 6 bits", rel(a.at(Stage::readout).floor->lo, n * 50 * adc_floor(300, 6)), 1e-12);
  s.require("account: control, verification and embodied energy have no floor", !a.at(Stage::control).floor && !a.at(Stage::verification).floor && !a.at(Stage::embodied).floor);
  s.require("account: no stage lies below its floor", a.faults.empty());

  // Wall-plug account of chapter 5 from the account: the totals agree.
  s.check("wall plug: chapter 5's account agrees with the total", rel(to_wallplug(p, w, Rule::averaging, 0).total(), a.total.lo), 1e-12);

  // ---- cooling ----
  {
    Profile c;
    c.set(Key::core_power, P(1.0));
    c.set(Key::cold_temperature, P(4.0));
    c.set(Key::hot_temperature, P(300.0));
    c.set(Key::carnot_fraction, P(0.1));
    Workload wc;
    wc.duration = 1.0;
    const Account ac = account(c, wc);
    s.check("cooling: 1 J at 4 K lifted at a tenth of Carnot is 740 J", ac.at(Stage::cooling).energy.lo - 740, 1e-9);
    s.check("cooling: its floor is Carnot's 74 J", ac.at(Stage::cooling).floor->lo - 74, 1e-9);
    c.set(Key::drive_power, P(2.0));
    c.set(Key::drive_efficiency, P(0.25));
    c.set(Key::heat_at_cold_fraction, P(0.5));
    const Account ad = account(c, wc);
    s.check("cooling: half of the core's and the delivered drive's heat at the cold stage, not the source's losses",
            ad.at(Stage::cooling).energy.lo - 0.5 * (1 + 2) * 74 / 0.1, 1e-9);
  }

  // ---- the source of the core's energy ----
  {
    Profile ce;
    ce.set(Key::core_efficiency, P(0.25));
    Workload wce;
    wce.duration = 1.0;
    wce.core_energy = 1.0;
    const Account ace = account(ce, wce);
    s.check("source: the core keeps the primitive's 1 J", ace.core.lo - 1, 1e-15);
    s.check("source: a source at 25% books 3 J of loss at the drive", ace.at(Stage::drive).energy.lo - 3, 1e-12);
    s.check("source: the core's share is the source's efficiency", ace.core_share.lo - 0.25, 1e-12);
  }

  // ---- a declared zero, a fault, and refusals ----
  {
    Profile z;
    z.set(Key::core_energy_per_operation, P(1e-12));
    z.set(Key::adc_bits, P(8));
    z.set(Key::adc_fom, P(1e-21));  // 2.56e-19 J a conversion, below 8 k_B T SNR
    z.set(Key::idle_power, {Interval{0.0}, "W", Grade::C, "declared", "switched off between results"});
    Workload wz;
    wz.duration = 1e-6;
    wz.operations = 1e6;
    wz.samples_out = 10;
    const Account az = account(z, wz);
    s.require("fault: a converter declared below 8 k_B T SNR is found at the readout", az.faults.size() == 1 && az.faults[0] == Stage::readout);
    s.require("zero: idle declared zero keeps its reason", az.at(Stage::idle).reason == "switched off between results" && az.at(Stage::idle).present);
    s.check("core: operations × energy per operation", rel(az.core.lo, 1e-6), 1e-12);
    bool refused = false;
    try {
      z.set(Key::drive_efficiency, P(1.5));
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("refusal: an efficiency above one", refused);
    refused = false;
    try {
      (void)account(z, wz, Rule::averaging);
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("refusal: averaging without a run's error or a target", refused);
  }

  // ---- Proposition 1: the total's interval is exact ----
  calx::random::Stream rng(20261211, 4, 0, 0);
  int failures = 0, stage_failures = 0, inside_failures = 0;
  const std::vector<Key> pool{Key::dac_bits, Key::dac_fom, Key::input_energy, Key::input_efficiency, Key::core_power, Key::adc_bits,
                              Key::adc_fom, Key::detector_energy, Key::detector_efficiency, Key::memory_bits, Key::memory_energy_per_bit,
                              Key::drive_power, Key::drive_efficiency, Key::core_efficiency, Key::control_power, Key::calibration_energy,
                              Key::results_per_calibration, Key::cold_temperature, Key::hot_temperature, Key::carnot_fraction,
                              Key::heat_at_cold_fraction, Key::heat_leak, Key::consumable_energy, Key::reuse_runs, Key::idle_power,
                              Key::utilisation, Key::verification_energy, Key::fabrication_energy, Key::lifetime, Key::pue, Key::target_error};
  auto draw = [&](Key key, bool interval) -> Interval {
    auto [lo, hi] = admissible(key);
    double a0, a1;
    switch (key) {
      case Key::dac_bits: case Key::adc_bits: a0 = 2, a1 = 12; break;
      case Key::input_efficiency: case Key::detector_efficiency: case Key::drive_efficiency: case Key::core_efficiency:
      case Key::carnot_fraction: case Key::utilisation: a0 = 0.02, a1 = 1.0; break;
      case Key::heat_at_cold_fraction: a0 = 0, a1 = 1; break;
      case Key::pue: a0 = 1, a1 = 2.5; break;
      case Key::reuse_runs: case Key::results_per_calibration: a0 = 1, a1 = 1e4; break;
      case Key::cold_temperature: a0 = 0.01, a1 = 290; break;
      case Key::hot_temperature: a0 = 280, a1 = 320; break;
      case Key::lifetime: a0 = 1e3, a1 = 1e9; break;
      case Key::target_error: a0 = 0.01, a1 = 0.5; break;
      default: a0 = 1e-15, a1 = 1e-1; break;
    }
    auto pick = [&]() {
      if (key == Key::dac_bits || key == Key::adc_bits || a1 / std::max(a0, 1e-300) < 100 || a0 == 0) return rng.uniform(a0, a1);
      return std::exp(rng.uniform(std::log(a0), std::log(a1)));
    };
    double x = std::clamp(pick(), lo, hi), y = interval ? std::clamp(pick(), lo, hi) : x;
    if (x > y) std::swap(x, y);
    return {x, y};
  };
  for (int trial = 0; trial < 300; trial++) {
    Profile q;
    std::vector<Key> varied;
    for (Key key : pool) {
      if (rng.uniform(0, 1) < 0.55) continue;
      const bool interval = varied.size() < 11 && rng.uniform(0, 1) < 0.6;
      q.set(key, {draw(key, interval), "", Grade::C, "", ""});
      if (interval) varied.push_back(key);
    }
    Workload wq;
    wq.duration = std::exp(rng.uniform(std::log(1e-9), std::log(1.0)));
    wq.samples_in = std::floor(rng.uniform(0, 1000));
    wq.samples_out = std::floor(rng.uniform(0, 1000));
    wq.run_error = rng.uniform(0, 1);
    const bool averaging = q.has(Key::target_error) && rng.uniform(0, 1) < 0.5;
    const Rule rule = averaging ? Rule::averaging : Rule::none;
    const Account aq = account(q, wq, rule);
    // every corner
    double lo = INFINITY, hi = -INFINITY;
    std::vector<double> slo(11, INFINITY), shi(11, -INFINITY);
    const std::size_t corners = std::size_t{1} << varied.size();
    for (std::size_t m = 0; m < corners; m++) {
      Profile c = q;
      for (std::size_t j = 0; j < varied.size(); j++) {
        const Parameter* orig = q.find(varied[j]);
        c.set(varied[j], {Interval{(m >> j & 1) ? orig->value.hi : orig->value.lo}, "", Grade::C, "", ""});
      }
      const Account ac = account(c, wq, rule);
      lo = std::min(lo, ac.total.lo), hi = std::max(hi, ac.total.hi);
      for (std::size_t i = 0; i < 11; i++) slo[i] = std::min(slo[i], ac.stages[i].energy.lo), shi[i] = std::max(shi[i], ac.stages[i].energy.hi);
    }
    if (rel(aq.total.lo, lo) > 1e-9 || rel(aq.total.hi, hi) > 1e-9) failures++;
    for (std::size_t i = 0; i < 11; i++)
      if (rel(aq.stages[i].energy.lo, slo[i]) > 1e-9 || rel(aq.stages[i].energy.hi, shi[i]) > 1e-9) stage_failures++;
    // interior points
    for (int r = 0; r < 200 / 10; r++) {
      Profile c = q;
      for (Key key : varied) {
        const Interval v = q.find(key)->value;
        c.set(key, {Interval{rng.uniform(v.lo, v.hi)}, "", Grade::C, "", ""});
      }
      const double tot = account(c, wq, rule).total.lo;
      if (!aq.total.contains(tot, 1e-9)) inside_failures++;
    }
  }
  s.require("Proposition 1: the total's interval is the least and greatest over every corner (300 random boxes)", failures == 0);
  s.require("Proposition 1: so is each stage's", stage_failures == 0);
  s.require("Proposition 1: random interior points lie within the total's interval", inside_failures == 0);

  // ---- tornado and verdicts ----
  {
    Profile t1;
    t1.set(Key::core_power, I(1e-3, 1.0));       // three decades
    t1.set(Key::drive_power, I(1e-2, 1e-1));     // one decade
    t1.set(Key::drive_efficiency, P(1.0));
    Workload wt;
    wt.duration = 1.0;
    const Account at = account(t1, wt);
    s.require("tornado: the parameter spanning three decades ranks first", !at.tornado.empty() && at.tornado.front().key == Key::core_power);
    s.require("tornado: the total's interval holds both ends of every swing",
              std::all_of(at.tornado.begin(), at.tornado.end(), [&](const Sensitivity& x) { return at.total.contains(x.low, 1e-9) && at.total.contains(x.high, 1e-9); }));

    Profile small, large, wide;
    small.set(Key::core_power, P(1.0));
    large.set(Key::core_power, P(10.0));
    wide.set(Key::core_power, I(0.5, 20.0));
    const Account as = account(small, wt), al = account(large, wt), aw = account(wide, wt);
    s.require("verdict: a substrate ten times cheaper at every point is superior", compare(as, al).verdict == Verdict::superior);
    s.check("verdict: its ratio is ten", compare(as, al).ratio.lo - 10, 1e-12);
    s.require("verdict: dearer at every point is inferior", compare(al, as).verdict == Verdict::inferior);
    s.require("verdict: a ratio whose interval straddles one is undecided", compare(aw, al).verdict == Verdict::undecided);
    s.require("verdict: a tie is a tie, no win", compare(as, as).verdict == Verdict::tie);
    s.require("verdict: over the latency ceiling it is latency missed", compare(as, al, 2.0, 1.0).verdict == Verdict::latency_missed);
  }

  // ---- utilisation ----
  {
    const auto curve = over_utilisation(p, w, Rule::averaging, {0.01, 0.1, 0.5, 1.0});
    bool falling = true;
    for (std::size_t i = 1; i < curve.size(); i++) falling = falling && curve[i].second < curve[i - 1].second;
    s.require("utilisation: the energy per result falls as the substrate is used more", falling);
    Profile one = p;
    one.set(Key::utilisation, P(1.0));
    s.check("utilisation: at u = 1 no idle energy", account(one, w, Rule::averaging).at(Stage::idle).energy.hi, 0);
  }

  return s.done();
}
