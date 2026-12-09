// Checks of physical_computing/quantum/cryogenics.hpp against closed forms and the figures of ch. 41, 42, 44 and 45
// of *Emerging Computing for Climate Changes* (Huang 2026) and its suite EC7, each recomputed from its parts.
//
// 1. Ch. 44's stage table: each stage's work Q̇(T_H − T)/(ηT) recomputed from its declared load and fraction of
//    Carnot equals the printed kilowatts within their rounding (0.005 kW); the cryostat's 13.00 kW and the 24.97 W a
//    qubit of its Proposition likewise; the 15 mK magnification at η = 0.01 and 0.15 is the text's [1.333 × 10⁵,
//    1.9999 × 10⁶] W/W (within their rounding).
// 2. Bose's occupation at 6 GHz is the text's 1,041.3 at 300 K, 13.40 at 4 K and 4.6 × 10⁻⁹ at 15 mK, each within
//    its printed rounding, and the room's least attenuation for n̄ ≤ 10⁻³ its 60.18 dB. (At 0.1 K it is 0.05950,
//    which the text prints 0.0596: a finding, printed after the checks.)
// 3. Drive lines: the stage-by-stage map equals the text's closed sum n̄_eff = n̄(T_H)/A_tot + Σ (A_m − 1)/Π_{l≥m} A_l
//    n̄(T_m) on 200 random cascades (relative 10⁻¹²); the heat left in the attenuators plus the power reaching the
//    chip is the power injected (relative 10⁻¹²); the canonical 20/20/20 dB cascade leaves 99 %, 0.99 % and
//    0.0099 % of it at 4 K, 0.1 K and 15 mK (10⁻¹⁵).
// 4. The mixing chamber: 84 ṅ T² at 15 mK is the text's 18.9 µW per mmol/s (within its rounding), and the table's
//    0.65 mW a thousand qubits needs ⌈0.65 mW/(84 × 3 mmol/s × T²)⌉ = 12 refrigerators at the text's largest
//    circulation (brute force over the count).
// 5. The surface code: 2d² = 1,458 and p_L(27) = 10⁻¹⁵ (10⁻¹²); the least odd distance with p_L ≤ 10⁻¹⁵ equals a
//    search over odd d at p = 10⁻³, 10⁻⁴ and 3 × 10⁻³ (27, 13 and 53); FeMoco's 7.6032 × 10¹⁴ logical qubit-cycles
//    (10⁻¹²).
// 6. EC7's catalysis runs: 3,207,600, 2,405,700 and 1,749,600 physical qubits, 80.19, 60.1425 and 43.74 MW, 7,698.24,
//    2,044.845 and 612.36 MWh, recomputed from logical qubits, d, 25 W and the runtimes (10⁻¹²).
// 7. EC7's classical-PDE penalty: 8,640 MWh and 10,164.71 recomputed from 1.92 × 10⁷ physical qubits, 25 W, 18 h and
//    0.85 MWh (10⁻¹²); ch. 44's loading floor of 654 J a grid point and the classical 1,459 J a point (within 1 J).
// 8. The module's account over an hour: its total is 24.97 W × 1000 × 3600 s; the core's share is below 10⁻⁹,
//    cooling dominates, memory and I/O and consumables are missing; the platform marks helium at 15 mK.
// Findings printed after the checks: where the text's figures depart from their parts.

#include <physical_computing/quantum/cryogenics.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing::quantum;
namespace pc = physical_computing::computer;

