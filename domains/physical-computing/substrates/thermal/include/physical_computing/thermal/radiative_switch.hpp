// A sky-facing radiative switch: a panel that sees the cold sky through the atmospheric window, its two
// fixed-emissivity states (the monograph's EC1 switch, ch15 §"Far-Field Atmospheric-Window Radiative Exchange"), and
// a vanadium dioxide emitter whose emissivity falls as it turns metallic, which makes the panel bistable at one solar
// load (ch15 §"Vanadium Dioxide Phase-Transition Emissivity Bistability", its theorem on saddle-node hysteresis).
//
// The model (the monograph's reduced balance, eq. ch15_reduced_ode). A panel of areal heat capacity C_A (J/(m² K))
// absorbs q (W/m², solar and other short-wave load), exports ε σ (T⁴ − T_sky⁴) through the window to a sky of
// effective temperature T_sky, and exchanges h (T − T_amb) with the air:
//
//   C_A dT/dt = q − R(T),   R(T) = ε(T) σ (T⁴ − T_sky⁴) + h (T − T_amb),
//
// σ = 2π⁵k⁴/(15h³c²) from physis's defining constants (radiation.hpp). For fixed ε, R is increasing and convex, so
// there is one equilibrium T*, approached at the rate (4εσT*³ + h)/C_A near it and at least h/C_A from anywhere
// (the monograph's lemma). Two states with different (ε, q) give the EC1 contrast ΔT = T*(1) − T*(0), enclosed by
// Δq_eff/(h + 4ε₁σT*(1)³) ≤ ΔT ≤ Δq_eff/(h + 4ε₁σT*(0)³) (its theorem; contrast_enclosure).
//
// The switching emitter. ε(T) = ε_cold + (ε_hot − ε_cold) φ with φ the metallic fraction of SwitchingEmissivity
// (radiation.hpp: logistic heating and cooling branches of width w centred at T_up ≥ T_down, the play rule inside
// the loop). With ε_hot < ε_cold (the monograph's inverted cavity, 0.92 → 0.18) R can fold: on each branch the
// equilibria at a load q are the roots of R_branch(T) = q, stable where R′ > 0. The bistable window of loads is
// (q₋, q₊), q₊ the local maximum of the heating branch's R (the jump up) and q₋ the local minimum of the cooling
// branch's (the jump down); with no intrinsic hysteresis (T_up = T_down) these are the folds of one curve. The
// monograph's gain Γ = Δε σ(T_c⁴ − T_sky⁴)/(4w(h + 4ε̄σT_c³)) > 1 is its sufficient condition (R′(T_c) =
// G₀(1 − Γ)), and its estimate of the window freezes σ(T⁴ − T_sky⁴) and the background slope at T_c, giving
// 2G₀w(2Γz − 2 artanh z), z = √(1 − 1/Γ), and the lower bound 2G₀w(Γ − 1 − ln Γ); window() finds the folds
// exactly instead.
//
// Thermodynamics (the monograph's eq. ch15_entropy_carnot): at steady state the three reservoirs (sun at T_☉, air,
// sky) gain entropy at σ̇ = P_rad(1/T_sky − 1/T_amb) + q(1/T_amb − 1/T_☉) per unit area, treating each as a heat
// bath (a photon gas's entropy flux carries a factor 4/3 that this leaves out; kept as the monograph writes it).
//
// The integrator: classical Runge–Kutta (calx) on T with the play rule applied at every stage from the step's
// starting fraction, and once more at the end of the step (the rule is rate-independent, so this is exact while T
// is monotone within a step; first order in h where T turns inside a step). Brent's method (calx) for equilibria
// and folds, after a scan on a 0.01 K grid.
//
// State and parameters (SI): T in K, φ in [0, 1], q and fluxes in W/m², h in W/(m² K), C_A in J/(m² K). No noise:
// the monograph's switch is deterministic (its own TUR estimate puts thermal noise at 10⁻¹² relative). Limits: one
// lumped node, grey emitter within the window and a sky reduced to one temperature, the transition a declared
// two-branch logistic (not a Bruggeman medium), far field only: the near-field transistor of ch15 is not built,
// since the chapter gives no usable law for its heat-transfer coefficient beyond the general Rytov formalism.
// Checks: tests/check_radiative_switch.cpp.
#pragma once

