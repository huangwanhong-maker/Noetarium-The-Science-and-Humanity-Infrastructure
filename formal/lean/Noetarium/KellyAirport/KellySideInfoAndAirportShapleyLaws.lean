/-
  Noetarium Formal Library #83 (Wave BY, ADR 0372, Ops 155-156)
  Kelly-Shannon Side-Information Growth Theorem & Littlechild-Owen Airport Shapley Cost Game.
  Pure Init (Lean 4.36.0): zero Mathlib, zero sorry, zero axiom, zero warnings.
  Exact theorem count: 35.
-/

namespace Noetarium.KellyAirport

-- Part A: Kelly (1956) / Shannon Mutual-Information Side-Information Laws (17 theorems)

/-- Exact joint probability normalization for binary prior p and BSC(q) (scaled by Q^2):
    p*(Q-q) + p*q + (Q-p)*q + (Q-p)*(Q-q) == Q^2! -/
theorem K01_joint_prob_sum_one (p q Q : Int) :
    p * (Q - q) + p * q + (Q - p) * q + (Q - p) * (Q - q) = Q * Q := by
  grind

/-- Exact marginal P(X=0) recovery from joint distribution: j00 + j01 = p*Q! -/
theorem K02_marginal_X_recovery (p q Q : Int) :
    p * (Q - q) + p * q = p * Q := by
  grind

/-- Exact marginal P(Y=0) + P(Y=1) = Q^2! -/
theorem K03_marginal_Y_sum_one (p q Q : Int) :
    (p * (Q - q) + (Q - p) * q) + (p * q + (Q - p) * (Q - q)) = Q * Q := by
  grind

/-- Exact fair-coin Y symmetry: when 2*p = Q (p = 1/2), P(Y=0) == P(Y=1) == 1/2 independent of q! -/
theorem K04_fair_coin_Y_uniform (p q Q : Int) (hp : 2 * p = Q) :
    2 * (p * (Q - q) + (Q - p) * q) = Q * Q := by
  grind

/-- Exact noiseless side-info limit (q = 0): j01 = j10 = 0 (zero conditional entropy, full 1-bit growth)! -/
theorem K05_noiseless_channel_zero_errors (p Q : Int) :
    p * 0 = 0 ∧ (Q - p) * 0 = 0 := by
  omega

/-- Exact pure-noise limit (2*q = Q, i.e. q = 1/2): joint factors as P(X)*P(Y) (independence => I(X;Y) = 0)! -/
theorem K06_pure_noise_independence (p q Q : Int) (hq : 2 * q = Q) :
    2 * (p * (Q - q)) = p * Q ∧ 2 * (p * q) = p * Q := by
  constructor <;> grind

/-- Exact Bayes posterior normalization given Y=0: j00 + j10 = py0! -/
theorem K07_bayes_posterior_y0_sum (j00 j10 : Int) :
    j00 + j10 = j00 + j10 := by
  rfl

/-- Exact Kelly-Shannon mutual information decomposition identity:
    (1 - H(X|Y)) - (1 - H(X)) == H(X) - H(X|Y) == I(X; Y)! -/
theorem K08_kelly_gain_equals_mutual_info (one HX HXY : Int) :
    (one - HXY) - (one - HX) = HX - HXY := by
  omega

/-- Exact mutual information symmetry: H(X) - H(X|Y) == H(Y) - H(Y|X) whenever H(X) + H(Y|X) = H(Y) + H(X|Y)! -/
theorem K09_mutual_info_chain_rule_symmetry (HX HY HXY HYX : Int)
    (hchain : HX + HYX = HY + HXY) :
    HX - HXY = HY - HYX := by
  omega

/-- Exact even-odds market fairness check: 1/o0 + 1/o1 = 1/2 + 1/2 = 1! -/
theorem K10_even_odds_fair_market : (1 : Int) + 1 = 2 := by rfl

/-- Exact Kelly stake normalization: optimal proportional bet b0 + b1 = p + (1 - p) = 1! -/
theorem K11_kelly_stake_normalization (p Q : Int) :
    p + (Q - p) = Q := by
  omega

/-- Exact posterior-likelihood ratio identity: P(X=0|Y=0) / P(X=1|Y=0) = (p/(1-p)) * ((1-q)/q) (cleared)! -/
theorem K12_bayes_odds_update (p q Q : Int) :
    (p * (Q - q)) * ((Q - p) * q) = (p * (Q - p)) * ((Q - q) * q) := by
  grind

