// Ecological microcosms as analogue computers: chemostats, predators and prey, food chains (substrates/living/README.md,
// simulators 3 and 4; the monograph's ch. 54 and 55 speak of ecological co-computation, for which this header gives
// the least model that can be held to exact results).
//
// A chemostat is a vessel of organisms fed with a nutrient at a constant dilution rate D: fresh medium of nutrient
// concentration S_in flows in and culture flows out at the same rate. Its theory is that of Smith and Waltman (1995,
// The Theory of the Chemostat, Cambridge University Press). What is here:
// - the chemostat with one consumer of Monod uptake f(S) = μ S/(K + S) and, if asked, a predator of the consumer with
//   Monod (Holling II) appetite g(x) = ν x/(L + x):
//     S' = D (S_in − S) − f(S) x / Y,   x' = (f(S) − D) x − g(x) y / Z,   y' = (g(x) − D) y.
//   Its exact results: the total T = S + x/Y + y/(YZ) obeys T' = D (S_in − T) whatever the species do (so T → S_in
//   as e^{−Dt}); the consumer persists only when its break-even nutrient λ = K D/(μ − D) is below S_in, and then rests
//   at S* = λ, x* = Y (S_in − λ) without predator (washout below);
// - Rosenzweig and MacArthur's predator and prey (physis::dynamics::RosenzweigMacArthur), whose Hopf point is at the
//   prey's capacity K_H = 2x* + 1/(ah), the paradox of enrichment (Rosenzweig 1971, Science 171, 385–387);
// - Lotka and Volterra's predator and prey, with its conserved quantity V = δx − γ ln x + βy − α ln y;
// - Hastings and Powell's food chain of three species (1991, Ecology 72, 896–903), chaotic at their parameters
//   (a₁ = 5, b₁ = 3, a₂ = 0.1, b₂ = 2, d₁ = 0.4, d₂ = 0.01): its Lyapunov spectrum by physis;
// - a bank of chemostats as a reservoir: N chemostats of one consumer at different dilution rates, all fed by one
//   medium whose nutrient concentration carries the input, S_in(t) = S₀ (1 + a u_k) held for one interval per input,
//   observed at the end of each interval. Its linear twin is the same bank linearised about its unforced rest (the
//   Jacobian system driven by the same input), so the comparison of tyche::learning says whether the organisms'
//   non-linearity computes anything a linear filter or a delay line does not.
//
// State and parameters: time in days; nutrient and biomass in units of a declared concentration (the yields Y = Z = 1
// make biomass in nutrient units); D, μ, ν in d⁻¹. The bank's defaults (μ = 1 d⁻¹, K = 1, S₀ = 5, a = 0.5, D from
// 0.1 to 0.7 d⁻¹, one day per input) are declared, not fitted to an organism.
//
// Noise: the observation of each density may carry a Gaussian relative error from a keyed stream (switchable, 0 by
// default), standing for counting by flow cytometry or optical density. Demographic noise is not modelled.
// Integrator: physis's classical Runge–Kutta step, error O(h⁴).
//
// Limits: well-mixed vessels; no wall growth, evolution or clumping (which real chemostats show: Becks et al. 2005,
// Nature 435, 1226–1229; Fussmann et al. 2000, Science 290, 1358–1360); no light or temperature; the models are the
// textbook ones, not calibrated to a microcosm. Checks: tests/check_microcosm.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <physis/dynamics/flows.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

using physis::dynamics::State;

// ---- The chemostat -------------------------------------------------------------------------------------------------

struct Chemostat {
  double dilution = 0.3;  // D, d⁻¹
  double inflow = 5.0;    // S_in
  double mu = 1.0, k = 1.0, yield = 1.0;             // the consumer's Monod uptake and yield
  double nu = 1.0, l = 1.0, predator_yield = 1.0;    // the predator's appetite and yield (used when the state has three components)

  double uptake(double s) const { return mu * s / (k + s); }
  double appetite(double x) const { return nu * x / (l + x); }
  // State (S, x) or (S, x, y).
  void operator()(double, const State& z, State& dz) const {
    const double s = z[0], x = z[1];
    dz[0] = dilution * (inflow - s) - uptake(s) * x / yield;
    dz[1] = (uptake(s) - dilution) * x;
    if (z.size() > 2) {
      const double y = z[2];
      dz[1] -= appetite(x) * y / predator_yield;
      dz[2] = (appetite(x) - dilution) * y;
    }
  }
  // The total S + x/Y (+ y/(YZ)), whose rate is D (S_in − T).
  double total(const State& z) const { return z[0] + z[1] / yield + (z.size() > 2 ? z[2] / (yield * predator_yield) : 0.0); }
  // The consumer's break-even nutrient λ = K D/(μ − D) (infinite when D ≥ μ).
  double break_even() const { return dilution < mu ? k * dilution / (mu - dilution) : INFINITY; }
  bool consumer_persists() const { return break_even() < inflow; }
  // The rest without predator: (λ, Y (S_in − λ)) when the consumer persists, else washout (S_in, 0).
  State rest() const {
    if (!consumer_persists()) return {inflow, 0.0};
    return {break_even(), yield * (inflow - break_even())};
  }
};

// ---- Lotka and Volterra, Hastings and Powell -----------------------------------------------------------------------

