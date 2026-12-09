// Logic by colliding chemical waves in an excitable BZ channel, and a gap of light that blocks them (class B of
// the chemistry manuscripts, wave-based computation; engine CC5, part 2).
//
// The substrate is a one-dimensional channel of the photosensitive Belousov–Zhabotinsky medium in a gel, held in
// its excitable regime: at rest, but a disturbance above threshold runs a trigger pulse (the Oregonator of Tyson and
// Fife 1980, oregonator.hpp, with f beyond the upper Hopf point; Krug, Pohlmann and Kuhnert 1990 for light as a
// bromide source φ). A pulse leaves the medium refractory behind it, so two pulses that meet head on annihilate:
// neither can enter the other's refractory tail (Tóth and Showalter 1995, *J. Chem. Phys.* 103, 2058, and
// Steinbock, Kettunen and Showalter 1996, *J. Phys. Chem.* 100, 18970, built gates from this and from gaps). A
// pulse that reaches a no-flux end dies there too, as if meeting its mirror image.
//
// The collision gate. Input A launches a pulse at the left end, input B at the right end. A detector near each far
// end, read after half the crossing time (so that a pulse leaving its own end is not counted), sees a pulse only if
// the other input alone was given: the right detector computes A ∧ ¬B, the left ¬A ∧ B, and their disjunction
// A ⊕ B. The manuscripts' engine shows this on a FitzHugh–Nagumo caricature; here it runs on the Oregonator.
//
// The gap. Light raises the bromide source φ; for φ > 1/4 the fast subsystem ε u' = u(1 − u) − (f v + φ)(u − q)/(u + q)
// has no excited branch at all when u ≫ q (since u(1 − u) ≤ 1/4), so an illuminated stretch is not excitable. A pulse
// crosses a dark-to-light-to-dark gap narrower than a critical width, carried over by diffusion, and dies in a wider
// one: a gate whose control is light (the pulse passes exactly when the gap is dark or narrow). critical_gap()
// finds the width by bisection on the lattice.
//
// State and parameters (scaled, the Oregonator's own units): u (HBrO₂) and v (oxidised catalyst) at each site of a
// chain of spacing h, the activator diffusing with D_u = 1, the catalyst immobile (gel); ε, q, f, φ as in
// oregonator.hpp. Time is in units of the catalyst's relaxation time; length in units of √(D_u × that time).
//
// Integrator: physis::chemistry::FieldKinetics through BZArray (one cell per site), split step implicit in the stiff
// kinetics, step min(half the diffusive limit, ε/4); spacing 0.1 resolves the front (about √(εD_u) = 0.2 wide; on a
// coarser lattice propagation fails, the lattice pinning it). Noise: none (the gate is deterministic).
//
// Limits: one dimension; the scaled Oregonator, not a recipe; a pulse's arrival read by a threshold on u at a
// probe; no curvature effects (which in two dimensions set the critical size of an opening, Tóth and Showalter); the
// light enters as a bromide source only. Checks: tests/check_wave_gates.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <vector>

#include <physical_computing/chemical/bz_array.hpp>
#include <physical_computing/chemical/oregonator.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

// The excitable medium: the default Oregonator with f a margin beyond its upper Hopf point.
inline Oregonator excitable_medium(double margin = 0.3) {
  Oregonator o;
  const auto hopf = hopf_points_in_f(o);
  if (hopf.size() != 2) throw std::runtime_error("excitable_medium: the Oregonator should have two Hopf points in f");
  o.f = hopf[1] + margin;
  return o;
}

// A chain of excitable sites with no-flux ends, each with its own light φ(x).
class ExcitableChannel {
 public:
  struct Probe {
    double x = 0;        // where
    double after = 0;    // read only from this time on
    double peak = 0;     // the largest u seen while read
    double first = -1;   // the first time u crossed the threshold while read (−1: never)
  };

  ExcitableChannel(const Oregonator& medium, double length, double spacing, const std::function<double(double)>& light = {})
      : spacing_(spacing), n_(static_cast<std::size_t>(std::llround(length / spacing))) {
    if (n_ < 4) throw std::invalid_argument("ExcitableChannel: too few sites");
    std::vector<Oregonator> cells(n_, medium);
    for (std::size_t i = 0; i < n_; i++)
      if (light) cells[i].light = light(x(i));
    std::vector<std::tuple<std::size_t, std::size_t, double>> edges;
    for (std::size_t i = 0; i + 1 < n_; i++) edges.push_back({i, i + 1, 1 / (spacing * spacing)});
    array_ = std::make_unique<BZArray>(cells, edges);
    for (std::size_t i = 0; i < n_; i++) {
      const double u = array_->cell(i).steady_u();
      array_->state()[2 * i] = u, array_->state()[2 * i + 1] = u;  // every site at its own rest
      rest_.push_back(u);
    }
    step_ = std::min(0.5 * spacing * spacing / 2, 0.25 * medium.epsilon);  // explicit diffusion: h ≤ spacing²/(2D); ε/4 for accuracy
  }

  std::size_t sites() const { return n_; }
  double x(std::size_t i) const { return (static_cast<double>(i) + 0.5) * spacing_; }
  double length() const { return static_cast<double>(n_) * spacing_; }
  double time() const { return array_->time(); }
  double activator(std::size_t i) const { return array_->state()[2 * i]; }