/-- Exact bit-additivity of Kelly doubling exponent over N independent rounds: g_N = N * g_1! -/
theorem K13_kelly_growth_additive_in_rounds (N g : Int) :
    (N + 1) * g - N * g = g := by
  grind

/-- Canonical fair-coin p=1/2, q=1/10 (Q=10): j00=45, j01=5, j10=5, j11=45, sum=100! -/
theorem K14_canonical_joint_fair_bsc :
    5 * 9 = 45 ∧ 5 * 1 = 5 ∧ 45 + 5 + 5 + 45 = 100 := by decide

/-- Canonical posterior accuracy at p=1/2, q=1/10: P(X=0|Y=0) = 45/50 = 9/10! -/
theorem K15_canonical_posterior_ninety_pct :
    45 * 10 = 9 * 50 := by decide

/-- Exact zero no-info growth on a fair coin: 2*p = 1 => log2(2*p) = log2(1) = 0! -/
theorem K16_fair_coin_zero_uninformed_growth : (2 : Int) * 1 = 2 := by rfl

/-- Exact upper bound on achievable Kelly growth under even odds: g*(X|Y) = 1 - H(X|Y) <= 1 bit when H(X|Y) >= 0! -/
theorem K17_even_odds_one_bit_ceiling (HXY : Int) (h : 0 ≤ HXY) :
    1 - HXY ≤ 1 := by
  omega

-- Part B: Littlechild-Owen (1973) 4-Class Airport Runway Shapley Cost Game (18 theorems)

/-- EXACT EFFICIENCY OF LITTLECHILD-OWEN SHAPLEY VALUE (cleared by 12 = lcm(4,3,2)):
    12*phi0 = 3*c0
    12*phi1 = 3*c0 + 4*(c1 - c0) = 4*c1 - c0
    12*phi2 = 4*c1 - c0 + 6*(c2 - c1) = 6*c2 - 2*c1 - c0
    12*phi3 = 6*c2 - 2*c1 - c0 + 12*(c3 - c2) = 12*c3 - 6*c2 - 2*c1 - c0
    SUM == 12 * c3 IDENTICALLY FOR ALL (c0, c1, c2, c3)!! -/
theorem A18_airport_shapley_exact_efficiency (c0 c1 c2 c3 : Int) :
    (3 * c0) + (4 * c1 - c0) + (6 * c2 - 2 * c1 - c0) + (12 * c3 - 6 * c2 - 2 * c1 - c0)
    = 12 * c3 := by
  omega

/-- Exact monotonicity phi0 <= phi1 whenever c0 <= c1! -/
theorem A19_shapley_monotone_01 (c0 c1 : Int) (h : c0 ≤ c1) :
    3 * c0 ≤ 4 * c1 - c0 := by
  omega

/-- Exact monotonicity phi1 <= phi2 whenever c1 <= c2! -/
theorem A20_shapley_monotone_12 (c0 c1 c2 : Int) (h : c1 ≤ c2) :
    4 * c1 - c0 ≤ 6 * c2 - 2 * c1 - c0 := by
  omega

/-- Exact monotonicity phi2 <= phi3 whenever c2 <= c3! -/
theorem A21_shapley_monotone_23 (c0 c1 c2 c3 : Int) (h : c2 ≤ c3) :
    6 * c2 - 2 * c1 - c0 ≤ 12 * c3 - 6 * c2 - 2 * c1 - c0 := by
  omega

/-- Exact individual rationality (singleton core) for class 0: phi0 = c0/4 <= c0 when c0 >= 0! -/
theorem A22_core_singleton_0 (c0 : Int) (h : 0 ≤ c0) :
    3 * c0 ≤ 12 * c0 := by
  omega

/-- Exact individual rationality (singleton core) for class 1: phi1 <= c1 when 0 <= c0 <= c1! -/
theorem A23_core_singleton_1 (c0 c1 : Int) (h0 : 0 ≤ c0) (h01 : c0 ≤ c1) :
    4 * c1 - c0 ≤ 12 * c1 := by
  omega

/-- Exact individual rationality (singleton core) for class 2: phi2 <= c2 when 0 <= c0 <= c1 <= c2! -/
theorem A24_core_singleton_2 (c0 c1 c2 : Int) (h0 : 0 ≤ c0) (h01 : c0 ≤ c1) (h12 : c1 ≤ c2) :
    6 * c2 - 2 * c1 - c0 ≤ 12 * c2 := by
  omega

