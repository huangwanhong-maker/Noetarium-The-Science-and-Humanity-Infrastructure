// A driven-dissipative quantum fluid in two dimensions: the exciton-polariton condensate of the author's
// "Architecture E" (manuscript "Towards programmable fluid computation", §10.3, its eq. for the dGPE and Theorem
// 10.1), integrated as the manuscript says its Experiment 5 was, by Strang's split-step Fourier method.
//
// The order parameter ψ obeys the driven-dissipative Gross–Pitaevskii equation (Wouters and Carusotto 2007, Phys.
// Rev. Lett. 99; Carusotto and Ciuti 2013, Rev. Mod. Phys. 85; written from memory), in units with ħ = m = 1, the
// length unit ξ₀ and the energy unit E₀ = ħ²/(m ξ₀²):
//
//   i ∂_t ψ = [−½∇² + V(x) + g|ψ|² + (i/2)(P(x)/(1 + |ψ|²/n_s) − γ)] ψ
//
// on a periodic square of side L with N × N points. Strang's splitting (Strang 1968, SIAM J. Numer. Anal. 5; Bao,
// Jin and Markowich 2002, J. Comput. Phys. 175): half a step of the local part, a whole step of the kinetic part
// exactly in Fourier space (calx's FFT, along rows then columns), half a step of the local part. The local part
// keeps each point's phase and density apart: the density by the classical Runge–Kutta method on
// ρ' = (P/(1 + ρ/n_s) − γ) ρ, the phase rotated by −(V + g ρ̄) h with ρ̄ the mean of the densities before and after.
// Without gain and loss every substep is unitary, so the norm ∫|ψ|² is kept to rounding and the energy
// E = ∫ ½|∇ψ|² + V|ψ|² + ½ g|ψ|⁴ to the method's second order (checked). The error is O(h²) in time and spectral in
// space for smooth fields.
//
// What follows exactly, and is checked: small waves on a uniform condensate of density n₀ obey Bogoliubov's
// dispersion ω(k) = √(c²k² + (k²/2)²), c² = g n₀ (Bogoliubov 1947); a uniform pumped condensate settles at
// n* = n_s (P/γ − 1) and relaxes to it at the rate γ (1 − γ/P); in any steady state the gain balances the loss,
// ∫ P_eff ρ = γ ∫ ρ (the continuity equation integrated over the periodic square); the circulation around a loop
// on which ψ ≠ 0 is 2π times an integer (the winding of the phase), which no smooth evolution changes until ψ
// vanishes on the loop.
//
// The wall-plug side: the condensate radiates the photons it loses; the pump must at least replace them, a power
// E_ph γ N (N the number of polaritons), whatever the pumping's efficiency. account() puts that lower bound on the
// drive boundary. Its physical scale needs the polariton's interaction constant and lifetime (declared, typical
// of GaAs microcavities, written from memory: g = 5 µeV µm², a lifetime 1/γ of 10 ps, a photon energy 1.6 eV), with
// the manuscript's ξ₀ = 1 µm and E₀ = 1.524 meV. No noise (the truncated Wigner method's noise is not built).
// Limits: mean field only; no exciton reservoir dynamics (the pump saturates instantly); no polarisation; periodic
// boundaries. Checks: tests/check_superfluid.cpp.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

#include <calx/transforms/fft.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

struct SuperfluidOptions {
  std::size_t n = 64;         // points per side (a power of two)
  double side = 32;           // L, in ξ₀
  double interaction = 1;     // g, in E₀ ξ₀²
  double loss = 0;            // γ, in E₀/ħ
  double saturation = 1;      // n_s, in ξ₀⁻²
  double step = 0.01;         // h, in ħ/E₀
};

class Superfluid {
 public:
  using Complex = std::complex<double>;
  using Field = std::vector<Complex>;

