// Checks of philosophy::aesthetics (judgment.hpp): non-scalar Pareto frontiers, exact discrete Helmholtz-Hodge
// decomposition of pairwise aesthetic judgments, Condorcet cyclic taste theorem, Three-Step Aesthetic Quotient Tower
// residue monotonicity, and orthogonal cross-judge aesthetic alignment diagnostics.

#include <philosophy/aesthetics/judgment.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <vector>

namespace pa = philosophy::aesthetics;

namespace {
template <class F>
bool refuses(F&& f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- 1. Plural Non-Scalar Aesthetic Spaces & Pareto Frontier
  {
    std::vector<pa::AestheticWork> works = {
        {"w0", "Bach Fugue",           {0.95, 0.85, 0.70}, 'A', true},
        {"w1", "Coltrane Hexatonic",   {0.75, 0.98, 0.92}, 'A', true},
        {"w2", "Dominated Derivative", {0.70, 0.80, 0.60}, 'C', false},
        {"w3", "Tragic Beiju Study",   {0.60, 0.65, 0.99}, 'A', true},
    };
    const auto pa_res = pa::pareto_analysis(works);
    s.require("Pareto frontier keeps three mutually incomparable works and flags the strictly dominated one",
              pa_res.frontier == std::vector<std::size_t>{0, 1, 3} &&
                  pa_res.dominated == std::vector<std::size_t>{2} &&
                  pa_res.incomparable_pairs.size() == 4);
    s.check("incomparability rate is 4/6", pa_res.incomparability_rate - (4.0 / 6.0), 1e-12);
  }

  // ---- 2. Pure Gradient (Transitive) Pairwise Judgment
  {
    // Exact linear utility potential u = [2, 1, -1, -2] => Y_ij = u_i - u_j
    const std::vector<double> u = {2.0, 1.0, -1.0, -2.0};
    pa::Matrix Y(4, std::vector<double>(4, 0.0));
    for (std::size_t i = 0; i < 4; ++i)
      for (std::size_t j = 0; j < 4; ++j)
        Y[i][j] = u[i] - u[j];

    const auto hd = pa::hodge_decompose_judgment(Y);
    s.check("pure gradient judgment recovers exact potential up to zero mean",
            std::fabs(hd.potential[0] - 2.0) + std::fabs(hd.potential[3] + 2.0), 1e-14);
    s.check("pure gradient has transitivity_ratio == 1 and curl_ratio == 0",
            std::fabs(hd.transitivity_ratio - 1.0) + hd.curl_ratio, 1e-14);
    s.require("pure gradient has zero non-trivial 3-cycles", hd.top_cycles.empty());
  }

  // ---- 3. Condorcet Aesthetic Intransitivity Theorem (Pure Harmonic Curl)
  {
    // Cyclic preference: 0 > 1 > 2 > 0 (rock-paper-scissors contextual aesthetic taste)
    const auto Y_cyc = pa::build_pairwise_matrix(3, {{0, 1, 1.0}, {1, 2, 1.0}, {2, 0, 1.0}});
    const auto hd = pa::hodge_decompose_judgment(Y_cyc);
    s.check("Condorcet cycle has identically zero gradient potential and zero gradient energy",
            hd.gradient_energy, 1e-15);
    s.check("Condorcet cycle has 100% harmonic curl energy (curl_ratio == 1.0)",
            hd.curl_ratio - 1.0, 1e-15);
    s.check("Condorcet cycle triangle curl equals +3.0",
            hd.top_cycles.size() == 1 ? hd.top_cycles[0].curl - 3.0 : 99.0, 1e-14);
  }

  // ---- 4. Mixed Judgment: Exact Orthogonality and Pythagorean Energy Conservation on n = 5
  {
    const auto Y_mix = pa::build_pairwise_matrix(5, {
        {0, 1, 2.0}, {1, 2, 1.5}, {2, 0, 1.0},   // contains curl!
        {0, 3, 2.5}, {1, 3, 1.0}, {2, 3, 0.5},
        {0, 4, 3.0}, {1, 4, 2.0}, {2, 4, 1.5}, {3, 4, 1.0},
    });
    const auto hd = pa::hodge_decompose_judgment(Y_mix);
    s.check("Hodge orthogonality <grad(s), H> == 0 to machine precision", hd.orthogonality_residual, 1e-13);
    s.check("Pythagorean energy identity ||Y||^2 == ||grad(s)||^2 + ||H||^2",
            hd.total_energy - (hd.gradient_energy + hd.curl_energy), 1e-13);
    s.check("transitivity_ratio + curl_ratio == 1", hd.transitivity_ratio + hd.curl_ratio - 1.0, 1e-14);
    s.require("mixed judgment has both non-zero gradient and non-zero harmonic curl",
              hd.gradient_energy > 0.1 && hd.curl_energy > 0.1 && !hd.top_cycles.empty());
  }

  // ---- 5. Three-Step Aesthetic Quotient Tower & Exact Residue Entropy Monotonicity
  {
    // 12 fine states -> q1 (6 pairs, H1 = 1.000 bits) -> q2 (2 blocks of 6, H2 = log2(6) = 2.585 bits) -> q3 (1 verbal label, H3 = log2(12) = 3.585 bits)
    // Exact match to Huang TRJ-0206 / Gen 5.59 Suite CYC9A (1.000 < 2.585 < 3.585 bits)!
    const std::vector<int> q1 = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5};
    const std::vector<int> q2 = {0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1};
    const std::vector<int> q3 = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    const auto qt = pa::quotient_tower_residue(q1, q2, q3);
    s.require("quotient tower satisfies strict residue monotonicity 0 < H1 < H2 < H3", qt.strictly_increasing_residue);
    s.check("H(rho_1) = 1.000 bit", qt.residue_h1_bits - 1.0, 1e-12);
    s.check("H(rho_2) = log2(6) = 2.58496 bits", qt.residue_h2_bits - std::log2(6.0), 1e-12);
    s.check("H(rho_3) = log2(12) = 3.58496 bits", qt.residue_h3_bits - std::log2(12.0), 1e-12);
    s.check("blindness rate increases monotonically q1 < q2 < q3 == 1.0",
            (qt.blindness_rate_q1 < qt.blindness_rate_q2 && qt.blindness_rate_q2 < qt.blindness_rate_q3 &&
             std::fabs(qt.blindness_rate_q3 - 1.0) < 1e-12) ? 0.0 : 1.0, 1e-12);

    // Non-factoring quotient tower must be refused
    const std::vector<int> bad_q2 = {0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1};
    s.require("refuses q2 that violates coarsening factorization through q1",
              refuses([&]() { pa::quotient_tower_residue(q1, bad_q2, q3); }));
  }