#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

#include <calx/integrators/runge_kutta.hpp>
#include <calx/solvers/roots.hpp>

#include <physical_computing/runtime/backend.hpp>
#include <physical_computing/thermal/radiation.hpp>

namespace physical_computing::thermal {

struct SkyEnvironment {
  double ambient = 300.0;   // T_amb, K
  double sky = 245.0;       // T_sky, the window's effective sky temperature, K
  double convection = 4.5;  // h, W/(m² K)

  void validate() const {
    if (!(sky > 0 && ambient > sky && convection > 0)) throw std::invalid_argument("physical_computing::thermal::SkyEnvironment: 0 < T_sky < T_amb, h > 0");
  }
  // ε σ (T⁴ − T_sky⁴), the net radiative export, W/m².
  double radiative(double emissivity, double T) const { return emissivity * stefan_boltzmann() * (std::pow(T, 4) - std::pow(sky, 4)); }
  // F(T) = εσ(T⁴ − T_sky⁴) + h(T − T_amb) − q.
  double balance(double emissivity, double absorbed, double T) const { return radiative(emissivity, T) + convection * (T - ambient) - absorbed; }
  // The unique positive root of F for fixed ε (Brent on (0, max(T_amb + q/h, T_sky) + 1], where F changes sign).
  double equilibrium(double emissivity, double absorbed) const {
    validate();
    if (!(emissivity > 0 && emissivity <= 1 && absorbed >= 0)) throw std::invalid_argument("SkyEnvironment::equilibrium: ε in (0, 1], q ≥ 0");
    const double hi = std::fmax(ambient + absorbed / convection, sky) + 1;
    return calx::solvers::brent([&](double T) { return balance(emissivity, absorbed, T); }, 1e-3, hi, 1e-13).x;
  }
  // (4εσT³ + h)/C_A, the rate of return to T* (1/s).
  double relaxation_rate(double emissivity, double T, double areal_capacity) const { return (4 * emissivity * stefan_boltzmann() * T * T * T + convection) / areal_capacity; }
  // σ̇ = P_rad(1/T_sky − 1/T_amb) + q(1/T_amb − 1/T_sun) at the equilibrium, W/(m² K).
  double entropy_production(double emissivity, double absorbed, double sun_temperature) const {
    const double T = equilibrium(emissivity, absorbed);
    return radiative(emissivity, T) * (1 / sky - 1 / ambient) + absorbed * (1 / ambient - 1 / sun_temperature);
  }
};

// The two-state contrast and the monograph's enclosure of it.
struct ContrastEnclosure {
  double cool = 0, warm = 0;    // T*(0), T*(1), K
  double drive = 0;             // Δq_eff = (q₁ − q₀) + (ε₀ − ε₁)σ(T*(0)⁴ − T_sky⁴), W/m²
  double lower = 0, upper = 0;  // Δq_eff/(h + 4ε₁σT*(1)³) and Δq_eff/(h + 4ε₁σT*(0)³), K
  double contrast() const { return warm - cool; }
};

inline ContrastEnclosure contrast_enclosure(const SkyEnvironment& env, double eps0, double q0, double eps1, double q1) {
  ContrastEnclosure c;
  c.cool = env.equilibrium(eps0, q0), c.warm = env.equilibrium(eps1, q1);
  const double s = stefan_boltzmann();
  c.drive = (q1 - q0) + (eps0 - eps1) * s * (std::pow(c.cool, 4) - std::pow(env.sky, 4));
  c.lower = c.drive / (env.convection + 4 * eps1 * s * std::pow(c.warm, 3));
  c.upper = c.drive / (env.convection + 4 * eps1 * s * std::pow(c.cool, 3));
  return c;
}

class RadiativeSwitch {
 public:
  struct Window {
    double lower = 0, upper = 0;                 // q₋ and q₊, W/m²
    double jump_up_at = 0, jump_down_at = 0;     // the folds: T where the heating branch peaks, where the cooling branch dips, K
    double width() const { return upper - lower; }
  };

