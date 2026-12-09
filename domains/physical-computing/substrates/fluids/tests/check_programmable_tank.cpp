// Checks of the programmable wave tank (programmable_tank.hpp): the (G, C) plane of "Towards programmable fluid
// computation".
//
// 1. With uniform friction the flux form is physis's HeterogeneousWave (a = g H, μ = r₀, source Gᵀτ), step for
//    step, on a shaped floor under paddle forcing (10⁻¹² of the largest height): an independent method.
// 2. The volume of water is kept exactly under the modulated friction and the paddles (10⁻¹³ of max|η| × area).
// 3. The discrete energy obeys its dissipation identity Q_n − Q_{n−1} = −(h/4) Σ r (q_+ + q_−)²/(g H̄) exactly,
//    step by step, while the coil switches the friction (10⁻¹² relative): the energy of the scheme, not a fit.
// 4. Echo state (the manuscript's Theorem 4.2): two runs of equal volume under the same symbols, field on, forget
//    their difference: its energy never rises, and after 100 s the difference is below 10⁻¹² of its start (the
//    slowest mode decays at r₀/2, so e^{−60} is expected).
// 5. Symmetry: in a square basin the modes (1, 0) and (0, 1) are degenerate on a flat floor and on a floor with a
//    D4-invariant bump (10⁻¹² relative): the group D4 forces it.
// 6. Rayleigh–Ritz (the manuscript's Proposition on spectral splitting): a bump that breaks D4 splits them as the
//    eigenvalues of the 2 × 2 matrix of the floor's change between them; the error of the predicted splitting is
//    of first order in the bump (relative error below 3% at ε = 0.05, ratio of errors at ε and ε/2 in [1.8, 2.2]),
//    against calx's symmetric eigensolver on the full operator.
// 7. Field off, any floor: superposition holds exactly for arbitrary inputs (10⁻¹²), so every Volterra kernel of
//    order two or more vanishes; field on, it fails (defect above 1%): the bilinear term r(t) q. One check.
// 8. The manuscript's forcing β s²: for symbols ±1 a constant; with the field off the readout's predictions with
//    and without it agree to rounding (10⁻⁸), so it adds nothing a readout with an intercept can use.
// 9. The linear regimes (flat and shaped floor, field off) on the delayed XOR s(t−1) ⊕ s(t−3) and the nonlinear
//    capacity of the 15 products s(t−k₁) s(t−k₂), 1 ≤ k₁ < k₂ ≤ 6: the accuracy within 3.3 binomial standard
//    deviations of 1/2 (no linear filter of the symbols beats chance), and the capacity below χ²₁₅(0.999)/n_test,
//    the bound of the held-out estimator when the true capacity is zero (each term is at most the squared sample
//    correlation of an uncorrelated pair, χ²₁/n).
// 10. The regimes with the field: the XOR accuracy above 1/2 by more than 5 standard deviations, and
//    tyche::learning::compare() on the product target: the tank beats its linear twin and a delay line of 6 taps.
// The four regimes' numbers (XOR, MC_lin, MC_nl) are printed beside the manuscript's.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <physical_computing/fluids/programmable_tank.hpp>

using calx::verification::Suite;
using physical_computing::fluids::ProgrammableTank;
using physical_computing::fluids::ProgrammableTankOptions;
using tyche::learning::Split;
using Vector = std::vector<double>;

