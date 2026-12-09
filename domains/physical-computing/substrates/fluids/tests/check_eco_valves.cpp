// Checks of the latching valves (eco_valves.hpp) and of the manuscript's wall-plug audit (its §6, Suite PG5).
//
// 1. Stefan: the enthalpy method's melt front against Neumann's closed form s = 2λ√(αt) of the one-phase problem
//    (Ste = 0.31, 400 cells over 10 mm, at 100 s; 2 × 10⁻⁴ relative).
// 2. Stefan: the heat entering through the upper face equals the change of stored enthalpy (10⁻¹²).
// 3. Sunlight: the time the solver takes to melt 1.2 mm of the 2 mm layer from 20 °C lies above conservation's
//    bound ρ L_eff Δh/(α 𝒯 I); finding: the manuscript's τ_sw = 18 s lies below that bound.
// 4. Young–Lippmann: the voltage for Δ(cos θ) = 0.5 on 1.5 µm of fluoropolymer (κ = 2.1) is √(2γdΔ/(ε₀κ)), and the
//    stack's voltage brings cos θ back to its target (10⁻¹²).
// 5. Electrowetting's energy per switch is 2γ A Δ(cos θ) for every dielectric stack (200 random stacks, 10⁻¹²): a
//    high permittivity lowers the voltage, not the energy.
// 6. The stop valve: the burst pressure at zero voltage equals the virtual work of advancing the meniscus
//    (a central difference of the interfacial free energy) and vanishes at the opening voltage (10⁻⁸).
// 7. Electropermanent latch: the gap flux in closed form equals the Kirchhoff network's, ON and OFF (10⁻¹²); OFF
//    is exactly zero, both magnets at their remanence.
// 8. The switching coil's Joule heat is independent of the number of turns (10⁻¹²); against a solenoid holding the
//    same gap flux, the wall-plug crossover lies at E_switch/P_solenoid of holding (computer::crossover, 10⁻¹²).
// 9. The manuscript's Suite PG5 table: its break-even horizons and 24-hour ratios follow from its declared figures
//    through computer::crossover and computer::advantage (within half a unit of each printed digit); its account fills three of the
//    seven boundaries of the wall-plug equation (computer::WallPlugAccount::missing).
// 10. Hydrogel: Donnan's pressure in closed form equals the solution of electroneutrality and Donnan's equilibrium
//     (10⁻¹²); a finite-difference slab's slowest decay rate is π²D/(4L²) (10⁻³); finding: the manuscript's 45 s
//     for a millimetre-scale membrane needs a diffusivity above its own stated range.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/fluids/eco_valves.hpp>

using calx::verification::Suite;
using namespace physical_computing::fluids;
namespace pc = physical_computing::computer;