  RadiativeSwitch(SkyEnvironment env, SwitchingEmissivity emissivity, double areal_capacity, double absorbed)
      : env_(env), eps_(emissivity), c_(areal_capacity), q_(absorbed) {
    env_.validate(), eps_.validate();
    if (!(areal_capacity > 0 && absorbed >= 0)) throw std::invalid_argument("RadiativeSwitch: C_A > 0, q ≥ 0");
    T_ = env_.equilibrium(eps_.cold, q_), phi_ = eps_.follow(0.0, T_);
  }

  // The monograph's inverted VO₂ cavity under EC1's sky: ε 0.92 → 0.18, centred at T_c = 295 K, w = 2 K, the given
  // intrinsic hysteresis split about T_c; C_A = 1e3 J/(m² K) (its "thermal mass C_A ∼ 10³"); the load q_sym.
  static RadiativeSwitch monograph(double hysteresis = 0) {
    SwitchingEmissivity e{0.92, 0.18, 295 + hysteresis / 2, 295 - hysteresis / 2, 2.0};
    RadiativeSwitch r(SkyEnvironment{}, e, 1e3, 0);
    r.set_absorbed(r.symmetric_forcing());
    r.set_state(r.environment().equilibrium(e.cold, r.absorbed()), 0);
    return r;
  }

  const SkyEnvironment& environment() const { return env_; }
  const SwitchingEmissivity& emissivity_law() const { return eps_; }
  double areal_capacity() const { return c_; }
  double absorbed() const { return q_; }
  double temperature() const { return T_; }
  double fraction() const { return phi_; }
  double emissivity() const { return eps_.of_fraction(phi_); }
  double time() const { return t_; }
  void set_absorbed(double q) {
    if (!(q >= 0)) throw std::invalid_argument("RadiativeSwitch::set_absorbed: q ≥ 0");
    q_ = q;
  }
  // T and the fraction the play rule then gives from φ.
  void set_state(double T, double phi) { T_ = T, phi_ = eps_.follow(phi, T); }

  double rejection(double T, double phi) const { return env_.radiative(eps_.of_fraction(phi), T) + env_.convection * (T - env_.ambient); }
  double rejection_on_branch(double T, bool heating) const { return env_.radiative(eps_.on_branch(T, heating), T) + env_.convection * (T - env_.ambient); }
  // R′ on a branch: h + 4εσT³ + ε′σ(T⁴ − T_sky⁴).
  double rejection_slope_on_branch(double T, bool heating) const {
    const double s = stefan_boltzmann();
    return env_.convection + 4 * eps_.on_branch(T, heating) * s * T * T * T + eps_.slope_on_branch(T, heating) * s * (std::pow(T, 4) - std::pow(env_.sky, 4));
  }

  double centre() const { return 0.5 * (eps_.T_up + eps_.T_down); }
  // The monograph's G₀ = h + 4ε̄σT_c³, Γ, q_sym = ε̄σ(T_c⁴ − T_sky⁴) + h(T_c − T_amb), at T_c = the centre.
  double background_slope() const { return env_.convection + 4 * 0.5 * (eps_.cold + eps_.hot) * stefan_boltzmann() * std::pow(centre(), 3); }
  double feedback_gain() const {
    const double Tc = centre();
    return std::fabs(eps_.cold - eps_.hot) * stefan_boltzmann() * (std::pow(Tc, 4) - std::pow(env_.sky, 4)) / (4 * eps_.width * background_slope());
  }
  double symmetric_forcing() const {
    const double Tc = centre();
    return env_.radiative(0.5 * (eps_.cold + eps_.hot), Tc) + env_.convection * (Tc - env_.ambient);
  }
  // 2G₀w(Γ − 1 − ln Γ), the monograph's lower bound on the window (no intrinsic hysteresis).
  double window_bound() const {
    const double g = feedback_gain();
    return 2 * background_slope() * eps_.width * (g - 1 - std::log(g));
  }
  // 2G₀w(2Γz − 2 artanh z), the monograph's frozen-prefactor estimate of the window.
  double window_estimate() const {
    const double g = feedback_gain(), z = std::sqrt(1 - 1 / g);
    return 2 * background_slope() * eps_.width * (2 * g * z - 2 * std::atanh(z));
  }

