// Checks of the viscous electron fluid (electron_fluid.hpp).
//
// 1. The Stokes–Ohm channel's resistivity against an independent solution: physis's lattice Boltzmann method with
//    a body force and a Brinkman drag, 48 cells across, mapped by the ratio D/W: the mean drift at the cell centres
//    (2 × 10⁻⁴ relative, the lattice method's second-order error at this resolution).
// 2. Poiseuille's limit: at D = 10³ W the resistivity is 12 m ν/(n e² W²) (10⁻⁶).
// 3. Drude's limit: at D = 10⁻⁶ W the resistivity is m/(n e² τ) (10⁻⁵).
// 4. Gurzhi: the resistivity rises with ν on 300 random channels, and with ℓ_ee ∝ T⁻² it falls as T rises from 50 to
//    300 K (every step of a grid).
// 5. The energy balance: E j W = η ∫u'² dy + (n m/τ) ∫u² dy, by Simpson's rule on 2000 intervals (10⁻¹⁰).
// 6. Sharvin's conductance counts g k_F w/π channels (a brute-force count of the hard-wall modes, within one, on 100
//    widths), and the super-ballistic width is where the slit's viscous conductance meets it (a root by Brent's
//    method against the closed form, 10⁻¹⁰); the manuscript's 2e²/h halves graphene's ballistic conductance.
// 7. The wall-plug account of an operation at 150 K: the core's share is 1/(1 + (T_room − T)/(T f)) (10⁻¹²), and five
//    of the seven boundaries are left missing for the caller.
// 8. Finding: the manuscript's ν = 0.05–0.1 m²/s does not follow from its ν = v_F ℓ_ee/4 over its ℓ_ee = 50–150 nm.

#include <algorithm>
#include <cmath>
#include <cstdio>

#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>
#include <physis/continuum/lattice_boltzmann.hpp>

#include <physical_computing/fluids/electron_fluid.hpp>

using calx::verification::Suite;
using namespace physical_computing::fluids;
namespace pc = physical_computing::computer;