  // ---- 6. Cross-Judge Aesthetic Alignment & Orthogonal Inner-Product Decomposition
  {
    // Judge A: mixed gradient + positive curl on (0,1,2)
    const auto Y_a = pa::build_pairwise_matrix(4, {
        {0, 1, 2.0}, {1, 2, 2.0}, {2, 0, 1.0}, {0, 3, 3.0}, {1, 3, 2.0}, {2, 3, 1.0},
    });
    // Judge B: agrees on gradient ranking (0,1,2 > 3) but REVERSES the contextual cycle on (0,1,2)!
    const auto Y_b = pa::build_pairwise_matrix(4, {
        {1, 0, 1.0}, {2, 1, 1.0}, {0, 2, 2.0}, {0, 3, 3.0}, {1, 3, 2.0}, {2, 3, 1.0},
    });
    std::vector<pa::AestheticWork> works = {
        {"w0", "A", {1}, 'A', true},
        {"w1", "B", {1}, 'A', true},
        {"w2", "C", {1}, 'C', false},
        {"w3", "D", {1}, 'C', false},
    };
    const auto align = pa::compare_judgments(Y_a, Y_b, works);
    s.check("orthogonal cross-judge inner-product identity <Y_A, Y_B> == <G_A, G_B> + <H_A, H_B>",
            align.orthogonal_inner_product_error, 1e-13);
    s.require("judges agree strongly on gradient potential (> 0.8) while opposing on cyclic curl (< 0)",
              align.gradient_cosine > 0.8 && align.curl_cosine < 0.0);
    s.check("Debt of Generativity share accurately reports 2/4 = 0.5 unendorsed works",
            align.debt_of_generativity_share - 0.5, 1e-12);

    // Self-alignment is exactly +1 on total, gradient, curl, and Kendall tau, with zero criticality asymmetry
    const auto self_align = pa::compare_judgments(Y_a, Y_a);
    s.check("self-alignment has exact +1 total, gradient, curl cosines and zero criticality asymmetry",
            std::fabs(self_align.total_cosine - 1.0) + std::fabs(self_align.gradient_cosine - 1.0) +
                std::fabs(self_align.curl_cosine - 1.0) + std::fabs(self_align.kendall_tau - 1.0) +
                self_align.criticality_asymmetry,
            1e-13);
  }

  return s.done();
}
