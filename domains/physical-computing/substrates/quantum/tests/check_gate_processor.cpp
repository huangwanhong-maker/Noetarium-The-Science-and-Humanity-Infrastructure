// Checks of physical_computing/quantum/gate_processor.hpp against closed forms, theorems, exact diagonalisation and
// the monograph's claims (ch. 41 and ch. 42 of *Emerging Computing for Climate Changes*).
//
// - The noise channels' closed forms: a qubit's Bloch vector after L random unitaries each followed by depolarising
//   p has length (1 − p)^L exactly; a layer of depolarising p and dephasing q multiplies every Pauli expectation of
//   three qubits by (1 − p)^w (1 − 2q)^{w_xy}, w its weight and w_xy its number of X and Y; readout flips f multiply
//   ⟨Z⟩ read by 1 − 2f (1e-12).
// - Ch. 41's claim that a depolarising layer contracts D(ρ ‖ I/2ⁿ) by at least (1 − p)²: on 900 random states of one
//   to three qubits, pure and of full rank, at p = 0.01, 0.1, 0.3, no ratio exceeds (1 − p)² (1e-12); and the factor
//   is sharp: near the maximally mixed state of one qubit, ρ = (I + xZ)/2, the ratio is (1 − p)² within a relative
//   x² (its series D = Σ x^{2m}/(2m(2m − 1))).
// - Ch. 41's trace-norm bound ‖ρ_L − I/2ⁿ‖₁ ≤ √(2n ln 2)(1 − p)^L along random circuits of four qubits (one-qubit
//   layers with depolarising, then CNOT ladders), L = 1 … 30: never exceeded (1e-12).
// - Ch. 41's depth ceiling at its own figures (p = 10⁻³, n = 152, ε = 10⁻³): L_max = p⁻¹ ln(√(2n ln 2)/ε) is 9,583,
//   which the text gives as about 9,600 (within 50).
// - The parameter-shift gradient equals central differences of the energy, ideal and noisy (1e-7, the differences'
//   own error at a step of 10⁻⁴).
// - The variational eigensolver on the open transverse-field Ising chain of four (J = h = 1) reaches the ground
//   energy of exact diagonalisation (within 1e-8 above, never below by more than 1e-12); with noise, re-optimised
//   from the ideal optimum, it stays above it (the variational principle holds for mixed states; 1e-12).
// - Measurement-based computing: the linear cluster of five is stabilised by X_i Z_{i−1} Z_{i+1} (1e-12); one hop
//   gives X^s H P(−α)ψ with probability 1/2 for each outcome; two hops with the adapted angle give
//   X^{s₂} Z^{s₁} H P(−β) H P(−α)ψ with probability 1/4 for each branch (random ψ, α, β; 1e-12).
// - Ch. 42's one-hop formula H R_z(α)ψ (its eq. for ⟨+_α|CZ|ψ, +⟩) differs from the measurement's own output: for
//   ψ = |+⟩ the fidelity of H R_z(α)|+⟩ with it is cos²α (1e-12), 1/2 at α = π/4; its first line, (a|+⟩ +
//   b e^{−iα}|−⟩)/√2, is H P(−α)ψ. A finding: the sign of the implemented rotation is reversed.

#include <physical_computing/quantum/gate_processor.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using namespace physical_computing::quantum;
namespace pq = physis::quantum;
namespace g = physis::quantum::gates;

namespace {
std::vector<Complex> act(const Gate1& m, const std::vector<Complex>& v) { return {m(0, 0) * v[0] + m(0, 1) * v[1], m(1, 0) * v[0] + m(1, 1) * v[1]}; }
double fidelity(const std::vector<Complex>& a, const std::vector<Complex>& b) {
  const Complex o = std::conj(a[0]) * b[0] + std::conj(a[1]) * b[1];
  const double na = std::norm(a[0]) + std::norm(a[1]), nb = std::norm(b[0]) + std::norm(b[1]);
  return std::norm(o) / (na * nb);
}
std::vector<Complex> random_qubit(calx::random::Stream& rng) {
  const auto s = StateRegister::random(1, rng);
  return {s.amplitudes()[0], s.amplitudes()[1]};
}
// A random state of n qubits: pure, or of full rank (A A†/tr with A a complex Gaussian matrix).
DensityRegister random_state(std::size_t n, bool pure, calx::random::Stream& rng) {
  if (pure) return DensityRegister::from(StateRegister::random(n, rng));
  const std::size_t d = std::size_t{1} << n;
  Operator A(d);
  for (auto& v : A.a) v = Complex(rng.normal(), rng.normal());
  Operator rho = A * pq::dagger(A);
  const Complex t = pq::trace(rho);
  for (auto& v : rho.a) v /= t;
  return DensityRegister::from(rho);
}
}  // namespace

