// Active nematic defects as strands of a braid: ±1/2 disclinations of a planar active nematic moved as overdamped
// point particles, exchanged by traps, and their worldlines read as braid words (the monograph's ch. 27 and the
// braid part of its suite EC4).
//
// The defects. physis::continuum holds the passive part: the one-constant director θ = θ₀ + Σ q_k atan2(y − y_k,
// x − x_k) and the Coulomb-like force F_i = 2πK Σ_j q_i q_j (r_i − r_j)/r_ij² between defects (de Gennes and Prost
// 1993, §4.2), like charges repelling. Each defect moves overdamped with a drag ζ per unit length,
//
//   ζ ṙ_i = F_i + ζ v₀ ĥ_i [q_i = +1/2] + k (r_i^trap(t) − r_i) [trapped] + ζ √(2D) ξ_i(t),               (1)
//
// with a self-propulsion speed v₀ along a heading ĥ_i for +1/2 defects, an optional harmonic trap of stiffness k
// whose centre the protocol moves, and white noise of diffusivity D.
//
// The active force, derived. With the active stress σ^a = −α Q (Simha and Ramaswamy 2002; α > 0 extensile in the
// convention of Marchetti et al. 2013, from memory, to be checked) and Q = S(n n − I/2), the active force on the
// material in a disc of radius R about a defect is −α ∫ ∇·Q dA = −α ∮ Q n̂ dl (divergence theorem). For an isolated
// +1/2 with θ = φ/2 + θ₀ the integrand Q n̂ is (S/2)(cos 2θ₀, sin 2θ₀) at every point of the circle, so the force
// is −απSR (cos 2θ₀, sin 2θ₀): along the defect's axis, towards its rounded end when α > 0. For a −1/2 the integrand
// averages to zero, so a −1/2 is not self-driven. Balanced against a substrate friction γ_s per unit area acting on
// the same disc, the speed is v₀ = αS/(γ_s R): it depends on the radius over which the force is taken. core_force
// evaluates the boundary integral numerically, with the director of all the defects present, so that it can be
// held to these closed forms.
//
// Exchanges. Three or more defects sit in traps at fixed sites; an exchange of the defects at two neighbouring sites
// turns their trap centres about the sites' midpoint by ±π with the smooth schedule s(t) = (1 − cos πt/T)/2. The
// worldlines are recorded as kinesis::braids::Samples and read as a braid on a line (kinesis's reading,
// counterclockwise half-exchanges positive); a counterclockwise exchange of the sites i and i + 1 is σ_i.
//
// Representations. reduced_burau gives the (n − 1)-dimensional reduced Burau matrix of a braid at a complex t, in
// the convention ρ(σ₁) = [[−t, 1], [0, 1]], ρ(σ₂) = [[1, 0], [t, −t]] for n = 3 (the monograph's eq. for B₃),
// products taken left to right as morphe's unreduced burau is; its trace is the unreduced trace less one.
//
// Numerics. (1) by fourth-order Runge–Kutta for the drift; the noise increment √(2DΔt) ξ, from calx's keyed
// streams, is added after each drift step (additive noise: strong order one). An annihilation time is found by
// bisecting the last step, to the accuracy of the step's Runge–Kutta solution.
//
// Limits: defects as point particles with fixed headings (in an active nematic the heading of a +1/2 turns with the
// director and the flow); no Q-tensor or nematohydrodynamics, no flow-mediated interactions, no nucleation of
// pairs; the drag is a parameter (it grows logarithmically with the system); one elastic constant. Units are the
// caller's: the checks use K = ζ = 1 and the trap spacing as the length. Checks: tests/check_active_nematic.cpp.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/random/stream.hpp>
#include <kinesis/braids/trajectories.hpp>
#include <morphe/algebra/braid.hpp>
#include <physis/continuum/nematic.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::soft_matter {

// ---- the active force on a defect's core ----------------------------------------------------------------------

// −α ∮ Q n̂ dl around the circle of radius R about defect `which`, Q = S(n n − I/2) with the director of all the
// defects (physis defect_field with offset theta0); the trapezoidal rule on `points` nodes (spectral for this
// smooth periodic integrand while no other defect lies near the circle). Force per unit thickness.
inline std::array<double, 2> core_force(const std::vector<physis::continuum::Defect>& defects, std::size_t which, double alpha, double S,
                                        double R, std::size_t points = 256, double theta0 = 0) {
  if (which >= defects.size()) throw std::invalid_argument("core_force: no such defect");
  const double cx = defects[which].x, cy = defects[which].y;
  double fx = 0, fy = 0;
  for (std::size_t k = 0; k < points; k++) {
    const double phi = 2 * std::numbers::pi * (static_cast<double>(k) + 0.5) / static_cast<double>(points);
    const double nx = std::cos(phi), ny = std::sin(phi);
    const double th = physis::continuum::defect_field(defects, cx + R * nx, cy + R * ny, theta0);
    const double qxx = 0.5 * S * std::cos(2 * th), qxy = 0.5 * S * std::sin(2 * th);
    fx += qxx * nx + qxy * ny;
    fy += qxy * nx - qxx * ny;
  }
  const double dl = 2 * std::numbers::pi * R / static_cast<double>(points);
  return {-alpha * fx * dl, -alpha * fy * dl};
}