struct LotkaVolterra {
  double alpha = 1.0, beta = 0.5, gamma = 0.75, delta = 0.25;  // x' = αx − βxy, y' = δxy − γy
  void operator()(double, const State& z, State& dz) const {
    dz[0] = alpha * z[0] - beta * z[0] * z[1];
    dz[1] = delta * z[0] * z[1] - gamma * z[1];
  }
  double invariant(const State& z) const { return delta * z[0] - gamma * std::log(z[0]) + beta * z[1] - alpha * std::log(z[1]); }
};

struct HastingsPowell {
  double a1 = 5, b1 = 3, a2 = 0.1, b2 = 2, d1 = 0.4, d2 = 0.01;
  void operator()(double, const State& z, State& dz) const {
    const double f1 = a1 * z[0] / (1 + b1 * z[0]), f2 = a2 * z[1] / (1 + b2 * z[1]);
    dz[0] = z[0] * (1 - z[0]) - f1 * z[1];
    dz[1] = f1 * z[1] - f2 * z[2] - d1 * z[1];
    dz[2] = f2 * z[2] - d2 * z[2];
  }
};

// ---- A bank of chemostats as a reservoir ---------------------------------------------------------------------------

class ChemostatBank {
 public:
  ChemostatBank(std::size_t vessels = 8, double d_min = 0.1, double d_max = 0.7, double s0 = 5.0, double depth = 0.5, double hold = 1.0)
      : s0_(s0), depth_(depth), hold_(hold) {
    for (std::size_t i = 0; i < vessels; i++) {
      Chemostat c;
      c.dilution = vessels > 1 ? d_min + (d_max - d_min) * static_cast<double>(i) / static_cast<double>(vessels - 1) : d_min;
      c.inflow = s0;
      if (!c.consumer_persists()) throw std::invalid_argument("ChemostatBank: a vessel would wash out at the mean inflow");
      vessels_.push_back(c);
    }
  }
  const std::vector<Chemostat>& vessels() const { return vessels_; }
  double hold() const { return hold_; }
  void set_observation_noise(double relative, std::uint64_t seed = 1) { noise_ = relative, seed_ = seed; }

  // Signals (S_i, x_i) of every vessel at the end of each input's interval: rows are inputs, 2N columns. `linear`:
  // the linear twin, the Jacobian system about the unforced rest driven by the same inflow.
  calx::linalg::Rectangular drive(const std::vector<double>& u, bool linear = false, double step = 0.05) const {
    const std::size_t n = vessels_.size();
    calx::linalg::Rectangular X(u.size(), 2 * n);
    calx::random::Stream r(seed_, 54, linear ? 1 : 0, 0);
    for (std::size_t i = 0; i < n; i++) {
      const Chemostat c = vessels_[i];
      const State rest = c.rest();
      // Jacobian about the rest (S*, x*) for inflow S₀, and the inflow's coefficient D.
      const double s = rest[0], x = rest[1], fp = c.mu * c.k / ((c.k + s) * (c.k + s));
      const double j00 = -c.dilution - fp * x / c.yield, j01 = -c.uptake(s) / c.yield, j10 = fp * x, j11 = c.uptake(s) - c.dilution;
      State z = linear ? State{0.0, 0.0} : rest;
      for (std::size_t t = 0; t < u.size(); t++) {
        const double sin = s0_ * (1 + depth_ * u[t]);
        if (linear) {
          const double drive = c.dilution * (sin - s0_);
          auto f = [&](double, const State& w, State& dw) {
            dw[0] = j00 * w[0] + j01 * w[1] + drive;
            dw[1] = j10 * w[0] + j11 * w[1];
          };
          physis::dynamics::integrate(f, 0.0, hold_, z, step);
        } else {
          Chemostat ci = c;
          ci.inflow = sin;
          physis::dynamics::integrate(ci, 0.0, hold_, z, step);
        }
        const double a = linear ? z[0] + s : z[0], b = linear ? z[1] + x : z[1];
        X(t, 2 * i) = a * (1 + (noise_ > 0 ? noise_ * r.normal() : 0.0));
        X(t, 2 * i + 1) = b * (1 + (noise_ > 0 ? noise_ * r.normal() : 0.0));
      }
    }
    return X;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "bank of chemostats (microbial microcosms)";
    d.accepts = {tasks::Kind::filter, tasks::Kind::phenomenon, tasks::Kind::flow};
    d.inputs = {{"nutrient concentration of the shared inflow", "concentration"}};
    for (std::size_t i = 0; i < vessels_.size(); i++) {
      d.outputs.push_back({"nutrient in vessel " + std::to_string(i), "concentration"});
      d.outputs.push_back({"consumer density in vessel " + std::to_string(i), "concentration"});
    }
    d.time_scale = hold_ * 86400.0;  // one input per interval, s
    d.power = 0;                     // pumps and lighting not modelled
    d.materials.materials = {{"microorganisms (algae or bacteria)", "the computer"}, {"growth medium (water, salts)", "the nutrient"}, {"glass or polymer vessels", "containment"},
                             {"phosphate rock", "phosphorus of the medium"}};
    d.materials.hazards = {"containment of the organisms; none toxic assumed"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "Monod chemostats (Smith and Waltman 1995) at declared parameters; observed at the end of each input's interval";
    d.limits = {"well mixed; no wall growth, evolution or clumping", "no demographic noise", "declared, not calibrated, parameters", "days per input"};
    return d;
  }

 private:
  std::vector<Chemostat> vessels_;
  double s0_, depth_, hold_;
  double noise_ = 0;
  std::uint64_t seed_ = 1;
};

}  // namespace physical_computing::living
