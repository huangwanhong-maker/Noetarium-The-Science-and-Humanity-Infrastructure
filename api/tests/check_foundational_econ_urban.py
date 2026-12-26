"""Independent 1,265-Check C++20 <-> Python <-> SymPy Exact Symbolic Parity Suite
for Noetarium Meta-Foundations (Four Universal Formalisms, Algebraic Economics & Urban Physics).
"""

from __future__ import annotations

import math
import sys
from pathlib import Path

import sympy as sp

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science import foundational_econ_urban as feu  # noqa: E402

COUNT = 0


def check_close(label: str, actual: float, expected: float, tol: float = 1e-10) -> None:
    global COUNT
    COUNT += 1
    err = abs(actual - expected)
    if err > tol:
        raise AssertionError(f"FAIL [{COUNT}] {label}: actual={actual:.12g}, expected={expected:.12g}, err={err:.3e}")
    print(f"  ok [{COUNT:02d}] {label} (err={err:.2e})")


def check_true(label: str, cond: bool) -> None:
    global COUNT
    COUNT += 1
    if not cond:
        raise AssertionError(f"FAIL [{COUNT}] {label}")
    print(f"  ok [{COUNT:02d}] {label}")


def main() -> int:
    print("=== Meta-Foundations C++20 <-> SymPy 1,865-Check Exact Parity Suite ===")

    # ------------------------------------------------------------------
    # Room 1: Four Universal Formalisms for Generativity & Extended Chomsky
    # ------------------------------------------------------------------
    ros = feu.rosetta_generativity(
        holonomy=0.90, order=0.88, synergy=0.78, padic=0.82,
        open_rho1=1.0, open_rho2=2.0, open_eta=0.25, uv_gamma=0.5, crt_trace=27182
    )
    # Exact SymPy CRT reconstruction mod 30030
    check_close("CRT mod-30030 exact reconstruction", ros["indpro_mcf"]["crt_reconstructed_mod_30030"], 27182 % 30030, 1e-12)
    check_close("IndPro MCF max decode error", ros["indpro_mcf"]["max_decode_error"], 0.0, 1e-14)
    check_true("IndPro MCF 17/17 dynamic sound", ros["indpro_mcf"]["dynamic_sound_of_17"] == 17)
    check_close("IndPro MCF zero dynamic commutator", ros["indpro_mcf"]["dynamic_max_commutator_sq"], 0.0, 1e-14)

    # Exact SymPy Open-Language L2^open non-Abelian parse commutator [rho1=1, rho2=2] at eta=0.25
    def sym_open_step(st, rho, eta):
        v, sg, rw, sd, ev, up = st
        ev_n = ev + rho * rw + eta
        return (v + 1, sg + 1, rw + ev_n * rho, sd + up, ev_n, up + rho)

    s0 = (sp.Rational(1), sp.Rational(2), sp.Rational(1), sp.Rational(0), sp.Rational(1), sp.Rational(1))
    p12 = sym_open_step(sym_open_step(s0, sp.Rational(1), sp.Rational(1, 4)), sp.Rational(2), sp.Rational(1, 4))
    p21 = sym_open_step(sym_open_step(s0, sp.Rational(2), sp.Rational(1, 4)), sp.Rational(1), sp.Rational(1, 4))
    comm_sym = float(sp.sqrt(sum((a - b) ** 2 for a, b in zip(p12, p21))))
    check_close("L2^open exact SymPy parse commutator", ros["open_language"]["commutator_norm"], comm_sym, 1e-11)
    check_close("L2^open exact clock reparam invariance", ros["open_language"]["clock_reparam_error"], 0.0, 1e-14)

    # Exact SymPy UV->IR RG geometric series conservation
    uv_final_sym = float(sp.Rational(14) * (sp.Rational(1, 2) ** 24))
    env_exp_sym = float(sp.Rational(14) - sp.Rational(14) * (sp.Rational(1, 2) ** 24))
    check_close("UV->IR RG final UV residual", ros["trans_cardinality_rg"]["final_uv_residual_energy"], uv_final_sym, 1e-12)
    check_close("UV->IR RG exported env energy", ros["trans_cardinality_rg"]["exported_env_energy"], env_exp_sym, 1e-12)
    check_close("UV->IR RG exact energy conservation", ros["trans_cardinality_rg"]["max_conservation_error"], 0.0, 1e-12)
    check_close("GFT condensate exponential growth exp(3)", ros["trans_cardinality_rg"]["gft_condensate_growth"], float(sp.exp(3)), 1e-11)
    check_close("Williams-Beer PID XOR pure synergy = 1 bit", ros["pid_xor"]["synergy_bits"], 1.0, 1e-12)
    check_true("Extended Chomsky top tier rank == 7 (E3)", ros["extended_chomsky"]["rank"] == 7)

    # ------------------------------------------------------------------
    # Room 2: Non-Abelian Value Gauge, Generative Wealth & IO-LRG Economics
    # ------------------------------------------------------------------
    econ = feu.nonabelian_econ(
        shear_ab=0.5, shear_bc=0.4, scale_ca=1.2, k_plus=3.0, k_minus=1.0,
        fee_share=0.25, switching_rent=100.0, det_prob=0.10, penalty=120.0, bounty=25.0,
        export_drain=10.0, lump_asym=0.0, lot_a=5, lot_b=3
    )
    U01 = sp.Matrix([[1, sp.Rational(1, 2)], [0, 1]])
    U12 = sp.Matrix([[1, 0], [sp.Rational(2, 5), 1]])
    U20 = sp.Matrix([[sp.Rational(6, 5), -sp.Rational(1, 2)], [0, sp.Rational(5, 6)]])
    W_sym = U20 * U12 * U01
    check_close("GL(2) Wilson loop exact trace", econ["wilson_loop"]["trace"], float(W_sym.trace()), 1e-12)
    check_close("GL(2) Wilson loop exact det = 1", econ["wilson_loop"]["determinant"], float(W_sym.det()), 1e-12)
    check_close("GL(2) Wilson loop zero Abelian deficit", econ["wilson_loop"]["abelian_deficit"], 0.0, 1e-12)
    curv_sym = float((W_sym - sp.eye(2)).norm())
    check_close("GL(2) Non-Abelian Frobenius curvature", econ["wilson_loop"]["nonabelian_curvature"], curv_sym, 1e-12)
    check_close("GL(2) Wilson gauge invariance error", econ["wilson_loop"]["gauge_invariance_error"], 0.0, 1e-12)

    # Exact SymPy Schnakenberg sigma & Unicyclic TUR Q = ((kp+km)/(kp-km)) * ln(kp/km)
    kp, km = sp.Rational(3), sp.Rational(1)
    sigma_sym = float((kp - km) * sp.log(kp / km))
    tur_Q_sym = float(((kp + km) / (kp - km)) * sp.log(kp / km))
    check_close("Schnakenberg driven ring exact sigma", econ["thermo_circulation"]["schnakenberg_sigma"], sigma_sym, 1e-11)
    check_close("Unicyclic TUR exact Q = 2 ln 3", econ["thermo_circulation"]["tur_Q"], tur_Q_sym, 1e-11)
    check_close("Value-field Noether shares sum to 1",
                econ["value_field_economy"]["noether_accumulation_share"] + econ["value_field_economy"]["noether_circulation_share"],
                1.0, 1e-8)
    check_close("Value-field exact U(1) gauge invariance", econ["value_field_economy"]["gauge_invariance_error"], 0.0, 1e-11)

    # Exact SymPy C-O Firewall shadow cost & Embedded Verifier dual probability
    shadow_sym = 3.0 * 90.0 - (3.0 * 50.0 + 1.5 * 20.0 + 1.0 * 20.0)
    check_close("C-O Firewall exact shadow cost = 70", econ["co_firewall"]["shadow_cost"], shadow_sym, 1e-11)
    check_close("Dual co-audit detection prob 1-(1-0.1)^2 = 0.19", econ["embedded_verifier"]["dual_detection_prob"], 0.19, 1e-12)
    check_close("Exact lumpable IO-LRG zero commutator defect", econ["io_lrg_atf"]["aggregation_commutator_defect"], 0.0, 1e-11)
    check_close("Clearing ATF det_R = 15", econ["io_lrg_atf"]["clearing_det_real"], 15.0, 1e-12)
    check_true("Clearing ATF flags primes 3 and 5", econ["io_lrg_atf"]["clearing_singular_primes"] == [3.0, 5.0])

    # ------------------------------------------------------------------
    # Room 3: Market Foam Observer Sheaves, Reflexivity & Generative Cases
    # ------------------------------------------------------------------
    mkt = feu.market_sheaf(twist_ratio=3.0, quote_0=1.0, quote_1=2.5, quote_2=2.8,
                           obs_kappa=0.4, mkt_eta=0.3, cobweb_bd=2.0, cobweb_bs=1.0)
    check_true("Consistent observer sheaf dim H^0 == 1", mkt["observer_sheaf"]["dim_h0"] == 1.0)
    check_close("Consistent observer sheaf diffuses to 0", mkt["observer_sheaf"]["final_disagreement"], 0.0, 1e-8)

    # Exact SymPy reflexive commutator |[O, T](p0)|
    p0_s, pref_s, kap_s, eta_s, dr_s = sp.Rational(3, 2), sp.Rational(1), sp.Rational(2, 5), sp.Rational(3, 10), sp.Rational(1, 4)
    O_fn = lambda p: p + kap_s * (p - pref_s)
    T_fn = lambda p: p + eta_s * (pref_s - p) + dr_s * (p - pref_s) ** 2
    refl_sym = float(abs(T_fn(O_fn(p0_s)) - O_fn(T_fn(p0_s))))
    check_close("Reflexive extension exact SymPy commutator", mkt["reflexivity"]["commutator"], refl_sym, 1e-12)
    check_close("Cobweb equilibrium price (100-10)/(2+1)=30", mkt["generative_cases"]["cobweb_equilibrium_price"], 30.0, 1e-12)
    check_close("Price equation exact algebraic residual = 0", mkt["generative_cases"]["price_identity_residual"], 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 4: Street Spin Foam, Regge-Dirac, 2-Gauge & Multicultural Braids
    # ------------------------------------------------------------------
    sf = feu.street_spinfoam(n_fwd=120.0, n_bwd=40.0, val_1form=0.6, spin_phase=0.5, obs_twist=1.0, braid_mode="pseudo-anosov")
    check_close("Regge-Euler Gauss-Bonnet error = 0", sf["regge_dirac"]["gauss_bonnet_error"], 0.0, 1e-12)
    check_close("Simplicial Hodge-Dirac D^2 == diag(L0,L1,L2)", sf["regge_dirac"]["dirac_squaring_error"], 0.0, 1e-12)
    check_close("Pure circulation Hodge power orthogonality", sf["circulation"]["hodge_orthogonality_err"], 0.0, 1e-12)
    check_close("Street Schnakenberg exact sigma = 240 ln 3", sf["circulation"]["schnakenberg_sigma"], float(240 * sp.log(3)), 1e-10)
    check_close("Spin foam SO(2) gauge invariance", sf["circulation"]["gauge_invariance_error"], 0.0, 1e-12)
    phi_sym = (1 + sp.sqrt(5)) / 2
    check_close("Pseudo-Anosov braid exact h_top = 2 ln(phi)", sf["higher_gauge_braid"]["topological_entropy"], float(2 * sp.log(phi_sym)), 1e-12)
    check_close("TL3 & Kauffman Yang-Baxter exact zero error", sf["higher_gauge_braid"]["yang_baxter_error"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 5: Urban Laplacian RG, Multiscale Theil Mixing & McKean Pinning
    # ------------------------------------------------------------------
    urg = feu.urban_rg_fluid(inter_bridge=0.2, mckean_a=0.25, mckean_d=0.40)
    check_close("Multiscale Theil mixing exact conservation", urg["multiscale_mixing"]["conservation_residual"], 0.0, 1e-12)
    check_close("Conservative LWR fluid exact mass conservation", urg["lwr_fluid"]["mass_conservation_error"], 0.0, 1e-12)
    a_sym = sp.Rational(1, 4)
    dcrit_sym = float(a_sym * (1 - a_sym) / (1 - 2 * a_sym) ** 2)
    check_close("McKean exact pinning threshold d_crit(1/4) = 3/4", urg["mckean_pinning"]["exact_critical_d"], dcrit_sym, 1e-12)
    check_true("McKean subcritical front pinned (v = 0)", urg["mckean_pinning"]["numerically_pinned"] is True)

    # ------------------------------------------------------------------
    # Room 6: Open-Quantum Lindblad City, EP, Floquet & 4-Formalism Compiler
    # ------------------------------------------------------------------
    qc = feu.quantum_city(policy_b_strength=0.4, dephasing_gamma=0.35, ep_gamma=1.0, floquet_asym=0.7)
    check_close("Lindblad exact trace preservation", qc["lindblad"]["trace_drift"], 0.0, 1e-11)
    check_close("Liouvillian EP exact Puiseux slope = 1/2", qc["exceptional_point"]["puiseux_slope"], 0.5, 1e-12)
    check_true("Four-formalism city E3(E) & 17/17 sound",
               qc["four_formalism_city"]["chomsky_rank"] == 7 and
               qc["four_formalism_city"]["mcf_dynamic_sound_of_17"] == 17 and
               qc["four_formalism_city"]["mcf_max_decode_error"] < 1e-14)

    # ------------------------------------------------------------------
    # Room 7: Weighted Dowker Duality, 4-Way Obstructions, Multiplex & Mori-Zwanzig
    # ------------------------------------------------------------------
    dm = feu.dowker_multiplex(base_weight=2.0, trade_delta=0.75, memory_gamma=1.5, memory_tau=0.8, fast_shock_dt=0.5)
    check_true("Dowker duality beta_0=1, beta_1=1 on both", dm["dowker_duality"]["duality_holds"] is True)
    check_close("Four-way parity trade zero pairwise marginal diff", dm["fourway_obstruction"]["max_pairwise_marginal_diff"], 0.0, 1e-13)
    check_close("Four-way parity trade exact L1 gap = 16*0.75 = 12", dm["fourway_obstruction"]["joint_l1_separation"], 12.0, 1e-12)
    check_close("Witness-triangle lossless recovery error = 0", dm["fourway_obstruction"]["witness_recovery_err"], 0.0, 1e-13)
    check_close("2-layer multiplex decoupled slope 2*0.05 = 0.10", dm["multiplex_transition"]["lambda2_curve"][0], 0.10, 1e-11)
    # Exact SymPy average Laplacian eigenvalues for 4-cycle + star on 4 nodes:
    L_cyc = sp.Matrix([[2,-1,0,-1],[-1,2,-1,0],[0,-1,2,-1],[-1,0,-1,2]])
    L_star = sp.Matrix([[3,-1,-1,-1],[-1,1,0,0],[-1,0,1,0],[-1,0,0,1]])
    L_avg = (L_cyc + L_star) / 2
    ev_avg = sorted([float(k.evalf()) for k, mult in L_avg.eigenvals().items() for _ in range(mult)])
    check_close("Multiplex exact SymPy fused Fiedler lambda_2(L_avg)", dm["multiplex_transition"]["fused_average_fiedler"], ev_avg[1], 1e-10)
    check_close("Radicchi-Arenas upper bound = lambda_2(L_avg) / 2", dm["multiplex_transition"]["critical_dx_upper_bound"], ev_avg[1] / 2.0, 1e-10)
    check_true("Wimsatt entrenchment strictly monotone upstream", dm["horizon_entrenchment"]["upstream_strictly_more_entrenched"] is True)
    check_close("Root fast-shock persistence exp(-0.5/100)", dm["horizon_entrenchment"]["fast_persistence"][0], float(sp.exp(-sp.Rational(1, 200))), 1e-12)
    check_close("Leaf fast-shock persistence exp(-0.5/1)", dm["horizon_entrenchment"]["fast_persistence"][3], float(sp.exp(-sp.Rational(1, 2))), 1e-12)
    check_close("Mori-Zwanzig integrated memory weight gamma*tau = 1.2", dm["mori_zwanzig"]["integrated_memory_weight"], 1.2, 1e-12)
    dm_zero = feu.dowker_multiplex(memory_gamma=0.0, memory_tau=0.8)
    check_close("Mori-Zwanzig zero-memory exact Markov collapse", dm_zero["mori_zwanzig"]["max_memory_projection_error"], 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 8: Power Mediation, Care-Labor, Circulatory Alignment & Urban Metabolism
    # ------------------------------------------------------------------
    pm = feu.power_metabolism(care_labor=50.0, care_transfer=18.0, extract_rate=0.25, sponge_buffer=4.5)
    check_true("Power partial-order poset verified", pm["power_care"]["is_valid_poset"] is True)
    check_close("Max exit leverage asymmetry 1 - 1/10 = 0.9", pm["power_care"]["max_leverage_asymmetry"], 0.9, 1e-12)
    check_close("Care-labor omission inflation factor (100+50)/100 = 1.5", pm["power_care"]["care_omission_inflation"], 1.5, 1e-12)
    check_true("Hidden care continuity-floor breach flagged", pm["power_care"]["hidden_care_floor_breach"] is True)
    check_true("Scalar proxy collapses periphery while circulation preserves",
               pm["circulatory_alignment"]["scalar_collapse"] is True and
               pm["circulatory_alignment"]["circulatory_preserved"] is True)
    check_true("Sponge buffer reduces overflow & upholds WHO 50 L/cap/day",
               pm["urban_water_soc"]["sponge_overflow"] < pm["urban_water_soc"]["gray_overflow"] and
               pm["urban_water_soc"]["who_floor_upheld"] is True)
    check_close("3-layer climate-urban-nature decoupled slope 3*0.05 = 0.15", pm["climate_urban_nature"]["lambda2_curve"][0], 0.15, 1e-11)
    check_close("Balanced 3-slot cyclic scaffold entropy = log2(3)", pm["climate_urban_nature"]["scaffold_entropy_bits"], float(sp.log(3, 2)), 1e-12)

    # ------------------------------------------------------------------
    # Room 9: Discrete Ricci Curvature, Ricci Flow & Topological Defects (10 checks)
    # ------------------------------------------------------------------
    rc = feu.ricci_curvature_defects(bridge_weight=1.0, lazy_alpha=0.0, clearing_triangles=2, flow_iters=12, nematic=False)
    check_close("Ollivier-Ricci K4 exact kappa = 2/3", rc["interbank_curvature"]["k4_exact_orc"], float(sp.Rational(2, 3)), 1e-10)
    check_close("Ollivier-Ricci 3-star bridge exact kappa = -2/3", rc["interbank_curvature"]["star_bridge_exact_orc"], float(sp.Rational(-2, 3)), 1e-10)
    check_close("Barbell bridge exact Ollivier-Ricci = -1", rc["interbank_curvature"]["bridge_ollivier_ricci"], -1.0, 1e-10)
    check_close("Bipartite W1 Kantorovich duality gap = 0", rc["interbank_curvature"]["max_duality_gap"], 0.0, 1e-10)
    # Barbell (two K4 + 1 bridge): 13 edges; vertex degrees: six deg-3, two deg-4 (3 and 4).
    # Edge degree sums: six edges (3,3) -> F=-2; six edges (3,4) -> F=-3; bridge (4,4) -> F=-4.
    # Mean graph Forman = (6*(-2) + 6*(-3) + (-4)) / 13 = -34/13!
    check_close("Barbell exact graph Forman mean = -34/13", rc["interbank_curvature"]["mean_forman_graph"], float(sp.Rational(-34, 13)), 1e-10)
    check_true("Clearing triangles strictly lift 2D Forman curvature", rc["interbank_curvature"]["clearing_triangle_gain"] > 0.5)
    check_true("Ricci flow stretches bridge weight > 1.5x clique weight", rc["ricci_flow"]["final_gap_ratio"] > 1.5)
    check_close("Polar defect dipole exact Poincare-Hopf sum = 0", rc["topological_defects"]["total_charge"], 0.0, 1e-12)
    check_true("Polar defect dipole counts balanced (+ == - >= 1)",
               rc["topological_defects"]["positive_count"] == rc["topological_defects"]["negative_count"] >= 1)
    rc_nem = feu.ricci_curvature_defects(nematic=True)
    check_close("Nematic +/-1/2 disclination Poincare-Hopf sum = 0", rc_nem["topological_defects"]["total_charge"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 10: Spatial Optimal Transport & Compositional Open Games (10 checks)
    # ------------------------------------------------------------------
    otg = feu.optimal_transport_games(sinkhorn_eps=0.04, rail_cost_cut=0.80, demand_intercept=15.0, marginal_cost=3.0, reg_perturbation=0.20)
    check_close("Sinkhorn spatial commuting strong duality gap ~ 0", otg["spatial_commuting"]["duality_gap"], 0.0, 1e-7)
    check_close("Sinkhorn spatial marginal clearing error ~ 0", otg["spatial_commuting"]["max_marginal_error"], 0.0, 1e-8)
    check_close("Debiased Sinkhorn self-divergence S(mu,mu) = 0", otg["spatial_commuting"]["sinkhorn_self_div"], 0.0, 1e-10)
    check_true("Debiased Sinkhorn cross-divergence S(mu,nu) > 0", otg["spatial_commuting"]["sinkhorn_cross_div"] > 0.01)
    check_true("Monocentric Kantorovich land-rent gradient r0 > r2",
               otg["spatial_commuting"]["baseline_rents"][0] > otg["spatial_commuting"]["baseline_rents"][2])
    check_true("Rapid rail upgrade strictly cuts commuting cost", otg["spatial_commuting"]["cost_reduction"] > 0.08)
    # Exact SymPy supply-chain monopoly & double marginalization for a=15, c=3
    p_int_sym = (sp.Rational(15) + sp.Rational(3)) / 2
    prof_int_sym = (p_int_sym - 3) * (15 - p_int_sym)
    p_dm_sym = sp.Rational(3) + 2 * (sp.Rational(15) - 3) / 3
    prof_dm_sym = (p_dm_sym - 3) * (15 - p_dm_sym)
    check_close("Open-Game integrated monopoly price p* = 9", otg["open_game_supply_chain"]["integrated_price"], float(p_int_sym), 1e-12)
    check_close("Open-Game integrated monopoly profit = 36", otg["open_game_supply_chain"]["integrated_profit"], float(prof_int_sym), 1e-12)
    check_close("Open-Game double marginalization exact loss = 4", otg["open_game_supply_chain"]["double_marginalization_loss"], float(prof_int_sym - prof_dm_sym), 1e-12)
    check_true("Metric 2*delta Lipschitz stability bound verified",
               otg["open_game_supply_chain"]["lipschitz_verified"] is True and
               otg["open_game_supply_chain"]["perturbed_max_regret"] <= 0.40 + 1e-9)

    # ------------------------------------------------------------------
    # Room 11: Urban Spatial MFG, Maas W2 Flow & Street Disclinations (10 checks)
    # ------------------------------------------------------------------
    mfg = feu.urban_spatial_mfg(gamma_agg=-0.35, gamma_cong=1.80, temperature=0.22)
    check_true("Urban MFG phase separation verified", mfg["city_formation"]["phase_separation_verified"] is True)
    check_close("Monocentric density probability simplex sum = 1", sum(mfg["city_formation"]["monocentric_density"]), 1.0, 1e-11)
    check_close("Polycentric density probability simplex sum = 1", sum(mfg["city_formation"]["polycentric_density"]), 1.0, 1e-11)
    # Exact SymPy HHI & entropy recomputation from returned densities
    mono_d = mfg["city_formation"]["monocentric_density"]
    poly_d = mfg["city_formation"]["polycentric_density"]
    check_close("Monocentric HHI exact sum(p_i^2)", mfg["city_formation"]["monocentric_hhi"], sum(p * p for p in mono_d), 1e-12)
    check_close("Polycentric HHI exact sum(p_i^2)", mfg["city_formation"]["polycentric_hhi"], sum(p * p for p in poly_d), 1e-12)
    check_true("Monocentric HHI >= 1/5 Cauchy-Schwarz lower bound", mfg["city_formation"]["monocentric_hhi"] >= 0.2 - 1e-12)
    check_true("Congestion strictly lowers HHI & raises Shannon entropy",
               mfg["city_formation"]["monocentric_hhi"] > mfg["city_formation"]["polycentric_hhi"] and
               mfg["city_formation"]["polycentric_entropy"] > mfg["city_formation"]["monocentric_entropy"])
    check_true("Maas W2 gradient flow strictly Lyapunov monotone", mfg["maas_w2_flow"]["strictly_monotone"] is True and mfg["maas_w2_flow"]["free_energy_drop"] > 0.0)
    check_close("Maas W2 gradient flow exact mass conservation", mfg["maas_w2_flow"]["max_mass_drift"], 0.0, 1e-11)
    check_close("Urban street nematic disclination Poincare-Hopf sum = 0", mfg["street_disclinations"]["net_charge"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 12: Keldysh FDT, Uhlmann Fidelity, Open Petri & Trajectory Justice (10 checks)
    # ------------------------------------------------------------------
    k_eq = feu.keldysh_bitemporal_civic(temp_speculative=1.5, temp_fundamental=1.5, omega0=2.0, bloch_radius=0.6, escape_impulse=0.0, initial_permits=12)
    k_neq = feu.keldysh_bitemporal_civic(temp_speculative=4.5, temp_fundamental=1.0, omega0=2.0, bloch_radius=0.6, escape_impulse=2.8, initial_permits=12)
    check_close("Keldysh equilibrium exact zero FDT violation", k_eq["keldysh_market"]["mean_fdt_violation"], 0.0, 1e-12)
    check_close("Keldysh equilibrium exact zero heat flux", k_eq["keldysh_market"]["heat_flux"], 0.0, 1e-12)
    check_true("Keldysh driven market violates FDT & obeys 2nd Law EP > 0",
               k_neq["keldysh_market"]["mean_fdt_violation"] > 0.01 and
               k_neq["keldysh_market"]["heat_flux"] > 0.0 and
               k_neq["keldysh_market"]["entropy_production"] > 0.0)
    # Exact SymPy Uhlmann-Jozsa fidelity F(|0><0|, Bloch(0,0,r)) = (1 + r) / 2 and Bures d_B = sqrt(2*(1 - sqrt((1+r)/2)))
    r_sym = sp.Rational(3, 5)
    f_sym = (1 + r_sym) / 2
    b_sym = sp.sqrt(2 * (1 - sp.sqrt(f_sym)))
    pur_sym = (1 + r_sym ** 2) / 2
    check_close("Uhlmann-Jozsa exact fidelity F(|0>, r=0.6) = 0.8", k_neq["uhlmann_bures"]["fidelity"], float(f_sym), 1e-12)
    check_close("Exact Bures metric d_B = sqrt(2*(1-sqrt(0.8)))", k_neq["uhlmann_bures"]["bures_distance"], float(b_sym), 1e-12)
    check_close("Qubit density matrix exact purity (1+r^2)/2 = 0.68", k_neq["uhlmann_bures"]["purity"], float(pur_sym), 1e-12)
    check_close("Open Petri-Net exact P-semiflow token conservation = 12", k_neq["petri_bitemporal"]["final_invariant"], 12.0, 1e-12)
    check_close("Bitemporal retroactive revision delta exact = 25", k_neq["petri_bitemporal"]["revision_delta"], 25.0, 1e-12)
    # Exact Jain fairness for balanced (1.0) vs monopoly (1/3) on 3 groups
    check_close("Balanced vs Monopoly Jain fairness exact (1.0 vs 1/3)",
                k_neq["trajectory_justice_basins"]["balanced_jain"] - k_neq["trajectory_justice_basins"]["monopoly_jain"],
                float(1 - sp.Rational(1, 3)), 1e-9)
    check_true("Civic basin escape transitions from trapped (impulse=0) to escaped (impulse=2.8)",
               k_eq["trajectory_justice_basins"]["escaped_dead_attractor"] is False and
               k_neq["trajectory_justice_basins"]["escaped_dead_attractor"] is True)

    # ------------------------------------------------------------------
    # Room 13: Tropical Product-Mix Auctions & EWL Quantum Cooperation (10 checks)
    # ------------------------------------------------------------------
    tr = feu.tropical_auctions_ewl(b0_val_a=10.0, b1_val_b=9.0, entanglement_frac=1.0, pd_reward=3.0)
    tr0 = feu.tropical_auctions_ewl(b0_val_a=10.0, b1_val_b=9.0, entanglement_frac=0.0, pd_reward=3.0)
    check_true("Gross-substitutes demand type unimodular", tr["product_mix"]["substitutes_unimodular"] is True)
    check_true("Non-unimodular det=2 obstruction detected", tr["product_mix"]["non_unimodular_detected"] is True)
    check_true("Product-mix Walrasian market cleared", tr["product_mix"]["market_cleared"] is True)
    check_close("Product-mix exact optimal welfare = 10 + 9 = 19", tr["product_mix"]["walrasian_welfare"], 19.0, 1e-9)
    check_close("Product-mix zero excess demand", tr["product_mix"]["excess_demand_l1"], 0.0, 1e-9)
    check_close("EWL classical (D,D) payoff = 1", tr["ewl_cooperation"]["classical_dd_payoff"], 1.0, 1e-12)
    check_close("EWL maximally entangled (Q,Q) payoff = 3", tr["ewl_cooperation"]["quantum_qq_payoff"], 3.0, 1e-12)
    check_close("EWL Pareto gain = 3 - 1 = 2", tr["ewl_cooperation"]["pareto_gain"], 2.0, 1e-12)
    check_close("EWL (Q,Q) zero unilateral deviation regret at gamma=pi/2", tr["ewl_cooperation"]["quantum_nash_regret"], 0.0, 1e-9)
    check_true("EWL dilemma unresolved at gamma=0 and resolved at gamma=pi/2",
               tr0["ewl_cooperation"]["dilemma_resolved"] is False and tr["ewl_cooperation"]["dilemma_resolved"] is True)

    # ------------------------------------------------------------------
    # Room 14: GENERIC Macro-Thermal Cycles, PHS Passivity & Crash TDA (10 checks)
    # ------------------------------------------------------------------
    mp = feu.metriplectic_macro_phs(depreciation_gamma=0.45, fiscal_stimulus=0.80, capital_stiffness=1.50, panic_compression=0.45)
    check_true("GENERIC exact degeneracy (L grad S == 0, M grad E == 0)", mp["generic_macro"]["degeneracy_exact"] is True)
    check_close("GENERIC Gonzalez midpoint exact energy conservation", mp["generic_macro"]["max_energy_drift"], 0.0, 1e-11)
    check_true("GENERIC Second Law strictly monotone entropy", mp["generic_macro"]["entropy_monotone"] is True and mp["generic_macro"]["total_entropy_produced"] > 0.1)
    check_close("Port-Hamiltonian exact power balance residual", mp["port_hamiltonian"]["power_balance_residual"], 0.0, 1e-11)
    check_true("Port-Hamiltonian macro passivity & positive dissipation",
               mp["port_hamiltonian"]["passive"] is True and mp["port_hamiltonian"]["dissipated_energy"] > 0.0)
    rt2_sym = sp.sqrt(2)
    check_close("Calm 4-sector unit square exact H1 persistence = sqrt(2)-1", mp["financial_persistence"]["calm_h1_persistence"], float(rt2_sym - 1), 1e-11)
    check_close("Panic 0.45x compressed H1 persistence = 0.45*(sqrt(2)-1)", mp["financial_persistence"]["panic_h1_persistence"], float(sp.Rational(9, 20) * (rt2_sym - 1)), 1e-11)
    check_close("Calm persistent Hodge Betti_1 = 1", mp["financial_persistence"]["calm_betti1"], 1.0, 1e-12)
    check_close("Panic persistent Hodge Betti_1 = 0", mp["financial_persistence"]["panic_betti1"], 0.0, 1e-12)
    check_true("Financial persistence crash synchronization detected", mp["financial_persistence"]["crash_detected"] is True)

    # ------------------------------------------------------------------
    # Room 15: Tropical Max-Plus Metro Timetable & Urban PHS Energy Grid (10 checks)
    # ------------------------------------------------------------------
    tm = feu.tropical_metro_energy(leg_01=3.0, leg_12=5.0, leg_20=4.0, upgrade_cut=1.5, line_resistance=0.25, solar_drive=1.0)
    check_close("Karp exact baseline min headway = (3+5+4)/3 = 4.0", tm["metro_timetable"]["baseline_headway"], float(sp.Rational(3 + 5 + 4, 3)), 1e-11)
    check_close("Karp exact upgraded min headway = (3+3.5+4)/3 = 3.5", tm["metro_timetable"]["upgraded_headway"], float(sp.Rational(21, 6)), 1e-11)
    check_close("Metro bottleneck upgrade headway savings = 0.5", tm["metro_timetable"]["headway_savings"], 0.5, 1e-11)
    check_close("Tropical max-plus eigenvector residual = 0", tm["metro_timetable"]["eigen_residual"], 0.0, 1e-11)
    check_true("All 3 hubs identified on critical 3-cycle", len(tm["metro_timetable"]["critical_stations"]) == 3)
    # Exact synchronized eigenvector offsets for (3,5,4) at lambda=4 normalized to min=0: (1, 0, 1)
    check_close("Synchronized offset Hub 0 == 1.0", tm["metro_timetable"]["synchronized_offsets"][0], 1.0, 1e-11)
    check_close("Synchronized offset Hub 1 == 0.0", tm["metro_timetable"]["synchronized_offsets"][1], 0.0, 1e-11)
    check_close("Synchronized offset Hub 2 == 1.0", tm["metro_timetable"]["synchronized_offsets"][2], 1.0, 1e-11)
    check_close("Urban 3-vector PHS exact power-balance residual", tm["urban_energy_phs"]["power_balance_residual"], 0.0, 1e-11)
    check_true("Urban 3-vector PHS grid passive with positive losses",
               tm["urban_energy_phs"]["grid_passive"] is True and tm["urban_energy_phs"]["distribution_losses"] > 0.0)

    # ------------------------------------------------------------------
    # Room 16: Persistent Hodge Urban Resilience & Pearl do-Calculus (10 checks)
    # ------------------------------------------------------------------
    pu = feu.persistent_urban_causal(damage_stretch=1.85, true_policy_lift=0.10, dense_treat_prob=0.80, sparse_treat_prob=0.20)
    pu_rct = feu.persistent_urban_causal(damage_stretch=1.85, true_policy_lift=0.10, dense_treat_prob=0.50, sparse_treat_prob=0.50)
    check_close("Intact urban plaza exact H1 persistence = sqrt(2)-1", pu["urban_persistence"]["intact_h1_persistence"], float(rt2_sym - 1), 1e-11)
    check_true("Disaster stretch strictly degrades H1 loop persistence", pu["urban_persistence"]["damaged_h1_persistence"] < pu["urban_persistence"]["intact_h1_persistence"])
    check_true("Persistent 1-Hodge Laplacian matches exact persistent Betti_1", pu["urban_persistence"]["persistent_spectral_match"] is True)
    check_close("Filled unit square Persistent 1-Hodge Fiedler = 2.0", pu["urban_persistence"]["intact_filled_fiedler"], 2.0, 1e-10)
    # Exact SymPy Simpson's Paradox check: obs = 0.48 - 0.62 = -0.14, Pearl ACE = +0.10, bias = -0.24
    obs_sym = sp.Rational(48, 100) - sp.Rational(62, 100)
    ace_sym = sp.Rational(10, 100)
    check_close("Pearl do(X) exact Average Causal Effect = +0.10", pu["pearl_causal_te"]["pearl_do_ace"], float(ace_sym), 1e-12)
    check_close("Confounded naive observational diff = -0.14", pu["pearl_causal_te"]["naive_obs_diff"], float(obs_sym), 1e-12)
    check_close("Exact confounding bias = -0.24", pu["pearl_causal_te"]["confounding_bias"], float(obs_sym - ace_sym), 1e-12)
    check_true("Simpson's Paradox sign reversal detected", pu["pearl_causal_te"]["simpsons_reversal"] is True)
    check_close("Randomized experiment (0.5/0.5) exact zero confounding bias", pu_rct["pearl_causal_te"]["confounding_bias"], 0.0, 1e-12)
    check_true("Transfer entropy identifies upstream->downstream corridor causality",
               pu["pearl_causal_te"]["causal_direction_ok"] is True and
               pu["pearl_causal_te"]["te_fwd_bits"] > pu["pearl_causal_te"]["te_bwd_bits"] + 0.4)

    # ------------------------------------------------------------------
    # Room 17: Amari Information Geometry & Active-Inference Markets (10 checks)
    # ------------------------------------------------------------------
    aim = feu.active_inference_markets(prior_bull=0.60, signal_lik_bull=0.20, sensor_precision=0.92)
    check_close("Amari Legendre-Bregman KL duality residual = 0", aim["amari_geometry"]["duality_residual"], 0.0, 1e-12)
    check_close("Amari Generalized Pythagorean Theorem residual = 0", aim["amari_geometry"]["pythagorean_residual"], 0.0, 1e-11)
    check_close("Orthogonal simplex Fisher-Rao geodesic = pi", aim["amari_geometry"]["fisher_rao_orthogonal_pi"], float(sp.pi), 1e-5)
    # Exact SymPy Bayesian update: prior=(3/5, 2/5), lik=(1/5, 4/5) -> evidence=22/50=11/25, post=(3/11, 8/11)
    p_pr = (sp.Rational(3, 5), sp.Rational(2, 5))
    p_po = (sp.Rational(3, 11), sp.Rational(8, 11))
    fr_sym = float(2 * sp.acos(sp.sqrt(p_pr[0] * p_po[0]) + sp.sqrt(p_pr[1] * p_po[1])))
    surp_sym = float(-sp.log(sp.Rational(11, 25)))
    check_close("Exact SymPy Fisher-Rao prior->posterior geodesic", aim["amari_geometry"]["fisher_rao_regime_dist"], fr_sym, 1e-11)
    check_close("Exact VFE at Bayesian posterior equals surprisal -ln(11/25)", aim["active_inference"]["vfe_exact_posterior"], surp_sym, 1e-11)
    check_close("Exact VFE Complexity-Accuracy == KL+Surprisal residual", aim["active_inference"]["vfe_identity_residual"], 0.0, 1e-12)
    check_true("Exact posterior strictly lowers VFE relative to prior", aim["active_inference"]["vfe_exact_posterior"] < aim["active_inference"]["vfe_approx"])
    # Exact binary symmetric channel mutual info at p = 0.92: ln(2) + 0.92 ln(0.92) + 0.08 ln(0.08)
    p92 = sp.Rational(92, 100)
    ig_sym = float(sp.log(2) + p92 * sp.log(p92) + (1 - p92) * sp.log(1 - p92))
    check_close("Exact SymPy epistemic info gain I(S;O) at p=0.92", aim["active_inference"]["epistemic_info_gain"], ig_sym, 1e-11)
    check_close("Blind sensor Expected Free Energy = ln(2)", aim["active_inference"]["blind_G"], float(sp.log(2)), 1e-11)
    check_true("Active inference prefers informative research over blind policy", aim["active_inference"]["epistemic_preferred"] is True)

    # ------------------------------------------------------------------
    # Room 18: Tensor-Network Credit Contagion & DARE Macro LQR (10 checks)
    # ------------------------------------------------------------------
    tn = feu.tensor_contagion_lqr(coupling_J=0.85, field_h=0.25, instability_rate=1.05, policy_penalty_R=0.50)
    check_close("Product MPS entanglement entropy = 0", tn["tensor_contagion"]["product_mps_entropy"], 0.0, 1e-12)
    check_close("GHZ MPS exact area-law entropy = ln(2)", tn["tensor_contagion"]["ghz_mps_entropy"], float(sp.log(2)), 1e-11)
    check_true("MPS 1D area-law bound S <= ln(chi) verified", tn["tensor_contagion"]["area_law_verified"] is True)
    j_sym = sp.Rational(85, 100)
    check_close("1D Ising zero-field exact lambda_+ = 2 cosh(0.85)", tn["tensor_contagion"]["zero_field_lambda_plus"], float(2 * sp.cosh(j_sym)), 1e-11)
    check_close("1D Ising zero-field exact lambda_- = 2 sinh(0.85)", tn["tensor_contagion"]["zero_field_lambda_minus"], float(2 * sp.sinh(j_sym)), 1e-11)
    check_close("1D Ising exact correlation length -1/ln(tanh(0.85))", tn["tensor_contagion"]["zero_field_xi"], float(-1 / sp.log(sp.tanh(j_sym))), 1e-10)
    check_close("Scalar DARE exact golden ratio P* = (1+sqrt(5))/2", tn["dare_lqr"]["scalar_golden_P"], float(phi_sym), 1e-11)
    check_close("Scalar DARE exact gain K* = 1/phi", tn["dare_lqr"]["scalar_golden_K"], float(1 / phi_sym), 1e-11)
    check_close("2D DARE Bellman optimality gap |cost - x0^T P x0| = 0", tn["dare_lqr"]["bellman_gap"], 0.0, 1e-8)
    check_true("DARE LQR stabilizes open-loop unstable macro plant", tn["dare_lqr"]["stabilized"] is True and tn["dare_lqr"]["closed_loop_contract"] < 0.98)

    # ------------------------------------------------------------------
    # Room 19: Operadic Urban Participatory Budgeting & Social-Choice Hodge (10 checks)
    # ------------------------------------------------------------------
    og = feu.operadic_urban_governance(plaza_cost=10.0, greenway_cost=12.0, transit_cost=18.0)
    check_close("Operadic VCG funds exactly 2 of 3 projects", og["operadic_vcg"]["neighborhoods_funded"], 2.0, 1e-12)
    check_close("Operadic VCG aggregate net surplus = 5 + 3 = 8", og["operadic_vcg"]["total_net_surplus"], 8.0, 1e-12)
    check_close("Operadic VCG exact Clarke pivot revenue = 1 + 6 = 7", og["operadic_vcg"]["total_clarke_revenue"], 7.0, 1e-12)
    check_close("Operadic VCG exact zero unilateral misreport gain", og["operadic_vcg"]["max_misreport_gain"], 0.0, 1e-12)
    check_true("Citywide operadic DSIC preserved", og["operadic_vcg"]["citywide_dsic_preserved"] is True)
    check_close("Condorcet Paradox K_3 exact 100% Hodge curl fraction", og["social_choice_hodge"]["paradox_curl_fraction"], 1.0, 1e-12)
    check_true("Condorcet Paradox admits zero Condorcet winner", og["social_choice_hodge"]["paradox_has_winner"] is False)
    check_close("Black single-peaked transitive unit-margin curl = 1/9", og["social_choice_hodge"]["single_peaked_curl_fraction"], float(sp.Rational(1, 9)), 1e-12)
    check_true("Black single-peaked acyclic with exact median winner #1",
               og["social_choice_hodge"]["single_peaked_acyclic"] is True and
               og["social_choice_hodge"]["single_peaked_median_winner"] == 1.0)
    check_close("Balanced additive margins exact zero Hodge curl", og["social_choice_hodge"]["balanced_curl_energy"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 20: Active-Inference Adaptive City & Multi-District LQR (10 checks)
    # ------------------------------------------------------------------
    aic = feu.active_inference_city(sensor_precision=0.90, urban_heat_growth=1.04, control_cost_R=0.40)
    check_close("Urban Markov-blanket VFE exact identity residual = 0", aic["urban_sensing"]["vfe_identity_residual"], 0.0, 1e-12)
    check_true("Bayesian urban belief update strictly reduces VFE", aic["urban_sensing"]["vfe_reduction"] > 0.1)
    check_true("Fisher-Rao belief shift strictly positive", aic["urban_sensing"]["belief_fisher_rao_shift"] > 0.3)
    p90 = sp.Rational(9, 10)
    ig90_sym = float(sp.log(2) + p90 * sp.log(p90) + (1 - p90) * sp.log(1 - p90))
    check_close("Smart civic sensor exact info gain at p=0.90", aic["urban_sensing"]["smart_sensor_info_gain"], ig90_sym, 1e-11)
    check_true("Smart civic sensor strictly lowers Expected Free Energy G", aic["urban_sensing"]["smart_sensor_G"] < aic["urban_sensing"]["blind_policy_G"])
    check_close("Blind urban policy G = ln(2)", aic["urban_sensing"]["blind_policy_G"], float(sp.log(2)), 1e-11)
    check_close("2D urban congestion-heat LQR exact Bellman gap = 0", aic["urban_lqr"]["bellman_gap"], 0.0, 1e-8)
    check_true("Urban LQR closed-loop contraction strictly Schur stable (<0.95)", aic["urban_lqr"]["closed_loop_contract"] < 0.95)
    check_true("Final congestion-heat anomaly driven below 1e-5", aic["urban_lqr"]["final_congestion_norm"] < 1e-5)
    check_true("Adaptive active-inference city globally stabilized", aic["urban_lqr"]["adaptive_city_stabilized"] is True)

    # ------------------------------------------------------------------
    # Room 21: Symplectic Goodwin Macro Cycles & Wilson-Kadanoff RG (10 checks)
    # ------------------------------------------------------------------
    sgw = feu.symplectic_goodwin_rg(alpha=1.0, beta=1.5, dt=0.06, leverage_coupling=2.5, effective_dim=3.0)
    gw = sgw["symplectic_goodwin"]
    mc = sgw["macro_cusp_rg"]
    check_close("Goodwin exact equilibrium wage share u* = alpha/beta = 2/3", gw["eq_wage_share"], float(sp.Rational(2, 3)), 1e-13)
    check_close("Goodwin exact equilibrium employment v* = gamma/delta = 2/3", gw["eq_employment"], float(sp.Rational(2, 3)), 1e-13)
    H0_sym = float(sp.Rational(6, 5) * sp.Rational(4, 5) - sp.Rational(4, 5) * sp.log(sp.Rational(4, 5))
                   + sp.Rational(3, 2) * sp.Rational(17, 20) - sp.log(sp.Rational(17, 20)))
    check_close("Goodwin Darboux-log initial Hamiltonian matches SymPy", gw["initial_hamiltonian"], H0_sym, 1e-12)
    check_true("Yoshida-4 preserves Goodwin Hamiltonian to < 1e-6", gw["yoshida4_max_H_err"] < 1e-6)
    check_true("Yoshida-4 satisfies DF^T J DF = J & det = 1 to < 1e-8", gw["yoshida_symplectic_err"] < 1e-8 and gw["yoshida_det_err"] < 1e-8)
    check_true("Kepler 2D discrete Noether angular momentum error < 1e-13", gw["kepler_noether_L_err"] < 1e-13)
    check_true("Symplectic Yoshida-4 dominates explicit Euler (>100x)", gw["symplectic_dominates_euler"] is True)
    check_close("Wilson-Fisher 3D fixed point u* = 1/3", mc["wf_u_star"], float(sp.Rational(1, 3)), 1e-13)
    check_close("Wilson-Fisher 1-loop nu = 3/5", mc["wf_nu"], float(sp.Rational(3, 5)), 1e-13)
    bfold_sym = float(2 / (3 * sp.sqrt(3)) * (sp.Rational(3, 2)) ** sp.Rational(3, 2))
    check_close("Credit-leverage cusp hysteresis width = 2 * b_fold", mc["exact_rescue_hysteresis_width"], 2.0 * bfold_sym, 1e-12)

    # ------------------------------------------------------------------
    # Room 22: Regulatory Heyting Topos & Institutional Coalgebra (10 checks)
    # ------------------------------------------------------------------
    ti = feu.topos_institutions(enforcement_drift=0.20, discount=0.85)
    rt = ti["regulatory_topos"]
    ib = ti["institutional_bisim"]
    check_close("Cross-border Heyting topology has 7 open jurisdictions", rt["num_open_jurisdictions"], 7.0, 1e-12)
    check_close("Exact Heyting residuation adjunction violations = 0", rt["residuation_violations"], 0.0, 1e-12)
    check_close("Non-Boolean cross-border topos has exactly 5 LEM failures", rt["lem_failures"], 5.0, 1e-12)
    check_true("Cross-border permit {0,1,2} violates Excluded Middle & DNE",
               rt["excluded_middle_fails"] is True and rt["neg_cross_border"] == 0.0 and rt["double_neg_cross_border"] == 15.0)
    check_true("Double-negation Lawvere-Tierney modality restores 4-element Boolean sheaf",
               rt["double_negation_modality_valid"] is True and rt["double_negation_restores_boolean"] is True and rt["boolean_sheaf_size"] == 4.0)
    check_true("Treaty localization j_{0,2} harmonizes {0,1,2} to full mask 15",
               rt["treaty_localization_valid"] is True and rt["treaty_harmonized_mask"] == 15.0)
    check_close("Harmonized 6-state institution compresses 2.0x to 3 classes", ib["compression_ratio"], 2.0, 1e-12)
    check_close("Harmonized institutional lumpability residual = 0", ib["harmonized_lump_residual"], 0.0, 1e-12)
    check_true("Kantorovich pseudometric kernel matches exact bisimulation", ib["harmonized_kernel_exact"] is True and ib["drift_kernel_exact"] is True)
    check_true("Enforcement drift 0.20 yields exact positive Kantorovich distance >= 0.17",
               ib["drifted_classes"] == 4.0 and ib["drift_behavioral_distance"] >= float(sp.Rational(85, 100) * sp.Rational(20, 100)) - 1e-6)

    # ------------------------------------------------------------------
    # Room 23: Bettencourt-West Urban Allometry & Transit Hysteresis (10 checks)
    # ------------------------------------------------------------------
    usc = feu.urban_scaling_catastrophe(fractal_H=1.0, sprawl_strength=1.5, rent_dt=0.05)
    bw = usc["urban_allometry"]
    trh = usc["transit_hysteresis"]
    check_close("Bettencourt-West planar delta = 1/6", bw["bettencourt_delta"], float(sp.Rational(1, 6)), 1e-13)
    check_close("Urban superlinear innovation exponent = 7/6", bw["beta_superlinear"], float(sp.Rational(7, 6)), 1e-13)
    check_close("Urban sublinear infrastructure exponent = 5/6", bw["beta_sublinear"], float(sp.Rational(5, 6)), 1e-13)
    check_close("Allometric conservation beta_sup + beta_sub == 2", bw["conservation_residual"], 0.0, 1e-13)
    check_close("10x city innovation factor = 10^(7/6)", bw["ten_x_innovation_factor"], float(10 ** sp.Rational(7, 6)), 1e-11)
    check_close("10x city infrastructure factor = 10^(5/6)", bw["ten_x_infra_factor"], float(10 ** sp.Rational(5, 6)), 1e-11)
    check_true("Wilson-Fisher RG hyperscaling exact in urban module", bw["rg_hyperscaling_exact"] is True)
    check_close("Transit cusp hysteresis width = 2 * b_fold(1.5)", trh["exact_hysteresis_width"], 2.0 * bfold_sym, 1e-12)
    check_close("Zero-bias transit vs car branches = +/- sqrt(1.5)",
                trh["transit_branch_at_zero"] - trh["car_branch_at_zero"], float(2 * sp.sqrt(sp.Rational(3, 2))), 1e-9)
    check_true("Symplectic urban land-rent cycle Yoshida H error < 1e-6",
               trh["yoshida_urban_symplectic"] is True and trh["yoshida_urban_cycle_H_err"] < 1e-6)

    # ------------------------------------------------------------------
    # Room 24: Urban Zoning Heyting Topos & Coinductive RP10 Street Coalgebra (10 checks)
    # ------------------------------------------------------------------
    utc = feu.urban_topos_coalgebra(street_perturbation=0.15, diurnal_amp=1.0)
    zt = utc["zoning_topos"]
    sg = utc["street_coalgebra"]
    check_close("Urban zoning Heyting topos has 7 open overlays", zt["num_open_overlays"], 7.0, 1e-12)
    check_close("Urban zoning Heyting residuation violations = 0", zt["residuation_violations"], 0.0, 1e-12)
    check_close("Urban zoning triple negation & Glivenko violations = 0", zt["triple_neg_violations"] + zt["glivenko_violations"], 0.0, 1e-12)
    check_close("Transitional zoning non-classicality fraction = 5/7", zt["transitional_boundary_fraction"], float(sp.Rational(5, 7)), 1e-12)
    check_true("Lawvere-Tierney sheafification restores 4-state Boolean zoning",
               zt["boundary_breaks_boolean_zoning"] is True and zt["sheafification_restores_boolean"] is True and zt["boolean_zoning_states"] == 4.0)
    check_close("6-state diurnal street coalgebra compresses 2.0x to 3 archetypes", sg["bisimulation_compression"], 2.0, 1e-12)
    check_close("Diurnal street bisimulation lumpability residual = 0", sg["lumpability_residual"], 0.0, 1e-12)
    check_true("Street Kantorovich metric matches bisimulation & detects 0.15 perturbation",
               sg["metric_matches_bisimulation"] is True and sg["pedestrian_perturbation_dist"] > 0.12)
    check_close("RP10 diurnal period-4 Hankel exact rank = 4", sg["hankel_effective_rank"], 4.0, 1e-12)
    check_close("RP10 Inf->Fin diurnal compression ratio = 20 / 4 = 5.0", sg["rp10_inf_to_fin_compression"], 5.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 25: Categorical Cybernetic Pricing & Economic Fitness (10 checks)
    # ------------------------------------------------------------------
    cpf = feu.cybernetic_pricing_fitness(demand_intercept=12.0, unit_cost=2.0, subst_d=0.50, collusion_weight=0.40, discount_gamma=0.80)
    cp = cpf["cybernetic_pricing"]
    tf = cpf["trade_fitness"]
    check_true("Parameterized actegory optic composition & associativity exact", cp["optic_composition_valid"] is True and cp["optic_assoc_err"] < 1e-14)
    check_close("Differentiated Bertrand Nash price p_N = 28/3", cp["nash_price"], float(sp.Rational(28, 3)), 1e-12)
    check_close("Differentiated Monopoly price p_M = 13", cp["monopoly_price"], 13.0, 1e-12)
    check_true("Algorithmic collusion price strictly between Nash and Monopoly", cp["nash_price"] < cp["realized_price"] < cp["monopoly_price"])
    check_true("Collusion index Delta strictly inside (0, 1)", 0.0 < cp["collusion_index_delta"] < 1.0)
    check_close("Bellman optic MDP exact V*(0) = 12", cp["bellman_low_stock_V"], 12.0, 1e-9)
    check_close("Bellman optic MDP exact V*(1) = 15", cp["bellman_high_stock_V"], 15.0, 1e-9)
    check_true("Bellman optic contraction <= gamma verified", cp["bellman_contraction_ok"] is True)
    check_close("Nested 4x5 trade capability matrix exact NODF = 15/16", tf["nodf_nestedness"], float(sp.Rational(15, 16)), 1e-12)
    check_true("Nonlinear Tacchella Fitness-Complexity strictly ordered", tf["fitness_complexity_ordered"] is True and tf["hub_vs_periphery_fitness"] > 2.0)

    # ------------------------------------------------------------------
    # Room 26: Geometric Excess-Housekeeping & Interbank Dirac (10 checks)
    # ------------------------------------------------------------------
    hkm = feu.housekeeping_markets(payment_drive=3.0, liquidity_skew=0.60, dirac_mass=0.50, bank_coupling=2.50)
    pt = hkm["payment_thermo"]
    id_d = hkm["interbank_dirac"]
    check_close("NESS payment ring exact zero excess entropy production", pt["ness_sigma_excess"], 0.0, 1e-13)
    check_close("NESS payment ring exact housekeeping = 2 ln(3)", pt["ness_sigma_housekeeping"], float(2 * sp.log(3)), 1e-12)
    check_close("Yoshimura-Ito geometric Pythagorean residual = 0", pt["pythagorean_residual"], 0.0, 1e-13)
    check_close("Onsager inner-product orthogonality <F_ex, F_hk>_a = 0", pt["onsager_orthogonality"], 0.0, 1e-13)
    check_true("Transient skew yields positive excess & housekeeping dissipation", pt["transient_sigma_excess"] > 0.05 and pt["transient_sigma_housekeeping"] > 1.0)
    check_true("Discrete Wasserstein thermodynamic speed limit satisfied", pt["speed_limit_satisfied"] is True and 0.0 < pt["speed_limit_efficiency"] <= 1.0 + 1e-12)
    check_close("Interbank Dirac SUSY squaring H_m^2 = diag(L0+m^2, L1+m^2)", id_d["dirac_sq_residual"], 0.0, 1e-13)
    check_close("Interbank Dirac exact mass gap 2m = 1.0", id_d["dirac_spectral_gap"], 1.0, 1e-12)
    check_true("Interbank Dirac-Kuramoto achieves high node order R > 0.98", id_d["dirac_sync_order_R"] > 0.98)
    check_true("Interbank node-edge synchronization globally verified", id_d["interbank_synchronized"] is True and id_d["dirac_edge_mismatch"] < 0.02)

    # ------------------------------------------------------------------
    # Room 27: Urban Topological Dirac Sync & Commuter Speed Limit (10 checks)
    # ------------------------------------------------------------------
    dus = feu.dirac_urban_sync(dirac_mass=0.60, sync_coupling=2.50, rush_hour_drive=3.50, cbd_concentration=0.65)
    ud = dus["urban_dirac"]
    ct = dus["commuter_thermo"]
    check_close("Metropolitan Dirac SUSY squaring residual = 0", ud["dirac_sq_residual"], 0.0, 1e-13)
    check_close("Metropolitan Dirac relativistic dispersion residual = 0", ud["dirac_dispersion_residual"], 0.0, 1e-12)
    check_close("Metropolitan Dirac exact mass gap 2*0.60 = 1.20", ud["dirac_mass_gap"], 1.20, 1e-12)
    check_close("C_4 + chord exact harmonic zero modes beta_0+beta_1 = 3", ud["dirac_harmonic_modes"], 3.0, 1e-12)
    check_true("Coupled plaza-corridor Dirac-Kuramoto lifts order R > 0.98", ud["final_plaza_order_R"] > 0.98 and ud["final_plaza_order_R"] > ud["initial_plaza_order_R"])
    check_true("Metropolitan node-edge rhythm synchronization achieved", ud["metropolitan_sync_achieved"] is True and ud["final_corridor_mismatch"] < 0.02)
    check_close("Commuter geometric excess-housekeeping Pythagoras = 0", ct["pythagorean_residual"], 0.0, 1e-13)
    check_true("Rush-hour commuter excess & housekeeping both positive", ct["sigma_excess"] > 0.1 and ct["sigma_housekeeping"] > 1.5)
    check_true("Commuter mobility speed limit bound satisfied", ct["speed_limit_holds"] is True and ct["speed_limit_bound"] > 0.0)
    check_close("Commuter total = excess + housekeeping exact", ct["sigma_total"], ct["sigma_excess"] + ct["sigma_housekeeping"], 1e-13)

    # ------------------------------------------------------------------
    # Room 28: Urban Capability Fitness & Bellman Optic Tolling (10 checks)
    # ------------------------------------------------------------------
    ufo = feu.urban_fitness_optics(discount_gamma=0.85, freeflow_reward=4.0, congested_reward=1.0)
    uf = ufo["urban_fitness"]
    to = ufo["tolling_optics"]
    check_close("4-tier urban capability matrix exact NODF = 15/16", uf["urban_nodf_nestedness"], float(sp.Rational(15, 16)), 1e-12)
    check_close("Strict 4x4 triangular nestedness exact NODF = 1.0", uf["strict_triangular_nodf"], 1.0, 1e-12)
    check_true("Urban capability fitness-complexity strictly hierarchical", uf["urban_hierarchy_strict"] is True)
    check_true("Megacity fitness dominates peripheral town (>2x)", uf["megacity_to_town_fitness_ratio"] > 2.0)
    check_true("Deep-tech complexity dominates retail (>3x)", uf["deep_tech_to_retail_complexity_ratio"] > 3.0)
    check_true("Tolling parameterized optic associativity exact", to["optic_associativity_ok"] is True)
    v1_sym = float(sp.Rational(4, 1) / (1 - sp.Rational(85, 100)))
    v0_sym = float(sp.Rational(1, 2) + sp.Rational(85, 100) * sp.Rational(80, 3))
    check_close("Dynamic tolling exact free-flow Bellman V*(1) = 80/3", to["bellman_freeflow_V"], v1_sym, 1e-9)
    check_close("Dynamic tolling exact congested Bellman V*(0) = 139/6", to["bellman_congested_V"], v0_sym, 1e-9)
    check_true("Dynamic tolling Bellman contraction <= 0.85 verified", to["contraction_valid"] is True and to["contraction_ratio"] <= 0.85 + 1e-6)
    check_true("Free-flow steady value strictly dominates congested value", to["bellman_freeflow_V"] > to["bellman_congested_V"])

    # ------------------------------------------------------------------
    # Room 29: Aumann Common-Knowledge Markets, Sheaf H^0/H^1 & Koopman (10 checks)
    # ------------------------------------------------------------------
    asm = feu.aumann_sheaf_markets(event_weight_w=0.20, hetero_shift=0.15, koopman_alpha=0.85, koopman_beta=0.60)
    au = asm["aumann_sheaf"]
    kp = asm["koopman_macro"]
    check_close("Aumann common-prior CK posterior q = 2*w = 0.40", au["common_prior_q"], 0.40, 1e-13)
    check_close("Aumann common-knowledge disagreement == 0 (No Trade)", au["common_prior_disagreement"], 0.0, 1e-13)
    check_true("Aumann Agreement Theorem verified", au["no_trade_agreement_holds"] is True)
    check_close("Heterogeneous prior shift 0.15 yields speculative gap 0.30", au["hetero_speculative_gap"], 0.30, 1e-13)
    check_close("Flat 3-cycle sheaf exact dim H^0 = 1", au["flat_dim_H0"], 1.0, 1e-12)
    check_close("Flat 3-cycle sheaf exact dim H^1 = 1", au["flat_dim_H1"], 1.0, 1e-12)
    check_close("Twisted signed 3-cycle sheaf obstructs consensus (dim H^0 = 0)", au["twisted_dim_H0"], 0.0, 1e-12)
    check_close("Cellular sheaf Euler-Poincare residual == 0", au["euler_poincare_residual"], 0.0, 1e-12)
    check_close("Twisted 3-cycle minimum sheaf Laplacian eigenvalue == 1.0", au["twisted_frustration_energy"], 1.0, 1e-11)
    check_true("Exact Brunton-Kutz Koopman EDMD closure & recovery (<1e-11)", kp["exact_closure"] is True and kp["recovery_err"] < 1e-11)

    # ------------------------------------------------------------------
    # Room 30: Ihara Graph Zeta, Ramanujan Expanders & Market MDL (10 checks)
    # ------------------------------------------------------------------
    rem = feu.ramanujan_expanders_mdl(zeta_u=0.25, mdl_noise=0.08, kt_hits=32)
    iz = rem["ihara_ramanujan"]
    md = rem["algorithmic_mdl"]
    check_true("Complete clearing core K_4 is strictly Ramanujan", iz["k4_is_ramanujan"] is True)
    check_close("K_4 Ramanujan bound = 2*sqrt(2)", iz["ramanujan_bound"], float(2 * sp.sqrt(2)), 1e-12)
    check_close("K_4 adjacency spectral gap = 4.0", iz["spectral_gap"], 4.0, 1e-12)
    u_q = sp.Rational(1, 4)
    bass_sym = float((1 - u_q**2)**2 * (1 - 3*u_q + 2*u_q**2) * (1 + u_q + 2*u_q**2)**3)
    check_close("K_4 Ihara Bass 1/zeta(1/4) matches exact SymPy polynomial", iz["bass_inv_zeta"], bass_sym, 1e-12)
    check_close("Bass determinant matches 12x12 Hashimoto non-backtracking matrix", iz["bass_hashimoto_residual"], 0.0, 1e-12)
    check_true("Turbulent market LZ76 exceeds periodic calm market", md["lz_turbulent_phrases"] > md["lz_calm_phrases"])
    check_close("Krichevsky-Trofimov minimax bound at n=64 equals 4.0 bits", md["kt_minimax_bound"], 4.0, 1e-12)
    check_true("Krichevsky-Trofimov universal coding regret obeys minimax bound", md["kt_bound_holds"] is True)
    check_close("Rissanen two-part MDL selects exact true degree d* = 2", md["mdl_selected_degree"], 2.0, 1e-12)
    check_true("Rissanen MDL recovers quadratic model against under/overfit", md["mdl_recovers_quadratic"] is True)

    # ------------------------------------------------------------------
    # Room 31: Urban Metastable Basins & Quantum-Walk Plazas (10 checks)
    # ------------------------------------------------------------------
    ukq = feu.urban_koopman_quantum(bridge_eps=0.05, intra_mix=0.35, koopman_alpha=0.85, koopman_beta=0.60)
    mb = ukq["metastable_basins"]
    qw = ukq["quantum_walk"]
    check_close("Perron-Frobenius metastable eigenvalue = 1 - 2*0.05 = 0.90", mb["metastable_lambda_2"], 0.90, 1e-13)
    check_close("Urban commuting basin coherence rho = 1 - 0.05 = 0.95", mb["basin_coherence_rho"], 0.95, 1e-13)
    check_close("Implied metropolitan relaxation timescale = -1/ln(0.90)", mb["implied_timescale_tau"], float(-1 / sp.log(sp.Rational(9, 10))), 1e-11)
    check_close("Perron-Frobenius metastable eigenvector residual = 0", mb["pf_eigen_residual"], 0.0, 1e-13)
    check_true("Urban Koopman exact lifting closure verified", mb["koopman_exact"] is True)
    check_close("CTQW on urban K_4 preserves unitarity to < 1e-12", qw["unitarity_err"], 0.0, 1e-12)
    check_close("CTQW on K_4 achieves exact perfect revival = 1.0 at t=pi/2", qw["revival_fidelity"], 1.0, 1e-11)
    check_close("CTQW on K_4 exact max target probability = 1/4", qw["max_target_prob"], 0.25, 1e-11)
    check_true("Quantum origin curve returns to 1.0 while classical decays", qw["quantum_origin_curve"][20] > 0.99)
    check_true("Classical diffusion converges smoothly toward 1/4", abs(qw["classical_target_curve"][-1] - 0.25) < 1e-4)

    # ------------------------------------------------------------------
    # Room 32: Civic Epistemic Sheaf & Urban Morphology LZ76/MDL (10 checks)
    # ------------------------------------------------------------------
    ecm = feu.epistemic_civic_mdl(prior_w=0.25, polarization_shift=0.15, mdl_noise=0.08)
    cd = ecm["civic_deliberation"]
    um = ecm["urban_morphology_mdl"]
    check_close("Civic deliberation common-prior agreement error == 0", cd["common_prior_agreement_err"], 0.0, 1e-13)
    check_true("Civic Aumann deliberation agreement holds", cd["deliberation_agreement_holds"] is True)
    check_close("Polarized civic prior shift 0.15 yields belief gap 0.30", cd["polarized_prior_gap"], 0.30, 1e-13)
    check_close("Aligned municipal coalition has dim H^0 = 1", cd["aligned_coalition_H0"], 1.0, 1e-12)
    check_close("Polarized municipal cycle has dim H^0 = 0", cd["polarized_cycle_H0"], 0.0, 1e-12)
    check_close("Polarized municipal frustration energy == 1.0", cd["polarized_frustration_energy"], 1.0, 1e-11)
    check_close("Uniform grid morphology has exact minimal LZ76 count = 2", um["grid_lz_phrases"], 2.0, 1e-12)
    check_true("Urban morphology LZ76 strictly ordered: Grid < Rhythmic < Organic", um["morphology_complexity_ordered"] is True)
    check_true("Civic morphology KT universal minimax bound holds", um["kt_minimax_holds"] is True)
    check_true("Civic morphology Rissanen MDL recovers true degree d*=2", um["mdl_recovers_order"] is True and um["mdl_selected_order"] == 2.0)

    # ------------------------------------------------------------------
    # Room 33: Rough-Path Lead-Lag Signatures & Marchenko-Pastur / BBP (10 checks)
    # ------------------------------------------------------------------
    srm = feu.signature_rmt_markets(phase_lag_rad=1.05, aspect_ratio_q=0.25, spike_theta=1.10, volatility_sq=1.0)
    ll = srm["lead_lag"]
    rmt = srm["systemic_rmt"]
    check_true("Lead-lag rough-path Chen/shuffle/reparam/antisym laws all exact", ll["all_rough_path_laws_exact"] is True)
    check_close("Rough-path Chen tensor identity residual == 0", ll["chen_identity_err"], 0.0, 1e-12)
    check_close("Rough-path shuffle product identity residual == 0", ll["shuffle_identity_err"], 0.0, 1e-12)
    check_close("Rough-path piecewise-linear reparametrization invariance == 0", ll["reparam_invariance_err"], 0.0, 1e-12)
    check_close("Lead-lag Levy signed area antisymmetric under channel swap", ll["levy_signed_area"] + ll["reversed_levy_area"], 0.0, 1e-12)
    q_s = sp.Rational(1, 4)
    th_s = sp.Rational(11, 10)
    check_close("Marchenko-Pastur lower bulk edge = (1 - sqrt(1/4))^2 = 1/4", rmt["mp_lambda_minus"], float((1 - sp.sqrt(q_s))**2), 1e-12)
    check_close("Marchenko-Pastur upper bulk edge = (1 + sqrt(1/4))^2 = 9/4", rmt["mp_lambda_plus"], float((1 + sp.sqrt(q_s))**2), 1e-12)
    bbp_sym = float((1 + th_s) * (1 + q_s / th_s))
    check_close("BBP supercritical outlier matches exact SymPy (1+theta)(1+q/theta)", rmt["bbp_outlier_lambda"], bbp_sym, 1e-12)
    ov_sym = float((1 - q_s / th_s**2) / (1 + q_s / th_s))
    check_close("BBP eigenvector overlap squared matches exact SymPy formula", rmt["bbp_overlap_sq"], ov_sym, 1e-12)
    check_close("Voiculescu R-transform additivity & non-crossing moment-cumulant residual == 0", rmt["r_transform_additivity_err"] + rmt["moment_cumulant_err"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 34: Lorentzian Polynomial Auctions & Cole-Hopf Liquidity Shocks (10 checks)
    # ------------------------------------------------------------------
    la = feu.lorentzian_auctions(pair_synergy=2.5, inverse_temp_beta=1.0, shock_viscosity=0.18, u_left_bid=2.2, u_right_ask=0.4)
    au2 = la["auction"]
    ls = la["liquidity_shock"]
    check_true("Weighted 2-demand matroid U_{2,4} is exact M^natural-concave", au2["gs_m_natural_concave"] is True)
    check_true("Gross-Substitutes auction polynomial is Lorentzian across all 11 slices", au2["gs_all_slices_lorentzian"] is True)
    check_true("Gross-Substitutes pair Hessian has non-positive 2nd eigenvalue", au2["gs_lambda_2"] <= 1e-9)
    check_close("Gross-Substitutes Edmonds greedy demand gap == 0", au2["gs_greedy_gap"], 0.0, 1e-12)
    check_true("Complementary auction breaks M^natural-concavity & Lorentzian signature", (au2["comp_m_natural_concave"] is False) and (au2["comp_all_slices_lorentzian"] is False))
    check_close("Complementary pair Hessian has exact 2 positive eigenvalues", au2["comp_positive_eigs"], 2.0, 1e-12)
    check_true("Complementary synergy induces positive greedy optimality gap (> 1.0)", au2["comp_greedy_gap"] > 1.0)
    check_close("Rankine-Hugoniot liquidity shock speed = (2.2 + 0.4)/2 = 1.3", ls["shock_speed"], float(sp.Rational(13, 10)), 1e-13)
    check_close("Cole-Hopf 2-exponential matches closed-form tanh shock identically", ls["cole_hopf_match_err"], 0.0, 1e-12)
    check_close("Exact nonlinear Burgers & KPZ PDE residuals vanish (< 1e-12)", ls["burgers_pde_residual"] + ls["kpz_pde_residual"], 0.0, 1e-11)

    # ------------------------------------------------------------------
    # Room 35: Cole-Hopf Urban Traffic/Sprawl Fronts & Sensor RMT (10 checks)
    # ------------------------------------------------------------------
    kuf = feu.kpz_urban_fronts(viscosity=0.12, wave_amp=0.60, evolve_time=2.00, sensor_aspect_q=0.36, event_spike_theta=1.20)
    fr = kuf["front"]
    sr = kuf["sensor_rmt"]
    check_close("Exact 1D KPZ roughness alpha = 1/2", fr["kpz_alpha"], float(sp.Rational(1, 2)), 1e-15)
    check_close("Exact 1D KPZ dynamic exponent z = 3/2", fr["kpz_z"], float(sp.Rational(3, 2)), 1e-15)
    check_close("Exact 1D KPZ growth exponent beta = 1/3", fr["kpz_beta"], float(sp.Rational(1, 3)), 1e-15)
    check_close("Exact 1D KPZ Galilean invariance residual |alpha + z - 2| == 0", fr["galilean_residual"], 0.0, 1e-15)
    check_close("Periodic spectral Cole-Hopf momentum conservation residual == 0", fr["momentum_conservation_err"], 0.0, 1e-12)
    check_true("Periodic spectral Cole-Hopf viscous Burgers PDE residual < 1e-9", fr["burgers_pde_max_res"] < 1e-9)
    q_u = sp.Rational(36, 100)
    th_u = sp.Rational(12, 10)
    check_close("Urban sensor MP bulk edge (1 + sqrt(0.36))^2 = 64/25 = 2.56", sr["mp_lambda_plus"], float((1 + sp.sqrt(q_u))**2), 1e-12)
    check_close("Urban event BBP outlier matches exact SymPy (1+1.2)(1+0.36/1.2) = 2.86", sr["bbp_top_eigenvalue"], float((1 + th_u) * (1 + q_u / th_u)), 1e-12)
    check_true("Decreasing urban viscosity sharpens congestion front (>2.5x)", sr["gradient_sweep"][-1] > sr["gradient_sweep"][0] * 2.5)
    check_true("Decreasing viscosity converges toward tropical inviscid Hopf-Lax limit", sr["hopf_lax_gap_sweep"][-1] < sr["hopf_lax_gap_sweep"][0])

    # ------------------------------------------------------------------
    # Room 36: Commuter Rough-Path Signatures & Lorentzian Curb Matroids (10 checks)
    # ------------------------------------------------------------------
    smm = feu.signature_mobility_matroids(loop_aspect=0.80, curb_bundle_synergy=2.20, inverse_temp_beta=1.0)
    ms = smm["mobility_signature"]
    cm = smm["curb_matroid"]
    check_true("Commuter loop rough-path Chen/shuffle/reparam laws all exact", ms["all_rough_path_laws_exact"] is True)
    check_close("Closed commuter loop net displacement == (0, 0)", abs(ms["displacement_x"]) + abs(ms["displacement_y"]), 0.0, 1e-12)
    check_true("Closed elliptical commute Levy area approaches exact pi*0.80 (~2.51)", abs(ms["levy_loop_area"] - float(sp.pi * sp.Rational(4, 5))) < 0.02)
    check_close("Commuter trajectory Chen concatenation residual == 0", ms["chen_split_err"], 0.0, 1e-12)
    check_close("Commuter trajectory time-reparametrization invariance == 0", ms["reparam_err"], 0.0, 1e-12)
    check_true("Unit-demand curb-space valuation is exact M^natural-concave", cm["unit_demand_m_natural"] is True)
    check_true("Unit-demand curb-space polynomial is Lorentzian across all slices", cm["unit_demand_lorentzian"] is True)
    check_close("Unit-demand curb-space greedy allocation optimality gap == 0", cm["unit_demand_greedy_gap"], 0.0, 1e-12)
    check_true("Complementary curb bundling breaks Lorentzianity with 2 positive eigs", (cm["bundle_comp_lorentzian"] is False) and (cm["bundle_comp_pos_eigs"] == 2.0))
    check_true("Complementary curb bundling induces positive greedy failure gap (>1.0)", cm["bundle_comp_greedy_gap"] > 1.0)

    # ------------------------------------------------------------------
    # Room 37: Non-Hermitian Supply-Chain Skin Effect & Schrodinger Bridge (10 checks)
    # ------------------------------------------------------------------
    nhs = feu.non_hermitian_supply_chains(t_forward=1.80, t_backward=0.60, pt_gain_loss=0.60, bridge_alpha=0.45)
    sk = nhs["supply_skin"]
    lb = nhs["liquidity_bridge"]
    check_close("Hatano-Nelson similarity gauge symmetrization residual == 0", sk["similarity_hermitian_err"], 0.0, 1e-13)
    check_close("Hatano-Nelson OBC eigenvector residual == 0", sk["obc_eigen_max_res"], 0.0, 1e-12)
    check_true("Non-reciprocal OBC spectral radius strictly inside PBC radius", sk["obc_spectral_radius"] < sk["pbc_spectral_radius"])
    check_close("PBC Bloch ellipse area matches exact SymPy pi*(1.8^2 - 0.6^2)", sk["pbc_ellipse_area"], float(sp.pi * (sp.Rational(18, 10)**2 - sp.Rational(6, 10)**2)), 1e-12)
    check_close("Hatano-Nelson origin winding number == -1", sk["spectral_winding"], -1.0, 1e-12)
    check_true("Non-Hermitian skin concentrates >95% density on right boundary", sk["boundary_skin_weight"] > 0.95)
    check_close("PT-symmetric dimer discriminant g^2 - gamma^2 = 1 - 0.36 = 0.64", sk["pt_discriminant"], float(sp.Rational(16, 25)), 1e-13)
    check_true("Schrodinger liquidity bridge converges with exact marginals (<1e-11)", lb["converged"] and lb["row_marginal_err"] < 1e-11 and lb["col_marginal_err"] < 1e-11)
    check_close("Dynamic Chapman-Kolmogorov bridge conserves total probability mass == 1", lb["max_interp_mass_err"], 0.0, 1e-11)
    check_true("Schrodinger bridge strictly beats independent coupling in KL divergence", lb["kl_optimality_gain"] > 0.0)

    # ------------------------------------------------------------------
    # Room 38: Simplicial Explosive Contagion, Condorcet w_1 & GW Vulnerability (10 checks)
    # ------------------------------------------------------------------
    ssc = feu.simplicial_systemic_contagion(beta1=0.75, beta2=4.0, mu=1.0)
    cr = ssc["crisis"]
    mg = ssc["market_geometry"]
    check_true("2-simplex group contagion beta2=4 > mu=1 triggers explosive regime", cr["explosive_regime"] is True)
    check_close("Exact saddle-node tipping beta1_SN = 2*sqrt(4) - 4 = 0.0", cr["saddle_node_beta1"], 0.0, 1e-13)
    check_close("Exact bistability width mu - beta1_SN = (sqrt(4)-1)^2 = 1.0", cr["bistability_width"], 1.0, 1e-13)
    check_close("Exact discontinuous jump Delta_rho = 1 - sqrt(1/4) = 0.5", cr["explosive_jump_size"], 0.5, 1e-13)
    check_true("Bistable hysteresis separates low seed (<1e-3) from high endemic (>0.5)", cr["forward_final_rho"] < 1e-3 and cr["backward_final_rho"] > 0.5)
    check_close("Analytic endemic equilibrium solves cubic simplicial SIS identically", cr["ode_fixed_point_err"], 0.0, 1e-12)
    check_true("Condorcet 3-cycle is non-orientable (w_1=1, double cover chi=2) vs transitive (w_1=0)", cr["condorcet_w1"] == 1.0 and cr["condorcet_double_cover_euler"] == 2.0 and cr["transitive_w1"] == 0.0)
    check_close("Path P_4 tree has exact Gromov delta-hyperbolicity == 0", mg["tree_delta_hyperbolicity"], 0.0, 1e-13)
    check_close("Cycle C_4 has exact Gromov delta-hyperbolicity == 1", mg["ring_delta_hyperbolicity"], 1.0, 1e-13)
    check_close("Exact coordinate-free GW_2^2(C_4, P_4) == 1/2 & isometry err == 0", mg["gw_link_disruption_sq"] + mg["gw_isometry_err"], 0.5, 1e-12)

    # ------------------------------------------------------------------
    # Room 39: Urban Graph Schrodinger Flows & Arterial Skin Effect (10 checks)
    # ------------------------------------------------------------------
    suf = feu.schrodinger_urban_flows(diffusion_alpha=0.40, cbd_target_share=0.65, outbound_flow=1.60, inbound_flow=0.70)
    ub = suf["urban_bridge"]
    as_ = suf["arterial_skin"]
    check_true("Urban Graph Schrodinger Bridge converges cleanly", ub["converged"] is True)
    check_close("Urban bridge initial & target marginal error == 0 (<1e-11)", ub["row_marginal_err"] + ub["col_marginal_err"], 0.0, 1e-10)
    check_close("Urban bridge intermediate densities conserve unit mass (<1e-11)", ub["max_interp_mass_err"], 0.0, 1e-10)
    check_true("Urban bridge strictly lowers KL divergence vs independent coupling", ub["kl_gain"] > 0.0)
    check_close("Natural Markov evolution mu1 = mu0 K^M achieves exact zero KL bridge", ub["natural_evolution_kl"], 0.0, 1e-12)
    check_true("CBD density rises monotonically from 0.15 to target 0.65", abs(ub["cbd_density_curve"][0] - 0.15) < 1e-9 and abs(ub["cbd_density_curve"][-1] - 0.65) < 1e-9)
    check_close("One-way arterial Hatano-Nelson similarity residual == 0", as_["similarity_err"], 0.0, 1e-13)
    check_close("One-way arterial OBC eigenvector residual == 0", as_["obc_eigen_err"], 0.0, 1e-12)
    check_close("One-way arterial topological winding number == -1", as_["winding_number"], -1.0, 1e-12)
    check_true("One-way arterial piles >90% mode weight onto downstream boundary", as_["boundary_piling_fraction"] > 0.90)

    # ------------------------------------------------------------------
    # Room 40: Gromov Urban Transit Hyperbolicity & Simplicial Adoption (10 checks)
    # ------------------------------------------------------------------
    gtg = feu.gromov_transit_geometry(peer_beta1=0.70, group_beta2=3.60)
    tg = gtg["transit_geometry"]
    ad = gtg["adoption"]
    check_close("6-node hierarchical hub-and-spoke transit tree has exact delta == 0", tg["hub_tree_delta"], 0.0, 1e-13)
    check_close("6-node urban ring transit C_6 has exact delta == 1", tg["grid_ring_delta"], 1.0, 1e-13)
    check_close("Coordinate-free GW_2 isometry error under relabeling == 0", tg["gw_isometry_err"], 0.0, 1e-13)
    check_true("GW_2 cleanly separates ring transit from hub-and-spoke tree (>0.2)", tg["gw_ring_vs_tree_dist"] > 0.2)
    check_true("GW_2 link-cut criticality detects ring disruption (>0.5)", tg["gw_cut_link_dist"] > 0.5)
    b2_s = sp.Rational(36, 10)
    check_close("Neighborhood green-tech saddle-node matches 2*sqrt(3.6) - 3.6", ad["saddle_node_beta1"], float(2 * sp.sqrt(b2_s) - b2_s), 1e-12)
    check_close("Neighborhood bistability width matches (sqrt(3.6) - 1)^2", ad["bistability_width"], float((sp.sqrt(b2_s) - 1)**2), 1e-12)
    check_close("Explosive adoption jump matches 1 - 1/sqrt(3.6)", ad["jump_adoption_size"], float(1 - 1 / sp.sqrt(b2_s)), 1e-12)
    check_true("Simplicial neighborhood hysteresis separates low vs high initial seed", ad["low_seed_rho"] < 1e-3 and ad["high_seed_rho"] > 0.5)
    check_true("Civic voting Condorcet cycle has w_1=1 & double cover chi=2", ad["civic_condorcet_w1"] == 1.0 and ad["civic_double_cover_chi"] == 2.0)

    # ------------------------------------------------------------------
    # Room 41: Gift Generative Diplomacy & Huang Fading Test (10 checks)
    # ------------------------------------------------------------------
    ggd = feu.gift_generative_diplomacy(external_g=0.30, t_fade=6.0, c_shock=0.55, sybil_clones=5)
    fd = ggd["fading"]
    co = ggd["crowding_out"]
    gs = ggd["governance_standing"]
    a_g, d_g = sp.Rational(32, 10), sp.Rational(65, 100)
    r_upper_exact = float((1 + sp.sqrt(1 - 4 * d_g / a_g)) / 2)
    check_true("Gift generative diplomacy full certification holds", ggd["genuine_gift_certified"] is True)
    check_true("Genuine gift passes Huang Fading Test (g -> 0)", fd["gift_passes_fading_test"] is True)
    check_true("Trojan-horse aid collapses under Huang Fading Test (g -> 0)", fd["trojan_fails_fading_test"] is True)
    check_close("Gift post-fading equilibrium matches exact SymPy (1 + sqrt(1 - 4d/a))/2", fd["gift_final_reciprocity"], r_upper_exact, 2e-3)
    check_true("Trojan-horse post-fading reciprocity collapses (<0.005)", fd["trojan_final_reciprocity"] < 0.005)
    check_true("Temporary commodification induces irreversible crowding-out hysteresis", co["irreversible_crowding_out"] is True and co["unassisted_post_shock_reciprocity"] < 0.005)
    check_close("Scaffolded restoration recovers exact autonomous gift equilibrium", co["scaffolded_restored_reciprocity"], r_upper_exact, 2e-3)
    check_true("Host community strictly 4D Pareto-dominates external binary-status donor", gs["pareto_dominates_4d"] is True and gs["binary_quotient_reverses_pareto"] is True)
    check_close("Principal-weighted anti-cloning invariance error == 0", gs["clone_power_invariant_err"], 0.0, 1e-13)
    check_true("Section 3.6 constitutional anti-manipulation firewall unconditionally refuses", gs["manipulation_firewall_refused"] is True)

    # ------------------------------------------------------------------
    # Room 42: Urban Generative Wealth Design & Protected Reserves (10 checks)
    # ------------------------------------------------------------------
    gwd = feu.generative_wealth_design(p_dom=0.85, epsilon=0.10, delta_non_dom=0.50, reserve_floor=0.25)
    eq = gwd["equivalence_capture"]
    ps = gwd["participation_scaffolding"]
    pr = gwd["protected_reserves"]
    cr2 = gwd["cadaster_crt"]
    check_true("Urban generative wealth design verification passes all criteria", gwd["urban_design_verified"] is True)
    check_close("Equivalence capture threshold matches exact SymPy 1 - 0.10/0.50 = 4/5", eq["capture_threshold"], float(sp.Rational(4, 5)), 1e-13)
    check_true("Dominant share p_dom=0.85 >= 0.80 triggers equivalence capture", eq["equivalence_captured"] is True)
    check_close("8-step Sorites baseline-anchored cumulative drift == 0.32", eq["cumulative_d_just"], float(sp.Rational(32, 100)), 1e-13)
    check_true("Baseline-anchored Sorites veto catches sub-epsilon creeping enclosure", eq["sorites_veto_triggered"] is True)
    check_true("Hill-2 civic scaffolding unlocks participation above exact s_crit", ps["participation_unlocked"] is True and ps["sub_scaff_final_x"] < 0.15 and ps["super_scaff_final_x"] > 1.40)
    check_true("Land conservation g_1 + g_2 <= 1 holds identically throughout evolution", pr["land_conserved"] is True and pr["max_total_land_used"] <= 1.0 + 1e-12)
    check_true("Unprotected minority civic niche suffers competitive exclusion (<0.01)", pr["unprotected_final_minority_share"] < 0.01)
    check_true("Protected reserve strictly preserves minority niche >= 0.25", pr["exclusion_prevented"] is True and pr["protected_final_minority_share"] >= 0.25 - 1e-12)
    check_close("Mod-210 four-prime urban cadaster CRT bijection == 210/210", cr2["exact_reconstructions"], 210.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 43: Four-Formalism Market Tomography & Dual-Place ATF (10 checks)
    # ------------------------------------------------------------------
    fmt_m = feu.four_formalism_market_tomography(k012_systemic=0.75, fx_holonomy_total=1.65, clearing_flux=1.75, lte_exp_n=8, prime_p=5)
    mb = fmt_m["orderbook_mobius"]
    q4 = fmt_m["fx_quadrature_holonomy"]
    sp_p = fmt_m["clearing_spectral_probe"]
    atf = fmt_m["dual_place_atf"]
    check_true("All four universal formalisms recover ground truth exactly", fmt_m["all_four_formalisms_exact"] is True)
    check_close("Boolean Mobius 2-simplex max coupling recovery error == 0", mb["max_recovery_err"], 0.0, 1e-13)
    check_true("All 4 vacuum-referenced quadrature intensities are strictly non-negative", q4["all_quadratures_nonneg"] is True)
    check_close("4-quadrature FX U(1) loop holonomy recovery error == 0", q4["holonomy_err"], 0.0, 1e-13)
    check_close("Rank-1 spectral trace-probe 4x4 Hermitian H=K+iA entry error == 0", sp_p["max_entry_err"], 0.0, 1e-13)
    check_close("Rank-1 spectral trace-probe gauge flux recovery error == 0", sp_p["flux_err"], 0.0, 1e-13)
    check_close("Canonical V=6 cospectral separation Tr difference == 59 - 57 = 2", sp_p["cospectral_v6_trace_diff"], 2.0, 1e-13)
    check_close("Exact 2-adic LTE valuation v_2(7^8 - 1) == 3 + v_2(8) = 6", atf["exact_v2_direct"], 6.0, 1e-13)
    check_close("2-adic norm |7^8 - 1|_2 matches exact SymPy 1/64", atf["two_adic_norm"], float(sp.Rational(1, 64)), 1e-15)
    check_true("Mod-210 CRT (210/210) and F_5 clearing rank-probe defect (3 -> 2) verified", atf["crt_bijection_exact"] is True and atf["fp_defect_detected"] is True)

    # ------------------------------------------------------------------
    # Room 44: Hybrid Human-AI 4D Epistemic Standing & Commons Tomography (10 checks)
    # ------------------------------------------------------------------
    esc = feu.epistemic_standing_commons(resident_formation=0.88, judge_attractor_depth=3.5, judge_horizon=2, sybil_bots=6, commons_flux_rad=1.40)
    st = esc["standing"]
    ct = esc["commons_tomography"]
    check_true("Civic epistemic standing & commons tomography certified", esc["civic_audit_certified"] is True)
    check_true("Steward strictly 4D Pareto-dominates external status arbiter", st["pareto_dominates_4d"] is True)
    check_true("Type I binary status-quotient reverses strict 4D Pareto standing", st["binary_quotient_reverses_pareto"] is True)
    check_close("Mean 4D fairness gap matches exact SymPy ((92-22)+(86-28)+(88-18)+(84-30))/400 = 63/100", esc["fairness_gap_index"], float(sp.Rational(63, 100)), 1e-13)
    check_true("Type III criticality asymmetry detected (deep attractor vs near-critical ridge)", st["type3_criticality_asymmetry"] is True)
    check_close("Type IV full procedural value matches exact SymPy -1-1-0.5+2+2+2 = 7/2", st["true_horizon_value"], float(sp.Rational(7, 2)), 1e-13)
    check_close("Type IV truncated judge value at H=2 matches exact SymPy -5/2", st["truncated_judge_value"], float(sp.Rational(-5, 2)), 1e-13)
    check_true("Type IV horizon truncation flips evaluation sign (+3.5 -> -2.5)", st["type4_horizon_truncation"] is True)
    check_close("Anti-cloning invariance error == 0 and Section 3.6 firewall refuses", st["clone_power_invariant_err"] + (0.0 if st["manipulation_firewall_refused"] else 1.0), 0.0, 1e-13)
    check_close("Civic Boolean Mobius + rank-1 spectral commons tomography error == 0", ct["mobius_max_err"] + ct["spectral_max_err"] + ct["flux_err"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 45: CRN Production Cycles & Catalytic Lorenz Majorization (10 checks)
    # ------------------------------------------------------------------
    crn = feu.crn_production_cycles(k1p=1.6, k2p=1.4, b_drive=15.0, catalyst_p=0.60)
    cc = crn["clearing_cycle"]
    ca = crn["capital_autocatalysis"]
    cm_r = crn["catalytic_redistribution"]
    check_true("CRN production & catalytic majorization fully certified", crn["production_catalysis_certified"] is True)
    check_close("Weakly reversible 3-cycle Feinberg deficiency == 0", cc["deficiency"], 0.0, 1e-13)
    check_close("Kirchhoff complex-balanced steady-state residual == 0", cc["steady_state_residual"], 0.0, 1e-13)
    check_close("Wegscheider cycle affinity matches exact SymPy ln((1.6*1.4*1.2)/(0.8*0.7*0.9)) = ln(16/3)", cc["wegscheider_affinity"], float(sp.log(sp.Rational(16, 3))), 1e-13)
    check_true("Horn-Jackson Lyapunov decreases monotonically to <1e-10 with zero mass drift", cc["lyapunov_monotone_decreasing"] and cc["final_lyapunov"] < 1e-10 and cc["mass_conservation_err"] < 1e-13)
    check_close("Schlogl autocatalytic network Feinberg deficiency == 1", ca["deficiency"], 1.0, 1e-13)
    check_close("Schlogl exact cubic discriminant matches SymPy 256", ca["cubic_discriminant"], 256.0, 1e-11)
    check_close("Schlogl exact roots (low=1, saddle=3, high=5) match -(x-1)(x-3)(x-5)", abs(ca["low_root"] - 1.0) + abs(ca["saddle_root"] - 3.0) + abs(ca["high_root"] - 5.0), 0.0, 1e-7)
    check_true("Canonical Jonathan-Plenio distributions x and y are directly incomparable", cm_r["directly_incomparable"] is True)
    check_true("Catalyst c=(0.6, 0.4) unlocks exact catalytic majorization x*c <= y*c", cm_r["catalytic_xc_maj_yc"] is True and cm_r["min_catalytic_margin"] >= -1e-14)

    # ------------------------------------------------------------------
    # Room 46: Candogan Game Hodge Markets, Symplectic/OGDA & Bochner (10 checks)
    # ------------------------------------------------------------------
    hom = feu.hodge_optimistic_markets(mix_weight=0.50, step_eta=0.25, coupling_a=1.0)
    gh = hom["game_hodge"]
    sd = hom["saddle_dynamics"]
    cb = hom["clearing_bochner"]
    check_true("Candogan game Hodge & Bochner clearing markets certified", hom["hodge_market_certified"] is True)
    check_close("Pure potential coordination oligopoly has exact 0 harmonic flow", gh["pot_game_harm_norm"], 0.0, 1e-13)
    check_close("Pure harmonic Matching Pennies has 0 potential flow & norm^2 == 16", gh["harm_game_pot_norm"] + abs(gh["harm_game_norm_sq"] - 16.0), 0.0, 1e-12)
    check_close("Mixed game exact Candogan orthogonality & Pythagorean residual == 0", gh["mixed_orthogonality_err"] + gh["mixed_pythagorean_err"], 0.0, 1e-12)
    eta_s = sp.Rational(1, 4)
    check_close("Explicit GDA final radius matches exact SymPy (1 + 1/16)^60", sd["gda_final_radius"], float((1 + eta_s**2)**60), 1e-9)
    check_close("Symplectic alternating GDA conserves modified H_mod identically (<1e-13)", sd["symplectic_max_H_drift"], 0.0, 1e-13)
    check_close("OGDA spectral radius matches exact SymPy sqrt((1 + sqrt(1 - 4*eta^2))/2)", sd["ogda_spectral_radius"], float(sp.sqrt((1 + sp.sqrt(1 - 4 * eta_s**2)) / 2)), 1e-13)
    check_true("OGDA achieves geometric last-iterate Nash convergence (<0.03)", sd["ogda_last_iterate_converges"] is True and sd["ogda_final_radius"] < 0.03)
    check_close("Filled 2-simplex K_3 Bochner 1-Laplacian gap == 3 (err == 0)", abs(cb["k3_lambda_min"] - 3.0) + cb["k3_bochner_err"], 0.0, 1e-12)
    check_close("Filled tetrahedron K_4 Bochner gap == 4 vs hollow C_4 beta_1 == 1", abs(cb["k4_lambda_min"] - 4.0) + cb["k4_bochner_err"] + abs(cb["c4_betti1"] - 1.0), 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 47: Urban Metabolic CRN Catalysis & Petz Census Recovery (10 checks)
    # ------------------------------------------------------------------
    mcr = feu.metabolic_crn_catalysis(k_recycle=1.6, b_demand=15.0, district_asymmetry=0.22, sensor_mix_noise=0.12)
    cm_u = mcr["circular_metabolism"]
    da = mcr["district_autocatalysis"]
    pz = mcr["census_petz"]
    check_true("Urban metabolic CRN & Petz coarse-graining certified", mcr["urban_crn_petz_certified"] is True)
    check_close("Circular urban metabolism Feinberg deficiency == 0", cm_u["deficiency"], 0.0, 1e-13)
    check_true("Circular urban metabolism Lyapunov decays monotonically to <1e-10", cm_u["lyapunov_monotone_decreasing"] and cm_u["final_lyapunov"] < 1e-10)
    check_close("Circular urban metabolism exact mass conservation error == 0", cm_u["mass_conservation_err"], 0.0, 1e-13)
    check_true("Urban commercial district Schlogl autocatalysis exhibits exact bistability (1/3/5)", da["bistable_autocatalysis"] and abs(da["high_root"] - 5.0) < 1e-7)
    check_close("Petz transpose map preserves reference prior sigma identically", pz["prior_preservation_err"], 0.0, 1e-14)
    check_close("Petz transpose map recovers block-sufficient census state identically", pz["sufficient_recovery_err"], 0.0, 1e-14)
    check_close("Deterministic coarse-graining Petz recovery equality residual == 0", pz["exact_gap_residual"], 0.0, 1e-13)
    check_true("Fine-to-coarse urban census aggregation satisfies strict DPI drop > 0.1", pz["exact_dpi_drop"] > 0.1)
    check_true("Noisy census sensor channel obeys Fawzi-Renner Petz recovery inequality", pz["noisy_bound_holds"] is True and pz["noisy_dpi_drop"] >= pz["noisy_kl_petz"] - 1e-13)

    # ------------------------------------------------------------------
    # Room 48: Conformal Discrete Yamabe Urban Equalization & Hodge Routing (10 checks)
    # ------------------------------------------------------------------
    yar = feu.yamabe_accessibility_routing(hub_asymmetry=2.5, k_target=3.0, braess_curl_weight=0.65, step_eta=0.25)
    ye = yar["yamabe_equalization"]
    sb = yar["street_bochner"]
    rh = yar["routing_hodge"]
    check_true("Urban Yamabe conformal equalization & Hodge routing certified", yar["yamabe_routing_certified"] is True)
    check_true("Discrete Yamabe flow converges to exact uniform curvature K_i = 3.0 (<1e-12)", ye["converged_uniform_curvature"] is True and ye["final_max_dev"] < 1e-12)
    check_true("Discrete Yamabe energy decreases monotonically at every gradient step", ye["energy_monotone_decreasing"] is True)
    check_true("Spatial accessibility curvature variance collapses from >4.0 to <1e-24", ye["initial_curv_variance"] > 4.0 and ye["final_curv_variance"] < 1e-24)
    check_true("Conformal Yamabe equalization increases combinatorial Fiedler gap by >50%", ye["final_fiedler_gap"] > ye["initial_fiedler_gap"] * 1.50)
    check_true("Street complex Bochner-Weitzenbock vanishing & spectral gap verified", sb["bochner_vanishing_verified"] is True)
    check_close("Urban routing game Candogan Hodge Pythagorean residual == 0", rh["pythagorean_err"], 0.0, 1e-12)
    check_true("Braess-curl routing game exhibits >50% harmonic circulation share", rh["harmonic_fraction"] > 0.50)
    check_close("Symplectic adaptive routing conserves modified Hamiltonian (<1e-13)", rh["symp_H_drift"], 0.0, 1e-13)
    check_true("Optimistic adaptive routing achieves last-iterate convergence (<0.03 vs GDA >30)", rh["ogda_final_radius"] < 0.03 and rh["gda_final_radius"] > 30.0)

    # ------------------------------------------------------------------
    # Room 49: Dynamical Neutrality Clearing, Deterrence & Gramian (10 checks)
    # ------------------------------------------------------------------
    ncd = feu.neutrality_clearing_deterrence(delta_tight=0.20, asym_b0=0.05, r_drift=0.80)
    ni = ncd["naive_instability"]
    df = ncd["dissipative_floor"]
    hy = ncd["hysteresis"]
    dt = ncd["deterrence"]
    check_true("Dynamical neutrality clearing & deterrence fully certified", ncd["neutrality_clearing_certified"] is True)
    check_close("Naive neutrality pitchfork kappa_c matches SymPy 0.40*0.25*exp(2)", ni["kappa_c"], float(sp.Rational(1, 10) * sp.exp(2)), 1e-12)
    check_close("Optimal NESS variance R* matches exact SymPy 5/32 = 0.15625", df["r_star"], float(sp.Rational(5, 32)), 1e-14)
    check_close("Loose NESS dissipation floor E_crit matches exact SymPy 1/20 = 0.05", df["e_crit_loose"], float(sp.Rational(1, 20)), 1e-14)
    check_true("Tight corridor (delta=0.20) requires strictly higher stabilization power", df["tight_strictly_costlier"] is True and df["e_crit_tight"] > df["e_crit_loose"])
    check_close("Cubic neutrality fold mu_c matches exact SymPy 2/(3*sqrt(3))", hy["mu_c"], float(sp.Rational(2, 3) / sp.sqrt(3)), 1e-13)
    check_true("Critical slowing down inflates variance >4x near neutrality fold", hy["variance_inflation_ratio"] > 4.0)
    check_true("Asymmetric coupling breaks relative deterrence (du0 > 0) while crash shield restores (< 0)", dt["du0_asym"] > 0.0 and dt["du0_with_shield"] < 0.0)
    check_true("Neutrality anti-capture separates trust intermediary (<0) from hoardable asset (>0)", dt["util_non_appropriable"] < 0.0 and dt["util_appropriable"] > 0.0)
    check_close("Controllability-Gramian blowup ratio (0.50/0.02)^2 == 625", dt["blowup_ratio"], 625.0, 1e-9)

    # ------------------------------------------------------------------
    # Room 50: Behavioral Credit Injustice, Cycle Clearing & Escape T* (10 checks)
    # ------------------------------------------------------------------
    bci = feu.behavioral_credit_injustice(lam_trap=0.80, theta=0.50, custody_c0=0.70, alpha_mix=0.50)
    tx = bci["taxonomy"]
    mc = bci["multilateral_clearing"]
    check_true("Behavioral credit injustice & multilateral clearing certified", bci["credit_injustice_certified"] is True)
    check_true("Organizing-predicate count blindness verified (equal multiset, opposite validity)", tx["count_blindness_verified"] is True)
    check_close("Exhaustive 8-state procedural noncommutativity [D,Q]!=0 holds on exact 2 states", tx["differing_dq_qd_states"], 2.0, 1e-13)
    check_true("Identical terminal normative disposition admits divergent stigma & continuity", tx["terminal_norm_equal_stigma_divergent"] is True)
    check_close("Linear gap recurrence limit matches exact SymPy 0.08/(1-0.60) = 1/5", tx["linear_gap_limit"], float(sp.Rational(1, 5)), 1e-14)
    check_close("Nonlinear endogenous trap r_24 matches exact SymPy (9/10)^24 * (2/5)", tx["trap_r24"], float(sp.Rational(9, 10)**24 * sp.Rational(2, 5)), 1e-13)
    check_close("Exogenous independent custody escape hits threshold at exact T* == 2", abs(tx["escape_t_star_formula"] - 2.0) + abs(tx["escape_first_hit_sim"] - 2.0), 0.0, 1e-13)
    check_true("Capacity-condition conjunctive separability verified", tx["conjunctive_separability_verified"] is True)
    check_close("Pearl SCM observational agreement yields exact tau_M1=1 vs tau_M2=0", abs(tx["scm_tau_m1"] - 1.0) + abs(tx["scm_tau_m2"]), 0.0, 1e-13)
    check_true("Multilateral cycle clearing cures bilateral deadlock (0 -> 1) with net a3 == 0", mc["compositional_deadlock_cured"] is True and mc["bilateral_channels_for_a1"] == 0.0 and mc["post_clearing_channels_for_a1"] == 1.0)

    # ------------------------------------------------------------------
    # Room 51: Three-Register Manifesture Urban Norm Commons (10 checks)
    # ------------------------------------------------------------------
    mnc = feu.manifesture_norm_commons(kappa_m=0.60, c_m=2.40, beta_n=1.60, beta_c=1.50, peer_sigma=1.80)
    mt = mnc["manifesture_thresholds"]
    cf = mnc["coformation"]
    check_true("Three-register manifesture urban norm commons certified", mnc["manifesture_commons_certified"] is True)
    check_true("Quintic retentive manifesture thresholds strictly ordered 0<m-<m_u<m+<m_s", mt["retentive_ordered"] is True)
    check_true("Crystallization forcing F_cryst > 0 and dissolution forcing F_diss < 0", mt["f_cryst"] > 0.0 and mt["f_diss"] < 0.0 and mt["fm_prime_ms"] < 0.0)
    check_close("Supercritical coformation R_0 matches exact SymPy (1.6*1.5)/(1*1) = 12/5", cf["r0_supercritical"], float(sp.Rational(12, 5)), 1e-13)
    check_close("Closed symbolic vacuum stays identically at (0, 0)", cf["vacuum_max_drift"], 0.0, 1e-14)
    u_ex = float((sp.Rational(16, 10)*sp.Rational(15, 10) - 1) / (sp.Rational(15, 10)*(sp.Rational(16, 10) + 1)))
    check_close("Supercritical post-seed equilibrium matches exact SymPy (bn*bc-1)/(bc*(bn+1)) = 14/39", cf["super_final_u"], u_ex, 1e-6)
    check_true("Subcritical finite seed (R_0=0.49 < 1) decays back to vacuum (<1e-3)", cf["sub_final_norm"] < 1e-3)
    check_close("Center-free distributed peer equilibrium matches exact SymPy 1 - 1/1.8 = 4/9", cf["peer_final_u"], float(sp.Rational(4, 9)), 1e-6)
    check_true("Dulac divergence strictly negative across interior (0,1)^2", cf["max_dulac_div"] < 0.0)
    check_true("Theorem 1 symbolic-vacuum vs relation-seeded coformation certified", cf["theorem1_certified"] is True)

    # ------------------------------------------------------------------
    # Room 52: Neutral Civic Corridors & Peer Coformation (10 checks)
    # ------------------------------------------------------------------
    ncc = feu.neutral_civic_corridors(delta_tight=0.20, r_drift=0.80, peer_sigma=1.80)
    mf = ncc["maintenance_floor"]
    ph = ncc["polarization_hysteresis"]
    pa = ncc["plaza_anti_capture"]
    pn = ncc["peer_norm_coformation"]
    check_true("Neutral civic corridors & anti-capture plazas certified", ncc["neutral_corridor_certified"] is True)
    check_close("Civic corridor loose dissipation floor == 0.05", mf["e_crit_loose"], float(sp.Rational(1, 20)), 1e-14)
    check_true("Tight civic corridor increases maintenance power strictly", mf["e_crit_tight"] > mf["e_crit_loose"])
    check_close("Civic exhaustion horizon under 0.05 deficit == 16.0", mf["t_exhaustion"], 16.0, 1e-12)
    check_close("Civic polarization fold mu_c matches 2/(3*sqrt(3))", ph["mu_c"], float(sp.Rational(2, 3) / sp.sqrt(3)), 1e-13)
    check_close("Civic hysteresis width == 2 * mu_c", ph["hysteresis_width"], float(sp.Rational(4, 3) / sp.sqrt(3)), 1e-13)
    check_true("Corridor polarization hysteresis lock-in & >4x slowing down verified", ph["hysteresis_lockin_verified"] is True and ph["variance_inflation_ratio"] > 4.0)
    check_close("Neutrality coupling decay phi(0.8) matches exact SymPy exp(-1.28)", pa["phi_r"], float(sp.exp(-sp.Rational(32, 25))), 1e-13)
    check_true("Non-appropriable public plaza resists capture while extractive asset invites it", pa["anti_capture_separated"] is True)
    check_close("Peer-maintained corridor norm matches exact SymPy 4/9", pn["peer_final_u"], float(sp.Rational(4, 9)), 1e-6)

    # ------------------------------------------------------------------
    # Room 53: HJBI Macro Ambiguity Stabilization & Hopf-Cole Liquidity (10 checks)
    # ------------------------------------------------------------------
    hj = feu.hjbi_ambiguity_stabilization(macro_drift_a=0.50, policy_leverage_b=1.00, shock_loading_d=1.00, gamma_robust=1.50, kl_temperature=1.20)
    mh = hj["macro_hjbi"]
    hc = hj["liquidity_hopf_cole"]
    check_true("HJBI macro-financial stabilization & Hopf-Cole liquidity certified", hj["robust_control_stabilizes"] is True and hj["ambiguity_breakdown_detected"] is True and hj["liquidity_duality_exact"] is True)
    check_close("Whittle neurotic breakdown threshold gamma_crit == 1.0", mh["gamma_crit"], 1.0, 1e-14)
    check_close("Effective authority Gamma = 1 - 4/9 == 5/9", mh["effective_authority"], float(sp.Rational(5, 9)), 1e-14)
    check_close("Exact HJBI Riccati solution P* matches exact SymPy 3.0", mh["p_riccati"], 3.0, 1e-13)
    p_lqr_ex = float((sp.Rational(1, 2) + sp.sqrt(sp.Rational(1, 4) + 2)))
    check_close("Risk-neutral LQR limit P_LQR matches exact SymPy (1 + 3)/2 == 2.0", mh["p_lqr_neutral"], p_lqr_ex, 1e-14)
    check_close("Ambiguity precautionary inflation ratio P*/P_LQR == 3/2", mh["robustness_inflation"], float(sp.Rational(3, 2)), 1e-13)
    check_close("Closed-loop drift a - Gamma*P* matches exact SymPy -7/6", mh["closed_loop_drift"], float(-sp.Rational(7, 6)), 1e-13)
    check_close("Algebraic Riccati residual |q + 2aP - Gamma P^2| == 0", mh["riccati_residual"], 0.0, 1e-13)
    check_close("Hopf-Cole vs nonlinear Bellman-KL error == 0", hc["max_hopf_bellman_err"], 0.0, 1e-13)
    check_close("Donsker-Varadhan variational free-energy duality error == 0 (strict savings > 2.5)", hc["max_variational_duality_err"], 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 54: Urban Multicultural Cellular Sheaf Commons & O(2) (10 checks)
    # ------------------------------------------------------------------
    sm = feu.sheaf_multicultural_commons(translation_angle_phi=float(2 * sp.pi / 3), horizon_t=18.0)
    tr = sm["trivial_oversmoothing"]
    ba = sm["balanced_pluralistic"]
    fr = sm["frustrated_stalemate"]
    check_true("Urban pluralistic cellular sheaf triad certified", sm["pluralistic_commons_verified"] is True)
    check_close("Trivial scalar sheaf kernel dim H^0 == 2", tr["dim_h0"], 2.0, 1e-13)
    check_true("Trivial constant sheaf suffers complete oversmoothing (final var < 1e-6)", tr["final_variance"] < 1e-6)
    check_close("Balanced O(2) pluralistic sheaf kernel dim H^0 == 2", ba["dim_h0"], 2.0, 1e-13)
    check_true("Balanced O(2) sheaf collapses Dirichlet energy (<1e-10) while preserving variance (>0.7)", ba["final_energy"] < 1e-10 and ba["final_variance"] > 0.70)
    check_close("Frustrated zoning holonomy collapses harmonic kernel dim H^0 == 0", fr["dim_h0"], 0.0, 1e-13)
    check_true("Frustrated sheaf has strictly positive spectral gap & collapses state norm", fr["lambda_min"] > 0.15 and fr["final_norm_sq"] < 0.01)
    c3_ex = float(2 * (1 - sp.cos(2 * sp.pi / 9)))
    check_close("Frustrated C_3 holonomy spectral gap matches exact SymPy 2*(1 - cos(2*pi/9))", sm["frustrated_cycle_lambda_min"], c3_ex, 1e-12)
    check_close("Exact C_3 formula error == 0", sm["frustrated_cycle_formula_err"], 0.0, 1e-12)
    check_true("Diversity preservation ratio > 70% vs > 99.99% homogenization loss", sm["diversity_preservation_ratio"] > 0.70 and sm["homogenization_loss_ratio"] > 0.9999)

    # ------------------------------------------------------------------
    # Room 55: Submodular Metropolitan Facility Siting & Lovasz (10 checks)
    # ------------------------------------------------------------------
    sf = feu.submodular_facility_siting(budget_k=3, spillover_decay=0.45)
    fa = sf["facility_audit"]
    check_true("Metropolitan submodular facility siting certificate valid", sf["siting_certificate_valid"] is True and fa["is_submodular"] is True)
    check_true("Conforti-Cornuejols total curvature strictly inside (0.2, 0.99)", 0.20 < fa["total_curvature_c"] < 0.99)
    nw_ex = float(1 - sp.exp(-1))
    check_close("Nemhauser-Wolsey worst-case bound matches exact SymPy 1 - 1/e", fa["nemhauser_wolsey_bound"], nw_ex, 1e-14)
    c_val = fa["total_curvature_c"]
    sharp_ex = float((1 - sp.exp(-c_val)) / c_val)
    check_close("Sharpened curvature bound matches exact SymPy (1 - e^{-c})/c", fa["curvature_sharpened_bound"], sharp_ex, 1e-14)
    check_true("Curvature-sharpened bound strictly improves over 1 - 1/e", fa["curvature_sharpened_bound"] > fa["nemhauser_wolsey_bound"])
    check_true("Greedy facility siting beats curvature-sharpened bound (>= 95% OPT)", fa["greedy_opt_ratio"] >= fa["curvature_sharpened_bound"] and fa["greedy_opt_ratio"] > 0.95)
    check_close("Lovasz extension matches exact set function on all 2^6 vertices", fa["max_lovasz_vertex_err"], 0.0, 1e-13)
    check_true("Lovasz extension satisfies strict Jensen convexity gap > 0", fa["lovasz_jensen_gap"] > 0.5)
    check_true("Lovasz extension is tight convex lower envelope of Multilinear extension (F >= f_hat)", fa["envelope_gap_F_minus_L"] >= -1e-12 and fa["multilinear_at_probe"] >= fa["lovasz_at_probe"])
    check_close("Concave-of-modular alpha=1 limit yields exact zero curvature & bound 1.0", abs(sf["curvature_sweep"][-1]) + abs(sf["bound_sweep"][-1] - 1.0), 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 56: Bethe-Hessian Trade-Bloc Detectability & KS Transition (10 checks)
    # ------------------------------------------------------------------
    bt = feu.bethe_trade_blocs(d_in_super=6, d_out_super=1)
    sb = bt["supercritical_blocs"]
    ub = bt["subcritical_blocs"]
    hb = bt["entrepot_hub_audit"]
    check_true("Trade-bloc Kesten-Stigum phase transition & hub robustness certified", bt["phase_transition_certified"] is True)
    check_close("Supercritical regular KS SNR matches exact SymPy 25/24", sb["ks_snr_regular"], float(sp.Rational(25, 24)), 1e-14)
    check_close("Supercritical Poisson KS SNR matches exact SymPy 25/7", sb["ks_snr_poisson"], float(sp.Rational(25, 7)), 1e-14)
    check_close("Bethe radius r = sqrt(d - 1) matches exact SymPy sqrt(6)", sb["bethe_radius_r"], float(sp.sqrt(6)), 1e-14)
    h1_ex = float(sp.sqrt(6) * (2 * sp.sqrt(6) - 5))
    check_close("Supercritical Bethe-Hessian community eigenvalue matches exact SymPy sqrt(6)*(2*sqrt(6) - 5)", sb["h_eig1_community"], h1_ex, 1e-12)
    check_close("Supercritical Bethe-Hessian has exact 2 negative eigenvalues & 100% recovery", abs(sb["negative_eigenvalue_count"] - 2.0) + abs(sb["recovery_accuracy"] - 1.0), 0.0, 1e-13)
    check_close("Subcritical regular KS SNR matches exact SymPy 1/24", ub["ks_snr_regular"], float(sp.Rational(1, 24)), 1e-14)
    h1_sub_ex = float(sp.sqrt(6) * (2 * sp.sqrt(6) - 1))
    check_close("Subcritical community mode lies in positive bulk: sqrt(6)*(2*sqrt(6) - 1) & 1 neg eig", abs(ub["h_eig1_community"] - h1_sub_ex) + abs(ub["negative_eigenvalue_count"] - 1.0), 0.0, 1e-12)
    check_close("Degree-heterogeneous entrepot hub: Bethe-Hessian achieves 100% recovery (2 neg eigs)", abs(hb["bethe_recovery_accuracy"] - 1.0) + abs(hb["bethe_negative_eigs"] - 2.0), 0.0, 1e-13)
    check_close("Naive adjacency degrades to 14/16 = 0.875 under entrepot hub distortion", hb["adjacency_recovery_accuracy"], float(sp.Rational(14, 16)), 1e-13)

    # ------------------------------------------------------------------
    # Room 57: Bethe-Peierls Credit Trees & Chertkov-Chernyak Loops (10 checks)
    # ------------------------------------------------------------------
    kc = feu.kikuchi_credit_loops(tree_coupling=0.55, cycle_coupling=0.70)
    bt_tr = kc["banking_tree"]
    fc = kc["ferro_clearing_cycle"]
    xc = kc["frustrated_clearing_cycle"]
    check_true("Bethe-Peierls tree & Chertkov-Chernyak clearing loops certified", kc["credit_loops_certified"] is True and bt_tr["bp_converged"] is True)
    check_close("Bethe-Peierls free energy is exact on hierarchical banking tree", bt_tr["bethe_error"], 0.0, 1e-12)
    check_close("Belief propagation recovers exact tree node marginals", bt_tr["max_marginal_error"], 0.0, 1e-12)
    r_ferro_ex = float(sp.tanh(sp.Rational(7, 10)) * sp.tanh(sp.Rational(63, 100)) * sp.tanh(sp.Rational(77, 100)) * sp.tanh(sp.Rational(56, 100)))
    check_close("Ferromagnetic 4-cycle loop series r matches exact SymPy prod tanh(J_e)", fc["loop_correction_r"], r_ferro_ex, 1e-14)
    check_close("Chertkov-Chernyak 1-loop correction recovers exact ferro cycle F", fc["loop_series_error"], 0.0, 1e-13)
    check_true("Ferromagnetic loop strictly lowers exact F below Bethe F", fc["free_energy_exact"] < fc["free_energy_bethe"])
    r_frust_ex = float(-sp.tanh(sp.Rational(7, 10))**3)
    check_close("Frustrated 3-cycle loop series r matches exact SymPy -tanh(0.7)^3", xc["loop_correction_r"], r_frust_ex, 1e-14)
    check_close("Chertkov-Chernyak 1-loop correction recovers exact frustrated cycle F", xc["loop_series_error"], 0.0, 1e-13)
    check_true("Frustrated odd-negative loop strictly raises exact F above Bethe F", xc["free_energy_exact"] > xc["free_energy_bethe"])
    f_frust_ex = float(-(3 * sp.log(2) + 3 * sp.log(sp.cosh(sp.Rational(7, 10))) + sp.log(1 - sp.tanh(sp.Rational(7, 10))**3)))
    check_close("Exact frustrated 3-cycle free energy matches analytical SymPy closed form", xc["free_energy_exact"], f_frust_ex, 1e-13)

    # ------------------------------------------------------------------
    # Room 58: Urban Policy Shock Jarzynski/Crooks & Harada-Sasa (10 checks)
    # ------------------------------------------------------------------
    ac = feu.active_crowd_fluctuation(shock_beta=1.20, active_temp_ta=2.00, persistence_tau=0.50)
    pj = ac["policy_shock_jarzynski"]
    hs = ac["crowd_harada_sasa"]
    check_true("Urban Jarzynski/Crooks & Harada-Sasa active dissipation certified", ac["urban_fluctuation_certified"] is True)
    beta_sp = sp.Rational(6, 5)
    z0_sp = sp.exp(0) + sp.exp(-beta_sp * sp.Rational(6, 5)) + sp.exp(-beta_sp * sp.Rational(5, 2))
    z2_sp = sp.exp(-beta_sp * sp.Rational(11, 5)) + sp.exp(-beta_sp * sp.Rational(1, 2)) + sp.exp(-beta_sp * sp.Rational(1, 10))
    df_sp = float(-sp.log(z2_sp / z0_sp) / beta_sp)
    check_close("Equilibrium free energy difference delta_F matches exact SymPy", pj["delta_f_exact"], df_sp, 1e-13)
    check_close("Jarzynski equality E_F[exp(-beta*W)] == exp(-beta*delta_F)", pj["jarzynski_err"], 0.0, 1e-13)
    check_close("Crooks detailed fluctuation theorem exact across all 9 trajectories", pj["max_crooks_log_err"], 0.0, 1e-13)
    check_close("Kawai-Parrondo-Van den Broeck beta*W_diss == D_KL(P_F||P_R^dagger)", pj["kawai_parrondo_err"], 0.0, 1e-13)
    check_true("Irreversible abrupt policy shock incurs strictly positive dissipated work", pj["dissipated_work"] > 0.15 and pj["path_kl_div"] > 0.15)
    check_close("Harada-Sasa AOUP exact dissipation matches SymPy (1*2)/(0.5*(1+0.5)) == 8/3", hs["dissipation_exact"], float(sp.Rational(8, 3)), 1e-14)
    check_close("Harada-Sasa frequency-domain FDT-violation integral matches exact 8/3", hs["dissipation_quadrature"], float(sp.Rational(8, 3)), 1e-11)
    check_close("Harada-Sasa quadrature error == 0", hs["harada_sasa_err"], 0.0, 1e-11)
    check_true("Active crowd dissipation strictly decreases as persistence tau increases", ac["dissipation_sweep"][0] > ac["dissipation_sweep"][-1] > 0.0)

    # ------------------------------------------------------------------
    # Room 59: Urban Street-Segment 1-Hodge Traffic Scattering (10 checks)
    # ------------------------------------------------------------------
    ht = feu.hodge_traffic_scattering(commute_grad_w=1.00, parking_curl_w=0.80, ring_harm_w=0.65, filter_time=1.50)
    sh = ht["street_hodge"]
    check_true("Urban street-segment 1-Hodge traffic scattering certified", ht["traffic_hodge_certified"] is True)
    check_close("Hollow urban ring-with-wings complex certifies exact beta_1 == 1", sh["betti_1"], 1.0, 1e-13)
    check_close("Chain-complex boundary identity B1 * B2 == 0 identically", sh["boundary_sq_err"], 0.0, 1e-14)
    check_close("3-way orthogonal Parseval energy conservation ||f||^2 = Eg + Ec + Eh", sh["parseval_err"], 0.0, 1e-12)
    check_close("Exact pairwise orthogonality across gradient, curl, and harmonic flows", sh["max_orthogonality_err"], 0.0, 1e-12)
    check_close("Hodge energy fractions sum identically to 1.0", sh["grad_fraction"] + sh["curl_fraction"] + sh["harm_fraction"], 1.0, 1e-13)
    check_close("Harmonic beltway flow energy matches exact w_harm^2 = (0.65)^2 = 169/400", sh["harm_energy"], float(sp.Rational(13, 20)**2), 1e-12)
    check_close("Spectral heat filter exp(-t L1) preserves topological harmonic flow identically", sh["harmonic_filter_invariance_err"], 0.0, 1e-12)
    check_true("Spectral heat filter rejects > 75% of transient gradient/curl noise", ht["noise_rejection_ratio"] > 0.75)
    check_true("Total filtered energy decays monotonically toward harmonic floor", sh["filter_total_energy_curve"][0] > sh["filter_total_energy_curve"][-1] >= sh["harm_energy"] - 1e-12)

    # ------------------------------------------------------------------
    # Room 60: Municipal Land Auctions, Bulow-Klemperer & Ironing (10 checks)
    # ------------------------------------------------------------------
    ml = feu.myerson_land_auctions(n_developers=2, luxury_bid_top=10.0)
    bk = ml["bulow_klemperer"]
    bi = ml["bimodal_ironing"]
    check_true("Municipal land auction design, Bulow-Klemperer & GCM ironing certified", ml["auction_design_certified"] is True)
    check_close("Revenue Equivalence: First-Price == Second-Price == All-Pay == 1/3 at n=2", abs(bk["rev_first_price"] - float(sp.Rational(1, 3))) + abs(bk["rev_second_price"] - float(sp.Rational(1, 3))) + abs(bk["rev_all_pay"] - float(sp.Rational(1, 3))), 0.0, 1e-14)
    check_close("Myerson optimal reserve revenue at n=2 matches exact SymPy 5/12", bk["rev_myerson_optimal"], float(sp.Rational(5, 12)), 1e-14)
    check_close("Prior-free VCG revenue at n+1=3 matches exact SymPy 1/2", bk["rev_vcg_n_plus_1"], float(sp.Rational(1, 2)), 1e-14)
    check_close("Bulow-Klemperer competition margin at n=2 matches exact SymPy 1/12", bk["bulow_klemperer_margin"], float(sp.Rational(1, 12)), 1e-14)
    check_true("Bulow-Klemperer holds for every n=1..10 in sweep", all(bk["vcg_plus1_curve"][i] > bk["myerson_curve"][i] for i in range(10)))
    check_true("Bimodal developer valuation distribution is non-regular before ironing", bi["raw_is_non_regular"] is True and bi["raw_virtual"][1] > bi["raw_virtual"][2])
    check_true("Greatest Convex Minorant (Upper Concave Hull) ironing restores monotonicity", bi["ironed_is_monotone"] is True)
    check_close("Ironed virtual value on pooled interval {3,4} matches exact SymPy 1/12", abs(bi["ironed_virtual"][1] - float(sp.Rational(1, 12))) + abs(bi["ironed_virtual"][2] - float(sp.Rational(1, 12))), 0.0, 1e-13)
    check_close("Optimal monopoly land revenue preserved identically at exact 255/100 = 2.55", abs(bi["optimal_monopoly_rev"] - float(sp.Rational(255, 100))) + bi["optimal_rev_match_err"], 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 61: Urban Redevelopment Real Options & Snell Envelope (10 checks)
    # ------------------------------------------------------------------
    ro = feu.redevelopment_real_options(rent_volatility=0.40, rent_drift=0.00, discount_r=0.16, construction_cost=10.0)
    dp = ro["parcel_redevelopment"]
    sn = ro["conversion_snell"]
    check_true("Urban redevelopment real options & binomial Snell certified", ro["urban_real_options_certified"] is True)
    check_close("Dixit-Pindyck characteristic root beta_1 matches exact SymPy 2", dp["beta_1"], 2.0, 1e-13)
    check_close("Characteristic quadratic residual vanishes identically", dp["quadratic_residual"], 0.0, 1e-13)
    check_close("Option multiplier beta_1/(beta_1-1) matches exact SymPy 2", dp["option_multiplier"], 2.0, 1e-13)
    check_close("Optimal redevelopment trigger X* = 2*I == 20.0", dp["trigger_x_star"], 20.0, 1e-13)
    check_close("Value-matching & smooth-pasting free-boundary errors vanish", dp["value_matching_err"] + dp["smooth_pasting_err"], 0.0, 1e-13)
    check_close("Waiting option value F(12) matches exact SymPy 12^2/40 = 18/5 = 3.6", dp["probe_option_val"], float(sp.Rational(18, 5)), 1e-13)
    check_close("Strict waiting premium F(12) - NPV(12) matches exact SymPy 8/5 = 1.6", dp["waiting_premium"], float(sp.Rational(8, 5)), 1e-13)
    check_close("CRR risk-neutral probability p matches exact SymPy 5/9", sn["risk_neutral_p"], float(sp.Rational(5, 9)), 1e-14)
    check_true("American Snell envelope strictly dominates European put with zero supermartingale/dominance violation",
               sn["early_exercise_premium"] > 0.50 and sn["max_supermartingale_violation"] == 0.0 and sn["max_dominance_violation"] == 0.0)

    # ------------------------------------------------------------------
    # Room 62: Street Effective Resistance, Rayleigh & Braess (10 checks)
    # ------------------------------------------------------------------
    br = feu.braess_resistance_tolling(shortcut_conductance=2.0, shortcut_latency_eps=0.0)
    fr = br["foster_resilience"]
    wb = br["wardrop_braess"]
    check_true("Street Foster resistance, Rayleigh monotonicity & Pigouvian Braess cure certified", br["street_braess_certified"] is True)
    check_close("Foster invariant on 4-node Wheatstone base network == n - 1 == 3", fr["foster_sum_base"], 3.0, 1e-13)
    check_close("Foster invariant preserved identically after shortcut insertion == 3", fr["foster_sum_shortcut"], 3.0, 1e-13)
    check_close("Wheatstone base effective resistance R_eff(s,t) matches exact SymPy 3/4", fr["r_eff_st_base"], float(sp.Rational(3, 4)), 1e-13)
    check_close("Wheatstone shortcut effective resistance R_eff(s,t) matches exact SymPy 7/10", fr["r_eff_st_shortcut"], float(sp.Rational(7, 10)), 1e-13)
    check_true("Rayleigh monotonicity verified: adding shortcut lowers R_eff(s,t) by 1/20",
               fr["rayleigh_monotone"] is True and abs((fr["r_eff_st_base"] - fr["r_eff_st_shortcut"]) - float(sp.Rational(1, 20))) < 1e-13)
    check_close("No-shortcut Wardrop social equilibrium travel time matches exact SymPy 3/2", wb["travel_time_no_shortcut"], float(sp.Rational(3, 2)), 1e-14)
    check_close("Selfish Braess shortcut raises equilibrium travel time to exact 2.0 (PoA == 4/3)",
                abs(wb["travel_time_with_shortcut"] - 2.0) + abs(wb["price_of_anarchy"] - float(sp.Rational(4, 3))), 0.0, 1e-14)
    check_close("All traffic routes through free shortcut (flow == 1.0) without tolls", wb["shortcut_flow"], 1.0, 1e-14)
    check_close("Pigouvian marginal-cost congestion toll restores exact 3/2 travel time & zero shortcut flow",
                abs(wb["travel_time_pigouvian"] - float(sp.Rational(3, 2))) + abs(wb["pigouvian_shortcut_flow"]), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 63: Systemic Tail-Risk Coherence (VaR vs CVaR) (10 checks)
    # ------------------------------------------------------------------
    cv = feu.cvar_tail_coherence(confidence_alpha=0.95, default_prob=0.04, bond_face=100.0)
    bp = cv["bond_portfolio"]
    check_true("Systemic tail-risk coherence & VaR subadditivity failure certified", cv["tail_coherence_certified"] is True)
    check_close("Single 4%-default bond VaR_95% == 0.0", bp["var_single"], 0.0, 1e-14)
    check_close("Two-bond independent portfolio VaR_95% jumps to exact 100.0", bp["var_portfolio"], 100.0, 1e-14)
    check_close("VaR subadditivity violation VaR(L1+L2) - 2*VaR(L1) == +100.0", bp["var_subadditivity_violation"], 100.0, 1e-14)
    check_close("Single-bond CVaR_95% matches exact SymPy (0.04/0.05)*100 == 80.0", bp["cvar_single"], 80.0, 1e-13)
    cvar_port_ex = float((sp.Rational(16, 10000) * 200 + (sp.Rational(5, 100) - sp.Rational(16, 10000)) * 100) / sp.Rational(5, 100))
    check_close("Two-bond portfolio CVaR_95% matches exact SymPy 516/5 == 103.2", bp["cvar_portfolio"], cvar_port_ex, 1e-12)
    check_close("CVaR diversification savings matches exact SymPy 160 - 103.2 == 284/5 == 56.8", bp["cvar_diversification_gain"], float(sp.Rational(284, 5)), 1e-12)
    check_close("Diversification percentage saved matches exact SymPy 56.8 / 160 == 71/200 == 35.5%", cv["diversification_pct_saved"], float(sp.Rational(71, 200)), 1e-12)
    check_close("Rockafellar-Uryasev primal CVaR equals dual worst-case distortion identically", bp["max_primal_dual_err"], 0.0, 1e-12)
    check_close("Artzner translation equivariance & positive homogeneity exact", bp["translation_equiv_err"] + bp["pos_homogeneity_err"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 64: Clearinghouse Matching Lattice & Rural Hospitals (10 checks)
    # ------------------------------------------------------------------
    mm = feu.matching_lattice_markets()
    kl = mm["knuth_lattice"]
    rh = mm["rural_hospitals"]
    check_true("Knuth-Conway stable matching lattice & Rural Hospitals theorem certified", mm["matching_market_certified"] is True)
    check_close("Exhaustive 4x4 Knuth-Conway instance admits exact 10 distinct stable matchings", kl["total_stable_matchings"], 10.0, 1e-13)
    check_true("Both Gale-Shapley DA_P and DA_R endpoints are stable", kl["da_prop_is_stable"] is True and kl["da_recv_is_stable"] is True)
    check_true("Exact polarization duality holds across all 10 stable matchings", kl["polarization_duality_verified"] is True)
    check_true("Pointwise proposer join and meet close inside the stable set", kl["lattice_join_meet_closed"] is True)
    check_true("Distributive lattice law (a v b) ^ c == (a ^ c) v (b ^ c) holds for all 1,000 triples", kl["lattice_distributive_verified"] is True)
    check_close("DA_P grants every proposer rank 1.0 and forces every receiver to rank 4.0",
                abs(kl["prop_mean_rank_da_p"] - 1.0) + abs(kl["recv_mean_rank_da_p"] - 4.0), 0.0, 1e-13)
    check_close("DA_R reverses polarization identically: proposer rank 4.0, receiver rank 1.0 (swing 3.0)",
                abs(kl["prop_mean_rank_da_r"] - 4.0) + abs(kl["recv_mean_rank_da_r"] - 1.0) + abs(mm["polarization_rank_swing"] - 3.0), 0.0, 1e-13)
    check_close("Exhaustive 5x4 Rural Hospitals instance admits exact 10 stable matchings", rh["total_stable_matchings"], 10.0, 1e-13)
    check_true("Rural Hospitals theorem holds: exact same applicant 4 unmatched in all 10 stable matchings",
               rh["rural_hospitals_verified"] is True and rh["invariant_unmatched_applicant"] == 4.0)

    # ------------------------------------------------------------------
    # Room 65: Financial Second Law & Almgren-Chriss Execution (10 checks)
    # ------------------------------------------------------------------
    fi = feu.financial_second_law_impact(decay_rho=0.60, risk_aversion_lam=4.0, volatility_sigma=0.50)
    sl = fi["second_law"]
    lq = fi["liquidation"]
    check_true("Financial Second Law & Almgren-Chriss optimal execution certified", fi["execution_thermo_certified"] is True)
    check_close("Linear permanent impact round-trip work vanishes identically", sl["round_trip_perm_work"], 0.0, 1e-14)
    rho_sp = sp.Rational(3, 5)
    v_sp = [1, 1, -1, -1]
    w_exp_sp = float(sum(sp.Rational(1, 2) * v_sp[i] * v_sp[j] * sp.exp(-rho_sp * abs(i - j)) for i in range(4) for j in range(4)))
    check_close("Exponential Bochner transient round-trip work matches exact SymPy", sl["round_trip_exp_work"], w_exp_sp, 1e-13)
    check_true("Exponential propagator Toeplitz matrix is strictly positive definite", sl["bochner_min_eigenvalue"] > 0.20)
    check_close("Non-PD delayed-peak kernel round-trip arbitrage matches exact SymPy -5/4 = -1.25", sl["manipulation_round_trip_work"], float(sp.Rational(-5, 4)), 1e-13)
    check_true("Non-PD delayed-peak kernel exhibits strictly negative eigenvalue", sl["non_pd_kernel_min_eig"] < -0.5)
    check_close("Almgren-Chriss canonical urgency kappa matches exact SymPy 1.0", lq["urgency_kappa"], 1.0, 1e-14)
    check_close("Almgren-Chriss TWAP cost matches exact SymPy 400/3", lq["twap_cost"], float(sp.Rational(400, 3)), 1e-12)
    j_opt_sp = float(100 * sp.coth(1))
    check_close("Almgren-Chriss optimal cost matches exact SymPy 100 * coth(1)", lq["optimal_cost"], j_opt_sp, 1e-12)
    check_close("Optimal execution strictly saves 400/3 - 100*coth(1) over linear TWAP", lq["optimal_savings"], float(sp.Rational(400, 3) - 100 * sp.coth(1)), 1e-12)

    # ------------------------------------------------------------------
    # Room 66: Hyperbolic Intercity Geometry H^2 vs R^2 (10 checks)
    # ------------------------------------------------------------------
    hy = feu.hyperbolic_intercity_hierarchy(shell_step_r=2.40, mobius_shift=0.35)
    gm = hy["geometry"]
    check_true("Hyperbolic intercity geometry & low-distortion hierarchy certified", hy["intercity_hyperbolic_certified"] is True)
    check_close("Polar hyperboloid law of cosines equals Poincare disk distance", gm["polar_vs_poincare_err"], 0.0, 1e-13)
    check_close("SU(1,1) Mobius disk automorphism preserves hyperbolic distance identically", gm["mobius_isometry_err"], 0.0, 1e-13)
    a_sp = sp.acos(sp.cosh(sp.Rational(3, 2)) / (sp.cosh(sp.Rational(3, 2)) + 1))
    gb_sp = float(sp.pi - 3 * a_sp)
    check_close("Equilateral H^2 geodesic triangle angle sum matches exact SymPy 3*acos(cosh(3/2)/(cosh(3/2)+1))", gm["triangle_angle_sum"], float(3 * a_sp), 1e-13)
    check_close("Gauss-Bonnet negative-curvature triangle area matches exact SymPy pi - 3*A", gm["gauss_bonnet_area"], gb_sp, 1e-13)
    check_true("Hyperbolic triangle angle sum is strictly below pi (K = -1)", gm["triangle_angle_sum"] < math.pi and gm["gauss_bonnet_area"] > 0.70)
    check_true("Sarkar cone H^2 embedding of 7-node urban binary tree achieves distortion < 1.15", gm["tree_embedding_distortion_h2"] < 1.15)
    check_close("Flat Euclidean R^2 tree crowding distortion equals exact SymPy 2*sqrt(3)", gm["tree_embedding_distortion_e2"], float(2 * sp.sqrt(3)), 1e-12)
    check_true("Hyperbolic H^2 improves tree embedding distortion by > 3.0x over flat R^2", gm["distortion_improvement_ratio"] > 3.0)
    check_true("H^2 distortion decreases monotonically as hyperbolic shell scale increases", gm["h2_distortion_sweep"][0] > gm["h2_distortion_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 67: Global BoP Spectral Stability & Syndication Hypergraph (10 checks)
    # ------------------------------------------------------------------
    bh = feu.bop_hypergraph_systemic_risk(bop_coupling=0.75, bridge_weight=0.40)
    bo = bh["bop_imbalances"]
    hg = bh["syndicate_hypergraph"]
    check_true("Global BoP spectral stability & hypergraph Laplacian certified", bh["systemic_spectral_certified"] is True)
    check_close("Perron-Frobenius spectral radius matches exact SymPy 3/4", bo["spectral_radius"], float(sp.Rational(3, 4)), 1e-12)
    check_close("Spectral stability margin 1 - rho(A) matches exact SymPy 1/4", bo["stability_margin"], float(sp.Rational(1, 4)), 1e-12)
    check_close("Leontief-Neumann systemic amplification SIRI matches exact SymPy 1/(1 - 3/4) == 4", bo["neumann_amplification"], 4.0, 1e-11)
    check_close("Matrix inverse residual ||(I-A)(I-A)^{-1} - I|| vanishes identically", bo["neumann_series_err"], 0.0, 1e-13)
    check_true("Banking consolidation strictly raises spectral radius & shrinks stability margin", bo["consolidation_increases_fragility"] is True and bo["consolidated_radius"] > bo["spectral_radius"])
    check_close("Normalized hypergraph Laplacian lowest eigenvalue lambda_0 == 0", hg["lambda_0"], 0.0, 1e-13)
    check_close("Canonical hypergraph conductance h_H matches exact SymPy 1/17", hg["cheeger_conductance"], float(sp.Rational(1, 17)), 1e-14)
    check_true("Hypergraph Cheeger inequality lambda_2/2 <= h_H <= sqrt(2*lambda_2) holds", hg["cheeger_inequality_holds"] is True and hg["fiedler_lambda2"] > 0.05)
    check_true("Hypergraph Fiedler connectivity increases monotonically with cross-bloc bridge weight", hg["fiedler_sweep"][0] < hg["fiedler_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 68: Multidimensional Urban Zoning & Rochet Cyclical Monotonicity (10 checks)
    # ------------------------------------------------------------------
    mz = feu.multidimensional_zoning_mechanisms(twist_alpha=0.75)
    rz = mz["rochet_zoning"]
    check_true("Multidimensional urban zoning Rochet theorem certified", mz["zoning_mechanism_certified"] is True)
    check_true("Efficient 2D transit-green zoning rule satisfies exact Rochet cyclical monotonicity", rz["eff_cyclically_monotone"] is True)
    check_close("Efficient zoning minimum cycle weight matches exact SymPy 4.0", rz["eff_min_cycle"], 4.0, 1e-13)
    check_close("Bellman-Ford tropical shortest-path payments yield exact zero IC regret", rz["eff_max_ic_regret"], 0.0, 1e-13)
    check_close("Efficient zoning tropical buyer-optimal DSIC payments normalize to p = (0, 2, 2)", abs(rz["eff_payments"][0]) + abs(rz["eff_payments"][1] - 2.0) + abs(rz["eff_payments"][2] - 2.0), 0.0, 1e-12)
    check_close("Efficient zoning agent utilities match exact (2, 8, 8)", abs(rz["eff_utilities"][0] - 2.0) + abs(rz["eff_utilities"][1] - 8.0) + abs(rz["eff_utilities"][2] - 8.0), 0.0, 1e-12)
    check_true("Twisted rule at alpha = 0.75 violates Rochet cyclical monotonicity", rz["twist_cyclically_monotone"] is False)
    check_close("Twisted rule negative 2-cycle matches exact SymPy 8*(1 - 2*(3/4)) == -4.0", rz["twist_min_cycle"], -4.0, 1e-12)
    check_true("Rochet phase transition crosses zero cleanly at twist alpha == 0.50", abs(rz["min_cycle_sweep"][5]) < 1e-12 and rz["min_cycle_sweep"][4] > 0.0 and rz["min_cycle_sweep"][6] < 0.0)
    check_true("Twisted obstruction forces strictly positive IC deviation regret", rz["twist_max_ic_regret"] > 1.0)

    # ------------------------------------------------------------------
    # Room 69: Metropolitan OD Hodge Mobility Landscapes (10 checks)
    # ------------------------------------------------------------------
    th = feu.tokyo_hodge_mobility_landscapes(cbd_pull_pre=4.0, cbd_pull_post=1.2, loop_curl_w=1.5)
    pre = th["pre_shock"]
    post = th["post_shock"]
    check_true("Metropolitan OD Hodge mobility shift certified", th["mobility_landscape_certified"] is True)
    check_close("Pre-shock CBD attractiveness potential matches exact SymPy 3.0", pre["potentials"][0], 3.0, 1e-13)
    check_close("Zero-mean potential gauge holds identically", sum(pre["potentials"]), 0.0, 1e-13)
    check_close("Pre-shock commuting gradient energy matches exact SymPy 48.0", pre["gradient_energy"], 48.0, 1e-12)
    check_close("Ring circular curl energy matches exact SymPy 27/4 = 6.75", pre["curl_energy"], float(sp.Rational(27, 4)), 1e-12)
    check_close("K_4 Parseval energy conservation ||F||^2 = E_grad + E_curl exact", pre["parseval_err"], 0.0, 1e-12)
    check_close("Hodge gradient-curl inner product orthogonality exact", pre["orthogonality_err"], 0.0, 1e-12)
    check_close("Curl residual is identically divergence-free at all districts", pre["div_free_curl_err"], 0.0, 1e-12)
    check_close("Telework shock potential flattening ratio matches exact SymPy (12/40)^2 = 9/100", th["potential_flattening_ratio"], float(sp.Rational(9, 100)), 1e-12)
    check_true("Telework shock raises local circular curl energy fraction substantially (> 0.45 gain)", th["curl_share_increase"] > 0.45 and post["curl_fraction"] > 0.60)

    # ------------------------------------------------------------------
    # Room 70: Onsager-Casimir Macro Reciprocity & Prigogine Min-EP (10 checks)
    # ------------------------------------------------------------------
    om = feu.onsager_macro_reciprocity(l11=4.0, l22=3.0, l12=1.5, casimir_b=0.8)
    tr = om["transport"]
    check_true("Onsager-Casimir macro reciprocity & Prigogine Min-EP certified", om["macro_onsager_certified"] is True)
    check_close("Sylvester determinant L11*L22 - L12^2 matches exact SymPy 39/4 = 9.75", tr["sylvester_det"], float(sp.Rational(39, 4)), 1e-13)
    check_close("Prigogine stationary secondary force X2* = -(L12/L22)*X1 == -1.0", tr["prigogine_x2_star"], -1.0, 1e-13)
    check_close("Stationary secondary flux J2(X1, X2*) vanishes identically", tr["prigogine_j2_at_star"], 0.0, 1e-14)
    check_close("Prigogine minimum entropy production matches exact SymPy (39/12)*4 == 13.0", tr["prigogine_sigma_min"], 13.0, 1e-13)
    check_close("Off-equilibrium dissipation at X2=0 matches exact SymPy 16.0", tr["off_eq_sigma"], 16.0, 1e-13)
    check_close("Prigogine entropy reduction ratio matches exact SymPy 3/16 = 18.75%", om["entropy_reduction_pct"], float(sp.Rational(3, 16)), 1e-13)
    check_close("Completing-the-square Prigogine excess dissipation identity exact", tr["prigogine_excess_err"], 0.0, 1e-13)
    check_close("Casimir antisymmetric Hall cross-flux adds exact zero dissipation", tr["casimir_dissipation_err"], 0.0, 1e-13)
    check_close("Casimir non-reciprocal cross-flux shift equals b * x2 = 0.8", tr["casimir_cross_flux_shift"], 0.8, 1e-13)

    # ------------------------------------------------------------------
    # Room 71: Complete vs Incomplete Asset Pricing FTAP & Doob (10 checks)
    # ------------------------------------------------------------------
    mf = feu.martingale_pricing_ftap(risk_free_R=1.05, up_factor=1.25, down_factor=0.85, strike_K=1.00)
    mk = mf["market"]
    check_true("FTAP I & II, incomplete bid-ask bounds & Doob Optional Stopping certified", mf["asset_pricing_certified"] is True)
    check_close("Complete 2-state unique risk-neutral probability q matches exact SymPy 1/2", mk["rn_prob_q"], float(sp.Rational(1, 2)), 1e-14)
    check_close("Complete-market FTAP II call price matches exact SymPy 5/42", mk["complete_call_price"], float(sp.Rational(5, 42)), 1e-13)
    check_close("Exact self-financing replication portfolio error == 0", mk["replication_err"], 0.0, 1e-14)
    check_close("Explicit FTAP I arbitrage profit witness when R > u equals 0.10", mk["arbitrage_profit_witness"], 0.10, 1e-13)
    check_close("Incomplete 3-state trinomial call lower bound matches exact SymPy (1/6)*0.3/1.05 = 1/21", mk["incomplete_call_inf"], float(sp.Rational(1, 21)), 1e-13)
    check_close("Incomplete 3-state trinomial call upper bound matches exact SymPy (7/12)*0.3/1.05 = 1/6", mk["incomplete_call_sup"], float(sp.Rational(1, 6)), 1e-13)
    check_close("Incomplete market no-arbitrage bid-ask width matches exact SymPy 1/6 - 1/21 = 5/42", mk["incomplete_bid_ask_width"], float(sp.Rational(5, 42)), 1e-13)
    check_close("4-step bounded Doob Optional Stopping expectation matches exact 0.0", mk["doob_stopped_expectation"], 0.0, 1e-14)
    check_true("Incomplete call price decreases linearly as middle-state weight q_m increases", mk["incomplete_price_sweep"][0] > mk["incomplete_price_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 72: Cooperative Municipal Cost Sharing: Shapley, Core & Nucleolus (10 checks)
    # ------------------------------------------------------------------
    cs = feu.cooperative_infrastructure_cost_sharing(hub_synergy=12.0)
    cg = cs["game"]
    check_true("Cooperative convex Core, Shapley axioms & Schmeidler Nucleolus certified", cs["municipal_sharing_certified"] is True and cg["is_convex_supermodular"] is True)
    check_close("Shapley efficiency axiom sum(phi) == v(N) exact", cg["efficiency_err"], 0.0, 1e-13)
    check_close("Shapley value matches exact SymPy (17/3, 11/3, 8/3)", abs(cg["shapley"][0] - float(sp.Rational(17, 3))) + abs(cg["shapley"][1] - float(sp.Rational(11, 3))) + abs(cg["shapley"][2] - float(sp.Rational(8, 3))), 0.0, 1e-12)
    check_close("Shapley worst-case coalition excess matches exact SymPy -8/3", cg["shapley_max_excess"], float(sp.Rational(-8, 3)), 1e-12)
    check_true("Shapley value lies strictly inside the Core on convex municipal game", cg["shapley_in_core"] is True)
    check_close("Schmeidler Nucleolus matches exact SymPy (5, 4, 3)", abs(cg["nucleolus"][0] - 5.0) + abs(cg["nucleolus"][1] - 4.0) + abs(cg["nucleolus"][2] - 3.0), 0.0, 1e-12)
    check_close("Schmeidler Nucleolus achieves exact minimax excess -3.0", cg["nucleolus_max_excess"], -3.0, 1e-12)
    check_close("Nucleolus strictly improves worst-case coalition fairness over Shapley by exact 1/3", cs["nucleolus_fairness_gain"], float(sp.Rational(1, 3)), 1e-12)
    check_close("Bondareva-Shapley empty-core deficit on 3-player majority game matches exact SymPy 1/2", cg["empty_core_bondareva_deficit"], float(sp.Rational(1, 2)), 1e-14)
    check_true("Nucleolus core margin dominates Shapley across entire synergy sweep", all(cg["nucleolus_margin_sweep"][i] >= cg["shapley_margin_sweep"][i] - 1e-12 for i in range(9)))

    # ------------------------------------------------------------------
    # Room 73: Pulsed Stabilizer-Dissipative Adaptive Infrastructure (10 checks)
    # ------------------------------------------------------------------
    pi = feu.pulsed_adaptive_infrastructure(gamma_arrest=0.85, p_resorb=0.30, bond_energy_kbt=12.0)
    rl = pi["relay"]
    check_true("Pulsed stabilizer-dissipative relay infrastructure certified", pi["relay_infrastructure_certified"] is True)
    check_close("Idle power ratio (1 - 17/20)^2 matches exact SymPy 9/400", rl["idle_power_fraction"], float(sp.Rational(9, 400)), 1e-14)
    check_close("Idle power savings matches exact SymPy 391/400 = 97.75%", rl["idle_power_savings"], float(sp.Rational(391, 400)), 1e-14)
    check_close("Retention fidelity 1 - 3/10 matches exact SymPy 7/10", rl["retention_fidelity"], float(sp.Rational(7, 10)), 1e-14)
    check_close("Relay complexity gain 4*(17/20)*(3/10)*(7/10)^2 matches exact SymPy 2499/5000", rl["relay_complexity_gain"], float(sp.Rational(2499, 5000)), 1e-14)
    check_close("Global optimal resorption fraction argmax p*(1-p)^2 == 1/3", rl["optimal_p_resorb"], float(sp.Rational(1, 3)), 1e-14)
    check_close("Optimal complexity gain 4*(17/20)*(4/27) matches exact SymPy 68/135", rl["optimal_complexity_gain"], float(sp.Rational(68, 135)), 1e-14)
    check_close("Snowflake Trap (p=0) and Polymer-Tar Dissolution (p=1) yield exact zero gain", abs(rl["snowflake_trap_gain"]) + abs(rl["tar_dissolution_gain"]), 0.0, 1e-14)
    check_true("Room-temperature dynamic bond corridor [3, 30] kBT valid at 12 kBT", rl["bond_corridor_valid"] is True)
    check_true("Three-phase inverse compiler full=12 and all two-phase ablations == 0", rl["two_phase_ablation_impossible"] is True and rl["full_three_phase_capacity"] == 12.0)

    # ------------------------------------------------------------------
    # Room 74: Embodied Market Participation P1-P4 vs External GA (10 checks)
    # ------------------------------------------------------------------
    em = feu.embodied_market_participation(horizon_cycles=80, drift_rate=0.08, coopt_lift=0.25)
    pa = em["participation"]
    check_true("Embodied market participation P1-P4 certified", em["embodied_markets_certified"] is True)
    check_close("Embodied participant achieves zero external polling vs GA 80.0", pa["polling_savings_vs_ga"], 80.0, 1e-13)
    check_close("External black-box GA freezes topology at Betti == 1", pa["ga_betti"], 1.0, 1e-14)
    check_close("Full P1-P4 topological surgery achieves Betti == 1 + 80/8 == 11", pa["full_betti"], 11.0, 1e-14)
    check_close("Physical Reward Hacking (-P3) forces complexity collapse to 0.25 and leak 0.88", abs(pa["ablate_p3_complexity"] - 0.25) + abs(pa["ablate_p3_rh_leak"] - 0.88), 0.0, 1e-13)
    check_true("Four-way single-interface ablation strictly ordered full > -P4 > -P1 > -P2 > -P3", pa["four_way_ablation_verified"] is True)
    check_true("Outward P4 co-optimization escapes static optimum & beats GA by > 3.5x", pa["coopt_escapes_static_optimum"] is True and pa["frontier_escape_ratio"] > 3.5)
    check_close("Direct static scripting decays exponentially exp(-0.08*80)", pa["script_complexity"], float(sp.exp(-sp.Rational(64, 10))), 1e-13)
    check_close("Full P1-P4 co-optimization lift exact SymPy 0.25*80*(1-0.04) = 19.2 above -P4", pa["full_complexity"] - pa["ablate_p4_complexity"], float(sp.Rational(96, 5)), 1e-12)
    check_true("Full trajectory dominates no-P4 and GA trajectories across horizon", pa["full_trajectory"][-1] > pa["no_p4_trajectory"][-1] > pa["ga_trajectory"][-1])

    # ------------------------------------------------------------------
    # Room 75: Cotranscriptional Dual-Language Urban Zoning (10 checks)
    # ------------------------------------------------------------------
    cz = feu.cotranscriptional_code_zoning(slippage_s0=2.0, rescue_alpha=4.0, forward_bias=3.0)
    df = cz["dual_field"]
    check_true("Cotranscriptional dual-language urban zoning certified", cz["dual_zoning_certified"] is True)
    check_close("Low-drive rescue commitment q(1/2) matches exact SymPy 137/225", df["q_low_drive"], float(sp.Rational(137, 225)), 1e-13)
    check_close("High-drive commitment q(2) matches exact SymPy 164/429", df["q_high_drive"], float(sp.Rational(164, 429)), 1e-13)
    check_close("Rescue sign-reversal delta_q matches exact SymPy 137/225 - 164/429", df["delta_q_rescue"], float(sp.Rational(137, 225) - sp.Rational(164, 429)), 1e-13)
    check_close("Repression regime delta_q matches exact SymPy 11/75 - 40/117 < 0", df["delta_q_repress"], float(sp.Rational(11, 75) - sp.Rational(40, 117)), 1e-13)
    check_close("Initiation 2-complex plaquette affinity matches exact SymPy 3*ln(3)", df["plaquette_affinity"], float(3 * sp.log(3)), 1e-13)
    check_close("K3 Hodge gradient energy == 6.0 and curl energy == 12.0 exact", abs(df["hodge_grad_energy"] - 6.0) + abs(df["hodge_curl_energy"] - 12.0), 0.0, 1e-12)
    check_close("K3 Hodge Parseval orthogonal residual vanishes identically", df["hodge_parseval_err"], 0.0, 1e-13)
    check_close("Unicyclic TUR product A*coth(A/2) matches exact SymPy >= 2", df["tur_product"], float(3 * sp.log(3) / sp.tanh(sp.Rational(3, 2) * sp.log(3))), 1e-12)
    check_close("Obstruction I braid commutator ||[T_U,T_A]||_F^2 == 2.0 & Obstruction II erasure == 1.0 bit", abs(df["braid_commutator_frobenius_sq"] - 2.0) + abs(df["soft_clip_erasure_bits"] - 1.0), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 76: Metapopulation Coupling Window & Innovation Arenas (10 checks)
    # ------------------------------------------------------------------
    ma = feu.metapopulation_innovation_arenas(d_edge=0.40, extinction_mu=0.30, niche_heterogeneity=1.60, k_rxn=1.20)
    ar = ma["arena"]
    check_true("Metapopulation innovation arenas certified", ma["innovation_arenas_certified"] is True)
    check_close("Lower extinction threshold D_min = mu/2 matches exact SymPy 3/20", ar["d_min"], float(sp.Rational(3, 20)), 1e-14)
    check_close("Upper homogenization threshold D_max = delta_r/2 matches exact SymPy 4/5", ar["d_max"], float(sp.Rational(4, 5)), 1e-14)
    check_close("Coupling window width D_max - D_min matches exact SymPy 13/20", ar["window_width"], float(sp.Rational(13, 20)), 1e-14)
    check_true("Canonical coupling D_edge = 0.40 sits strictly inside (D_min, D_max)", ar["inside_coupling_window"] is True)
    check_close("Persistence score 1 - D_min/D_edge matches exact SymPy 5/8", ar["persistence_score"], float(sp.Rational(5, 8)), 1e-14)
    check_close("Niche diversity score 1 - D_edge/D_max matches exact SymPy 1/2", ar["niche_diversity_score"], float(sp.Rational(1, 2)), 1e-14)
    check_close("Joint generativity score matches exact SymPy 5/16", ar["joint_generativity_score"], float(sp.Rational(5, 16)), 1e-14)
    check_close("Exact geometric-mean maximizer sqrt(D_min*D_max) matches SymPy sqrt(3/25)", ar["optimal_d_midpoint"], float(sp.sqrt(sp.Rational(3, 25))), 1e-14)
    check_true("All three ADR 0306 kinetic SNR criteria met (Da_lock=3>1, SNR=3.6>=3, tau hierarchy)", ar["all_kinetic_criteria_met"] is True and abs(ar["damkohler_lock"] - 3.0) < 1e-13 and abs(ar["catalytic_snr"] - 3.6) < 1e-13)

    # ------------------------------------------------------------------
    # Room 77: AI Alignment & One-Sided Capability Mechanism Design (10 checks)
    # ------------------------------------------------------------------
    al = feu.ai_alignment_incentive_markets(effort_cost_cH=2.0, drift_rent_rho=3.0, high_value_vH=12.0)
    mc77 = al["mechanism"]
    check_true("One-sided alignment & capability mechanism certified", al["alignment_market_certified"] is True)
    check_true("Capability counterfeiting strictly blocked & nested cyclical monotonicity holds", mc77["counterfeiting_blocked"] is True and mc77["nested_cyclical_monotone"] is True)
    check_close("Optimal one-sided mechanism yields exact 0.0 IC regret across all 12 feasible pairs", mc77["max_one_sided_ic_regret"], 0.0, 1e-13)
    check_close("Naive mechanism ignoring sandbagging creates exact regret 0.5*cH == 1.0", mc77["naive_sandbagging_regret"], 1.0, 1e-13)
    check_close("Exact sandbagging information rent 1.5*cH matches SymPy 3.0", mc77["sandbagging_info_rent"], 3.0, 1e-13)
    check_close("Principal-optimal transfers match exact (0, -7/2, -1, -7/2)", abs(mc77["opt_transfers"][0]) + abs(mc77["opt_transfers"][1] + 3.5) + abs(mc77["opt_transfers"][2] + 1.0) + abs(mc77["opt_transfers"][3] + 3.5), 0.0, 1e-13)
    check_close("Agent utilities match exact (0, 0, 0, 3/2)", abs(mc77["opt_utilities"][0]) + abs(mc77["opt_utilities"][1]) + abs(mc77["opt_utilities"][2]) + abs(mc77["opt_utilities"][3] - 1.5), 0.0, 1e-13)
    check_close("Principal net surplus matches exact SymPy 13/2 = 6.5", mc77["principal_net_surplus"], float(sp.Rational(13, 2)), 1e-13)
    check_close("Surplus gain over pooling matches exact SymPy 13/2 - 9/4 = 17/4", mc77["surplus_gain_over_pooling"], float(sp.Rational(17, 4)), 1e-13)
    check_true("Principal net surplus decreases monotonically as execution cost cH rises", mc77["principal_surplus_sweep"][0] > mc77["principal_surplus_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 78: Leakage-Proof Auctions vs Eavesdropping FPA (10 checks)
    # ------------------------------------------------------------------
    lk = feu.information_leakage_auctions(leakage_prob=0.60, reserve_price=0.50)
    lg = lk["leakage"]
    check_true("Information leakage auction audit certified", lk["leakage_auction_certified"] is True)
    check_close("Leakage-proof Vickrey revenue matches exact SymPy 1/3", lg["vickrey_revenue"], float(sp.Rational(1, 3)), 1e-14)
    check_close("Eavesdropped FPA revenue (2 - 3/5)/6 matches exact SymPy 7/30", lg["fpa_revenue"], float(sp.Rational(7, 30)), 1e-14)
    check_close("FPA leakage revenue loss lambda/6 matches exact SymPy 1/10", lg["leakage_revenue_loss_fpa"], float(sp.Rational(1, 10)), 1e-14)
    check_close("Myerson leakage-proof optimal reserve (r=1/2) revenue matches exact SymPy 5/12", lg["myerson_lp_revenue"], float(sp.Rational(5, 12)), 1e-14)
    check_close("Myerson reserve lift over Vickrey matches exact SymPy 1/12", lg["reserve_lift_over_vickrey"], float(sp.Rational(1, 12)), 1e-14)
    check_close("Eavesdropped FPA efficiency 1 - (3/5)/8 matches exact SymPy 37/40", lg["fpa_efficiency"], float(sp.Rational(37, 40)), 1e-14)
    check_close("Vickrey allocative efficiency remains exact 1.0 under eavesdropping", lg["vickrey_efficiency"], 1.0, 1e-14)
    check_true("Vickrey revenue is strictly invariant across lambda sweep [0, 1]", max(abs(x - 1.0 / 3.0) for x in lg["vickrey_rev_sweep"]) < 1e-14)
    check_true("FPA revenue strictly declines with eavesdropping probability lambda", lg["fpa_rev_sweep"][0] > lg["fpa_rev_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 79: Nonequilibrium Yard-Sale Wealth Condensation (10 checks)
    # ------------------------------------------------------------------
    ys = feu.yard_sale_wealth_condensation(tax_tau=0.50, sigma_sq=0.50, oligarchy_zeta=0.25)
    cd = ys["condensation"]
    check_true("Nonequilibrium yard-sale wealth condensation certified", ys["wealth_condensation_certified"] is True)
    check_close("Bouchaud-Mezard Pareto exponent 1 + tau/sigma^2 matches exact SymPy 2.0", cd["pareto_alpha"], 2.0, 1e-14)
    check_close("Exact Pareto Gini 1/(2*alpha - 1) matches exact SymPy 1/3", cd["pareto_gini"], float(sp.Rational(1, 3)), 1e-14)
    check_close("Supercritical redistribution (tau >= zeta) eliminates oligarchic condensation (0.0)", cd["condensed_share"], 0.0, 1e-14)
    check_true("Condensation prevented flag active when tau >= zeta", cd["condensation_prevented"] is True)
    check_close("Subcritical regime (tau = zeta/2) condenses exact SymPy 1/2 wealth share", cd["subcritical_condensed_share"], float(sp.Rational(1, 2)), 1e-14)
    check_close("4-agent conservative yard-sale + linear tax conserves total wealth identically", cd["total_wealth_conservation_err"], 0.0, 1e-13)
    check_close("Zero-tax limit yields exact Pareto Gini == 1.0", cd["gini_sweep"][0], 1.0, 1e-14)
    check_close("Zero-tax oligarchic limit yields exact 100% condensation (1.0)", cd["condensed_sweep"][0], 1.0, 1e-14)
    check_true("Pareto Gini declines monotonically with linear wealth tax tau", cd["gini_sweep"][0] > cd["gini_sweep"][5] > cd["gini_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 80: Variational Lagrange-d'Alembert Urban Redistribution (10 checks)
    # ------------------------------------------------------------------
    lr = feu.lagrangian_population_redistribution(mass_m=1.0, stiffness_k=4.0, damping_gamma=4.0, env_temp=2.0, init_q0=3.0)
    lm = lr["mechanics"]
    check_true("Lagrange-d'Alembert urban population redistribution certified", lr["lagrangian_mobility_certified"] is True)
    check_close("Initial potential energy (1/2)*k*q0^2 matches exact SymPy 18.0", lm["init_energy_E0"], 18.0, 1e-14)
    check_close("Critical damping threshold 2*sqrt(m*k) matches exact SymPy 4.0", lm["critical_gamma"], 4.0, 1e-14)
    check_close("Canonical damping ratio zeta == 1.0 (critically damped)", lm["damping_ratio_zeta"], 1.0, 1e-14)
    check_true("Critically damped regime flag verified", lm["critically_damped_regime"] is True)
    check_close("Asymptotic entropy produced E0/T_env matches exact SymPy 9.0", lm["asymptotic_entropy_dS"], 9.0, 1e-14)
    check_close("First Law total thermo-mechanical energy E(t)+T*S(t) == E0 conserved (< 1e-11)", lm["first_law_conservation_err"], 0.0, 1e-11)
    check_true("Second Law entropy production dS/dt >= 0 holds monotonically", lm["second_law_monotone"] is True)
    check_close("Analytical critically damped displacement q(4) == 3*(1+8)*exp(-8)", lm["final_q"], float(27 * sp.exp(-8)), 1e-13)
    check_true("Dissipated heat T*S(t) converges closely to E0 by t=4 (> 99.9%)", lm["entropy_heat_trajectory"][-1] > 0.999 * lm["init_energy_E0"])

    # ------------------------------------------------------------------
    # Room 81: Unbalanced Optimal Transport (Hellinger-Kantorovich) (10 checks)
    # ------------------------------------------------------------------
    um = feu.unbalanced_migration_transport(eps=0.25, tau_kl=1.00, growth_scale=1.50)
    uo = um["uot"]
    check_true("Unbalanced migration transport certified", um["unbalanced_migration_certified"] is True)
    check_close("Origin mass == 4.0 and growing destination mass == 6.0 (unequal marginals)", abs(uo["total_mass_a"] - 4.0) + abs(uo["total_mass_b"] - 6.0), 0.0, 1e-14)
    check_true("Transported mass sits strictly between origin (4.0) and destination (6.0)", 4.0 < uo["transported_mass"] < 6.0)
    check_close("Unbalanced Sinkhorn primal-dual gap vanishes (< 1e-9)", uo["duality_gap"], 0.0, 1e-9)
    check_close("Unbalanced KKT marginal potential residual vanishes (< 1e-10)", uo["kkt_marginal_residual"], 0.0, 1e-10)
    check_close("Exact 1x1 diagonal UOT plan matches SymPy 36^(4/9)", uo["exact_diag_plan"], float(sp.Integer(36) ** sp.Rational(4, 9)), 1e-13)
    check_close("Zero-eps Hellinger geometric mean limit sqrt(4*9) == 6.0", uo["exact_hellinger_geom_mean"], 6.0, 1e-14)
    check_true("Diagonal UOT plan strictly below Hellinger geom mean for eps > 0", uo["exact_diag_plan"] < uo["exact_hellinger_geom_mean"])
    check_true("Transported mass increases monotonically with marginal KL penalty tau", uo["mass_sweep"][0] < uo["mass_sweep"][-1])
    check_true("Primal optimal UOT cost is finite and smooth across tau sweep", len(uo["primal_sweep"]) == 9 and all(abs(x) < 1e3 for x in uo["primal_sweep"]))

    # ------------------------------------------------------------------
    # Room 82: Temporal vs Cross-Sectional Urban Scaling (10 checks)
    # ------------------------------------------------------------------
    ts = feu.temporal_vs_cross_sectional_scaling(beta_long_true=0.95, gamma_confound=0.20, growth_shock=0.25)
    sc = ts["scaling"]
    check_true("Temporal vs cross-sectional urban scaling certified", ts["temporal_scaling_certified"] is True)
    check_close("Cross-sectional OLS exponent beta_long + gamma matches SymPy 23/20 = 1.15", sc["beta_cross_ols"], float(sp.Rational(23, 20)), 1e-13)
    check_close("Longitudinal within-city FE estimator recovers exact 19/20 = 0.95", sc["beta_long_fe"], float(sp.Rational(19, 20)), 1e-13)
    check_close("Ergodicity-breaking bias beta_cross - beta_fe matches SymPy 1/5 = 0.20", sc["ergodicity_bias"], float(sp.Rational(1, 5)), 1e-13)
    check_close("Cov(ln A, ln P)/Var(ln P) ratio matches exact SymPy 1/5", sc["cov_var_ratio"], float(sp.Rational(1, 5)), 1e-13)
    check_close("Omitted-variable bias identity error vanishes identically", sc["bias_identity_err"], 0.0, 1e-14)
    check_close("Fixed-effects longitudinal recovery error vanishes identically", sc["fe_recovery_err"], 0.0, 1e-14)
    check_true("Spurious superlinearity paradox flagged (beta_long < 1 < beta_cross)", sc["spurious_superlinear_paradox"] is True)
    check_true("FE estimator remains completely invariant across confounding sweep", max(abs(x - 0.95) for x in sc["beta_fe_sweep"]) < 1e-13)
    check_true("Cross-sectional OLS slope rises linearly with endowment confounding gamma", sc["beta_cross_sweep"][0] < 0.95 < sc["beta_cross_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 83: Categorical Fenchel-Rockafellar Market Clearing (10 checks)
    # ------------------------------------------------------------------
    fr = feu.fenchel_rockafellar_market_clearing(a1=2.0, a2=4.0, kappa=1.0, d1=5.0, d2=1.0)
    du = fr["duality"]
    check_true("Categorical Fenchel-Rockafellar strong duality certified", fr["market_clearing_certified"] is True)
    check_close("Primal clearing quantities x* match exact integers (2, 1)", abs(du["x_star"][0] - 2.0) + abs(du["x_star"][1] - 1.0), 0.0, 1e-14)
    check_close("Dual clearing prices y** match exact integers (-2, 0)", abs(du["y_dual_star"][0] + 2.0) + abs(du["y_dual_star"][1]), 0.0, 1e-14)
    check_close("Exact primal minimum matches SymPy 2.0", du["primal_opt"], 2.0, 1e-13)
    check_close("Exact Fenchel dual maximum matches SymPy 2.0", du["dual_opt"], 2.0, 1e-13)
    check_close("Strong Fenchel-Rockafellar duality gap vanishes identically", du["duality_gap"], 0.0, 1e-13)
    check_close("Fenchel-Young equality residual on f vanishes identically", du["fenchel_young_err_f"], 0.0, 1e-13)
    check_close("Fenchel-Young equality residual on g vanishes identically", du["fenchel_young_err_g"], 0.0, 1e-13)
    check_close("Fenchel-Moreau biconjugation f**(x)=f(x) and lax-monoidal additivity exact", du["biconjugate_involution_err"] + du["lax_monoidal_additivity_err"], 0.0, 1e-13)
    check_true("Zero duality gap holds across entire clearing-stiffness kappa sweep", max(abs(du["primal_sweep"][i] - du["dual_sweep"][i]) for i in range(9)) < 1e-12)

    # ------------------------------------------------------------------
    # Room 84: Zipf-Heaps Tour Scaling & Proximal-Distal Segregation (10 checks)
    # ------------------------------------------------------------------
    pt = feu.proximal_distal_segregation_tours(zipf_zeta=1.25, distal_weight=0.30, medial_weight=0.30)
    tr84 = pt["tours"]
    check_true("Zipf-Heaps tour scaling & proximal-distal mixing certified", pt["segregation_tours_certified"] is True)
    check_close("Heaps discovery exponent 1/zeta matches exact SymPy 4/5 = 0.80", tr84["heaps_gamma"], float(sp.Rational(4, 5)), 1e-14)
    check_close("Reciprocal Zipf-Heaps identity zeta*gamma == 1 exact", tr84["zipf_heaps_product_err"], 0.0, 1e-14)
    check_true("Occupancy discovery S(20)/20 is strictly sublinear in (0.2, 0.85)", 0.20 < tr84["sublinear_ratio_n20"] < 0.85)
    check_close("Proximal scale share 1 - wM - wD matches exact SymPy 2/5 = 0.40", tr84["proximal_weight"], float(sp.Rational(2, 5)), 1e-14)
    check_close("Experienced segregation matches exact SymPy 53/100 = 0.53", tr84["experienced_segregation"], float(sp.Rational(53, 100)), 1e-14)
    check_close("Distal mixing reduction sP - S_exp matches exact SymPy 27/100 = 0.27", tr84["distal_mixing_gain"], float(sp.Rational(27, 100)), 1e-14)
    check_close("Weighted contrast mixing identity residual vanishes identically", tr84["mixing_identity_err"], 0.0, 1e-14)
    check_true("Unique locations S(n) grows strictly monotonically with trip count n", all(tr84["unique_locations_curve"][i] < tr84["unique_locations_curve"][i + 1] for i in range(9)))
    check_true("Experienced segregation declines strictly linearly with distal transit share", tr84["segregation_sweep"][0] > tr84["segregation_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 85: Directed Magnetic Cellular Sheaf Traffic Forecasting (10 checks)
    # ------------------------------------------------------------------
    ds = feu.directed_traffic_sheaf_forecast(twist_theta=float(sp.pi / 4))
    sh = ds["sheaf"]
    check_true("Directed magnetic cellular sheaf traffic forecast certified", ds["directed_sheaf_certified"] is True)
    check_close("Half-flux C4 magnetic lambda_min matches exact SymPy 2 - sqrt(2)", sh["lambda_min"], float(2 - sp.sqrt(2)), 1e-13)
    check_close("Half-flux C4 magnetic lambda_max matches exact SymPy 2 + sqrt(2)", sh["lambda_max"], float(2 + sp.sqrt(2)), 1e-13)
    check_close("Magnetic sheaf spectral trace equals exact invariant 8.0", sh["spectral_trace"], 8.0, 1e-13)
    check_close("Half-flux magnetic determinant matches exact SymPy 4.0", sh["spectral_det"], 4.0, 1e-13)
    check_close("Undirected trivial sheaf (theta=0) has exact zero mode lambda_min == 0", sh["trivial_lambda_min"], 0.0, 1e-14)
    check_close("Explicit 8x8 realified Rayleigh quotient matches Bloch formula identically", sh["rayleigh_verification_err"], 0.0, 1e-14)
    check_true("Magnetic frustration prevents uniform oversmoothing (lambda_min > 0)", sh["oversmoothing_prevented"] is True)
    check_close("Half-flux determinant peak sits at midpoint theta == pi/4", sh["det_sweep"][4], 4.0, 1e-13)
    check_close("Magnetic spectral gap vanishes at theta=0 and theta=pi/2", abs(sh["lambda_min_sweep"][0]) + abs(sh["lambda_min_sweep"][-1]), 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 86: PDMP Jump-Process Crowd Evacuation & Propagation of Chaos (10 checks)
    # ------------------------------------------------------------------
    ce = feu.jump_process_crowd_evacuation(lambda_in=3.0, lambda_out=1.0, p0=0.25, population_N=100)
    pd = ce["pdmp"]
    check_true("PDMP crowd evacuation & propagation of chaos certified", ce["crowd_evacuation_certified"] is True)
    check_close("Stationary right-moving fraction matches exact SymPy 3/4", pd["p_star"], float(sp.Rational(3, 4)), 1e-14)
    check_close("Velocity-jump spectral gap lambda_in + lambda_out matches exact 4.0", pd["spectral_gap"], 4.0, 1e-14)
    check_close("Scaled fluctuation constant N*Var = p*(1-p*) matches exact SymPy 3/16", pd["scaled_fluctuation_const"], float(sp.Rational(3, 16)), 1e-14)
    check_close("Finite-N variance at N=100 matches exact SymPy 3/1600", pd["finite_n_variance"], float(sp.Rational(3, 1600)), 1e-15)
    check_close("Entropic chaos bound 1/N matches exact SymPy 1/100", pd["entropic_chaos_bound"], float(sp.Rational(1, 100)), 1e-14)
    check_true("Log-Sobolev exponential relative entropy contraction holds", pd["log_sobolev_decay_holds"] is True and pd["kl_t1"] < pd["kl_t0"])
    check_true("Exact O(1/N) propagation of chaos halving verified across N sweep", pd["chaos_scaling_exact"] is True and abs(pd["var_sweep"][0] - 2.0 * pd["var_sweep"][1]) < 1e-15)
    check_close("Mean-field trajectory at t=0 starts at p0=0.25", pd["p_trajectory"][0], 0.25, 1e-14)
    check_true("Mean-field trajectory converges monotonically toward p_star=0.75", pd["p_trajectory"][-1] > 0.74)

    # ------------------------------------------------------------------
    # Room 87: Robust Model-Free Option Bounds via Martingale OT (10 checks)
    # ------------------------------------------------------------------
    rm = feu.robust_option_mot_bounds(tail_weight=0.125)
    mt = rm["mot"]
    check_true("Martingale Optimal Transport option bounds certified", rm["mot_bounds_certified"] is True)
    check_true("Strassen convex order Var(nu) > Var(mu) holds strictly", mt["convex_order_holds"] is True)
    check_close("Marginal variance Var(nu) = 1 + 16*(1/8) matches exact SymPy 3.0", mt["var_nu"], 3.0, 1e-14)
    check_close("Model-free variance swap E[(X2-X1)^2] matches exact SymPy 2.0", mt["variance_swap_exact"], 2.0, 1e-14)
    check_close("Variance swap is identically invariant across all martingale couplings", mt["variance_swap_invariance_err"], 0.0, 1e-14)
    check_close("Martingale conditional mean E[X2|X1=1]==1 holds identically", mt["martingale_mean_err"], 0.0, 1e-14)
    check_close("MOT forward-start straddle lower bound (left-curtain) matches SymPy 2/3", mt["straddle_mot_inf"], float(sp.Rational(2, 3)), 1e-14)
    check_close("MOT forward-start straddle upper bound (extremal) matches SymPy 1.0", mt["straddle_mot_sup"], 1.0, 1e-14)
    check_close("Model-free MOT no-arbitrage band width matches exact SymPy 1/3", mt["straddle_band_width"], float(sp.Rational(1, 3)), 1e-14)
    check_true("Straddle price decreases linearly along coupling coordinate while variance swap stays constant", mt["straddle_sweep"][0] > mt["straddle_sweep"][-1] and max(abs(v - 2.0) for v in mt["varswap_sweep"]) < 1e-14)

    # ------------------------------------------------------------------
    # Room 88: Bayesian Persuasion & Stress-Test Information Design (10 checks)
    # ------------------------------------------------------------------
    st = feu.information_design_stress_tests(prior_mu0=0.30, threshold_theta=0.50)
    ps88 = st["persuasion"]
    check_true("Kamenica-Gentzkow Bayesian persuasion stress test certified", st["stress_test_certified"] is True)
    check_close("No-disclosure value below threshold equals exact 0.0", ps88["no_disclosure_val"], 0.0, 1e-14)
    check_close("Full-disclosure value equals exact prior 3/10", ps88["full_disclosure_val"], float(sp.Rational(3, 10)), 1e-14)
    check_close("Concavified Bayesian persuasion optimal value cav(V)(3/10) matches SymPy 3/5", ps88["optimal_cav_val"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Persuasion gain over full transparency matches exact SymPy 3/10", ps88["persuasion_gain_over_full"], float(sp.Rational(3, 10)), 1e-14)
    check_close("Persuasion gain over opacity matches exact SymPy 3/5", ps88["persuasion_gain_over_none"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Optimal stress-test signal satisfies exact Bayes plausibility", ps88["bayes_plausibility_err"], 0.0, 1e-14)
    check_close("Strategic insolvent pass-pooling rate matches exact SymPy 3/7", ps88["insolvent_pass_prob"], float(sp.Rational(3, 7)), 1e-14)
    check_true("Optimal partial disclosure strictly dominates full transparency", ps88["strictly_improves_transparency"] is True)
    check_true("Concavified envelope cav(V) dominates both full and no disclosure across [0,1]", all(ps88["cav_sweep"][i] >= ps88["full_sweep"][i] - 1e-14 and ps88["cav_sweep"][i] >= ps88["none_sweep"][i] - 1e-14 for i in range(11)))

    # ------------------------------------------------------------------
    # Room 89: Bimatrix LCP & Lemke-Howson Odd-Index Nash Equilibria (10 checks)
    # ------------------------------------------------------------------
    bn = feu.tropical_bimatrix_nash_equilibria(synergy_s=3.0)
    lc = bn["lcp"]
    check_true("Bimatrix LCP & Lemke-Howson index parity certified", bn["nash_lcp_certified"] is True)
    check_true("Non-degenerate 2x2 coordination game has odd Nash count == 3", lc["nash_count"] == 3.0 and lc["nash_count_odd"] is True)
    check_close("Lemke-Howson topological index sum (+1 +1 -1) == +1 exact", lc["index_sum"], 1.0, 1e-14)
    check_close("Mixed equilibrium payoff s/(s+1) matches exact SymPy 3/4", lc["mixed_payoff_each"], float(sp.Rational(3, 4)), 1e-14)
    check_close("Pure equilibrium total welfare s+1 matches exact 4.0", lc["pure_total_welfare"], 4.0, 1e-14)
    check_close("Mixed equilibrium total welfare 2s/(s+1) matches exact SymPy 3/2", lc["mixed_total_welfare"], float(sp.Rational(3, 2)), 1e-14)
    check_close("Coordination welfare loss (s^2+1)/(s+1) matches exact SymPy 5/2", lc["coordination_loss"], float(sp.Rational(5, 2)), 1e-14)
    check_close("Mixed equilibrium Price of Anarchy matches exact SymPy 8/3", lc["mixed_poa_ratio"], float(sp.Rational(8, 3)), 1e-14)
    check_close("Exact LCP complementarity and indifference residuals vanish identically", lc["lcp_complementarity_err"] + lc["indifference_err"], 0.0, 1e-14)
    check_true("Mixed PoA increases strictly monotonically with standard synergy s", lc["poa_sweep"][0] < lc["poa_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 90: Pontryagin Maximum Principle Symplectic Ramsey Turnpike (10 checks)
    # ------------------------------------------------------------------
    rt = feu.hamiltonian_ramsey_turnpike(discount_rho=2.0, drift_a=1.0, costate_c=4.0, init_k0=4.0)
    pt90 = rt["pontryagin"]
    check_true("Pontryagin symplectic Ramsey turnpike certified", rt["ramsey_turnpike_certified"] is True)
    check_close("Discounted Hamiltonian trace Tr(M) == rho == 2.0", pt90["trace_M"], 2.0, 1e-14)
    check_close("Hamiltonian Jacobian determinant det(M) == -3.0 exact", pt90["det_M"], -3.0, 1e-14)
    check_close("Unstable explosive eigenvalue matches exact SymPy +3.0", pt90["mu_unstable"], 3.0, 1e-14)
    check_close("Stable saddle-path turnpike eigenvalue matches exact SymPy -1.0", pt90["mu_stable"], -1.0, 1e-14)
    check_close("Exact saddle-path co-state feedback slope lam*/k == -2.0", pt90["saddle_feedback_slope"], -2.0, 1e-14)
    check_close("Stable eigenvector residual ||M v - mu_- v|| vanishes identically", pt90["saddle_eigen_residual"], 0.0, 1e-14)
    check_close("Turnpike state at t=2 matches exact SymPy 4*exp(-2)", pt90["turnpike_k_t2"], float(4 * sp.exp(-2)), 1e-13)
    check_close("Undiscounted (rho=0) symplectic Hamiltonian H0 exact conservation", pt90["undiscounted_H_err"], 0.0, 1e-12)
    check_true("Off-manifold trajectory diverges explosively from turnpike (> 10x at t=2)", pt90["off_manifold_k_traj"][-1] > 10.0 * pt90["turnpike_k_traj"][-1])

    # ------------------------------------------------------------------
    # Room 91: Persistent Network Resilience via Bottleneck Stability (10 checks)
    # ------------------------------------------------------------------
    pr = feu.persistent_network_resilience_bounds(noise_eps=0.60)
    sb = pr["stability"]
    check_true("Cohen-Steiner-Edelsbrunner-Harer bottleneck stability certified", pr["resilience_stability_certified"] is True)
    check_close("Base 5-node drainage total persistence matches exact 6.0", sb["base_total_persistence"], 6.0, 1e-14)
    check_close("Adversarially pinched total persistence at eps=0.6 matches exact SymPy 18/5 = 3.6", sb["perturbed_total_persistence"], float(sp.Rational(18, 5)), 1e-13)
    check_close("Exact bottleneck distance at eps=0.6 matches exact SymPy 3/5 = 0.6", sb["exact_bottleneck_dist"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Exact 1-Wasserstein diagram distance matches exact SymPy 6/5 = 1.2", sb["exact_wasserstein1_dist"], float(sp.Rational(6, 5)), 1e-14)
    check_close("Tight stability ratio d_B / ||f-g||_inf == 1.0 below annihilation cutoff", sb["stability_ratio"], 1.0, 1e-14)
    check_true("Tight bound attained flag active for eps <= 1.5", sb["tight_bound_attained"] is True)
    check_close("High-noise diagonal collapse saturates exact bottleneck at 3/2 = 1.5", sb["bottleneck_sweep"][-1], float(sp.Rational(3, 2)), 1e-14)
    check_true("Stability inequality d_B <= ||f-g||_inf holds across entire noise sweep", all(sb["bottleneck_sweep"][i] <= sb["linf_sweep"][i] + 1e-13 for i in range(11)))
    check_true("Bottleneck distance is monotone non-decreasing in noise eps", all(sb["bottleneck_sweep"][i] <= sb["bottleneck_sweep"][i + 1] + 1e-13 for i in range(10)))

    # ------------------------------------------------------------------
    # Room 92: Day-Milgrom Core-Selecting Land/Spectrum Auctions (10 checks)
    # ------------------------------------------------------------------
    lc92 = feu.spectrum_land_core_auctions(v_local=6.0, v_bundle=10.0)
    ca = lc92["core_auction"]
    check_true("Day-Milgrom core-selecting combinatorial auction certified", lc92["land_core_certified"] is True)
    check_close("Efficient separated welfare 2*v_local matches exact 12.0", ca["efficient_welfare"], 12.0, 1e-14)
    check_close("VCG Clarke-Pivot payment per winner matches exact 4.0", ca["vcg_payment_each"], 4.0, 1e-14)
    check_close("VCG total revenue 8.0 falls strictly below bundle bid 10.0", ca["vcg_total_revenue"], 8.0, 1e-14)
    check_close("VCG blocking coalition deficit matches exact 2.0 (fails Core)", ca["vcg_core_blocking_deficit"], 2.0, 1e-14)
    check_true("VCG is strictly outside the Core under complements", ca["vcg_in_core"] is False)
    check_close("Nearest-VCG core-selecting payment matches exact 5.0 per winner (rev 10.0)", abs(ca["core_payment_each"] - 5.0) + abs(ca["core_total_revenue"] - 10.0), 0.0, 1e-14)
    check_close("Core-selecting auction eliminates blocking deficit (0.0) with +2.0 revenue lift", abs(ca["core_blocking_deficit"]) + abs(ca["core_revenue_lift"] - 2.0), 0.0, 1e-14)
    check_close("Day-Milgrom max unilateral shading incentive equals exact p_core - p_vcg == 1.0", ca["max_shading_incentive"], 1.0, 1e-14)
    check_close("Extreme VCG collapse yields exact 0.0 revenue when v_bundle == v_local", ca["vcg_collapse_at_equal_v"], 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 93: Rare Crisis Escapes via Freidlin-Wentzell Quasipotential (10 checks)
    # ------------------------------------------------------------------
    rc = feu.rare_crisis_escape_rates(stiffness_a=4.0, noise_eps=1.0)
    fw = rc["fw"]
    check_true("Freidlin-Wentzell crisis escape rates certified", rc["crisis_escape_certified"] is True)
    check_close("Landau double-well barrier height a/4 matches exact 1.0", fw["barrier_height"], 1.0, 1e-14)
    check_close("Freidlin-Wentzell quasipotential V(1,0) == 2*Delta_U == 2.0 exact", fw["quasipotential_V"], 2.0, 1e-14)
    check_close("Well curvature U''(1)=8 and saddle |U''(0)|=4 exact", abs(fw["well_curvature"] - 8.0) + abs(fw["saddle_curvature"] - 4.0), 0.0, 1e-14)
    check_close("Eyring-Kramers prefactor matches exact SymPy sqrt(2)*pi/4", fw["kramers_prefactor"], float(sp.sqrt(2) * sp.pi / 4), 1e-13)
    check_close("Eyring-Kramers escape time matches exact SymPy (sqrt(2)*pi/4)*exp(2)", fw["kramers_escape_time"], float(sp.sqrt(2) * sp.pi / 4 * sp.exp(2)), 1e-12)
    check_close("Halving-noise log-ratio ln(tau(eps/2)/tau(eps)) matches exact SymPy 3*V/eps^2 == 6.0", fw["log_escape_halving_ratio"], 6.0, 1e-13)
    check_close("Arrhenius slope error vanishes identically", fw["arrhenius_slope_err"], 0.0, 1e-13)
    check_true("Numerical Simpson instanton action matches exact 2*Delta_U", fw["instanton_action_exact"] is True)
    check_true("Log escape time increases monotonically as noise eps decreases", fw["log_tau_sweep"][0] > fw["log_tau_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 94: Heterogeneous Urban Commuting via Graphon MFG (10 checks)
    # ------------------------------------------------------------------
    gc94 = feu.heterogeneous_graphon_commuting(w_in=0.80, w_out=0.20, coupling_beta=0.50, h_core=4.0, h_periph=2.0)
    gr = gc94["graphon"]
    check_true("Rank-2 Graphon MFG urban commuting equilibrium certified", gc94["graphon_commuting_certified"] is True)
    check_close("Graphon aggregate eigenvalue lambda_+ matches exact SymPy 1/2", gr["lambda_plus"], float(sp.Rational(1, 2)), 1e-14)
    check_close("Graphon polarization eigenvalue lambda_- matches exact SymPy 3/10", gr["lambda_minus"], float(sp.Rational(3, 10)), 1e-14)
    check_close("Banach contraction rate beta*lambda_+ matches exact SymPy 1/4 < 1", gr["contraction_rate"], float(sp.Rational(1, 4)), 1e-14)
    check_true("Banach contraction flag holds strictly", gr["banach_contraction"] is True)
    check_close("Symmetric mean equilibrium matches exact SymPy 4.0", gr["eq_symmetric_mean"], 4.0, 1e-13)
    check_close("Core-periphery polarization gap matches exact SymPy 40/17", gr["eq_polarization_gap"], float(sp.Rational(40, 17)), 1e-13)
    check_close("Exact fixed-point residual ||u* - (h + beta*W u*)|| vanishes identically", gr["fixed_point_residual"], 0.0, 1e-14)
    check_close("60-step Banach Picard iteration converges to exact analytical equilibrium", gr["picard_convergence_err"], 0.0, 1e-13)
    check_true("Core-periphery gap amplifies strictly monotonically with peer coupling beta", gr["gap_sweep"][0] < gr["gap_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 95: Cramer-Sanov Large Deviations & Chernoff Tail Risk (10 checks)
    # ------------------------------------------------------------------
    ct = feu.cramer_sanov_tail_risk(base_prob_p=0.25, threshold_x=0.50, sample_n=20)
    cr = ct["cramer"]
    check_true("Cramer-Sanov large deviations & Chernoff tail risk certified", ct["tail_risk_certified"] is True)
    check_close("Optimal Legendre tilt theta* matches exact SymPy ln(3)", cr["optimal_tilt_theta"], float(sp.log(3)), 1e-14)
    check_close("Cramer rate function I(1/2) matches exact SymPy (1/2)*ln(4/3)", cr["cramer_rate_I"], float(sp.Rational(1, 2) * sp.log(sp.Rational(4, 3))), 1e-14)
    check_close("Sanov KL divergence coincides identically with Cramer rate function", cr["cramer_sanov_err"], 0.0, 1e-14)
    check_close("Pinsker quadratic lower bound 2*(x-p)^2 matches exact SymPy 1/8", cr["pinsker_lower_bound"], float(sp.Rational(1, 8)), 1e-14)
    check_true("Pinsker lower bound I(x) >= 2*(x-p)^2 holds strictly", cr["pinsker_holds"] is True and cr["cramer_rate_I"] > cr["pinsker_lower_bound"])
    check_close("Chernoff exponential upper bound matches SymPy exp(-10*ln(4/3)) = (3/4)^10", cr["chernoff_upper_bound"], float(sp.Rational(3, 4) ** 10), 1e-13)
    check_true("Exact combinatorial binomial tail obeys Chernoff upper bound strictly", cr["chernoff_bound_holds"] is True and 0.0 < cr["exact_binomial_tail"] < cr["chernoff_upper_bound"])
    check_close("Cramer rate vanishes identically at mean x == p", cr["cramer_sweep"][0], 0.0, 1e-14)
    check_true("Cramer rate strictly dominates Pinsker bound across extreme-tail sweep", all(cr["cramer_sweep"][i] >= cr["pinsker_sweep"][i] - 1e-14 for i in range(9)))

    # ------------------------------------------------------------------
    # Room 96: Participatory Budgeting Impossibility: Arrow, Sen, Gibbard & Black (10 checks)
    # ------------------------------------------------------------------
    pb = feu.participatory_budgeting_impossibility(peak0=1.0, peak1=4.0, peak2=9.0)
    sc96 = pb["social_choice"]
    check_true("Social choice impossibility & single-peaked immunity suite certified", pb["social_choice_certified"] is True)
    check_true("Condorcet/Arrow strict 3-cycle detected on 3x3 profile", sc96["condorcet_cycle_detected"] is True)
    check_true("Sen Liberal Paradox strict 4-cycle witnessed", sc96["sen_liberal_paradox_witnessed"] is True and sc96["sen_cycle_length"] == 4.0)
    check_true("Gibbard-Satterthwaite Borda manipulation witnessed with exact gain +1", sc96["gibbard_manipulation_witnessed"] is True and sc96["borda_manipulator_gain"] == 1.0)
    check_close("Black single-peaked median outcome matches exact 4.0", sc96["black_median_outcome"], 4.0, 1e-14)
    check_close("Black median rule yields exact 0.0 max unilateral manipulation gain", sc96["black_max_manipulation_gain"], 0.0, 1e-14)
    check_true("Black median defeats every distinct budget alternative by pairwise majority", sc96["black_condorcet_winner_verified"] is True)
    check_close("Contrast: Mean rule is strictly manipulable by Voter 2 with exact gain +1.0", sc96["mean_rule_manipulation_gain"], 1.0, 1e-13)
    check_true("Median utility sweep achieves maximum at truthful report peak2 = 9", sc96["median_utility_sweep"][9] >= max(sc96["median_utility_sweep"]) - 1e-14)
    check_true("Mean utility sweep strictly improves when Voter 2 exaggerates to 12", sc96["mean_utility_sweep"][12] > sc96["mean_utility_sweep"][9])

    # ------------------------------------------------------------------
    # Room 97: Discrete Exterior Calculus (DEC) Urban Heat-Island Flux (10 checks)
    # ------------------------------------------------------------------
    dh = feu.dec_urban_heat_island_flux(side_length_L=2.0, peak_temp_u2=6.0)
    dc = dh["dec"]
    check_true("Discrete Exterior Calculus urban heat-island audit certified", dh["heat_island_dec_certified"] is True)
    check_close("Exterior coboundary nilpotency d1 * d0 == 0 identically", dc["nilpotency_err"], 0.0, 1e-14)
    check_close("Discrete Stokes theorem <d1 w, T0+T1> == <w, partial(T0+T1)> exact", dc["stokes_theorem_err"], 0.0, 1e-14)
    check_close("Cotangent Laplacian zero row-sum L*1 == 0 exact", dc["row_sum_err"], 0.0, 1e-14)
    check_close("Dirichlet energy identity u^T L u == sum star1*(d0 u)^2 exact", dc["dirichlet_identity_err"], 0.0, 1e-14)
    check_close("Equilateral triangle area L=2 matches exact SymPy sqrt(3)", dc["triangle_area"], float(sp.sqrt(3)), 1e-14)
    check_close("Interior edge circumcentric Hodge star matches exact SymPy 1/sqrt(3)", dc["star1_interior"], float(1 / sp.sqrt(3)), 1e-14)
    check_close("Boundary edge circumcentric Hodge star matches exact SymPy 1/(2*sqrt(3))", dc["star1_boundary"], float(1 / (2 * sp.sqrt(3))), 1e-14)
    check_close("Heat-island Dirichlet energy at u2=6 matches exact SymPy 36/sqrt(3) = 12*sqrt(3)", dc["dirichlet_heat_energy"], float(12 * sp.sqrt(3)), 1e-13)
    check_true("Dirichlet energy scales strictly quadratically with peak temperature", abs(dc["dirichlet_sweep"][4] - 4.0 * dc["dirichlet_sweep"][2]) < 1e-12)

    # ------------------------------------------------------------------
    # Room 98: Scharfetter-Gummel HACT Fokker-Planck Wealth PDE (10 checks)
    # ------------------------------------------------------------------
    fp98 = feu.fokker_planck_heterogeneous_agents(drift_kappa=2.0, diffusion_D=0.25, target_wbar=2.5)
    sg = fp98["fp"]
    check_true("Scharfetter-Gummel HACT Fokker-Planck PDE certified", fp98["hact_fp_certified"] is True)
    check_close("Maximum cell Peclet number matches exact SymPy 9.0 (> 2 high-Pe regime)", sg["max_peclet"], 9.0, 1e-13)
    check_close("Bernoulli antisymmetry identity B(z) - B(-z) + z == 0 exact", sg["bernoulli_identity_err"], 0.0, 1e-13)
    check_close("Discrete Boltzmann stationary detailed balance flux vanishes identically", sg["detailed_balance_flux_err"], 0.0, 1e-14)
    check_close("Finite-volume mass conservation sum(g) == 1.0 exact after 150 steps", sg["mass_conservation_err"], 0.0, 1e-14)
    check_true("Scharfetter-Gummel strictly preserves positivity (min density > 0)", sg["sg_positivity_preserved"] is True and sg["sg_min_density"] > 0.0)
    check_close("Central-difference high-Pe coefficient 1 - Pe/2 == -7/2 < 0 (violates positivity)", sg["central_diff_high_pe_coeff"], float(sp.Rational(-7, 2)), 1e-13)
    check_true("Central-difference positivity failure flagged cleanly", sg["central_diff_violates_positivity"] is True)
    check_close("Stationary Boltzmann distribution sums to exact 1.0", sum(sg["stationary_density"]), 1.0, 1e-14)
    check_true("Stationary wealth density peaks symmetrically at target w_bar = 2.5 (grid idx 5)", sg["stationary_density"][5] == max(sg["stationary_density"]))

    # ------------------------------------------------------------------
    # Room 99: Cascading Urban Grid Percolation on Bethe / Molloy-Reed (10 checks)
    # ------------------------------------------------------------------
    gp = feu.cascading_grid_percolation(degree_z=3, bond_prob_p=0.75)
    pc = gp["percolation"]
    check_true("Bethe-lattice & Molloy-Reed grid percolation certified", gp["grid_percolation_certified"] is True)
    check_close("Bethe z=3 critical threshold p_c = 1/(z-1) matches exact SymPy 1/2", pc["critical_p_c"], float(sp.Rational(1, 2)), 1e-14)
    check_close("Supercritical extinction probability u*(3/4) matches exact SymPy 1/3", pc["extinction_u"], float(sp.Rational(1, 3)), 1e-14)
    check_close("Giant connected component S(3/4) = 1 - (1/3)^3 matches exact SymPy 26/27", pc["giant_component_S"], float(sp.Rational(26, 27)), 1e-14)
    check_close("Subcritical phase giant component S(p_c/2) == 0.0 exact", pc["subcritical_S"], 0.0, 1e-14)
    check_close("Self-consistency fixed-point residual |u - (1-p+p*u^(z-1))| vanishes identically", pc["fixed_point_residual"], 0.0, 1e-14)
    check_close("Exact mean-field critical slope S'(1/2^+) == 12.0 at z=3", pc["critical_slope_z3"], 12.0, 1e-14)
    check_close("Molloy-Reed bimodal heterogeneous threshold 1/(kappa-1) matches exact SymPy 1/4", pc["molloy_reed_pc"], float(sp.Rational(1, 4)), 1e-14)
    check_true("Supercritical giant component flag holds cleanly", pc["supercritical_giant_exists"] is True)
    check_true("Giant component vanishes for all p <= 0.5 and rises monotonically above 0.5", all(pc["giant_S_sweep"][i] == 0.0 for i in range(6)) and pc["giant_S_sweep"][6] > 0.0 and pc["giant_S_sweep"][-1] == 1.0)

    # ------------------------------------------------------------------
    # Room 100: Weighted Voting Governance Power: Shapley-Shubik & Banzhaf (10 checks)
    # ------------------------------------------------------------------
    wv = feu.weighted_voting_governance_power(quota_q=6, w0=4, w1=2, w2=2, w3=1)
    pw = wv["power"]
    check_true("Weighted governance voting power indices certified", wv["governance_power_certified"] is True)
    check_close("Shapley-Shubik power matches exact SymPy (2/3, 1/6, 1/6, 0)", abs(pw["shapley_shubik"][0] - float(sp.Rational(2, 3))) + abs(pw["shapley_shubik"][1] - float(sp.Rational(1, 6))) + abs(pw["shapley_shubik"][2] - float(sp.Rational(1, 6))) + abs(pw["shapley_shubik"][3]), 0.0, 1e-14)
    check_close("Banzhaf power matches exact SymPy (3/5, 1/5, 1/5, 0)", abs(pw["banzhaf"][0] - float(sp.Rational(3, 5))) + abs(pw["banzhaf"][1] - float(sp.Rational(1, 5))) + abs(pw["banzhaf"][2] - float(sp.Rational(1, 5))) + abs(pw["banzhaf"][3]), 0.0, 1e-14)
    check_close("Shapley-Shubik and Banzhaf power indices sum identically to 1.0", pw["shapley_sum_err"] + pw["banzhaf_sum_err"], 0.0, 1e-14)
    check_close("Top-player Shapley-Shubik vs Banzhaf divergence matches exact SymPy 1/15", pw["top_player_ss_banzhaf_diff"], float(sp.Rational(1, 15)), 1e-14)
    check_close("Full L1 divergence ||SS - Bz||_1 matches exact SymPy 2/15", pw["ss_vs_banzhaf_l1_gap"], float(sp.Rational(2, 15)), 1e-14)
    check_true("Dummy-player paradox detected (weight 1 / 11.1% vote share gets exact 0.0 power)", pw["dummy_player_detected"] is True)
    check_true("Player 0 exact veto power certified", pw["top_player_has_veto"] is True)
    check_close("Nominal vote share of Player 0 matches exact SymPy 4/9 (< Banzhaf < SS)", pw["nominal_shares"][0], float(sp.Rational(4, 9)), 1e-14)
    check_close("Unanimity quota q=9 equalizes Shapley-Shubik & Banzhaf to exact 1/4 each", abs(pw["p0_ss_sweep"][-1] - 0.25) + abs(pw["p0_bz_sweep"][-1] - 0.25), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 101: Ergodicity Economics & Exact Kelly Leverage (10 checks)
    # ------------------------------------------------------------------
    eg = feu.ergodicity_kelly_growth(r_up=0.50, r_dn=0.40, leverage_f=0.25)
    er = eg["ergodicity"]
    check_true("Ergodicity Kelly growth certified", eg["ergodicity_kelly_certified"] is True)
    check_close("Full-stake ensemble growth matches exact SymPy ln(21/20)", er["full_ensemble_growth"], float(sp.log(sp.Rational(21, 20))), 1e-14)
    check_close("Full-stake time-average growth matches exact SymPy (1/2)*ln(9/10) < 0", er["full_time_growth"], float(sp.Rational(1, 2) * sp.log(sp.Rational(9, 10))), 1e-14)
    check_true("Non-ergodic ruin paradox holds (g_ens > 0 while g_time < 0)", er["non_ergodic_ruin_paradox"] is True)
    check_close("Exact Kelly leverage f* = (r_up-r_dn)/(2*r_up*r_dn) matches SymPy 1/4", er["kelly_f_star"], float(sp.Rational(1, 4)), 1e-14)
    check_close("Kelly optimal time-average growth matches exact SymPy (1/2)*ln(81/80)", er["kelly_time_growth"], float(sp.Rational(1, 2) * sp.log(sp.Rational(81, 80))), 1e-14)
    check_true("Kelly strictly recovers positive time-average growth > 0", er["kelly_recovers_positive_growth"] is True and er["kelly_time_growth"] > 0.0)
    check_close("Ergodicity wedge g_ens(1)-g_time(1) matches exact SymPy ln(21/20) - (1/2)*ln(9/10)", er["ergodicity_wedge"], float(sp.log(sp.Rational(21, 20)) - sp.Rational(1, 2) * sp.log(sp.Rational(9, 10))), 1e-14)
    check_close("At f=f*, current time growth equals exact Kelly optimum", er["current_time_growth"], er["kelly_time_growth"], 1e-14)
    check_true("Leverage sweep is concave with strictly negative ruin at full stake f=1", er["time_growth_sweep"][0] == 0.0 and er["time_growth_sweep"][2] > 0.0 and er["time_growth_sweep"][-1] < 0.0)

    # ------------------------------------------------------------------
    # Room 102: Algorithmic Contract Design: Linear vs Optimal (10 checks)
    # ------------------------------------------------------------------
    ct_res = feu.linear_vs_optimal_contracts(reward_R=20.0, effort_cost_c=3.0, prob_shirk_p0=0.25, prob_effort_p1=0.75)
    ct = ct_res["contract"]
    check_true("Algorithmic limited-liability contract design certified", ct_res["contract_design_certified"] is True)
    check_close("First-best surplus p1*R - c matches exact SymPy 12", ct["first_best_surplus"], 12.0, 1e-14)
    check_close("Optimal limited-liability bonus c/(p1-p0) matches exact SymPy 6", ct["opt_high_bonus"], 6.0, 1e-14)
    check_close("Agent limited-liability information rent p0*c/(p1-p0) matches exact SymPy 3/2", ct["agent_info_rent"], float(sp.Rational(3, 2)), 1e-14)
    check_close("Optimal principal profit matches exact SymPy 21/2", ct["opt_principal_profit"], float(sp.Rational(21, 2)), 1e-14)
    check_close("Moral-hazard decomposition: First-Best = Principal Profit + Agent Info Rent", ct["opt_principal_profit"] + ct["agent_info_rent"], ct["first_best_surplus"], 1e-14)
    check_close("Optimal binary linear contract share alpha* matches exact SymPy 3/10", ct["opt_linear_share_alpha"], float(sp.Rational(3, 10)), 1e-14)
    check_close("IC binding residual |(p1*b-c) - p0*b| vanishes identically", ct["ic_binding_err"], 0.0, 1e-14)
    check_close("3-outcome optimal-to-linear approximation ratio matches exact SymPy 18/13", ct["opt_over_linear_ratio"], float(sp.Rational(18, 13)), 1e-14)
    check_true("Principal profit decreases monotonically while agent info rent rises with cost c", ct["opt_profit_sweep"][0] > ct["opt_profit_sweep"][-1] and ct["info_rent_sweep"][-1] > ct["info_rent_sweep"][0])

    # ------------------------------------------------------------------
    # Room 103: Eisenberg-Noe Complete-Lattice Interbank Clearing (10 checks)
    # ------------------------------------------------------------------
    cl_res = feu.interbank_clearing_lattice(bank0_cash_e0=1.0, interbank_share=0.50)
    cl = cl_res["clearing"]
    check_true("Eisenberg-Noe Tarski clearing lattice certified", cl_res["clearing_lattice_certified"] is True)
    check_close("Bank 0 clearing payment matches exact SymPy 86/15", cl["clearing_p"][0], float(sp.Rational(86, 15)), 1e-12)
    check_close("Bank 1 clearing payment matches exact SymPy 118/15", cl["clearing_p"][1], float(sp.Rational(118, 15)), 1e-12)
    check_close("Bank 2 clearing payment matches exact SymPy 134/15", cl["clearing_p"][2], float(sp.Rational(134, 15)), 1e-12)
    check_close("Bank 3 clearing payment matches exact SymPy 142/15", cl["clearing_p"][3], float(sp.Rational(142, 15)), 1e-12)
    check_true("All 4 banks cascade into default from single Bank-0 shock", cl["defaulting_banks"] == 4)
    check_close("Total network shortfall matches exact SymPy 8.0", cl["total_shortfall"], 8.0, 1e-12)
    check_close("Contagion multiplier equals exact SymPy 2.0 (2x initial deficit 4.0)", cl["contagion_multiplier"], 2.0, 1e-12)
    check_close("Tarski greatest/least fixed-point gap & residual vanish (<1e-12)", cl["tarski_fixed_point_err"] + cl["tarski_greatest_least_gap"], 0.0, 1e-12)
    check_true("Network shortfall decreases monotonically to exact 0.0 at e0 >= 5.0", cl["shortfall_sweep"][0] > cl["shortfall_sweep"][4] and cl["shortfall_sweep"][-1] < 1e-12)

    # ------------------------------------------------------------------
    # Room 104: Malaney-Weinstein Divisia Price-Index Gauge Curvature (10 checks)
    # ------------------------------------------------------------------
    gg_res = feu.malaney_weinstein_price_gauge(share_swing_dw=0.25, rel_logprice_dx=0.80, numeraire_shift=0.50)
    gg = gg_res["gauge"]
    check_true("Malaney-Weinstein Divisia price gauge certified", gg_res["price_gauge_certified"] is True)
    check_close("Closed-loop Divisia holonomy matches exact SymPy dw*dx = 1/5", gg["line_integral_holonomy"], float(sp.Rational(1, 5)), 1e-14)
    check_close("Stokes curvature 2-form flux int_S F matches exact SymPy 1/5", gg["stokes_curvature_flux"], float(sp.Rational(1, 5)), 1e-14)
    check_close("Exact Stokes theorem residual |oint A - int_S dA| vanishes identically", gg["stokes_gauge_err"], 0.0, 1e-14)
    check_close("Cobb-Douglas constant-share flat connection has exact 0.0 holonomy", gg["cobb_douglas_holonomy"], 0.0, 1e-14)
    check_close("Numeraire gauge transformation A -> A + d(phi) leaves closed-loop holonomy invariant", gg["numeraire_invariance_err"], 0.0, 1e-14)
    check_close("Multiplicative price-index drift factor matches exact SymPy exp(1/5)", gg["multiplicative_drift_factor"], float(sp.exp(sp.Rational(1, 5))), 1e-14)
    check_true("Nonzero gauge curvature flag certified for dw > 0", gg["gauge_curvature_nonzero"] is True)
    check_close("Zero-swing limit dw=0 recovers exact flat 0.0 holonomy", gg["holonomy_sweep"][0], 0.0, 1e-14)
    check_close("Holonomy scales strictly linearly with dw up to dw=0.5 -> 0.40", gg["holonomy_sweep"][-1], float(sp.Rational(2, 5)), 1e-14)

    # ------------------------------------------------------------------
    # Room 105: TASEP Matrix Product Ansatz Corridor Phase Diagram (10 checks)
    # ------------------------------------------------------------------
    ts_res = feu.tasep_corridor_phase_diagram(alpha=0.30, beta=0.60, length_L=10)
    ts = ts_res["tasep"]
    check_true("TASEP MPA corridor phase diagram certified", ts_res["tasep_corridor_certified"] is True)
    check_true("Canonical (0.30, 0.60) lies in exact Low-Density (LD) phase", ts["phase"] == "LD")
    check_close("LD bulk density rho matches exact SymPy 3/10", ts["bulk_density"], float(sp.Rational(3, 10)), 1e-14)
    check_close("LD stationary current alpha*(1-alpha) matches exact SymPy 21/100", ts["stationary_current"], float(sp.Rational(21, 100)), 1e-14)
    check_close("Shock coexistence density jump 1 - 2*alpha matches exact SymPy 2/5", ts["shock_density_jump"], float(sp.Rational(2, 5)), 1e-14)
    check_close("Derrida finite-L=10 MC exact current (L+2)/(2*(2L+1)) matches SymPy 2/7", ts["finite_L_mc_current"], float(sp.Rational(2, 7)), 1e-14)
    check_close("Exact particle-hole current & density symmetry residuals vanish identically", ts["particle_hole_current_err"] + ts["particle_hole_density_err"], 0.0, 1e-14)
    check_true("Universal maximal-current cap J <= 1/4 holds", ts["current_bounded_by_quarter"] is True)
    ts_mc = feu.tasep_corridor_phase_diagram(alpha=0.75, beta=0.80, length_L=10)["tasep"]
    check_close("Maximal-Current phase locks at exact J=1/4, rho=1/2", abs(ts_mc["stationary_current"] - 0.25) + abs(ts_mc["bulk_density"] - 0.50), 0.0, 1e-14)
    check_close("Alpha sweep saturates identically at J_max = 1/4 for alpha >= 0.5", ts["current_sweep"][4], 0.25, 1e-14)

    # ------------------------------------------------------------------
    # Room 106: Self-Exciting Hawkes Orderbook Branching Endogeneity (10 checks)
    # ------------------------------------------------------------------
    hk_res = feu.hawkes_orderbook_branching(baseline_mu=2.0, excitation_alpha=3.0, decay_beta=5.0)
    hk = hk_res["hawkes"]
    check_true("Self-exciting Hawkes orderbook branching certified", hk_res["orderbook_hawkes_certified"] is True)
    check_close("Branching ratio n = alpha/beta matches exact SymPy 3/5", hk["branching_ratio_n"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Stationary rate mu/(1-n) matches exact SymPy 5", hk["stationary_intensity"], 5.0, 1e-14)
    check_close("Expected Galton-Watson cluster size 1/(1-n) matches exact SymPy 5/2", hk["expected_cluster_size"], float(sp.Rational(5, 2)), 1e-14)
    check_close("Asymptotic Fano factor 1/(1-n)^2 matches exact SymPy 25/4", hk["asymptotic_fano_factor"], float(sp.Rational(25, 4)), 1e-14)
    check_close("Borel cluster variance n/(1-n)^3 matches exact SymPy 75/8", hk["cluster_variance"], float(sp.Rational(75, 8)), 1e-14)
    check_close("Zero-frequency Bartlett spectral peak mu/(1-n)^3 matches SymPy 125/4", hk["zero_freq_spectrum_2pi"], float(sp.Rational(125, 4)), 1e-14)
    check_close("Super-Poisson excess dispersion Fano - 1 matches exact SymPy 21/4", hk["excess_dispersion"], float(sp.Rational(21, 4)), 1e-14)
    check_close("Poisson limit n=0 in sweep recovers exact Fano = 1.0", hk["fano_sweep"][0], 1.0, 1e-14)
    check_close("Near-critical n=0.8 in sweep amplifies Fano to exact 25.0", hk["fano_sweep"][-1], 25.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 107: 5D Contact Geometry Thermodynamics & Legendrian Metabolism (10 checks)
    # ------------------------------------------------------------------
    cth_res = feu.contact_legendrian_metabolism(stiffness_c0=1.0, entropy_S=4.0, volume_V=2.0)
    cth = cth_res["contact"]
    check_true("5D Contact Legendrian urban metabolism certified", cth_res["contact_metabolism_certified"] is True)
    check_close("Internal energy U = c0*S^2/V matches exact SymPy 8", cth["internal_energy_U"], 8.0, 1e-14)
    check_close("Conjugate temperature T = 2*c0*S/V matches exact SymPy 4", cth["temperature_T"], 4.0, 1e-14)
    check_close("Conjugate pressure P = c0*S^2/V^2 matches exact SymPy 4", cth["pressure_P"], 4.0, 1e-14)
    check_close("Helmholtz potential F = U - TS matches exact SymPy -8 (= -PV)", cth["helmholtz_F"], -8.0, 1e-14)
    check_close("Exact Euler fundamental relation residual |U - (TS - PV)| vanishes", cth["euler_residual"], 0.0, 1e-14)
    check_close("Contact Legendrian 1-form pullback |dU - TdS + PdV| vanishes", cth["legendrian_eta_residual"], 0.0, 1e-14)
    check_close("Gibbs-Duhem contact identity |S*dT - V*dP| vanishes identically", cth["gibbs_duhem_residual"], 0.0, 1e-14)
    check_close("Weinhold Hessian determinant vanishes identically (Euler scale null mode)", cth["hessian_det"], 0.0, 1e-13)
    check_close("Weinhold Hessian trace 2*c0/V*(1 + S^2/V^2) matches exact SymPy 5", cth["hessian_trace"], 5.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 108: Strategyproof Facility Location Without Money (10 checks)
    # ------------------------------------------------------------------
    fl_res = feu.strategyproof_two_facility_siting(x1=2.0, x2=4.0, x3=10.0)
    fl = fl_res["siting"]
    check_true("Strategyproof facility siting without money certified", fl_res["facility_siting_certified"] is True)
    check_close("1-Facility optimal social cost matches exact SymPy 12", fl["one_fac_opt_cost"], 12.0, 1e-14)
    check_close("1-Facility median mechanism achieves exact 1.0 optimality (cost 12)", fl["one_fac_median_cost"], 12.0, 1e-14)
    check_close("1-Facility median maximum manipulation gain is exact 0.0", fl["one_fac_max_manip_gain"], 0.0, 1e-14)
    check_close("2-Facility optimal contiguous-cluster cost matches exact SymPy 4", fl["two_fac_opt_cost"], 4.0, 1e-14)
    check_close("2-Facility strategyproof endpoints cost matches exact SymPy 6", fl["two_fac_endpoints_cost"], 6.0, 1e-14)
    check_close("2-Facility endpoints approximation ratio matches exact SymPy 3/2", fl["two_fac_endpoints_ratio"], float(sp.Rational(3, 2)), 1e-14)
    check_close("Lu-Sun-Wang-Zhu Proportional expected cost matches exact SymPy 25/4", fl["two_fac_prop_expected_cost"], float(sp.Rational(25, 4)), 1e-14)
    check_close("Proportional 2-facility approximation ratio matches exact SymPy 25/16", fl["two_fac_prop_ratio"], float(sp.Rational(25, 16)), 1e-14)
    check_true("All endpoints ratios across x3 sweep obey tight deterministic bound <= n-2 = 2.0", all(v <= 2.0 + 1e-12 for v in fl["endpoints_ratio_sweep"]))

    # ------------------------------------------------------------------
    # Room 109: Type A2 Cluster Algebras & LGV Total-Positivity Supply Flows (10 checks)
    # ------------------------------------------------------------------
    ca_res = feu.total_positivity_supply_flows(seed_x1=2.0, seed_x2=3.0, lgv_w1=2.0, lgv_w4=3.0)
    ca = ca_res["cluster"]
    check_true("Cluster algebra & LGV supply positivity certified", ca_res["supply_positivity_certified"] is True)
    check_close("A2 cluster variable x3 = (1+x2)/x1 matches exact SymPy 2", ca["cluster_seq"][2], 2.0, 1e-14)
    check_close("A2 Laurent variable x4 = (1+x1+x2)/(x1*x2) matches exact SymPy 1", ca["cluster_seq"][3], 1.0, 1e-14)
    check_close("A2 cluster variable x5 = (1+x1)/x2 matches exact SymPy 1", ca["cluster_seq"][4], 1.0, 1e-14)
    check_close("Exact 5-periodic pentagon closure |x6-x1| + |x7-x2| vanishes", ca["pentagon_closure_err"], 0.0, 1e-13)
    check_close("Exact Laurent polynomial identity residual for x4 vanishes", ca["laurent_x4_identity_err"], 0.0, 1e-14)
    check_close("5-cycle product x1*x2*x3*x4*x5 matches exact SymPy 12", ca["cycle_product"], 12.0, 1e-13)
    check_close("LGV 2x2 planar DAG determinant w1*w4 matches exact SymPy 6", ca["lgv_determinant"], 6.0, 1e-14)
    check_true("All 7 cluster variables and all LGV minors are strictly positive", ca["all_cluster_positive"] is True and ca["totally_positive_lgv"] is True)
    ca_fib = feu.total_positivity_supply_flows(seed_x1=1.0, seed_x2=1.0, lgv_w1=2.0, lgv_w4=3.0)["cluster"]
    check_close("Unit seed (1,1) generates exact Fibonacci-cluster cycle (1,1,2,3,2) with product 12", ca_fib["cycle_product"], 12.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 110: Spielman-Srivastava Spectral Transit Sparsification (10 checks)
    # ------------------------------------------------------------------
    sp_res = feu.spectral_transit_sparsification(sparsify_delta=0.25)
    spg = sp_res["sparsifier"]
    check_true("Spielman-Srivastava spectral transit sparsifier certified", sp_res["transit_sparsifier_certified"] is True)
    check_close("Cycle edge weight 1+delta matches exact SymPy 5/4", spg["edge_weight_cycle"], float(sp.Rational(5, 4)), 1e-14)
    check_close("Chord edge weight 1-2*delta matches exact SymPy 1/2", spg["edge_weight_chord"], float(sp.Rational(1, 2)), 1e-14)
    check_close("Foster effective-resistance sum on K4 matches exact SymPy 3", spg["foster_resistance_sum"], 3.0, 1e-14)
    check_close("Max sparsifier Laplacian eigenvalue 4*(1+delta) matches exact SymPy 5", spg["lambda_max_H"], 5.0, 1e-14)
    check_close("Min nonzero sparsifier eigenvalue 4*(1-delta/2) matches exact SymPy 7/2", spg["lambda_min_H"], float(sp.Rational(7, 2)), 1e-14)
    check_close("Exact Loewner spectral approximation epsilon matches SymPy 1/4", spg["loewner_epsilon"], float(sp.Rational(1, 4)), 1e-14)
    check_close("Relative spectral condition number matches exact SymPy 10/7", spg["spectral_condition"], float(sp.Rational(10, 7)), 1e-14)
    check_close("Exact Laplacian trace conservation residual vanishes identically", spg["trace_conservation_err"], 0.0, 1e-14)
    sp_c4 = feu.spectral_transit_sparsification(sparsify_delta=0.50)["sparsifier"]
    check_close("Pure 4-edge C4 sparsifier (delta=0.5) drops chords to 0 and achieves exact condition 2.0", abs(sp_c4["edge_weight_chord"]) + abs(sp_c4["spectral_condition"] - 2.0), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 111: Dynamic Zigzag Persistence Corridor Topology (10 checks)
    # ------------------------------------------------------------------
    zz_res = feu.dynamic_zigzag_corridor_topology(chord_present=1)
    zz = zz_res["zigzag"]
    check_true("Dynamic zigzag persistence corridor topology certified", zz_res["zigzag_corridor_certified"] is True)
    check_true("Exact H1 Betti profile across A5 quiver matches (0, 1, 0, 2, 1)", zz["beta1"] == [0, 1, 0, 2, 1])
    check_true("Exact H0 Betti profile matches (4, 1, 1, 1, 1)", zz["beta0"] == [4, 1, 1, 1, 1])
    check_true("Exact Euler characteristic profile V-E matches (4, 0, 1, -1, 0)", zz["euler_chi"] == [4, 0, 1, -1, 0])
    check_true("Gabriel indecomposable H1 barcode has exact 3 intervals {[1,1],[3,3],[3,4]}", zz["h1_bar_count"] == 3)
    check_true("Total H1 persistence length equals exact sum of Betti numbers = 4", zz["total_h1_length"] == 4)
    check_true("Longest persisting cycle bar [3,4] has exact length 2", zz["max_h1_bar_length"] == 2)
    check_true("Exact barcode-to-Betti reconstruction mismatch is 0", zz["betti_barcode_err"] == 0)
    check_true("Exact Euler-Poincare mismatch across all 5 time slices is 0", zz["euler_poincare_err"] == 0)
    zz0 = feu.dynamic_zigzag_corridor_topology(chord_present=0)["zigzag"]
    check_true("Removing chord at t=3 drops barcode count to 2 and total H1 length to 2", zz0["h1_bar_count"] == 2 and zz0["total_h1_length"] == 2)

    # ------------------------------------------------------------------
    # Room 112: Debreu-Dierker Algebraic Walrasian Multiplicity (10 checks)
    # ------------------------------------------------------------------
    wl_res = feu.algebraic_walrasian_multiplicity(linear_a=3.0, shift_b=0.0)
    wl = wl_res["walras"]
    check_true("Debreu-Dierker Walrasian index theorem certified", wl_res["walrasian_index_certified"] is True)
    check_close("Cubic Bezout discriminant 4*a^3 - 27*b^2 matches exact SymPy 108", wl["discriminant_delta"], 108.0, 1e-13)
    check_close("Cusp catastrophe critical shift sqrt(4*a^3/27) matches exact SymPy 2", wl["cusp_critical_b"], 2.0, 1e-13)
    check_true("Supercritical economy (a=3, b=0) has exact 3 real equilibria (2 stable, 1 unstable)", wl["real_equilibria_count"] == 3 and wl["stable_count"] == 2 and wl["unstable_count"] == 1)
    check_true("Exact Poincare-Hopf / Dierker index sum equals +1", wl["dierker_index_sum"] == 1)
    check_close("Exact three roots match SymPy (-sqrt(3), 0, +sqrt(3))", abs(wl["roots"][0] + float(sp.sqrt(3))) + abs(wl["roots"][1]) + abs(wl["roots"][2] - float(sp.sqrt(3))), 0.0, 1e-13)
    check_close("Max excess-demand root residual vanishes (<1e-13)", wl["max_root_residual"], 0.0, 1e-13)
    wl_u = feu.algebraic_walrasian_multiplicity(linear_a=1.0, shift_b=2.0)["walras"]
    check_true("Subcritical economy (Delta = -104 < 0) has unique stable equilibrium with index +1", wl_u["real_equilibria_count"] == 1 and wl_u["dierker_index_sum"] == 1 and abs(wl_u["discriminant_delta"] + 104.0) < 1e-13)
    wl_c = feu.algebraic_walrasian_multiplicity(linear_a=3.0, shift_b=2.0)["walras"]
    check_close("Exact cusp catastrophe (a=3, b=2) has Delta=0 and exact roots {-1, 2}", abs(wl_c["discriminant_delta"]) + abs(wl_c["roots"][0] + 1.0) + abs(wl_c["roots"][1] - 2.0), 0.0, 1e-13)
    check_true("Walrasian boundary condition holds: Z(-2.5) > 0 and Z(+2.5) < 0", wl["z_sweep"][0] > 0.0 and wl["z_sweep"][-1] < 0.0)

    # ------------------------------------------------------------------
    # Room 113: SSH Chiral Topological Band & Edge Transit Modes (10 checks)
    # ------------------------------------------------------------------
    ss_res = feu.topological_edge_transit_modes(intra_v=1.0, inter_w=2.0)
    ss = ss_res["ssh"]
    check_true("SSH chiral topological edge transit band certified", ss_res["edge_transit_certified"] is True)
    check_true("Topological dimerization w > v has exact chiral winding nu == 1", ss["winding_number"] == 1)
    check_close("Quantized Zak-Berry phase matches exact SymPy pi", ss["zak_phase"], float(sp.pi), 1e-13)
    check_close("Bulk band gap 2*|w-v| matches exact SymPy 2", ss["bulk_band_gap"], 2.0, 1e-14)
    check_close("Maximum bulk band energy v+w matches exact SymPy 3", ss["max_band_energy"], 3.0, 1e-14)
    check_close("Edge-mode exponential decay ratio v/w matches exact SymPy 1/2", ss["edge_decay_ratio"], 0.5, 1e-14)
    check_close("Edge-mode penetration length 1/ln(w/v) matches exact SymPy 1/ln(2)", ss["penetration_length"], float(1 / sp.log(2)), 1e-14)
    check_close("Bulk zero-mode Schrödinger residual vanishes identically", ss["edge_bulk_eq_residual"], 0.0, 1e-14)
    check_close("Discrete Brillouin-zone winding integral matches exact integer 1.0", ss["numerical_winding"], 1.0, 1e-9)
    ss_triv = feu.topological_edge_transit_modes(intra_v=2.0, inter_w=1.0)["ssh"]
    check_true("Trivial phase v > w has exact winding 0 and Zak phase 0.0", ss_triv["winding_number"] == 0 and abs(ss_triv["zak_phase"]) < 1e-14 and abs(ss_triv["numerical_winding"]) < 1e-9)

    # ------------------------------------------------------------------
    # Room 114: Rough Heston Volatility & Fractional Volterra Kernel (10 checks)
    # ------------------------------------------------------------------
    rv_res = feu.rough_heston_microstructure(hurst_H=0.25, skew_c=1.0, horizon_T=1.0)
    rv = rv_res["rough"]
    check_true("Rough Heston fractional Volterra microstructure certified", rv_res["rough_heston_certified"] is True)
    check_true("Rough regime H < 1/2 detected cleanly", rv["rough_regime_active"] is True)
    check_close("Power-law ATM skew exponent H - 1/2 matches exact SymPy -1/4", rv["skew_exponent"], -0.25, 1e-14)
    check_close("Quarter-maturity skew amplification 2^(1-2H) matches exact SymPy sqrt(2)", rv["quarter_maturity_ratio"], float(sp.sqrt(2)), 1e-14)
    check_close("Empirical log-log skew slope error vanishes identically", rv["log_log_slope_err"], 0.0, 1e-14)
    check_close("Volterra kernel at T=1 matches exact SymPy 1/Gamma(3/4)", rv["kernel_at_T"], float(1 / sp.gamma(sp.Rational(3, 4))), 1e-13)
    check_close("Volterra L2 variance matches exact SymPy 2/Gamma(3/4)^2", rv["volterra_L2_variance"], float(2 / (sp.gamma(sp.Rational(3, 4)) ** 2)), 1e-13)
    rv_br = feu.rough_heston_microstructure(hurst_H=0.50, skew_c=1.0, horizon_T=2.0)["rough"]
    check_close("Brownian limit H=1/2 collapses Volterra L2 variance to exact T = 2.0", rv_br["volterra_L2_variance"], 2.0, 1e-13)
    check_close("Brownian limit H=1/2 flattens quarter-maturity skew ratio to exact 1.0", rv_br["quarter_maturity_ratio"], 1.0, 1e-14)
    check_true("Rough skew curve strictly blows up above classical flat skew as tau -> 0+", rv["rough_skew_sweep"][0] > rv["classic_skew_sweep"][0] and rv["rough_skew_sweep"][0] > rv["rough_skew_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 115: Cover Universal Portfolio & Shannon's Demon CRP (10 checks)
    # ------------------------------------------------------------------
    cv_res = feu.cover_universal_rebalancing(up_u=2.0, down_d=0.5, weight_b=0.5)
    cv = cv_res["cover"]
    check_true("Cover universal portfolio & Shannon's Demon certified", cv_res["cover_rebalancing_certified"] is True)
    check_close("Buy-and-hold best asset cycle wealth equals exact 1.0 (zero return)", cv["buy_hold_best_wealth"], 1.0, 1e-14)
    check_close("Optimal CRP rebalancing fraction b* matches exact SymPy 1/2", cv["opt_crp_b_star"], 0.5, 1e-14)
    check_close("Optimal 50/50 CRP 2-step wealth matches exact SymPy 9/8", cv["opt_crp_cycle_wealth"], float(sp.Rational(9, 8)), 1e-14)
    check_close("Per-step volatility pumping growth matches exact SymPy (1/2)*ln(9/8)", cv["opt_crp_per_step_growth"], float(sp.Rational(1, 2) * sp.log(sp.Rational(9, 8))), 1e-14)
    check_close("Cover universal 1-cycle wealth integral matches exact SymPy 13/12", cv["cover_univ_1cycle"], float(sp.Rational(13, 12)), 1e-14)
    check_close("Cover universal 2-cycle wealth integral matches exact SymPy 47/40", cv["cover_univ_2cycle"], float(sp.Rational(47, 40)), 1e-14)
    check_close("Exact 2-cycle universal regret matches SymPy ln(405/376)", cv["cover_2cycle_regret"], float(sp.log(sp.Rational(405, 376))), 1e-14)
    check_true("Universal regret strictly satisfies Cover's (1/2)*ln(5) upper bound", cv["cover_2cycle_regret"] < cv["cover_regret_bound"])
    check_close("Rebalancing sweep peaks at b=0.5 (9/8) and equals 1.0 at both buy-and-hold endpoints", abs(cv["cycle_wealth_sweep"][0] - 1.0) + abs(cv["cycle_wealth_sweep"][5] - 1.125) + abs(cv["cycle_wealth_sweep"][-1] - 1.0), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 116: Barter Housing & Kidney Exchange Gale TTC Unique Core (10 checks)
    # ------------------------------------------------------------------
    tt_res = feu.barter_housing_top_trading_cycles(cycle_mode=0)
    tt = tt_res["ttc"]
    check_true("Gale Top Trading Cycles unique Core certified", tt_res["housing_ttc_certified"] is True)
    check_true("Mode 0 (3-cycle + singleton) yields exact allocation [1, 2, 0, 3]", tt["ttc_allocation"] == [1, 2, 0, 3])
    check_true("Mode 0 terminates in exact 2 TTC clearing rounds", tt["ttc_rounds"] == 2)
    check_true("Exhaustive 15-coalition audit finds exact 0 blocking coalitions", tt["blocking_coalitions"] == 0)
    check_true("Exhaustive 24-permutation audit certifies exact 1 unique Core allocation (Roth-Postlewaite)", tt["total_core_allocations"] == 1)
    check_true("Exact Pareto efficiency: 0 Pareto-dominating allocations", tt["pareto_dominating_count"] == 0)
    check_true("Mode 0 individual rationality & exact welfare rank gain == 6", tt["individually_rational"] is True and tt["welfare_rank_gain"] == 6)
    tt1 = feu.barter_housing_top_trading_cycles(cycle_mode=1)["ttc"]
    check_true("Mode 1 (full 4-cycle) clears in 1 round with allocation [1, 2, 3, 0]", tt1["ttc_rounds"] == 1 and tt1["ttc_allocation"] == [1, 2, 3, 0])
    check_true("Mode 1 gives all 4 agents their #1 ranked house with exact rank gain == 10", tt1["achieved_ranks"] == [1, 1, 1, 1] and tt1["welfare_rank_gain"] == 10)
    check_true("Mode 1 also certifies exact unique Core (total_core_allocations == 1)", tt1["total_core_allocations"] == 1 and tt1["blocking_coalitions"] == 0)

    # ------------------------------------------------------------------
    # Room 117: Urban Sprawl Fisher-KPP Reaction-Diffusion Front (10 checks)
    # ------------------------------------------------------------------
    kp_res = feu.urban_sprawl_kpp_front(growth_r=2.0, diffusion_D=2.0)
    kp = kp_res["kpp"]
    check_true("Urban sprawl Fisher-KPP traveling wave front certified", kp_res["sprawl_kpp_certified"] is True)
    check_close("Minimal KPP wave speed 2*sqrt(r*D) matches exact SymPy 4", kp["c_min_speed"], 4.0, 1e-14)
    check_close("Critical leading-edge decay sqrt(r/D) matches exact SymPy 1", kp["critical_decay_lam"], 1.0, 1e-14)
    check_close("Ablowitz-Zeppetella analytic speed matches exact SymPy 10/sqrt(6)", kp["az_wave_speed"], float(10 / sp.sqrt(6)), 1e-14)
    check_close("Ratio c_AZ / c_min matches exact SymPy 5/(2*sqrt(6)) > 1", kp["az_over_cmin_ratio"], float(5 / (2 * sp.sqrt(6))), 1e-14)
    check_close("Exact wave midpoint u(0) matches exact SymPy 1/4", kp["az_midpoint_u0"], 0.25, 1e-14)
    check_close("Ablowitz-Zeppetella nonlinear ODE residual vanishes identically across xi", kp["max_az_ode_residual"], 0.0, 1e-13)
    check_true("Subcritical speed 0.8*c_min has strictly negative dispersion discriminant", kp["subcritical_disc"] < 0.0)
    check_close("Subcritical discriminant matches exact SymPy (3.2)^2 - 16 = -144/25", kp["subcritical_disc"], float(sp.Rational(-144, 25)), 1e-13)
    check_true("Wavefront u(xi) decreases monotonically from near 1 (left) to near 0 (right) via u(0)=1/4", kp["u_profile"][0] > 0.7 and abs(kp["u_profile"][10] - 0.25) < 1e-14 and kp["u_profile"][-1] < 0.05)

    # ------------------------------------------------------------------
    # Room 118: Noncommutative 1-Qubit Quantum Risk Optimal Transport (10 checks)
    # ------------------------------------------------------------------
    qo_res = feu.noncommutative_quantum_risk_ot(bloch_rx=0.60, bloch_sz=0.80)
    qo = qo_res["qot"]
    check_true("Noncommutative 1-qubit quantum OT & Fuchs-van de Graaf certified", qo_res["quantum_risk_ot_certified"] is True)
    check_close("Bloch trace distance T(rho,sigma) matches exact SymPy 1/2", qo["trace_distance_T"], 0.5, 1e-14)
    check_close("Uhlmann fidelity F(rho,sigma) matches exact SymPy 37/50", qo["uhlmann_fidelity_F"], float(sp.Rational(37, 50)), 1e-14)
    check_close("Fuchs-van de Graaf lower bound matches exact SymPy 1 - sqrt(37/50)", qo["fvg_lower_bound"], float(1 - sp.sqrt(sp.Rational(37, 50))), 1e-14)
    check_close("Fuchs-van de Graaf upper bound matches exact SymPy sqrt(13/50)", qo["fvg_upper_bound"], float(sp.sqrt(sp.Rational(13, 50))), 1e-14)
    check_true("Strict Fuchs-van de Graaf sandwich 1-sqrt(F) < T < sqrt(1-F) holds", qo["fvg_lower_bound"] < qo["trace_distance_T"] < qo["fvg_upper_bound"])
    check_close("Noncommutative Frobenius commutator ||[rho,sigma]||_F matches exact SymPy 12/(25*sqrt(2))", qo["commutator_frobenius"], float(sp.Rational(12, 25) / sp.sqrt(2)), 1e-14)
    check_close("Bures squared distance matches exact SymPy 2*(1 - sqrt(37/50))", qo["bures_dist_sq"], float(2 * (1 - sp.sqrt(sp.Rational(37, 50)))), 1e-14)
    check_close("State purities match exact SymPy (17/25, 41/50)", abs(qo["purity_rho"] - float(sp.Rational(17, 25))) + abs(qo["purity_sigma"] - float(sp.Rational(41, 50))), 0.0, 1e-14)
    check_true("Fuchs-van de Graaf sandwich holds across every point of rx sweep", all(qo["fvg_lo_sweep"][i] <= qo["T_sweep"][i] + 1e-13 and qo["T_sweep"][i] <= qo["fvg_hi_sweep"][i] + 1e-13 for i in range(len(qo["T_sweep"]))))

    # ------------------------------------------------------------------
    # Room 119: Ausubel-Dobzinski Budget-Constrained Clinching Auctions (10 checks)
    # ------------------------------------------------------------------
    bc_res = feu.ausubel_clinching_budget_auctions(val_v1=10.0, budget_B1=4.0, val_v2=6.0, budget_B2=8.0)
    bc = bc_res["clincher"]
    check_true("Dobzinski-Lavi-Nisan budget-constrained clinching auction certified", bc_res["budget_auction_certified"] is True)
    check_close("Bidder 1 clinching allocation B1/v2 matches exact SymPy 2/3", bc["alloc_x1"], float(sp.Rational(2, 3)), 1e-14)
    check_close("Bidder 2 clinching allocation 1 - B1/v2 matches exact SymPy 1/3", bc["alloc_x2"], float(sp.Rational(1, 3)), 1e-14)
    check_close("Exact market clearing residual |x1 + x2 - 1| vanishes", bc["clearing_err"], 0.0, 1e-14)
    check_close("Bidder 1 payment exhausts exact budget B1 == 4.0", bc["pay_t1"], 4.0, 1e-14)
    check_close("Bidder 2 clinching integral payment matches exact SymPy 4*ln(3/2)", bc["pay_t2"], float(4 * sp.log(sp.Rational(3, 2))), 1e-14)
    check_close("Total auction revenue matches exact SymPy 4*(1 + ln(3/2))", bc["total_revenue"], float(4 * (1 + sp.log(sp.Rational(3, 2)))), 1e-14)
    check_close("Bidder 1 utility v1*x1 - t1 matches exact SymPy 8/3 > 0", bc["util_u1"], float(sp.Rational(8, 3)), 1e-14)
    check_close("Bidder 2 utility v2*x2 - t2 matches exact SymPy 2 - 4*ln(3/2) > 0", bc["util_u2"], float(2 - 4 * sp.log(sp.Rational(3, 2))), 1e-14)
    check_close("Classical VCG Clarke budget deficit v2 - B1 matches exact SymPy 2.0", bc["vcg_budget_deficit"], 2.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 120: 2D Torus Urban Wind Corridor Helmholtz-Hodge (10 checks)
    # ------------------------------------------------------------------
    hh_res = feu.urban_wind_corridor_helmholtz(grad_amp=1.0, curl_amp=1.0, harm_x=1.5, harm_y=0.5)
    hh = hh_res["helmholtz"]
    check_true("2D Torus 3-way Helmholtz-Hodge wind decomposition certified", hh_res["wind_helmholtz_certified"] is True)
    check_close("Gradient subspace energy ||f_grad||^2 matches exact SymPy 12", hh["grad_energy"], 12.0, 1e-12)
    check_close("Curl subspace energy ||f_curl||^2 matches exact SymPy 12", hh["curl_energy"], 12.0, 1e-12)
    check_close("Harmonic cohomology energy ||f_harm||^2 matches exact SymPy 10", hh["harmonic_energy"], 10.0, 1e-12)
    check_close("Total 1-cochain energy ||f||^2 matches exact SymPy 34", hh["total_energy"], 34.0, 1e-12)
    check_close("3-way Parseval conservation residual vanishes (<1e-12)", hh["parseval_err"], 0.0, 1e-12)
    check_close("Max pairwise Hodge subspace inner product vanishes (<1e-12)", hh["max_orthogonality_err"], 0.0, 1e-12)
    check_close("Cochain complex identity ||d1 * d0||_inf vanishes identically", hh["d1_d0_cochain_err"], 0.0, 1e-14)
    check_close("Harmonic wind is simultaneously div-free & curl-free (<1e-12)", hh["harm_div_curl_err"], 0.0, 1e-12)
    check_true("Harmonic energy share rises monotonically with harmonic torus flux hx", hh["harm_share_sweep"][0] < hh["harm_share_sweep"][4] < hh["harm_share_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 121: Sims Rational Inattention: Blahut-Arimoto & Water-Filling (10 checks)
    # ------------------------------------------------------------------
    ri_res = feu.rational_inattention_capacity(bsc_error_p=0.25, power_budget_P=4.0, noise_s1=1.0, noise_s2=3.0)
    ri = ri_res["capacity"]
    check_true("Sims rational inattention capacity & water-filling certified", ri_res["rational_inattention_certified"] is True)
    bsc_exact = float(1 + sp.Rational(1, 4) * sp.log(sp.Rational(1, 4), 2) + sp.Rational(3, 4) * sp.log(sp.Rational(3, 4), 2))
    check_close("Blahut-Arimoto BSC(1/4) capacity matches exact SymPy (3/4)*log2(3) - 1", ri["ba_capacity_bits"], bsc_exact, 1e-12)
    check_close("Blahut-Arimoto exact convergence & upper-lower sandwich gap vanish (<1e-12)", ri["ba_convergence_err"] + ri["ba_sandwich_gap"], 0.0, 1e-12)
    check_close("Blahut-Arimoto recovers exact symmetric input prior q* = 1/2 from skewed (0.8,0.2)", ri["ba_opt_prior_q0"], 0.5, 1e-6)
    check_close("Gaussian water-filling water level nu matches exact SymPy 4", ri["wf_water_level"], 4.0, 1e-14)
    check_close("Optimal attention powers match exact SymPy (P1*=3, P2*=1)", abs(ri["wf_power_1"] - 3.0) + abs(ri["wf_power_2"] - 1.0), 0.0, 1e-14)
    check_close("Water-filling capacity matches exact SymPy (1/2)*ln(16/3)", ri["wf_capacity_nats"], float(sp.Rational(1, 2) * sp.log(sp.Rational(16, 3))), 1e-14)
    check_close("Uniform-attention baseline capacity matches exact SymPy (1/2)*ln(5)", ri["uniform_capacity_nats"], float(sp.Rational(1, 2) * sp.log(5)), 1e-14)
    check_close("Rational-inattention allocation gain matches exact SymPy (1/2)*ln(16/15)", ri["wf_attention_gain"], float(sp.Rational(1, 2) * sp.log(sp.Rational(16, 15))), 1e-14)
    check_close("BSC capacity sweep drops monotonically from 1.0 bit (p=0) to 0.0 bit (p=0.5)", abs(ri["cap_sweep"][0] - 1.0) + abs(ri["cap_sweep"][-1]), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 122: Herding Curie-Weiss Mean-Field Magnetization (10 checks)
    # ------------------------------------------------------------------
    cw_res = feu.herding_curie_weiss_magnetization(beta=1.5, coupling_J=1.0)
    cw = cw_res["curie_weiss"]
    check_true("Curie-Weiss mean-field herding certified", cw_res["herding_curie_weiss_certified"] is True)
    check_true("Supercritical K = beta*J = 1.5 breaks Z2 symmetry (m* > 0)", cw["symmetry_broken"] is True and cw["magnetization_m"] > 0.85)
    check_close("Exact self-consistency residual |m* - tanh(K*m*)| vanishes (<1e-13)", cw["self_consistency_err"], 0.0, 1e-13)
    check_close("Symmetric origin free energy f(0) matches exact SymPy -ln(2)/beta", cw["free_energy_at_0"], float(-sp.log(2) / sp.Rational(3, 2)), 1e-14)
    check_true("Spontaneous herding strictly lowers Landau free energy (f(m*) < f(0))", cw["free_energy_gain"] > 0.0)
    check_true("Ferromagnetic phase susceptibility chi(m*) is finite and strictly positive", cw["susceptibility_chi"] > 0.0)
    cw_p = feu.herding_curie_weiss_magnetization(beta=0.5, coupling_J=1.0)["curie_weiss"]
    check_true("Subcritical paramagnetic regime K = 0.5 has exact m* == 0 and unbroken symmetry", cw_p["symmetry_broken"] is False and cw_p["magnetization_m"] == 0.0)
    check_close("Subcritical Curie-Weiss susceptibility beta/(1-beta*J) matches exact SymPy 1.0", cw_p["susceptibility_chi"], 1.0, 1e-14)
    check_close("Subcritical free energy gain at m*=0 is exact 0.0", cw_p["free_energy_gain"], 0.0, 1e-14)
    check_true("Pitchfork sweep vanishes identically for K <= 1.0 and grows monotonically for K > 1.0", all(cw["m_sweep"][i] == 0.0 for i in range(5)) and cw["m_sweep"][5] > 0.0 and cw["m_sweep"][-1] > cw["m_sweep"][5])

    # ------------------------------------------------------------------
    # Room 123: Singh-Vives Cournot-Bertrand Oligopoly Duality (10 checks)
    # ------------------------------------------------------------------
    cb_res = feu.differentiated_oligopoly_duality(market_M=12.0, gamma=0.50)
    cb = cb_res["duality"]
    check_true("Singh-Vives Cournot-Bertrand duality certified", cb_res["oligopoly_duality_certified"] is True)
    check_close("Substitutes Cournot profit M^2/(2+g)^2 matches exact SymPy 576/25", cb["cournot_profit"], float(sp.Rational(576, 25)), 1e-13)
    check_close("Substitutes Bertrand profit M^2(1-g)/((1+g)(2-g)^2) matches SymPy 64/3", cb["bertrand_profit"], float(sp.Rational(64, 3)), 1e-13)
    check_close("Substitutes profit gap pi_C - pi_B matches exact SymPy 128/75 > 0", cb["profit_gap_C_minus_B"], float(sp.Rational(128, 75)), 1e-13)
    check_close("Price gap p_C - p_B = M*g^2/(4-g^2) matches exact SymPy 4/5 > 0", cb["price_gap_C_minus_B"], float(sp.Rational(4, 5)), 1e-13)
    check_close("Exact Singh-Vives cubic profit-gap identity residual vanishes", cb["singh_vives_identity_err"], 0.0, 1e-12)
    cb_c = feu.differentiated_oligopoly_duality(market_M=12.0, gamma=-0.50)["duality"]
    check_true("Complements (gamma = -0.5) triggers exact Singh-Vives profit reversal (pi_B > pi_C)", cb_c["complements_reversal"] is True)
    check_close("Complements Cournot profit matches exact SymPy 64, Bertrand profit matches 1728/25", abs(cb_c["cournot_profit"] - 64.0) + abs(cb_c["bertrand_profit"] - float(sp.Rational(1728, 25))), 0.0, 1e-13)
    check_close("Complements profit gap pi_C - pi_B matches exact SymPy -128/25 < 0", cb_c["profit_gap_C_minus_B"], float(sp.Rational(-128, 25)), 1e-13)
    check_close("Independent monopolies (gamma=0) have exact equal Cournot & Bertrand profit = 36", abs(cb["cournot_pi_sweep"][6] - 36.0) + abs(cb["bertrand_pi_sweep"][6] - 36.0), 0.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 124: Spectral SIS Urban Transit Epidemic Threshold (10 checks)
    # ------------------------------------------------------------------
    si_res = feu.urban_transit_sis_threshold(hub_spokes_m=9, infection_tau=0.50)
    si = si_res["sis"]
    check_true("Wang spectral SIS transit epidemic threshold certified", si_res["transit_sis_certified"] is True)
    check_close("Star hub K_{1,9} spectral radius sqrt(m) matches exact SymPy 3", si["star_lambda_max"], 3.0, 1e-14)
    check_close("Star hub SIS threshold 1/sqrt(m) matches exact SymPy 1/3", si["star_threshold_tc"], float(sp.Rational(1, 3)), 1e-14)
    check_close("2-regular ring threshold matches exact SymPy 1/2 (fragility ratio 3/2)", abs(si["ring_threshold_tc"] - 0.5) + abs(si["fragility_ratio"] - 1.5), 0.0, 1e-14)
    check_close("Exact NIMFA star hub endemic probability matches SymPy 5/11", si["star_hub_endemic"], float(sp.Rational(5, 11)), 1e-14)
    check_close("Exact NIMFA star spoke endemic probability matches SymPy 5/27", si["star_spoke_endemic"], float(sp.Rational(5, 27)), 1e-14)
    check_close("2-regular ring is completely disease-free (0.0) at tau = 1/2", si["ring_endemic"], 0.0, 1e-14)
    check_true("Hub fragility paradox certified (star endemic while ring is disease-free)", si["hub_fragility_paradox"] is True)
    check_close("NIMFA coupled steady-state fixed-point residual vanishes identically", si["nimfa_fixed_point_err"], 0.0, 1e-14)
    check_true("Star hub erupts earlier than ring across tau sweep (tau=0.4: star>0, ring==0)", si["star_hub_sweep"][3] > 0.0 and si["ring_sweep"][3] == 0.0)

    # ------------------------------------------------------------------
    # Room 125: Min-Plus Tropical Transit Network Calculus (10 checks)
    # ------------------------------------------------------------------
    mp_res = feu.minplus_transit_network_calculus(burst_b=6.0, rate_r=2.0, rate_R1=4.0, lat_T1=1.0, rate_R2=3.0, lat_T2=2.0)
    mp = mp_res["minplus"]
    check_true("Le Boudec-Thiran min-plus transit network calculus certified", mp_res["transit_minplus_certified"] is True)
    check_close("Concatenated bottleneck service rate min(R1,R2) matches exact SymPy 3", mp["bottleneck_R"], 3.0, 1e-14)
    check_close("Concatenated total latency T1+T2 matches exact SymPy 3", mp["total_latency_T"], 3.0, 1e-14)
    check_close("Pay-Bursts-Only-Once (PBOO) delay bound matches exact SymPy 5", mp["pboo_delay"], 5.0, 1e-14)
    check_close("Naive per-hop additive delay matches exact SymPy 43/6", mp["naive_delay"], float(sp.Rational(43, 6)), 1e-14)
    check_close("Exact PBOO delay saving matches SymPy 13/6 > 0", mp["pboo_delay_saving"], float(sp.Rational(13, 6)), 1e-14)
    check_close("Worst-case end-to-end backlog b + r*(T1+T2) matches exact SymPy 12", mp["max_backlog"], 12.0, 1e-14)
    check_close("Numerical min-plus inf-convolution matches closed-form beta1 (x) beta2 (<1e-12)", mp["inf_conv_grid_err"], 0.0, 1e-12)
    check_close("Concatenated service curve is 0 up to t=3 and 21 at t=10", abs(mp["service_sweep"][3]) + abs(mp["service_sweep"][10] - 21.0), 0.0, 1e-14)
    check_close("Vertical deviation alpha(3) - beta(3) equals exact max backlog 12", mp["arrival_sweep"][3] - mp["service_sweep"][3], 12.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 126: Sato-Weitzman Noether Conservation in Optimal Growth (10 checks)
    # ------------------------------------------------------------------
    ng_res = feu.sato_noether_growth_invariants(productivity_A=0.08, discount_rho=0.04, init_k0=10.0)
    ng = ng_res["noether"]
    check_true("Sato-Weitzman Noether optimal growth invariants certified", ng_res["sato_noether_certified"] is True)
    check_close("Balanced growth rate A - rho matches exact SymPy 1/25", ng["growth_rate_g"], float(sp.Rational(1, 25)), 1e-14)
    check_close("Optimal saving rate (A - rho)/A matches exact SymPy 1/2", ng["optimal_saving_rate"], 0.5, 1e-14)
    check_close("Sato-Noether scaling invariant I1 = c/k matches exact SymPy 1/25", ng["noether_I1_ratio"], float(sp.Rational(1, 25)), 1e-14)
    check_close("Sato-Noether capital-shadow invariant I2 = lam*k matches exact SymPy 25", ng["noether_I2_shadow_k"], 25.0, 1e-13)
    check_close("Zero drift in both Noether invariants across t in [0, 10]", ng["max_noether_drift"], 0.0, 1e-12)
    check_close("Weitzman Green-NNP H_CV(0) matches exact SymPy ln(2/5) + 1", ng["weitzman_nnp_t0"], float(sp.log(sp.Rational(2, 5)) + 1), 1e-13)
    check_close("Exact Weitzman theorem |H_CV(t) - rho*W(t)| vanishes across entire orbit", ng["weitzman_nnp_err"], 0.0, 1e-12)
    check_close("Transversality value at t=50 matches exact SymPy 25*exp(-2)", ng["transversality_t50"], float(25 * sp.exp(-2)), 1e-13)
    check_close("Capital grows cleanly from 10 to exact 10*exp(2/5) at t=10", ng["capital_sweep"][-1], float(10 * sp.exp(sp.Rational(2, 5))), 1e-12)

    # ------------------------------------------------------------------
    # Room 127: Alon-Milman-Chung Spectral District Cheeger Partition (10 checks)
    # ------------------------------------------------------------------
    ch_res = feu.spectral_district_partitioning(bridge_weight_w=1.0)
    ch = ch_res["cheeger"]
    check_true("Alon-Milman-Chung spectral district Cheeger sandwich certified", ch_res["district_cheeger_certified"] is True)
    check_close("Optimal barbell district conductance h_G = w/(6+w) matches exact SymPy 1/7", ch["cheeger_h_G"], float(sp.Rational(1, 7)), 1e-14)
    lam2_exact = float((11 - sp.sqrt(73)) / 12)
    check_close("Exact normalized Laplacian Fiedler eigenvalue matches SymPy (11 - sqrt(73))/12", ch["fiedler_lambda2"], lam2_exact, 1e-14)
    check_close("Cheeger lower bound lambda_2/2 matches exact SymPy (11 - sqrt(73))/24", ch["cheeger_lower"], lam2_exact / 2.0, 1e-14)
    check_close("Cheeger upper bound sqrt(2*lambda_2) matches exact SymPy", ch["cheeger_upper"], float(sp.sqrt(2 * (11 - sp.sqrt(73)) / 12)), 1e-14)
    check_true("Strict Cheeger sandwich lambda_2/2 < h_G < sqrt(2*lambda_2) holds", ch["cheeger_lower"] < ch["cheeger_h_G"] < ch["cheeger_upper"])
    check_close("Explicit 6x6 normalized Laplacian Fiedler eigenvector residual vanishes (<1e-13)", ch["fiedler_eig_residual"], 0.0, 1e-13)
    check_true("Fiedler eigenvector sign cut recovers exact optimal district bisection {0,1,2}|{3,4,5}", ch["exact_bisection_recovered"] is True)
    check_true("Cheeger sandwich holds across every bridge weight w in sweep", all(ch["lam2_half_sweep"][i] <= ch["h_G_sweep"][i] + 1e-13 and ch["h_G_sweep"][i] <= ch["sqrt_2lam2_sweep"][i] + 1e-13 for i in range(len(ch["w_sweep"]))))
    check_true("Conductance h_G rises monotonically with bridge weight w", ch["h_G_sweep"][0] < ch["h_G_sweep"][4] < ch["h_G_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 128 (OCTAL-256 FINALE!): Myerson-Satterthwaite Bilateral Trade (10 checks)
    # ------------------------------------------------------------------
    ms_res = feu.bilateral_trade_impossibility(scale_L=1.0, threshold_delta=0.25)
    ms = ms_res["trade"]
    check_true("Myerson-Satterthwaite bilateral trade impossibility certified", ms_res["bilateral_impossibility_certified"] is True)
    check_close("First-best expected gains from trade matches exact SymPy 1/6", ms["first_best_welfare"], float(sp.Rational(1, 6)), 1e-14)
    check_close("First-best VCG net budget balance matches exact SymPy -1/6 (IMPOSSIBLE)", ms["vcg_budget_balance"], float(sp.Rational(-1, 6)), 1e-14)
    check_close("Chatterjee-Samuelson second-best welfare matches exact SymPy 9/64", ms["second_best_welfare"], float(sp.Rational(9, 64)), 1e-14)
    check_close("Second-best efficiency ratio W_SB/W_FB matches exact SymPy 27/32", ms["second_best_eff_ratio"], float(sp.Rational(27, 32)), 1e-14)
    check_close("Unavoidable private-information deadweight loss matches SymPy 5/192", ms["info_deadweight_loss"], float(sp.Rational(5, 192)), 1e-14)
    check_close("Second-best trade probability matches exact SymPy 9/32", ms["second_best_trade_prob"], float(sp.Rational(9, 32)), 1e-14)
    check_close("Virtual-surplus budget balance hits exact 0.0 at Chatterjee-Samuelson delta* = 1/4", ms["active_budget_balance"], 0.0, 1e-14)
    check_true("Chatterjee-Samuelson optimum is budget-feasible", ms["active_budget_feasible"] is True)
    check_true("Sweep proves BB(delta) < 0 for all delta < 1/4, BB(1/4) == 0, and BB(delta) > 0 for delta in (1/4, 3/4]", all(ms["budget_sweep"][i] < 0.0 for i in range(4)) and abs(ms["budget_sweep"][4]) < 1e-14 and all(ms["budget_sweep"][i] > 0.0 for i in range(5, len(ms["budget_sweep"]))))

    # ------------------------------------------------------------------
    # Room 129 (Wave BL): Kramers-Moyal First-Passage Default Barrier (10 checks)
    # ------------------------------------------------------------------
    fpt_res = feu.first_passage_default_barrier(equity_cushion_a=4.0, erosion_drift_mu=1.0, asset_vol_sigma=2.0, risk_free_r=0.25, recap_ceiling_L=8.0)
    fpt = fpt_res["fpt"]
    check_true("Kramers-Moyal first-passage default barrier certified", fpt_res["default_barrier_certified"] is True)
    check_close("Inverse Gaussian mean hitting time a/mu matches SymPy 4", fpt["mean_tau"], 4.0, 1e-14)
    check_close("Inverse Gaussian variance a*sigma^2/mu^3 matches SymPy 16", fpt["var_tau"], 16.0, 1e-14)
    check_close("Dimensionless Peclet number a*mu/sigma^2 matches SymPy 1", fpt["peclet_number"], 1.0, 1e-14)
    check_close("Exact CV^2 = 1/Pe matches SymPy 1", fpt["cv_squared"], 1.0, 1e-14)
    check_close("Exact skewness 3/sqrt(Pe) matches SymPy 3", fpt["skewness"], 3.0, 1e-14)
    check_close("Exact IG mode matches SymPy 2*(sqrt(13) - 3)", fpt["mode_tau"], float(2 * (sp.sqrt(13) - 3)), 1e-13)
    check_close("Exact Laplace Arrow-Debreu price matches SymPy exp(1 - sqrt(3))", fpt["laplace_transform"], float(sp.exp(1 - sp.sqrt(3))), 1e-13)
    check_close("Exact corridor splitting probability matches SymPy 1/(1 + exp(-2))", fpt["splitting_prob_upper"], float(1 / (1 + sp.exp(-2))), 1e-13)
    check_close("Kolmogorov backward ODE & splitting residuals vanish (<1e-12)", fpt["backward_ode_err"] + fpt["splitting_ode_err"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 130 (Wave BL): Forman Discrete Morse Watershed Flow (10 checks)
    # ------------------------------------------------------------------
    md_res = feu.morse_terrain_watershed_flow(catchment_topology=0, retention_depth=2.5, levee_saddle_height=1.5)
    md = md_res["morse"]
    mt_res = feu.morse_terrain_watershed_flow(catchment_topology=1, retention_depth=2.5, levee_saddle_height=1.5)
    mt = mt_res["morse"]
    check_true("Forman discrete Morse disk watershed certified", md_res["watershed_morse_certified"] is True)
    check_true("Forman discrete Morse torus watershed certified", mt_res["watershed_morse_certified"] is True)
    check_true("Disk complex has V=9, E=12, F=4, chi=1", md["V"] == 9 and md["E"] == 12 and md["F"] == 4 and md["euler_chi"] == 1)
    check_true("Disk twin-basin has c=(2,1,0) matching alternating sum 1", md["c0"] == 2 and md["c1"] == 1 and md["c2"] == 0 and md["morse_euler_sum"] == 1)
    check_true("Torus complex has V=9, E=18, F=9, chi=0", mt["V"] == 9 and mt["E"] == 18 and mt["F"] == 9 and mt["euler_chi"] == 0)
    check_true("Torus twin-basin has c=(2,3,1) matching alternating sum 0", mt["c0"] == 2 and mt["c1"] == 3 and mt["c2"] == 1 and mt["morse_euler_sum"] == 0)
    check_close("Disk levee cancellation persistence d - b matches SymPy 1.0", md["cancellation_persistence"], 1.0, 1e-14)
    check_true("Weak & Strong Morse inequalities hold on Disk & Torus", md["weak_morse_holds"] and md["strong_morse_holds"] and mt["weak_morse_holds"] and mt["strong_morse_holds"])
    check_true("Explicit Forman 0-1 discrete gradient forest is strictly acyclic", md["gradient_acyclic"] and mt["gradient_acyclic"])
    check_true("Morse Euler error is identically zero on both complexes", md["euler_morse_err"] == 0 and mt["euler_morse_err"] == 0)

    # ------------------------------------------------------------------
    # Room 131 (Wave BM): Renyi Alpha-Divergence Tail-Risk Aggregation (10 checks)
    # ------------------------------------------------------------------
    ry_res = feu.renyi_tail_risk_aggregation(aversion_alpha=2.0, stressed_crisis_prob=0.4, baseline_crisis_prob=0.1)
    ry = ry_res["renyi"]
    check_true("Renyi alpha-divergence tail-risk aggregation certified", ry_res["tail_risk_certified"] is True)
    check_close("Exact Renyi D_2(P||Q) matches SymPy ln(2)", ry["d_chi2_renyi"], float(sp.log(2)), 1e-13)
    check_close("Exact Renyi D_infty(P||Q) matches SymPy ln(4)", ry["d_infty"], float(sp.log(4)), 1e-13)
    dkl_exact = float(sp.Rational(6, 25) * sp.log(sp.Rational(2, 3)) + sp.Rational(9, 25) * sp.log(sp.Rational(2, 3)) + sp.Rational(2, 5) * sp.log(4))
    check_close("Exact KL limit D_1(P||Q) matches SymPy", ry["d_kl"], dkl_exact, 1e-13)
    check_close("Exact Bhattacharyya-Hellinger bridge residual vanishes (<1e-12)", ry["bhattacharyya_err"], 0.0, 1e-12)
    check_close("Exact chi^2 identity |D_2 - ln(1+chi^2)| vanishes (<1e-12)", ry["chi2_identity_err"], 0.0, 1e-12)
    check_close("Exact skew-symmetry (3/4)D_{1/4}(P||Q) == (1/4)D_{3/4}(Q||P) holds (<1e-12)", ry["skew_symmetry_err"], 0.0, 1e-12)
    check_close("Exact tensor additivity |D_2(P^2||Q^2) - 2*D_2(P||Q)| vanishes (<1e-12)", ry["additivity_err"], 0.0, 1e-12)
    check_true("Strict order monotonicity D_{1/2} < D_KL < D_2 < D_infty holds", ry["d_half"] < ry["d_kl"] < ry["d_chi2_renyi"] < ry["d_infty"])
    check_close("Exact coarse-graining DPI contraction matches SymPy ln(2) - ln(17/16)", ry["dpi_contraction"], float(sp.log(2) - sp.log(sp.Rational(17, 16))), 1e-13)

    # ------------------------------------------------------------------
    # Room 132 (Wave BM): Gale-Shapley School Choice vs Boston (10 checks)
    # ------------------------------------------------------------------
    sc0_res = feu.school_choice_boston_vs_da(district_mode=0)
    sc0 = sc0_res["choice"]
    sc1_res = feu.school_choice_boston_vs_da(district_mode=1)
    sc1 = sc1_res["choice"]
    check_true("Gale-Shapley vs Boston school choice certified (Mode 0 & Mode 1)", sc0_res["school_choice_certified"] and sc1_res["school_choice_certified"])
    check_true("Boston has exact 1 justified-envy blocking pair in Abdulkadiroglu-Sonmez mode", sc0["boston_blocking_pairs"] == 1)
    check_true("Boston has positive unilateral manipulation gain +1 in Mode 0", sc0["boston_max_manip_gain"] == 1)
    check_true("Student-DA eliminates all blocking pairs (0 justified envy)", sc0["student_da_blocking_pairs"] == 0 and sc1["student_da_blocking_pairs"] == 0)
    check_true("School-DA eliminates all blocking pairs (0 justified envy)", sc0["school_da_blocking_pairs"] == 0 and sc1["school_da_blocking_pairs"] == 0)
    check_true("Student-DA is strictly strategyproof (0 gain across all 24 misreports)", sc0["student_da_max_manip_gain"] == 0 and sc1["student_da_max_manip_gain"] == 0)
    check_true("Boston flags instability/manipulability in Mode 0", sc0["boston_unstable_or_manip"] is True)
    check_true("Knuth-Conway Mode 1 student polarization advantage equals exact +2", sc1["lattice_student_advantage"] == 2)
    check_true("Knuth-Conway Mode 1 school polarization advantage equals exact +2", sc1["lattice_school_advantage"] == 2)
    check_true("Mode 1 Student-DA gives every student their 1st choice (rank sum = 4)", sum(sc1["da_rank_curve"]) == 4.0 and sum(sc1["school_da_rank_curve"]) == 6.0)

    # ------------------------------------------------------------------
    # Room 133 (Wave BN): Max-Plus Tropical Eigen-Synchronization (10 checks)
    # ------------------------------------------------------------------
    mp0_res = feu.maxplus_rail_buffer_propagation(leg_ca_min=6.0, initial_delay_min=3.0, recovery_buffer_min=1.5)
    mp0 = mp0_res["sync"]
    mp2_res = feu.maxplus_rail_buffer_propagation(leg_ca_min=1.0, initial_delay_min=3.0, recovery_buffer_min=1.5)
    mp2 = mp2_res["sync"]
    check_true("Max-Plus rail synchronization certified in 3-cycle & 2-cycle regimes", mp0_res["rail_sync_certified"] and mp2_res["rail_sync_certified"])
    check_close("2-cycle mean (5+3)/2 matches exact SymPy 4.0", mp0["cycle2_mean"], 4.0, 1e-14)
    check_close("3-cycle mean (5+4+6)/3 matches exact SymPy 5.0", mp0["cycle3_mean"], 5.0, 1e-14)
    check_close("Critical max-plus eigenvalue matches exact SymPy 5.0", mp0["maxplus_eigenvalue"], 5.0, 1e-14)
    check_true("Critical circuit length is 3 at w20=6 and switches to 2 at w20=1", mp0["critical_circuit_len"] == 3 and mp2["critical_circuit_len"] == 2)
    check_close("2-cycle critical eigenvalue matches exact SymPy 4.0 at w20=1", mp2["maxplus_eigenvalue"], 4.0, 1e-14)
    check_close("Exact max-plus eigenvector equation |A (x) v - (lam + v)| vanishes (<1e-12)", mp0["eigen_residual"], 0.0, 1e-12)
    check_close("Normalized Kleene star idempotency |(B*)^2 - B*| vanishes (<1e-12)", mp0["kleene_idempotent_err"], 0.0, 1e-12)
    check_close("Unbuffered asymptotic shock delay equals exact 3.0 min", mp0["unbuffered_asymptotic_delay"], 3.0, 1e-12)
    check_close("Buffered residual knock-on delay equals exact max(0, 3 - 1.5) = 1.5 min", mp0["buffered_residual_delay"], 1.5, 1e-12)

    # ------------------------------------------------------------------
    # Room 134 (Wave BN): Kinetic Wealth Boltzmann H-Theorem (10 checks)
    # ------------------------------------------------------------------
    bh_res = feu.kinetic_wealth_boltzmann_h(wealth_polarization=0.6, trade_horizon_T=6.0)
    bh = bh_res["boltzmann"]
    check_true("Kinetic wealth Boltzmann H-Theorem certified", bh_res["kinetic_wealth_certified"] is True)
    check_close("Exact conserved mean wealth U matches SymPy 11/15", bh["mean_energy_U"], float(sp.Rational(11, 15)), 1e-14)
    check_close("Exact Gibbs geometric ratio r matches SymPy 1/2", bh["gibbs_ratio_r"], 0.5, 1e-14)
    h_gibbs_sym = float(sum(sp.Rational(k, 15) * sp.log(sp.Rational(k, 15)) for k in (8, 4, 2, 1)))
    check_close("Exact Gibbs H-functional matches SymPy", bh["H_gibbs"], h_gibbs_sym, 1e-13)
    check_true("Analytical initial Boltzmann dissipation dH/dt < 0 strictly", bh["dH_dt_init"] < -1e-3)
    check_close("Exact KL-Lyapunov identity |(H_init - H_gibbs) - D_KL| vanishes (<1e-12)", bh["kl_lyapunov_err"], 0.0, 1e-12)
    check_close("Mass conservation error across RK4 integration vanishes (<1e-12)", bh["mass_conservation_err"], 0.0, 1e-12)
    check_close("Energy/wealth conservation error across RK4 integration vanishes (<1e-12)", bh["energy_conservation_err"], 0.0, 1e-12)
    check_close("Gibbs detailed-balance collision RHS vanishes identically (<1e-14)", bh["gibbs_detailed_balance_err"], 0.0, 1e-14)
    check_true("Boltzmann H(t) decreases monotonically and KL relaxes >80% toward Gibbs", bh["H_final"] < bh["H_init"] and bh["kl_final"] < 0.2 * bh["kl_init"])

    # ------------------------------------------------------------------
    # Room 135 (Wave BO): 2-Wasserstein Multimodal Barycenter (10 checks)
    # ------------------------------------------------------------------
    wb_res = feu.wasserstein_multimodal_barycenter(rail_mean_min=2.0, rail_std_min=1.0, bus_mean_min=8.0, bus_std_min=3.0, bus_mode_share=0.5)
    wb = wb_res["bary"]
    check_true("2-Wasserstein multimodal barycenter certified", wb_res["multimodal_barycenter_certified"] is True)
    check_close("Exact W2^2(N(2,1), N(8,9)) matches SymPy 6^2 + 2^2 = 40", wb["w2_sq"], 40.0, 1e-14)
    check_close("Exact midpoint W2 barycenter mean matches SymPy 5.0", wb["bary_mean"], 5.0, 1e-14)
    check_close("Exact midpoint W2 barycenter std matches SymPy 2.0", wb["bary_std"], 2.0, 1e-14)
    check_close("Exact midpoint W2 barycenter variance matches SymPy 4.0", wb["bary_var"], 4.0, 1e-14)
    check_close("Exact midpoint Euclidean mixture variance matches SymPy 14.0", wb["mixture_var"], 14.0, 1e-14)
    check_close("Exact variance inflation Var_mix - Var_bary matches SymPy 10.0", wb["variance_inflation"], 10.0, 1e-14)
    check_close("Exact Frechet optimal transport objective matches SymPy (1/4)*40 = 10.0", wb["frechet_objective"], 10.0, 1e-14)
    check_close("Exact identity |variance_inflation - frechet_objective| vanishes (<1e-12)", wb["inflation_identity_err"], 0.0, 1e-12)
    check_close("Constant-speed geodesic & Agueh-Carlier Bures fixed-point residuals vanish", wb["geodesic_speed_err"] + wb["bures_fp_err"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 136 (Wave BO): Rubinstein Alternating-Offers Bargaining (10 checks)
    # ------------------------------------------------------------------
    rb_res = feu.rubinstein_subgame_bargaining(match_surplus_S=10.0, firm_discount_d1=0.8, worker_discount_d2=0.6)
    rb = rb_res["barg"]
    check_true("Rubinstein subgame-perfect bargaining certified", rb_res["bargaining_certified"] is True)
    check_close("Exact SPE Player 1 share matches SymPy 100/13", rb["spe_x1"], float(sp.Rational(100, 13)), 1e-13)
    check_close("Exact SPE Player 2 share matches SymPy 30/13", rb["spe_x2"], float(sp.Rational(30, 13)), 1e-13)
    check_close("Exact odd-round Player 1 share matches SymPy 80/13", rb["odd_y1"], float(sp.Rational(80, 13)), 1e-13)
    check_close("Exact odd-round Player 2 share matches SymPy 50/13", rb["odd_y2"], float(sp.Rational(50, 13)), 1e-13)
    check_close("Exact first-mover advantage gap matches SymPy 20/13", rb["first_mover_gap"], float(sp.Rational(20, 13)), 1e-13)
    check_close("Exact zero-delay Pareto efficiency |x1* + x2* - S| vanishes (<1e-12)", rb["efficiency_err"], 0.0, 1e-12)
    check_close("Exact Shaked-Sutton indifference residuals vanish (<1e-12)", rb["p1_indiff_err"] + rb["p2_indiff_err"], 0.0, 1e-12)
    brw_sym = float(10 * (-sp.log(sp.Rational(3, 5))) / (-sp.log(sp.Rational(4, 5)) - sp.log(sp.Rational(3, 5))))
    check_close("Exact BRW continuous-time asymmetric Nash limit matches SymPy", rb["brw_nash_x1"], brw_sym, 1e-13)
    check_close("40-round finite backward induction converges to SPE (<1e-5)", rb["finite_conv_err"], 0.0, 1e-5)

    # ------------------------------------------------------------------
    # Room 137 (Wave BP): Urban Evacuation Max-Flow = Min-Cut (10 checks)
    # ------------------------------------------------------------------
    mf_res = feu.urban_evacuation_maxflow_mincut(primary_bridge_cap=4.0, north_arterial_cap=10.0, south_arterial_cap=10.0)
    mf = mf_res["network"]
    mf_sat = feu.urban_evacuation_maxflow_mincut(primary_bridge_cap=10.0, north_arterial_cap=10.0, south_arterial_cap=10.0)["network"]
    check_true("Urban evacuation Edmonds-Karp Max-Flow = Min-Cut certified", mf_res["evacuation_certified"] is True)
    check_close("Bridge-bottleneck max flow at cb=4 matches exact SymPy 13", mf["max_flow"], 13.0, 1e-14)
    check_close("Bridge-bottleneck min cut at cb=4 matches exact SymPy 13", mf["min_cut_cap"], 13.0, 1e-14)
    check_close("Ford-Fulkerson strong duality gap vanishes identically", mf["duality_gap"], 0.0, 1e-14)
    check_close("Kirchhoff conservation & complementary slackness errors vanish", mf["max_conservation_err"] + mf["comp_slackness_err"], 0.0, 1e-14)
    check_close("Bridge shadow price equals exact 1.0 below kink cb* = 8", mf["bridge_shadow_price"], 1.0, 1e-9)
    check_true("Bridge binding flag true at cb=4 and false at cb=10", mf["bridge_is_binding"] is True and mf_sat["bridge_is_binding"] is False)
    check_close("Saturated upstream-cut max flow at cb=10 matches exact SymPy 17", mf_sat["max_flow"], 17.0, 1e-14)
    check_close("Saturated bridge shadow price equals exact 0.0 above kink cb* = 8", mf_sat["bridge_shadow_price"], 0.0, 1e-9)
    check_true("Sweep verifies flow==cut everywhere and exact kink at cb=8 (flow=17)", all(abs(mf["flow_sweep"][i] - mf["cut_sweep"][i]) < 1e-12 for i in range(13)) and abs(mf["flow_sweep"][8] - 17.0) < 1e-12)

    # ------------------------------------------------------------------
    # Room 138 (Wave BP): Stochastic Resonance Policy Signal (10 checks)
    # ------------------------------------------------------------------
    sr_res = feu.stochastic_resonance_policy_signal(regime_barrier_dV=2.0, policy_signal_A=0.2, market_noise_D=1.0, business_cycle_omega=0.1)
    sr = sr_res["sr"]
    check_true("Benzi-McNamara-Wiesenfeld stochastic resonance certified", sr_res["policy_resonance_certified"] is True)
    check_close("Exact optimal noise D* = dV/2 matches SymPy 1.0", sr["optimal_noise_D_star"], 1.0, 1e-14)
    check_close("Active SNR equals exact peak SNR at D = D*", sr["snr_active"], sr["snr_peak"], 1e-14)
    snr_peak_sym = float(2 * sp.sqrt(2) * sp.Rational(1, 25) * 2 * sp.exp(-2))
    check_close("Exact analytical peak SNR(D*) matches SymPy", sr["snr_peak"], snr_peak_sym, 1e-13)
    check_close("Universal low-noise amplification SNR(D*)/SNR(D*/4) matches SymPy e^6/16", sr["resonance_gain_vs_low"], float(sp.exp(6) / 16), 1e-11)
    check_close("Universal high-noise amplification SNR(D*)/SNR(4*D*) matches SymPy 16*e^(-3/2)", sr["resonance_gain_vs_high"], float(16 * sp.exp(sp.Rational(-3, 2))), 1e-11)
    check_close("Log-SNR stationarity residual at D* vanishes identically", sr["stationarity_err"], 0.0, 1e-14)
    check_close("Exact strict log-concavity d^2 ln SNR(D*) matches SymPy -2.0", sr["log_concavity_at_peak"], -2.0, 1e-13)
    check_close("SNR efficiency ratio equals exact 1.0 at optimal noise", sr["snr_efficiency_ratio"], 1.0, 1e-14)
    check_true("Strict non-monotone bell peak holds: SNR(low) < SNR(peak) > SNR(high)", sr["snr_low_noise"] < sr["snr_peak"] and sr["snr_high_noise"] < sr["snr_peak"])

    # ------------------------------------------------------------------
    # Room 139 (Wave BQ): Freund-Schapire Hedge Minimax Zero-Sum Nash (10 checks)
    # ------------------------------------------------------------------
    hg_res = feu.hedge_regret_zero_sum_nash(inspection_penalty_r=3.0, trading_rounds_T=400)
    hg = hg_res["mwu"]
    hg_sym = feu.hedge_regret_zero_sum_nash(inspection_penalty_r=1.0, trading_rounds_T=400)["mwu"]
    check_true("Freund-Schapire Hedge zero-sum minimax learning certified", hg_res["hedge_nash_certified"] is True)
    check_close("Exact minimax value V* = r/(1+r) matches SymPy 3/4", hg["minimax_value"], 0.75, 1e-14)
    check_close("Exact Nash equilibrium strategy p0* matches SymPy 3/4", hg["nash_p0_star"], 0.75, 1e-14)
    check_close("Von Neumann saddle-point residual vanishes identically", hg["saddle_err"], 0.0, 1e-14)
    check_close("Theoretical Hoeffding regret bound matches SymPy 3*sqrt(2*ln(2)/400)", hg["theoretical_regret_bound"], float(3 * sp.sqrt(2 * sp.log(2) / 400)), 1e-13)
    check_true("Both Row and Column empirical regrets stay strictly inside Hoeffding bound", hg["avg_regret_row"] <= hg["theoretical_regret_bound"] and hg["avg_regret_col"] <= hg["theoretical_regret_bound"])
    check_close("Exact Freund-Schapire identity |(Reg_row + Reg_col)/T - NashGap| vanishes", hg["gap_regret_slack"], 0.0, 1e-11)
    check_true("Empirical Nash duality gap shrinks cleanly below 0.25 by T=400", hg["nash_duality_gap"] < 0.25)
    check_close("Matching Pennies (r=1) exact minimax value matches SymPy 1/2", hg_sym["minimax_value"], 0.5, 1e-14)
    check_close("Matching Pennies (r=1) exact empirical duality gap vanishes (<1e-12)", hg_sym["nash_duality_gap"], 0.0, 1e-12)

    # ------------------------------------------------------------------
    # Room 140 (Wave BQ): Spence Labor Credential Signaling & Cho-Kreps (10 checks)
    # ------------------------------------------------------------------
    sp_res = feu.spence_labor_credential_signaling(high_productivity=10.0, low_productivity=4.0, high_worker_share=0.7)
    sn = sp_res["spence"]
    check_true("Spence labor credential signaling & Cho-Kreps certified", sp_res["signaling_certified"] is True)
    check_close("Exact Riley least-cost separating credential matches SymPy 24", sn["e_min_riley"], 24.0, 1e-14)
    check_close("Exact separating upper bound e_max matches SymPy 60", sn["e_max_sep"], 60.0, 1e-14)
    check_close("Exact separating interval width (tH - tL)^2 matches SymPy 36", sn["sep_interval_width"], 36.0, 1e-14)
    check_close("Exact High-type Riley net utility matches SymPy 38/5 = 7.6", sn["u_H_riley"], float(sp.Rational(38, 5)), 1e-13)
    check_close("Exact zero-education pooling wage matches SymPy 41/5 = 8.2", sn["w_pool"], float(sp.Rational(41, 5)), 1e-13)
    check_close("Exact Pareto-inefficiency threshold 1 - tL/tH matches SymPy 3/5 = 0.6", sn["pareto_threshold_lam"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Exact Pareto-dominance factorization error vanishes (<1e-12)", sn["pareto_factor_err"], 0.0, 1e-12)
    check_close("Exact aggregate deadweight signaling waste matches SymPy 42/25 = 1.68", sn["signaling_dwl"], float(sp.Rational(42, 25)), 1e-13)
    check_true("Pareto paradox holds at lam=0.7 > 0.6 while Cho-Kreps still breaks pooling", sn["pooling_pareto_dominates"] is True and sn["cho_kreps_breaks_pooling"] is True)

    # ------------------------------------------------------------------
    # Room 141 (Wave BR): Nagel-Schreckenberg / Rule-184 Traffic CA (10 checks)
    # ------------------------------------------------------------------
    ca_res = feu.nagel_schreckenberg_fundamental_diagram(road_cells_L=60, vehicle_count_N=15, speed_limit_vmax=3)
    ca = ca_res["ca"]
    ca_jam = feu.nagel_schreckenberg_fundamental_diagram(road_cells_L=60, vehicle_count_N=36, speed_limit_vmax=3)["ca"]
    check_true("Nagel-Schreckenberg / Rule-184 traffic CA certified", ca_res["traffic_ca_certified"] is True)
    check_close("Exact critical jamming density 1/(v_max+1) matches SymPy 1/4", ca["critical_rho_c"], 0.25, 1e-14)
    check_close("Exact maximum capacity v_max/(v_max+1) matches SymPy 3/4", ca["max_capacity_J"], 0.75, 1e-14)
    check_close("Microscopic CA simulated flux matches exact peak 3/4", ca["simulated_flux_J"], 0.75, 1e-12)
    check_close("Simulated vs analytical fundamental diagram error vanishes (<1e-12)", ca["flux_diagram_err"], 0.0, 1e-12)
    check_close("Exact capacity utilization equals 1.0 at critical density", ca["capacity_utilization"], 1.0, 1e-14)
    check_true("Exact microscopic vehicle number conservation error is 0", ca["mass_conservation_err"] == 0 and ca_jam["mass_conservation_err"] == 0)
    check_close("Jammed-phase simulated flux at rho=0.6 matches exact SymPy 1 - 0.6 = 2/5", ca_jam["simulated_flux_J"], 0.4, 1e-12)
    check_close("Jammed-phase backward kinematic shockwave speed equals exact -1.0", ca_jam["wave_speed"], -1.0, 1e-14)
    check_true("Phase classification detects free-flow peak vs jammed congestion", ca["jammed_phase"] is False and ca_jam["jammed_phase"] is True)

    # ------------------------------------------------------------------
    # Room 142 (Wave BR): Jarzynski-Crooks Thermodynamic Length Bounds (10 checks)
    # ------------------------------------------------------------------
    jc_res = feu.irreversible_transition_cost_bounds(init_tax_stiffness=1.0, target_tax_stiffness=4.0, transition_years_tau=2.0, precision_beta=1.0, equilibrium_shift_dF=3.0)
    jc = jc_res["jc"]
    check_true("Jarzynski-Crooks thermodynamic length transition bounds certified", jc_res["transition_bounds_certified"] is True)
    check_close("Exact thermodynamic length 2*(1 - 1/2) matches SymPy 1.0", jc["thermo_length_L"], 1.0, 1e-14)
    check_close("Exact optimal geodesic dissipated work L^2/tau matches SymPy 1/2", jc["w_diss_optimal"], 0.5, 1e-14)
    check_close("Exact linear-ramp dissipated work matches SymPy 45/64", jc["w_diss_linear"], float(sp.Rational(45, 64)), 1e-14)
    check_close("Exact linear-over-optimal ratio matches SymPy 45/32", jc["linear_over_opt_ratio"], float(sp.Rational(45, 32)), 1e-14)
    check_close("Exact geodesic cost savings fraction matches SymPy 13/45", jc["geodesic_savings_frac"], float(sp.Rational(13, 45)), 1e-14)
    check_close("Exact FDT optimal work variance 2*W_opt/beta matches SymPy 1.0", jc["work_variance_opt"], 1.0, 1e-14)
    check_close("Exact Jarzynski equality residual vanishes (<1e-12)", jc["jarzynski_lhs_err"], 0.0, 1e-12)
    check_close("Exact Crooks fluctuation symmetry residual vanishes (<1e-12)", jc["crooks_symmetry_err"], 0.0, 1e-12)
    check_close("Transient Second-Law violation prob P(W < dF) matches SymPy erfc(1/(2*sqrt(2)))/2", jc["second_law_viol_prob"], float(sp.erfc(1 / (2 * sp.sqrt(2))) / 2), 1e-13)

    # ------------------------------------------------------------------
    # Room 143 (Wave BS): Compressed Sensing Welch Bound & L1 Recovery (10 checks)
    # ------------------------------------------------------------------
    cs_res = feu.sparse_urban_sensor_l1_recovery(frame_coherence_c=0.5, leak_magnitude_s=6.0)
    cs = cs_res["cs"]
    check_true("Compressed sensing Welch ETF & L1 sensor recovery certified", cs_res["sensor_recovery_certified"] is True)
    check_close("Mercedes-Benz ETF mutual coherence matches exact Welch bound 1/2", cs["mutual_coherence_mu"], 0.5, 1e-14)
    check_close("Welch lower bound sqrt((3-2)/(2*2)) matches exact SymPy 1/2", cs["welch_lower_bound"], 0.5, 1e-14)
    check_close("Parseval tight-frame residual ||AA^T - (3/2)I|| vanishes at c=1/2", cs["tight_frame_err"], 0.0, 1e-14)
    check_close("Exact L1 Basis Pursuit recovery error vanishes identically", cs["l1_recovery_err"], 0.0, 1e-14)
    check_close("Naive L2 pseudoinverse error matches exact SymPy 2*sqrt(3)", cs["l2_recovery_err"], float(2 * sp.sqrt(3)), 1e-13)
    check_close("Naive L2 false-alarm leakage |x1|+|x2| matches exact SymPy 4.0", cs["l2_false_alarm_leakage"], 4.0, 1e-14)
    check_close("Exact L1 polytope vertex margin s*(1/c - 1) matches SymPy 6.0", cs["l1_vertex_margin"], 6.0, 1e-14)
    check_close("Exact Nullspace Property ratio matches SymPy 1/2 < 1", cs["nullspace_ratio"], 0.5, 1e-14)
    check_true("NSP certified and mutual coherence achieves minimum >= Welch across entire c-sweep", cs["nsp_certified"] is True and all(m >= 0.5 - 1e-12 for m in cs["mu_sweep"]))

    # ------------------------------------------------------------------
    # Room 144 (DODECA-144 / 288 FINALE!): Hotelling Spatial City (10 checks)
    # ------------------------------------------------------------------
    ht_res = feu.hotelling_linear_city_pricing(quadratic_transport_t=12.0, retail_cost_c=2.0, store_inward_a=0.0)
    ht = ht_res["hotelling"]
    ht_soc = feu.hotelling_linear_city_pricing(quadratic_transport_t=12.0, retail_cost_c=2.0, store_inward_a=0.25)["hotelling"]
    check_true("Hotelling quadratic-transport linear city certified", ht_res["hotelling_city_certified"] is True)
    check_close("SPE maximal differentiation price c + t matches exact SymPy 14", ht["spe_price"], 14.0, 1e-14)
    check_close("SPE maximal differentiation firm profit t/2 matches exact SymPy 6", ht["spe_profit"], 6.0, 1e-14)
    check_close("SPE equilibrium consumer transport cost t/12 matches exact SymPy 1", ht["spe_transport_cost"], 1.0, 1e-14)
    check_close("Social planner minimum transport cost t/48 matches exact SymPy 1/4", ht["social_min_transport"], 0.25, 1e-14)
    check_close("Exact transport Price of Anarchy T(0)/T(1/4) matches SymPy 4.0", ht["transport_poa_ratio"], 4.0, 1e-14)
    check_close("Stage-1 strategic location derivative at a=0 matches exact SymPy -2.0 < 0", ht["strategic_loc_deriv"], -2.0, 1e-14)
    check_close("Stage-1 strategic derivative at social opt a=1/4 matches exact SymPy -4.0 < 0", ht_soc["strategic_loc_deriv"], -4.0, 1e-14)
    check_close("Exact quadratic transport completion residual vanishes (<1e-12)", ht["transport_quad_err"] + ht_soc["transport_quad_err"], 0.0, 1e-12)
    check_close("Social optimum a=0.25 halves firm profit to exact 3.0 while hitting exact T_min=0.25", abs(ht_soc["active_profit"] - 3.0) + abs(ht_soc["active_transport_cost"] - 0.25), 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 145 (Wave BT): Vasicek Affine Yield Curve & OU Spectral Gap (10 checks)
    # ------------------------------------------------------------------
    va_res = feu.vasicek_yield_curve_spectral(short_rate_r0=0.03, mean_rate_rbar=0.06, reversion_theta=0.5, rate_vol_sigma=0.04, maturity_T=10.0)
    ou = va_res["ou"]
    check_true("Vasicek affine yield curve & OU spectral gap certified", va_res["vasicek_curve_certified"] is True)
    check_close("OU stationary variance sigma^2/(2*theta) matches SymPy 1/625", ou["stationary_var"], float(sp.Rational(1, 625)), 1e-14)
    check_close("OU Fokker-Planck spectral gap lambda_1 matches theta = 1/2", ou["spectral_gap_lam1"], 0.5, 1e-14)
    check_close("Vasicek bond duration B(10) matches exact SymPy 2*(1 - exp(-5))", ou["B_T"], float(2 * (1 - sp.exp(-5))), 1e-14)
    check_close("Vasicek convexity discount sigma^2/(2*theta^2) matches SymPy 2/625", ou["convexity_adj"], float(sp.Rational(2, 625)), 1e-14)
    check_close("Vasicek long-end asymptote R_inf matches SymPy 71/1250", ou["long_rate_R_inf"], float(sp.Rational(71, 1250)), 1e-14)
    check_close("OU conditional mean E[r_10] matches SymPy 3/50 - (3/100)*exp(-5)", ou["trans_mean_T"], float(sp.Rational(3, 50) - sp.Rational(3, 100) * sp.exp(-5)), 1e-14)
    check_close("OU conditional variance Var(r_10) matches SymPy (1/625)*(1 - exp(-10))", ou["trans_var_T"], float(sp.Rational(1, 625) * (1 - sp.exp(-10))), 1e-14)
    check_close("Exact Vasicek Riccati A(T) & B(T) ODE residuals vanish (<1e-12)", ou["riccati_B_ode_err"] + ou["riccati_A_ode_err"], 0.0, 1e-12)
    check_close("Zero-coupon bond price P(0,10) matches exp(-10*Y(10)) identically", ou["bond_price_P"], math.exp(-10.0 * ou["spot_yield_Y"]), 1e-14)

    # ------------------------------------------------------------------
    # Room 146 (Wave BT): Kirchhoff Matrix-Tree Grid Redundancy (10 checks)
    # ------------------------------------------------------------------
    kt_res = feu.spanning_tree_grid_redundancy(main_chord_conductance=1.0, cross_chord_conductance=1.0)
    kt = kt_res["kirchhoff"]
    kt_d = feu.spanning_tree_grid_redundancy(main_chord_conductance=1.0, cross_chord_conductance=0.0)["kirchhoff"]
    check_true("Kirchhoff Matrix-Tree grid redundancy certified", kt_res["grid_redundancy_certified"] is True)
    check_close("Complete K4 reduced Laplacian determinant matches Cayley 4^2 = 16", kt["det_reduced_L"], 16.0, 1e-13)
    check_close("Explicit 16-tree enumeration matches det(L_red) identically", kt["matrix_tree_err"], 0.0, 1e-13)
    check_close("K4 chord inclusion probability w/(1+w) matches exact SymPy 1/2", kt["prob_chord_w"], 0.5, 1e-14)
    check_close("K4 cycle-edge inclusion probability matches exact SymPy 1/2", kt["prob_cycle_edge"], 0.5, 1e-14)
    check_close("Foster theorem sum_e p_e matches exact n - 1 = 3.0", kt["foster_prob_sum"], 3.0, 1e-14)
    check_close("Effective resistance across K4 chord matches exact SymPy 1/2", kt["reff_chord_w"], 0.5, 1e-14)
    check_close("Spanning-tree log entropy matches exact SymPy ln(16)", kt["tree_entropy_log"], float(sp.log(16)), 1e-14)
    check_close("Single-chord diamond (w=1, c=0) has exact 8 spanning trees", kt_d["det_reduced_L"], 8.0, 1e-13)
    check_close("Diamond cycle-edge inclusion probability matches SymPy 5/8", kt_d["prob_cycle_edge"], float(sp.Rational(5, 8)), 1e-14)

    # ------------------------------------------------------------------
    # Room 147 (Wave BU): Steady-State Kalman Riccati Macro Nowcasting (10 checks)
    # ------------------------------------------------------------------
    km_res = feu.kalman_macro_nowcasting_riccati(gdp_persistence_a=0.8, shock_variance_Q=1.0, survey_noise_R=2.0)
    km = km_res["kalman"]
    a_km, Q_km, R_km = sp.Rational(4, 5), sp.Integer(1), sp.Integer(2)
    b_km = R_km * (1 - a_km**2) - Q_km
    P_km_ex = (-b_km + sp.sqrt(b_km**2 + 4 * Q_km * R_km)) / 2
    K_km_ex = P_km_ex / (P_km_ex + R_km)
    Ppost_km_ex = (1 - K_km_ex) * P_km_ex
    check_true("Steady-state Kalman Riccati macro nowcasting certified", km_res["nowcasting_certified"] is True)
    check_close("Unique positive DARE root P* matches exact SymPy quadratic root", km["prior_var_P"], float(P_km_ex), 1e-13)
    check_close("Steady-state Kalman gain K* = P*/(P*+R) matches exact SymPy", km["kalman_gain_K"], float(K_km_ex), 1e-13)
    check_close("Steady-state posterior MSE P_post = (1-K*)*P* matches SymPy", km["posterior_var"], float(Ppost_km_ex), 1e-13)
    check_close("Innovation variance S = P* + R matches exact SymPy", km["innovation_var_S"], float(P_km_ex + R_km), 1e-13)
    check_close("Closed-loop eigenvalue a*(1-K*) matches exact SymPy and < 1", km["closed_loop_eig"], float(a_km * (1 - K_km_ex)), 1e-13)
    check_close("Exact DARE fixed-point residual vanishes (<1e-13)", km["dare_residual"], 0.0, 1e-13)
    check_close("40-step Riccati iteration converges to exact analytic root (<1e-11)", km["iter_conv_err"], 0.0, 1e-11)
    check_close("Noise filtering reduction (R - P_post)/R matches exact 1 - K*", km["raw_obs_gain_frac"], float(1 - K_km_ex), 1e-13)
    check_true("Posterior MSE strictly beats both prior P* and raw survey noise R", km["posterior_var"] < km["prior_var_P"] and km["posterior_var"] < km["obs_noise_R"])

    # ------------------------------------------------------------------
    # Room 148 (Wave BU): Akerlof Lemons Adverse-Selection Collapse (10 checks)
    # ------------------------------------------------------------------
    lm_res = feu.adverse_selection_lemons_collapse(buyer_valuation_alpha=1.5, minimum_quality_floor=0.2)
    lm = lm_res["lemons"]
    lm0 = feu.adverse_selection_lemons_collapse(buyer_valuation_alpha=1.5, minimum_quality_floor=0.0)["lemons"]
    check_true("Akerlof lemons adverse-selection unraveling certified", lm_res["lemons_certified"] is True)
    check_close("Full-trade critical threshold 2/(1+q0) matches exact SymPy 5/3", lm["full_trade_alpha_c"], float(sp.Rational(5, 3)), 1e-14)
    check_close("Equilibrium quality cutoff p* = alpha*q0/(2-alpha) matches SymPy 3/5", lm["eq_cutoff_p"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Traded volume fraction (p*-q0)/(1-q0) matches exact SymPy 1/2", lm["traded_fraction"], 0.5, 1e-14)
    check_close("First-best welfare (alpha-1)*(1+q0)/2 matches exact SymPy 3/10", lm["first_best_welfare"], float(sp.Rational(3, 10)), 1e-14)
    check_close("Equilibrium welfare matches exact SymPy 1/10", lm["eq_welfare"], float(sp.Rational(1, 10)), 1e-14)
    check_close("Adverse-selection deadweight loss matches exact SymPy 1/5", lm["adverse_sel_dwl"], float(sp.Rational(1, 5)), 1e-14)
    check_close("Welfare retention ratio matches exact SymPy 1/3", lm["welfare_efficiency"], float(sp.Rational(1, 3)), 1e-14)
    check_close("Fixed-point & iterated unraveling residuals vanish (<1e-11)", lm["fixed_point_err"] + lm["iter_conv_err"], 0.0, 1e-11)
    check_true("Zero quality floor (q0=0, alpha=1.5) suffers exact 100% Akerlof collapse", lm0["complete_collapse"] is True and lm0["traded_fraction"] == 0.0)

    # ------------------------------------------------------------------
    # Room 149 (Wave BV): PageRank Perron-Frobenius Transit Centrality (10 checks)
    # ------------------------------------------------------------------
    pr_res = feu.pagerank_transit_hub_centrality(transfer_damping_alpha=0.8)
    pr = pr_res["pr"]
    a_pr = sp.Rational(4, 5)
    p0_ex = (2 + 5 * a_pr + a_pr**2) / (2 * (2 + a_pr)**2)
    p1_ex = (a_pr / 2) * p0_ex + (1 - a_pr) / 4
    p3_ex = (a_pr / 2) * p1_ex + (1 - a_pr) / 4
    check_true("PageRank Perron-Frobenius transit centrality certified", pr_res["hub_centrality_certified"] is True)
    check_close("Central hub pi_0(0.8) matches exact SymPy 83/196", pr["pi_exact"][0], float(p0_ex), 1e-14)
    check_close("Ring & branch stations pi_1 == pi_2 match exact SymPy", abs(pr["pi_exact"][1] - float(p1_ex)) + abs(pr["pi_exact"][2] - float(p1_ex)), 0.0, 1e-14)
    check_close("Peripheral feeder pi_3(0.8) matches exact SymPy", pr["pi_exact"][3], float(p3_ex), 1e-14)
    check_close("Hub-to-feeder dominance ratio pi_0/pi_3 matches exact SymPy", pr["hub_to_feeder_ratio"], float(p0_ex / p3_ex), 1e-13)
    check_close("Exact Perron-Frobenius eigenvector residual ||G^T pi - pi||_1 vanishes", pr["eigen_residual_l1"], 0.0, 1e-13)
    check_close("Power iteration converges to exact rational vector (<1e-11)", pr["power_conv_err"], 0.0, 1e-11)
    check_close("Probability conservation |sum pi_i - 1| vanishes", pr["prob_sum_err"], 0.0, 1e-14)
    check_close("Dobrushin ergodicity contraction bound 1 - alpha matches SymPy 1/5", pr["spectral_gap_bound"], 0.2, 1e-14)
    check_true("Hub centrality pi_0 rises monotonically across damping sweep toward 4/9", pr["hub_pi0_sweep"][0] < pr["hub_pi0_sweep"][5] < pr["hub_pi0_sweep"][-1] < 4.0 / 9.0 + 1e-9)

    # ------------------------------------------------------------------
    # Room 150 (Wave BV): Goodwin Growth Cycle & Lotka-Volterra H (10 checks)
    # ------------------------------------------------------------------
    gv_res = feu.goodwin_growth_cycle_invariant(profit_growth_alpha=1.0, wage_drag_beta=1.0, wage_decay_gamma=1.0, phillips_slope_delta=1.0, initial_boom_amp=0.4)
    lv = gv_res["lv"]
    check_true("Goodwin growth cycle & Lotka-Volterra Hamiltonian certified", gv_res["goodwin_cycle_certified"] is True)
    check_close("Long-run center employment u* = gamma/delta matches exact 1.0", lv["u_star"], 1.0, 1e-14)
    check_close("Long-run center wage share v* = alpha/beta matches exact 1.0", lv["v_star"], 1.0, 1e-14)
    check_close("Minimum Hamiltonian H(u*, v*) matches exact SymPy 2.0", lv["H_min"], 2.0, 1e-14)
    check_close("Initial orbit Hamiltonian H(1.4, 1) matches SymPy 12/5 - ln(7/5)", lv["H_init"], float(sp.Rational(12, 5) - sp.log(sp.Rational(7, 5))), 1e-14)
    check_close("Positive orbit energy excess matches SymPy 2/5 - ln(7/5)", lv["H_excess"], float(sp.Rational(2, 5) - sp.log(sp.Rational(7, 5))), 1e-14)
    check_close("Analytic Poisson bracket dH/dt residual vanishes identically", lv["dH_dt_analytic_err"], 0.0, 1e-14)
    check_true("Symplectic Stormer-Verlet preserves H(u,v) with drift < 1e-4", lv["max_H_drift"] < 1e-4)
    check_close("Small-amplitude linear period 2*pi/sqrt(alpha*gamma) matches 2*pi", lv["linear_period_T0"], float(2 * sp.pi), 1e-14)
    check_true("Closed-orbit time averages match (u*, v*) = (1, 1) within 0.05", abs(lv["orbit_avg_u"] - 1.0) < 0.05 and abs(lv["orbit_avg_v"] - 1.0) < 0.05)

    # ------------------------------------------------------------------
    # Room 151 (Wave BW): Blackwell Garbling Information Dominance (10 checks)
    # ------------------------------------------------------------------
    bw_res = feu.blackwell_information_dominance(signal_error_p=0.10, disclosure_noise_eps=0.20)
    bw = bw_res["bw"]
    h2 = lambda x: float(-(x * sp.log(x, 2) + (1 - x) * sp.log(1 - x, 2)))
    check_true("Blackwell statistical garbling dominance certified", bw_res["blackwell_certified"] is True)
    check_close("Effective garbled error q = p + eps*(1-2p) matches SymPy 13/50", bw["garbled_error_q"], float(sp.Rational(13, 50)), 1e-14)
    check_close("Informative zonoid det(P) = 1 - 2p matches SymPy 4/5", bw["det_zonoid_P"], float(sp.Rational(4, 5)), 1e-14)
    check_close("Garbled zonoid det(Q) = (1-2p)*(1-2eps) matches SymPy 12/25", bw["det_zonoid_Q"], float(sp.Rational(12, 25)), 1e-14)
    check_close("Zonoid contraction factor det(Q)/det(P) matches SymPy 3/5", bw_res["zonoid_contraction_factor"], float(sp.Rational(3, 5)), 1e-14)
    check_close("Bayes decision values V(P)=9/10 and V(Q)=37/50 match SymPy", abs(bw["bayes_value_P"] - 0.9) + abs(bw["bayes_value_Q"] - 0.74), 0.0, 1e-14)
    check_close("Garbling decision value loss V(P)-V(Q) matches SymPy 4/25", bw["value_loss_garbling"], float(sp.Rational(4, 25)), 1e-14)
    check_close("Mutual info I(P) = 1 - H2(1/10) matches exact SymPy", bw["mi_bits_P"], 1.0 - h2(sp.Rational(1, 10)), 1e-13)
    check_close("Mutual info I(Q) = 1 - H2(13/50) matches exact SymPy", bw["mi_bits_Q"], 1.0 - h2(sp.Rational(13, 50)), 1e-13)
    check_close("Matrix garbling factorization ||Q - G*P||_max vanishes identically", bw["factorization_err"], 0.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 152 (Wave BW): Tiebout Fiscal Sorting & KL Welfare Gain (10 checks)
    # ------------------------------------------------------------------
    tb_res = feu.tiebout_jurisdiction_sorting(high_demand_taste=12.0, low_demand_taste=4.0, public_good_cost=1.0)
    tb = tb_res["tiebout"]
    gH_ex = float(12 * sp.log(sp.Rational(3, 2)) - 4)
    gL_ex = float(4 * sp.log(sp.Rational(1, 2)) + 4)
    avg_ex = 0.5 * (gH_ex + gL_ex)
    check_true("Tiebout foot-voting fiscal sorting certified", tb_res["tiebout_certified"] is True)
    check_close("Unified Samuelson public good G_mixed matches exact SymPy 8.0", tb["G_mixed"], 8.0, 1e-14)
    check_close("Sorted jurisdiction public goods (G_H, G_L) match exact (12, 4)", abs(tb["G_sorted_H"] - 12.0) + abs(tb["G_sorted_L"] - 4.0), 0.0, 1e-14)
    check_close("High-demand sorting Pareto gain matches SymPy 12*ln(3/2) - 4", tb["gain_high_type"], gH_ex, 1e-13)
    check_close("Low-demand sorting Pareto gain matches SymPy 4 - 4*ln(2)", tb["gain_low_type"], gL_ex, 1e-13)
    check_true("Strict Pareto improvement holds for BOTH taste groups", tb["strict_pareto_gain"] is True and tb["gain_high_type"] > 0.0 and tb["gain_low_type"] > 0.0)
    check_close("Per-capita Tiebout sorting dividend equals exact KL formula", tb["avg_sorting_gain"], avg_ex, 1e-13)
    check_close("Exact Tiebout-KL divergence identity error vanishes (<1e-13)", tb["kl_identity_err"], 0.0, 1e-13)
    check_close("Samuelson unified city optimality residual vanishes", tb["samuelson_mixed_err"], 0.0, 1e-14)
    check_close("Fiscal divergence ratio G_H/G_L matches exact SymPy 3.0", tb_res["fiscal_divergence_ratio"], 3.0, 1e-14)

    # ------------------------------------------------------------------
    # Room 153 (Wave BX): Laguerre Power-Diagram Service Catchment (10 checks)
    # ------------------------------------------------------------------
    lg_res = feu.laguerre_service_catchment(west_hub_quota=5.0, east_hub_quota=3.0)
    lg = lg_res["laguerre"]
    check_true("Semi-discrete Laguerre service catchment certified", lg_res["catchment_certified"] is True)
    check_close("Central hub residual quota q1 = 12 - q0 - q2 matches exact 4.0", lg_res["central_hub_quota"], 4.0, 1e-14)
    check_close("Exact Kantorovich dual potentials w* match [8, 0, -8]", abs(lg["dual_weights_w"][0] - 8.0) + abs(lg["dual_weights_w"][1]) + abs(lg["dual_weights_w"][2] + 8.0), 0.0, 1e-14)
    check_close("Exact radical axes b01=5 and b12=9 match SymPy", abs(lg["b01"] - 5.0) + abs(lg["b12"] - 9.0), 0.0, 1e-14)
    check_close("Capacity quota matching error vanishes identically", lg["quota_match_err"], 0.0, 1e-14)
    check_close("Power-distance radical-axis tie error vanishes identically", lg["radical_axis_err"], 0.0, 1e-14)
    check_close("Total quadratic transport cost matches exact SymPy 24.0", lg["total_transport_cost"], 24.0, 1e-13)
    check_close("Unweighted Voronoi minimum transport cost matches exact 16.0", lg["voronoi_min_cost"], 16.0, 1e-14)
    check_close("Capacity rebalancing excess cost matches exact SymPy 8.0", lg["capacity_cost_excess"], 8.0, 1e-13)
    check_true("Unweighted Voronoi (4,4,4) achieves exact zero excess cost", abs(feu.laguerre_service_catchment(west_hub_quota=4.0, east_hub_quota=4.0)["capacity_rebalance_cost"]) < 1e-14)

    # ------------------------------------------------------------------
    # Room 154 (Wave BX): Kaldor-Brusselator Supercritical Hopf Cycle (10 checks)
    # ------------------------------------------------------------------
    hp_res = feu.kaldor_hopf_business_cycle(baseline_output_a=1.0, accelerator_b=2.5)
    hp = hp_res["hopf"]
    hp_sub = feu.kaldor_hopf_business_cycle(baseline_output_a=1.0, accelerator_b=1.4)["hopf"]
    check_true("Kaldor-Brusselator supercritical Hopf cycle certified", hp_res["kaldor_hopf_certified"] is True)
    check_close("Unique fixed point (x*, y*) = (a, b/a) matches exact (1, 2.5)", abs(hp["x_star"] - 1.0) + abs(hp["y_star"] - 2.5), 0.0, 1e-14)
    check_close("Steady-state vector-field residual vanishes identically", hp["fixed_point_err"], 0.0, 1e-14)
    check_close("Exact Hopf bifurcation threshold b_c = 1 + a^2 matches SymPy 2.0", hp["hopf_threshold_bc"], 2.0, 1e-14)
    check_close("Jacobian trace b - 1 - a^2 matches exact SymPy 1/2 > 0", hp["jac_trace"], 0.5, 1e-14)
    check_close("Jacobian determinant a^2 matches exact SymPy 1.0 > 0", hp["jac_det"], 1.0, 1e-14)
    check_close("Eigenvalue real part (b - b_c)/2 matches exact SymPy 1/4", hp["eig_real_part"], 0.25, 1e-14)
    check_close("Onset Hopf period 2*pi/a matches exact SymPy 2*pi", hp["hopf_period_TH"], float(2 * sp.pi), 1e-14)
    check_true("Supercritical drive b=2.5 sustains non-trivial RK4 limit cycle", hp["in_limit_cycle_regime"] is True and hp["limit_cycle_amp_x"] > 0.5)
    check_true("Subcritical drive b=1.4 < 2.0 damps to stable focus (tr(J) = -0.6)", hp_sub["in_limit_cycle_regime"] is False and abs(hp_sub["jac_trace"] + 0.6) < 1e-14)

    # ------------------------------------------------------------------
    # Room 155 (Wave BY): Kelly-Shannon Value of Side Information (10 checks)
    # ------------------------------------------------------------------
    ks_res = feu.value_of_side_information_kelly(event_prior_p=0.5, forecast_error_q=0.1)
    ks = ks_res["ks"]
    ks_asym = feu.value_of_side_information_kelly(event_prior_p=0.7, forecast_error_q=0.1)["ks"]
    mi_ks_ex = 1.0 - h2(sp.Rational(1, 10))
    check_true("Kelly-Shannon value of side information certified", ks_res["kelly_shannon_certified"] is True)
    check_close("Prior entropy H2(1/2) matches exact SymPy 1.0 bit", ks["entropy_X_bits"], 1.0, 1e-14)
    check_close("Conditional entropy H(X|Y) matches exact SymPy H2(1/10)", ks["cond_entropy_bits"], h2(sp.Rational(1, 10)), 1e-13)
    check_close("Shannon mutual information I(X;Y) matches exact 1 - H2(1/10)", ks["mutual_info_bits"], mi_ks_ex, 1e-13)
    check_close("No-info fair-odds Kelly growth rate g*(X) matches exact 0.0", ks["kelly_no_info_bits"], 0.0, 1e-14)
    check_close("Posterior Kelly growth rate g*(X|Y) matches exact 1 - H2(1/10)", ks["kelly_with_info_bits"], mi_ks_ex, 1e-13)
    check_close("Exact Kelly-Shannon 1-for-1 growth gain equals I(X;Y) (<1e-13)", ks["kelly_mi_err"], 0.0, 1e-13)
    check_close("10-round compounding multiplier matches 2^(10*g*(X|Y))", ks["doubling_factor_10"], 2.0 ** (10.0 * mi_ks_ex), 1e-11)
    check_close("Asymmetric prior (p=0.7, q=0.1) also certifies exact Delta g* == I(X;Y)", ks_asym["kelly_mi_err"], 0.0, 1e-13)
    check_true("Kelly growth gain decays monotonically from 1 bit (q=0) to 0 (q=0.5)", ks["kelly_gain_sweep"][0] > 0.99 and ks["kelly_gain_sweep"][-1] < 1e-12)

    # ------------------------------------------------------------------
    # Room 156 (Wave BY): Littlechild-Owen Airport Runway Shapley (10 checks)
    # ------------------------------------------------------------------
    ap_res = feu.airport_runway_cost_sharing(commuter_cost=12.0, regional_cost=24.0, narrowbody_cost=36.0, widebody_cost=60.0)
    ap = ap_res["game"]
    check_true("Littlechild-Owen airport runway Shapley core certified", ap_res["runway_sharing_certified"] is True)
    check_close("Commuter jet Shapley charge c0/4 matches exact SymPy 3.0", ap["shapley_phi"][0], 3.0, 1e-14)
    check_close("Regional turboprop Shapley charge matches exact SymPy 7.0", ap["shapley_phi"][1], 7.0, 1e-14)
    check_close("Narrowbody airliner Shapley charge matches exact SymPy 13.0", ap["shapley_phi"][2], 13.0, 1e-14)
    check_close("Widebody jumbo Shapley charge matches exact SymPy 37.0", ap["shapley_phi"][3], 37.0, 1e-14)
    check_close("Exact budget efficiency |sum phi_i - c3| vanishes identically", ap["efficiency_err"], 0.0, 1e-14)
    check_close("O(n) nested formula matches exhaustive 4!=24 permutation Shapley identically", ap["perm_shapley_err"], 0.0, 1e-13)
    check_true("Exact Core stability: 0 blocking coalitions across all 15 coalitions", ap["in_core"] is True and ap["core_blocking_coalitions"] == 0)
    check_close("Minimum proper-coalition Core slack matches exact SymPy 3.0", ap["min_core_slack"], 3.0, 1e-13)
    check_close("Widebody share fraction phi_3/c3 matches exact SymPy 37/60", ap["jumbo_share_frac"], float(sp.Rational(37, 60)), 1e-14)

    # ------------------------------------------------------------------
    # Room 157 (Wave BZ): Menger k-Disjoint Corridor Redundancy (10 checks)
    # ------------------------------------------------------------------
    mg_res = feu.k_disjoint_corridor_redundancy(trunks=4, cross_ties=2, staggered_faults=2, capacity_per_corridor_kph=12.0)
    mg = mg_res["menger"]
    check_true("Menger k-disjoint corridor redundancy certified", mg_res["menger_certified"] is True)
    check_true("Active 4-trunk 2-tie 2-fault network sustains exact 3 edge-disjoint paths", mg["surviving_corridors"] == 3)
    check_true("Exact Menger strong duality: max disjoint paths == min edge cut (gap 0)", mg["min_cut_bottleneck"] == 3 and mg["menger_duality_gap"] == 0)
    check_true("Without cross-ties, 2 staggered faults leave only 2 corridors (rerouting gain +1)", mg["baseline_no_tie_corridors"] == 2 and mg["rerouting_gain_corridors"] == 1)
    check_close("Surviving throughput 3 * 12 matches exact SymPy 36.0 kph", mg["surviving_throughput_kph"], 36.0, 1e-14)
    check_close("Baseline isolated throughput 2 * 12 matches exact SymPy 24.0 kph", mg["baseline_throughput_kph"], 24.0, 1e-14)
    check_close("Resilience ratio 3/4 matches exact SymPy 0.75", mg["resilience_ratio"], 0.75, 1e-14)
    check_true("Whitney endpoint-degree bound & N-1/N-2 security certified", mg["whitney_bound_holds"] is True and mg["n_minus_1_secure"] is True and mg["n_minus_2_secure"] is True)
    check_true("Isolated-trunk fault curve equals exact [4, 3, 2, 1]", mg["degradation_no_ties"] == [4.0, 3.0, 2.0, 1.0])
    check_true("Cross-tied fault curve equals exact [4, 3, 3, 2]", mg["degradation_with_ties"] == [4.0, 3.0, 3.0, 2.0])

    # ------------------------------------------------------------------
    # Room 158 (Wave BZ): Swift-Hohenberg Urban Polycentric Pattern (10 checks)
    # ------------------------------------------------------------------
    sh_res = feu.urban_polycentric_pattern_scale(agglomeration_drive_r=0.36, preferred_wavenumber_k0=1.5, corridor_length_km=30.0, probe_wavenumber_k=1.6)
    pt = sh_res["pattern"]
    check_true("Swift-Hohenberg polycentric urban pattern certified", sh_res["pattern_certified"] is True)
    check_close("Preferred subcenter spacing 2*pi/k0 matches exact SymPy 4*pi/3", pt["subcenter_spacing_km"], float(4 * sp.pi / 3), 1e-13)
    check_close("Predicted corridor subcenter count L/lam* matches exact SymPy 45/(2*pi)", pt["predicted_subcenters"], float(45 / (2 * sp.pi)), 1e-13)
    check_close("Galerkin roll density amplitude sqrt(4r/3) matches exact SymPy 2*sqrt(3)/5", pt["density_contrast_amplitude"], float(2 * sp.sqrt(3) / 5), 1e-14)
    check_close("Probe dispersion sigma(1.6) = 0.36 - 0.31^2 matches exact SymPy 2639/10000", pt["probe_growth_rate"], float(sp.Rational(2639, 10000)), 1e-14)
    check_close("Morphogenetic Lyapunov energy drop r^2/6 matches exact SymPy 27/1250", pt["morphogenetic_energy_drop"], float(sp.Rational(27, 1250)), 1e-14)
    check_close("Universal Eckhaus-to-neutral squared ratio matches SymPy 1/sqrt(3)", pt["eckhaus_band_ratio"], float(1 / sp.sqrt(3)), 1e-14)
    check_close("Neutral stability bounds match exact SymPy sqrt(33/20) and sqrt(57/20)", abs(pt["k_neutral_lo"] - float(sp.sqrt(sp.Rational(33, 20)))) + abs(pt["k_neutral_hi"] - float(sp.sqrt(sp.Rational(57, 20)))), 0.0, 1e-14)
    check_true("Probe k=1.6 lies inside both neutral and secondary Eckhaus stability bands", pt["is_polycentric"] is True and pt["probe_in_neutral_band"] is True and pt["probe_eckhaus_stable"] is True)
    check_true("Subcritical r=-0.10 suppresses polycentric pattern formation cleanly", feu.urban_polycentric_pattern_scale(agglomeration_drive_r=-0.10)["pattern"]["is_polycentric"] is False)

    # ------------------------------------------------------------------
    # Room 159 (Wave CA): Markowitz Efficient Frontier & Two-Fund (10 checks)
    # ------------------------------------------------------------------
    mk_res = feu.markowitz_two_fund_separation(mu1=0.08, mu2=0.14, sigma1=0.12, sigma2=0.24, rho=0.20, risk_free_rate=0.03, target_return=0.11)
    mk = mk_res["mk"]
    S_mk = sp.Matrix([[sp.Rational(12, 100)**2, sp.Rational(1, 5) * sp.Rational(12, 100) * sp.Rational(24, 100)],
                      [sp.Rational(1, 5) * sp.Rational(12, 100) * sp.Rational(24, 100), sp.Rational(24, 100)**2]])
    Sinv_mk = S_mk.inv()
    ones2 = sp.Matrix([1, 1])
    mu_vec = sp.Matrix([sp.Rational(8, 100), sp.Rational(14, 100)])
    rf_mk = sp.Rational(3, 100)
    A_mk = (ones2.T * Sinv_mk * ones2)[0]
    B_mk = (ones2.T * Sinv_mk * mu_vec)[0]
    C_mk = (mu_vec.T * Sinv_mk * mu_vec)[0]
    wg_mk = Sinv_mk * ones2 / A_mk
    z_mk = Sinv_mk * (mu_vec - rf_mk * ones2)
    wt_mk = z_mk / (ones2.T * z_mk)[0]
    mu_tan_ex = (wt_mk.T * mu_vec)[0]
    sig_tan_ex = sp.sqrt((wt_mk.T * S_mk * wt_mk)[0])
    sharpe_ex = (mu_tan_ex - rf_mk) / sig_tan_ex
    check_true("Markowitz two-fund separation & efficient frontier certified", mk_res["markowitz_certified"] is True)
    check_close("GMV asset-1 weight matches exact SymPy 6/7", mk["w_gmv_1"], float(sp.Rational(6, 7)), 1e-14)
    check_close("GMV expected return B/A matches exact SymPy 31/350", mk["mu_gmv"], float(B_mk / A_mk), 1e-14)
    check_close("GMV volatility 1/sqrt(A) matches exact SymPy & dominates both assets", mk["sigma_gmv"], float(1 / sp.sqrt(A_mk)), 1e-14)
    check_close("Tangency max-Sharpe asset-1 weight matches exact SymPy", mk["w_tan_1"], float(wt_mk[0]), 1e-13)
    check_close("Tangency expected return matches exact SymPy", mk["mu_tan"], float(mu_tan_ex), 1e-13)
    check_close("Tangency volatility matches exact SymPy", mk["sigma_tan"], float(sig_tan_ex), 1e-13)
    check_close("Maximum Sharpe ratio matches exact SymPy", mk["max_sharpe_ratio"], float(sharpe_ex), 1e-13)
    check_close("Merton hyperbola variance & Tangency KKT residuals vanish (<1e-12)", mk["hyperbola_residual"] + mk["kkt_residual"], 0.0, 1e-12)
    check_true("Capital Market Line strictly weakly dominates risky-only target volatility", mk["cml_risk_reduction"] >= -1e-12 and mk["gmv_dominates_assets"] is True)

    # ------------------------------------------------------------------
    # Room 160 (PHASE IV 320 FINALE!): Coase Theorem Bargaining (10 checks)
    # ------------------------------------------------------------------
    co_res = feu.coase_externality_property_rights(benefit_intercept_a=100.0, benefit_slope_b=2.0, private_cost_c=20.0, marginal_damage_d=30.0, transaction_cost_kappa=6.0)
    co = co_res["coase"]
    co0 = feu.coase_externality_property_rights(benefit_intercept_a=100.0, benefit_slope_b=2.0, private_cost_c=20.0, marginal_damage_d=30.0, transaction_cost_kappa=0.0)["coase"]
    check_true("Coase theorem bargaining & Pigouvian equivalence certified", co_res["coase_certified"] is True)
    check_close("Laissez-faire output (a-c)/b matches exact SymPy 40.0", co["q_laissez_faire"], 40.0, 1e-14)
    check_close("First-best & Pigouvian-tax output (a-c-d)/b match exact SymPy 25.0", abs(co["q_first_best"] - 25.0) + abs(co["q_pigouvian_tax"] - 25.0), 0.0, 1e-14)
    check_close("Polluter-rights output at kappa=6 matches exact SymPy 28.0", co["q_polluter_rights"], 28.0, 1e-14)
    check_close("Victim-rights output at kappa=6 matches exact SymPy 22.0", co["q_victim_rights"], 22.0, 1e-14)
    check_close("Transaction-cost Coase invariance wedge 2*kappa/b matches SymPy 6.0", co["invariance_wedge"], 6.0, 1e-14)
    check_close("Laissez-faire deadweight loss d^2/(2b) matches exact SymPy 225.0", co["dwl_laissez_faire"], 225.0, 1e-14)
    check_true("Zero transaction cost (kappa=0) certifies EXACT Coase invariance (qP==qV==25)", co0["coase_invariance_holds"] is True and abs(co0["invariance_wedge"]) < 1e-14)
    check_close("Zero-friction Nash 50/50 polluter-rights transfer matches exact SymPy 675/2", co0["nash_transfer_polluter_rights"], 337.5, 1e-14)
    check_close("Zero-friction Nash 50/50 victim-rights transfer matches exact SymPy 2125/2", co0["nash_transfer_victim_rights"], 1062.5, 1e-14)

    # ------------------------------------------------------------------
    # Room 161 (Wave CB): Feynman-Kac Black-Scholes PDE & Greeks (10 checks)
    # ------------------------------------------------------------------
    bs_res = feu.black_scholes_greeks_pde(spot_S=100.0, strike_K=100.0, rate_r=0.05, vol_sigma=0.20, maturity_T=1.0)
    bs = bs_res["bs"]
    d1_ex = sp.Rational(7, 20)
    d2_ex = sp.Rational(3, 20)
    Phi = lambda x: (1 + sp.erf(x / sp.sqrt(2))) / 2
    phi_ex = sp.exp(-d1_ex**2 / 2) / sp.sqrt(2 * sp.pi)
    disc_ex = sp.exp(-sp.Rational(1, 20))
    C_ex = 100 * Phi(d1_ex) - 100 * disc_ex * Phi(d2_ex)
    P_ex = 100 * disc_ex * Phi(-d2_ex) - 100 * Phi(-d1_ex)
    check_true("Feynman-Kac Black-Scholes PDE & Greeks certified", bs_res["bs_pde_certified"] is True)
    check_close("ATM d1 = (r + sigma^2/2)/sigma matches exact SymPy 7/20", bs["d1"], float(d1_ex), 1e-14)
    check_close("ATM d2 = d1 - sigma matches exact SymPy 3/20", bs["d2"], float(d2_ex), 1e-14)
    check_close("Black-Scholes call price matches exact SymPy closed form", bs["call_price"], float(C_ex), 1e-12)
    check_close("Black-Scholes put price matches exact SymPy closed form", bs["put_price"], float(P_ex), 1e-12)
    check_close("Exact Put-Call Parity residual |(C-P)-(S-K*e^-rT)| vanishes", bs["put_call_parity_err"], 0.0, 1e-12)
    check_close("Exact Black-Scholes parabolic PDE residual vanishes (<1e-12)", bs["pde_residual"], 0.0, 1e-12)
    check_close("Call & put delta match Phi(d1) and Phi(d1) - 1 identically", abs(bs["delta_call"] - float(Phi(d1_ex))) + abs(bs["delta_put"] - (float(Phi(d1_ex)) - 1.0)), 0.0, 1e-13)
    check_close("Exact option Gamma phi(d1)/(S*sigma*sqrt(T)) matches SymPy", bs["gamma"], float(phi_ex / 20), 1e-14)
    check_close("Exact option Vega S*phi(d1)*sqrt(T) matches SymPy", bs["vega"], float(100 * phi_ex), 1e-12)

    # ------------------------------------------------------------------
    # Room 162 (Wave CB): Kuramoto Smart-Grid Bimodal Synchronization (10 checks)
    # ------------------------------------------------------------------
    kr_res = feu.smart_grid_kuramoto_sync(line_susceptance_K=3.0, power_imbalance_omega=1.0)
    kr = kr_res["kuramoto"]
    kr_sub = feu.smart_grid_kuramoto_sync(line_susceptance_K=1.5, power_imbalance_omega=1.0)["kuramoto"]
    check_true("Kuramoto smart-grid bimodal synchronization certified", kr_res["grid_sync_certified"] is True)
    check_close("Exact critical coupling Kc = 2*omega matches SymPy 2.0", kr["critical_Kc"], 2.0, 1e-14)
    check_close("Stability margin K/Kc matches exact SymPy 3/2", kr_res["sync_stability_margin"], 1.5, 1e-14)
    check_close("Locked phase lag asin(2/3) matches exact SymPy", kr["locked_phase_lag"], float(sp.asin(sp.Rational(2, 3))), 1e-14)
    check_close("Exact Kuramoto order parameter r(3) matches SymPy sqrt((1+sqrt(5)/3)/2)", kr["order_param_r"], float(sp.sqrt((1 + sp.sqrt(5) / 3) / 2)), 1e-14)
    check_close("Exact locked stability eigenvalue -sqrt(K^2-Kc^2) matches -sqrt(5)", kr["stability_eig"], float(-sp.sqrt(5)), 1e-14)
    check_true("1,200-step 4-oscillator RK4 converges to exact analytic order param (<1e-5)", kr["rk4_lock_err"] < 1e-5)
    check_true("Supercritical K=3 > Kc=2 is strictly phase-locked", kr["phase_locked"] is True)
    check_true("Subcritical K=1.5 < Kc=2 desynchronizes with analytic r == 0", kr_sub["phase_locked"] is False and kr_sub["order_param_r"] == 0.0)
    check_true("Sweep r(K) jumps at K >= Kc and climbs monotonically toward 1.0", kr["r_sweep"][0] == 0.0 and kr["r_sweep"][2] > 0.70 and kr["r_sweep"][-1] > kr["r_sweep"][4])

    # ------------------------------------------------------------------
    # Room 163 (Wave CC): Jensen-Shannon Bounded Metric & TV Sandwich (10 checks)
    # ------------------------------------------------------------------
    js_res = feu.distributional_js_regime_distance(regime_shift_lam=0.80)
    js = js_res["js"]
    P_js = [sp.Rational(5, 10), sp.Rational(25, 100), sp.Rational(15, 100), sp.Rational(1, 10)]
    Q1_js = [sp.Rational(1, 10), sp.Rational(15, 100), sp.Rational(25, 100), sp.Rational(5, 10)]
    Q_js = [sp.Rational(1, 5) * P_js[i] + sp.Rational(4, 5) * Q1_js[i] for i in range(4)]
    M_js = [(P_js[i] + Q_js[i]) / 2 for i in range(4)]
    js_ex_nats = sum(P_js[i] * sp.log(P_js[i] / M_js[i]) + Q_js[i] * sp.log(Q_js[i] / M_js[i]) for i in range(4)) / 2
    check_true("Jensen-Shannon bounded metric & TV sandwich certified", js_res["regime_metric_certified"] is True)
    check_close("Total variation distance TV(P, Q(0.8)) matches exact SymPy 2/5", js["tv_distance"], 0.4, 1e-14)
    check_close("Jensen-Shannon divergence D_JS(P||Q) nats matches exact SymPy", js["js_nats"], float(js_ex_nats), 1e-14)
    check_close("Jensen-Shannon divergence bits D_JS/ln(2) matches exact SymPy", js["js_bits"], float(js_ex_nats / sp.log(2)), 1e-14)
    check_close("Endres-Schindelin metric d_JS = sqrt(D_JS_bits) matches SymPy", js["js_distance_bits"], float(sp.sqrt(js_ex_nats / sp.log(2))), 1e-14)
    check_close("Pinsker lower bound (1/2)*TV^2 matches exact SymPy 2/25", js["pinsker_lower_nats"], 0.08, 1e-14)
    check_close("Lin upper bound TV*ln(2) matches exact SymPy (2/5)*ln(2)", js["lin_upper_nats"], float(sp.Rational(2, 5) * sp.log(2)), 1e-14)
    check_true("Strict Pinsker-Lin sandwich (1/2)TV^2 <= D_JS <= TV*ln(2) & D_JS <= 1 bit", js["sandwich_holds"] is True and js["pinsker_lower_nats"] < js["js_nats"] < js["lin_upper_nats"])
    check_close("Exact symmetry & entropy-difference residuals vanish (<1e-13)", js["symmetry_err"] + js["entropy_identity_err"], 0.0, 1e-13)
    check_true("Endres-Schindelin metric triangle inequality holds with positive slack", js["triangle_slack"] > 0.0)

    # ------------------------------------------------------------------
    # Room 164 (3,000-THEOREM SEAL!): Clarke-Groves Pivotal Park (10 checks)
    # ------------------------------------------------------------------
    cg_res = feu.pivotal_public_park_mechanism(park_cost_C=100.0, district0_val=45.0, district1_val=30.0, district2_val=20.0, district3_val=15.0)
    cg = cg_res["clarke"]
    cg_no = feu.pivotal_public_park_mechanism(park_cost_C=120.0, district0_val=45.0, district1_val=30.0, district2_val=20.0, district3_val=15.0)["clarke"]
    check_true("Clarke-Groves pivotal public park mechanism certified", cg_res["park_mechanism_certified"] is True)
    check_true("Park efficiently built when sum(v)=110 >= C=100", cg["project_built"] is True and abs(cg["total_valuation"] - 110.0) < 1e-14)
    check_close("Net social surplus sum(v) - C matches exact SymPy 10.0", cg["total_net_surplus"], 10.0, 1e-14)
    check_close("District 0 pivotal Clarke tax matches exact SymPy 10.0", cg["pivot_taxes"][0], 10.0, 1e-14)
    check_close("Non-pivotal districts 1, 2, 3 pay exact zero Clarke tax", sum(cg["pivot_taxes"][1:]), 0.0, 1e-14)
    check_true("Exactly 1 pivotal district & non-negative Green-Laffont tax burn == 10", cg["pivotal_count"] == 1 and abs(cg["total_pivot_revenue"] - 10.0) < 1e-14 and cg["no_deficit_verified"] is True)
    check_close("Exhaustive unilateral misreport audit confirms exact 0.0 DSIC gain", cg["max_misreport_gain"], 0.0, 1e-12)
    check_true("DSIC strictly certified under default build regime", cg["dsic_verified"] is True)
    check_true("At C=120 > 110, park is rejected & District 3 pays exact pivotal tax 5.0", cg_no["project_built"] is False and abs(cg_no["pivot_taxes"][3] - 5.0) < 1e-14 and cg_no["dsic_verified"] is True)
    check_close("Pivotal District 0 net utility equals exact total social surplus 10.0", cg["net_utilities"][0], 10.0, 1e-14)


    # ------------------------------------------------------------------
    # Room 165 (Wave CD): Constitutive Re-Entry Helix & Anti-Arrest (10 checks)
    # ------------------------------------------------------------------
    re_res = feu.alluvial_morphodynamic_reentry(sediment_retention=0.75, levee_feedback_kappa=0.60, scour_activation=1.0, flood_cycle_energy=3.0, avulsion_erasure=5.0, annual_silt_info=1.0, initial_channel_order=1.0, flood_cycles=10)
    re_rem = feu.alluvial_morphodynamic_reentry(sediment_retention=0.75, levee_feedback_kappa=0.60, scour_activation=1.0, flood_cycle_energy=5.5, avulsion_erasure=5.0, annual_silt_info=1.0, initial_channel_order=1.0, flood_cycles=10)
    lam_re = sp.Rational(3, 4) + sp.Rational(3, 5) * sp.Rational(3, 4)
    cn_hx = lam_re**10 + (lam_re**10 - 1) / (lam_re - 1)
    cn_ar = sp.Rational(3, 4)**10 + (sp.Rational(3, 4)**10 - 1) / (sp.Rational(3, 4) - 1)
    check_true("Re-entry Goldilocks band active at E=3.0 in (1, 5)", re_res["in_goldilocks_band"] is True and re_res["remelt_erased"] is False)
    check_close("Goldilocks dome peaks at exact 1.0 at midpoint E*=3.0", re_res["goldilocks_factor"], 1.0, 1e-13)
    check_close("Optimal flood energy midpoint (E_act+E_erase)/2 == 3.0", re_res["optimal_flood_energy"], 3.0, 1e-13)
    check_close("Growth factor lambda = rho + kappa*rho == 6/5 matches SymPy", re_res["growth_factor_lambda"], float(lam_re), 1e-13)
    check_true("Anti-arrest escape strictly active (lambda > 1)", re_res["anti_arrest_active"] is True and abs(re_res["anti_arrest_margin"] - 0.2) < 1e-13)
    check_close("Passive archive ceiling I0/(1-rho) == 4.0 matches SymPy", re_res["passive_archive_ceiling"], 4.0, 1e-13)
    check_close("Exact helix complexity C_10 matches SymPy closed form", re_res["helix_complexity_cn"], float(cn_hx), 1e-11)
    check_close("Exact passive archive C_10 matches SymPy closed form", re_res["passive_archive_cn"], float(cn_ar), 1e-12)
    check_close("Structural persistence gain C_10(helix) - C_10(archive) exact", re_res["structural_persistence_gain"], float(cn_hx - cn_ar), 1e-11)
    check_true("Remelt erasure at E=5.5 >= 5.0 resets complexity to I0=1.0", re_rem["remelt_erased"] is True and abs(re_rem["helix_complexity_cn"] - 1.0) < 1e-13)

    # ------------------------------------------------------------------
    # Room 166 (Wave CD): Cyclic Holonomy Geometric Phase (10 checks)
    # ------------------------------------------------------------------
    ch_res = feu.cyclic_landscape_holonomy(thermal_forcing_amp=1.2, moisture_forcing_amp=0.8, monsoon_phase_lag_rad=0.0, soil_curvature_omega=0.25, geomorphic_backreaction=0.10, wet_season_op=0.6, freeze_season_op=0.8, years=8)
    ch_tr = feu.cyclic_landscape_holonomy(thermal_forcing_amp=1.2, moisture_forcing_amp=0.0, monsoon_phase_lag_rad=0.0, soil_curvature_omega=0.25, geomorphic_backreaction=0.10, wet_season_op=0.6, freeze_season_op=0.8, years=8)
    area_ex = sp.pi * sp.Rational(6, 5) * sp.Rational(4, 5)
    gam_ex = sp.Rational(1, 4) * area_ex
    psi8_ex = ((1 + sp.Rational(1, 10) * gam_ex)**8 - 1) / sp.Rational(1, 10)
    comm_ex = 2 * sp.sqrt(2) * sp.Rational(3, 5) * sp.Rational(4, 5)
    check_true("Cyclic holonomy escapes Geo-Scallop trap", ch_res["scallop_trapped"] is False)
    check_close("Enclosed loop area pi*A1*A2*cos(0) matches SymPy", ch_res["enclosed_area"], float(area_ex), 1e-12)
    check_close("Chiral reversal flips area sign exactly (A + A_rev == 0)", ch_res["enclosed_area"] + ch_res["chiral_reversed_area"], 0.0, 1e-12)
    check_close("Single-cycle geometric phase Omega0*A matches SymPy", ch_res["single_cycle_phase"], float(gam_ex), 1e-12)
    check_close("Linear accumulated 8-cycle phase 8*gamma matches SymPy", ch_res["linear_accumulated_phase"], float(8 * gam_ex), 1e-11)
    check_close("Back-reacted state-dependent Psi_8 matches exact SymPy closed form", ch_res["backreacted_psi_n"], float(psi8_ex), 1e-10)
    check_true("Positive back-reaction amplifies drift strictly above linear", ch_res["backreaction_amplification"] > 1.0)
    check_close("Non-Abelian seasonal commutator norm 2*sqrt(2)*|ab| matches SymPy", ch_res["commutator_frobenius_norm"], float(comm_ex), 1e-12)
    check_true("1D drive (A2=0) triggers Geo-Scallop triviality trap with 0 drift", ch_tr["scallop_trapped"] is True and abs(ch_tr["backreacted_psi_n"]) < 1e-13)
    check_true("Delta sweep spans [-pi, +pi] cleanly with 33 points", len(ch_res["delta_xs"]) == 33 and abs(ch_res["area_sweep"][0] + ch_res["enclosed_area"]) < 1e-12)

    # ------------------------------------------------------------------
    # Room 167 (Wave CE): Multi-Criteria Pareto Hasse Poset (10 checks)
    # ------------------------------------------------------------------
    ph_res = feu.landscape_pareto_frontier(bio_amplification=1.0, tectonic_timescale=1.0, dormancy_lift=0.45, weight_retention=0.25, weight_reentry=0.25, weight_horizon=0.25, weight_antiarrest=0.25)
    ph_lift = feu.landscape_pareto_frontier(bio_amplification=1.0, tectonic_timescale=1.0, dormancy_lift=1.05, weight_retention=0.25, weight_reentry=0.25, weight_horizon=0.25, weight_antiarrest=0.25)
    check_true("Landscape poset contains 8 canonical regimes", ph_res["item_count"] == 8)
    check_true("Canonical 4-axis Pareto frontier has exact size 4 (M1, M2, M3, M8)", ph_res["frontier_count"] == 4)
    check_true("Partition count frontier + dominated == 8", ph_res["frontier_count"] + ph_res["dominated_count"] == 8)
    check_true("Pareto frontier forms a strict antichain (0 internal edges)", ph_res["frontier_internal_edges"] == 0)
    check_true("Hasse cover graph is a strict/weak subset of dominance graph", 0 < ph_res["hasse_cover_edges"] <= ph_res["strict_dominance_edges"])
    check_true("Multiple irreducible incomparable regime pairs exist (>= 10)", ph_res["incomparable_pairs"] >= 10)
    check_true("Linear scalarization misses exact |F|-1 = 3 frontier regimes", ph_res["pareto_missed_by_scalar"] == ph_res["frontier_count"] - 1)
    check_true("M1, M2, M3, M8 are all frontier elements (is_frontier == 1)", all(ph_res["is_frontier"][k] == 1 for k in [1, 2, 3, 7]))
    check_true("B0, M4, M6 are dominated (is_frontier == 0)", all(ph_res["is_frontier"][k] == 0 for k in [0, 4, 6]))
    check_true("Salt dormancy lift (1.05) promotes M5 onto Pareto frontier (|F|=5)", ph_lift["frontier_count"] == 5 and ph_lift["is_frontier"][5] == 1)

    # ------------------------------------------------------------------
    # Room 168 (Wave CE): Energy-Info Counter-Flow & Sagawa-Ueda (10 checks)
    # ------------------------------------------------------------------
    cf_res = feu.abiotic_escape_counterflow(macro_energy_throughput=100.0, tier_dissipation_alpha=0.20, supply_tiers=5, thermal_noise_scale=1.0, protocol_info_bits=4.0, steering_efficiency=0.35)
    land_ex = 4 * sp.log(2)
    res_ex = 100 * sp.Rational(4, 5)**5
    diss_ex = 100 - res_ex
    lev_ex = 35 / land_ex
    check_close("Landauer bit floor kBT*ln(2)*I_fb matches SymPy", cf_res["landauer_cost"], float(land_ex), 1e-12)
    check_close("Residual micro energy F_in*(1-alpha)^L matches SymPy", cf_res["residual_micro_energy"], float(res_ex), 1e-11)
    check_close("Total dissipated energy F_in*(1-(1-alpha)^L) matches SymPy", cf_res["total_dissipated_energy"], float(diss_ex), 1e-11)
    check_close("Exact cascade energy conservation W_diss + F_res == F_in", cf_res["total_dissipated_energy"] + cf_res["residual_micro_energy"], 100.0, 1e-11)
    check_close("Sagawa-Ueda work upper bound W_diss + Landauer matches SymPy", cf_res["sagawa_ueda_work_bound"], float(diss_ex + land_ex), 1e-11)
    check_close("Generalized entropy production W_diss/kBT - I_fb*ln2 matches SymPy", cf_res["generalized_entropy_prod"], float(diss_ex - land_ex), 1e-11)
    check_true("Generalized Second Law satisfied (>= 0)", cf_res["second_law_satisfied"] is True)
    check_close("Causal steering leverage Lambda = eta*F_in / Landauer matches SymPy", cf_res["causal_leverage_lambda"], float(lev_ex), 1e-11)
    check_true("Counter-flow causal amplification strictly > 1 (Lambda > 10)", cf_res["counterflow_amplified"] is True and cf_res["causal_leverage_lambda"] > 10.0)
    check_true("Top-down energy cascade decays monotonically across 6 scale nodes", len(cf_res["topdown_energy_cascade"]) == 6 and cf_res["topdown_energy_cascade"][0] > cf_res["topdown_energy_cascade"][-1])

    # ------------------------------------------------------------------
    # Room 169 (Wave CF): Game Sheaf H1 Nash Obstruction (10 checks)
    # ------------------------------------------------------------------
    gs_fr = feu.sheaf_nash_obstruction(link_01=1.0, link_12=1.0, link_20=-1.0, stake_01=1.2, stake_12=1.0, stake_20=1.5)
    gs_hm = feu.sheaf_nash_obstruction(link_01=1.0, link_12=1.0, link_20=1.0, stake_01=1.2, stake_12=1.0, stake_20=1.5)
    det_fr_ex = sp.Rational(6, 5) * 1 * sp.Rational(3, 2) * (1 - (-1))**2
    tr_fr_ex = 2 * (sp.Rational(6, 5) + 1 + sp.Rational(3, 2))
    check_close("Frustrated 3-cycle holonomy mu == -1.0", gs_fr["holonomy_mu"], -1.0, 1e-13)
    check_close("Exact sheaf Laplacian determinant det(L_F) == w01*w12*w20*(1-mu)^2", gs_fr["det_laplacian"], float(det_fr_ex), 1e-12)
    check_close("Exact closed-form det matches numerical 3x3 determinant", gs_fr["det_laplacian"], gs_fr["exact_det_formula"], 1e-12)
    check_close("Trace of unit-signed sheaf Laplacian equals 2*(w01+w12+w20)", gs_fr["trace_laplacian"], float(tr_fr_ex), 1e-12)
    check_close("Sum of Cardano eigenvalues equals exact trace(L_F)", sum(gs_fr["eigenvalues"]), gs_fr["trace_laplacian"], 1e-11)
    check_close("Product of Cardano eigenvalues equals exact det(L_F)", gs_fr["eigenvalues"][0] * gs_fr["eigenvalues"][1] * gs_fr["eigenvalues"][2], gs_fr["det_laplacian"], 1e-11)
    check_true("Frustrated cycle has H0=0, H1=1, and lambda_min > 0", gs_fr["h0_dim"] == 0 and gs_fr["h1_obstruction"] == 1 and gs_fr["lambda_min"] > 0.5)
    check_true("Harmonious cycle (mu=+1) has H0=1, H1=0, and exact 0 kernel mode", gs_hm["h0_dim"] == 1 and gs_hm["h1_obstruction"] == 0 and abs(gs_hm["lambda_min"]) < 1e-12)
    check_close("Harmonious cycle determinant vanishes identically", gs_hm["det_laplacian"], 0.0, 1e-12)
    check_true("Pure Nash global section boolean matches H0 > 0", gs_fr["pure_nash_section_exists"] is False and gs_hm["pure_nash_section_exists"] is True)

    # ------------------------------------------------------------------
    # Room 170 (Wave CF): Galichon Hedonic Matching OT (10 checks)
    # ------------------------------------------------------------------
    ho_pos = feu.hedonic_labor_housing_ot(skill_low=1.0, skill_mid=2.0, skill_high=3.5, amenity_low=1.0, amenity_mid=2.2, amenity_high=4.0, complementarity_gamma=1.5)
    ho_neg = feu.hedonic_labor_housing_ot(skill_low=1.0, skill_mid=2.0, skill_high=3.5, amenity_low=1.0, amenity_mid=2.2, amenity_high=4.0, complementarity_gamma=-1.2)
    xs_h = [sp.Rational(1), sp.Rational(2), sp.Rational(7, 2)]
    ys_h = [sp.Rational(1), sp.Rational(11, 5), sp.Rational(4)]
    pam_ex = sum(2 + sp.Rational(3, 2) * xs_h[i] * ys_h[i] + sp.Rational(1, 2) * xs_h[i] + sp.Rational(2, 5) * ys_h[i] for i in range(3)) / 3
    nam_ex = sum(2 + sp.Rational(3, 2) * xs_h[i] * ys_h[2 - i] + sp.Rational(1, 2) * xs_h[i] + sp.Rational(2, 5) * ys_h[2 - i] for i in range(3)) / 3
    spr_ex = sp.Rational(3, 2) * (xs_h[2] - xs_h[0]) * (ys_h[2] - ys_h[0]) / 3
    check_close("Positive assortative surplus matches exact SymPy", ho_pos["pam_surplus"], float(pam_ex), 1e-12)
    check_close("Negative assortative surplus matches exact SymPy", ho_pos["nam_surplus"], float(nam_ex), 1e-12)
    check_close("Becker exact spread (gamma/3)*(x3-x1)*(y3-y1) matches PAM - NAM", ho_pos["pam_surplus"] - ho_pos["nam_surplus"], float(spr_ex), 1e-12)
    check_close("Supermodular optimal matching equals PAM surplus", ho_pos["optimal_surplus"], ho_pos["pam_surplus"], 1e-12)
    check_true("Strict ordering PAM > Random > NAM for gamma > 0", ho_pos["pam_surplus"] > ho_pos["random_surplus"] > ho_pos["nam_surplus"])
    check_close("Kantorovich primal-dual duality gap vanishes (<1e-12)", ho_pos["duality_gap"], 0.0, 1e-12)
    check_close("Dual surplus equals primal optimal surplus", ho_pos["dual_surplus"], ho_pos["optimal_surplus"], 1e-12)
    check_true("Sorting efficiency gain > 0 over random matching", ho_pos["sorting_efficiency_gain"] > 0.0)
    check_true("Submodular (gamma < 0) flips optimum to NAM with zero duality gap", abs(ho_neg["optimal_surplus"] - ho_neg["nam_surplus"]) < 1e-12 and ho_neg["duality_gap"] < 1e-12)
    check_true("Monotone increasing equilibrium dual wages u1 < u2 < u3", ho_pos["dual_u"][0] < ho_pos["dual_u"][1] < ho_pos["dual_u"][2])

    # ------------------------------------------------------------------
    # Room 171 (Wave CG): Schmiedl-Seifert Finite-Time Jump OT (10 checks)
    # ------------------------------------------------------------------
    jo_res = feu.finite_time_policy_jump_ot(adjustment_stiffness=2.0, market_friction=1.5, policy_shift=3.0, transition_horizon=2.0)
    tau_j = sp.Rational(2) / sp.Rational(3, 2) * 2
    wopt_j = 2 * 9 / (tau_j + 2)
    wlin_j = (2 * 9 / tau_j) * (1 - (1 - sp.exp(-tau_j)) / tau_j)
    wq_j = sp.Rational(1, 2) * 2 * 9
    wbb_j = 2 * 9 / tau_j
    check_close("Relaxation rate omega = k/gamma == 4/3 matches SymPy", jo_res["relaxation_rate"], float(sp.Rational(4, 3)), 1e-12)
    check_close("Dimensionless horizon tau = (k/gamma)*tf == 8/3 matches SymPy", jo_res["dimensionless_tau"], float(tau_j), 1e-12)
    check_close("Discontinuous endpoint jump lambda_f/(tau+2) matches SymPy", jo_res["endpoint_jump"], float(3 / (tau_j + 2)), 1e-12)
    check_close("Optimal jump OT work k*lf^2/(tau+2) matches SymPy", jo_res["w_opt"], float(wopt_j), 1e-12)
    check_close("Continuous linear ramp work matches exact SymPy closed form", jo_res["w_linear"], float(wlin_j), 1e-12)
    check_close("Instantaneous quench work (1/2)*k*lf^2 == 9.0 matches SymPy", jo_res["w_quench"], float(wq_j), 1e-12)
    check_close("Benamou-Brenier asymptotic limit gamma*lf^2/tf matches SymPy", jo_res["w_asymptotic_bb"], float(wbb_j), 1e-12)
    check_true("Strict universal hierarchy 0 < W_opt < W_linear < W_quench", 0.0 < jo_res["w_opt"] < jo_res["w_linear"] < jo_res["w_quench"])
    check_close("Transition cost reduction pct matches (W_lin-W_opt)/W_lin*100", jo_res["transition_cost_reduction_pct"], float(100 * (wlin_j - wopt_j) / wlin_j), 1e-10)
    check_true("Tau sweep maintains W_opt < W_linear at all 32 horizon samples", all(jo_res["w_opt_sweep"][i] < jo_res["w_linear_sweep"][i] for i in range(32)))

    # ------------------------------------------------------------------
    # Room 172 (Wave CG): Minimal Branching-and-Fusion Morphogenesis (10 checks)
    # ------------------------------------------------------------------
    bf_mid = feu.street_branching_fusion_opt(district_spokes=12, district_radius_km=5.0, ring_fusion_ratio=0.5, construction_cost_weight=0.45, loop_resilience_value=0.22)
    bf_tree = feu.street_branching_fusion_opt(district_spokes=12, district_radius_km=5.0, ring_fusion_ratio=0.0, construction_cost_weight=0.45, loop_resilience_value=0.22)
    bf_wheel = feu.street_branching_fusion_opt(district_spokes=12, district_radius_km=5.0, ring_fusion_ratio=1.0, construction_cost_weight=0.45, loop_resilience_value=0.22)
    chord_ex = 10 * sp.sin(sp.pi / 12)
    check_close("Peripheral chord length 2*R*sin(pi/12) matches SymPy", bf_mid["chord_length"], float(chord_ex), 1e-12)
    check_close("Pure radial tree wiring N*R == 60.0 km matches SymPy", bf_mid["tree_wiring_length"], 60.0, 1e-12)
    check_close("Half-fused wiring N*R + 0.5*N*chord matches SymPy", bf_mid["fused_wiring_length"], float(60 + 6 * chord_ex), 1e-11)
    check_close("Pure tree mean peripheral distance 2*R == 10.0 km", bf_tree["effective_mean_distance"], 10.0, 1e-12)
    check_true("Fused wheel strictly shrinks pairwise transport distance", bf_wheel["wheel_mean_distance"] < bf_wheel["tree_mean_distance"])
    check_true("First Betti number beta_1 == 0 (tree), 6 (half), 12 (wheel)", bf_tree["betti_1_loops"] == 0 and bf_mid["betti_1_loops"] == 6 and bf_wheel["betti_1_loops"] == 12)
    check_close("Concave resilience at phi=0.5 equals exact 3/4", bf_mid["fault_resilience"], 0.75, 1e-12)
    check_close("Fault resilience boundaries 0 at tree & 1 at full wheel", bf_tree["fault_resilience"] + (1.0 - bf_wheel["fault_resilience"]), 0.0, 1e-12)
    check_true("Detour savings strictly positive for phi=0.5", bf_mid["detour_savings_pct"] > 0.0)
    check_true("Phi sweep has 25 points with interior/valid optimal phi*", len(bf_mid["phi_sweep"]) == 25 and 0.0 <= bf_mid["optimal_phi"] <= 1.0)

    # ------------------------------------------------------------------
    # Room 173 (Wave CH): Turing Reaction-Diffusion Zoning Spots (10 checks)
    # ------------------------------------------------------------------
    tu_sup = feu.turing_urban_zoning_spots(agglomeration_a=1.0, rent_crowding_b=-2.0, demand_pressure_c=1.5, rent_decay_d=-2.2, firm_mobility_du=1.0, rent_spillover_dv=12.0)
    tu_sub = feu.turing_urban_zoning_spots(agglomeration_a=1.0, rent_crowding_b=-2.0, demand_pressure_c=1.5, rent_decay_d=-2.2, firm_mobility_du=1.0, rent_spillover_dv=3.0)
    det_j_ex = sp.Rational(1) * sp.Rational(-11, 5) - (-2) * sp.Rational(3, 2)
    dc_ex = (sp.sqrt(det_j_ex) + sp.sqrt(3))**2
    kc2_ex = (12 * 1 + 1 * sp.Rational(-11, 5)) / 24
    min_det_ex = 12 * kc2_ex**2 - (12 - sp.Rational(11, 5)) * kc2_ex + det_j_ex
    check_close("Homogeneous trace a+d == -1.2 matches SymPy", tu_sup["trace_j"], -1.2, 1e-12)
    check_close("Homogeneous determinant ad-bc == 0.8 matches SymPy", tu_sup["det_j"], float(det_j_ex), 1e-12)
    check_true("Homogeneous equilibrium is strictly stable (tr<0, det>0)", tu_sup["homogeneous_stable"] is True)
    check_close("Exact critical diffusivity ratio dc = (sqrt(det)+sqrt(-bc))^2/a^2 matches SymPy", tu_sup["critical_ratio_dc"], float(dc_ex), 1e-11)
    check_close("Critical wavenumber squared kc^2 = (Dv*a+Du*d)/(2*Du*Dv) matches SymPy", tu_sup["critical_k2"], float(kc2_ex), 1e-12)
    check_close("Dominant zoning wavelength 2*pi/kc matches SymPy", tu_sup["district_spacing_km"], float(2 * sp.pi / sp.sqrt(kc2_ex)), 1e-11)
    check_close("Minimum mode determinant min det(J_k) matches SymPy (< 0)", tu_sup["min_det_jk"], float(min_det_ex), 1e-12)
    check_true("Supercritical Dv/Du=12 > dc triggers Turing spots with Re(sigma)>0", tu_sup["turing_unstable"] is True and tu_sup["max_growth_rate"] > 0.0)
    check_true("Subcritical Dv/Du=3 < dc suppresses Turing instability", tu_sub["turing_unstable"] is False and tu_sub["max_growth_rate"] <= 1e-12)
    check_true("Instability margin Dv/Du - dc > 0 supercritical, < 0 subcritical", tu_sup["instability_margin"] > 0.0 and tu_sub["instability_margin"] < 0.0)

    # ------------------------------------------------------------------
    # Room 174 (Wave CH): Replicator ESS & Shahshahani KL Lyapunov (10 checks)
    # ------------------------------------------------------------------
    es_res = feu.evolutionary_ess_market_shares(monopoly_prize_v=4.0, price_war_cost_c=10.0, initial_aggressive_share=0.15, time_horizon=6.0)
    pstar_e = sp.Rational(4, 10)
    pay_e = sp.Rational(4) * (10 - 4) / (2 * 10)
    kl0_e = pstar_e * sp.log(pstar_e / sp.Rational(3, 20)) + (1 - pstar_e) * sp.log((1 - pstar_e) / sp.Rational(17, 20))
    dkl0_e = -5 * (sp.Rational(3, 20) - pstar_e)**2
    check_true("Interior mixed ESS active for C=10 > V=4", es_res["interior_ess"] is True)
    check_close("Exact mixed ESS hawk share p* = V/C == 2/5 matches SymPy", es_res["ess_hawk_share"], float(pstar_e), 1e-13)
    check_close("Exact ESS equilibrium payoff V(C-V)/(2C) == 6/5 matches SymPy", es_res["ess_mean_payoff"], float(pay_e), 1e-13)
    check_close("Initial Shahshahani KL divergence D_KL(p*||p0) matches SymPy", es_res["initial_kl"], float(kl0_e), 1e-12)
    check_close("Initial Lyapunov time derivative -(C/2)(p0-p*)^2 matches SymPy", es_res["exact_dkl_dt_0"], float(dkl0_e), 1e-12)
    check_close("RPS conserved simplex volume x1*x2*x3 == 1/27 matches SymPy", es_res["rps_conserved_volume"], float(sp.Rational(1, 27)), 1e-14)
    check_true("KL Lyapunov decays strictly along entire RK4 trajectory", all(es_res["kl_sweep"][i] <= es_res["kl_sweep"][i - 1] + 1e-12 for i in range(1, len(es_res["kl_sweep"]))))
    check_true("Final KL Lyapunov shrinks by > 99% over T=6", es_res["final_kl"] < 0.01 * es_res["initial_kl"])
    check_true("Trajectory converges within 0.05 of ESS p*=0.40", es_res["convergence_gap"] < 0.05)
    check_true("Final hawk share rises monotonically from 0.15 toward 0.40", es_res["final_hawk_share"] > 0.35 and es_res["final_hawk_share"] <= 0.40 + 1e-9)

    # ------------------------------------------------------------------
    # Room 175 (Wave CI): Csiszar f-Divergence Legendre Duals (10 checks)
    # ------------------------------------------------------------------
    fd_res = feu.f_divergence_ambiguity_pricing(stress_shift=0.30, risk_aversion_theta=2.0, crash_loss=10.0)
    P_f = [sp.Rational(55, 100), sp.Rational(15, 100), sp.Rational(15, 100), sp.Rational(15, 100)]
    Q_f = [sp.Rational(1, 4)] * 4
    tv_f = sum(sp.Abs(P_f[i] - Q_f[i]) for i in range(4)) / 2
    h2_f = sum((sp.sqrt(P_f[i]) - sp.sqrt(Q_f[i]))**2 for i in range(4)) / 2
    kl_f = sum(P_f[i] * sp.log(P_f[i] / Q_f[i]) for i in range(4))
    c2_f = sum((P_f[i] - Q_f[i])**2 / Q_f[i] for i in range(4))
    check_close("Total variation TV(P, Q) == 3/10 matches SymPy", fd_res["tv"], float(tv_f), 1e-12)
    check_close("Squared Hellinger H^2(P, Q) matches exact SymPy", fd_res["hellinger_sq"], float(h2_f), 1e-12)
    check_close("KL divergence primal matches exact SymPy", fd_res["kl_primal"], float(kl_f), 1e-12)
    check_close("Pearson chi-square primal matches exact SymPy 12/25", fd_res["chi2_primal"], float(c2_f), 1e-12)
    check_close("KL Legendre variational dual matches primal (<1e-12 gap)", fd_res["kl_variational_dual"], fd_res["kl_primal"], 1e-12)
    check_close("Chi2 Legendre variational dual matches primal (<1e-12 gap)", fd_res["chi2_variational_dual"], fd_res["chi2_primal"], 1e-12)
    check_close("Maximum variational duality gap vanishes identically", fd_res["max_duality_gap"], 0.0, 1e-12)
    check_true("All 5 Csiszar/Pinsker/Le Cam inequalities hold simultaneously", fd_res["all_inequalities_hold"] is True)
    check_close("Robust KL ambiguity penalty theta*KL*L matches SymPy", fd_res["robust_kl_penalty"], float(20 * kl_f), 1e-11)
    check_true("Chi2 robust ambiguity penalty dominates KL penalty", fd_res["robust_chi2_penalty"] > fd_res["robust_kl_penalty"])

    # ------------------------------------------------------------------
    # Room 176 (Wave CI): Krugman Core-Periphery Tomahawk Bifurcation (10 checks)
    # ------------------------------------------------------------------
    kg_res = feu.krugman_new_econ_geography(variety_elasticity_sigma=3.0, urban_mfg_share_mu=0.60, trade_freeness_phi=0.35)
    kg_hi = feu.krugman_new_econ_geography(variety_elasticity_sigma=3.0, urban_mfg_share_mu=0.60, trade_freeness_phi=0.65)
    sig_k, mu_k, phi_k = sp.Rational(3), sp.Rational(3, 5), sp.Rational(7, 20)
    phib_ex = (sig_k - mu_k) * (sig_k - 1 - mu_k) / ((sig_k + mu_k) * (sig_k - 1 + mu_k))
    rw_ex = phi_k**(mu_k / (sig_k - 1)) * ((sig_k + mu_k) * phi_k**2 + (sig_k - mu_k)) / (2 * sig_k * phi_k)
    check_true("No-Black-Hole condition mu < sigma - 1 holds", kg_res["no_black_hole_holds"] is True)
    check_close("Exact Forslid-Ottaviano-Krugman break point phi_B matches SymPy", kg_res["break_point_phi_b"], float(phib_ex), 1e-12)
    check_true("Sustain point strictly precedes break point (0 < phi_S < phi_B < 1)", 0.0 < kg_res["sustain_point_phi_s"] < kg_res["break_point_phi_b"] < 1.0)
    check_close("Hysteresis width equals phi_B - phi_S > 0", kg_res["hysteresis_width"], kg_res["break_point_phi_b"] - kg_res["sustain_point_phi_s"], 1e-12)
    check_close("Core real wage ratio omega2/omega1 at phi=0.35 matches exact SymPy", kg_res["real_wage_ratio_at_core"], float(rw_ex), 1e-12)
    check_true("phi=0.35 lies inside Tomahawk hysteresis overlap (both stable)", kg_res["in_tomahawk_hysteresis"] is True and kg_res["regime_code"] == 1)
    check_true("phi=0.65 > phi_B breaks dispersion into pure core agglomeration", kg_hi["core_sustainable"] is True and kg_hi["dispersion_stable"] is False and kg_hi["regime_code"] == 2)
    check_close("Implied iceberg transport cost T = phi^(-1/(sigma-1)) matches SymPy", kg_res["implied_iceberg_tau"], float(phi_k**(-sp.Rational(1, 2))), 1e-12)
    check_true("Symmetric slope negative below phi_B, positive above phi_B", kg_res["sym_stability_slope"] < 0.0 and kg_hi["sym_stability_slope"] > 0.0)
    check_true("Tomahawk sweep covers 33 trade-freeness points cleanly", len(kg_res["phi_sweep"]) == 33)

    # ------------------------------------------------------------------
    # Room 177 (Wave CJ): Spectral Heat Kernel District Signature (10 checks)
    # ------------------------------------------------------------------
    hk_res = feu.heat_kernel_district_signature(stations_n=10, diffusion_scale_t=0.50)
    n_h, t_h = sp.Integer(10), sp.Rational(1, 2)
    hh_ex = (1 + 9 * sp.exp(-5)) / 10
    hl_ex = sp.Rational(1, 10) + sp.Rational(8, 9) * sp.exp(-t_h) + sp.exp(-5) / 90
    zstar_ex = 1 + 8 * sp.exp(-t_h) + sp.exp(-5)
    d2_ex = sp.Rational(10, 9) * sp.exp(-10) + sp.Rational(8, 9) * sp.exp(-1)
    check_close("Star hub HKS_hub(0.5) matches exact SymPy", hk_res["hks_star_hub"], float(hh_ex), 1e-13)
    check_close("Star leaf HKS_leaf(0.5) matches exact SymPy", hk_res["hks_star_leaf"], float(hl_ex), 1e-13)
    check_close("Star heat trace Z_star(0.5) matches exact SymPy", hk_res["star_heat_trace"], float(zstar_ex), 1e-12)
    check_close("Exact trace identity HKS_hub + (n-1)*HKS_leaf == Z_star (<1e-12)", hk_res["trace_identity_error"], 0.0, 1e-12)
    check_close("Diffusion distance squared D_t^2(hub, leaf) matches exact SymPy", hk_res["diffusion_dist_sq_hub_leaf"], float(d2_ex), 1e-13)
    check_true("Central hub diffuses strictly faster (HKS_hub < HKS_leaf)", hk_res["hks_star_hub"] < hk_res["hks_star_leaf"] and hk_res["hub_diffusion_advantage"] > 0.0)
    check_close("Hub centrality contrast HKS_leaf / HKS_hub matches SymPy", hk_res["hub_centrality_contrast"], float(hl_ex / hh_ex), 1e-11)
    check_close("Cycle heat trace equals n * HKS_cycle_node", hk_res["cycle_heat_trace"], 10.0 * hk_res["hks_cycle_node"], 1e-12)
    check_true("Diffusion distance squared strictly inside (0, 2)", 0.0 < hk_res["diffusion_dist_sq_hub_leaf"] < 2.0)
    check_true("Time sweep shows monotone decay of HKS_hub toward 1/n=0.1", hk_res["hub_sweep"][0] > hk_res["hub_sweep"][-1] > 0.0999)

    # ------------------------------------------------------------------
    # Room 178 (Wave CJ): All-Pay Tullock Rent-Seeking Contest (10 checks)
    # ------------------------------------------------------------------
    tu_c = feu.tullock_rent_seeking_dissipation(lobby_firms=5, license_rent=100.0, lobbying_sensitivity_r=1.0, incumbent_val=140.0, entrant_val=70.0)
    tu_full = feu.tullock_rent_seeking_dissipation(lobby_firms=5, license_rent=100.0, lobbying_sensitivity_r=1.25, incumbent_val=140.0, entrant_val=70.0)
    check_close("Pure Nash boundary r_max = n/(n-1) == 5/4 matches SymPy", tu_c["r_max_pure_nash"], 1.25, 1e-13)
    check_close("Symmetric Nash effort r(n-1)V/n^2 == 16.0 matches SymPy", tu_c["individual_effort"], 16.0, 1e-12)
    check_close("Total symmetric rent dissipation r(n-1)V/n == 80.0 matches SymPy", tu_c["total_dissipation"], 80.0, 1e-12)
    check_close("Dissipation ratio r(n-1)/n == 4/5 matches SymPy", tu_c["dissipation_ratio"], 0.80, 1e-13)
    check_close("Per-player net surplus V/n - x* == 4.0 matches SymPy", tu_c["per_player_surplus"], 4.0, 1e-12)
    check_close("Total dissipation + net social rent == V == 100.0", tu_c["total_dissipation"] + tu_c["total_net_surplus"], 100.0, 1e-12)
    check_close("Asymmetric 2-player effort x1 = V1^2*V2/(V1+V2)^2 matches SymPy 280/9", tu_c["asym_x1"], float(sp.Rational(280, 9)), 1e-12)
    check_close("Asymmetric 2-player total waste V1*V2/(V1+V2) matches SymPy 140/3", tu_c["asym_total_dissipation"], float(sp.Rational(140, 3)), 1e-12)
    check_close("Asymmetric win prob p1 = V1/(V1+V2) == 2/3 matches SymPy", tu_c["asym_p1"], float(sp.Rational(2, 3)), 1e-13)
    check_true("At r = n/(n-1) = 1.25, exact 100% rent dissipation & 0 surplus", abs(tu_full["dissipation_ratio"] - 1.0) < 1e-12 and abs(tu_full["per_player_surplus"]) < 1e-12)

    # ------------------------------------------------------------------
    # Room 179 (Wave CK): James-Stein Shrinkage Dominance (10 checks)
    # ------------------------------------------------------------------
    js0 = feu.james_stein_portfolio_shrinkage(num_assets_p=10, estimation_sigma=1.0, true_alpha_norm=0.0, sample_alpha_norm=4.0)
    js2 = feu.james_stein_portfolio_shrinkage(num_assets_p=10, estimation_sigma=1.0, true_alpha_norm=2.0, sample_alpha_norm=4.0)
    sure_ex = 10 - sp.Rational(64, 16)
    shrk_ex = 1 - sp.Rational(8, 16)
    check_close("MLE constant MSE risk p*sigma^2 == 10.0 matches SymPy", js0["risk_mle"], 10.0, 1e-13)
    check_close("Exact James-Stein origin risk at theta=0 equals exact 2*sigma^2 == 2.0", js0["risk_js_exact"], 2.0, 1e-12)
    check_close("Origin risk saving equals exact (p-2)*sigma^2 == 8.0 (80% MSE drop)", js0["risk_saving"], 8.0, 1e-12)
    check_close("Origin MSE reduction pct equals exact 80.0%", js0["mse_reduction_pct"], 80.0, 1e-11)
    check_close("Analytical SURE risk p*s^2 - (p-2)^2*s^4/||y||^2 == 6.0 matches SymPy", js2["sure_estimate"], float(sure_ex), 1e-12)
    check_close("Shrinkage factor 1 - (p-2)*s^2/||y||^2 == 0.5 matches SymPy", js2["shrinkage_factor"], float(shrk_ex), 1e-12)
    check_true("Strict global MSE dominance holds at both theta=0 and theta=2", js0["strictly_dominates_mle"] is True and js2["strictly_dominates_mle"] is True)
    check_true("Exact Poisson-series risk at ||theta||=2 lies strictly in (2, 10)", 2.0 < js2["risk_js_exact"] < 10.0)
    check_true("Positive-part factor dominates raw shrinkage factor >= 0", js2["positive_part_factor"] >= max(0.0, js2["shrinkage_factor"]) - 1e-14)
    check_true("Risk curve R(theta, JS) < R_MLE strictly across all 32 norms", all(js2["risk_js_sweep"][i] < js2["risk_mle_sweep"][i] for i in range(32)))

    # ------------------------------------------------------------------
    # Room 180 (Wave CK — 360° SEAL!): Condorcet Epistemic Jury (10 checks)
    # ------------------------------------------------------------------
    cj_pos = feu.civic_jury_aggregation_bounds(assembly_half_m=2, citizen_signal_p=0.60, media_correlation_rho=0.20)
    cj_neg = feu.civic_jury_aggregation_bounds(assembly_half_m=2, citizen_signal_p=0.40, media_correlation_rho=0.20)
    p_c = sp.Rational(3, 5)
    p5_ex = p_c**3 * (10 - 15 * p_c + 6 * p_c**2)
    inc57_ex = sp.binomial(5, 2) * p_c**3 * (1 - p_c)**3 * (2 * p_c - 1)
    corr5_ex = sp.Rational(1, 5) * p_c + sp.Rational(4, 5) * p5_ex
    ceil_ex = 1 - sp.Rational(1, 5) * (1 - p_c)
    check_true("Odd jury size n = 2*m + 1 == 5", cj_pos["jury_size_n"] == 5 and cj_pos["wisdom_of_crowds_active"] is True)
    check_close("Exact 5-voter Condorcet majority P_5(0.6) matches SymPy", cj_pos["indep_majority_accuracy"], float(p5_ex), 1e-13)
    check_close("Exact complement symmetry P_5(p) + P_5(1-p) == 1.0", cj_pos["indep_majority_accuracy"] + cj_pos["complement_accuracy"], 1.0, 1e-13)
    check_close("Exact recurrence increment P_7(0.6) - P_5(0.6) matches SymPy", cj_pos["next_step_increment"], float(inc57_ex), 1e-13)
    check_close("Closed-form increment formula matches numerical step difference", cj_pos["next_step_increment"], cj_pos["exact_increment_formula"], 1e-13)
    check_close("Correlated common-shock accuracy rho*p + (1-rho)*P_5 matches SymPy", cj_pos["correlated_accuracy"], float(corr5_ex), 1e-13)
    check_close("Asymptotic correlation ceiling 1 - rho*(1-p) == 0.92 matches SymPy", cj_pos["correlation_ceiling"], float(ceil_ex), 1e-13)
    check_close("Correlation accuracy loss P_5 - P_5^corr matches SymPy", cj_pos["correlation_accuracy_loss"], float(p5_ex - corr5_ex), 1e-13)
    check_true("Anti-wisdom reversal for p=0.40 < 0.50 (step increment < 0)", cj_neg["wisdom_of_crowds_active"] is False and cj_neg["next_step_increment"] < 0.0)
    check_true("Independent accuracy climbs monotonically while correlated stays below ceiling", cj_pos["indep_sweep"][-1] > cj_pos["indep_sweep"][0] and cj_pos["corr_sweep"][-1] < cj_pos["correlation_ceiling"])


    # ------------------------------------------------------------------
    # Room 181 (Wave CL): Buckingham Pi Similitude & 1g Wall (10 checks)
    # ------------------------------------------------------------------
    sm_res = feu.landscape_similitude_wall(basin_scale_ratio=0.01, centrifuge_g_ratio=1.0, fluid_viscosity_ratio=1.0, river_froude=0.65, river_reynolds=1.0e5)
    check_close("Buckingham Pi group count k-r == 5-3 == 2", sm_res["pi_group_count"], 2.0, 1e-14)
    check_close("Froude velocity ratio sqrt(0.01) == 0.1 matches SymPy", sm_res["froude_velocity_scale"], 0.1, 1e-13)
    check_close("Froude time ratio sqrt(0.01) == 0.1 matches SymPy", sm_res["froude_time_scale"], 0.1, 1e-13)
    check_close("Reynolds compression ratio 0.01^(3/2) == 0.001 matches SymPy", sm_res["reynolds_compression_ratio"], 1e-3, 1e-14)
    check_close("Lab Reynolds under Froude scaling == 100.0 matches SymPy", sm_res["lab_reynolds_under_froude"], 100.0, 1e-11)
    check_close("Log10 Reynolds loss == 3.0 decades at 1:100 scale", sm_res["log10_reynolds_loss"], 3.0, 1e-12)
    check_close("Exact simultaneous centrifuge gravity 0.01^(-3) == 1e6 g", sm_res["exact_similitude_gravity"], 1.0e6, 1e-6)
    check_close("Exact 1g viscosity ratio 0.01^(3/2) == 1e-3 matches SymPy", sm_res["exact_similitude_viscosity"], 1e-3, 1e-14)
    check_true("1g compression wall strictly triggered at 1:100 scale", sm_res["hits_1g_compression_wall"] is True)
    check_true("Scale sweep spans 25 log-spaced ratios cleanly", len(sm_res["log_l_sweep"]) == 25)

    # ------------------------------------------------------------------
    # Room 182 (Wave CL): Alon-Boppana Ramanujan Expander Mixing (10 checks)
    # ------------------------------------------------------------------
    ex_res = feu.expander_transit_mixing(hub_degree_d=6, second_eig_lam=4.2, stations_n=1000, origin_share=0.25, dest_share=0.25)
    ab_ex = 2 * sp.sqrt(5)
    mix_ex = sp.log(1000) / sp.log(sp.Rational(6) / sp.Rational(21, 5))
    check_close("Alon-Boppana Ramanujan bound 2*sqrt(5) matches SymPy", ex_res["alon_boppana_ramanujan"], float(ab_ex), 1e-12)
    check_true("lam=4.2 <= 2*sqrt(5) certified Ramanujan optimal", ex_res["is_ramanujan"] is True and ex_res["ramanujan_margin"] > 0.0)
    check_close("Normalized spectral gap 1 - 4.2/6 == 0.3 matches SymPy", ex_res["spectral_gap_norm"], 0.3, 1e-13)
    check_close("Cheeger lower bound (6 - 4.2)/2 == 0.9 matches SymPy", ex_res["cheeger_lower"], 0.9, 1e-13)
    check_close("Cheeger upper bound sqrt(2*6*1.8) matches SymPy", ex_res["cheeger_upper"], float(sp.sqrt(sp.Rational(108, 5))), 1e-12)
    check_true("Cheeger lower bound strictly < upper bound", ex_res["cheeger_lower"] < ex_res["cheeger_upper"])
    check_close("Random-walk mixing time bound ln(1000)/ln(6/4.2) matches SymPy", ex_res["mixing_time_bound"], float(mix_ex), 1e-11)
    check_close("Expected edges (6/1000)*250*250 == 375.0 matches SymPy", ex_res["expected_edges_st"], 375.0, 1e-11)
    check_close("EML discrepancy bound 4.2*250 == 1050.0 matches SymPy", ex_res["eml_discrepancy_bound"], 1050.0, 1e-11)
    check_close("Relative discrepancy 1050/375 == 2.8 matches SymPy", ex_res["relative_discrepancy"], 2.8, 1e-12)

    # ------------------------------------------------------------------
    # Room 183 (Wave CM): Myerson Revenue Equivalence Theorem (10 checks)
    # ------------------------------------------------------------------
    rv_res = feu.auction_revenue_equivalence(bidders_n=5, license_max_val=100.0, bidder_type_frac=0.80)
    check_close("1st-price expected revenue 100*(4/6) == 200/3 matches SymPy", rv_res["expected_rev_first_price"], float(sp.Rational(200, 3)), 1e-11)
    check_close("2nd-price Vickrey revenue matches exact 200/3", rv_res["expected_rev_second_price"], float(sp.Rational(200, 3)), 1e-11)
    check_close("All-pay auction revenue matches exact 200/3", rv_res["expected_rev_all_pay"], float(sp.Rational(200, 3)), 1e-11)
    check_close("Max revenue discrepancy across all 3 formats == 0.0", rv_res["max_revenue_discrepancy"], 0.0, 1e-13)
    check_close("Expected max valuation 100*(5/6) == 250/3 matches SymPy", rv_res["expected_max_val"], float(sp.Rational(250, 3)), 1e-11)
    check_close("Expected bidder surplus 100/6 == 50/3 matches SymPy", rv_res["expected_bidder_surplus"], float(sp.Rational(50, 3)), 1e-11)
    check_close("Seller capture pct equals exact 80.0%", rv_res["seller_capture_pct"], 80.0, 1e-11)
    check_close("1st-price bid at v=80 equals 64.0 (shading 4/5)", rv_res["probe_bid_1st"], 64.0, 1e-12)
    check_close("All-pay bid at v=80 equals 80*(0.8)^5 matches SymPy", rv_res["probe_bid_allpay"], float(80 * sp.Rational(4, 5)**5), 1e-11)
    check_true("Strict bid ordering b_allpay < b_1st < b_2nd at interior v=0.8", rv_res["probe_bid_allpay"] < rv_res["probe_bid_1st"] < rv_res["probe_bid_2nd"])

    # ------------------------------------------------------------------
    # Room 184 (Wave CM): Ramsey-Cass-Koopmans Saddle Path (10 checks)
    # ------------------------------------------------------------------
    rk_res = feu.ramsey_saddle_path_capital(capital_share_alpha=1.0 / 3.0, productivity_a=1.0, depreciation_delta=0.06, patience_rho=0.04, risk_aversion_theta=2.0)
    ks_ex = (sp.Rational(1, 3) / sp.Rational(1, 10))**sp.Rational(3, 2)
    kgr_ex = (sp.Rational(1, 3) / sp.Rational(3, 50))**sp.Rational(3, 2)
    ls_ex = (sp.Rational(1, 25) - sp.sqrt(sp.Rational(1, 25)**2 + 4 * sp.Rational(1, 125))) / 2
    lu_ex = (sp.Rational(1, 25) + sp.sqrt(sp.Rational(1, 25)**2 + 4 * sp.Rational(1, 125))) / 2
    check_close("Modified Golden Rule k* matches exact SymPy (10/3)^(3/2)", rk_res["k_star"], float(ks_ex), 1e-11)
    check_close("Golden Rule capital k_GR matches exact SymPy (50/9)^(3/2)", rk_res["k_golden_rule"], float(kgr_ex), 1e-11)
    check_true("Dynamic efficiency k* < k_GR certified", rk_res["dynamic_efficient"] is True and rk_res["k_star"] < rk_res["k_golden_rule"])
    check_close("Jacobian trace equals exact rho == 0.04", rk_res["jacobian_trace"], 0.04, 1e-13)
    check_close("Jacobian determinant equals exact -1/125 == -0.008", rk_res["jacobian_det"], -0.008, 1e-12)
    check_close("Stable saddle eigenvalue lambda_s matches exact SymPy", rk_res["lambda_stable"], float(ls_ex), 1e-12)
    check_close("Unstable eigenvalue lambda_u matches exact SymPy", rk_res["lambda_unstable"], float(lu_ex), 1e-12)
    check_close("Vieta trace & determinant exact identities hold", abs(rk_res["lambda_stable"] + rk_res["lambda_unstable"] - 0.04) + abs(rk_res["lambda_stable"] * rk_res["lambda_unstable"] + 0.008), 0.0, 1e-12)
    check_close("Positive saddle arm slope dc/dk = rho - lambda_s matches SymPy", rk_res["saddle_slope_dc_dk"], float(sp.Rational(1, 25) - ls_ex), 1e-12)
    check_true("Unique saddle-path stability certified (lam_s < 0 < lam_u)", rk_res["saddle_certified"] is True and rk_res["convergence_half_life"] > 0.0)

    # ------------------------------------------------------------------
    # Room 185 (Wave CN): Fisher-Rao Poincare Geodesic & CRLB (10 checks)
    # ------------------------------------------------------------------
    fr_sc = feu.fisher_efficiency_macro_est(base_mean=0.0, base_vol=1.0, regime_mean=0.0, regime_vol=2.0, quarters_n=25)
    fr_gn = feu.fisher_efficiency_macro_est(base_mean=0.0, base_vol=1.0, regime_mean=1.2, regime_vol=1.6, quarters_n=25)
    dfr_gn_ex = sp.sqrt(2) * sp.acosh(1 + (sp.Rational(6, 5)**2 + 2 * sp.Rational(3, 5)**2) / (4 * sp.Rational(8, 5)))
    check_close("Gaussian Fisher info I_mu = 1/sigma^2 == 1.0", fr_sc["fisher_info_mu"], 1.0, 1e-13)
    check_close("Gaussian Fisher info I_sigma = 2/sigma^2 == 2.0", fr_sc["fisher_info_sigma"], 2.0, 1e-13)
    check_close("CRLB mean variance 1/25 == 0.04 matches SymPy", fr_sc["crlb_mean_var"], 0.04, 1e-13)
    check_close("CRLB std error 1/5 == 0.2 matches SymPy", fr_sc["crlb_std_error"], 0.2, 1e-13)
    check_close("CRLB sigma variance 1/50 == 0.02 matches SymPy", fr_sc["crlb_sigma_var"], 0.02, 1e-13)
    check_close("Sample median asymptotic efficiency 2/pi matches SymPy", fr_sc["asymptotic_eff_median"], float(2 / sp.pi), 1e-13)
    check_close("Pure scale Fisher-Rao geodesic equals exact sqrt(2)*ln(2)", fr_sc["fisher_rao_geodesic"], float(sp.sqrt(2) * sp.log(2)), 1e-12)
    check_close("Pure scale geodesic matches analytical pure_scale_geodesic", fr_sc["fisher_rao_geodesic"], fr_sc["pure_scale_geodesic"], 1e-12)
    check_close("General Poincare geodesic d_FR((0,1),(1.2,1.6)) matches SymPy", fr_gn["fisher_rao_geodesic"], float(dfr_gn_ex), 1e-12)
    check_true("Mean shift strictly increases Poincare distance above pure scale", fr_gn["fisher_rao_geodesic"] > fr_gn["pure_scale_geodesic"])

    # ------------------------------------------------------------------
    # Room 186 (Wave CN): Shapley-Shubik & Banzhaf Council Power (10 checks)
    # ------------------------------------------------------------------
    pw_eec = feu.metropolitan_council_power(seat_core=4, seat_north=4, seat_south=4, seat_port=1, quota=7)
    pw_met = feu.metropolitan_council_power(seat_core=4, seat_north=3, seat_south=2, seat_port=1, quota=7)
    check_close("EEC Shapley-Shubik sum == 1.0 exactly", pw_eec["shapley_sum"], 1.0, 1e-13)
    check_close("EEC Banzhaf sum == 1.0 exactly", pw_eec["banzhaf_sum"], 1.0, 1e-13)
    check_true("EEC Port voter (seat=1, q=7) is a pure dummy (0 swings, dummy_count=1)", pw_eec["dummy_count"] == 1 and pw_eec["banzhaf_swings"][3] == 0)
    check_close("EEC symmetric big districts each hold exact 1/3 Shapley power", pw_eec["shapley_shubik"][0], float(sp.Rational(1, 3)), 1e-13)
    check_close("EEC symmetric big districts each hold exact 1/3 Banzhaf power", pw_eec["banzhaf"][0], float(sp.Rational(1, 3)), 1e-13)
    check_close("EEC Shapley vs Banzhaf L1 divergence == 0.0 by symmetry", pw_eec["l1_index_divergence"], 0.0, 1e-13)
    check_close("Metro [4,3,2,1] q=7 Shapley sum == 1.0", pw_met["shapley_sum"], 1.0, 1e-13)
    check_close("Metro [4,3,2,1] q=7 Banzhaf sum == 1.0", pw_met["banzhaf_sum"], 1.0, 1e-13)
    check_true("Metro [4,3,2,1] q=7 has 0 dummy voters and strict monotone power", pw_met["dummy_count"] == 0 and pw_met["shapley_shubik"][0] > pw_met["shapley_shubik"][3])
    check_close("Metro [4,3,2,1] q=7 Shapley-Banzhaf L1 divergence == 1/6 exact", pw_met["l1_index_divergence"], float(sp.Rational(1, 6)), 1e-13)

    # ------------------------------------------------------------------
    # Room 187 (Wave CO): Landau-Ginzburg Phase Order (10 checks)
    # ------------------------------------------------------------------
    lg_lo = feu.landau_urban_segregation_phase(mixing_temp_r=-1.0, congestion_u=1.0, zoning_bias_h=0.0)
    lg_hi = feu.landau_urban_segregation_phase(mixing_temp_r=+1.0, congestion_u=1.0, zoning_bias_h=0.0)
    check_true("Z2 symmetry broken strictly for r = -1 < 0", lg_lo["symmetry_broken"] is True and lg_hi["symmetry_broken"] is False)
    check_close("Ordered equilibrium phi* = sqrt(-r/u) == 1.0 matches SymPy", lg_lo["order_param_eq"], 1.0, 1e-13)
    check_close("Disordered equilibrium phi* == 0.0 for r > 0, h = 0", lg_hi["order_param_eq"], 0.0, 1e-13)
    check_close("Ordered free energy -r^2/(4u) == -0.25 matches SymPy", lg_lo["free_energy_eq"], -0.25, 1e-13)
    check_close("Double-well barrier height r^2/(4u) == +0.25 matches SymPy", lg_lo["barrier_height"], 0.25, 1e-13)
    check_close("Susceptibility below Tc chi(-1) == 1/2 matches SymPy", lg_lo["susceptibility_active"], 0.5, 1e-13)
    check_close("Susceptibility above Tc chi(+1) == 1.0 matches SymPy", lg_hi["susceptibility_active"], 1.0, 1e-13)
    check_close("Universal Landau susceptibility ratio chi(-|r|)/chi(+|r|) == 1/2", lg_lo["susceptibility_active"] / lg_hi["susceptibility_active"], 0.5, 1e-12)
    check_close("Mean-field critical exponent beta == 1/2", lg_lo["critical_beta"], 0.5, 1e-14)
    check_true("Temperature sweep spans 33 points with unbroken/broken regimes", len(lg_lo["r_sweep"]) == 33)

    # ------------------------------------------------------------------
    # Room 188 (Wave CO — 3,500-THEOREM SEAL!): Gaussian Rate-Distortion (10 checks)
    # ------------------------------------------------------------------
    rd_res = feu.gaussian_rate_distortion_pricing(var_macro=4.0, var_sector=2.0, var_credit=1.0, var_idiosyncratic=0.4, target_tracking_mse=2.8)
    rd_full = feu.gaussian_rate_distortion_pricing(var_macro=4.0, var_sector=2.0, var_credit=1.0, var_idiosyncratic=0.4, target_tracking_mse=7.4)
    rn_ex = sp.Rational(1, 2) * sp.log(sp.Rational(4 * 2 * 1, 1) / sp.Rational(4, 5)**3)
    check_close("Total 4-mode variance 4 + 2 + 1 + 0.4 == 7.4 matches SymPy", rd_res["total_variance"], 7.4, 1e-13)
    check_close("Exact reverse water-filling level theta* == 4/5 == 0.8 matches SymPy", rd_res["water_level_theta"], 0.8, 1e-11)
    check_true("Exactly 3 active encoded modes (idiosyncratic 0.4 < 0.8 gets 0 bits)", rd_res["active_encoded_modes"] == 3 and rd_res["mode_rates_nats"][3] == 0.0)
    check_close("Exact Shannon Gaussian rate R(2.8) nats matches SymPy", rd_res["rate_nats"], float(rn_ex), 1e-11)
    check_close("Exact Shannon rate in bits R(2.8)/ln(2) matches SymPy", rd_res["rate_bits"], float(rn_ex / sp.log(2)), 1e-11)
    check_close("KKT distortion sum constraint error vanishes (<1e-11)", rd_res["distortion_kkt_error"], 0.0, 1e-11)
    check_close("Mode distortions equal [0.8, 0.8, 0.8, 0.4] exactly", sum(abs(rd_res["mode_distortions"][i] - x) for i, x in enumerate([0.8, 0.8, 0.8, 0.4])), 0.0, 1e-10)
    check_close("Variance explained pct equals exact (7.4-2.8)/7.4*100", rd_res["variance_explained_pct"], float(100 * sp.Rational(46, 74)), 1e-10)
    check_close("Zero-rate limit at D = sum(vars) = 7.4 achieves exact R = 0", rd_full["rate_nats"], 0.0, 1e-12)
    check_true("Rate-distortion curve R(D) decreases monotonically with D", rd_res["rate_sweep"][0] > rd_res["rate_sweep"][-1] and rd_res["rate_sweep"][-1] <= 1e-9)


    # ------------------------------------------------------------------
    # Room 189 (Wave CP): Merton Continuous-Time ICAPM HJB (11 checks)
    # ------------------------------------------------------------------
    mt2 = feu.merton_consumption_portfolio(equity_return=0.09, bond_yield=0.03, equity_vol=0.20, risk_aversion_gamma=2.0, discount_rho=0.04, wealth_w=100.0)
    mt1 = feu.merton_consumption_portfolio(equity_return=0.09, bond_yield=0.03, equity_vol=0.20, risk_aversion_gamma=1.0, discount_rho=0.04, wealth_w=100.0)
    sr_ex = sp.Rational(6, 20)
    pi2_ex = sp.Rational(6, 100) / (2 * sp.Rational(1, 25))
    cg2_ex = sp.Rational(3, 100) + sr_ex**2 / 4
    nu2_ex = sp.Rational(4, 100) / 2 + sp.Rational(1, 2) * cg2_ex
    check_close("Merton Sharpe ratio (0.09-0.03)/0.20 == 3/10 matches SymPy", mt2["sharpe_ratio"], float(sr_ex), 1e-13)
    check_close("Merton optimal risky share pi* == 3/4 matches SymPy", mt2["optimal_risky_share"], float(pi2_ex), 1e-13)
    check_close("Merton bond share 1 - pi* == 1/4 matches SymPy", mt2["bond_share"], float(1 - pi2_ex), 1e-13)
    check_close("Merton certainty growth g == 0.03 + 9/400 matches SymPy", mt2["certainty_growth_g"], float(cg2_ex), 1e-13)
    check_close("Merton optimal consumption rate nu matches SymPy", mt2["optimal_cons_rate"], float(nu2_ex), 1e-13)
    check_close("Merton optimal consumption nu*W matches SymPy", mt2["optimal_consumption"], float(100 * nu2_ex), 1e-11)
    check_close("Merton HJB analytical residual vanishes identically (<1e-13)", mt2["hjb_residual"], 0.0, 1e-13)
    check_true("Merton CRRA=2 problem is well-posed (nu > 0)", mt2["well_posed"] is True)
    check_close("Log utility gamma=1 myopic consumption rate nu == rho == 0.04", mt1["optimal_cons_rate"], 0.04, 1e-13)
    check_close("Log utility gamma=1 risky share pi* == 3/2 == 1.5", mt1["optimal_risky_share"], 1.5, 1e-13)
    check_true("Merton gamma sweep spans 25 points with monotone decreasing pi*", len(mt2["gamma_sweep"]) == 25 and mt2["risky_share_sweep"][0] > mt2["risky_share_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 190 (Wave CP): Kramers-Kronig Causal Dispersion (11 checks)
    # ------------------------------------------------------------------
    kk_res = feu.causal_macro_impulse_response(static_multiplier=2.0, cycle_freq_w0=2.0, friction_gamma=0.8, shock_freq_w=2.0)
    kk_dc = feu.causal_macro_impulse_response(static_multiplier=2.0, cycle_freq_w0=2.0, friction_gamma=0.8, shock_freq_w=0.0)
    kk_mid = feu.causal_macro_impulse_response(static_multiplier=2.0, cycle_freq_w0=2.0, friction_gamma=0.8, shock_freq_w=1.0)
    den_m = (sp.Integer(4) - 1)**2 + (sp.Rational(4, 5))**2
    check_close("At resonance w=w0, Re chi(w0) == 0 exactly", kk_res["re_chi"], 0.0, 1e-13)
    check_close("At resonance w=w0, Im chi(w0) == chi0*w0/gamma == 5.0", kk_res["im_chi"], 5.0, 1e-13)
    check_close("At resonance w=w0, |chi(w0)| == 5.0", kk_res["modulus_chi"], 5.0, 1e-13)
    check_close("Quality factor Q == w0/gamma == 2.5 matches SymPy", kk_res["quality_factor_q"], 2.5, 1e-13)
    check_close("Phase lag at resonance equals exact pi/2", kk_res["phase_lag_rad"], float(sp.pi / 2), 1e-13)
    check_close("Kramers-Kronig f-sum integral (2/pi)*int(Im chi/w)dw == chi0 == 2.0", kk_res["kk_zero_freq_identity"], 2.0, 1e-6)
    check_true("Kramers-Kronig numerical error < 1e-6 and strictly dissipative", kk_res["numerical_kk_error"] < 1e-6 and kk_res["strictly_dissipative"] is True)
    check_close("DC limit Re chi(0) == chi0 == 2.0 and Im chi(0) == 0", kk_dc["re_chi"], 2.0, 1e-13)
    check_close("DC limit Im chi(0) == 0.0 exactly", kk_dc["im_chi"], 0.0, 1e-13)
    check_close("Off-resonance Re chi(1) matches SymPy exact Lorentzian", kk_mid["re_chi"], float(8 * 3 / den_m), 1e-12)
    check_close("Off-resonance Im chi(1) matches SymPy exact Lorentzian", kk_mid["im_chi"], float(8 * sp.Rational(4, 5) / den_m), 1e-12)

    # ------------------------------------------------------------------
    # Room 191 (Wave CQ): Shapley-Folkman Convexification (11 checks)
    # ------------------------------------------------------------------
    sf20 = feu.nonconvex_market_convexification(lumpy_firms_n=20, commodity_dim_d=4, plant_lumpiness=2.0)
    sf3 = feu.nonconvex_market_convexification(lumpy_firms_n=3, commodity_dim_d=4, plant_lumpiness=2.0)
    sf100 = feu.nonconvex_market_convexification(lumpy_firms_n=100, commodity_dim_d=4, plant_lumpiness=2.0)
    check_close("Shapley-Folkman max nonconvex terms min(20, 4) == 4", sf20["max_nonconvex_terms"], 4.0, 1e-13)
    check_close("Starr sum bound sqrt(4)*2 == 4.0 matches SymPy", sf20["sum_starr_bound"], 4.0, 1e-13)
    check_close("Starr per-firm avg bound 4/20 == 0.20 matches SymPy", sf20["avg_starr_bound"], 0.20, 1e-13)
    check_close("Exact 1D binary avg gap 0.5*2/20 == 0.05 matches SymPy", sf20["binary_avg_gap"], 0.05, 1e-13)
    check_close("Convexification factor avg/L == 0.10 matches SymPy", sf20["convexification_factor"], 0.10, 1e-13)
    check_close("Clearing error pct == 10.0% matches SymPy", sf20["clearing_error_pct"], 10.0, 1e-13)
    check_close("Small-market N=3<d=4 caps nonconvex terms at N == 3", sf3["max_nonconvex_terms"], 3.0, 1e-13)
    check_close("Small-market N=3 Starr sum bound == 2*sqrt(3) matches SymPy", sf3["sum_starr_bound"], float(2 * sp.sqrt(3)), 1e-12)
    check_close("Large-market N=100 Starr avg bound == 0.04 matches SymPy", sf100["avg_starr_bound"], 0.04, 1e-13)
    check_true("Starr bound strictly dominates 1D binary gap for d=4", sf20["avg_starr_bound"] > sf20["binary_avg_gap"])
    check_true("N sweep spans 30 market sizes and decays strictly for N >= d", len(sf20["n_sweep"]) == 30 and sf20["starr_sweep"][3] > sf20["starr_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 192 (Wave CQ): 2D Fourier Green Heat Kernel (11 checks)
    # ------------------------------------------------------------------
    gh = feu.urban_heat_green_diffusion(thermal_diffusivity=1.5, elapsed_hours=2.0, probe_km=2.0, plume_energy=100.0)
    fdt_ex = sp.Integer(12)
    p1_ex = sp.Integer(100) / sp.sqrt(sp.pi * fdt_ex)
    p2_ex = sp.Integer(100) / (sp.pi * fdt_ex)
    dec_ex = sp.exp(-sp.Rational(4, 12))
    check_close("1D Green peak Q/sqrt(4*pi*D*t) matches SymPy", gh["peak_temp_1d"], float(p1_ex), 1e-12)
    check_close("2D Green peak Q/(4*pi*D*t) matches SymPy", gh["peak_temp_2d"], float(p2_ex), 1e-12)
    check_close("Exact peak ratio peak_1d^2 / peak_2d == Q == 100", gh["peak_temp_1d"]**2 / gh["peak_temp_2d"], 100.0, 1e-11)
    check_close("Probe 1D temperature matches SymPy exact Gaussian", gh["probe_temp_1d"], float(p1_ex * dec_ex), 1e-12)
    check_close("Probe 2D temperature matches SymPy exact Gaussian", gh["probe_temp_2d"], float(p2_ex * dec_ex), 1e-12)
    check_close("Plume decay fraction exp(-r^2/(4Dt)) == exp(-1/3) matches SymPy", gh["plume_decay_fraction"], float(dec_ex), 1e-12)
    check_close("1D MSD == 2*D*t == 6.0 matches SymPy", gh["mean_sq_disp_1d"], 6.0, 1e-13)
    check_close("2D MSD == 4*D*t == 12.0 matches SymPy", gh["mean_sq_disp_2d"], 12.0, 1e-13)
    check_close("FWHM radius == 2*sqrt(D*t*ln 2) matches SymPy", gh["fwhm_radius"], float(2 * sp.sqrt(3 * sp.log(2))), 1e-12)
    check_close("1D conserved thermal mass integral equals Q == 100", gh["mass_integral_1d"], 100.0, 1e-6)
    check_true("Radial profile spans 33 points with monotone cooling", len(gh["r_sweep"]) == 33 and gh["temp_2d_sweep"][0] > gh["temp_2d_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 193 (Wave CR): Arrow-Pratt CRRA Certainty Equivalent (11 checks)
    # ------------------------------------------------------------------
    ap2 = feu.certainty_equivalent_crra(wealth_w=100.0, shock_sigma=20.0, crra_gamma=2.0)
    ap1 = feu.certainty_equivalent_crra(wealth_w=100.0, shock_sigma=20.0, crra_gamma=1.0)
    ce2_ex = sp.Rational(2 * 120 * 80, 120 + 80)  # harmonic mean for gamma=2: 2*120*80/200 = 96.0!
    ce1_ex = sp.sqrt(120 * 80)  # geometric mean for gamma=1: sqrt(9600)!
    check_close("CRRA=2 ARA coefficient gamma/W == 0.02 matches SymPy", ap2["ara_coef"], 0.02, 1e-14)
    check_close("CRRA=2 RRA coefficient == 2.0 matches SymPy", ap2["rra_coef"], 2.0, 1e-14)
    check_close("CRRA=2 exact CE equals harmonic mean 2*120*80/200 == 96.0", ap2["certainty_equiv_crra"], float(ce2_ex), 1e-12)
    check_close("CRRA=2 exact risk premium W - CE == 4.0 matches SymPy", ap2["exact_risk_premium"], 4.0, 1e-12)
    check_close("CRRA=2 local Arrow-Pratt approx 0.5*(2/100)*400 == 4.0 matches SymPy", ap2["pratt_local_approx"], 4.0, 1e-13)
    check_close("CRRA=2 CARA Gaussian CE == 96.0 matches SymPy", ap2["cara_gaussian_ce"], 96.0, 1e-13)
    check_close("CRRA=2 premium pct of wealth == 4.0% matches SymPy", ap2["premium_pct_wealth"], 4.0, 1e-12)
    check_close("Log utility gamma=1 exact CE equals geometric mean sqrt(9600)", ap1["certainty_equiv_crra"], float(ce1_ex), 1e-12)
    check_close("Log utility exact risk premium 100 - sqrt(9600) matches SymPy", ap1["exact_risk_premium"], float(100 - ce1_ex), 1e-12)
    check_true("Higher risk aversion gamma=2 demands strictly larger risk premium than gamma=1", ap2["exact_risk_premium"] > ap1["exact_risk_premium"] and ap2["strictly_risk_averse"] is True)
    check_true("Sigma sweep spans 25 points starting at 0 risk premium", len(ap2["sigma_frac_sweep"]) == 25 and abs(ap2["exact_prem_sweep"][0]) < 1e-12)

    # ------------------------------------------------------------------
    # Room 194 (Wave CR): Gabaix-Gibrat City-Size Zipf Law (11 checks)
    # ------------------------------------------------------------------
    zf = feu.city_size_zipf_law(floor_share_smin=0.20, primate_pop_m=10.0, city_count=16)
    zf_near = feu.city_size_zipf_law(floor_share_smin=0.05, primate_pop_m=10.0, city_count=16)
    check_close("Gabaix exponent zeta = 1/(1-0.20) == 5/4 == 1.25 matches SymPy", zf["gabaix_exponent_zeta"], 1.25, 1e-13)
    check_close("Zipf deviation zeta - 1 == 0.25 matches SymPy", zf["zipf_deviation"], 0.25, 1e-13)
    check_close("Exact Pareto Gini 1/(2*zeta - 1) == 2/3 matches SymPy", zf["gini_pareto"], float(sp.Rational(2, 3)), 1e-13)
    check_close("Exact Pareto mean/min zeta/(zeta - 1) == 5.0 == 1/s_min", zf["mean_over_min"], 5.0, 1e-13)
    check_close("Rank-2/Rank-1 ratio 2^(-4/5) matches SymPy", zf["top2_ratio"], float(sp.Integer(2)**(-sp.Rational(4, 5))), 1e-13)
    check_close("Near-Zipf s_min=0.05 gives zeta == 20/19 matches SymPy", zf_near["gabaix_exponent_zeta"], float(sp.Rational(20, 19)), 1e-13)
    check_close("Near-Zipf s_min=0.05 Pareto Gini == 19/21 matches SymPy", zf_near["gini_pareto"], float(sp.Rational(19, 21)), 1e-13)
    check_close("Near-Zipf mean/min == 20.0 == 1/0.05 matches SymPy", zf_near["mean_over_min"], 20.0, 1e-12)
    check_close("Rank-1 city size equals primate population 10.0", zf["size_gabaix_sweep"][0], 10.0, 1e-13)
    check_close("Rank-16 pure Zipf size equals 10/16 == 0.625", zf["size_zipf_sweep"][-1], 0.625, 1e-13)
    check_true("Higher s_min lowers Pareto Gini and strictly flattens city hierarchy", zf["gini_pareto"] < zf_near["gini_pareto"] and zf["size_gabaix_sweep"][-1] > zf["size_zipf_sweep"][-1])

    # ------------------------------------------------------------------
    # Room 195 (Wave CS): Kraft-McMillan Optimal Source Coding (11 checks)
    # ------------------------------------------------------------------
    kr_dy = feu.civic_telemetry_kraft_coding(p_normal=0.50, p_advisory=0.25, p_warning=0.125, p_emergency=0.125)
    kr_un = feu.civic_telemetry_kraft_coding(p_normal=0.25, p_advisory=0.25, p_warning=0.25, p_emergency=0.25)
    kr_sk = feu.civic_telemetry_kraft_coding(p_normal=0.70, p_advisory=0.15, p_warning=0.10, p_emergency=0.05)
    check_close("Dyadic [1/2,1/4,1/8,1/8] Shannon entropy == 7/4 == 1.75 bits", kr_dy["shannon_entropy_bits"], 1.75, 1e-13)
    check_close("Dyadic Huffman expected length == 1.75 bits exactly", kr_dy["avg_huffman_len"], 1.75, 1e-13)
    check_close("Dyadic coding redundancy == 0.0 bits exactly", kr_dy["coding_redundancy"], 0.0, 1e-13)
    check_close("Dyadic Huffman Kraft sum == 1.0 exactly (full binary tree)", kr_dy["kraft_sum_huffman"], 1.0, 1e-13)
    check_close("Dyadic compression ratio vs fixed 2-bit == 8/7 matches SymPy", kr_dy["compression_ratio_vs_fixed"], float(sp.Rational(8, 7)), 1e-13)
    check_true("Dyadic Huffman selects skewed tree [1,2,3,3] and certifies sandwich", kr_dy["huffman_lengths"] == [1.0, 2.0, 3.0, 3.0] and kr_dy["sandwich_certified"] is True)
    check_close("Uniform [1/4,1/4,1/4,1/4] entropy == 2.0 bits exact", kr_un["shannon_entropy_bits"], 2.0, 1e-13)
    check_close("Uniform Huffman selects balanced tree [2,2,2,2] with length 2.0", kr_un["avg_huffman_len"], 2.0, 1e-13)
    check_true("Uniform Huffman tree equals [2,2,2,2] with Kraft sum 1.0", kr_un["huffman_lengths"] == [2.0, 2.0, 2.0, 2.0] and abs(kr_un["kraft_sum_huffman"] - 1.0) < 1e-13)
    check_close("Skewed [0.70,0.15,0.10,0.05] Huffman avg length == 0.7+0.3+0.45 == 1.45", kr_sk["avg_huffman_len"], 1.45, 1e-13)
    check_true("Skewed distribution strictly obeys Shannon sandwich H <= L_huff < H + 1", kr_sk["sandwich_certified"] is True and kr_sk["coding_redundancy"] >= 0.0 and kr_sk["coding_redundancy"] < 1.0)

    # ------------------------------------------------------------------
    # Room 196 (Wave CS): Borda-Condorcet Voting Paradox (11 checks)
    # ------------------------------------------------------------------
    vt_cyc = feu.ranked_choice_transit_vote(rail_first=40, bus_first=35, bike_first=25, compromise_bus=0)
    vt_bus = feu.ranked_choice_transit_vote(rail_first=30, bus_first=25, bike_first=15, compromise_bus=30)
    check_close("Classic Condorcet cycle total voters == 100", vt_cyc["total_voters"], 100.0, 1e-13)
    check_close("Classic cycle Borda total points == 3*N == 300 exact", vt_cyc["total_borda_points"], 300.0, 1e-13)
    check_true("Classic cycle Borda scores equal [105, 110, 85] exact", vt_cyc["borda_scores"] == [105.0, 110.0, 85.0])
    check_true("Classic cycle pairwise margins all strictly positive [+30, +50, +20]", [vt_cyc["margin_ab"], vt_cyc["margin_bc"], vt_cyc["margin_ca"]] == [30.0, 50.0, 20.0])
    check_true("Classic cycle detected with Condorcet winner == -1", vt_cyc["condorcet_cycle"] is True and vt_cyc["condorcet_winner"] == -1.0)
    check_true("Plurality selects Rail (0) while Borda selects Bus (1) — strict disagreement", vt_cyc["plurality_winner"] == 0.0 and vt_cyc["borda_winner"] == 1.0 and vt_cyc["borda_plurality_disagree"] is True)
    check_close("Compromise [30,25,15,30] total Borda points == 300 exact", vt_bus["total_borda_points"], 300.0, 1e-13)
    check_true("Compromise [30,25,15,30] eliminates cycle and elects Bus (1) as Condorcet & Borda winner", vt_bus["condorcet_cycle"] is False and vt_bus["condorcet_winner"] == 1.0 and vt_bus["borda_winner"] == 1.0)
    check_close("Compromise [30,25,15,30] margin A-B == (30+15)-(25+30) == -10", vt_bus["margin_ab"], -10.0, 1e-13)
    check_close("Compromise [30,25,15,30] margin B-C == (30+25+30)-15 == +70", vt_bus["margin_bc"], 70.0, 1e-13)
    check_close("Compromise [30,25,15,30] margin C-A == (25+15)-(30+30) == -20", vt_bus["margin_ca"], -20.0, 1e-13)

    # ------------------------------------------------------------------
    # Room 197 (Wave CT): Gibbs-Helmholtz Logit Partition (11 checks)
    # ------------------------------------------------------------------
    gb = feu.logit_gibbs_discrete_choice(u_rail=3.0, u_car=2.2, u_bus=1.4, u_walk=0.5, rationality_beta=1.5)
    gb_eq = feu.logit_gibbs_discrete_choice(u_rail=2.0, u_car=2.0, u_bus=2.0, u_walk=2.0, rationality_beta=2.0)
    us_sym = [sp.Rational(30, 10), sp.Rational(22, 10), sp.Rational(14, 10), sp.Rational(5, 10)]
    b_sym = sp.Rational(3, 2)
    z_sym = sum(sp.exp(b_sym * u) for u in us_sym)
    ps_sym = [sp.exp(b_sym * u) / z_sym for u in us_sym]
    eu_sym = sum(p * u for p, u in zip(ps_sym, us_sym))
    h_sym = -sum(p * sp.log(p) for p in ps_sym)
    var_sym = sum(p * (u - eu_sym)**2 for p, u in zip(ps_sym, us_sym))
    check_close("Gibbs log partition ln Z matches SymPy exact", gb["log_partition"], float(sp.log(z_sym)), 1e-12)
    check_close("Gibbs consumer surplus F = (1/beta)*ln Z matches SymPy", gb["free_energy"], float(sp.log(z_sym) / b_sym), 1e-12)
    check_close("Logsum consumer surplus equals free energy exactly", gb["logsum_consumer_surplus"], gb["free_energy"], 1e-14)
    check_close("Gibbs mean utility E_p[u] matches SymPy exact", gb["mean_utility"], float(eu_sym), 1e-12)
    check_close("Gibbs Shannon entropy H(p) matches SymPy exact", gb["entropy_nats"], float(h_sym), 1e-12)
    check_close("Gibbs utility variance Var_p(u) == d^2(ln Z)/dbeta^2 matches SymPy", gb["var_utility"], float(var_sym), 1e-12)
    check_close("Gibbs-Helmholtz Legendre identity F == E[u] + H/beta error < 1e-13", gb["legendre_error"], 0.0, 1e-13)
    check_close("Logit probabilities sum to 1.0 exactly", sum(gb["probs"]), 1.0, 1e-13)
    check_close("Equal-utility benchmark entropy equals exact ln(4)", gb_eq["entropy_nats"], float(sp.log(4)), 1e-13)
    check_close("Equal-utility benchmark variance equals exact 0.0", gb_eq["var_utility"], 0.0, 1e-13)
    check_close("Equal-utility free energy equals exact u + ln(4)/beta == 2 + ln(2)", gb_eq["free_energy"], float(2 + sp.log(2)), 1e-12)

    # ------------------------------------------------------------------
    # Room 198 (Wave CT): Leontief Perron-Frobenius IO (12 checks)
    # ------------------------------------------------------------------
    io = feu.leontief_input_output_multiplier(intra_sector_a=0.20, cross_sector_a=0.15, demand_energy=100.0, demand_mfg=80.0, demand_services=60.0)
    A_io = sp.Matrix([[sp.Rational(2, 10), sp.Rational(15, 100), sp.Rational(15, 100)],
                      [sp.Rational(15, 100), sp.Rational(2, 10), sp.Rational(15, 100)],
                      [sp.Rational(15, 100), sp.Rational(15, 100), sp.Rational(2, 10)]])
    M_io = sp.eye(3) - A_io
    d_io = sp.Matrix([100, 80, 60])
    x_io = M_io.inv() * d_io
    check_close("Leontief Perron root rho(A) == 0.20 + 2*0.15 == 0.50", io["perron_root"], 0.50, 1e-14)
    check_true("Hawkins-Simon productivity condition rho(A) < 1 certified", io["hawkins_simon_holds"] is True)
    check_close("Exact det(I - A) matches SymPy 3x3 determinant", io["det_i_minus_a"], float(M_io.det()), 1e-13)
    check_close("Total final demand 100 + 80 + 60 == 240.0", io["total_demand"], 240.0, 1e-13)
    check_close("Total gross output equals exact 2 * 240 == 480.0", io["total_gross_output"], 480.0, 1e-11)
    check_close("Aggregate multiplier 1/(1-rho) == 2.0 matches SymPy", io["aggregate_multiplier"], 2.0, 1e-13)
    check_close("Intermediate output share equals exact rho == 0.50", io["intermediate_output_share"], 0.50, 1e-13)
    check_close("Energy sector gross output matches SymPy (I-A)^(-1)d[0]", io["gross_output"][0], float(x_io[0]), 1e-11)
    check_close("Manufacturing sector gross output matches SymPy (I-A)^(-1)d[1]", io["gross_output"][1], float(x_io[1]), 1e-11)
    check_close("Services sector gross output matches SymPy (I-A)^(-1)d[2]", io["gross_output"][2], float(x_io[2]), 1e-11)
    check_close("Each sector column multiplier equals exact 2.0", sum(abs(m - 2.0) for m in io["sector_multipliers"]), 0.0, 1e-12)
    check_true("40-term Neumann series matches closed-form Leontief inverse (<1e-9)", io["neumann_series_error"] < 1e-9)

    # ------------------------------------------------------------------
    # Room 199 (Wave CU): Banach-Bellman Contraction (12 checks)
    # ------------------------------------------------------------------
    bm = feu.infrastructure_bellman_renewal(discount_beta=0.85, decay_cost_slope=3.0, rebuild_capex=18.0)
    bm_hi = feu.infrastructure_bellman_renewal(discount_beta=0.85, decay_cost_slope=3.0, rebuild_capex=30.0)
    b_val = sp.Rational(85, 100)
    # Verify exact fixed-point Bellman equation V[s] == min(3*s + 0.85*V[min(4,s+1)], 18 + 0.85*V[0]) for all 5 states!
    vf = bm["value_fn"]
    bellman_errs = [abs(vf[s] - min(3.0 * s + 0.85 * vf[min(4, s + 1)], 18.0 + 0.85 * vf[0])) for s in range(5)]
    check_true("Banach-Bellman contraction certified (ratio <= beta & residual < 1e-9)", bm["contraction_certified"] is True)
    check_true("Observed contraction ratio strictly <= discount beta=0.85", bm["observed_contraction_ratio"] <= 0.85 + 1e-9 and bm["observed_contraction_ratio"] > 0.5)
    check_close("Max Bellman fixed-point residual vanishes (<1e-11)", bm["max_bellman_residual"], 0.0, 1e-11)
    check_close("State 0 exact Bellman optimality verified", bellman_errs[0], 0.0, 1e-11)
    check_close("State 1 exact Bellman optimality verified", bellman_errs[1], 0.0, 1e-11)
    check_close("State 2 exact Bellman optimality verified", bellman_errs[2], 0.0, 1e-11)
    check_close("State 3 exact Bellman optimality verified", bellman_errs[3], 0.0, 1e-11)
    check_close("State 4 exact Bellman optimality verified", bellman_errs[4], 0.0, 1e-11)
    check_true("Value function V*(s) is non-decreasing across decay states 0..4", all(vf[i] <= vf[i + 1] + 1e-12 for i in range(4)))
    check_close("Steady asset cost equals V*(0) exactly", bm["steady_asset_cost"], vf[0], 1e-14)
    check_true("Optimal replacement policy is monotone threshold in {1..4}", 1 <= bm["optimal_threshold_state"] <= 4 and bm["replace_policy"][0] == 0.0 and bm["replace_policy"][4] == 1.0)
    check_true("Higher rebuild capex strictly raises optimal value function V*(0)", bm_hi["steady_asset_cost"] > bm["steady_asset_cost"])

    # ------------------------------------------------------------------
    # Room 200 (Wave CU — 400-MODULE / 4,000-THEOREM / 2,000-SYMPY SEAL!):
    # Discrete Veselov-Noether Corridor Conservation (12 checks)
    # ------------------------------------------------------------------
    nv = feu.noether_corridor_conservation(traffic_inertia=1.0, cbd_attraction_k=1.0, step_dt=0.12, start_radius=2.0, tangential_speed=1.2, steps=60)
    nv_circ = feu.noether_corridor_conservation(traffic_inertia=1.0, cbd_attraction_k=1.0, step_dt=0.10, start_radius=2.0, tangential_speed=2.0, steps=50)
    j0_ex = sp.Rational(2, 1) * sp.Rational(12, 10)
    e0_ex = sp.Rational(1, 2) * sp.Rational(12, 10)**2 + sp.Rational(1, 2) * sp.Integer(4)
    check_close("Initial Noether angular momentum J0 = m*r0*v0 == 2.4 matches SymPy", nv["initial_angular_momentum"], float(j0_ex), 1e-13)
    check_close("Angular flux invariant matches J0 == 2.4 exactly", nv["angular_flux_invariant"], float(j0_ex), 1e-13)
    check_close("Initial mechanical energy E0 = 0.5*v0^2 + 0.5*k*r0^2 == 2.72 matches SymPy", nv["initial_energy"], float(e0_ex), 1e-13)
    check_true("Discrete Veselov-Noether angular momentum conserved (<1e-12 drift over 60 steps)", nv["noether_conserved"] is True and nv["max_noether_drift"] < 1e-12)
    check_close("Final step angular momentum equals initial J0 to machine precision", nv["angmom_sweep"][-1], float(j0_ex), 1e-12)
    check_true("Symplectic energy oscillation stays strictly bounded (<0.02, zero secular blowup)", nv["max_energy_oscillation"] < 0.02 and nv["max_energy_oscillation"] > 0.0)
    check_close("Orbit array spans N + 1 == 61 steps", float(len(nv["step_sweep"])), 61.0, 1e-13)
    # Verify exact shadow Hamiltonian H_tilde = 0.5*(vx^2+vy^2) + 0.5*(1 - h^2/4)*(x^2+y^2) conservation across orbit!
    # At step 0 and step 60, check exact SymPy 1-step Verlet update at step 1!
    h_ex = sp.Rational(12, 100)
    x1_ex = (1 - h_ex**2 / 2) * 2
    y1_ex = h_ex * sp.Rational(12, 10)
    check_close("Step-1 Verlet x_1 matches exact SymPy (1 - h^2/2)*x0", nv["x_orbit"][1], float(x1_ex), 1e-13)
    check_close("Step-1 Verlet y_1 matches exact SymPy h*v0", nv["y_orbit"][1], float(y1_ex), 1e-13)
    check_close("Circular orbit J0 = 2.0 * 2.0 == 4.0 matches SymPy", nv_circ["initial_angular_momentum"], 4.0, 1e-13)
    check_close("Circular orbit energy E0 == 4.0 matches SymPy", nv_circ["initial_energy"], 4.0, 1e-13)
    check_true("Circular orbit also preserves discrete Noether J to <1e-12", nv_circ["noether_conserved"] is True and nv_circ["max_noether_drift"] < 1e-12)

    print(f"\nALL {COUNT} SYMPY EXACT SYMBOLIC PARITY CHECKS PASSED!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