  explicit Superfluid(const SuperfluidOptions& o = {}) : o_(o), psi_(o.n * o.n), V_(o.n * o.n, 0.0), P_(o.n * o.n, 0.0), k2_(o.n * o.n) {
    if (!calx::transforms::power_of_two(o.n) || o.n < 4 || !(o.side > 0) || !(o.step > 0) || !(o.loss >= 0) || !(o.saturation > 0))
      throw std::invalid_argument("physical_computing::fluids::Superfluid: a power-of-two grid, positive side, step and saturation");
    dx_ = o.side / static_cast<double>(o.n);
    const double dk = 2 * pi() / o.side;
    for (std::size_t j = 0; j < o.n; j++)
      for (std::size_t i = 0; i < o.n; i++) {
        const double kx = dk * wave(i), ky = dk * wave(j);
        k2_[j * o.n + i] = kx * kx + ky * ky;
      }
    propagator_.resize(k2_.size());
    for (std::size_t c = 0; c < k2_.size(); c++) propagator_[c] = std::polar(1.0, -0.5 * k2_[c] * o.step);
  }
  static constexpr double pi() { return 3.14159265358979323846; }
  std::size_t size() const { return o_.n; }
  double spacing() const { return dx_; }
  double x(std::size_t i) const { return (static_cast<double>(i) - 0.5 * static_cast<double>(o_.n)) * dx_; }  // centred coordinates
  Field& field() { return psi_; }
  const Field& field() const { return psi_; }
  std::vector<double>& potential() { return V_; }
  std::vector<double>& pump() { return P_; }
  const std::vector<double>& pump() const { return P_; }
  const SuperfluidOptions& options() const { return o_; }

  void set(const std::function<Complex(double, double)>& f) {
    for (std::size_t j = 0; j < o_.n; j++)
      for (std::size_t i = 0; i < o_.n; i++) psi_[j * o_.n + i] = f(x(i), x(j));
  }

  void step(std::size_t count = 1) {
    for (std::size_t c = 0; c < count; c++) {
      local(0.5 * o_.step);
      kinetic();
      local(0.5 * o_.step);
      t_ += o_.step;
    }
  }
  double time() const { return t_; }

  double norm() const {
    double s = 0;
    for (const auto& v : psi_) s += std::norm(v);
    return s * dx_ * dx_;
  }
  // ∫ P_eff ρ and γ ∫ ρ: equal in a steady state.
  double gain() const {
    double s = 0;
    for (std::size_t c = 0; c < psi_.size(); c++) {
      const double r = std::norm(psi_[c]);
      s += P_[c] / (1 + r / o_.saturation) * r;
    }
    return s * dx_ * dx_;
  }
  double loss_rate() const { return o_.loss * norm(); }
  // E = ∫ ½|∇ψ|² + V|ψ|² + ½ g|ψ|⁴, the kinetic part spectrally.
  double energy() const {
    Field f = psi_;
    fft2(f, false);
    double kin = 0;
    for (std::size_t c = 0; c < f.size(); c++) kin += 0.5 * k2_[c] * std::norm(f[c]);
    kin *= dx_ * dx_ / static_cast<double>(f.size());  // Parseval
    double pot = 0;
    for (std::size_t c = 0; c < psi_.size(); c++) {
      const double r = std::norm(psi_[c]);
      pot += V_[c] * r + 0.5 * o_.interaction * r * r;
    }
    return kin + pot * dx_ * dx_;
  }
  // The winding of the phase around the circle of radius R about the centre (ψ interpolated bilinearly at M points).
  double winding(double R, std::size_t M = 512) const {
    double total = 0;
    Complex prev = at(R, 0);
    for (std::size_t m = 1; m <= M; m++) {
      const Complex cur = at(R * std::cos(2 * pi() * static_cast<double>(m) / static_cast<double>(M)), R * std::sin(2 * pi() * static_cast<double>(m) / static_cast<double>(M)));
      total += std::arg(cur / prev);
      prev = cur;
    }
    return total / (2 * pi());
  }
  Complex at(double X, double Y) const {
    const double fx = X / dx_ + 0.5 * static_cast<double>(o_.n), fy = Y / dx_ + 0.5 * static_cast<double>(o_.n);
    const auto i0 = static_cast<std::size_t>(std::floor(fx)), j0 = static_cast<std::size_t>(std::floor(fy));
    const double a = fx - std::floor(fx), b = fy - std::floor(fy);
    auto v = [&](std::size_t i, std::size_t j) { return psi_[(j % o_.n) * o_.n + (i % o_.n)]; };
    return (1 - a) * (1 - b) * v(i0, j0) + a * (1 - b) * v(i0 + 1, j0) + (1 - a) * b * v(i0, j0 + 1) + a * b * v(i0 + 1, j0 + 1);
  }