int main() {
  calx::verification::Suite s;
  const QubitModule module = ch44_module();

  // 1. Ch. 44's stage table.
  {
    const CryogenicPlant& p = module.plant();
    const double printed[5] = {3.00e3, 6.36e3, 0.35e3, 0.36e3, 0.52e3};
    double worst = 0;
    for (std::size_t k = 0; k < 5; k++) worst = std::max(worst, std::fabs(p.stage_work(k) - printed[k]));
    worst = std::max({worst, std::fabs(p.power() - 13.00e3), 1000 * std::fabs(module.per_qubit() - 24.97)});
    std::printf("stages:");
    for (std::size_t k = 0; k < 5; k++) std::printf(" %s %.2f W;", p.stages[k].name.c_str(), p.stage_work(k));
    std::printf(" cryostat %.1f W; module %.1f W; %.4f W a qubit; Carnot floor %.2f W\n", p.power(), module.power(), module.per_qubit(), p.carnot_power());
    s.check("cryogenics: ch. 44's stage works, cryostat and 24.97 W a qubit recomputed (W, against 5 W of rounding)", worst, 5.0);
    const double lo = carnot_factor(0.015, 300) / 0.15, hi = carnot_factor(0.015, 300) / 0.01;
    s.check("cryogenics: the 15 mK magnification spans the text's [1.333e5, 1.9999e6] W/W (in units of their rounding)",
            std::max(std::fabs(lo - 1.333e5) / 50, std::fabs(hi - 1.9999e6) / 50), 1.0);
  }

  // 2. Bose's occupation.
  {
    const double f = 6e9;
    double worst = std::fabs(bose_occupation(f, 300) - 1041.3) / 0.05;
    worst = std::max(worst, std::fabs(bose_occupation(f, 4) - 13.40) / 0.005);
    worst = std::max(worst, std::fabs(bose_occupation(f, 0.015) - 4.6e-9) / 0.05e-9);
    worst = std::max(worst, std::fabs(10 * std::log10(bose_occupation(f, 300) / 1e-3) - 60.18) / 0.005);
    std::printf("Bose at 6 GHz: %.4f (300 K), %.4f (4 K), %.5f (0.1 K; the text 0.0596), %.3e (15 mK)\n", bose_occupation(f, 300), bose_occupation(f, 4), bose_occupation(f, 0.1),
                bose_occupation(f, 0.015));
    s.check("cryogenics: Bose's occupations at 300 K, 4 K, 15 mK and the room's 60.18 dB are the text's (in units of their rounding)", worst, 1.0);
  }

  // 3. Drive lines.
  {
    calx::random::Stream rng(3, 0x434F4158u, 0, 0);
    double map_err = 0, energy_err = 0;
    for (int trial = 0; trial < 200; trial++) {
      const double f = rng.uniform(4e9, 8e9);
      std::vector<Attenuator> line;
      double t = 300;
      const int m = 1 + static_cast<int>(rng.uniform(0, 4));
      for (int k = 0; k < m; k++) {
        t *= rng.uniform(0.05, 0.6);
        line.push_back({rng.uniform(0, 30), t});
      }
      double total = 1;
      for (const auto& a : line) total *= a.ratio();
      double closed = bose_occupation(f, 300) / total;
      for (std::size_t k = 0; k < line.size(); k++) {
        double below = 1;
        for (std::size_t l = k; l < line.size(); l++) below *= line[l].ratio();
        closed += (line[k].ratio() - 1) / below * bose_occupation(f, line[k].temperature);
      }
      map_err = std::max(map_err, std::fabs(line_occupation(f, 300, line) / closed - 1));
      double heat = 1e-9;  // the chip's own nanowatt
      for (double q : line_heat(1e-9, line)) heat += q;
      energy_err = std::max(energy_err, std::fabs(heat / (1e-9 * total) - 1));
    }
    const std::vector<Attenuator> canon{{20, 4.0}, {20, 0.1}, {20, 0.015}};
    const auto q = line_heat(1.0, canon);  // per watt at the chip: injected 10⁶ W
    const double frac = std::max({std::fabs(q[0] / 1e6 - 0.99), std::fabs(q[1] / 1e6 - 0.0099), std::fabs(q[2] / 1e6 - 0.000099)});
    s.check("cryogenics: the stage-by-stage line map equals the text's closed sum (relative)", map_err, 1e-12);
    s.check("cryogenics: attenuators' heat plus the chip's power is the power injected (relative)", energy_err, 1e-12);
    s.check("cryogenics: the 20/20/20 dB cascade leaves 99 %, 0.99 %, 0.0099 % of the injected power", frac, 1e-15);
  }

  // 4. The mixing chamber.
  {
    const double per = dilution_cooling_power(1e-3, 0.015);
    const std::size_t units = dilution_units(0.65e-3, 0.015, 3e-3);
    std::size_t brute = 0;
    while (brute * dilution_cooling_power(3e-3, 0.015) < 0.65e-3) brute++;
    std::printf("mixing chamber: %.3f uW per mmol/s at 15 mK; the table's 0.65 mW needs %zu refrigerators at 3 mmol/s (%.2f)\n", per * 1e6, units,
                0.65e-3 / dilution_cooling_power(3e-3, 0.015));
    s.check("cryogenics: 84 ṅ T² at 15 mK is the text's 18.9 µW per mmol/s (µW)", std::fabs(per * 1e6 - 18.9), 0.05);
    s.require("cryogenics: the table's mixing-chamber load needs 12 refrigerators at 3 mmol/s", units == brute && units == 12);
  }

  // 5. The surface code.
  {
    const SurfaceCode c{1e-3, 1e-2, 0.1};
    double worst = std::fabs(SurfaceCode::physical_per_logical(27) - 1458) + std::fabs(c.logical_error(27) / 1e-15 - 1);
    bool distances = true;
    for (double p : {1e-3, 1e-4, 3e-3}) {
      const SurfaceCode code{p, 1e-2, 0.1};
      std::size_t search = 3;  // the least odd d with 0.1 (p/p_th)^{(d+1)/2} ≤ 10⁻¹⁵, in logarithms
      while ((static_cast<double>(search) + 1) / 2 * std::log10(1e-2 / p) < 14 - 1e-9) search += 2;
      distances = distances && code.least_distance(1e-15) == search;
      std::printf("p = %.0e: least odd distance for p_L <= 1e-15: %zu\n", p, code.least_distance(1e-15));
    }
    const auto femoco = ec7_catalysis()[0];
    worst = std::max(worst, std::fabs(femoco.qubit_cycles(1e-6) / 7.6032e14 - 1));
    s.check("cryogenics: 2d² = 1458, p_L(27) = 1e-15 and FeMoco's logical qubit-cycles", worst, 1e-12);
    s.require("cryogenics: the least distances for p_L ≤ 1e-15 equal a search over odd d (27, 13, 53)", distances);
  }

  // 6. EC7's catalysis runs.
  {
    const double phys[3] = {3207600, 2405700, 1749600}, mw[3] = {80.19, 60.1425, 43.74}, mwh[3] = {7698.24, 2044.845, 612.36};
    double worst = 0;
    const auto runs = ec7_catalysis();
    for (std::size_t k = 0; k < 3; k++)
      worst = std::max({worst, std::fabs(runs[k].physical_qubits() / phys[k] - 1), std::fabs(runs[k].power() / (mw[k] * 1e6) - 1),
                        std::fabs(runs[k].energy() / (mwh[k] * joules_per_mwh) - 1)});
    s.check("cryogenics: EC7's physical qubits, megawatts and megawatt-hours recomputed (relative)", worst, 1e-12);
  }

  // 7. EC7's classical-PDE penalty.
  {
    const PdePenalty pen;
    const double worst = std::max(std::fabs(pen.quantum_mwh() / 8640 - 1), std::fabs(pen.ratio() / (8640 / 0.85) - 1));
    const double points = 128.0 * 128 * 128;
    const double load = loading_energy(1, 25, 100, 27, 1e-6, 1e-4);
    const double classical = 0.85 * joules_per_mwh / points;
    std::printf("penalty: %.1f MWh, ratio %.2f; loading floor %.1f J a point; classical %.1f J a point\n", pen.quantum_mwh(), pen.ratio(), load, classical);
    s.check("cryogenics: EC7's 8,640 MWh and 10,164.7 recomputed from their parts (relative)", worst, 1e-12);
    s.check("cryogenics: ch. 44's 654 J and 1,459 J a grid point (J)", std::max(std::fabs(load - 654), std::fabs(classical - 1459)), 1.0);
  }

  // 8. The module's account.
  {
    const auto a = module.account(3600);
    const auto missing = a.missing();
    const double total_err = std::fabs(a.total() / (module.per_qubit() * 1000 * 3600) - 1);
    const auto d = module.describe();
    bool helium = false;
    for (const auto& m : d.materials.materials) helium = helium || m.raw_material == "helium";
    std::printf("account: %.4g J an hour, core share %.2e, dominant %s\n", a.total(), a.core_share(), std::string(pc::name(a.dominant())).c_str());
    s.check("cryogenics: the account's total is the module's power for an hour (relative)", total_err, 1e-12);
    s.require("cryogenics: core share below 1e-9, cooling dominant, memory and consumables missing, helium at 15 mK",
              a.core_share() < 1e-9 && a.dominant() == pc::Boundary::cooling && missing.size() == 2 && helium && d.materials.operating_temperature == 0.015);
  }

  // Findings.
  {
    std::printf("\nfindings\n");
    const double rack = module.plant().power() + 6.50e3 + 3.20e3;
    std::printf("PUE line: 0.10 x %.1f W = %.1f W (the table prints 2.30 kW and a total of 25.00 kW)\n", rack, 0.1 * rack);
    const double cap1 = dilution_cooling_power(1e-3, 0.015), cap3 = dilution_cooling_power(3e-3, 0.015);
    std::printf("mixing chamber: the table's 0.65 mW per 1000 qubits is %.1f to %.1f times the text's 20-60 uW cryostat; at its 10-15 kW of compressors a "
                "cryostat, %zu cryostats draw %.0f-%.0f kW per 1000 qubits against the table's %.1f kW cryostat\n",
                0.65e-3 / cap3, 0.65e-3 / cap1, dilution_units(0.65e-3, 0.015, 3e-3), dilution_units(0.65e-3, 0.015, 3e-3) * 10.0,
                dilution_units(0.65e-3, 0.015, 3e-3) * 15.0, module.plant().power() / 1e3);
    std::printf("100 mK: 84 n T^2 gives %.0f-%.0f uW at 1-3 mmol/s (the text: 400-1000 uW)\n", dilution_cooling_power(1e-3, 0.1) * 1e6,
                dilution_cooling_power(3e-3, 0.1) * 1e6);
    {
      const std::vector<Attenuator> a20{{20, 4.0}, {20, 0.1}, {20, 0.015}}, a30{{20, 4.0}, {20, 0.1}, {30, 0.015}};
      std::printf("drive line at 6 GHz: 20/20/20 dB gives n_eff = %.3e, 20/20/30 dB %.3e (the text's bound: 1e-3); 4 K noise needs %.2f dB below 4 K, the "
                  "canonical cascade gives 40\n", line_occupation(6e9, 300, a20), line_occupation(6e9, 300, a30), 10 * std::log10(bose_occupation(6e9, 4) / 1e-3));
    }
    {
      const auto femoco = ec7_catalysis()[0];
      const SurfaceCode c{1e-3, 1e-2, 0.1};
      std::printf("FeMoco at d = 27: expected logical failures %.3f (the text requires <= 0.5); least distance for 0.5: %zu\n", femoco.expected_failures(c, 1e-6),
                  c.least_distance_for(femoco.qubit_cycles(1e-6), 0.5));
      const double d27 = 27, p27 = 2 * d27 * d27, e27 = d27 * d27 * d27;
      for (double p : {1e-4, 3e-3}) {
        const double d = static_cast<double>(SurfaceCode{p, 1e-2, 0.1}.least_distance(1e-15));
        std::printf("p = %.0e: d = %.0f, physical qubits / 1458 = %.3f, d^3 ratio = %.3f (the text: d = %s)\n", p, d, 2 * d * d / p27, d * d * d / e27,
                    p < 1e-3 ? "15, 1/3.24, 1/5.83" : "55, 4.15, 8.45");
      }
      const auto runs = ec7_catalysis();
      for (const auto& r : runs)
        std::printf("%s: %.1f J a T gate; implied c_dist/F = %.3f\n", r.name.c_str(), r.energy_per_t_gate(), r.implied_factory_ratio(1e-6));
      std::printf("energy of one logical qubit-cycle at d = 27, 25 W, 1 us: %.5f J\n", energy_per_logical_cycle(27, 25, 1e-6));
    }
    {
      PdePenalty from_logical;
      from_logical.physical_qubits = 1e4 * 1458;
      PdePenalty upper;
      upper.physical_qubits = 1.3e4 * 1458;
      std::printf("penalty from 1e4 logical qubits: %.1f MWh, ratio %.1f; from 1.3e4: %.1f MWh, ratio %.1f; 1.92e7 physical is %.0f logical qubits\n",
                  from_logical.quantum_mwh(), from_logical.ratio(), upper.quantum_mwh(), upper.ratio(), 1.92e7 / 1458);
      const double points = 128.0 * 128 * 128, per = loading_energy(1, 25, 100, 27, 1e-6, 1e-4);
      std::printf("loading floor x 1e3 invocations: %.1f MWh (the text: past 8,640 MWh); invocations for 8,640 MWh: %.0f\n", per * 1e3 * points / joules_per_mwh,
                  8640 * joules_per_mwh / (per * points));
    }
    std::printf("cryo-CMOS break-even p_saved/M_4K over p_saved in [9, 12] W and M in [250, 3000]: [%.1f, %.1f] mW a qubit (the text: 3-20 mW)\n", 9.0 / 3000 * 1e3,
                12.0 / 250 * 1e3);
    std::printf("Carnot at 2.5 K against 15 mK: %.1f (the text: 167)\n", carnot_factor(0.015, 300) / carnot_factor(2.5, 300));
  }
  return s.done();
}
