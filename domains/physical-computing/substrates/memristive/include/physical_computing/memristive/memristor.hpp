#pragma once
// physical_computing::memristive: the memristor, a resistor whose resistance remembers the charge that passed.
//
// The substrate. A thin film of titanium dioxide between platinum electrodes, part of it doped with oxygen
// vacancies (TiO_{2−x}, conducting) and the rest undoped (TiO₂, insulating); a current moves the boundary between
// them, so the resistance depends on the history of the current (Strukov, Snider, Stewart and Williams 2008). The
// current–voltage curve under a periodic drive is a loop pinched at the origin, whose lobes shrink as the
// frequency grows (Chua 1971; Chua 2014).
//
// The models.
// 1. The HP memristor (Strukov et al. 2008): the doped width w ∈ [0, D] sets M(w) = R_on w/D + R_off (1 − w/D), and
//    the vacancies drift linearly, ẇ = (μ_v R_on/D) i f(w/D), with Joglekar and Wolf's window f(x) = 1 − (2x − 1)^{2p}
//    (2009) or no window (f = 1). Without a window and inside the film, M is a function of the charge q alone,
//    M(q) = R_off − k (q − q₀) with k = (R_off − R_on) μ_v R_on/D², and the flux is φ = ∫ M dq; under a sinusoidal
//    current I₀ sin ωt from q = q₀, each lobe of the loop in the (i, v) plane encloses (2/3) k I₀³/ω, which tends to
//    zero as 1/ω: the collapse with frequency.
// 2. The bounded memristor of the monograph (ch. 38, its EC6 suite), ġ = α V (g_max − g)(g − g_min) − β (g − g₀),
//    I = g V: a phenomenological law kept here only to hold the monograph's closed forms to it (the lobe's area
//    (2/3) α W₀ V₀³ ω/(ω² + β²) and the net area of its ch. 38, to leading order in V₀).
// State: w (m) or g (S), the time. Parameters in SI; the HP defaults are those of Strukov et al. 2008's figure
// (R_on = 100 Ω, R_off = 16 kΩ, D = 10 nm, μ_v = 10⁻¹⁴ m² s⁻¹ V⁻¹), the bounded law's the monograph's (dimensionless).
// Noise: none here (variability and drift are in crossbar.hpp).
// Integrator: the classical Runge–Kutta method at a fixed step under a drive given as a function of time (fourth
// order); a state that leaves [0, D] without a window is clamped and flagged.
// Limits: linear drift (no nonlinear ionic transport at high fields, no threshold), one state variable, no
// temperature, no filament formation; the bounded law is not a device model.
// Checks: tests/check_memristor.cpp.

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "physical_computing/runtime/backend.hpp"

namespace physical_computing::memristive {

struct HPParameters {
  double resistance_on = 100;     // R_on, Ω (Strukov et al. 2008)
  double resistance_off = 16e3;   // R_off, Ω (Strukov et al. 2008)
  double thickness = 10e-9;       // D, m (Strukov et al. 2008)
  double mobility = 1e-14;        // μ_v, m² s⁻¹ V⁻¹ (Strukov et al. 2008)
  int window = 0;                 // Joglekar's exponent p; 0 for no window
};

class HPMemristor {
 public:
  explicit HPMemristor(HPParameters p = {}, double w0 = 0.1) : p_(p) {
    if (!(p_.resistance_on > 0 && p_.resistance_off > p_.resistance_on && p_.thickness > 0 && p_.mobility > 0 && p_.window >= 0))
      throw std::invalid_argument("physical_computing::memristive::HPMemristor: 0 < R_on < R_off, positive D and μ_v, p ≥ 0");
    set_state(w0);
  }
  const HPParameters& parameters() const { return p_; }
  double state() const { return w_; }  // w/D
  void set_state(double x) {
    if (!(x >= 0 && x <= 1)) throw std::invalid_argument("physical_computing::memristive::HPMemristor::set_state: w/D in [0, 1]");
    w_ = x;
  }
  double memristance() const { return memristance(w_); }
  double memristance(double x) const { return p_.resistance_on * x + p_.resistance_off * (1 - x); }
  // k = (R_off − R_on) μ_v R_on/D², Ω/C: the slope of M(q) without a window.
  double charge_slope() const { return (p_.resistance_off - p_.resistance_on) * p_.mobility * p_.resistance_on / (p_.thickness * p_.thickness); }
  double window(double x) const { return p_.window == 0 ? 1.0 : 1 - std::pow(2 * x - 1, 2 * p_.window); }
  bool left_film() const { return clamped_; }

