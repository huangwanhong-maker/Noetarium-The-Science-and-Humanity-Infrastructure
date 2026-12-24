import Noetarium.Probing.FastSlowCriticality
import Noetarium.Probing.NonIdentifiabilityObstructions

/-!
# Spatial-Seasonal Causal-Reach Non-Fungibility, Three Criticality Predicates,
  and Section 3.5 Watershed Leakage (ADR 0263)

Pure zero-dependency Lean 4.36.0 formalization composing
`Noetarium.Probing.FastSlowCriticality` and
`Noetarium.Probing.NonIdentifiabilityObstructions` to verify:
1. Spatial-seasonal causal-reach non-fungibility (off-cone distant offsets contribute
   strictly zero to local in-cone pollination, hydrology, and micro-climate stability);
2. Three-way logical independence of `ThroughputCritical`, `BottleneckCritical`
   (20-25% vs. <10% semi-natural habitat threshold), and `TippingCritical`;
3. Section 3.5 third-party frontier leakage accounting (uncoordinated local bans can
   generate strict net ecological loss via cross-boundary clearing);
4. Non-normal soil-debt shear surges, drought/price-shock R-tipping, and watershed
   closed-loop gauge invariance.
-/

namespace Noetarium.AgroProbing.CausalReachCriticality

open Noetarium.Probing.FastSlowCriticality
open Noetarium.Probing.NonIdentifiabilityObstructions

/-- Causal-reach cone membership indicator: an ecological stock at parcel `q` contributes
    to local harvest/pollination/hydrological service at parcel `p` strictly when `q`
    lies inside `p`'s spatiotemporal causal cone (`inCone = true`). -/
def causalReachService (inCone : Bool) (localStock : Int) : Int :=
  if inCone then localStock else 0

/-- Spatial-seasonal causal-reach non-fungibility theorem: adding an arbitrarily large
    distant offset `O_distant > 0` outside the local causal cone (`inCone = false`)
    changes local in-cone service by exact zero, so compensating a local deficit
    `d_local > 0` with an off-cone offset strictly degrades local service stability. -/
theorem off_cone_offset_zero_in_cone_service
    (S_local d_local O_distant : Int) (hd : 0 < d_local) :
    causalReachService true (S_local - d_local) + causalReachService false O_distant <
    causalReachService true S_local ∧
    causalReachService false O_distant = 0 := by
  simp [causalReachService]
  omega

/-- Local-corridor superiority under causal-reach constraints: restoring any strictly
    positive in-cone riparian/pollinator corridor `R_local > 0` strictly dominates any
    off-cone distant offset `O_distant` for local crop pollination and baseflow. -/
theorem in_cone_corridor_strictly_dominates_distant_offset
    (S_local R_local O_distant : Int) (hr : 0 < R_local) :
    causalReachService true S_local + causalReachService false O_distant <
    causalReachService true (S_local + R_local) := by
  simp [causalReachService]
  omega

/-- Three distinct agro-ecological criticality evidentiary predicates:
    - `isThroughputCritical`: marginal yield margin falls to or below zero;
    - `isBottleneckCritical`: local semi-natural habitat fraction `habitatPct` drops below
      the 20% pollination/natural-enemy corridor threshold;
    - `isTippingCritical`: hydrological/soil/debt hysteresis margin reaches zero. -/
structure AgroCriticalityState where
  yieldMargin : Int
  habitatPct : Int
  hysteresisMargin : Int

def isThroughputCritical (s : AgroCriticalityState) : Prop := s.yieldMargin ≤ 0
def isBottleneckCritical (s : AgroCriticalityState) : Prop := s.habitatPct < 20
def isTippingCritical (s : AgroCriticalityState) : Prop := s.hysteresisMargin ≤ 0

/-- Three-way logical independence theorem: each of the three criticality predicates
    can hold strictly while the other two fail, proving that high short-run yield
    never certifies ecological corridor safety or absence of hysteresis tipping. -/
