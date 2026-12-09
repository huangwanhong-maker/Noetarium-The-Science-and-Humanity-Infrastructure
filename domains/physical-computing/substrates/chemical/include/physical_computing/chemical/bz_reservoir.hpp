// A reservoir of coupled photosensitive BZ cells, read by a trained linear readout and always beside its matched
// baselines (class B of the chemistry manuscripts, chemical reservoir computing with the "anti-readout-illusion"
// audit; engines CC2 and CC13).
//
// The substrate is a ring of stirred cells (droplets or CSTRs) of the ruthenium-catalysed BZ reaction, each held
// just beyond its oscillatory range so that it rests as a damped focus, neighbours exchanging the activator through
// their walls, with three chords across the ring (the engine's graph: a ring of twelve with chords 0–4, 3–8, 6–10).
// The input u(t) is light: cell i receives the bromide source φ_i = φ₀ + g w_i (u − u_ref), w_i drawn once from a
// keyed stream, so that light drives each cell's damped oscillation with its own sign and strength. Each input is
// held for a time τ_h; the readout sees (u_i, v_i) of every cell at the end of each hold, standardised on the
// training rows, through tyche::learning's ridge readout.
//
// Each cell is the two-variable Oregonator (Tyson and Fife 1980; light as in Krug, Pohlmann and Kuhnert 1990),
// oregonator.hpp, with its own ε_i and f_i (f_i a declared margin beyond the cell's upper Hopf point, so the
// stirred cell is stable and its response rings); the network is physis::chemistry::FieldKinetics on the graph of
// cells with D_u = 1 times the couplings and an immobile catalyst, stepped by physis's split step (Strang's
// splitting with an L-stable SDIRK for the stiff kinetics, second order). The manuscripts' engine runs a coupled
// Brusselator under the BZ's name and clips its variables to a box; this simulator runs the Oregonator itself and
// clips nothing.
//
// The baselines (§3 of the brief, tyche::learning::compare): the linear twin is this network linearised about its
// own rest at u_ref (the rest found by Newton's method on the coupled kinetics, the Jacobian by central
// differences), discretised exactly over each hold by the exponential of the augmented matrix [[J, b], [0, 0]] τ_h
// (calx::linalg::expm), the same dimension, couplings and input weights with the nonlinearity removed; and a tapped
// delay line on the raw input. The reservoir computes something for a task only where it beats both.
//
// State and parameters (the Oregonator's scaled units: time in units of the catalyst's relaxation time): u_i, v_i;
// ε_i, f_i, q, φ₀, g, the couplings, τ_h. Noise: none in the cells (the input is the only randomness, from the
// caller); the weights w_i, ε_i and the margins come from calx's keyed stream with a declared seed.
//
// Limits: each cell well stirred; coupling through the activator only (real droplets couple through bromine,
// which inhibits: Toiya, Vanag and Epstein 2008); light as a bromide source only; the readout is trained offline;
// states are read without noise or quantisation of the camera. Checks: tests/check_bz_reservoir.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <tuple>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/expm.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <physis/chemistry/field_kinetics.hpp>
#include <tyche/learning/readout.hpp>

#include <physical_computing/chemical/oregonator.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

struct BZReservoirOptions {
  std::size_t cells = 12;
  double hold = 0.25;                        // τ_h, each input's duration
  double step = 0.01;                        // the split step (≤ ε/4 for the smallest ε)
  double light_base = 0.01;                  // φ₀
  double light_gain = 0.01;                  // g
  double input_reference = 0.25;             // u_ref (the middle of NARMA's inputs [0, 0.5])
  double ring = 0.5, chord = 0.3;            // couplings of the ring and of the chords
  double margin_lo = 0.1, margin_hi = 0.3;   // f_i − (upper Hopf point of cell i)
  double epsilon_lo = 0.04, epsilon_hi = 0.08;
  std::uint64_t seed = 20261207;
};

