// Checks of framing holonomy (framing_holonomy.hpp).
//
// - EC12 Part C, recomputed on physis's quaternions: drift 0.446935, ‖F₁₂‖ = 1.523155, θ_W = 0.317361, tr W = 2.900124,
//   the axis and the matrix of eq. (W_explicit) to six figures; the flat cycle's drift is 0 to rounding.
// - F₁₂ = J₃ − αJ₂ and ‖F₁₂‖_F = √(2(1 + α²)), the bracket by cross products against matrix commutators.
// - The chapter's third-order logarithm leaves a residual of order ε⁴ (ratio 16 on halving ε), and the drift is
//   ε²‖F₁₂‖ + O(ε⁴); the reversed loop gives Wᵀ and ‖W − Wᵀ‖_F = 2√2 sin θ_W, which is 0.882641, not the chapter's
//   0.882555 (its 36.3669° is right).
// - Vertex gauge transformations conjugate the holonomy by the base point's rotation and leave trace and drift; a
//   pure-gauge field has W = I.
// - The Corollary's alignment ⟨e₁, W^m e₁⟩ equals its closed form and its values 0.3526 (m = 4), 0.0647 (m = 5); it
//   is periodic, not secular: it reaches 2n₁² − 1 = −0.84 near m = 10 and returns above 0.99 at m = 20.
// - dim H⁰ of the framing sheaf equals the dimension of the holonomies' common fixed space, and takes 3, 1, 1, 0 on a
//   flat field, one axis, a rotation by π, two axes; the Klein four-group of π rotations is abelian and fixes
//   nothing, so commuting holonomies do not give the escape the chapter names, a shared axis does.
// - The frustration floor (w_min/L)‖Wv₀ − v₀‖² holds for random sections on random graphs and is attained by the
//   harmonic extension on a bare cycle; a single cycle never obstructs (dim H⁰ = 1, its axis); with two axes,
//   dim H⁰ = 0 and consensus diffusion takes every section to 0.
// - The path-divergence bound ‖(W − I)v₀‖ ≤ Δ/√2 ≤ Σ_p Δ(∂p)/√2 holds on a 3 × 3 lattice of random plaquettes.
// - Horn's Procrustes recovers a rotation exactly from noiseless scores and to O(1/√N) from noisy ones.
// - The Protocol's ceiling δ_tol = 0.05 does not ensure f₅ ≥ 0.99: the worst axis gives 0.9844; 0.99 needs Δ ≤ 0.0400.
// - Its Step 5 without the lock is gradient descent on the Wilson action (never rising); with the lock, run from
//   EC12's plaquette, it ends with drift and leakage below the Protocol's tolerances and the anchor fixed by W, though
//   the action is then not monotone (it rose by 1.8e−8 once).

#include <physical_computing/language/framing_holonomy.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing::language;
using physis::geometry::cross;
using physis::geometry::dot;
using physis::geometry::norm;
using physis::geometry::skew;

namespace {

Vec3 random_vector(calx::random::Stream& r, double scale) { return {scale * r.normal(), scale * r.normal(), scale * r.normal()}; }
Rotation random_rotation(calx::random::Stream& r) { return Rotation::from_quaternion(r.normal(), r.normal(), r.normal(), r.normal()); }

double operator_gap(const Rotation& W) { return 2 * std::sin(W.angle() / 2); }  // ‖W − I‖₂

}  // namespace