  // The physical scale and the pump's least power (see the opening comment).
  struct Scale {
    double length = 1e-6;                  // ξ₀, m
    double energy = 1.524e-3 * 1.602176634e-19;  // E₀, J
    double interaction = 5e-6 * 1.602176634e-19 * 1e-12;  // g, J m²
    double photon = 1.6 * 1.602176634e-19;  // J
    double lifetime = 10e-12;              // 1/γ, s
  };
  // The number of polaritons: g ρ is an energy in E₀, so the physical density is g ρ E₀/g_phys and
  // N = g E₀ ξ₀²/g_phys · ∫ρ (∫ρ in the units' ξ₀²).
  double polaritons(const Scale& s) const { return norm() * o_.interaction * s.energy * s.length * s.length / s.interaction; }
  double least_pump_power(const Scale& s) const { return s.photon * polaritons(s) / s.lifetime; }
  computer::WallPlugAccount account(const Scale& s, double operation_time) const {
    computer::WallPlugAccount a;
    a.add({"pump replacing the radiated polaritons (a lower bound)", computer::Boundary::drive, least_pump_power(s) * operation_time, computer::Basis::derived,
           "E_ph γ N from the steady state (superfluid.hpp); g, lifetime and photon energy declared"});
    return a;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "driven-dissipative exciton-polariton condensate (a two-dimensional quantum fluid)";
    d.accepts = {tasks::Kind::flow, tasks::Kind::phenomenon};
    d.inputs = {{"pump profile", "E₀/ħ"}, {"trapping potential", "E₀"}};
    d.outputs = {{"order parameter", "ξ₀⁻¹"}};
    d.time_scale = o_.step;
    d.materials.materials = {{"gallium arsenide", "the quantum wells"}, {"aluminium gallium arsenide", "the Bragg mirrors"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.materials.operating_temperature = 10;
    d.materials.vacuum = true;
    d.model = "driven-dissipative Gross–Pitaevskii equation by Strang's split-step Fourier method (Wouters and Carusotto 2007; Bao, Jin and Markowich 2002)";
    d.limits = {"mean field", "no reservoir dynamics", "no polarisation", "periodic boundaries"};
    return d;
  }

 private:
  double wave(std::size_t i) const { return i < o_.n / 2 ? static_cast<double>(i) : static_cast<double>(i) - static_cast<double>(o_.n); }
  void fft2(Field& f, bool inverse) const {
    const std::size_t n = o_.n;
    std::vector<Complex> line(n);
    for (std::size_t j = 0; j < n; j++) {
      for (std::size_t i = 0; i < n; i++) line[i] = f[j * n + i];
      calx::transforms::fft(line, inverse);
      for (std::size_t i = 0; i < n; i++) f[j * n + i] = line[i];
    }
    for (std::size_t i = 0; i < n; i++) {
      for (std::size_t j = 0; j < n; j++) line[j] = f[j * n + i];
      calx::transforms::fft(line, inverse);
      for (std::size_t j = 0; j < n; j++) f[j * n + i] = line[j];
    }
  }
  void kinetic() {
    fft2(psi_, false);
    for (std::size_t c = 0; c < psi_.size(); c++) psi_[c] *= propagator_[c];
    fft2(psi_, true);
  }
  void local(double h) {
    for (std::size_t c = 0; c < psi_.size(); c++) {
      const double r0 = std::norm(psi_[c]);
      double r1 = r0;
      if (o_.loss > 0 || P_[c] > 0) {
        auto f = [&](double r) { return (P_[c] / (1 + r / o_.saturation) - o_.loss) * r; };
        const double a = f(r0), b = f(r0 + 0.5 * h * a), cc = f(r0 + 0.5 * h * b), d = f(r0 + h * cc);
        r1 = r0 + h / 6 * (a + 2 * b + 2 * cc + d);
      }
      const double scale = r0 > 0 ? std::sqrt(std::max(r1, 0.0) / r0) : 1.0;
      psi_[c] *= std::polar(scale, -(V_[c] + o_.interaction * 0.5 * (r0 + r1)) * h);
    }
  }
  SuperfluidOptions o_;
  Field psi_;
  std::vector<double> V_, P_, k2_;
  Field propagator_;  // exp(−i k² h/2)
  double dx_ = 0, t_ = 0;
};

}  // namespace physical_computing::fluids