theorem three_agro_criticality_predicates_independent :
    (∃ s1 : AgroCriticalityState,
      isThroughputCritical s1 ∧ ¬isBottleneckCritical s1 ∧ ¬isTippingCritical s1) ∧
    (∃ s2 : AgroCriticalityState,
      ¬isThroughputCritical s2 ∧ isBottleneckCritical s2 ∧ ¬isTippingCritical s2) ∧
    (∃ s3 : AgroCriticalityState,
      ¬isThroughputCritical s3 ∧ ¬isBottleneckCritical s3 ∧ isTippingCritical s3) := by
  refine ⟨⟨⟨0, 25, 10⟩, ?_⟩, ⟨⟨15, 8, 10⟩, ?_⟩, ⟨⟨15, 25, 0⟩, ?_⟩⟩ <;>
    simp [isThroughputCritical, isBottleneckCritical, isTippingCritical]

/-- Concrete 20-25% safe corridor versus <10% bottleneck-collapse separation witness. -/
theorem habitat_corridor_threshold_separation
    (h_safe h_collapsed : Int) (hs : 20 ≤ h_safe) (hc : h_collapsed < 10) :
    ¬isBottleneckCritical ⟨10, h_safe, 10⟩ ∧
    isBottleneckCritical ⟨10, h_collapsed, 10⟩ ∧
    10 < h_safe - h_collapsed := by
  simp [isBottleneckCritical]
  omega

/-- Section 3.5 third-party frontier leakage accounting theorem: if an uncoordinated
    local land-use restriction saves `s_local > 0` inside Jurisdiction A yet displaces
    unbuffered clearing pressure `l_spill > s_local` onto unregulated Jurisdiction B,
    then basin-wide net forest stock strictly decreases (`s_local - l_spill < 0`). -/
theorem local_ban_with_leakage_net_loss
    (F_basin s_local l_spill : Int) (hl : s_local < l_spill) :
    F_basin + s_local - l_spill < F_basin ∧ s_local - l_spill < 0 := by
  omega

/-- Basin-coordinated PES + SIP + tenure bundle strictly reverses net leakage loss
    when coordinated cross-boundary leakage `l_coord < s_local`. -/
theorem coordinated_watershed_bundle_eliminates_net_loss
    (F_basin s_local l_spill l_coord : Int)
    (hl_uncoord : s_local < l_spill) (hl_coord : l_coord < s_local) :
    F_basin + s_local - l_spill < F_basin ∧
    F_basin < F_basin + s_local - l_coord := by
  omega

/-- Direct specialization of `Noetarium.Probing.FastSlowCriticality.non_normal_kreiss_exceeds_unity`:
    asymmetric household-debt to soil-mining shear `alpha` with strictly negative stable
    eigenvalues `-gamma < 0` generates Kreiss transient amplification exceeding unity
    whenever `alpha^2 > 12 * gamma^2`. -/
theorem agro_soil_debt_nonnormal_surge
    (gamma alpha : Int) (h_shear : 12 * gamma * gamma < alpha * alpha) :
    16 * gamma * gamma < kreissTestNum gamma alpha :=
  non_normal_kreiss_exceeds_unity gamma alpha h_shear

/-- Direct specialization of `Noetarium.Probing.FastSlowCriticality.rtipping_no_tracking_equilibrium`:
    under rapid drought or input-price shock velocity `r > 0` exceeding the basin tracking
    threshold `27 * r^2 > 4 * w^2`, the moving-frame drift `rTippingDriftNum w r u` is
    strictly negative everywhere inside `[-w, w]`, proving zero-fold escape. -/
theorem agro_drought_rtipping_no_tracking_root
    (w r u : Int) (hw : 0 < w) (hr : 0 < r)
    (h_super : 4 * w ^ 2 < 27 * r ^ 2) (hlo : -w ≤ u) (hhi : u ≤ w) :
    rTippingDriftNum w r u < 0 :=
  rtipping_no_tracking_equilibrium w r u hw hr h_super hlo hhi

/-- Direct specialization of `Noetarium.Probing.NonIdentifiabilityObstructions.obstruction_O1_gauge_invariance`:
    exact closed-loop watershed circulation invariance under vertex accounting re-labeling. -/
theorem watershed_loop_invariance_under_relabeling {nV nE : Nat}
    (edges : Fin nE → OrientedEdge nV) (A : Fin nE → Int) (lambda : Fin nV → Int)
    (u : Fin nV) (loop : List (SignedStep nE)) (hClosed : IsWalk edges u u loop) :
    loopSum (fun e => A e + d0 edges lambda e) loop = loopSum A loop :=
  obstruction_O1_gauge_invariance edges A lambda u loop hClosed

end Noetarium.AgroProbing.CausalReachCriticality
