// A programmable wave tank: the (G, C) plane of the author's manuscript "Towards programmable fluid computation"
// (its §4 and §6), in which a shallow tank is programmed twice, by its geography G (the shape of its floor, set
// before a run) and by an interactive field C (a coil over a patch of the surface that changes the water's
// friction while the input plays), and read by a camera through a linear readout.
//
// The model: the linear shallow-water equations with friction on the flow (Lamb 1932, Hydrodynamics, §§ 169–170
// for the long waves; linear bottom friction as in Pedlosky 1987, Geophysical Fluid Dynamics, §4.10), in the
// volume flux q = H u per unit width,
//
//   η_t = −∇·q,   q_t = −g H ∇η − r(x, t) q + τ(x, t),
//
// so that, with r uniform, η_tt + r η_t = ∇·(g H ∇η) + ∇·τ: physis's HeterogeneousWave (adjoint_design.hpp) with
// a = g H and μ = r, step for step (a check). Where r varies in space the flux form is the physical one: the
// friction acts on the flow, and the volume of water is kept exactly, where a damping μ(x) η_t on the surface (the
// manuscript's and its engine's form) would make and destroy water under the patch.
//
// - G, the geography: the depth H(x) per cell (m), flat at `depth` or any field; the long-wave speed is √(g H).
//   For a square basin the modes (1, 0) and (0, 1) are degenerate by the square's symmetry (the group D4), and a
//   floor that breaks D4 splits them as the eigenvalues of the 2 × 2 matrix of the floor's change between them
//   (Rayleigh–Ritz, first order; the manuscript's Proposition on spectral splitting); a D4-invariant floor does
//   not split them. Both are checked.
// - C, the interactive field: a coil over a Gaussian patch χ(x) (centre and width declared; χ = 1 at its centre)
//   carries a bias current and the input, B(t) = B_b (1 + ρ c(t)) with c ∈ [−1, 1] and 0 ≤ ρ ≤ 1, and the
//   friction it adds rises as B², as a magnetorheological fluid's does at low field:
//     r(x, t) = r₀ + m_b χ(x) (1 + ρ c(t))²,   m_b the friction the bias adds at the patch's centre.
//   For symbols c = ±1 this is r₀ + m_b χ (1 + ρ²) + 2 m_b ρ χ c: the manuscript's μ₀ + α_MR χ(x) s(t) with
//   α_MR = 2 m_b ρ. The friction is never below r₀ > 0, so the manuscript's condition for the echo state property
//   (μ₀ − α M_s > 0, its Theorem 4.2) holds by construction: two runs of equal volume under the same inputs
//   forget their difference (checked on the discrete energy of the difference). The term r(t) q is bilinear in
//   the input and the state, and is the only nonlinearity of the tank: with ρ = 0 (or m_b = 0) the tank is
//   linear and every Volterra kernel of order two or more vanishes (superposition is checked exactly).
// - The manuscript's second field, a forcing β s(t)² (its electrohydrodynamic body force), is kept as
//   `square_forcing`, a force β c² χ(x) on the flow along +x. For symbols c = ±1 it is a constant and adds
//   nothing a readout with an intercept can use: a check shows the readout's predictions unchanged to rounding.
//   The manuscript's cubic stiffness γ η³ is not built (no physical mechanism is given for it, and the surface's
//   own nonlinearity at these amplitudes is of order η/H, the Boussinesq terms, which this linear model omits).
// - Inputs: paddles, each pushing the water under it along a declared direction with an acceleration A (m/s²) at
//   its centre, falling off as a Gaussian (τ = A H w(x) n on the faces); a paddle's push has zero divergence on
//   the whole, so it moves water and adds none. The last input channel is the coil's symbol c.
// - Readout: a camera of camera_x × camera_y pixels, each the mean height under it, with Gaussian noise of a
//   declared standard deviation per pixel from calx's keyed stream (0 by default; switchable).
//
// Integrator: the staggered (Arakawa C) grid, q on faces and η at cell centres; symplectic Euler with the friction
// centred, (1 + r h/2) q^{n+½} = (1 − r h/2) q^{n−½} + h (−g H̄ G η^n + τ^n), η^{n+1} = η^n − h ∇·q^{n+½}: second
// order, stable for h below 2/√ρ(−D) (the step is taken as a whole fraction of the symbol's duration, at most 0.9
// of that bound). Undamped, it keeps exactly Q = ½ Σ q^{n+½}²/(g H̄) + ½ Σ η^n η^{n+1} (Σ over faces and cells);
// with friction Q falls by (h/4) Σ r (q^{n+½} + q^{n−½})²/(g H̄) per step whatever r(t) ≥ 0 does. The water's
// energy is ρ g Q times the cell's area. The friction on the faces is r at the face's centre.
//
// The manuscript's four regimes: flat floor without field (the Fernando–Sojakka bucket), shaped floor without
// field, flat floor with field, shaped floor with field. Its co-design index I_GC = √(P_G P_C) rates
// architectures by scores P_G, P_C ∈ [0, 1] that it assigns, not by anything a simulation measures, and is not
// computed here.
//
// Limits (declared): small amplitudes (linear waves, no Boussinesq or Saint-Venant terms); long waves without
// dispersion or capillarity; the coil's friction law (∝ B²) and m_b are declared, not derived from a fluid's
// rheology; one friction rate r₀ stands for the floor's and walls' boundary layers; the patch's friction acts on
// the depth-averaged flow; walls reflect. The general part (the linear flux form with friction on faces) is
// provisional: to move to physis, as a linear limit of continuum/shallow_water.hpp. Checks:
// tests/check_programmable_tank.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <physis/continuum/adjoint_design.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