int main() {
  Suite s;
  const double e = electron_constants::charge;
  const ElectronFluid fluid;
  const auto& o = fluid.options();

  // 1. Against lattice Boltzmann.
  {
    using physis::continuum::LatticeBoltzmann;
    const std::size_t W = 48;
    const double tau = 0.5 + std::sqrt(3.0) / 4, nu = physis::continuum::lattice_viscosity(tau);
    const double lam = fluid.gurzhi_length() / o.width * static_cast<double>(W), k = nu / (lam * lam), g = 1e-6;
    LatticeBoltzmann lb({2, W + 2, tau});
    for (std::size_t i = 0; i < 2; i++) {
      lb.set_solid(i, 0), lb.set_solid(i, W + 1);
      for (std::size_t j = 1; j <= W; j++) lb.set_drag(i, j, k);
    }
    lb.set_force(g, 0);
    lb.step(static_cast<std::size_t>(40 / (k + nu * 10 / static_cast<double>(W * W))));
    // Both profiles sampled at the lattice's cell centres (the sample mean differs from the integral by the
    // midpoint rule's O(Δy²/D²), which is not the method's error).
    double mean = 0, model = 0;
    const double E = 1.0, scale = e * E * fluid.relaxation_time() / fluid.mass();
    for (std::size_t j = 1; j <= W; j++) {
      const double y = (static_cast<double>(j) - 0.5 - 0.5 * static_cast<double>(W)) * o.width / static_cast<double>(W);
      mean += lb.ux(0, j) / (g / k), model += fluid.velocity(y, E) / scale;
    }
    const double rho_lb = fluid.resistivity() * model / mean;
    std::printf("note  channel: n %.3g m⁻², m %.3g kg, ν %.4g m²/s, τ %.3g s, D %.4g µm; ρ %.4g Ω (Drude %.4g, lattice Boltzmann %.4g)\n", o.density,
                fluid.mass(), fluid.viscosity(), fluid.relaxation_time(), 1e6 * fluid.gurzhi_length(), fluid.resistivity(), fluid.drude_resistivity(), rho_lb);
    s.check("Stokes–Ohm channel: profile against lattice Boltzmann at the cell centres", std::abs(mean / model - 1), 2e-4);
  }

  // 2 and 3. The two limits.
  {
    ElectronFluidOptions p = o;
    p.mr_length = (1e3 * o.width) * (1e3 * o.width) * o.fermi_velocity / fluid.viscosity();  // D² = ν ℓ_mr/v_F = (10³ W)²
    const ElectronFluid pois(p);
    s.check("Poiseuille's limit: ρ → 12 m ν/(n e² W²) at D = 10³ W", std::abs(pois.resistivity() / pois.poiseuille_resistivity() - 1), 1e-6);
    ElectronFluidOptions d = o;
    d.ee_length = 4 * (1e-6 * o.width) * (1e-6 * o.width) / fluid.relaxation_time() / o.fermi_velocity;  // ν = D²/τ = (10⁻⁶ W)²/τ
    const ElectronFluid drude(d);
    std::printf("note  limits: D/W = %.3g (Poiseuille) and %.3g (Drude)\n", pois.gurzhi_length() / o.width, drude.gurzhi_length() / o.width);
    s.check("Drude's limit: ρ → m/(n e² τ) at D = 10⁻⁶ W", std::abs(drude.resistivity() / drude.drude_resistivity() - 1), 1e-5);
  }

  // 4. Gurzhi.
  {
    calx::random::Stream rng(31, 1, 0, 0);
    bool rising = true;
    for (int k = 0; k < 300; k++) {
      ElectronFluidOptions p = o;
      p.width = 1e-7 * std::pow(100.0, rng.uniform()), p.mr_length = 5e-7 * std::pow(20.0, rng.uniform()), p.ee_length = 1e-8 * std::pow(100.0, rng.uniform());
      const double r0 = ElectronFluid(p).resistivity();
      p.ee_length *= 1.01;
      rising = rising && ElectronFluid(p).resistivity() > r0;
    }
    bool falling = true;
    double previous = 1e300, r50 = 0, r300 = 0;
    for (double T = 50; T <= 300; T += 10) {
      ElectronFluidOptions p = o;
      p.temperature = T, p.ee_length = o.ee_length * (150 / T) * (150 / T);
      const double r = ElectronFluid(p).resistivity();
      falling = falling && r < previous;
      previous = r;
      if (T == 50) r50 = r;
      if (T == 300) r300 = r;
    }
    std::printf("note  Gurzhi: ρ %.4g Ω at 50 K, %.4g Ω at 300 K (ℓ_ee ∝ T⁻², ℓ_mr held)\n", r50, r300);
    s.require("Gurzhi: ρ rises with ν on 300 channels and falls with temperature", rising && falling);
  }

  // 5. The energy balance.
  {
    const double E = 1e3, W = o.width, h = W / 2000;
    auto f = [&](double y) {
      const double u = fluid.velocity(y, E), du = fluid.velocity_gradient(y, E);
      return fluid.dynamic_viscosity() * du * du + o.density * fluid.mass() / fluid.relaxation_time() * u * u;
    };
    double sum = f(-W / 2) + f(W / 2);
    for (int i = 1; i < 2000; i++) sum += (i % 2 ? 4.0 : 2.0) * f(-W / 2 + i * h);
    const double lost = sum * h / 3, x = W / (2 * fluid.gurzhi_length());
    const double put = o.density * e * E * (e * E * fluid.relaxation_time() / fluid.mass()) * W * (1 - std::tanh(x) / x);
    s.check("energy balance: E j W = η∫u'² + (n m/τ)∫u²", std::abs(lost / put - 1), 1e-10);
  }

  // 6. Sharvin, the slit and the super-ballistic width.
  {
    calx::random::Stream rng(32, 1, 0, 0);
    const double kF = fluid.fermi_wavenumber(), pi = electron_constants::pi, unit = o.degeneracy * e * e / electron_constants::planck;
    double worst = 0;
    for (int k = 0; k < 100; k++) {
      const double w = 1e-8 + 1e-6 * rng.uniform();
      int modes = 0;
      for (int j = 1; j * pi / w < kF; j++) modes++;
      worst = std::max(worst, std::abs(fluid.sharvin_conductance(w) / unit - modes));
    }
    const double ws = calx::solvers::brent([&](double w) { return fluid.slit_conductance(w) - fluid.sharvin_conductance(w); }, 1e-12, 1e-3, 1e-22).x;
    const double e2 = std::abs(ws / fluid.superballistic_width() - 1);
    std::printf("note  slit at 1 µm: viscous %.4g mS, Sharvin %.4g mS (the manuscript's 2e²/h: %.4g mS); super-ballistic beyond %.4g nm (%.4g nm with 2e²/h)\n",
                1e3 * fluid.slit_conductance(1e-6), 1e3 * fluid.sharvin_conductance(1e-6), 1e3 * fluid.sharvin_conductance(1e-6) / 2,
                1e9 * fluid.superballistic_width(), 1e9 * fluid.superballistic_width() / 2);
    s.check("Sharvin counts g k_F w/π channels (within one); the super-ballistic width in closed form", worst < 1 ? e2 : 1.0, 1e-10);
  }

  // 7. The wall-plug account at 150 K.
  {
    const double room = 300, f = 0.2, signal = 10e-3, period = 10e-12;  // f declared (small cryocoolers near 150 K; from memory)
    const auto a = fluid.account(signal, period, room, f);
    const double expected = 1 / (1 + (room - o.temperature) / (o.temperature * f));
    std::printf("note  operation: a 10 mV signal for 10 ps dissipates %.3g J in the channel (the manuscript's target 1e-15 J), %.3g J at the wall plug "
                "with cooling; Johnson's floor at SNR 10 is %.3g J; momentum crosses the channel in %.3g ps (the manuscript's 100 GHz clock: 10 ps)\n",
                a.at(pc::Boundary::core), a.total(), fluid.johnson_floor(10), 1e12 * fluid.momentum_time());
    s.check("wall plug: core share 1/(1 + (T_room − T)/(T f)) with five boundaries missing", a.missing().size() == 5 ? std::abs(a.core_share() / expected - 1) : 1.0,
            1e-12);
  }

  // 8. The manuscript's viscosity.
  {
    ElectronFluidOptions p = o;
    p.ee_length = 150e-9;
    const double top = ElectronFluid(p).viscosity();
    p.ee_length = 50e-9;
    const double bottom = ElectronFluid(p).viscosity();
    std::printf("note  ν = v_F ℓ_ee/4 over ℓ_ee = 50–150 nm: %.4g–%.4g m²/s; the manuscript's 0.05–0.1 needs ℓ_ee = %.0f–%.0f nm\n", bottom, top,
                1e9 * 4 * 0.05 / o.fermi_velocity, 1e9 * 4 * 0.1 / o.fermi_velocity);
    s.require("finding: the manuscript's ν = 0.05–0.1 m²/s exceeds v_F ℓ_ee/4 over its own ℓ_ee range", top < 0.05);
  }
  return s.done();
}