int main() {
  calx::verification::Suite s;
  const Vec3 a1{1, 0, 0}, a2{0, 1, 0.4};
  const double eps = 0.55;
  const Rotation W = plaquette(a1, a2, eps);

  // 1. EC12 Part C.
  {
    const Vec3 n = axis(W), F = cross(a1, a2);
    const Mat3 m = W.matrix();
    const double ref[3][3] = {{0.954028, 0.299172, 0.018105}, {-0.296328, 0.950572, -0.092751}, {-0.044958, 0.083122, 0.995525}};
    double worst = 0;
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) worst = std::max(worst, std::fabs(m[i][j] - ref[i][j]));
    worst = std::max({worst, std::fabs(frobenius_from_identity(W) - 0.446935), std::fabs(drift(W) - 0.446935), std::fabs(std::sqrt(2.0) * norm(F) - 1.523155),
                      std::fabs(W.angle() - 0.317361), std::fabs(trace(W) - 2.900124), std::fabs(n[0] - 0.281792), std::fabs(n[1] - 0.101043),
                      std::fabs(n[2] + 0.954140)});
    s.check("EC12: drift, curvature norm, angle, trace, axis and W reproduced to the printed six figures", worst, 6e-7);
    const Rotation flat = plaquette(a1, a1, eps);
    s.check("EC12: the flat cycle A₂ = A₁ has drift 0 to rounding", frobenius_from_identity(flat), 1e-15);
    std::printf("      drift %.6f, |F| %.6f, theta %.6f, trace %.6f, axis (%.6f, %.6f, %.6f)\n", drift(W), std::sqrt(2.0) * norm(F), W.angle(), trace(W), n[0],
                n[1], n[2]);
  }

  // 2. The curvature in closed form, against matrix commutators.
  {
    double worst = 0;
    for (double alpha : {-2.0, 0.0, 0.4, 3.0}) {
      const Vec3 b{0, 1, alpha};
      const Mat3 A = skew(a1), B = skew(b);
      using namespace physis::geometry::operators;
      const Mat3 C = A * B - B * A, ref = skew(Vec3{0, -alpha, 1});
      worst = std::max(worst, physis::geometry::max_difference(C, ref));
      worst = std::max(worst, std::fabs(std::sqrt(2.0) * norm(cross(a1, b)) - std::sqrt(2 * (1 + alpha * alpha))));
    }
    s.check("curvature: [J₁, J₂ + αJ₃] = J₃ − αJ₂ and its norm √(2(1 + α²)), α ∈ {−2, 0, 0.4, 3}", worst, 1e-15);
  }

  // 3. Third-order BCH and the drift's expansion.
  {
    const double e1 = 0.04, e2 = 0.02;
    const auto residual = [&](double e) {
      const Vec3 l = plaquette(a1, a2, e).log(), b = bch_log(a1, a2, e);
      return norm(Vec3{l[0] - b[0], l[1] - b[1], l[2] - b[2]});
    };
    const auto drift_res = [&](double e) { return std::fabs(drift(plaquette(a1, a2, e)) - e * e * std::sqrt(2.0) * norm(cross(a1, a2))); };
    const double r_bch = residual(e1) / residual(e2), r_drift = drift_res(e1) / drift_res(e2);
    s.check("BCH: the third-order logarithm's residual is O(ε⁴) (ratio on halving ε, minus 16)", r_bch - 16, 0.3);
    s.check("BCH: drift − ε²‖F₁₂‖ is O(ε⁴) (ratio on halving ε, minus 16)", r_drift - 16, 0.3);
    std::printf("      ratios %.4f (log), %.4f (drift); at eps = 0.55 eps^2|F| = %.6f against the drift %.6f\n", r_bch, r_drift,
                eps * eps * std::sqrt(2.0) * norm(cross(a1, a2)), drift(W));
    using physis::geometry::operators::operator*;
    const Rotation rev = Rotation::exp(-eps * a1) * Rotation::exp(-eps * a2) * Rotation::exp(eps * a1) * Rotation::exp(eps * a2);
    const Mat3 m = W.matrix(), r = rev.matrix();
    double gap = 0, sym = 0;
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) gap += (m[i][j] - m[j][i]) * (m[i][j] - m[j][i]), sym = std::max(sym, std::fabs(r[i][j] - m[j][i]));
    s.check("reversal: W(γ⁻¹) = Wᵀ and ‖W − Wᵀ‖_F = 2√2 sin θ_W", std::max(sym, std::fabs(std::sqrt(gap) - 2 * std::sqrt(2.0) * std::sin(W.angle()))), 1e-14);
    s.require("reversal: the chapter's 0.882555 is not 2√2 sin θ_W (which is 0.882641); its 36.3669° = 2θ_W is right",
              std::fabs(std::sqrt(gap) - 0.882555) > 5e-5 && std::fabs(2 * W.angle() * 180 / M_PI - 36.3669) < 1e-3);
    std::printf("      ||W - W^T||_F = %.6f; 2 theta = %.4f degrees\n", std::sqrt(gap), 2 * W.angle() * 180 / M_PI);
  }

  // 4. Gauge covariance on the four arenas.
  {
    using physis::geometry::operators::operator*;
    const LinkField F(4, {{0, 1, Rotation::exp(eps * a1)}, {1, 2, Rotation::exp(eps * a2)}, {2, 3, Rotation::exp(-eps * a1)}, {3, 0, Rotation::exp(-eps * a2)}});
    const Path loop{{0, 1}, {1, 1}, {2, 1}, {3, 1}};
    calx::random::Stream r(65, 1, 0, 0);
    double worst = 0;
    for (int trial = 0; trial < 50; trial++) {
      std::vector<Rotation> g(4);
      for (auto& x : g) x = random_rotation(r);
      const Rotation Wg = F.gauge(g).holonomy(loop), conj = g[0] * F.holonomy(loop) * g[0].inverse();
      worst = std::max({worst, std::fabs(trace(Wg) - trace(W)), std::fabs(drift(Wg) - drift(W)), physis::geometry::max_difference(Wg.matrix(), conj.matrix())});
    }
    std::vector<Rotation> h(4);
    for (auto& x : h) x = random_rotation(r);
    LinkField pure(4, {{0, 1, h[1] * h[0].inverse()}, {1, 2, h[2] * h[1].inverse()}, {2, 3, h[3] * h[2].inverse()}, {3, 0, h[0] * h[3].inverse()}});
    s.check("gauge: holonomy conjugated by g(base), trace and drift kept, over 50 random gauges; a pure gauge field has W = I",
            std::max(worst, frobenius_from_identity(pure.holonomy(loop))), 1e-13);
  }

  // 5. The Corollary.
  {
    const Vec3 e1{1, 0, 0};
    double worst = 0, low = 1;
    int at = 0;
    for (int m = 1; m <= 40; m++) {
      const double a = alignment(W, e1, m);
      worst = std::max(worst, std::fabs(a - alignment_closed(W, e1, m)));
      if (a < low) low = a, at = m;
    }
    const double n1 = axis(W)[0];
    s.check("corollary: ⟨e₁, W^m e₁⟩ equals n₁² + (1 − n₁²)cos(mθ) for m ≤ 40, with 0.3526 at m = 4 and 0.0647 at m = 5",
            std::max({worst, std::fabs(alignment(W, e1, 4) - 0.3526), std::fabs(alignment(W, e1, 5) - 0.0647)}), 5e-5);
    s.require("corollary: not secular: the least alignment, near 2n₁² − 1, at m ≈ π/θ; above 0.99 again at m = 20",
              std::fabs(low - (2 * n1 * n1 - 1)) < 0.01 && std::abs(at - static_cast<int>(std::lround(M_PI / W.angle()))) <= 1 && alignment(W, e1, 20) > 0.99);
    std::printf("      least alignment %.4f at m = %d (2 n1^2 - 1 = %.4f); m = 20: %.4f; period 2 pi/theta = %.2f cycles\n", low, at, 2 * n1 * n1 - 1,
                alignment(W, e1, 20), 2 * M_PI / W.angle());
  }

  // 6. dim H⁰ against the fixed space.
  {
    const auto triangle_with_chord = [](Rotation u, Rotation v) {
      // Vertices 0..3: a square 0-1-2-3 with chord 0-2, so two fundamental cycles.
      return LinkField(4, {{0, 1, u}, {1, 2, Rotation()}, {2, 3, v}, {3, 0, Rotation()}, {0, 2, Rotation()}});
    };
    const Rotation x = Rotation::about(Vec3{1, 0, 0}, 0.7), x2 = Rotation::about(Vec3{1, 0, 0}, -1.3), y = Rotation::about(Vec3{0, 1, 0}, 0.4);
    const Rotation pi_x = Rotation::about(Vec3{1, 0, 0}, M_PI), pi_y = Rotation::about(Vec3{0, 1, 0}, M_PI);
    struct Case { const char* name; LinkField F; std::size_t expected; };
    std::vector<Case> cases = {{"flat", triangle_with_chord(Rotation(), Rotation()), 3}, {"one axis", triangle_with_chord(x, x2), 1},
                               {"rotation by pi", triangle_with_chord(pi_x, Rotation()), 1}, {"two axes", triangle_with_chord(x, y), 0},
                               {"Klein four-group", triangle_with_chord(pi_x, pi_y), 0}};
    bool ok = true;
    for (const auto& c : cases) {
      const std::size_t h0 = c.F.sheaf().h0(), fixed = c.F.fixed_dimension();
      ok = ok && h0 == c.expected && fixed == c.expected;
      std::printf("      %s: dim H0 %zu, fixed %zu\n", c.name, h0, fixed);
    }
    // The Klein four-group's two holonomies commute.
    const auto K = cases[4].F;
    const auto cyc = K.fundamental_cycles();
    const Rotation g1 = K.holonomy(cyc[0]), g2 = K.holonomy(cyc[1]);
    const bool commute = physis::geometry::max_difference((g1 * g2).matrix(), (g2 * g1).matrix()) < 1e-14;
    s.require("sheaf: dim H⁰ = the common fixed space: 3, 1, 1, 0, 0; the Klein four-group's holonomies commute and fix nothing", ok && commute);
  }

  // 7. The frustration floor, and its tightness.
  {
    calx::random::Stream r(65, 2, 0, 0);
    bool holds = true;
    double least_slack = 1e9;
    for (int trial = 0; trial < 200; trial++) {
      const std::size_t n = 4 + r.below(5);
      std::vector<Link> links;
      for (std::size_t v = 1; v < n; v++) links.push_back({r.below(v), v, random_rotation(r), 0.2 + r.uniform()});
      for (int k = 0; k < 3; k++) {
        const std::size_t u = r.below(n), v = r.below(n);
        if (u != v) links.push_back({u, v, random_rotation(r), 0.2 + r.uniform()});
      }
      const LinkField F(n, links);
      std::vector<Vec3> sec(n);
      for (auto& v : sec) v = physis::geometry::unit(random_vector(r, 1));
      const double E = F.frustration(sec);
      for (const auto& c : F.fundamental_cycles()) {
        double wmin = 1e9;
        for (const auto& [e, sg] : c) wmin = std::min(wmin, links[e].weight);
        const Vec3 Wv = F.holonomy(c).apply(sec[0]);
        const double gap = (Wv[0] - sec[0][0]) * (Wv[0] - sec[0][0]) + (Wv[1] - sec[0][1]) * (Wv[1] - sec[0][1]) + (Wv[2] - sec[0][2]) * (Wv[2] - sec[0][2]);
        const double bound = wmin / static_cast<double>(c.size()) * gap;
        holds = holds && E >= bound * (1 - 1e-12);
        least_slack = std::min(least_slack, E / std::max(bound, 1e-300));
      }
    }
    s.require("floor: E ≥ (w_min/L)‖Wv₀ − v₀‖² for every fundamental cycle of 200 random graphs and sections", holds);
    // A bare cycle of length 5, equal weights, the base vertex held: the least energy is the bound.
    std::vector<Link> ring;
    for (std::size_t v = 0; v < 5; v++) ring.push_back({v, (v + 1) % 5, random_rotation(r), 0.7});
    const LinkField R(5, ring);
    const Vec3 v0 = physis::geometry::unit(random_vector(r, 1));
    const auto ext = R.sheaf().harmonic_extension({0}, {v0[0], v0[1], v0[2]});
    const Rotation Wr = R.holonomy({{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}});
    const Vec3 Wv = Wr.apply(v0);
    const double gap = (Wv[0] - v0[0]) * (Wv[0] - v0[0]) + (Wv[1] - v0[1]) * (Wv[1] - v0[1]) + (Wv[2] - v0[2]) * (Wv[2] - v0[2]);
    s.check("floor: attained on a bare cycle by the harmonic extension (relative gap)", (ext.energy - 0.7 / 5 * gap) / (0.7 / 5 * gap), 1e-10);
    std::printf("      least E/bound over the random cases %.3f\n", least_slack);

    // One cycle never obstructs in SO(3): its holonomy fixes its axis.
    s.require("floor: a single cycle has dim H⁰ = 1 whatever its holonomy (every rotation fixes its axis)", R.sheaf().h0() == 1);
    // Consensus diffusion with dim H⁰ = 0: two cycles with holonomies about distinct axes.
    const LinkField two(4, {{0, 1, Rotation::about(Vec3{1, 0, 0}, 0.7)}, {1, 2, Rotation()}, {2, 3, Rotation::about(Vec3{0, 1, 0}, 0.4)}, {3, 0, Rotation()}, {0, 2, Rotation()}});
    const auto sh = two.sheaf();
    const auto sp = sh.spectrum();
    std::vector<double> x0(12);
    for (auto& v : x0) v = r.normal();
    const auto xt = sh.diffuse(x0, 20);
    double n0 = 0, nt = 0;
    for (std::size_t i = 0; i < 12; i++) n0 += x0[i] * x0[i], nt += xt[i] * xt[i];
    s.require("floor: with dim H⁰ = 0, λ_min > 0 and ‖x(t)‖ ≤ e^{−λ_min t}‖x(0)‖ (t = 20)",
              sp.kernel == 0 && sp.values[0] > 0 && std::sqrt(nt) <= std::exp(-sp.values[0] * 20) * std::sqrt(n0) * (1 + 1e-9));
    std::printf("      lambda_min %.4f; |x(20)|/|x(0)| = %.3e\n", sp.values[0], std::sqrt(nt / n0));
  }

  // 8. The path-divergence bound on a 3 × 3 lattice.
  {
    calx::random::Stream r(65, 3, 0, 0);
    // Vertices (i, j), 0 ≤ i, j ≤ 3; horizontal links then vertical ones.
    const auto id = [](int i, int j) { return static_cast<std::size_t>(4 * j + i); };
    std::vector<Link> links;
    std::vector<std::vector<std::size_t>> hlink(4, std::vector<std::size_t>(4)), vlink(4, std::vector<std::size_t>(4));
    for (int j = 0; j <= 3; j++)
      for (int i = 0; i < 3; i++) hlink[i][j] = links.size(), links.push_back({id(i, j), id(i + 1, j), Rotation::exp(random_vector(r, 0.3))});
    for (int i = 0; i <= 3; i++)
      for (int j = 0; j < 3; j++) vlink[i][j] = links.size(), links.push_back({id(i, j), id(i, j + 1), Rotation::exp(random_vector(r, 0.3))});
    const LinkField F(16, links);
    double sum = 0;
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) {
        const Path p{{hlink[i][j], 1}, {vlink[i + 1][j], 1}, {hlink[i][j + 1], -1}, {vlink[i][j], -1}};
        sum += drift(F.holonomy(p)) / std::sqrt(2.0);
      }
    Path boundary;
    for (int i = 0; i < 3; i++) boundary.push_back({hlink[i][0], 1});
    for (int j = 0; j < 3; j++) boundary.push_back({vlink[3][j], 1});
    for (int i = 2; i >= 0; i--) boundary.push_back({hlink[i][3], -1});
    for (int j = 2; j >= 0; j--) boundary.push_back({vlink[0][j], -1});
    const Rotation Wb = F.holonomy(boundary);
    bool ok = true;
    for (int k = 0; k < 20; k++) {
      const Vec3 v0 = physis::geometry::unit(random_vector(r, 1)), w = Wb.apply(v0);
      ok = ok && norm(Vec3{w[0] - v0[0], w[1] - v0[1], w[2] - v0[2]}) <= operator_gap(Wb) + 1e-14;
    }
    ok = ok && std::fabs(operator_gap(Wb) - drift(Wb) / std::sqrt(2.0)) < 1e-14 && drift(Wb) / std::sqrt(2.0) <= sum;
    s.require("soundness: ‖(W − I)v₀‖ ≤ Δ(γ)/√2 ≤ Σ_p Δ(∂p)/√2 on a 3 × 3 lattice of random links", ok);
    std::printf("      boundary %.4f <= sum over plaquettes %.4f\n", drift(Wb) / std::sqrt(2.0), sum);
  }

  // 9. Procrustes.
  {
    calx::random::Stream r(65, 4, 0, 0);
    const Rotation R = random_rotation(r);
    const auto error = [&](std::size_t N, double noise, std::uint64_t key) {
      calx::random::Stream q(65, 5, static_cast<std::uint32_t>(key), 0);
      std::vector<Vec3> a(N), b(N);
      for (std::size_t k = 0; k < N; k++) {
        a[k] = physis::geometry::unit(random_vector(q, 1));
        const Vec3 rb = R.apply(a[k]);
        b[k] = {rb[0] + noise * q.normal(), rb[1] + noise * q.normal(), rb[2] + noise * q.normal()};
      }
      return distance(procrustes(a, b), R);
    };
    s.check("procrustes: Horn's method recovers a rotation from 24 noiseless pairs (angle of R̂⁻¹R)", error(24, 0, 1), 1e-12);
    double e24 = 0, e2400 = 0;
    for (std::uint64_t k = 0; k < 40; k++) e24 += error(24, 0.1, 100 + k) / 40, e2400 += error(2400, 0.1, 200 + k) / 40;
    s.check("procrustes: with noise 0.1 the error falls as 1/√N (mean over 40 draws, N = 24 against 2400; ratio − 10)", e24 / e2400 - 10, 2);
    std::printf("      mean angle error %.4f (N = 24), %.5f (N = 2400)\n", e24, e2400);
  }

  // 10. The Protocol's ceiling.
  {
    const double f5 = worst_alignment(0.05, 5), need = drift_for_alignment(0.99, 5);
    s.require("protocol: δ_tol = 0.05 allows f₅ = 0.9844 < 0.99 for an axis normal to the anchor; f₅ ≥ 0.99 needs Δ ≤ 0.0400",
              f5 < 0.99 && std::fabs(f5 - 0.98441) < 1e-4 && std::fabs(need - 0.04003) < 1e-4);
    std::printf("      worst f5 at drift 0.05: %.5f; drift for f5 = 0.99: %.5f\n", f5, need);
  }

  // 11. The Protocol's Step 5 from EC12's plaquette.
  {
    using physis::geometry::operators::operator*;
    LinkField F(4, {{0, 1, Rotation::exp(eps * a1)}, {1, 2, Rotation::exp(eps * a2)}, {2, 3, Rotation::exp(-eps * a1)}, {3, 0, Rotation::exp(-eps * a2)}});
    // Without the lock, Step 5 is gradient descent on the Wilson action: it never rises.
    {
      AnchoringDescent P(F, {{{0, 1}, {1, 1}, {2, 1}, {3, 1}}}, Vec3{1, 0, 0}, 0.1, 0.0);
      bool mono = true;
      double prev = P.action();
      for (int k = 0; k < 200; k++) {
        P.step();
        mono = mono && P.action() <= prev + 1e-15;
        prev = P.action();
      }
      s.require("protocol: Step 5 without the lock lowers the Wilson action at every step (200 steps) to a flat plaquette", mono && P.action() < 1e-10);
      std::printf("      without the lock: action %.2e after 200 steps, leakage %.4f (the links leave the anchor's stabiliser)\n", P.action(), P.leakage());
    }
    AnchoringDescent D(F, {{{0, 1}, {1, 1}, {2, 1}, {3, 1}}}, Vec3{1, 0, 0}, 0.1, 0.1);
    bool down = true;
    double rise = 0;
    double prev = D.action();
    const double first = prev, drift0 = D.max_drift(), leak0 = D.leakage();
    int steps = 0;
    for (; steps < 2000 && (D.max_drift() > 0.04 || D.leakage() > 0.05); steps++) {
      D.step();
      const double a = D.action();
      down = down && a <= prev + 1e-15;
      rise = std::max(rise, a - prev);
      prev = a;
    }
    const Rotation Wf = D.field().holonomy({{0, 1}, {1, 1}, {2, 1}, {3, 1}});
    const Vec3 e1{1, 0, 0}, w = Wf.apply(e1);
    s.require("protocol: Step 5 with the lock ends with drift ≤ 0.04 and leakage ≤ 0.05, the anchor fixed by W to 1e−3",
              D.max_drift() <= 0.04 && D.leakage() <= 0.05 && dot(w, e1) > 0.999);
    std::printf("      with the lock, %d steps: action %.4f -> %.2e, drift %.4f -> %.4f, leakage %.4f -> %.4f; <e1, W e1> = %.6f\n", steps, first, D.action(),
                drift0, D.max_drift(), leak0, D.leakage(), dot(w, e1));
    std::printf("      the lock is not a descent of the action: %s (largest rise %.2e)\n", down ? "monotone here" : "the action rose", rise);
  }

  // 12. Description.
  {
    const auto d = LinkField(2, {{0, 1, Rotation()}}).describe();
    s.require("describe: a model with no material substrate", d.family == "language" && !d.limits.empty());
  }
  return s.done();
}