class BZReservoir {
 public:
  explicit BZReservoir(BZReservoirOptions o = {}) : o_(o) {
    if (o_.light_base < o_.light_gain * std::max(o_.input_reference, 0.5 - o_.input_reference))
      throw std::invalid_argument("BZReservoir: the light would go negative for inputs in [0, 0.5]");
    calx::random::Stream rng(o_.seed, 0x425a, 0, 0);
    for (std::size_t i = 0; i < o_.cells; i++) {
      Oregonator c;
      c.epsilon = rng.uniform(o_.epsilon_lo, o_.epsilon_hi);
      const auto hopf = hopf_points_in_f(c);
      if (hopf.size() != 2) throw std::runtime_error("BZReservoir: a cell without two Hopf points");
      c.f = hopf[1] + rng.uniform(o_.margin_lo, o_.margin_hi);
      cells_.push_back(c);
      weights_.push_back(rng.uniform(-1.0, 1.0));
    }
    const std::size_t n = o_.cells;
    for (std::size_t i = 0; i < n; i++) edges_.push_back({i, (i + 1) % n, o_.ring});
    if (n == 12)
      for (auto [a, b] : {std::pair<std::size_t, std::size_t>{0, 4}, {3, 8}, {6, 10}}) edges_.push_back({a, b, o_.chord});
    rest_ = rest(o_.input_reference);
  }

  std::size_t features() const { return 2 * o_.cells; }
  const std::vector<double>& weights() const { return weights_; }
  const std::vector<Oregonator>& cells() const { return cells_; }
  double light(std::size_t i, double input) const { return o_.light_base + o_.light_gain * weights_[i] * (input - o_.input_reference); }

  // The right-hand side of the coupled kinetics with every cell's light set by the input.
  void rate(const std::vector<double>& x, double input, std::vector<double>& dx) const {
    std::vector<Oregonator> lit = lit_cells(input);
    physis::chemistry::FieldKinetics field = make_field(lit);
    field.rate(x, dx);
  }
  // The network's rest at a constant input, by Newton's method from the cells' own rests.
  std::vector<double> rest(double input) const {
    const std::size_t n = features();
    std::vector<double> x(n), F(n), Fp(n), Fm(n);
    for (std::size_t i = 0; i < o_.cells; i++) {
      Oregonator c = cells_[i];
      c.light = light(i, input);
      x[2 * i] = x[2 * i + 1] = c.steady_u();
    }
    for (int it = 0; it < 50; it++) {
      rate(x, input, F);
      double norm = 0;
      for (double v : F) norm = std::max(norm, std::fabs(v));
      if (norm < 1e-13) return x;
      const calx::linalg::Matrix J = jacobian(x, input);
      calx::linalg::Matrix B(n);
      for (std::size_t i = 0; i < n; i++) B(i, 0) = F[i];
      const calx::linalg::Matrix d = calx::linalg::solve(J, B);
      for (std::size_t i = 0; i < n; i++) x[i] -= d(i, 0);
    }
    throw std::runtime_error("BZReservoir::rest: Newton's method did not converge");
  }
  const std::vector<double>& rest() const { return rest_; }
  // ∂(rate)/∂x by central differences.
  calx::linalg::Matrix jacobian(const std::vector<double>& x, double input) const {
    const std::size_t n = features();
    calx::linalg::Matrix J(n);
    std::vector<double> xp = x, Fp(n), Fm(n);
    for (std::size_t j = 0; j < n; j++) {
      const double h = 1e-6 * std::max(std::fabs(x[j]), 1e-3);
      xp[j] = x[j] + h;
      rate(xp, input, Fp);
      xp[j] = x[j] - h;
      rate(xp, input, Fm);
      xp[j] = x[j];
      for (std::size_t i = 0; i < n; i++) J(i, j) = (Fp[i] - Fm[i]) / (2 * h);
    }
    return J;
  }