struct Paddle {
  double x = 0, y = 0;   // m
  double radius = 0.015; // m, the Gaussian's standard deviation
  double angle = 0;      // rad, the direction of the push from +x
};

struct ProgrammableTankOptions {
  // The manuscript's benchtop (§6 and its engine): a 0.40 × 0.30 m tank of water 5 mm deep, 24 × 18 cells, a
  // camera of 8 × 6 pixels, friction 1.2 /s, the field's patch at the centre with σ = 0.075 m, two paddles.
  double length = 0.40, width = 0.30;  // m
  std::size_t nx = 24, ny = 18;
  double depth = 0.005;                // m, the flat floor's depth
  std::vector<double> bathymetry;      // m per cell, row by row (j nx + i); empty for a flat floor
  double friction = 1.2;               // r₀, 1/s
  double bias_friction = 0;            // m_b, 1/s: the friction the coil's bias adds at the patch's centre
  double modulation = 1;               // ρ = (field of a unit input)/(bias field), in [0, 1]
  double patch_x = 0.20, patch_y = 0.15, patch_radius = 0.075;  // m
  double square_forcing = 0;           // β, m/s²: the force β c² χ on the flow along +x
  std::vector<Paddle> paddles{{0.08, 0.15, 0.015, 0}, {0.32, 0.15, 0.015, 3.14159265358979323846}};
  double symbol_duration = 0.25;       // s: one input held per symbol, the camera read at its end
  std::size_t camera_x = 8, camera_y = 6;
  double camera_noise = 0;             // m, standard deviation per pixel
  Fluid fluid = Fluid::water();
};

class ProgrammableTank final : public runtime::Backend {
 public:
  using Vector = std::vector<double>;