// The closed form for an isolated +1/2 with θ = φ/2 + θ₀: −απSR (cos 2θ₀, sin 2θ₀).
inline std::array<double, 2> plus_half_core_force(double alpha, double S, double R, double theta0) {
  const double f = -alpha * std::numbers::pi * S * R;
  return {f * std::cos(2 * theta0), f * std::sin(2 * theta0)};
}

// The speed when that force is balanced by a substrate friction γ_s per unit area over the same disc: αS/(γ_s R).
inline double self_propulsion_speed(double alpha, double S, double friction_per_area, double R) { return alpha * S / (friction_per_area * R); }

// ---- closed forms for a ±1/2 pair ------------------------------------------------------------------------------------

// The relative attraction of a ±1/2 pair, ṙ = −c/r with c = πK/ζ (each defect moving at πK/(2ζr)).
inline double pair_constant(double K, double drag) { return std::numbers::pi * K / drag; }

// A passive pair from r0 to the core distance a: ζ(r0² − a²)/(2πK).
inline double passive_meeting_time(double K, double drag, double r0, double a) { return drag * (r0 * r0 - a * a) / (2 * std::numbers::pi * K); }

// The +1/2 heading at v0 towards the −1/2: ṙ = −v0 − c/r, T = (r0 − a)/v0 − (c/v0²) ln((v0 r0 + c)/(v0 a + c)).
inline double head_on_meeting_time(double K, double drag, double v0, double r0, double a) {
  const double c = pair_constant(K, drag);
  return (r0 - a) / v0 - c / (v0 * v0) * std::log((v0 * r0 + c) / (v0 * a + c));
}

// The +1/2 heading away: ṙ = v0 − c/r. The pair unbinds when v0 > c/r0; otherwise it meets after
// T = −(r0 − a)/v0 − (c/v0²) ln((c − v0 r0)/(c − v0 a)).
inline double unbinding_speed(double K, double drag, double r0) { return pair_constant(K, drag) / r0; }
inline double receding_meeting_time(double K, double drag, double v0, double r0, double a) {
  const double c = pair_constant(K, drag);
  if (v0 * r0 >= c) return std::numeric_limits<double>::infinity();
  return -(r0 - a) / v0 - c / (v0 * v0) * std::log((c - v0 * r0) / (c - v0 * a));
}

// ---- the film of defects ---------------------------------------------------------------------------------------------

struct ActiveDefect {
  double x = 0, y = 0;
  double q = 0.5;        // ±1/2
  double heading = 0;    // direction of self-propulsion (rad), read only for q = +1/2
};

struct FilmParameters {
  double K = 1;          // one elastic constant (N, or the caller's unit)
  double drag = 1;       // ζ per unit length
  double v0 = 0;         // self-propulsion speed of a +1/2
  double trap = 0;       // k, trap stiffness per unit length (0: no traps)
  double diffusion = 0;  // D
  std::uint64_t seed = 27;
};

class DefectFilm {
 public:
  explicit DefectFilm(FilmParameters p = {}) : p_(p) {}

  void add(ActiveDefect d) {
    defects_.push_back(d);
    targets_.push_back({d.x, d.y});
  }
  const std::vector<ActiveDefect>& defects() const { return defects_; }
  const FilmParameters& parameters() const { return p_; }
  double time() const { return t_; }

  // Trap sites: defect i starts in site i; site_of() tells where each defect now sits.
  void set_sites(const std::vector<kinesis::braids::Point>& sites) {
    if (sites.size() != defects_.size()) throw std::invalid_argument("set_sites: one site per defect");
    sites_ = sites;
    occupant_.resize(sites.size());
    for (std::size_t i = 0; i < sites.size(); i++) occupant_[i] = i, targets_[i] = {sites[i].x, sites[i].y};
  }
  std::size_t occupant(std::size_t site) const { return occupant_.at(site); }