  // Drives the network from `start` (empty: its rest at u_ref), each input held for τ_h; row k is the state
  // (u_1, v_1, u_2, …) at the end of input k.
  calx::linalg::Rectangular drive(std::span<const double> input, std::vector<double> start = {}) const {
    std::vector<Oregonator> lit = cells_;
    physis::chemistry::FieldKinetics field = make_field(lit);
    field.set_non_negative();
    field.state() = start.empty() ? rest_ : std::move(start);
    calx::linalg::Rectangular X(input.size(), features());
    for (std::size_t k = 0; k < input.size(); k++) {
      for (std::size_t i = 0; i < o_.cells; i++) lit[i].light = light(i, input[k]);
      field.run_split(o_.hold, o_.step);
      for (std::size_t j = 0; j < features(); j++) X(k, j) = field.state()[j];
    }
    return X;
  }
  // The linear twin: the same network linearised about its rest at u_ref and discretised exactly over each hold.
  calx::linalg::Rectangular linear_twin(std::span<const double> input) const {
    const std::size_t n = features();
    const calx::linalg::Matrix J = jacobian(rest_, o_.input_reference);
    // b = ∂(rate)/∂u at the rest, by central differences in the input.
    std::vector<double> Fp(n), Fm(n);
    const double du = 1e-4;
    rate(rest_, o_.input_reference + du, Fp);
    rate(rest_, o_.input_reference - du, Fm);
    calx::linalg::Matrix M(n + 1);
    for (std::size_t i = 0; i < n; i++) {
      for (std::size_t j = 0; j < n; j++) M(i, j) = J(i, j) * o_.hold;
      M(i, n) = (Fp[i] - Fm[i]) / (2 * du) * o_.hold;
    }
    const calx::linalg::Matrix E = calx::linalg::expm(M);
    calx::linalg::Rectangular X(input.size(), n);
    std::vector<double> d(n, 0.0), next(n);
    for (std::size_t k = 0; k < input.size(); k++) {
      for (std::size_t i = 0; i < n; i++) {
        double s = E(i, n) * (input[k] - o_.input_reference);
        for (std::size_t j = 0; j < n; j++) s += E(i, j) * d[j];
        next[i] = s;
      }
      d = next;
      for (std::size_t i = 0; i < n; i++) X(k, i) = rest_[i] + d[i];
    }
    return X;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "reservoir of coupled photosensitive BZ cells";
    d.accepts = {tasks::Kind::learning, tasks::Kind::filter};
    d.inputs = {{"input u (as light on every cell, weighted)", "1"}};
    for (std::size_t i = 0; i < o_.cells; i++) d.outputs.push_back({"u and v of cell " + std::to_string(i), "1"});
    d.time_scale = o_.hold;
    d.materials.materials = {{"malonic acid", "the organic substrate"}, {"sodium bromate", "the oxidant"}, {"sulfuric acid", "the acid"},
                             {"ruthenium bipyridyl complex", "the photosensitive catalyst"}};
    d.materials.hazards = {"bromate: a strong oxidant, toxic", "sulfuric acid: corrosive"};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "stirred photosensitive Oregonators coupled on a ring with chords (physis FieldKinetics); readout by tyche::learning beside a linear twin and a delay line";
    d.limits = {"cells well stirred", "coupling by the activator only", "light as a bromide source", "states read without noise"};
    return d;
  }

 private:
  std::vector<Oregonator> lit_cells(double input) const {
    std::vector<Oregonator> lit = cells_;
    for (std::size_t i = 0; i < o_.cells; i++) lit[i].light = light(i, input);
    return lit;
  }
  physis::chemistry::FieldKinetics make_field(std::vector<Oregonator>& lit) const {
    return physis::chemistry::FieldKinetics(
        2, physis::chemistry::FieldKinetics::VertexKinetics([&lit](std::size_t v, const double* c, double* dc) { lit[v].kinetics(c, dc); }),
        physis::chemistry::SparseLaplacian::graph(o_.cells, edges_), {1.0, 0.0});
  }

  BZReservoirOptions o_;
  std::vector<Oregonator> cells_;
  std::vector<double> weights_;
  std::vector<std::tuple<std::size_t, std::size_t, double>> edges_;
  std::vector<double> rest_;
};

// Each column scaled to unit standard deviation on the rows [from, to) (a fixed linear map of the signals, so that
// one ridge penalty suits columns of very different sizes; centring is the readout's).
inline calx::linalg::Rectangular standardise(calx::linalg::Rectangular X, std::size_t from, std::size_t to) {
  for (std::size_t j = 0; j < X.cols; j++) {
    double m = 0, v = 0;
    for (std::size_t t = from; t < to; t++) m += X(t, j);
    m /= static_cast<double>(to - from);
    for (std::size_t t = from; t < to; t++) v += (X(t, j) - m) * (X(t, j) - m);
    const double sd = std::sqrt(v / static_cast<double>(to - from));
    if (sd > 0)
      for (std::size_t t = 0; t < X.rows; t++) X(t, j) = (X(t, j) - m) / sd;
  }
  return X;
}

}  // namespace physical_computing::chemical