  explicit ProgrammableTank(const ProgrammableTankOptions& o) : o_(o) {
    if (o.nx < 2 || o.ny < 2 || !(o.length > 0) || !(o.width > 0) || !(o.depth > 0))
      throw std::invalid_argument("physical_computing::fluids::ProgrammableTank: at least 2 × 2 cells, positive sides and depth");
    if (!o.bathymetry.empty() && o.bathymetry.size() != o.nx * o.ny)
      throw std::invalid_argument("physical_computing::fluids::ProgrammableTank: one depth per cell");
    if (!(o.friction > 0) || !(o.bias_friction >= 0) || !(o.modulation >= 0 && o.modulation <= 1))
      throw std::invalid_argument("physical_computing::fluids::ProgrammableTank: r₀ > 0, m_b ≥ 0 and 0 ≤ ρ ≤ 1");
    if (o.paddles.empty() || o.camera_x == 0 || o.camera_y == 0 || o.camera_x > o.nx || o.camera_y > o.ny)
      throw std::invalid_argument("physical_computing::fluids::ProgrammableTank: a paddle, and a camera no finer than the grid");
    dx_ = o.length / static_cast<double>(o.nx), dy_ = o.width / static_cast<double>(o.ny);
    depth_ = o.bathymetry.empty() ? Vector(o.nx * o.ny, o.depth) : o.bathymetry;
    for (double H : depth_)
      if (!(H > 0)) throw std::invalid_argument("physical_computing::fluids::ProgrammableTank: positive depth in every cell");
    const std::size_t nfx = (o.nx - 1) * o.ny, nfy = o.nx * (o.ny - 1);
    abar_.assign(nfx + nfy, 0.0), chi_.assign(nfx + nfy, 0.0);
    for (std::size_t f = 0; f < nfx + nfy; f++) {
      const auto [c, d] = cells_of(f);
      abar_[f] = 0.5 * standard_gravity * (depth_[c] + depth_[d]);
      const auto [x, y] = face_centre(f);
      chi_[f] = patch(x, y);
    }
    for (const auto& p : o.paddles) {
      Vector w(nfx + nfy);
      for (std::size_t f = 0; f < w.size(); f++) {
        const auto [x, y] = face_centre(f);
        const double d2 = (x - p.x) * (x - p.x) + (y - p.y) * (y - p.y);
        w[f] = std::exp(-d2 / (2 * p.radius * p.radius)) * (abar_[f] / standard_gravity) * (f < nfx ? std::cos(p.angle) : std::sin(p.angle));
      }
      paddles_.push_back(std::move(w));
    }
    // The step: a whole fraction of the symbol, at most 0.9 of the stable limit of the wave operator.
    const double limit = wave_operator().stable_limit();
    const auto per = static_cast<std::size_t>(std::ceil(o.symbol_duration / (0.9 * limit)));
    steps_per_symbol_ = std::max<std::size_t>(1, per);
    h_ = o.symbol_duration / static_cast<double>(steps_per_symbol_);
    reset(0);
  }

  // A smooth floor that breaks the tank's symmetries: H = H₀ (1 + contrast · b), b a sum of the first cosine modes
  // with amplitudes drawn from the keyed stream and scaled so that max |b| = 1 (contrast < 1 keeps H > 0). It is a
  // declared, illustrative geography, not one compiled for a task (geography_compiler.hpp compiles floors).
  static Vector smooth_bathymetry(const ProgrammableTankOptions& o, std::uint64_t seed, double contrast = 0.5, std::size_t modes = 4) {
    if (!(contrast >= 0 && contrast < 1)) throw std::invalid_argument("physical_computing::fluids::ProgrammableTank::smooth_bathymetry: 0 ≤ contrast < 1");
    calx::random::Stream rng(seed, 11, 0, 0);
    Vector b(o.nx * o.ny, 0.0);
    const double pi = 3.14159265358979323846;
    for (std::size_t m = 0; m <= modes; m++)
      for (std::size_t n = 0; n <= modes; n++) {
        if (m + n == 0) continue;
        const double amp = rng.normal() / static_cast<double>(m + n), phase = 2 * pi * rng.uniform();
        for (std::size_t j = 0; j < o.ny; j++)
          for (std::size_t i = 0; i < o.nx; i++) {
            const double x = (i + 0.5) / o.nx, y = (j + 0.5) / o.ny;
            b[j * o.nx + i] += amp * std::cos(pi * m * x + phase) * std::cos(pi * n * y);
          }
      }
    double peak = 0;
    for (double v : b) peak = std::max(peak, std::abs(v));
    for (double& v : b) v = o.depth * (1 + contrast * v / peak);
    return b;
  }