namespace {

constexpr double g = physical_computing::fluids::standard_gravity;

std::vector<double> symbols(std::size_t n, std::uint64_t seed) {
  calx::random::Stream rng(seed, 1, 0, 0);
  std::vector<double> s(n);
  for (auto& v : s) v = rng.uniform() < 0.5 ? -1.0 : 1.0;
  return s;
}

ProgrammableTankOptions regime(bool shaped, bool field) {
  ProgrammableTankOptions o;
  if (shaped) o.bathymetry = ProgrammableTank::smooth_bathymetry(o, 3, 0.5);
  if (field) o.bias_friction = 2.0, o.modulation = 1.0;  // declared: the patch's friction swings between r₀ and r₀ + 8 /s
  return o;
}

double xor_accuracy(const calx::linalg::Rectangular& X, const std::vector<double>& y, Split sp) {
  const auto r = tyche::learning::fit_readout(X, y, sp.washout, sp.train_end, 1e-10);
  const auto p = tyche::learning::apply_readout(r, X);
  double ok = 0;
  for (std::size_t t = sp.train_end; t < X.rows; t++) ok += (p[t] > 0) == (y[t] > 0);
  return ok / static_cast<double>(X.rows - sp.train_end);
}

// Capacity 1 − NRMSE² (Dambre et al. 2012), clipped at 0, summed over the products s(t−k₁) s(t−k₂).
double nonlinear_capacity(const calx::linalg::Rectangular& X, const std::vector<double>& s, Split sp, int K) {
  double total = 0;
  for (int k1 = 1; k1 <= K; k1++)
    for (int k2 = k1 + 1; k2 <= K; k2++) {
      std::vector<double> z(s.size(), 0.0);
      for (std::size_t t = static_cast<std::size_t>(k2); t < s.size(); t++) z[t] = s[t - k1] * s[t - k2];
      const double e = tyche::learning::readout_error(X, z, sp, 1e-10);
      total += std::max(0.0, 1 - e * e);
    }
  return total;
}

// The two eigenvalues of the wave operator nearest λ₀, and the Rayleigh–Ritz prediction from the flat floor.
struct Splitting {
  double actual = 0, predicted = 0;
};
Splitting splitting(const ProgrammableTankOptions& flat, const ProgrammableTankOptions& bumped) {
  const auto D0 = ProgrammableTank(flat).wave_operator(), D1 = ProgrammableTank(bumped).wave_operator();
  const std::size_t n = flat.nx, N = n * n;
  calx::linalg::Matrix A(N);
  Vector e(N, 0.0), col;
  for (std::size_t k = 0; k < N; k++) {
    std::fill(e.begin(), e.end(), 0.0), e[k] = 1;
    D1.apply(e, col);
    for (std::size_t i = 0; i < N; i++) A(i, k) = col[i];
  }
  const auto eig = calx::linalg::symmetric_eigen(A);
  const double pi = 3.14159265358979323846, dx = flat.length / n;
  const double l0 = -4 * g * flat.depth / (dx * dx) * std::pow(std::sin(pi / (2.0 * n)), 2);
  std::vector<double> v = eig.values;
  std::sort(v.begin(), v.end(), [&](double a, double b) { return std::abs(a - l0) < std::abs(b - l0); });
  Splitting s;
  s.actual = std::abs(v[0] - v[1]);
  // φ_a = cos(π(i+½)/n), φ_b = cos(π(j+½)/n), normalised; M = φᵀ (D₁ − D₀) φ.
  Vector pa(N), pb(N);
  for (std::size_t j = 0; j < n; j++)
    for (std::size_t i = 0; i < n; i++) {
      pa[j * n + i] = std::cos(pi * (i + 0.5) / n) / std::sqrt(N / 2.0);
      pb[j * n + i] = std::cos(pi * (j + 0.5) / n) / std::sqrt(N / 2.0);
    }
  auto quad = [&](const Vector& x, const Vector& y) {
    Vector d1, d0;
    D1.apply(y, d1), D0.apply(y, d0);
    double q = 0;
    for (std::size_t i = 0; i < N; i++) q += x[i] * (d1[i] - d0[i]);
    return q;
  };
  const double maa = quad(pa, pa), mbb = quad(pb, pb), mab = quad(pa, pb);
  s.predicted = std::sqrt((maa - mbb) * (maa - mbb) + 4 * mab * mab);
  return s;
}

ProgrammableTankOptions square(double eps, double cx, double cy) {
  ProgrammableTankOptions o;
  o.length = o.width = 0.3, o.nx = o.ny = 12;
  o.bathymetry.assign(144, o.depth);
  for (std::size_t j = 0; j < 12; j++)
    for (std::size_t i = 0; i < 12; i++) {
      const double x = (i + 0.5) * 0.025, y = (j + 0.5) * 0.025;
      o.bathymetry[j * 12 + i] *= 1 + eps * std::exp(-((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (2 * 0.05 * 0.05));
    }
  return o;
}

}  // namespace

int main() {
  Suite s;

  // 1. The flux form against HeterogeneousWave.
  {
    const ProgrammableTankOptions o = regime(true, false);
    ProgrammableTank tank(o);
    const auto hw = tank.wave_operator();
    const auto u = symbols(60, 21);
    Vector before(tank.depth().size(), 0.0), now = before, next;
    double err = 0, peak = 0;
    for (double v : u) {
      const Vector acc{0.7 * v, -0.4 * v};
      const Vector tau = tank.face_force(acc, v), r = tank.face_friction(v);
      const Vector src = tank.cell_divergence(tau);
      for (std::size_t k = 0; k < tank.steps_per_symbol(); k++) {
        tank.step(tau, r);
        hw.step(before, now, next, &src);
        before = now, now = next;
        for (std::size_t c = 0; c < now.size(); c++) err = std::max(err, std::abs(now[c] - tank.surface()[c])), peak = std::max(peak, std::abs(now[c]));
      }
    }
    s.check("uniform friction: the flux form is HeterogeneousWave with source Gᵀτ, step for step", err / peak, 1e-12);
  }

  // 2 and 3. Volume, and the dissipation identity under a switching field.
  {
    ProgrammableTank tank(regime(true, true));
    const auto u = symbols(200, 22);
    double vol = 0, peak = 0;
    for (double v : u) {
      tank.apply(Vector{v, v, v}, tank.options().symbol_duration);
      vol = std::max(vol, std::abs(tank.volume()));
      for (double e : tank.surface()) peak = std::max(peak, std::abs(e));
    }
    s.check("volume kept exactly under modulated friction and paddles", vol / (peak * tank.cell_area() * tank.depth().size()), 1e-13);
    const Vector zero(tank.faces(), 0.0);
    const auto& abar = tank.face_coefficient();
    double worst = 0;
    calx::random::Stream rng(23, 1, 0, 0);
    for (std::size_t n = 0; n < 400; n++) {
      const double c = rng.uniform() < 0.5 ? -1.0 : 1.0;
      const Vector r = tank.face_friction(c), qm = tank.flux();
      const double q0 = tank.invariant();
      tank.step(zero, r);
      double loss = 0;
      for (std::size_t f = 0; f < tank.faces(); f++) loss += r[f] * std::pow(tank.flux()[f] + qm[f], 2) / abar[f];
      loss *= tank.step_size() / 4 * tank.cell_area();
      worst = std::max(worst, std::abs((tank.invariant() - q0) + loss) / q0);
    }
    s.check("energy: Q_n − Q_{n−1} = −(h/4) Σ r (q_+ + q_−)²/(g H̄), the coil switching", worst, 1e-12);
  }

  // 4. Echo state.
  {
    const ProgrammableTankOptions o = regime(true, true);
    ProgrammableTank a(o), b(o);
    const std::size_t nc = a.depth().size();
    Vector ea(nc), eb(nc);
    calx::random::Stream rng(24, 1, 0, 0);
    double ma = 0, mb = 0;
    for (std::size_t c = 0; c < nc; c++) ea[c] = 1e-3 * rng.normal(), eb[c] = 1e-3 * rng.normal(), ma += ea[c], mb += eb[c];
    for (std::size_t c = 0; c < nc; c++) ea[c] -= ma / nc, eb[c] -= mb / nc;  // equal (zero) volume
    a.set_state(ea, Vector(a.faces(), 0.0)), b.set_state(eb, Vector(b.faces(), 0.0));
    ProgrammableTank d(o);  // the difference, which obeys the unforced tank under the same friction
    Vector ed(nc);
    for (std::size_t c = 0; c < nc; c++) ed[c] = ea[c] - eb[c];
    d.set_state(ed, Vector(d.faces(), 0.0));
    double start = 0;
    for (double v : ed) start = std::max(start, std::abs(v));
    const auto u = symbols(400, 25);
    const Vector zero(d.faces(), 0.0);
    bool falls = true;
    double q = 1e300;
    for (double v : u) {
      a.apply(Vector{v, v, v}, o.symbol_duration), b.apply(Vector{v, v, v}, o.symbol_duration);
      const Vector r = d.face_friction(v);
      for (std::size_t k = 0; k < d.steps_per_symbol(); k++) {
        d.step(zero, r);
        const double q1 = d.invariant();
        falls = falls && q1 <= q * (1 + 1e-12) + 1e-300;
        q = q1;
      }
    }
    double end = 0;
    for (std::size_t c = 0; c < nc; c++) end = std::max(end, std::abs(a.surface()[c] - b.surface()[c]));
    s.check("echo state: the difference's energy never rises, and after 100 s it is below 10⁻¹² of its start", falls ? end / start : 1.0, 1e-12);
  }

  // 5 and 6. Symmetry and Rayleigh–Ritz.
  {
    const auto flat = square(0, 0.15, 0.15);
    const auto sym = splitting(flat, square(0.05, 0.15, 0.15));
    const auto none = splitting(flat, flat);
    const double scale = 4 * g * flat.depth / (0.025 * 0.025) * std::pow(std::sin(3.14159265358979323846 / 24), 2);
    s.check("D4: flat and D4-invariant floors keep (1, 0) and (0, 1) degenerate", std::max(sym.actual, none.actual) / scale, 1e-12);
    const auto s1 = splitting(flat, square(0.05, 0.09, 0.19)), s2 = splitting(flat, square(0.025, 0.09, 0.19));
    const double e1 = std::abs(s1.actual / s1.predicted - 1), e2 = std::abs(s2.actual / s2.predicted - 1);
    std::printf("note  Rayleigh–Ritz: split %.4e predicted %.4e (ε = 0.05), relative errors %.3e and %.3e (ε/2)\n", s1.actual, s1.predicted, e1, e2);
    s.check("Rayleigh–Ritz: a D4-breaking bump splits the pair as the 2 × 2 matrix predicts (ε = 0.05), error of first order",
            e1 / e2 > 1.8 && e1 / e2 < 2.2 ? e1 : 1.0, 0.03);
  }

  // 7. Superposition.
  {
    calx::random::Stream rng(26, 1, 0, 0);
    std::vector<double> u1(300), u2(300), u12(300);
    for (std::size_t t = 0; t < 300; t++) u1[t] = rng.uniform(-0.5, 0.5), u2[t] = rng.uniform(-0.5, 0.5), u12[t] = u1[t] + u2[t];
    auto defect = [&](const ProgrammableTankOptions& o) {
      ProgrammableTank tank(o);
      const auto X1 = tank.run_symbols(u1), X2 = tank.run_symbols(u2), X12 = tank.run_symbols(u12);
      double err = 0, peak = 0;
      for (std::size_t k = 0; k < X1.a.size(); k++) err = std::max(err, std::abs(X12.a[k] - X1.a[k] - X2.a[k])), peak = std::max(peak, std::abs(X12.a[k]));
      return err / peak;
    };
    const double on = defect(regime(true, true));
    std::printf("note  superposition defect with the field on: %.3e\n", on);
    s.check("superposition: exact with the field off (shaped floor); fails above 1% with it on", on > 1e-2 ? defect(regime(true, false)) : 1.0, 1e-12);
  }

  // 8. β s² for symbols ±1.
  {
    const auto u = symbols(1200, 27);
    std::vector<double> y(u.size(), 0.0);
    for (std::size_t t = 3; t < u.size(); t++) y[t] = u[t - 1] * u[t - 3];
    const Split sp{200, 800};
    auto predictions = [&](double beta) {
      ProgrammableTankOptions o = regime(true, false);
      o.square_forcing = beta;
      ProgrammableTank tank(o);
      const auto X = tank.run_symbols(u);
      return tyche::learning::apply_readout(tyche::learning::fit_readout(X, y, sp.washout, sp.train_end, 1e-10), X);
    };
    const auto p0 = predictions(0), p1 = predictions(0.5);
    double err = 0, peak = 0;
    for (std::size_t t = sp.washout; t < u.size(); t++) err = std::max(err, std::abs(p1[t] - p0[t])), peak = std::max(peak, std::abs(p0[t]));
    s.check("β s², symbols ±1, field off: the readout's predictions unchanged", err / peak, 1e-8);
  }

  // 9 and 10. The four regimes.
  {
    const std::size_t T = 4000;
    const Split sp{200, 2400};
    const double n_test = static_cast<double>(T - sp.train_end), sigma = 0.5 / std::sqrt(n_test);
    const auto u = symbols(T, 7);
    std::vector<double> y(T, 0.0);
    for (std::size_t t = 3; t < T; t++) y[t] = u[t - 1] * u[t - 3];
    const char* names[4] = {"flat, no field (bucket)", "shaped, no field", "flat, field", "shaped, field (co-design)"};
    double acc[4], mcl[4], mcn[4];
    bool wins = true;
    for (int k = 0; k < 4; k++) {
      const auto o = regime(k % 2 == 1, k >= 2);
      ProgrammableTank tank(o);
      const auto X = tank.run_symbols(u);
      acc[k] = xor_accuracy(X, y, sp);
      mcl[k] = tyche::learning::memory_capacity(X, u, sp, 20, 1e-10).total;
      mcn[k] = nonlinear_capacity(X, u, sp, 6);
      if (k >= 2) {
        ProgrammableTank twin(ProgrammableTank::linear_twin(o));
        const auto cmp = tyche::learning::compare(X, twin.run_symbols(u), u, y, sp, 6, 1e-10);
        std::printf("note  %s, product target: NRMSE %.3f, linear twin %.3f, delay line %.3f\n", names[k], cmp.system, cmp.linear_twin, cmp.delay_line);
        wins = wins && cmp.system_wins();
      }
      std::printf("note  %-27s XOR %.4f  MC_lin %.3f (20 delays)  MC_nl %.4f (15 products)\n", names[k], acc[k], mcl[k], mcn[k]);
    }
    std::printf("note  super-additivity: MC_nl(co-design) − MC_nl(shaped) − MC_nl(field) = %.4f (manuscript: 1.0258 − 0.1021 − 0.4909)\n",
                mcn[3] - mcn[1] - mcn[2]);
    const double bound = 37.697 / n_test;  // χ²₁₅ at 0.999
    s.require("linear regimes: XOR within 3.3σ of 1/2 and MC_nl below χ²₁₅(0.999)/n_test",
              std::abs(acc[0] - 0.5) < 3.3 * sigma && std::abs(acc[1] - 0.5) < 3.3 * sigma && mcn[0] < bound && mcn[1] < bound);
    s.require("field regimes: XOR above 1/2 + 5σ, and the tank beats its linear twin and a delay line",
              acc[2] > 0.5 + 5 * sigma && acc[3] > 0.5 + 5 * sigma && wins);
  }
  return s.done();
}