  // The folds of each branch (zeros of R′ between T_sky and T_amb + 200 K), in increasing T.
  std::vector<double> folds(bool heating) const {
    return roots([&](double T) { return rejection_slope_on_branch(T, heating); }, env_.sky + 1e-6, env_.ambient + 200);
  }
  // q₊ at the heating branch's first fold (a maximum), q₋ at the cooling branch's last fold (a minimum).
  Window window() const {
    const auto up = folds(true), down = folds(false);
    if (up.size() < 2 || down.size() < 2) throw std::domain_error("RadiativeSwitch::window: the branches do not fold (the feedback is too weak)");
    return {rejection_on_branch(down.back(), false), rejection_on_branch(up.front(), true), up.front(), down.back()};
  }
  // The equilibria on a branch at load q, in increasing T.
  std::vector<double> equilibria(double q, bool heating) const {
    return roots([&](double T) { return rejection_on_branch(T, heating) - q; }, env_.sky + 1e-6, env_.ambient + q / env_.convection + 1);
  }

  // Holds the load for `duration` (s), RK4 steps of at most h (s).
  void evolve(double duration, double h) {
    const auto steps = static_cast<long>(std::ceil(duration / h - 1e-9));
    if (steps <= 0) return;
    const double dt = duration / static_cast<double>(steps);
    for (long k = 0; k < steps; k++) {
      const double phi0 = phi_;
      std::array<double, 1> x{T_};
      calx::integrators::rk4<1>([&](const std::array<double, 1>& y, std::array<double, 1>& dy) { dy[0] = (q_ - rejection(y[0], eps_.follow(phi0, y[0]))) / c_; }, x, dt);
      T_ = x[0], phi_ = eps_.follow(phi0, T_), t_ += dt;
    }
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "sky-facing radiative switch with a VO2 emitter";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"absorbed short-wave load", "W/m^2"}};
    d.outputs = {{"panel temperature", "K"}, {"window emissivity", "1"}};
    d.time_scale = c_ / (env_.convection + 4 * eps_.cold * stefan_boltzmann() * std::pow(env_.ambient, 3));
    d.power = 0;  // no electrical power; the load is sunlight and the sink the sky
    d.materials.materials = {{"vanadium", "the VO2 shutter whose emissivity switches"}, {"aluminium", "the mirror of the cavity"}, {"silica", "the emitter beneath the shutter"}};
    d.materials.hazards = {"vanadium pentoxide, to which VO2 oxidises, is possibly carcinogenic to humans (IARC Group 2B, Monographs vol. 86, 2006; from memory, to be checked)"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.materials.operating_temperature = env_.ambient;
    d.model = "lumped panel C_A dT/dt = q − εσ(T⁴ − T_sky⁴) − h(T − T_amb), ε from a two-branch logistic metallic fraction with the play rule; RK4";
    d.limits = {"one lumped node and one effective sky temperature", "grey window emissivity, declared transition", "far field only", "deterministic: weather is an input, not noise"};
    return d;
  }

 private:
  template <class F>
  static std::vector<double> roots(F f, double lo, double hi) {
    std::vector<double> r;
    const double step = 0.01;
    double a = lo, fa = f(a);
    while (a < hi) {
      const double b = std::fmin(a + step, hi), fb = f(b);
      if (fa == 0) r.push_back(a);
      else if (fa * fb < 0) r.push_back(calx::solvers::brent(f, a, b, 1e-13).x);
      a = b, fa = fb;
    }
    return r;
  }

  SkyEnvironment env_;
  SwitchingEmissivity eps_;
  double c_, q_;
  double T_ = 0, phi_ = 0, t_ = 0;
};

}  // namespace physical_computing::thermal