  // The same tank with its nonlinearity removed: the coil held at the mean of its two friction states for symbols
  // ±1 (bias friction m_b (1 + ρ²), modulation 0). The linear twin of tyche::learning::compare().
  static ProgrammableTankOptions linear_twin(ProgrammableTankOptions o) {
    o.bias_friction *= 1 + o.modulation * o.modulation;
    o.modulation = 0;
    return o;
  }

  // The wave operator the flux form realises: physis's HeterogeneousWave with a = g H and μ = r₀, on this grid and
  // with this step.
  physis::continuum::HeterogeneousWave wave_operator() const {
    Vector a(depth_.size()), mu(depth_.size(), o_.friction);
    for (std::size_t c = 0; c < a.size(); c++) a[c] = standard_gravity * depth_[c];
    return physis::continuum::HeterogeneousWave({o_.nx, o_.ny, o_.length, o_.width, h_}, a, mu);
  }

  const ProgrammableTankOptions& options() const { return o_; }
  std::size_t steps_per_symbol() const { return steps_per_symbol_; }
  double step_size() const { return h_; }
  std::size_t faces() const { return abar_.size(); }
  std::size_t x_faces() const { return (o_.nx - 1) * o_.ny; }
  const Vector& depth() const { return depth_; }
  const Vector& face_coefficient() const { return abar_; }  // g H̄ on each face, m²/s²
  const Vector& surface() const { return eta_; }
  const Vector& flux() const { return q_; }
  double cell_area() const { return dx_ * dy_; }
  double wave_speed_max() const { return std::sqrt(standard_gravity * *std::max_element(depth_.begin(), depth_.end())); }

  // The friction on every face for a coil symbol c.
  Vector face_friction(double c) const {
    Vector r(faces());
    const double drive = (1 + o_.modulation * c) * (1 + o_.modulation * c);
    for (std::size_t f = 0; f < r.size(); f++) r[f] = o_.friction + o_.bias_friction * chi_[f] * drive;
    return r;
  }

  // The divergence form of a face field: (Gᵀ v)_c, so that η_t = Gᵀ q (= −∇·q) and a force τ on the flow is the
  // source Gᵀ τ of the wave equation.
  Vector cell_divergence(const Vector& v) const {
    Vector out(o_.nx * o_.ny, 0.0);
    for (std::size_t f = 0; f < faces(); f++) {
      const auto [c, d] = cells_of(f);
      const double s = v[f] / (f < x_faces() ? dx_ : dy_);
      out[c] -= s, out[d] += s;
    }
    return out;
  }

  // The force on the faces of paddle accelerations A_k and coil symbol c.
  Vector face_force(std::span<const double> accelerations, double c) const {
    Vector tau(faces(), 0.0);
    for (std::size_t k = 0; k < paddles_.size(); k++)
      for (std::size_t f = 0; f < faces(); f++) tau[f] += accelerations[k] * paddles_[k][f];
    if (o_.square_forcing != 0)
      for (std::size_t f = 0; f < x_faces(); f++) tau[f] += o_.square_forcing * c * c * chi_[f] * abar_[f] / standard_gravity;
    return tau;
  }

  // Sets a state: heights at cells and the flux q^{n−½} on faces (the step after uses them).
  void set_state(const Vector& eta, const Vector& q) {
    if (eta.size() != eta_.size() || q.size() != q_.size()) throw std::invalid_argument("physical_computing::fluids::ProgrammableTank::set_state: sizes");
    eta_ = eta, q_ = q, previous_ = eta;
  }