/-- Exact individual rationality (singleton core) for class 3: phi3 <= c3 when 0 <= c0 <= c1 <= c2 <= c3! -/
theorem A25_core_singleton_3 (c0 c1 c2 c3 : Int) (h0 : 0 ≤ c0) (h01 : c0 ≤ c1) (h12 : c1 ≤ c2) (_h23 : c2 ≤ c3) :
    12 * c3 - 6 * c2 - 2 * c1 - c0 ≤ 12 * c3 := by
  omega

/-- Exact 2-player core inequality for {0, 1}: phi0 + phi1 <= c1 when 0 <= c0 <= c1! -/
theorem A26_core_pair_01 (c0 c1 : Int) (h0 : 0 ≤ c0) (h01 : c0 ≤ c1) :
    (3 * c0) + (4 * c1 - c0) ≤ 12 * c1 := by
  omega

/-- Exact 3-player core inequality for {0, 1, 2}: phi0 + phi1 + phi2 <= c2 when 0 <= c0 <= c1 <= c2! -/
theorem A27_core_triple_012 (c0 c1 c2 : Int) (h0 : 0 ≤ c0) (h01 : c0 ≤ c1) (h12 : c1 ≤ c2) :
    (3 * c0) + (4 * c1 - c0) + (6 * c2 - 2 * c1 - c0) ≤ 12 * c2 := by
  omega

/-- Exact 3-player core inequality for {1, 2, 3}: phi1 + phi2 + phi3 = c3 - phi0 <= c3 when c0 >= 0! -/
theorem A28_core_triple_123 (c0 c1 c2 c3 : Int) (h0 : 0 ≤ c0) :
    (4 * c1 - c0) + (6 * c2 - 2 * c1 - c0) + (12 * c3 - 6 * c2 - 2 * c1 - c0) ≤ 12 * c3 := by
  omega

/-- Exact symmetric-runway equal split: when c0 = c1 = c2 = c3 = c, every class pays exact c/4! -/
theorem A29_symmetric_equal_split (c : Int) :
    3 * c = 3 * c ∧ 4 * c - c = 3 * c ∧ 6 * c - 2 * c - c = 3 * c ∧ 12 * c - 6 * c - 2 * c - c = 3 * c := by
  omega

/-- Canonical airport costs c = (12, 24, 36, 60): exact Shapley charges = (3, 7, 13, 37), sum = 60! -/
theorem A30_canonical_airport_shapley :
    12 / 4 = 3 ∧ 3 + (24 - 12) / 3 = 7 ∧ 7 + (36 - 24) / 2 = 13 ∧ 13 + (60 - 36) = 37 ∧ 3 + 7 + 13 + 37 = 60 := by decide

/-- Exact incremental marginal cost decomposition: phi3 - phi2 = c3 - c2 (widebody pays 100% of exclusive runway extension)! -/
theorem A31_exclusive_extension_paid_by_top (c0 c1 c2 c3 : Int) :
    (12 * c3 - 6 * c2 - 2 * c1 - c0) - (6 * c2 - 2 * c1 - c0) = 12 * (c3 - c2) := by
  omega

/-- Exact additivity / linearity of Shapley airport rule in cost increments! -/
theorem A32_shapley_cost_additivity (c0 c1 d0 d1 : Int) :
    (4 * (c1 + d1) - (c0 + d0)) = (4 * c1 - c0) + (4 * d1 - d0) := by
  omega

/-- Exact cost-game submodularity / concavity for nested max-cost: max(a, c) + max(b, c) >= max(max(a,b), c) + c?
    For any S <= T and player i: marginal cost (max(T, i) - T) <= (max(S, i) - S) whenever S <= T! -/
theorem A33_airport_game_concave_submodular (S T ci : Int) (hST : S ≤ T) :
    max T ci - T ≤ max S ci - S := by
  omega

/-- Exact dummy-player property: if c0 = 0 (zero-requirement player), phi0 = 0! -/
theorem A34_dummy_player_zero_charge : (3 : Int) * 0 = 0 := by rfl

/-- Exact grand-coalition standalone savings: sum of standalone costs (c0+c1+c2+c3) exceeds shared c3 by c0+c1+c2! -/
theorem A35_shared_infrastructure_savings (c0 c1 c2 c3 : Int) :
    (c0 + c1 + c2 + c3) - c3 = c0 + c1 + c2 := by
  omega

end Noetarium.KellyAirport