  void excite(double from, double to, double u = 0.8) {
    for (std::size_t i = 0; i < n_; i++)
      if (x(i) >= from && x(i) < to) array_->state()[2 * i] = u;
  }
  // Runs for `duration`, reading the probes; returns the largest mirror asymmetry max_i |u_i − u_{n−1−i}| seen.
  double run(double duration, std::vector<Probe>& probes, double threshold = 0.5) {
    const auto steps = static_cast<std::size_t>(std::ceil(duration / step_));
    double asymmetry = 0;
    for (std::size_t k = 0; k < steps; k++) {
      array_->step(step_);
      const double t = time();
      for (auto& p : probes) {
        if (t < p.after) continue;
        const double u = activator(site(p.x));
        p.peak = std::max(p.peak, u);
        if (p.first < 0 && u > threshold) p.first = t;
      }
      for (std::size_t i = 0; i < n_ / 2; i++) asymmetry = std::max(asymmetry, std::fabs(activator(i) - activator(n_ - 1 - i)));
    }
    return asymmetry;
  }
  // The largest departure of u from rest anywhere.
  double largest_excitation() const {
    double m = 0;
    for (std::size_t i = 0; i < n_; i++) m = std::max(m, activator(i) - rest_[i]);
    return m;
  }
  std::size_t site(double xx) const {
    return std::min(n_ - 1, static_cast<std::size_t>(std::max(0.0, std::floor(xx / spacing_))));
  }

 private:
  double spacing_;
  std::size_t n_;
  std::unique_ptr<BZArray> array_;
  std::vector<double> rest_;
  double step_ = 0;
};

// The speed of a pulse in the dark medium, between x = 10 and x = 25 of a channel 30 long (0 if it has not reached
// x = 25 within 10 time units, a speed below 2.5).
inline double pulse_speed(const Oregonator& medium, double spacing = 0.1) {
  ExcitableChannel c(medium, 30, spacing);
  c.excite(0, 1);
  std::vector<ExcitableChannel::Probe> p{{10.0}, {25.0}};
  c.run(10, p);
  if (p[0].first < 0 || p[1].first < 0) return 0;
  return 15 / (p[1].first - p[0].first);
}

// The collision gate.
class CollisionGate {
 public:
  struct Output {
    bool right = false, left = false;   // A ∧ ¬B, ¬A ∧ B
    bool xor_() const { return right || left; }
    double right_peak = 0, left_peak = 0;
    double final_excitation = 0;        // the largest departure from rest when the run ends
    double asymmetry = 0;               // max |u_i − u_{n−1−i}| over the run
  };

  explicit CollisionGate(const Oregonator& medium, double length = 30, double spacing = 0.1)
      : medium_(medium), length_(length), spacing_(spacing), speed_(pulse_speed(medium, spacing)) {
    if (!(speed_ > 0)) throw std::runtime_error("CollisionGate: the medium carries no pulse");
  }
  double speed() const { return speed_; }

  Output operator()(bool a, bool b, double threshold = 0.5) const {
    ExcitableChannel c(medium_, length_, spacing_);
    if (a) c.excite(0, 1);
    if (b) c.excite(length_ - 1, length_);
    const double open = 0.5 * length_ / speed_;            // half the crossing time
    std::vector<ExcitableChannel::Probe> p{{length_ - 3, open}, {3.0, open}};
    Output out;
    out.asymmetry = c.run(length_ / speed_ + 8, p, threshold);  // the crossing, then time for the tails to recover
    out.right = p[0].first > 0, out.left = p[1].first > 0;
    out.right_peak = p[0].peak, out.left_peak = p[1].peak;
    out.final_excitation = c.largest_excitation();
    return out;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "excitable BZ channel (collision and gap gates)";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"pulse at the left end (A)", "1"}, {"pulse at the right end (B)", "1"}, {"light on the gap φ", "1"}};
    d.outputs = {{"pulse at the right detector (A and not B)", "1"}, {"pulse at the left detector (B and not A)", "1"}};
    d.time_scale = 1;  // the catalyst's relaxation time, in the scaled units (seconds to minutes in a real gel)
    d.materials.materials = {{"malonic acid", "the organic substrate"}, {"sodium bromate", "the oxidant"}, {"sulfuric acid", "the acid"},
                             {"ruthenium bipyridyl complex", "the photosensitive catalyst"}, {"silica or agarose gel", "the immobilising matrix"}};
    d.materials.hazards = {"bromate: a strong oxidant, toxic", "sulfuric acid: corrosive"};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "the photosensitive Oregonator (Tyson and Fife 1980; Krug, Pohlmann and Kuhnert 1990) on a chain; gates after Tóth and Showalter (1995)";
    d.limits = {"one dimension", "scaled parameters, not a recipe", "threshold readout", "no curvature effects"};
    return d;
  }

 private:
  Oregonator medium_;
  double length_, spacing_, speed_;
};

// Whether a pulse launched at the left of a channel 12 long crosses a gap of light φ of the given width centred at
// x = 6, read at x = 10.
inline bool crosses_gap(const Oregonator& medium, double width, double light, double spacing = 0.1) {
  const double a = 6 - 0.5 * width, b = 6 + 0.5 * width;
  ExcitableChannel c(medium, 12, spacing, [=](double x) { return x >= a && x < b ? light : 0.0; });
  c.excite(0, 1);
  std::vector<ExcitableChannel::Probe> p{{10.0}};
  c.run(6, p);
  return p[0].first > 0;
}

// The critical width of a gap of light φ, by bisection over whole sites between `lo` (crossed) and `hi` (blocked).
inline double critical_gap(const Oregonator& medium, double light, double lo, double hi, double spacing = 0.1) {
  if (!crosses_gap(medium, lo, light, spacing) || crosses_gap(medium, hi, light, spacing))
    throw std::invalid_argument("critical_gap: the bracket does not straddle the threshold");
  while (hi - lo > 1.5 * spacing) {
    const double mid = spacing * std::round(0.5 * (lo + hi) / spacing);
    (crosses_gap(medium, mid, light, spacing) ? lo : hi) = mid;
  }
  return 0.5 * (lo + hi);
}

}  // namespace physical_computing::chemical