  // One step of the scheme under the force tau and the face friction r.
  void step(const Vector& tau, const Vector& r) {
    const std::size_t nx = o_.nx;
    for (std::size_t f = 0; f < faces(); f++) {
      const auto [c, d] = cells_of(f);
      const double grad = (eta_[d] - eta_[c]) / (f < x_faces() ? dx_ : dy_);
      const double half = 0.5 * r[f] * h_;
      q_[f] = ((1 - half) * q_[f] + h_ * (-abar_[f] * grad + tau[f])) / (1 + half);
    }
    previous_ = eta_;
    const Vector div = cell_divergence(q_);
    for (std::size_t c = 0; c < nx * o_.ny; c++) eta_[c] += h_ * div[c];
    t_ += h_;
  }

  // Q = (½ Σ q^{n+½}²/(g H̄) + ½ Σ η^n η^{n+1}) times the cell's area (m⁴), conserved without friction.
  double invariant() const {
    double k = 0, p = 0;
    for (std::size_t f = 0; f < faces(); f++) k += 0.5 * q_[f] * q_[f] / abar_[f];
    for (std::size_t c = 0; c < eta_.size(); c++) p += 0.5 * previous_[c] * eta_[c];
    return (k + p) * cell_area();
  }
  // The water's energy, ρ g Q (J).
  double energy() const { return o_.fluid.density * standard_gravity * invariant(); }
  // The volume displaced, Σ η times the cell's area (m³); kept exactly by the flux form.
  double volume() const {
    double v = 0;
    for (double e : eta_) v += e;
    return v * cell_area();
  }

  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "programmable wave tank (geography and interactive field)";
    d.accepts = {tasks::Kind::filter, tasks::Kind::learning};
    for (std::size_t k = 0; k < o_.paddles.size(); k++) d.inputs.push_back({"paddle " + std::to_string(k), "m/s²"});
    d.inputs.push_back({"coil symbol c", "1 (in [−1, 1])"});
    for (std::size_t q = 0; q < o_.camera_x * o_.camera_y; q++) d.outputs.push_back({"pixel " + std::to_string(q), "m"});
    d.time_scale = o_.length / wave_speed_max();
    d.power = 0;  // not declared: the paddles' and coil's power depend on the build
    d.materials.materials = {{"water", "the medium"},
                             {"acrylic (PMMA)", "the tank and its shaped floor"},
                             {"copper", "the coil and the paddles' motors"},
                             {"carbonyl iron in silicone oil", "the magnetorheological patch whose friction the coil sets"}};
    d.materials.hazards = {"carbonyl iron powder: a combustible dust when dry (makers' safety sheets; declared)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "linear shallow water in flux form with friction on the flow, r = r₀ + m_b χ (1 + ρ c)²; the manuscript's (G, C) plane";
    d.limits = {"small amplitudes (linear waves)", "no dispersion or capillarity", "the coil's friction law declared (∝ B²)",
                "one friction rate for boundary layers", "reflecting walls"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed;
    eta_.assign(o_.nx * o_.ny, 0.0), previous_ = eta_, q_.assign(faces(), 0.0), t_ = 0;
    noise_ = calx::random::Stream(seed, 12, 0, 0);
  }
  // Paddle accelerations (m/s²), then the coil's symbol c, held for `duration` s (whole steps, at least one).
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != o_.paddles.size() + 1) throw std::invalid_argument("physical_computing::fluids::ProgrammableTank::apply: one input per paddle and the coil's");
    const double c = inputs.back();
    if (!(std::abs(c) <= 1)) throw std::invalid_argument("physical_computing::fluids::ProgrammableTank::apply: the coil's symbol lies in [−1, 1]");
    const Vector tau = face_force(inputs.first(o_.paddles.size()), c), r = face_friction(c);
    const auto steps = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(duration / h_)));
    for (std::size_t s = 0; s < steps; s++) step(tau, r);
  }
  // The camera: the mean height under each pixel, with its noise.
  std::vector<double> read() const override {
    std::vector<double> px(o_.camera_x * o_.camera_y, 0.0);
    std::vector<int> count(px.size(), 0);
    for (std::size_t j = 0; j < o_.ny; j++)
      for (std::size_t i = 0; i < o_.nx; i++) {
        const std::size_t q = (j * o_.camera_y / o_.ny) * o_.camera_x + (i * o_.camera_x / o_.nx);
        px[q] += eta_[j * o_.nx + i], count[q]++;
      }
    for (std::size_t q = 0; q < px.size(); q++) {
      px[q] /= count[q];
      if (o_.camera_noise > 0) px[q] += o_.camera_noise * noise_.normal();
    }
    return px;
  }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    auto p = simulator_provenance("programmable wave tank", "linear shallow water, flux form, friction r₀ + m_b χ (1 + ρ c)²", seed_);
    p.conditions = {{"depth (m)", o_.depth}, {"friction r₀ (1/s)", o_.friction}, {"bias friction m_b (1/s)", o_.bias_friction}, {"modulation ρ", o_.modulation}};
    return p;
  }

  // A stream of symbols s_t (|s| ≤ 1), each driving every paddle at `drive` · s_t (m/s²) and the coil at s_t, from
  // rest; the camera's rows, one per symbol, read at each symbol's end.
  calx::linalg::Rectangular run_symbols(std::span<const double> s, double drive = 1.0) {
    reset(seed_);
    calx::linalg::Rectangular X(s.size(), o_.camera_x * o_.camera_y);
    Vector in(o_.paddles.size() + 1);
    for (std::size_t t = 0; t < s.size(); t++) {
      for (std::size_t k = 0; k < o_.paddles.size(); k++) in[k] = drive * s[t];
      in.back() = s[t];
      apply(in, o_.symbol_duration);
      const auto px = read();
      for (std::size_t q = 0; q < px.size(); q++) X(t, q) = px[q];
    }
    return X;
  }

 private:
  // The two cells of face f (x-faces first, then y-faces): c on the low side, d on the high side.
  std::pair<std::size_t, std::size_t> cells_of(std::size_t f) const {
    const std::size_t nfx = (o_.nx - 1) * o_.ny;
    if (f < nfx) {
      const std::size_t j = f / (o_.nx - 1), i = f % (o_.nx - 1);
      return {j * o_.nx + i, j * o_.nx + i + 1};
    }
    const std::size_t g = f - nfx, j = g / o_.nx, i = g % o_.nx;
    return {j * o_.nx + i, (j + 1) * o_.nx + i};
  }
  std::pair<double, double> face_centre(std::size_t f) const {
    const std::size_t nfx = (o_.nx - 1) * o_.ny;
    if (f < nfx) {
      const std::size_t j = f / (o_.nx - 1), i = f % (o_.nx - 1);
      return {(i + 1) * dx_, (j + 0.5) * dy_};
    }
    const std::size_t g = f - nfx, j = g / o_.nx, i = g % o_.nx;
    return {(i + 0.5) * dx_, (j + 1) * dy_};
  }
  double patch(double x, double y) const {
    const double d2 = (x - o_.patch_x) * (x - o_.patch_x) + (y - o_.patch_y) * (y - o_.patch_y);
    return std::exp(-d2 / (2 * o_.patch_radius * o_.patch_radius));
  }

  ProgrammableTankOptions o_;
  double dx_ = 0, dy_ = 0, h_ = 0, t_ = 0;
  std::size_t steps_per_symbol_ = 1;
  Vector depth_, abar_, chi_, eta_, previous_, q_;
  std::vector<Vector> paddles_;
  mutable calx::random::Stream noise_{0, 12, 0, 0};
  std::uint64_t seed_ = 0;
};

}  // namespace physical_computing::fluids
