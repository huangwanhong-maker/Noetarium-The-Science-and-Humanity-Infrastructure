"""End-to-end automated verification for the Noetarium Meta-Foundations Workbench (port 9310)."""

from __future__ import annotations

import json
import subprocess
import time
import urllib.request
from pathlib import Path

APP_DIR = Path(__file__).resolve().parents[1]


def main() -> int:
    port = 9317
    srv = subprocess.Popen(
        ["python3", str(APP_DIR / "serve.py"), "--port", str(port)],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    try:
        health = None
        for _ in range(60):
            try:
                health = json.loads(urllib.request.urlopen(f"http://127.0.0.1:{port}/api/health", timeout=2).read())
                break
            except Exception:
                time.sleep(0.25)
        assert health is not None and health["ok"] is True
        html = urllib.request.urlopen(f"http://127.0.0.1:{port}/").read().decode("utf-8")
        assert "https://" not in html and "http://" not in html, "Zero external CDNs required!"

        for ep, payload in [
            ("/api/rosetta-generativity", {"holonomy": 0.9, "uv_gamma": 0.5}),
            ("/api/nonabelian-econ", {"shear_ab": 0.5, "lump_asym": 0.0}),
            ("/api/market-sheaf", {"twist_ratio": 3.0}),
            ("/api/street-spinfoam", {"braid_mode": "pseudo-anosov"}),
            ("/api/urban-rg-fluid", {"mckean_a": 0.25, "mckean_d": 0.45}),
            ("/api/quantum-city", {"dephasing_gamma": 0.4}),
            ("/api/dowker-multiplex", {"trade_delta": 0.75, "memory_gamma": 1.5}),
            ("/api/power-metabolism", {"care_labor": 50.0, "sponge_buffer": 4.5}),
            ("/api/ricci-curvature-defects", {"bridge_weight": 1.0, "clearing_triangles": 2}),
            ("/api/optimal-transport-games", {"sinkhorn_eps": 0.04, "demand_intercept": 15.0}),
            ("/api/urban-spatial-mfg", {"gamma_agg": -0.35, "gamma_cong": 1.8}),
            ("/api/keldysh-bitemporal-civic", {"temp_speculative": 4.5, "temp_fundamental": 1.0}),
            ("/api/tropical-auctions-ewl", {"b0_val_a": 10.0, "entanglement_frac": 1.0}),
            ("/api/metriplectic-macro-phs", {"depreciation_gamma": 0.45, "panic_compression": 0.45}),
            ("/api/tropical-metro-energy", {"leg_12": 5.0, "upgrade_cut": 1.5}),
            ("/api/persistent-urban-causal", {"damage_stretch": 1.85, "true_policy_lift": 0.10}),
            ("/api/active-inference-markets", {"prior_bull": 0.60, "sensor_precision": 0.92}),
            ("/api/tensor-contagion-lqr", {"coupling_J": 0.85, "instability_rate": 1.05}),
            ("/api/operadic-urban-governance", {"plaza_cost": 10.0, "greenway_cost": 12.0}),
            ("/api/active-inference-city", {"sensor_precision": 0.90, "urban_heat_growth": 1.04}),
            ("/api/symplectic-goodwin-rg", {"alpha": 1.0, "beta": 1.5, "leverage_coupling": 2.5}),
            ("/api/topos-institutions", {"enforcement_drift": 0.20, "discount": 0.85}),
            ("/api/urban-scaling-catastrophe", {"fractal_H": 1.0, "sprawl_strength": 1.5}),
            ("/api/urban-topos-coalgebra", {"street_perturbation": 0.15, "diurnal_amp": 1.0}),
            ("/api/cybernetic-pricing-fitness", {"demand_intercept": 12.0, "collusion_weight": 0.40}),
            ("/api/housekeeping-markets", {"payment_drive": 3.0, "liquidity_skew": 0.60}),
            ("/api/dirac-urban-sync", {"dirac_mass": 0.60, "sync_coupling": 2.50}),
            ("/api/urban-fitness-optics", {"discount_gamma": 0.85, "freeflow_reward": 4.0}),
            ("/api/aumann-sheaf-markets", {"event_weight_w": 0.20, "hetero_shift": 0.15}),
            ("/api/ramanujan-expanders-mdl", {"zeta_u": 0.25, "mdl_noise": 0.08}),
            ("/api/urban-koopman-quantum", {"bridge_eps": 0.05, "intra_mix": 0.35}),
            ("/api/epistemic-civic-mdl", {"prior_w": 0.25, "polarization_shift": 0.15}),
            ("/api/signature-rmt-markets", {"phase_lag_rad": 1.05, "aspect_ratio_q": 0.25, "spike_theta": 1.10}),
            ("/api/lorentzian-auctions", {"pair_synergy": 2.50, "inverse_temp_beta": 1.00, "shock_viscosity": 0.18}),
            ("/api/kpz-urban-fronts", {"viscosity": 0.12, "wave_amp": 0.60, "event_spike_theta": 1.20}),
            ("/api/signature-mobility-matroids", {"loop_aspect": 0.80, "curb_bundle_synergy": 2.20}),
            ("/api/non-hermitian-supply-chains", {"t_forward": 1.80, "t_backward": 0.60, "pt_gain_loss": 0.60}),
            ("/api/simplicial-systemic-contagion", {"beta1": 0.75, "beta2": 4.00, "mu": 1.00}),
            ("/api/schrodinger-urban-flows", {"diffusion_alpha": 0.40, "cbd_target_share": 0.65}),
            ("/api/gromov-transit-geometry", {"peer_beta1": 0.70, "group_beta2": 3.60}),
            ("/api/gift-generative-diplomacy", {"external_g": 0.30, "t_fade": 6.0, "c_shock": 0.55}),
            ("/api/generative-wealth-design", {"p_dom": 0.85, "epsilon": 0.10, "reserve_floor": 0.25}),
            ("/api/four-formalism-market-tomography", {"k012_systemic": 0.75, "fx_holonomy_total": 1.65, "lte_exp_n": 8}),
            ("/api/epistemic-standing-commons", {"resident_formation": 0.88, "judge_horizon": 2, "commons_flux_rad": 1.40}),
            ("/api/crn-production-cycles", {"k1p": 1.60, "k2p": 1.40, "b_drive": 15.0, "catalyst_p": 0.60}),
            ("/api/hodge-optimistic-markets", {"mix_weight": 0.50, "step_eta": 0.25, "coupling_a": 1.00}),
            ("/api/metabolic-crn-catalysis", {"k_recycle": 1.60, "b_demand": 15.0, "district_asymmetry": 0.22}),
            ("/api/yamabe-accessibility-routing", {"hub_asymmetry": 2.50, "k_target": 3.00, "braess_curl_weight": 0.65}),
            ("/api/neutrality-clearing-deterrence", {"delta_tight": 0.20, "asym_b0": 0.05, "r_drift": 0.80}),
            ("/api/behavioral-credit-injustice", {"lam_trap": 0.80, "theta": 0.50, "custody_c0": 0.70}),
            ("/api/manifesture-norm-commons", {"kappa_m": 0.60, "c_m": 2.40, "beta_n": 1.60}),
            ("/api/neutral-civic-corridors", {"delta_tight": 0.20, "r_drift": 0.80, "peer_sigma": 1.80}),
            ("/api/hjbi-ambiguity-stabilization", {"macro_drift_a": 0.50, "gamma_robust": 1.50, "kl_temperature": 1.20}),
            ("/api/sheaf-multicultural-commons", {"translation_angle_phi": 2.0943951023931953, "horizon_t": 18.0}),
            ("/api/submodular-facility-siting", {"budget_k": 3, "spillover_decay": 0.45}),
            ("/api/bethe-trade-blocs", {"d_in_super": 6, "d_out_super": 1}),
            ("/api/kikuchi-credit-loops", {"tree_coupling": 0.55, "cycle_coupling": 0.70}),
            ("/api/active-crowd-fluctuation", {"shock_beta": 1.20, "active_temp_ta": 2.00, "persistence_tau": 0.50}),
            ("/api/hodge-traffic-scattering", {"commute_grad_w": 1.00, "parking_curl_w": 0.80, "ring_harm_w": 0.65}),
            ("/api/myerson-land-auctions", {"n_developers": 2, "luxury_bid_top": 10.0}),
            ("/api/redevelopment-real-options", {"rent_volatility": 0.40, "discount_r": 0.16, "construction_cost": 10.0}),
            ("/api/braess-resistance-tolling", {"shortcut_conductance": 2.0, "shortcut_latency_eps": 0.0}),
            ("/api/cvar-tail-coherence", {"confidence_alpha": 0.95, "default_prob": 0.04, "bond_face": 100.0}),
            ("/api/matching-lattice-markets", {}),
            ("/api/financial-second-law-impact", {"decay_rho": 0.60, "risk_aversion_lam": 4.0, "volatility_sigma": 0.50}),
            ("/api/hyperbolic-intercity-hierarchy", {"shell_step_r": 2.40, "mobius_shift": 0.35}),
            ("/api/bop-hypergraph-systemic-risk", {"bop_coupling": 0.75, "bridge_weight": 0.40}),
            ("/api/multidimensional-zoning-mechanisms", {"twist_alpha": 0.75}),
            ("/api/tokyo-hodge-mobility-landscapes", {"cbd_pull_pre": 4.0, "cbd_pull_post": 1.2, "loop_curl_w": 1.5}),
            ("/api/onsager-macro-reciprocity", {"l11": 4.0, "l22": 3.0, "l12": 1.5, "casimir_b": 0.8}),
            ("/api/martingale-pricing-ftap", {"risk_free_R": 1.05, "up_factor": 1.25, "down_factor": 0.85}),
            ("/api/cooperative-infrastructure-cost-sharing", {"hub_synergy": 12.0}),
            ("/api/pulsed-adaptive-infrastructure", {"gamma_arrest": 0.85, "p_resorb": 0.30, "bond_energy_kbt": 12.0}),
            ("/api/embodied-market-participation", {"horizon_cycles": 80, "drift_rate": 0.08, "coopt_lift": 0.25}),
            ("/api/cotranscriptional-code-zoning", {"slippage_s0": 2.0, "rescue_alpha": 4.0, "forward_bias": 3.0}),
            ("/api/metapopulation-innovation-arenas", {"d_edge": 0.40, "extinction_mu": 0.30, "niche_heterogeneity": 1.60, "k_rxn": 1.20}),
            ("/api/ai-alignment-incentive-markets", {"effort_cost_cH": 2.0, "drift_rent_rho": 3.0, "high_value_vH": 12.0}),
            ("/api/information-leakage-auctions", {"leakage_prob": 0.60, "reserve_price": 0.50}),
            ("/api/yard-sale-wealth-condensation", {"tax_tau": 0.50, "sigma_sq": 0.50, "oligarchy_zeta": 0.25}),
            ("/api/lagrangian-population-redistribution", {"mass_m": 1.0, "stiffness_k": 4.0, "damping_gamma": 4.0, "env_temp": 2.0, "init_q0": 3.0}),
            ("/api/unbalanced-migration-transport", {"eps": 0.25, "tau_kl": 1.00, "growth_scale": 1.50}),
            ("/api/temporal-vs-cross-sectional-scaling", {"beta_long_true": 0.95, "gamma_confound": 0.20, "growth_shock": 0.25}),
            ("/api/fenchel-rockafellar-market-clearing", {"a1": 2.0, "a2": 4.0, "kappa": 1.0, "d1": 5.0, "d2": 1.0}),
            ("/api/proximal-distal-segregation-tours", {"zipf_zeta": 1.25, "distal_weight": 0.30, "medial_weight": 0.30}),
            ("/api/directed-traffic-sheaf-forecast", {"twist_theta": 0.7853981633974483}),
            ("/api/jump-process-crowd-evacuation", {"lambda_in": 3.0, "lambda_out": 1.0, "p0": 0.25, "population_N": 100}),
            ("/api/robust-option-mot-bounds", {"tail_weight": 0.125}),
            ("/api/information-design-stress-tests", {"prior_mu0": 0.30, "threshold_theta": 0.50}),
            ("/api/tropical-bimatrix-nash-equilibria", {"synergy_s": 3.0}),
            ("/api/hamiltonian-ramsey-turnpike", {"discount_rho": 2.0, "drift_a": 1.0, "costate_c": 4.0, "init_k0": 4.0}),
            ("/api/persistent-network-resilience-bounds", {"noise_eps": 0.60}),
            ("/api/spectrum-land-core-auctions", {"v_local": 6.0, "v_bundle": 10.0}),
            ("/api/rare-crisis-escape-rates", {"stiffness_a": 4.0, "noise_eps": 1.0}),
            ("/api/heterogeneous-graphon-commuting", {"w_in": 0.80, "w_out": 0.20, "coupling_beta": 0.50, "h_core": 4.0, "h_periph": 2.0}),
            ("/api/cramer-sanov-tail-risk", {"base_prob_p": 0.25, "threshold_x": 0.50, "sample_n": 20}),
            ("/api/participatory-budgeting-impossibility", {"peak0": 1.0, "peak1": 4.0, "peak2": 9.0}),
            ("/api/dec-urban-heat-island-flux", {"side_length_L": 2.0, "peak_temp_u2": 6.0}),
            ("/api/fokker-planck-heterogeneous-agents", {"drift_kappa": 2.0, "diffusion_D": 0.25, "target_wbar": 2.5}),
            ("/api/cascading-grid-percolation", {"degree_z": 3, "bond_prob_p": 0.75}),
            ("/api/weighted-voting-governance-power", {"quota_q": 6, "w0": 4, "w1": 2, "w2": 2, "w3": 1}),
            ("/api/ergodicity-kelly-growth", {"r_up": 0.50, "r_dn": 0.40, "leverage_f": 0.25}),
            ("/api/linear-vs-optimal-contracts", {"reward_R": 20.0, "effort_cost_c": 3.0, "prob_shirk_p0": 0.25, "prob_effort_p1": 0.75}),
            ("/api/interbank-clearing-lattice", {"bank0_cash_e0": 1.0, "interbank_share": 0.50}),
            ("/api/malaney-weinstein-price-gauge", {"share_swing_dw": 0.25, "rel_logprice_dx": 0.80, "numeraire_shift": 0.50}),
            ("/api/tasep-corridor-phase-diagram", {"alpha": 0.30, "beta": 0.60, "length_L": 10}),
            ("/api/hawkes-orderbook-branching", {"baseline_mu": 2.0, "excitation_alpha": 3.0, "decay_beta": 5.0}),
            ("/api/contact-legendrian-metabolism", {"stiffness_c0": 1.0, "entropy_S": 4.0, "volume_V": 2.0}),
            ("/api/strategyproof-two-facility-siting", {"x1": 2.0, "x2": 4.0, "x3": 10.0}),
            ("/api/total-positivity-supply-flows", {"seed_x1": 2.0, "seed_x2": 3.0, "lgv_w1": 2.0, "lgv_w4": 3.0}),
            ("/api/spectral-transit-sparsification", {"sparsify_delta": 0.25}),
            ("/api/dynamic-zigzag-corridor-topology", {"chord_present": 1}),
            ("/api/algebraic-walrasian-multiplicity", {"linear_a": 3.0, "shift_b": 0.0}),
            ("/api/topological-edge-transit-modes", {"intra_v": 1.0, "inter_w": 2.0}),
            ("/api/rough-heston-microstructure", {"hurst_H": 0.25, "skew_c": 1.0, "horizon_T": 1.0}),
            ("/api/cover-universal-rebalancing", {"up_u": 2.0, "down_d": 0.5, "weight_b": 0.5}),
            ("/api/barter-housing-top-trading-cycles", {"cycle_mode": 0}),
            ("/api/urban-sprawl-kpp-front", {"growth_r": 2.0, "diffusion_D": 2.0}),
            ("/api/noncommutative-quantum-risk-ot", {"bloch_rx": 0.60, "bloch_sz": 0.80}),
            ("/api/ausubel-clinching-budget-auctions", {"val_v1": 10.0, "budget_B1": 4.0, "val_v2": 6.0, "budget_B2": 8.0}),
            ("/api/urban-wind-corridor-helmholtz", {"grad_amp": 1.0, "curl_amp": 1.0, "harm_x": 1.5, "harm_y": 0.5}),
            ("/api/rational-inattention-capacity", {"bsc_error_p": 0.25, "power_budget_P": 4.0, "noise_s1": 1.0, "noise_s2": 3.0}),
            ("/api/herding-curie-weiss-magnetization", {"beta": 1.5, "coupling_J": 1.0}),
            ("/api/differentiated-oligopoly-duality", {"market_M": 12.0, "gamma": 0.50}),
            ("/api/urban-transit-sis-threshold", {"hub_spokes_m": 9, "infection_tau": 0.50}),
            ("/api/minplus-transit-network-calculus", {"burst_b": 6.0, "rate_r": 2.0, "rate_R1": 4.0, "lat_T1": 1.0, "rate_R2": 3.0, "lat_T2": 2.0}),
            ("/api/sato-noether-growth-invariants", {"productivity_A": 0.08, "discount_rho": 0.04, "init_k0": 10.0}),
            ("/api/spectral-district-partitioning", {"bridge_weight_w": 1.0}),
            ("/api/bilateral-trade-impossibility", {"scale_L": 1.0, "threshold_delta": 0.25}),
            ("/api/first-passage-default-barrier", {"equity_cushion_a": 4.0, "erosion_drift_mu": 1.0, "asset_vol_sigma": 2.0, "risk_free_r": 0.25}),
            ("/api/morse-terrain-watershed-flow", {"catchment_topology": 0, "retention_depth": 2.5, "levee_saddle_height": 1.5}),
            ("/api/renyi-tail-risk-aggregation", {"aversion_alpha": 2.0, "stressed_crisis_prob": 0.4, "baseline_crisis_prob": 0.1}),
            ("/api/school-choice-boston-vs-da", {"district_mode": 0}),
            ("/api/maxplus-rail-buffer-propagation", {"leg_ca_min": 6.0, "initial_delay_min": 3.0, "recovery_buffer_min": 1.5}),
            ("/api/kinetic-wealth-boltzmann-h", {"wealth_polarization": 0.6, "trade_horizon_T": 6.0}),
            ("/api/wasserstein-multimodal-barycenter", {"bus_mode_share": 0.5, "bus_mean_min": 8.0, "bus_std_min": 3.0}),
            ("/api/rubinstein-subgame-bargaining", {"match_surplus_S": 10.0, "firm_discount_d1": 0.8, "worker_discount_d2": 0.6}),
            ("/api/urban-evacuation-maxflow-mincut", {"primary_bridge_cap": 4.0, "north_arterial_cap": 10.0}),
            ("/api/stochastic-resonance-policy-signal", {"regime_barrier_dV": 2.0, "market_noise_D": 1.0}),
            ("/api/hedge-regret-zero-sum-nash", {"inspection_penalty_r": 3.0, "trading_rounds_T": 400}),
            ("/api/spence-labor-credential-signaling", {"high_productivity": 10.0, "low_productivity": 4.0, "high_worker_share": 0.7}),
            ("/api/nagel-schreckenberg-fundamental-diagram", {"road_cells_L": 60, "vehicle_count_N": 15, "speed_limit_vmax": 3}),
            ("/api/irreversible-transition-cost-bounds", {"init_tax_stiffness": 1.0, "target_tax_stiffness": 4.0, "transition_years_tau": 2.0}),
            ("/api/sparse-urban-sensor-l1-recovery", {"frame_coherence_c": 0.5, "leak_magnitude_s": 6.0}),
            ("/api/hotelling-linear-city-pricing", {"quadratic_transport_t": 12.0, "retail_cost_c": 2.0, "store_inward_a": 0.0}),
            ("/api/vasicek-yield-curve-spectral", {"short_rate_r0": 0.03, "mean_rate_rbar": 0.06, "reversion_theta": 0.5, "rate_vol_sigma": 0.04, "maturity_T": 10.0}),
            ("/api/spanning-tree-grid-redundancy", {"main_chord_conductance": 1.0, "cross_chord_conductance": 1.0}),
            ("/api/kalman-macro-nowcasting-riccati", {"gdp_persistence_a": 0.8, "shock_variance_Q": 1.0, "survey_noise_R": 2.0}),
            ("/api/adverse-selection-lemons-collapse", {"buyer_valuation_alpha": 1.5, "minimum_quality_floor": 0.2}),
            ("/api/pagerank-transit-hub-centrality", {"transfer_damping_alpha": 0.8}),
            ("/api/goodwin-growth-cycle-invariant", {"profit_growth_alpha": 1.0, "wage_drag_beta": 1.0, "wage_decay_gamma": 1.0, "phillips_slope_delta": 1.0, "initial_boom_amp": 0.4}),
            ("/api/blackwell-information-dominance", {"signal_error_p": 0.10, "disclosure_noise_eps": 0.20}),
            ("/api/tiebout-jurisdiction-sorting", {"high_demand_taste": 12.0, "low_demand_taste": 4.0, "public_good_cost": 1.0}),
            ("/api/laguerre-service-catchment", {"west_hub_quota": 5.0, "east_hub_quota": 3.0}),
            ("/api/kaldor-hopf-business-cycle", {"baseline_output_a": 1.0, "accelerator_b": 2.5}),
            ("/api/value-of-side-information-kelly", {"event_prior_p": 0.5, "forecast_error_q": 0.1}),
            ("/api/airport-runway-cost-sharing", {"commuter_cost": 12.0, "regional_cost": 24.0, "narrowbody_cost": 36.0, "widebody_cost": 60.0}),
            ("/api/k-disjoint-corridor-redundancy", {"trunks": 4, "cross_ties": 2, "staggered_faults": 2, "capacity_per_corridor_kph": 12.0}),
            ("/api/urban-polycentric-pattern-scale", {"agglomeration_drive_r": 0.36, "preferred_wavenumber_k0": 1.5, "corridor_length_km": 30.0, "probe_wavenumber_k": 1.6}),
            ("/api/markowitz-two-fund-separation", {"mu1": 0.08, "mu2": 0.14, "sigma1": 0.12, "sigma2": 0.24, "rho": 0.20, "risk_free_rate": 0.03, "target_return": 0.11}),
            ("/api/coase-externality-property-rights", {"benefit_intercept_a": 100.0, "benefit_slope_b": 2.0, "private_cost_c": 20.0, "marginal_damage_d": 30.0, "transaction_cost_kappa": 6.0}),
            ("/api/black-scholes-greeks-pde", {"spot_S": 100.0, "strike_K": 100.0, "rate_r": 0.05, "vol_sigma": 0.20, "maturity_T": 1.0}),
            ("/api/smart-grid-kuramoto-sync", {"line_susceptance_K": 3.0, "power_imbalance_omega": 1.0}),
            ("/api/distributional-js-regime-distance", {"regime_shift_lam": 0.80}),
            ("/api/pivotal-public-park-mechanism", {"park_cost_C": 100.0, "district0_val": 45.0, "district1_val": 30.0, "district2_val": 20.0, "district3_val": 15.0}),
            ("/api/alluvial-morphodynamic-reentry", {"sediment_retention": 0.74, "levee_feedback_kappa": 0.52, "flood_cycle_energy": 3.0}),
            ("/api/cyclic-landscape-holonomy", {"thermal_forcing_amp": 1.25, "moisture_forcing_amp": 0.95, "monsoon_phase_lag_rad": 0.30}),
            ("/api/landscape-pareto-frontier", {"bio_amplification": 1.0, "tectonic_timescale": 1.0, "dormancy_lift": 0.45}),
            ("/api/abiotic-escape-counterflow", {"macro_energy_throughput": 120.0, "tier_dissipation_alpha": 0.20, "protocol_info_bits": 5.0}),
            ("/api/sheaf-nash-obstruction", {"link_01": 1.0, "link_12": 1.0, "link_20": -1.0}),
            ("/api/hedonic-labor-housing-ot", {"complementarity_gamma": 1.5}),
            ("/api/finite-time-policy-jump-ot", {"adjustment_stiffness": 2.0, "market_friction": 1.5, "policy_shift": 3.0, "transition_horizon": 2.0}),
            ("/api/street-branching-fusion-opt", {"district_spokes": 12, "ring_fusion_ratio": 0.5}),
            ("/api/turing-urban-zoning-spots", {"firm_mobility_du": 1.0, "rent_spillover_dv": 12.0}),
            ("/api/evolutionary-ess-market-shares", {"monopoly_prize_v": 4.0, "price_war_cost_c": 10.0, "initial_aggressive_share": 0.15}),
            ("/api/f-divergence-ambiguity-pricing", {"stress_shift": 0.20, "risk_aversion_theta": 2.0}),
            ("/api/krugman-new-econ-geography", {"variety_elasticity_sigma": 5.0, "urban_mfg_share_mu": 0.40, "trade_freeness_phi": 0.65}),
            ("/api/heat-kernel-district-signature", {"stations_n": 12, "diffusion_scale_t": 0.45}),
            ("/api/tullock-rent-seeking-dissipation", {"lobby_firms": 5, "license_rent": 100.0, "lobbying_sensitivity_r": 1.0}),
            ("/api/james-stein-portfolio-shrinkage", {"num_assets_p": 10, "estimation_sigma": 1.0, "true_alpha_norm": 2.0}),
            ("/api/civic-jury-aggregation-bounds", {"assembly_half_m": 6, "citizen_signal_p": 0.62, "media_correlation_rho": 0.18}),
            ("/api/landscape-similitude-wall", {"basin_scale_ratio": 0.01, "centrifuge_g_ratio": 1.0}),
            ("/api/expander-transit-mixing", {"hub_degree_d": 6, "second_eig_lam": 4.2, "stations_n": 1000}),
            ("/api/auction-revenue-equivalence", {"bidders_n": 5, "license_max_val": 100.0, "bidder_type_frac": 0.70}),
            ("/api/ramsey-saddle-path-capital", {"capital_share_alpha": 0.35, "depreciation_delta": 0.06, "patience_rho": 0.04}),
            ("/api/fisher-efficiency-macro-est", {"base_vol": 1.0, "regime_mean": 1.2, "regime_vol": 1.6, "quarters_n": 25}),
            ("/api/metropolitan-council-power", {"seat_core": 4, "seat_north": 3, "seat_south": 2, "seat_port": 1, "quota": 6}),
            ("/api/landau-urban-segregation-phase", {"mixing_temp_r": -0.8, "congestion_u": 1.0, "zoning_bias_h": 0.0}),
            ("/api/gaussian-rate-distortion-pricing", {"var_macro": 4.0, "var_sector": 2.0, "var_credit": 1.0, "var_idiosyncratic": 0.4, "target_tracking_mse": 2.8}),
        ]:
            req = urllib.request.Request(
                f"http://127.0.0.1:{port}{ep}",
                data=json.dumps(payload).encode("utf-8"),
                headers={"Content-Type": "application/json"},
                method="POST",
            )
            res = json.loads(urllib.request.urlopen(req).read())
            assert res["ok"] is True, (ep, res)

        seal_req = urllib.request.Request(
            f"http://127.0.0.1:{port}/api/seal",
            data=json.dumps({"room": "citylqr", "check": 42}).encode("utf-8"),
            headers={"Content-Type": "application/json"},
            method="POST",
        )
        seal = json.loads(urllib.request.urlopen(seal_req).read())
        assert seal["ok"] is True and len(seal["sha256"]) == 64
        print("Meta-Foundations Workbench E2E verification PASSED (188 endpoints + zero-CDN + SHA-256 seal).")
        return 0
    finally:
        srv.terminate()
        srv.wait(timeout=5)


if __name__ == "__main__":
    raise SystemExit(main())