  // The velocities of (1) without the noise.
  std::vector<std::array<double, 2>> drift(const std::vector<ActiveDefect>& d) const {
    std::vector<physis::continuum::Defect> pd(d.size());
    for (std::size_t i = 0; i < d.size(); i++) pd[i] = {d[i].x, d[i].y, d[i].q};
    auto f = physis::continuum::defect_forces(pd, p_.K);
    for (std::size_t i = 0; i < d.size(); i++) {
      f[i][0] /= p_.drag, f[i][1] /= p_.drag;
      if (d[i].q > 0.25) f[i][0] += p_.v0 * std::cos(d[i].heading), f[i][1] += p_.v0 * std::sin(d[i].heading);
      if (p_.trap > 0) f[i][0] += p_.trap / p_.drag * (targets_[i][0] - d[i].x), f[i][1] += p_.trap / p_.drag * (targets_[i][1] - d[i].y);
    }
    return f;
  }

  // One Runge–Kutta step of the drift from state d (trap centres held over the step), returned.
  std::vector<ActiveDefect> rk4(const std::vector<ActiveDefect>& d, double h) const {
    const auto shift = [](std::vector<ActiveDefect> s, const std::vector<std::array<double, 2>>& v, double c) {
      for (std::size_t i = 0; i < s.size(); i++) s[i].x += c * v[i][0], s[i].y += c * v[i][1];
      return s;
    };
    const auto k1 = drift(d), k2 = drift(shift(d, k1, h / 2)), k3 = drift(shift(d, k2, h / 2)), k4 = drift(shift(d, k3, h));
    std::vector<ActiveDefect> out = d;
    for (std::size_t i = 0; i < d.size(); i++) {
      out[i].x += h / 6 * (k1[i][0] + 2 * k2[i][0] + 2 * k3[i][0] + k4[i][0]);
      out[i].y += h / 6 * (k1[i][1] + 2 * k2[i][1] + 2 * k3[i][1] + k4[i][1]);
    }
    return out;
  }

  // One step of (1) with the noise; the stream is the film's own (seed, 27, realisation, 0).
  void step(double h) {
    defects_ = rk4(defects_, h);
    if (p_.diffusion > 0) {
      const double s = std::sqrt(2 * p_.diffusion * h);
      for (auto& d : defects_) d.x += s * rng_.normal(), d.y += s * rng_.normal();
    }
    t_ += h;
  }
  void set_realisation(std::uint32_t r) { rng_ = calx::random::Stream(p_.seed, 27, r, 0); }

  // Integrate a two-defect film until the pair is closer than `core`, returning the time at which it is (by
  // bisection of the last step), or +∞ if it is not reached by max_time. Deterministic (the noise is ignored).
  double run_until_meeting(double core, double max_time, double h) {
    if (defects_.size() != 2) throw std::invalid_argument("run_until_meeting: a pair");
    const auto gap = [](const std::vector<ActiveDefect>& d) { return std::hypot(d[0].x - d[1].x, d[0].y - d[1].y); };
    while (t_ < max_time) {
      auto next = rk4(defects_, h);
      if (gap(next) < core) {
        double lo = 0, hi = h;
        for (int it = 0; it < 60; it++) {
          const double mid = 0.5 * (lo + hi);
          (gap(rk4(defects_, mid)) < core ? hi : lo) = mid;
        }
        defects_ = rk4(defects_, hi);
        t_ += hi;
        return t_;
      }
      defects_ = next;
      t_ += h;
    }
    return std::numeric_limits<double>::infinity();
  }

  // The current separation of a pair.
  double separation(std::size_t a = 0, std::size_t b = 1) const { return std::hypot(defects_[a].x - defects_[b].x, defects_[a].y - defects_[b].y); }

  // Hold the traps still for `duration`, recording every `every` steps into the samples.
  void hold(double duration, double h, kinesis::braids::Samples& rec, std::size_t every = 1) {
    const auto n = static_cast<std::size_t>(std::llround(duration / h));
    for (std::size_t k = 0; k < n; k++) {
      step(h);
      if ((k + 1) % every == 0) record(rec);
    }
  }

  // Exchange the defects at sites i and i + 1 (0-based), counterclockwise (σ_{i+1}) when sign > 0, over `duration`.
  void exchange(std::size_t i, int sign, double duration, double h, kinesis::braids::Samples& rec, std::size_t every = 1) {
    if (i + 1 >= sites_.size()) throw std::invalid_argument("exchange: no such pair of sites");
    const std::size_t a = occupant_[i], b = occupant_[i + 1];
    const double mx = 0.5 * (sites_[i].x + sites_[i + 1].x), my = 0.5 * (sites_[i].y + sites_[i + 1].y);
    const double ax = sites_[i].x - mx, ay = sites_[i].y - my;
    const auto n = static_cast<std::size_t>(std::llround(duration / h));
    for (std::size_t k = 0; k < n; k++) {
      // centres at the middle of the step (held over it)
      const double tm = (static_cast<double>(k) + 0.5) * h;
      const double angle = (sign > 0 ? 1 : -1) * std::numbers::pi * 0.5 * (1 - std::cos(std::numbers::pi * tm / duration));
      const double c = std::cos(angle), s = std::sin(angle);
      targets_[a] = {mx + c * ax - s * ay, my + s * ax + c * ay};
      targets_[b] = {mx - c * ax + s * ay, my - s * ax - c * ay};
      step(h);
      if ((k + 1) % every == 0) record(rec);
    }
    targets_[a] = {sites_[i + 1].x, sites_[i + 1].y};
    targets_[b] = {sites_[i].x, sites_[i].y};
    occupant_[i] = b, occupant_[i + 1] = a;
  }