int main() {
  calx::verification::Suite s;
  calx::random::Stream rng(20261209, 0x47415445u, 0, 0);

  // The noise channels' closed forms.
  {
    double worst = 0;
    const double p = 0.02;
    const std::size_t L = 40;
    Circuit c(1);
    for (std::size_t l = 0; l < L; l++) c.add(random_unitary(rng), 0);
    const auto r = GateProcessor({p, 0, 0, 0}).run(c);
    const double bloch = std::sqrt(std::pow(r.expectation("X"), 2) + std::pow(r.expectation("Y"), 2) + std::pow(r.expectation("Z"), 2));
    worst = std::max(worst, std::fabs(bloch - std::pow(1 - p, static_cast<double>(L))));

    const double pd = 0.1, q = 0.05;
    const auto start = DensityRegister::from(StateRegister::random(3, rng));
    Circuit idle(3);
    for (std::size_t k = 0; k < 3; k++) idle.add(g::identity(), k);
    const auto after = GateProcessor({pd, 0, q, 0}).run(idle, start);
    const char letters[4] = {'I', 'X', 'Y', 'Z'};
    for (std::size_t code = 0; code < 64; code++) {
      std::string P(3, 'I');
      int w = 0, wxy = 0;
      for (std::size_t k = 0; k < 3; k++) {
        P[k] = letters[(code >> (2 * k)) & 3];
        w += P[k] != 'I', wxy += P[k] == 'X' || P[k] == 'Y';
      }
      worst = std::max(worst, std::fabs(after.expectation(P) - std::pow(1 - pd, w) * std::pow(1 - 2 * q, wxy) * start.expectation(P)));
    }
    const double f = 0.03;
    const GateProcessor reader({0, 0, 0, f});
    const auto dist = reader.read_distribution(start);
    for (std::size_t k = 0; k < 3; k++) {
      double z = 0;
      for (std::size_t i = 0; i < dist.size(); i++) z += (((i >> (2 - k)) & 1) ? -1.0 : 1.0) * dist[i];
      worst = std::max(worst, std::fabs(z - (1 - 2 * f) * start.z(k)));
    }
    s.check("gate processor: depolarising, dephasing and readout flips act as their closed forms", worst, 1e-12);
  }

  // Ch. 41: relative entropy contracts by (1 − p)² a layer.
  {
    double worst = -1;
    for (std::size_t n = 1; n <= 3; n++)
      for (double p : {0.01, 0.1, 0.3})
        for (int k = 0; k < 100; k++) {
          const bool pure = k % 2 == 0;
          DensityRegister r = random_state(n, pure, rng);
          const double before = relative_entropy_to_mixed(r);
          for (std::size_t q = 0; q < n; q++) r.channel(pq::local_channels::depolarising(p), q);
          worst = std::max(worst, relative_entropy_to_mixed(r) / before - (1 - p) * (1 - p));
        }
    s.check("gate processor: ch. 41's per-layer contraction (1 − p)² holds on random states (excess)", std::max(0.0, worst), 1e-12);
    std::printf("      (the largest ratio found lies %.3g below (1 − p)²)\n", -worst);
    double sharp = 0;
    for (double p : {0.01, 0.1, 0.3}) {
      const double x = 1e-2;
      Operator rho(2);
      rho(0, 0) = (1 + x) / 2, rho(1, 1) = (1 - x) / 2;
      DensityRegister r = DensityRegister::from(rho);
      const double before = relative_entropy_to_mixed(r);
      r.channel(pq::local_channels::depolarising(p), 0);
      sharp = std::max(sharp, std::fabs(relative_entropy_to_mixed(r) / before / ((1 - p) * (1 - p)) - 1) / (x * x));
    }
    s.check("gate processor: the factor (1 − p)² is approached near the mixed state (relative gap / x²)", sharp, 1.0);
  }

  // Ch. 41: the trace-norm bound along random circuits.
  {
    const std::size_t n = 4;
    double worst = -1, slack = 0;
    for (double p : {0.01, 0.05}) {
      DensityRegister r(n);
      const GateProcessor proc({p, 0, 0, 0});
      for (std::size_t L = 1; L <= 30; L++) {
        Circuit c(n);
        for (std::size_t q = 0; q < n; q++) c.add(random_unitary(rng), q);
        for (std::size_t q = 0; q + 1 < n; q++) c.add(g::cnot(), q, q + 1);
        r = proc.run(c, r);
        const double actual = trace_norm_to_mixed(r), bound = claimed_trace_bound(n, p, L);
        worst = std::max(worst, actual - bound);
        slack = std::max(slack, actual / bound);
      }
    }
    s.check("gate processor: ch. 41's trace-norm bound holds along random circuits (excess)", std::max(0.0, worst), 1e-12);
    std::printf("      (the trace norm reaches at most %.3f of the bound)\n", slack);
    const double ceiling = claimed_depth_ceiling(152, 1e-3, 1e-3);
    s.check("gate processor: ch. 41's depth ceiling at p = ε = 10⁻³, n = 152 (layers from 9,600)", ceiling - 9600, 50.0);
    std::printf("      (L_max = %.0f)\n", ceiling);
  }

  // The variational eigensolver.
  {
    const std::size_t n = 4;
    const auto H = pq::transverse_field_ising_chain(n, 1.0, 1.0, false);
    const double E0 = pq::diagonalise(H).ground();
    const Ansatz ansatz{n, 3};
    const GateProcessor noisy_proc({1e-3, 1e-2, 0, 0});
    const VariationalEigensolver ideal(H, ansatz, GateProcessor(), false), noisy(H, ansatz, noisy_proc, true);
    std::vector<double> theta(ansatz.parameters());
    for (auto& v : theta) v = rng.uniform(-std::numbers::pi, std::numbers::pi);
    double worst = 0;
    for (const VariationalEigensolver* v : {&ideal, &noisy}) {
      const auto grad = v->gradient(theta);
      for (std::size_t k = 0; k < theta.size(); k++) {
        auto x = theta;
        const double h = 1e-4;
        x[k] += h;
        const double fp = v->energy(x);
        x[k] -= 2 * h;
        const double fm = v->energy(x);
        worst = std::max(worst, std::fabs(grad[k] - (fp - fm) / (2 * h)));
      }
    }
    s.check("gate processor: parameter-shift gradient equals central differences", worst, 1e-7);
    const auto best = ideal.minimise(4, 1);
    s.check("gate processor: VQE reaches the Ising chain's exact ground energy (E − E₀)", best.energy - E0 > -1e-12 ? best.energy - E0 : 1.0, 1e-8);
    const auto best_noisy = noisy.minimise_from(best.parameters, 1e-6);
    s.check("gate processor: noisy VQE stays above the ground energy (E₀ − E)", std::max(0.0, E0 - best_noisy.energy), 1e-12);
    std::printf("      (E₀ = %.10f; ideal %.3g above it in %zu evaluations; noisy p₁ = 1e-3, p₂ = 1e-2: the ideal optimum read noisy %.4f above, re-optimised %.4f above in %zu evaluations)\n",
                E0, best.energy - E0, best.evaluations, noisy.energy(best.parameters) - E0, best_noisy.energy - E0, best_noisy.evaluations);
  }

  // Measurement-based computing.
  {
    double worst = 0;
    const auto cl = cluster_state(5);
    for (std::size_t i = 0; i < 5; i++) {
      std::string K(5, 'I');
      K[i] = 'X';
      if (i > 0) K[i - 1] = 'Z';
      if (i + 1 < 5) K[i + 1] = 'Z';
      worst = std::max(worst, std::fabs(cl.expectation(K) - 1));
    }
    for (int trial = 0; trial < 20; trial++) {
      const auto psi = random_qubit(rng);
      const double alpha = rng.uniform(-std::numbers::pi, std::numbers::pi), beta = rng.uniform(-std::numbers::pi, std::numbers::pi);
      for (int s1 = 0; s1 < 2; s1++) {
        const auto t = teleport(psi, alpha, s1);
        auto expected = act(g::h(), act(phase_gate(-alpha), psi));
        if (s1) expected = act(g::x(), expected);
        worst = std::max({worst, std::fabs(t.probability - 0.5), std::fabs(fidelity(t.output, expected) - 1)});
        for (int s2 = 0; s2 < 2; s2++) {
          const auto t2 = teleport_twice(psi, alpha, beta, s1, s2);
          auto out = t2.output;  // undo the byproducts X^{s₂} Z^{s₁}
          if (s2) out = act(g::x(), out);
          if (s1) out = act(g::z(), out);
          const auto want = act(g::h(), act(phase_gate(-beta), act(g::h(), act(phase_gate(-alpha), psi))));
          worst = std::max({worst, std::fabs(t2.probability - 0.25), std::fabs(fidelity(out, want) - 1)});
        }
      }
    }
    s.check("gate processor: cluster stabilisers, one hop and two adaptive hops as the measurement calculus gives", worst, 1e-12);
    double sign = 0;
    const std::vector<Complex> plus{1 / std::numbers::sqrt2, 1 / std::numbers::sqrt2};
    for (double alpha : {std::numbers::pi / 4, std::numbers::pi / 2, 1.0}) {
      const auto t = teleport(plus, alpha, 0);
      const auto claimed = act(g::h(), act(g::rz(alpha), plus));
      sign = std::max(sign, std::fabs(fidelity(t.output, claimed) - std::pow(std::cos(alpha), 2)));
    }
    s.check("gate processor: ch. 42's H R_z(α) has fidelity cos²α with the hop's output (finding: the sign is reversed)", sign, 1e-12);
  }
  return s.done();
}