int main() {
  Suite s;
  const double pi = eco_constants::pi, eps0 = eco_constants::vacuum_permittivity;

  // 1 and 2. Stefan against Neumann; conservation.
  {
    PhaseChangeOptions o;
    o.depth = 10e-3, o.cells = 400;
    PhaseChangeSlab slab(o);
    slab.set_uniform(o.melting);
    const double Ts = o.melting + 20, dt = slab.stable_step(), t_end = 100;
    const long steps = static_cast<long>(std::ceil(t_end / dt));
    const double h = t_end / static_cast<double>(steps);
    double entered = 0;
    const double e0 = slab.stored();
    for (long n = 0; n < steps; n++) entered += slab.step_held(h, Ts);
    const double ste = o.heat_capacity * (Ts - o.melting) / slab.latent_eff(), lambda = PhaseChangeSlab::neumann_root(ste);
    const double exact = 2 * lambda * std::sqrt(slab.diffusivity() * t_end);
    std::printf("note  Stefan: Ste %.4f, λ %.6f, front %.6f mm (Neumann %.6f mm)\n", ste, lambda, 1e3 * slab.melt_depth(), 1e3 * exact);
    s.check("Stefan: enthalpy method's front against Neumann's s = 2λ√(αt)", std::abs(slab.melt_depth() / exact - 1), 2e-4);
    s.check("Stefan: heat entered equals the stored enthalpy's change", std::abs((slab.stored() - e0) / entered - 1), 1e-12);
  }

  // 3. Melting under sunlight.
  {
    PhaseChangeOptions o;  // 2 mm layer, 900 W/m², from 20 °C
    PhaseChangeSlab slab(o);
    slab.set_uniform(o.ambient);
    const double target = 1.2e-3, dt = slab.stable_step();
    double t = 0;
    while (slab.melt_depth() < target && t < 3e4) slab.step_sunlit(dt), t += dt;
    const double bound = slab.melt_time_bound(target);
    std::printf("note  sunlit wax: 1.2 mm melted in %.0f s; conservation's bound %.0f s (absorbed %.0f W/m²); the manuscript's τ_sw 18 s\n", t, bound,
                slab.absorbed());
    s.require("sunlight: the time to melt 1.2 mm lies above ρ L_eff Δh/(α𝒯I); finding: the manuscript's 18 s lies below it", t >= bound && bound > 18);
  }

  // 4. Young–Lippmann.
  {
    ElectrowettingOptions fp;
    fp.oxide_thickness = 0, fp.coat_permittivity = 2.1, fp.coat_thickness = 1.5e-6;
    ElectrowettingValve legacy(fp);
    const double target = std::cos(fp.contact_angle) + 0.5, V = legacy.voltage_for(target);
    const double closed = std::sqrt(2 * fp.surface_tension * 1.5e-6 * 0.5 / (eps0 * 2.1));
    const ElectrowettingValve green;
    const double e1 = std::abs(V / closed - 1), e2 = std::abs(green.cos_angle(green.voltage_for(0.2)) - 0.2);
    std::printf("note  electrowetting: fluoropolymer %.1f V for Δcos θ = 0.5; the PFAS-free stack opens the valve at %.2f V\n", V, green.opening_voltage());
    s.check("Young–Lippmann: V = √(2γdΔ/(ε₀κ)), and the stack's voltage gives its target", std::max(e1, e2), 1e-12);
  }

  // 5. Energy per switch, 2γAΔcos θ for any stack.
  {
    calx::random::Stream rng(77, 1, 0, 0);
    double worst = 0;
    for (int k = 0; k < 200; k++) {
      ElectrowettingOptions o;
      o.oxide_permittivity = 2 + 60 * rng.uniform(), o.oxide_thickness = 20e-9 + 2e-6 * rng.uniform();
      o.coat_permittivity = 1.8 + 2 * rng.uniform(), o.coat_thickness = 10e-9 + 1e-6 * rng.uniform();
      o.area = 1e-8 + 1e-4 * rng.uniform();
      ElectrowettingValve v(o);
      const double delta = 0.1 + 0.5 * rng.uniform();
      const double E = v.switch_energy(v.voltage_for(std::cos(o.contact_angle) + delta));
      worst = std::max(worst, std::abs(E / (2 * o.surface_tension * o.area * delta) - 1));
    }
    const ElectrowettingValve green;
    const double per_area = green.switch_energy(green.opening_voltage()) / green.options().area;
    std::printf("note  electrowetting energy: %.4g J/m² to open (2γ|cos θ₀|); the manuscript's 0.8 mJ per switch is %.1f cm² of electrode\n", per_area,
                1e4 * 0.8e-3 / per_area);
    s.check("electrowetting: energy per switch 2γAΔ(cos θ) for every stack (κ lowers V, not energy)", worst, 1e-12);
  }

  // 6. The stop valve's burst pressure by virtual work.
  {
    const ElectrowettingValve v;
    const auto& o = v.options();
    // Free energy of a meniscus advanced by x into the hydrophobic section: the wetted wall replaces dry wall,
    // G(x) = (γ_sl − γ_sv) P x = −γ cos θ P x; the pressure that balances it is dG/dx over the section's area.
    auto G = [&](double x) { return -o.surface_tension * std::cos(o.contact_angle) * 2 * (o.width + o.height) * x; };
    const double dx = 1e-6, p_vw = (G(dx) - G(-dx)) / (2 * dx) / (o.width * o.height);
    const double e1 = std::abs(p_vw / v.burst_pressure(0) - 1), e2 = std::abs(v.burst_pressure(v.opening_voltage())) / v.burst_pressure(0);
    std::printf("note  stop valve: holds %.1f Pa at 0 V, opens at %.2f V\n", v.burst_pressure(0), v.opening_voltage());
    s.check("stop valve: burst pressure by virtual work, and zero at the opening voltage", std::max(e1, e2), 1e-8);
  }

  // 7. The electropermanent circuit.
  {
    const ElectropermanentLatch m;
    const double on = m.gap_flux(true), off = m.gap_flux(false);
    const double e1 = std::abs(m.gap_flux_network(true) / on - 1), e2 = std::abs(m.gap_flux_network(false)) / on;
    const bool zero = off == 0 && m.alnico_field(false) == 0;
    std::printf("note  electropermanent: gap %.4f T ON, AlNiCo working field %.1f kA/m ON (coercivity %.0f kA/m)\n", on / m.options().gap_area,
                1e-3 * m.alnico_field(true), 1e-3 * m.options().alnico_coercivity);
    s.check("electropermanent: gap flux in closed form equals Kirchhoff's, ON and OFF; OFF exactly zero at H = 0", zero ? std::max(e1, e2) : 1.0, 1e-12);
  }

  // 8. The switching coil and the crossover against a solenoid.
  {
    const ElectropermanentLatch m;
    double worst = 0;
    for (double N : {10.0, 37.0, 100.0, 512.0, 3000.0}) worst = std::max(worst, std::abs(m.joule_energy(N) / m.joule_energy(100) - 1));
    const auto c = pc::crossover(hold_line(m.switch_energy(), 0.0), hold_line(0.0, m.solenoid_power()));
    const double expected = m.switch_energy() / m.solenoid_power();
    ElectropermanentOptions slow;
    slow.pulse = 15e-3;
    const ElectropermanentLatch m15(slow);
    std::printf("note  electropermanent switch: Joule %.3g J + hysteresis %.3g J at a 100 µs pulse (%.3g J at the manuscript's 15 ms; it states 0.12 J); "
                "a solenoid holds the same flux at %.3g W; crossover after %.3g s (%.3g s at 15 ms)\n",
                m.joule_energy(100), m.hysteresis_energy(), m15.switch_energy(), m.solenoid_power(), expected, m15.switch_energy() / m15.solenoid_power());
    s.check("electropermanent: Joule heat independent of turns; crossover with a solenoid at E_switch/P_solenoid",
            c.kind == pc::CrossoverKind::beyond ? std::max(worst, std::abs(c.threshold / expected - 1)) : 1.0, 1e-12);
  }

  // 9. The manuscript's Suite PG5 table (its §6, Table 3), from its declared figures.
  {
    struct Row { const char* name; double hold, aux, write, t_star, t_unit, ratio; };  // t_unit: the printed digit of T*
    const Row rows[] = {{"capacitive electrowetting", 0.00012, 0.0020, 0.0008, 0.0, 0.001, 165.09}, {"electropermanent elastomer", 0, 0.0020, 0.12, 0.342, 0.001, 174.88},
                        {"jammed sand", 0, 0.0010, 0.85, 2.433, 0.001, 346.59},                    {"sun and e-ink wax", 0.000045, 0.0002, 0.004, 0.0086, 0.0001, 1428.30},
                        {"cellulose origami", 0, 0.0002, 0.18, 0.512, 0.001, 1731.96}};
    const double day = 86400, p_cmos = 0.35, w_cmos = 0.001;
    double worst = 0;
    std::size_t filled = 7;
    for (const auto& r : rows) {
      const auto c = pc::crossover(hold_line(r.write, r.hold + r.aux), hold_line(w_cmos, p_cmos));
      const double t = c.kind == pc::CrossoverKind::always ? 0.0 : c.threshold;
      worst = std::max(worst, std::abs(t - r.t_star) / (0.5 * r.t_unit));  // in half units of the printed digit
      pc::WallPlugAccount sub, base;
      sub.add({"write the program", pc::Boundary::memory_io, r.write, pc::Basis::declared, "the manuscript's Table 3"});
      sub.add({"hold the state", pc::Boundary::drive, r.hold * day, pc::Basis::declared, "the manuscript's Table 3"});
      sub.add({"readout and housekeeping", pc::Boundary::conversion, r.aux * day, pc::Basis::declared, "the manuscript's Table 3"});
      base.add({"edge CMOS", pc::Boundary::core, p_cmos * day, pc::Basis::declared, "the manuscript's Table 3"});
      base.add({"flash reconfiguration", pc::Boundary::memory_io, w_cmos, pc::Basis::declared, "the manuscript's Table 3"});
      const double ratio = pc::advantage(sub, base, 1, 1).ratio;
      worst = std::max(worst, std::abs(ratio - r.ratio) / 0.005);
      filled = std::min(filled, 7 - sub.missing().size());
    }
    std::printf("note  PG5: the table's figures reproduce; each fluid account fills %zu of 7 boundaries (no core, cooling, control or consumables)\n", filled);
    s.check("PG5: break-even horizons and 24-hour ratios reproduce from the declared figures; three of seven boundaries filled",
            filled == 3 ? worst : 2.0, 1.0);
    // A baseline matched to the fluid's own read rate (declared, typical of low-power microcontrollers, written from
    // memory): 10 mW for 1 ms per inference at one inference a second, 5 µW asleep.
    const double p_duty = 10e-3 * 1e-3 * 1.0 + 5e-6;
    int never = 0;
    for (const auto& r : rows) never += pc::crossover(hold_line(r.write, r.hold + r.aux), hold_line(w_cmos, p_duty)).kind == pc::CrossoverKind::never;
    std::printf("note  PG5 against a microcontroller duty-cycled to one inference a second (%.0f µW): %d of 5 modalities never win\n", 1e6 * p_duty, never);
  }

  // 10. Hydrogel.
  {
    const double cf = 100, cs = 10, T = 293.15;
    // Electroneutrality c₊ = c₋ + c_f and Donnan's equilibrium c₊ c₋ = c_s², solved for c₋.
    const double cm = calx::solvers::brent([&](double c) { return (c + cf) * c - cs * cs; }, 0.0, cs, 1e-18).x;
    const double solved = eco_constants::gas_constant * T * ((cm + cf) + cm - 2 * cs);
    const double e1 = std::abs(solved / donnan_pressure(cf, cs, T) - 1);
    // A slab of half-thickness L: no flux at the midplane, the bath at the face; the slowest mode's rate.
    const double L = 0.5e-3, D = 1e-9;
    const std::size_t n = 100;
    const double dz = L / static_cast<double>(n), dt = 0.4 * dz * dz / D;
    std::vector<double> c(n, 1.0), nc(n);
    auto total = [&] { double m = 0; for (double v : c) m += v; return m; };
    auto advance = [&](long steps) {
      for (long k = 0; k < steps; k++) {
        for (std::size_t i = 0; i < n; i++) {
          const double left = i == 0 ? c[0] : c[i - 1];
          const double right = i + 1 == n ? -c[i] : c[i + 1];  // the face at zero: a ghost cell mirrored
          nc[i] = c[i] + D * dt / (dz * dz) * (left - 2 * c[i] + right);
        }
        c.swap(nc);
      }
    };
    const double tau = swelling_time(L, D);
    advance(static_cast<long>(2 * tau / dt));
    const double m1 = total();
    const long span = static_cast<long>(tau / dt);
    advance(span);
    const double rate_step = std::log(m1 / total()) / static_cast<double>(span);  // per step
    const double rate = (1 - std::exp(-rate_step)) / dt;                         // the discrete operator's rate
    const double e2 = std::abs(rate * tau - 1);
    const double needed = 4 * L * L / (pi * pi * 45);  // D for τ = 45 s at L = 0.5 mm
    std::printf("note  hydrogel: Donnan %.4g Pa; slab of 1 mm: τ %.0f s at D = 1e-9, %.0f s at 1e-10; 45 s needs D = %.2g m²/s\n", solved, tau,
                swelling_time(L, 1e-10), needed);
    s.check("hydrogel: Donnan's closed form; the slab's slowest rate π²D/(4L²); finding: 45 s for 1 mm needs D above 1e-9",
            needed > 1e-9 ? std::max(e1 * 1e9, e2) : 1.0, 1e-3);
  }
  return s.done();
}
