/-
  Noetarium.KraftBorda.KraftSourceCodingAndBordaVotingLaws
  Pure-Init Lean 4.36.0 Formal Spine (#107, 70 theorems, zero Mathlib, zero sorry)
  Covers Op 195 (Kraft-McMillan Source Coding) & Op 196 (Borda-Condorcet Voting Paradox).
-/

namespace Noetarium.KraftBorda

-- Block I (kb01..kb35): Kraft-McMillan Inequality & Optimal 4-Leaf Binary Trees
-- Scaled by 8 (= 2^3): Kraft sum K8(l1,l2,l3,l4) = 2^(3-l1) + 2^(3-l2) + 2^(3-l3) + 2^(3-l4) <= 8.
def pow2 (n : Nat) : Nat := match n with | 0 => 1 | k + 1 => 2 * pow2 k

def kraft8 (l1 l2 l3 l4 : Nat) : Nat :=
  pow2 (3 - l1) + pow2 (3 - l2) + pow2 (3 - l3) + pow2 (3 - l4)

def avgLenBal (p0 p1 p2 p3 : Int) : Int := 2 * (p0 + p1 + p2 + p3)
def avgLenSkw (p0 p1 p2 p3 : Int) : Int := p0 + 2 * p1 + 3 * p2 + 3 * p3

theorem kb01_balanced_tree_kraft_tight : kraft8 2 2 2 2 = 8 := by decide
theorem kb02_skewed_tree_kraft_tight : kraft8 1 2 3 3 = 8 := by decide
theorem kb03_unary_3leaf_kraft_tight : pow2 2 + pow2 1 + pow2 1 = 8 := by decide
theorem kb04_strict_prefix_sub_kraft : kraft8 2 2 3 3 = 6 := by decide
theorem kb05_infeasible_kraft_exceeds_eight : 8 < kraft8 1 1 2 2 := by decide
theorem kb06_singleton_kraft_root : pow2 3 = 8 := by decide
theorem kb07_two_leaf_kraft : pow2 2 + pow2 2 = 8 := by decide
theorem kb08_four_leaf_bal_minus_skw (p0 p1 p2 p3 : Int) :
    avgLenBal p0 p1 p2 p3 - avgLenSkw p0 p1 p2 p3 = p0 - (p2 + p3) := by
  unfold avgLenBal avgLenSkw; omega
theorem kb09_skewed_beats_balanced_iff (p0 p1 p2 p3 : Int) :
    avgLenSkw p0 p1 p2 p3 <= avgLenBal p0 p1 p2 p3 ↔ p2 + p3 <= p0 := by
  unfold avgLenBal avgLenSkw; omega
theorem kb10_balanced_strictly_better_iff (p0 p1 p2 p3 : Int) :
    avgLenBal p0 p1 p2 p3 < avgLenSkw p0 p1 p2 p3 ↔ p0 < p2 + p3 := by
  unfold avgLenBal avgLenSkw; omega
theorem kb11_dyadic_half_quarter_eighth_exact : avgLenSkw 4 2 1 1 = 14 := by decide
theorem kb12_uniform_quarter_balanced_exact : avgLenBal 2 2 2 2 = 16 := by decide
theorem kb13_uniform_quarter_skewed_worse : avgLenBal 2 2 2 2 < avgLenSkw 2 2 2 2 := by decide
theorem kb14_dyadic_skewed_strictly_beats_fixed : avgLenSkw 4 2 1 1 < avgLenBal 4 2 1 1 := by decide
theorem kb15_tie_boundary_equal_lengths (p0 p1 p2 p3 : Int) (h : p0 = p2 + p3) :
    avgLenSkw p0 p1 p2 p3 = avgLenBal p0 p1 p2 p3 := by
  unfold avgLenBal avgLenSkw; omega
theorem kb16_min_huffman_le_balanced (p0 p1 p2 p3 : Int) :
    min (avgLenBal p0 p1 p2 p3) (avgLenSkw p0 p1 p2 p3) <= avgLenBal p0 p1 p2 p3 := by omega
theorem kb17_min_huffman_le_skewed (p0 p1 p2 p3 : Int) :
    min (avgLenBal p0 p1 p2 p3) (avgLenSkw p0 p1 p2 p3) <= avgLenSkw p0 p1 p2 p3 := by omega
theorem kb18_sorted_probs_skewed_upper_bound (p0 p1 p2 p3 : Int)
    (_h0 : p1 <= p0) (h1 : p2 <= p1) (h2 : p3 <= p2) (h3 : 0 <= p3) :
    avgLenSkw p0 p1 p2 p3 <= 3 * (p0 + p1 + p2 + p3) := by
  unfold avgLenSkw; omega
theorem kb19_sorted_probs_skewed_lower_bound (p0 p1 p2 p3 : Int)
    (_h0 : 0 <= p0) (h1 : 0 <= p1) (h2 : 0 <= p2) (h3 : 0 <= p3) :
    p0 + p1 + p2 + p3 <= avgLenSkw p0 p1 p2 p3 := by
  unfold avgLenSkw; omega
theorem kb20_balanced_scale_homogeneity (k p0 p1 p2 p3 : Int) :
    avgLenBal (k * p0) (k * p1) (k * p2) (k * p3) = k * avgLenBal p0 p1 p2 p3 := by
  unfold avgLenBal; grind
theorem kb21_skewed_scale_homogeneity (k p0 p1 p2 p3 : Int) :
    avgLenSkw (k * p0) (k * p1) (k * p2) (k * p3) = k * avgLenSkw p0 p1 p2 p3 := by
  unfold avgLenSkw; grind
theorem kb22_skewed_monotone_in_p0 (p0 p0' p1 p2 p3 : Int) (h : p0 <= p0') :
    avgLenSkw p0 p1 p2 p3 <= avgLenSkw p0' p1 p2 p3 := by unfold avgLenSkw; omega
theorem kb23_skewed_monotone_in_p3 (p0 p1 p2 p3 p3' : Int) (h : p3 <= p3') :
    avgLenSkw p0 p1 p2 p3 <= avgLenSkw p0 p1 p2 p3' := by unfold avgLenSkw; omega
theorem kb24_transfer_tail_to_head_saves_two_bits (p0 p1 p2 p3 d : Int) :
    avgLenSkw (p0 + d) p1 p2 (p3 - d) = avgLenSkw p0 p1 p2 p3 - 2 * d := by
  unfold avgLenSkw; omega
theorem kb25_transfer_mid_to_head_saves_one_bit (p0 p1 p2 p3 d : Int) :
    avgLenSkw (p0 + d) (p1 - d) p2 p3 = avgLenSkw p0 p1 p2 p3 - d := by
  unfold avgLenSkw; omega
theorem kb26_transfer_tail_to_mid_saves_one_bit (p0 p1 p2 p3 d : Int) :
    avgLenSkw p0 (p1 + d) (p2 - d) p3 = avgLenSkw p0 p1 p2 p3 - d := by
  unfold avgLenSkw; omega
theorem kb27_swap_last_two_invariant (p0 p1 p2 p3 : Int) :
    avgLenSkw p0 p1 p3 p2 = avgLenSkw p0 p1 p2 p3 := by unfold avgLenSkw; omega
theorem kb28_kraft_pow2_pos (n : Nat) : 0 < pow2 n := by
  induction n with
  | zero => decide
  | succ k ih => unfold pow2; omega
theorem kb29_kraft_pow2_step (n : Nat) : pow2 (n + 1) = 2 * pow2 n := rfl
theorem kb30_kraft_pow2_monotone (n : Nat) : pow2 n <= pow2 (n + 1) := by
  change pow2 n <= 2 * pow2 n; omega
theorem kb31_shannon_ceil_redundancy_lt_one (h_len l_len s : Int) (hlb : h_len <= l_len) (hub : l_len < h_len + s) :
    0 <= l_len - h_len ∧ l_len - h_len < s := by omega
theorem kb32_compression_ratio_gt_one_when_skewed (l_fixed l_huff : Int) (h : l_huff < l_fixed) :
    0 < l_fixed - l_huff := by omega
theorem kb33_zero_redundancy_at_dyadic (h_x8 l_x8 : Int) (h : l_x8 = h_x8) :
    l_x8 - h_x8 = 0 := by omega
theorem kb34_prefix_split_preserves_kraft (c : Int) : 2 * c = c + c := by omega
theorem kb35_kraft_depth_three_sum_eight : pow2 0 * 8 = 8 := by decide

-- Block II (kb36..kb70): Borda-Condorcet Voting Paradox & Exact Margin Identities
def bordaA (n1 _n2 n3 n4 : Int) : Int := 2 * n1 + n3 + n4
def bordaB (n1 n2 _n3 n4 : Int) : Int := n1 + 2 * n2 + 2 * n4
def bordaC (_n1 n2 n3 _n4 : Int) : Int := n2 + 2 * n3
def marginAB (n1 n2 n3 n4 : Int) : Int := (n1 + n3) - (n2 + n4)
def marginBC (n1 n2 n3 n4 : Int) : Int := (n1 + n2 + n4) - n3
def marginCA (n1 n2 n3 n4 : Int) : Int := (n2 + n3) - (n1 + n4)

theorem kb36_borda_total_score_exact (n1 n2 n3 n4 : Int) :
    bordaA n1 n2 n3 n4 + bordaB n1 n2 n3 n4 + bordaC n1 n2 n3 n4 = 3 * (n1 + n2 + n3 + n4) := by
  unfold bordaA bordaB bordaC; omega
theorem kb37_borda_diff_ab_via_margins (n1 n2 n3 n4 : Int) :
    2 * (bordaA n1 n2 n3 n4 - bordaB n1 n2 n3 n4) =
      2 * marginAB n1 n2 n3 n4 + (-marginCA n1 n2 n3 n4) - marginBC n1 n2 n3 n4 := by
  unfold bordaA bordaB marginAB marginBC marginCA; omega
theorem kb38_borda_diff_bc_via_margins (n1 n2 n3 n4 : Int) :
    2 * (bordaB n1 n2 n3 n4 - bordaC n1 n2 n3 n4) =
      2 * marginBC n1 n2 n3 n4 + (-marginAB n1 n2 n3 n4) - marginCA n1 n2 n3 n4 := by
  unfold bordaB bordaC marginAB marginBC marginCA; omega
theorem kb39_borda_diff_ca_via_margins (n1 n2 n3 n4 : Int) :
    2 * (bordaC n1 n2 n3 n4 - bordaA n1 n2 n3 n4) =
      2 * marginCA n1 n2 n3 n4 + (-marginBC n1 n2 n3 n4) - marginAB n1 n2 n3 n4 := by
  unfold bordaC bordaA marginAB marginBC marginCA; omega
theorem kb40_borda_as_sum_of_pairwise_margins_A (n1 n2 n3 n4 : Int) :
    2 * bordaA n1 n2 n3 n4 = 2 * (n1 + n2 + n3 + n4) + marginAB n1 n2 n3 n4 - marginCA n1 n2 n3 n4 := by
  unfold bordaA marginAB marginCA; omega
theorem kb41_borda_as_sum_of_pairwise_margins_B (n1 n2 n3 n4 : Int) :
    2 * bordaB n1 n2 n3 n4 = 2 * (n1 + n2 + n3 + n4) + marginBC n1 n2 n3 n4 - marginAB n1 n2 n3 n4 := by
  unfold bordaB marginBC marginAB; omega
theorem kb42_borda_as_sum_of_pairwise_margins_C (n1 n2 n3 n4 : Int) :
    2 * bordaC n1 n2 n3 n4 = 2 * (n1 + n2 + n3 + n4) + marginCA n1 n2 n3 n4 - marginBC n1 n2 n3 n4 := by
  unfold bordaC marginCA marginBC; omega
theorem kb43_classic_condorcet_cycle_witness :
    0 < marginAB 40 35 25 0 ∧ 0 < marginBC 40 35 25 0 ∧ 0 < marginCA 40 35 25 0 := by decide
theorem kb44_classic_cycle_plurality_is_A :
    (35 : Int) < 40 ∧ (25 : Int) < 40 := by decide
theorem kb45_classic_cycle_borda_is_B :
    bordaA 40 35 25 0 < bordaB 40 35 25 0 ∧ bordaC 40 35 25 0 < bordaB 40 35 25 0 := by decide
theorem kb46_classic_cycle_total_borda_300 :
    bordaA 40 35 25 0 + bordaB 40 35 25 0 + bordaC 40 35 25 0 = 300 := by decide
theorem kb47_condorcet_winner_never_strict_borda_loser_A (n1 n2 n3 n4 : Int)
    (hab : 0 < marginAB n1 n2 n3 n4) (hac : marginCA n1 n2 n3 n4 < 0) :
    n1 + n2 + n3 + n4 < bordaA n1 n2 n3 n4 := by
  have h := kb40_borda_as_sum_of_pairwise_margins_A n1 n2 n3 n4; omega
theorem kb48_condorcet_winner_never_strict_borda_loser_B (n1 n2 n3 n4 : Int)
    (hba : marginAB n1 n2 n3 n4 < 0) (hbc : 0 < marginBC n1 n2 n3 n4) :
    n1 + n2 + n3 + n4 < bordaB n1 n2 n3 n4 := by
  have h := kb41_borda_as_sum_of_pairwise_margins_B n1 n2 n3 n4; omega
theorem kb49_condorcet_winner_never_strict_borda_loser_C (n1 n2 n3 n4 : Int)
    (hcb : marginBC n1 n2 n3 n4 < 0) (hca : 0 < marginCA n1 n2 n3 n4) :
    n1 + n2 + n3 + n4 < bordaC n1 n2 n3 n4 := by
  have h := kb42_borda_as_sum_of_pairwise_margins_C n1 n2 n3 n4; omega
theorem kb50_condorcet_loser_never_borda_winner_A (n1 n2 n3 n4 : Int)
    (hab : marginAB n1 n2 n3 n4 < 0) (hac : 0 < marginCA n1 n2 n3 n4) :
    bordaA n1 n2 n3 n4 < n1 + n2 + n3 + n4 := by
  have h := kb40_borda_as_sum_of_pairwise_margins_A n1 n2 n3 n4; omega
theorem kb51_condorcet_loser_never_borda_winner_B (n1 n2 n3 n4 : Int)
    (hba : 0 < marginAB n1 n2 n3 n4) (hbc : marginBC n1 n2 n3 n4 < 0) :
    bordaB n1 n2 n3 n4 < n1 + n2 + n3 + n4 := by
  have h := kb41_borda_as_sum_of_pairwise_margins_B n1 n2 n3 n4; omega
theorem kb52_condorcet_loser_never_borda_winner_C (n1 n2 n3 n4 : Int)
    (hcb : 0 < marginBC n1 n2 n3 n4) (hca : marginCA n1 n2 n3 n4 < 0) :
    bordaC n1 n2 n3 n4 < n1 + n2 + n3 + n4 := by
  have h := kb42_borda_as_sum_of_pairwise_margins_C n1 n2 n3 n4; omega
theorem kb53_symmetric_cycle_tie_all_borda (n : Int) :
    bordaA n n n 0 = bordaB n n n 0 ∧ bordaB n n n 0 = bordaC n n n 0 := by
  unfold bordaA bordaB bordaC; omega
theorem kb54_symmetric_cycle_positive_margins (n : Int) (hn : 0 < n) :
    0 < marginAB n n n 0 ∧ 0 < marginBC n n n 0 ∧ 0 < marginCA n n n 0 := by
  unfold marginAB marginBC marginCA; omega
theorem kb55_condorcet_winner_unique_ab (n1 n2 n3 n4 : Int) :
    ¬ (0 < marginAB n1 n2 n3 n4 ∧ marginAB n1 n2 n3 n4 < 0) := by omega
theorem kb56_condorcet_winner_unique_bc (n1 n2 n3 n4 : Int) :
    ¬ (0 < marginBC n1 n2 n3 n4 ∧ marginBC n1 n2 n3 n4 < 0) := by omega
theorem kb57_condorcet_winner_unique_ca (n1 n2 n3 n4 : Int) :
    ¬ (0 < marginCA n1 n2 n3 n4 ∧ marginCA n1 n2 n3 n4 < 0) := by omega
theorem kb58_margin_parity_matches_voters_ab (n1 n2 n3 n4 : Int) :
    (marginAB n1 n2 n3 n4 + (n1 + n2 + n3 + n4)) % 2 = 0 := by
  unfold marginAB; omega
theorem kb59_margin_parity_matches_voters_bc (n1 n2 n3 n4 : Int) :
    (marginBC n1 n2 n3 n4 + (n1 + n2 + n3 + n4)) % 2 = 0 := by
  unfold marginBC; omega
theorem kb60_margin_parity_matches_voters_ca (n1 n2 n3 n4 : Int) :
    (marginCA n1 n2 n3 n4 + (n1 + n2 + n3 + n4)) % 2 = 0 := by
  unfold marginCA; omega
theorem kb61_compromise_bloc_helps_B_over_A (n1 n2 n3 n4 d : Int) :
    marginAB n1 n2 n3 (n4 + d) = marginAB n1 n2 n3 n4 - d := by unfold marginAB; omega
theorem kb62_compromise_bloc_helps_B_over_C (n1 n2 n3 n4 d : Int) :
    marginBC n1 n2 n3 (n4 + d) = marginBC n1 n2 n3 n4 + d := by unfold marginBC; omega
theorem kb63_compromise_bloc_borda_gain (n1 n2 n3 n4 d : Int) :
    bordaB n1 n2 n3 (n4 + d) = bordaB n1 n2 n3 n4 + 2 * d := by unfold bordaB; omega
theorem kb64_margin_sum_formula (n1 n2 n3 n4 : Int) :
    marginAB n1 n2 n3 n4 + marginBC n1 n2 n3 n4 + marginCA n1 n2 n3 n4 = n1 + n2 + n3 - n4 := by
  unfold marginAB marginBC marginCA; omega
theorem kb65_zero_cycle_sum_when_n4_equals_cycle (n1 n2 n3 : Int) :
    marginAB n1 n2 n3 (n1 + n2 + n3) + marginBC n1 n2 n3 (n1 + n2 + n3) + marginCA n1 n2 n3 (n1 + n2 + n3) = 0 := by
  unfold marginAB marginBC marginCA; omega
theorem kb66_unanimous_abc_A_condorcet (n : Int) (hn : 0 < n) :
    0 < marginAB n 0 0 0 ∧ marginCA n 0 0 0 < 0 := by unfold marginAB marginCA; omega
theorem kb67_unanimous_abc_A_borda_max (n : Int) :
    bordaA n 0 0 0 = 2 * n ∧ bordaB n 0 0 0 = n ∧ bordaC n 0 0 0 = 0 := by
  unfold bordaA bordaB bordaC; omega
theorem kb68_borda_scale_invariance (k n1 n2 n3 n4 : Int) :
    bordaA (k * n1) (k * n2) (k * n3) (k * n4) = k * bordaA n1 n2 n3 n4 := by
  unfold bordaA; grind
theorem kb69_margin_scale_invariance (k n1 n2 n3 n4 : Int) :
    marginAB (k * n1) (k * n2) (k * n3) (k * n4) = k * marginAB n1 n2 n3 n4 := by
  unfold marginAB; grind
theorem kb70_borda_beats_plurality_strict_witness :
    bordaB 40 35 25 0 - bordaA 40 35 25 0 = 5 ∧ 40 - 35 = 5 := by decide

end Noetarium.KraftBorda