  void record(kinesis::braids::Samples& rec) const {
    std::vector<kinesis::braids::Point> at(defects_.size());
    for (std::size_t i = 0; i < defects_.size(); i++) at[i] = {defects_[i].x, defects_[i].y};
    rec.times.push_back(t_);
    rec.at.push_back(at);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "soft-matter", d.substrate = "active nematic film with defects held and exchanged by traps";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::function};
    d.inputs = {{"trap trajectories (exchange protocol)", "m"}};
    d.outputs = {{"defect worldlines", "m"}, {"braid word read from them", "1"}};
    double spacing = 1;
    if (sites_.size() >= 2) spacing = std::hypot(sites_[1].x - sites_[0].x, sites_[1].y - sites_[0].y);
    d.time_scale = p_.drag * spacing * spacing / p_.K;  // ζℓ²/K in the caller's units
    d.materials.materials = {{"microtubule bundles", "the active nematic"},
                             {"kinesin motor clusters", "the activity"},
                             {"adenosine triphosphate", "the fuel"},
                             {"water, oil", "the interface the film forms on"}};
    d.materials.hazards = {};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "overdamped point defects with Coulomb-like elastic forces (physis nematic), self-propelled +1/2, harmonic traps";
    d.limits = {"point defects with fixed headings", "no Q-tensor or flow", "no pair nucleation", "drag is a parameter"};
    return d;
  }

 private:
  FilmParameters p_;
  std::vector<ActiveDefect> defects_;
  std::vector<std::array<double, 2>> targets_;
  std::vector<kinesis::braids::Point> sites_;
  std::vector<std::size_t> occupant_;
  double t_ = 0;
  calx::random::Stream rng_{27, 27, 0, 0};
};

// ---- the reduced Burau representation ------------------------------------------------------------------------------

using ComplexMatrix = std::vector<std::vector<std::complex<double>>>;

inline ComplexMatrix complex_identity(std::size_t n) {
  ComplexMatrix m(n, std::vector<std::complex<double>>(n, 0.0));
  for (std::size_t i = 0; i < n; i++) m[i][i] = 1.0;
  return m;
}
inline ComplexMatrix operator*(const ComplexMatrix& a, const ComplexMatrix& b) {
  const std::size_t n = a.size();
  ComplexMatrix c(n, std::vector<std::complex<double>>(n, 0.0));
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t k = 0; k < n; k++)
      for (std::size_t j = 0; j < n; j++) c[i][j] += a[i][k] * b[k][j];
  return c;
}

// ρ(b) at t, (n − 1) × (n − 1): ρ(σ_i) is the identity but for row i (1-based), which reads t, −t, 1 in the columns
// i − 1, i, i + 1 (those that exist); ρ(σ_i⁻¹)'s row reads 1, −1/t, 1/t.
inline ComplexMatrix reduced_burau(const morphe::algebra::Braid& b, std::complex<double> t) {
  const std::size_t n = b.strands;
  if (n < 2) throw std::invalid_argument("reduced_burau: at least two strands");
  const std::size_t m = n - 1;
  ComplexMatrix r = complex_identity(m);
  for (int l : b.word) {
    const std::size_t i = static_cast<std::size_t>(std::abs(l));  // 1-based
    ComplexMatrix g = complex_identity(m);
    const std::size_t row = i - 1;
    if (l > 0) {
      g[row][row] = -t;
      if (row >= 1) g[row][row - 1] = t;
      if (row + 1 < m) g[row][row + 1] = 1.0;
    } else {
      g[row][row] = -1.0 / t;
      if (row >= 1) g[row][row - 1] = 1.0;
      if (row + 1 < m) g[row][row + 1] = 1.0 / t;
    }
    r = r * g;
  }
  return r;
}

inline std::complex<double> trace(const ComplexMatrix& m) {
  std::complex<double> s = 0;
  for (std::size_t i = 0; i < m.size(); i++) s += m[i][i];
  return s;
}

// The Frobenius norm of a − b.
inline double frobenius_distance(const ComplexMatrix& a, const ComplexMatrix& b) {
  double s = 0;
  for (std::size_t i = 0; i < a.size(); i++)
    for (std::size_t j = 0; j < a.size(); j++) s += std::norm(a[i][j] - b[i][j]);
  return std::sqrt(s);
}

}  // namespace physical_computing::soft_matter