  // dx/dt for a current i (x = w/D).
  double rate(double x, double current) const { return p_.mobility * p_.resistance_on / (p_.thickness * p_.thickness) * current * window(x); }

  // One RK4 step of length h from t under a current drive i(t) (current = true) or a voltage drive v(t).
  template <class Drive>
  void step(Drive&& drive, double t, double h, bool current) {
    auto f = [&](double x, double tt) {
      const double u = drive(tt);
      return rate(x, current ? u : u / memristance(std::clamp(x, 0.0, 1.0)));
    };
    const double k1 = f(w_, t), k2 = f(w_ + 0.5 * h * k1, t + 0.5 * h), k3 = f(w_ + 0.5 * h * k2, t + 0.5 * h), k4 = f(w_ + h * k3, t + h);
    double x = w_ + h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    if (x < 0 || x > 1) clamped_ = true, x = std::clamp(x, 0.0, 1.0);
    w_ = x;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "memristive", d.substrate = "TiO2 memristor (HP)";
    d.accepts = {tasks::Kind::function, tasks::Kind::filter};
    d.inputs = {{"voltage", "V"}};
    d.outputs = {{"current", "A"}};
    d.time_scale = p_.thickness * p_.thickness / (p_.mobility * 1.0);  // the time for 1 V to sweep the film
    d.materials.materials = {{"titanium dioxide", "the switching layer"}, {"platinum group metals", "Pt electrodes"}, {"silicon metal", "the substrate"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "Strukov et al. 2008 linear drift with Joglekar and Wolf's window";
    d.limits = {"linear drift", "one state variable", "no temperature", "no variability (crossbar.hpp)"};
    return d;
  }

 private:
  HPParameters p_;
  double w_ = 0.1;
  bool clamped_ = false;
};

// The monograph's bounded memristor (ch. 38, EC6).
struct BoundedMemristor {
  double gain = 3.2, relaxation = 0.35, g_min = 0.2, g_max = 1.8, g_rest = 0.5;  // α, β, g_min, g_max, g₀ (monograph EC6)

  double rate(double g, double v) const { return gain * v * (g_max - g) * (g - g_min) - relaxation * (g - g_rest); }
  double w0() const { return (g_max - g_rest) * (g_rest - g_min); }
  // The monograph's leading-order lobe area and net loop area (ch. 38).
  double claimed_lobe_area(double v0, double omega) const {
    return 2.0 / 3.0 * gain * w0() * v0 * v0 * v0 * omega / (omega * omega + relaxation * relaxation);
  }
  double claimed_net_area(double v0, double omega) const {
    const double b = relaxation;
    return 3 * std::acos(-1.0) * gain * gain * w0() * std::fabs(g_max + g_min - 2 * g_rest) * std::pow(v0, 4) * b * omega /
           (4 * (omega * omega + b * b) * (4 * omega * omega + b * b));
  }
  // One RK4 step of g under v(t).
  template <class Drive>
  double step(double g, Drive&& v, double t, double h) const {
    const double k1 = rate(g, v(t)), k2 = rate(g + 0.5 * h * k1, v(t + 0.5 * h)), k3 = rate(g + 0.5 * h * k2, v(t + 0.5 * h)),
                 k4 = rate(g + h * k3, v(t + h));
    return g + h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
  }
};

}  // namespace physical_computing::memristive
