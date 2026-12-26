/* Noetarium Meta-Foundations Workbench — Zero-CDN Interactive SVG Client */

const ROOMS = {
  rosetta: {
    endpoint: "/api/rosetta-generativity",
    title: "Four Universal Formalisms & Extended Chomsky",
    note: "Live 17-fiber Ind/Pro MCF-IR compiler algebra (ADR 0280-0282 v1.4), L2^open non-Abelian parse transitions, UV->IR RG export conservation, and strict 8-tier Extended Chomsky hierarchy.",
    defaults: { holonomy: 0.88, order: 0.85, synergy: 0.78, padic: 0.82, open_rho1: 1.0, open_rho2: 2.0, uv_gamma: 0.50 },
    presets: [
      { label: "Full 17-Fiber E3(E)", values: { holonomy: 0.90, order: 0.88, synergy: 0.82, padic: 0.85, open_rho1: 1.0, open_rho2: 2.0, uv_gamma: 0.50 } },
      { label: "Gauge-Dominant L1", values: { holonomy: 0.98, order: 0.15, synergy: 0.20, padic: 0.25, open_rho1: 0.5, open_rho2: 1.5, uv_gamma: 0.35 } },
      { label: "Slow UV Contraction", values: { holonomy: 0.70, order: 0.75, synergy: 0.70, padic: 0.65, open_rho1: 1.5, open_rho2: 2.5, uv_gamma: 0.78 } },
    ],
    controls: [
      { key: "holonomy", label: "Gauge Holonomy (f_hol)", min: 0, max: 1, step: 0.02 },
      { key: "order", label: "Braid Word Order (f_ord)", min: 0, max: 1, step: 0.02 },
      { key: "synergy", label: "PID Synergy (f_syn)", min: 0, max: 1, step: 0.02 },
      { key: "padic", label: "Prime-Place ATF (f_pad)", min: 0, max: 1, step: 0.02 },
      { key: "open_rho1", label: "Open Parse Action rho_1", min: 0.2, max: 2.5, step: 0.1 },
      { key: "open_rho2", label: "Open Parse Action rho_2", min: 0.2, max: 3.0, step: 0.1 },
      { key: "uv_gamma", label: "UV Contraction Rate gamma", min: 0.15, max: 0.90, step: 0.05 },
    ],
  },
  econ: {
    endpoint: "/api/nonabelian-econ",
    title: "Non-Abelian Value Gauge & Generative Wealth",
    note: "GL^+(2,R) multi-commodity Wilson loops, Hodge-Schnakenberg TUR precision bounds, coupled Ginzburg-Landau Noether currents, C-O survival firewall, embedded verifier capture, and IO-LRG.",
    defaults: { shear_ab: 0.45, shear_bc: 0.40, scale_ca: 1.0, k_plus: 3.0, fee_share: 0.25, bounty: 25.0, export_drain: 10.0, lump_asym: 0.12 },
    presets: [
      { label: "SL(2) Zero-Deficit Curvature", values: { shear_ab: 0.50, shear_bc: 0.45, scale_ca: 1.0, k_plus: 3.0, fee_share: 0.25, bounty: 25.0, export_drain: 10.0, lump_asym: 0.00 } },
      { label: "Captured Verifier & Drain", values: { shear_ab: 0.80, shear_bc: 0.70, scale_ca: 1.25, k_plus: 5.0, fee_share: 0.55, bounty: 5.0, export_drain: 35.0, lump_asym: 0.22 } },
      { label: "Near-Equilibrium Lumpable", values: { shear_ab: 0.05, shear_bc: 0.05, scale_ca: 1.0, k_plus: 1.15, fee_share: 0.08, bounty: 30.0, export_drain: 0.0, lump_asym: 0.00 } },
    ],
    controls: [
      { key: "shear_ab", label: "Conversion Shear U01", min: 0, max: 1.0, step: 0.05 },
      { key: "shear_bc", label: "Conversion Shear U12", min: 0, max: 1.0, step: 0.05 },
      { key: "scale_ca", label: "Rescaling Factor U20", min: 0.6, max: 1.6, step: 0.05 },
      { key: "k_plus", label: "Payment Cycle Rate k+", min: 1.05, max: 6.0, step: 0.15 },
      { key: "fee_share", label: "Verifier Fee Share alpha", min: 0, max: 0.8, step: 0.05 },
      { key: "bounty", label: "Co-Audit Bounty B", min: 0, max: 60, step: 5 },
      { key: "export_drain", label: "Boundary Export Drain E", min: 0, max: 60, step: 5 },
      { key: "lump_asym", label: "IO-LRG Asymmetry", min: 0, max: 0.25, step: 0.02 },
    ],
  },
  market: {
    endpoint: "/api/market-sheaf",
    title: "Market Foam Sheaves & Reflexivity",
    note: "Cellular observer sheaf cohomology H^0/H^1 over Market Foam (H2), reflexive observation-transition commutator (U §6.1), consent factorisation, kind creation, cobweb, and Price equation.",
    defaults: { twist_ratio: 3.0, quote_0: 1.0, quote_1: 2.5, quote_2: 2.8, obs_kappa: 0.4, cobweb_bs: 1.2, bank_reserves: 50.0 },
    presets: [
      { label: "Consistent Sheaf (H^0=1)", values: { twist_ratio: 3.0, quote_0: 1.0, quote_1: 2.5, quote_2: 2.8, obs_kappa: 0.4, cobweb_bs: 1.2, bank_reserves: 50.0 } },
      { label: "Frustrated Cycle (H^0=0)", values: { twist_ratio: 4.0, quote_0: 1.0, quote_1: 2.5, quote_2: 2.8, obs_kappa: 0.7, cobweb_bs: 2.3, bank_reserves: 30.0 } },
      { label: "Stable Cobweb & Liquid", values: { twist_ratio: 3.0, quote_0: 1.5, quote_1: 3.1, quote_2: 4.4, obs_kappa: 0.1, cobweb_bs: 0.7, bank_reserves: 70.0 } },
    ],
    controls: [
      { key: "twist_ratio", label: "Cycle Framing Ratio (3=Flat)", min: 2.0, max: 4.5, step: 0.5 },
      { key: "quote_0", label: "Observer 0 Quote", min: 0.5, max: 4.0, step: 0.1 },
      { key: "quote_1", label: "Observer 1 Quote", min: 0.5, max: 6.0, step: 0.1 },
      { key: "quote_2", label: "Observer 2 Quote", min: 0.5, max: 8.0, step: 0.1 },
      { key: "obs_kappa", label: "Reflexive Feedback kappa", min: 0.0, max: 1.0, step: 0.05 },
      { key: "cobweb_bs", label: "Cobweb Supply Slope b_s", min: 0.4, max: 2.6, step: 0.1 },
      { key: "bank_reserves", label: "Liquid Reserves", min: 20, max: 80, step: 5 },
    ],
  },
  spinfoam: {
    endpoint: "/api/street-spinfoam",
    title: "Street Spin Foam, 2-Gauge & Braids",
    note: "Discrete Regge-Euler Gauss-Bonnet curvature, Hodge-Dirac D^2 = diag(L0,L1,L2), Hodge-Schnakenberg pedestrian circulation, SO(2) gauge, 2-gauge Peiffer identities, and B3 multicultural braids.",
    defaults: { n_fwd: 120, n_bwd: 40, val_1form: 0.6, spin_phase: 0.5, obs_twist: 1.0, kauffman_A: 1.25, braid_mode: "pseudo-anosov" },
    presets: [
      { label: "Pseudo-Anosov Plaza", values: { n_fwd: 120, n_bwd: 40, val_1form: 0.6, spin_phase: 0.5, obs_twist: 1.0, kauffman_A: 1.25, braid_mode: "pseudo-anosov" } },
      { label: "Trivial Corridor Braid", values: { n_fwd: 80, n_bwd: 75, val_1form: 0.4, spin_phase: 0.15, obs_twist: 1.0, kauffman_A: 1.25, braid_mode: "trivial" } },
      { label: "Frustrated Urban Sheaf", values: { n_fwd: 180, n_bwd: 30, val_1form: 0.9, spin_phase: 1.1, obs_twist: -1.0, kauffman_A: 1.45, braid_mode: "pseudo-anosov" } },
    ],
    controls: [
      { key: "n_fwd", label: "Forward Walkers n+ (/hr)", min: 10, max: 240, step: 10 },
      { key: "n_bwd", label: "Backward Walkers n- (/hr)", min: 10, max: 200, step: 10 },
      { key: "val_1form", label: "Valuation 1-Form a_e", min: 0.1, max: 1.5, step: 0.1 },
      { key: "spin_phase", label: "SO(2) Spin Phase theta", min: 0.0, max: 1.5, step: 0.05 },
      { key: "obs_twist", label: "Observer Weight Sign", min: -1, max: 1, step: 2 },
      { key: "kauffman_A", label: "Kauffman Parameter A", min: 0.8, max: 1.8, step: 0.05 },
      { key: "braid_mode", label: "Encounter Braid Class", type: "select", options: ["pseudo-anosov", "trivial"] },
    ],
  },
  urbanrg: {
    endpoint: "/api/urban-rg-fluid",
    title: "Urban Laplacian RG & McKean Pinning",
    note: "Laplacian Renormalization Group specific-heat mesoscales, exact multiscale Theil mixing conservation, conservative viscous LWR urban fluid, and exact McKean discrete street front pinning d_crit(a) = a(1-a)/(1-2a)^2.",
    defaults: { inter_bridge: 0.25, mckean_a: 0.25, mckean_d: 0.50, lwr_vmax: 1.1, lwr_diff: 0.04 },
    presets: [
      { label: "Subcritical Pinned Front", values: { inter_bridge: 0.20, mckean_a: 0.25, mckean_d: 0.45, lwr_vmax: 1.1, lwr_diff: 0.04 } },
      { label: "Supercritical Propagation", values: { inter_bridge: 0.20, mckean_a: 0.25, mckean_d: 1.40, lwr_vmax: 1.1, lwr_diff: 0.04 } },
      { label: "Strongly Coupled Districts", values: { inter_bridge: 2.50, mckean_a: 0.30, mckean_d: 1.80, lwr_vmax: 1.6, lwr_diff: 0.08 } },
    ],
    controls: [
      { key: "inter_bridge", label: "Inter-District Bridge Weight", min: 0.05, max: 3.0, step: 0.05 },
      { key: "mckean_a", label: "McKean Detuning a", min: 0.10, max: 0.40, step: 0.05 },
      { key: "mckean_d", label: "Street Coupling d", min: 0.15, max: 2.20, step: 0.05 },
      { key: "lwr_vmax", label: "LWR Free Speed v_max", min: 0.4, max: 2.2, step: 0.1 },
      { key: "lwr_diff", label: "LWR Viscosity D", min: 0.01, max: 0.15, step: 0.01 },
    ],
  },
  quantum: {
    endpoint: "/api/quantum-city",
    title: "Open-Quantum Lindblad City & 4-Formalism Lift",
    note: "GKSL Lindblad master equation for urban use-catalysis vs commercial decoherence, Liouvillian Exceptional-Point Puiseux slope (1/2), Floquet diurnal monodromy, and full 17-fiber E3(E) city compilation.",
    defaults: { policy_b_strength: 0.40, dephasing_gamma: 0.35, ep_gamma: 1.0, floquet_asym: 0.70 },
    presets: [
      { label: "Catalytic Civic Coherence", values: { policy_b_strength: 0.55, dephasing_gamma: 0.15, ep_gamma: 1.0, floquet_asym: 0.70 } },
      { label: "Commercial Decoherence", values: { policy_b_strength: 0.30, dephasing_gamma: 1.10, ep_gamma: 1.5, floquet_asym: 1.10 } },
      { label: "Commuting Policy Baseline", values: { policy_b_strength: 0.00, dephasing_gamma: 0.35, ep_gamma: 1.0, floquet_asym: 0.10 } },
    ],
    controls: [
      { key: "policy_b_strength", label: "Catalysis Operator H_B", min: 0.0, max: 1.2, step: 0.05 },
      { key: "dephasing_gamma", label: "Homogenization Dephasing", min: 0.0, max: 1.5, step: 0.05 },
      { key: "ep_gamma", label: "EP Dissipation Scale gamma", min: 0.4, max: 2.5, step: 0.1 },
      { key: "floquet_asym", label: "Evening Asymmetry", min: 0.1, max: 1.4, step: 0.1 },
    ],
  },
  dowker: {
    endpoint: "/api/dowker-multiplex",
    title: "Dowker Multiplex & Mori-Zwanzig Memory",
    note: "Exact Dowker homology duality, 4-way Boolean-cube parity obstructions & witness-triangle recovery, Radicchi-Arenas multiplex transition lambda_2(D_x), Wimsatt generative entrenchment, and non-Markovian Volterra memory.",
    defaults: { base_weight: 2.0, trade_delta: 0.75, memory_gamma: 1.5, memory_tau: 0.8, fast_shock_dt: 0.5 },
    presets: [
      { label: "Strong Non-Markov Memory", values: { base_weight: 2.0, trade_delta: 0.75, memory_gamma: 2.2, memory_tau: 1.1, fast_shock_dt: 0.5 } },
      { label: "Zero-Memory Markov Limit", values: { base_weight: 2.0, trade_delta: 0.50, memory_gamma: 0.0, memory_tau: 0.8, fast_shock_dt: 0.5 } },
      { label: "Max 4-Way Parity Trade", values: { base_weight: 2.5, trade_delta: 2.20, memory_gamma: 1.2, memory_tau: 0.7, fast_shock_dt: 1.5 } },
    ],
    controls: [
      { key: "base_weight", label: "Boolean Cube Base Weight", min: 1.2, max: 4.0, step: 0.2 },
      { key: "trade_delta", label: "Parity Trade Amplitude delta", min: 0.1, max: 2.5, step: 0.1 },
      { key: "memory_gamma", label: "Mori-Zwanzig Memory gamma", min: 0.0, max: 3.0, step: 0.1 },
      { key: "memory_tau", label: "Memory Decay Scale tau_m", min: 0.2, max: 2.0, step: 0.1 },
      { key: "fast_shock_dt", label: "Fast Shock Horizon dt", min: 0.2, max: 4.0, step: 0.2 },
    ],
  },
  metabolism: {
    endpoint: "/api/power-metabolism",
    title: "Power Mediation, Care & Urban Metabolism",
    note: "Power partial-order chokepoints, unweighed care-labor inflation, circulatory vs scalar proxy alignment, SOC stormwater cascades with WHO 50 L/cap/day firewall, and 3-layer climate-urban-nature multiplex.",
    defaults: { care_labor: 50, care_transfer: 18, extract_rate: 0.25, sponge_buffer: 4.5, canopy_strength: 1.0, blue_strength: 1.0 },
    presets: [
      { label: "Sponge City + Care Deficit", values: { care_labor: 50, care_transfer: 18, extract_rate: 0.25, sponge_buffer: 4.5, canopy_strength: 1.0, blue_strength: 1.0 } },
      { label: "Gray-Only & Extractive", values: { care_labor: 80, care_transfer: 12, extract_rate: 0.45, sponge_buffer: 0.0, canopy_strength: 0.4, blue_strength: 0.4 } },
      { label: "Care-Upheld Blue-Green", values: { care_labor: 50, care_transfer: 30, extract_rate: 0.18, sponge_buffer: 7.5, canopy_strength: 2.0, blue_strength: 1.8 } },
    ],
    controls: [
      { key: "care_labor", label: "Unweighed Care Labor L_care", min: 0, max: 120, step: 5 },
      { key: "care_transfer", label: "Care Transfer (Floor=25)", min: 5, max: 40, step: 1 },
      { key: "extract_rate", label: "Scalar Extraction Rate", min: 0.05, max: 0.50, step: 0.05 },
      { key: "sponge_buffer", label: "Sponge Retention Buffer", min: 0.0, max: 9.0, step: 0.5 },
      { key: "canopy_strength", label: "Green Canopy Coupling", min: 0.3, max: 2.5, step: 0.1 },
      { key: "blue_strength", label: "Blue Thermal Refuge Link", min: 0.3, max: 2.5, step: 0.1 },
    ],
  },
  ricci: {
    endpoint: "/api/ricci-curvature-defects",
    title: "Discrete Ricci Flow & Topological Defects",
    note: "Exact bipartite W1 Ollivier-Ricci curvature, 2-complex Forman-Ricci clearing-triangle lift, discrete Ricci flow bottleneck stretching, and soft-matter Poincare-Hopf defect conservation.",
    defaults: { bridge_weight: 1.0, lazy_alpha: 0.0, clearing_triangles: 2, flow_iters: 12 },
    presets: [
      { label: "Fragile Interbank Barbell", values: { bridge_weight: 1.0, lazy_alpha: 0.0, clearing_triangles: 2, flow_iters: 12 } },
      { label: "Full Clearing Triangles", values: { bridge_weight: 0.6, lazy_alpha: 0.25, clearing_triangles: 4, flow_iters: 16 } },
      { label: "High-Tension Bridge", values: { bridge_weight: 1.8, lazy_alpha: 0.0, clearing_triangles: 0, flow_iters: 18 } },
    ],
    controls: [
      { key: "bridge_weight", label: "Inter-Cluster Bridge Weight", min: 0.4, max: 2.4, step: 0.2 },
      { key: "lazy_alpha", label: "Lazy Walk Idleness alpha", min: 0.0, max: 0.6, step: 0.05 },
      { key: "clearing_triangles", label: "Clearing 2-Faces (0..4)", min: 0, max: 4, step: 1 },
      { key: "flow_iters", label: "Ricci Flow Iterations", min: 4, max: 20, step: 2 },
    ],
  },
  otgames: {
    endpoint: "/api/optimal-transport-games",
    title: "Spatial Optimal Transport & Open Games",
    note: "Log-domain Sinkhorn commuting equilibrium with Kantorovich land-rent duality, transit-upgrade savings, and compositional Open-Game supply-chain double marginalization & 2-delta stability.",
    defaults: { sinkhorn_eps: 0.04, rail_cost_cut: 0.80, demand_intercept: 15.0, marginal_cost: 3.0, reg_perturbation: 0.20 },
    presets: [
      { label: "Rapid Rail & Exact DM=4", values: { sinkhorn_eps: 0.04, rail_cost_cut: 0.80, demand_intercept: 15.0, marginal_cost: 3.0, reg_perturbation: 0.20 } },
      { label: "High Entropic Choice", values: { sinkhorn_eps: 0.25, rail_cost_cut: 0.50, demand_intercept: 18.0, marginal_cost: 3.0, reg_perturbation: 0.40 } },
      { label: "Deep Transit Upgrade", values: { sinkhorn_eps: 0.03, rail_cost_cut: 1.15, demand_intercept: 15.0, marginal_cost: 2.0, reg_perturbation: 0.15 } },
    ],
    controls: [
      { key: "sinkhorn_eps", label: "Entropic Scale epsilon", min: 0.02, max: 0.30, step: 0.02 },
      { key: "rail_cost_cut", label: "Outer-CBD Rail Cost Cut", min: 0.0, max: 1.2, step: 0.1 },
      { key: "demand_intercept", label: "Demand Intercept a", min: 12.0, max: 21.0, step: 1.0 },
      { key: "marginal_cost", label: "Marginal Cost c", min: 1.0, max: 5.0, step: 0.5 },
      { key: "reg_perturbation", label: "Regulatory Perturbation delta", min: 0.0, max: 0.8, step: 0.05 },
    ],
  },
  mfg: {
    endpoint: "/api/urban-spatial-mfg",
    title: "Urban Mean-Field Games & Disclinations",
    note: "Coupled backward HJB + forward FPK Potential Mean-Field Game separating monocentric agglomeration (gamma < 0) from polycentric congestion (gamma > 0), Maas W2 flow, and nematic +/-1/2 street defects.",
    defaults: { gamma_agg: -0.35, gamma_cong: 1.80, temperature: 0.22 },
    presets: [
      { label: "Strong Phase Separation", values: { gamma_agg: -0.35, gamma_cong: 1.80, temperature: 0.22 } },
      { label: "Extreme Congestion Sprawl", values: { gamma_agg: -0.25, gamma_cong: 3.50, temperature: 0.20 } },
      { label: "High Noise Temperature", values: { gamma_agg: -0.45, gamma_cong: 1.60, temperature: 0.55 } },
    ],
    controls: [
      { key: "gamma_agg", label: "Agglomeration gamma (<0)", min: -0.55, max: -0.05, step: 0.05 },
      { key: "gamma_cong", label: "Congestion gamma (>0)", min: 0.30, max: 3.80, step: 0.15 },
      { key: "temperature", label: "Choice Temperature tau", min: 0.12, max: 0.70, step: 0.04 },
    ],
  },
  keldysh: {
    endpoint: "/api/keldysh-bitemporal-civic",
    title: "Keldysh FDT, Petri Nets & Civic Justice",
    note: "Non-equilibrium Keldysh two-bath FDT violation, 2x2 Uhlmann-Jozsa fidelity & Bures metric, compositional Open Petri-Net permit conservation, trajectory-justice turn-taking, and dead-attractor escape.",
    defaults: { temp_speculative: 4.5, temp_fundamental: 1.0, omega0: 2.0, bloch_radius: 0.80, escape_impulse: 2.8, initial_permits: 12 },
    presets: [
      { label: "Speculative Bubble + Escaped", values: { temp_speculative: 4.5, temp_fundamental: 1.0, omega0: 2.0, bloch_radius: 0.80, escape_impulse: 2.8, initial_permits: 12 } },
      { label: "Efficient Eq + Trapped", values: { temp_speculative: 1.5, temp_fundamental: 1.5, omega0: 2.0, bloch_radius: 1.00, escape_impulse: 0.0, initial_permits: 16 } },
      { label: "Extreme Thermal Gradient", values: { temp_speculative: 7.5, temp_fundamental: 0.6, omega0: 2.5, bloch_radius: 0.40, escape_impulse: 3.4, initial_permits: 24 } },
    ],
    controls: [
      { key: "temp_speculative", label: "Speculative Bath T_hot", min: 0.6, max: 7.8, step: 0.2 },
      { key: "temp_fundamental", label: "Fundamental Bath T_cold", min: 0.6, max: 5.0, step: 0.2 },
      { key: "omega0", label: "Cycle Frequency omega_0", min: 1.0, max: 4.0, step: 0.2 },
      { key: "bloch_radius", label: "Regime Bloch Radius r_z", min: 0.0, max: 1.0, step: 0.05 },
      { key: "escape_impulse", label: "Civic Escape Impulse", min: 0.0, max: 4.0, step: 0.2 },
      { key: "initial_permits", label: "Initial Civic Permits", min: 4, max: 32, step: 2 },
    ],
  },
  tropical: {
    endpoint: "/api/tropical-auctions-ewl",
    title: "Tropical Product-Mix Auctions & EWL Quantum Games",
    note: "Baldwin-Klemperer tropical demand hypersurfaces, unimodularity certification, Walrasian multi-item clearing, and EWL quantum entanglement escape from classical social dilemmas.",
    defaults: { b0_val_a: 10.0, b1_val_b: 9.0, entanglement_frac: 1.0, pd_reward: 3.0 },
    presets: [
      { label: "Max Entanglement (Q,Q)", values: { b0_val_a: 10.0, b1_val_b: 9.0, entanglement_frac: 1.0, pd_reward: 3.0 } },
      { label: "Classical Dilemma (gamma=0)", values: { b0_val_a: 10.0, b1_val_b: 9.0, entanglement_frac: 0.0, pd_reward: 3.0 } },
      { label: "High-Value Product-Mix", values: { b0_val_a: 16.0, b1_val_b: 14.0, entanglement_frac: 1.0, pd_reward: 4.0 } },
    ],
    controls: [
      { key: "b0_val_a", label: "Bidder 0 Good-A Value", min: 6.0, max: 18.0, step: 1.0 },
      { key: "b1_val_b", label: "Bidder 1 Good-B Value", min: 6.0, max: 18.0, step: 1.0 },
      { key: "entanglement_frac", label: "Entanglement gamma / (pi/2)", min: 0.0, max: 1.0, step: 0.1 },
      { key: "pd_reward", label: "Cooperation Reward R", min: 2.0, max: 4.5, step: 0.25 },
    ],
  },
  metriplectic: {
    endpoint: "/api/metriplectic-macro-phs",
    title: "GENERIC Macro-Thermal Cycles & Crash Persistence",
    note: "Exact GENERIC reversible-irreversible degeneracy (L grad S = 0, M grad E = 0), Gonzalez energy conservation, open Port-Hamiltonian passivity, and financial correlation persistence collapse.",
    defaults: { depreciation_gamma: 0.45, fiscal_stimulus: 0.80, capital_stiffness: 1.50, panic_compression: 0.45 },
    presets: [
      { label: "Baseline GENERIC + Panic", values: { depreciation_gamma: 0.45, fiscal_stimulus: 0.80, capital_stiffness: 1.50, panic_compression: 0.45 } },
      { label: "High-Friction Macro", values: { depreciation_gamma: 1.00, fiscal_stimulus: 1.50, capital_stiffness: 2.20, panic_compression: 0.30 } },
      { label: "Mild Stress Market", values: { depreciation_gamma: 0.20, fiscal_stimulus: 0.40, capital_stiffness: 1.00, panic_compression: 0.80 } },
    ],
    controls: [
      { key: "depreciation_gamma", label: "Dissipation Rate gamma", min: 0.10, max: 1.10, step: 0.05 },
      { key: "fiscal_stimulus", label: "Fiscal Port Drive u", min: 0.20, max: 1.80, step: 0.10 },
      { key: "capital_stiffness", label: "Capital Stiffness k", min: 0.60, max: 2.60, step: 0.20 },
      { key: "panic_compression", label: "Panic Distance Compression", min: 0.25, max: 0.90, step: 0.05 },
    ],
  },
  metro: {
    endpoint: "/api/tropical-metro-energy",
    title: "Max-Plus Metro Synchronization & Urban PHS Grid",
    note: "Karp exact tropical eigenvalue minimum cycle headway, synchronized max-plus station timetable eigenvector, critical leg upgrade savings, and 3-vector urban electricity-heat Port-Hamiltonian passivity.",
    defaults: { leg_01: 3.0, leg_12: 5.0, leg_20: 4.0, upgrade_cut: 1.5, line_resistance: 0.25, solar_drive: 1.0 },
    presets: [
      { label: "Critical Leg Upgrade", values: { leg_01: 3.0, leg_12: 5.0, leg_20: 4.0, upgrade_cut: 1.5, line_resistance: 0.25, solar_drive: 1.0 } },
      { label: "Congested Metro Loop", values: { leg_01: 5.0, leg_12: 8.0, leg_20: 6.0, upgrade_cut: 3.0, line_resistance: 0.60, solar_drive: 1.8 } },
      { label: "Low-Loss High-Solar", values: { leg_01: 2.5, leg_12: 4.0, leg_20: 3.5, upgrade_cut: 1.0, line_resistance: 0.08, solar_drive: 2.2 } },
    ],
    controls: [
      { key: "leg_01", label: "Corridor Leg 0->1 (min)", min: 1.5, max: 7.0, step: 0.5 },
      { key: "leg_12", label: "Bottleneck Leg 1->2 (min)", min: 2.0, max: 9.0, step: 0.5 },
      { key: "leg_20", label: "Return Leg 2->0 (min)", min: 1.5, max: 7.0, step: 0.5 },
      { key: "upgrade_cut", label: "Leg 1->2 Upgrade Cut", min: 0.0, max: 3.5, step: 0.5 },
      { key: "line_resistance", label: "Grid Line Resistance R", min: 0.05, max: 0.85, step: 0.05 },
      { key: "solar_drive", label: "Diurnal Solar Drive", min: 0.2, max: 2.4, step: 0.2 },
    ],
  },
  persistent: {
    endpoint: "/api/persistent-urban-causal",
    title: "Persistent Hodge Resilience & Pearl do-Calculus",
    note: "Exact F_2 Vietoris-Rips persistence & Persistent 1-Hodge Laplacian Delta_1^{s,t} urban resilience, Pearl do(X) backdoor adjustment exposing Simpson's reversal, and Schreiber directed transfer entropy.",
    defaults: { damage_stretch: 1.85, true_policy_lift: 0.10, dense_treat_prob: 0.80, sparse_treat_prob: 0.20 },
    presets: [
      { label: "Simpson Reversal + Damage", values: { damage_stretch: 1.85, true_policy_lift: 0.10, dense_treat_prob: 0.80, sparse_treat_prob: 0.20 } },
      { label: "Randomized Experiment (No Bias)", values: { damage_stretch: 1.85, true_policy_lift: 0.10, dense_treat_prob: 0.50, sparse_treat_prob: 0.50 } },
      { label: "Severe Street Disruption", values: { damage_stretch: 2.75, true_policy_lift: 0.18, dense_treat_prob: 0.90, sparse_treat_prob: 0.10 } },
    ],
    controls: [
      { key: "damage_stretch", label: "Disaster Street Stretch", min: 1.15, max: 2.90, step: 0.15 },
      { key: "true_policy_lift", label: "True Stratum Policy Lift", min: 0.02, max: 0.24, step: 0.02 },
      { key: "dense_treat_prob", label: "Dense District P(X=1|Z=0)", min: 0.15, max: 0.95, step: 0.05 },
      { key: "sparse_treat_prob", label: "Sparse District P(X=1|Z=1)", min: 0.05, max: 0.85, step: 0.05 },
    ],
  },
  activeinf: {
    endpoint: "/api/active-inference-markets",
    title: "Amari Information Geometry & Active-Inference Markets",
    note: "Dually flat Legendre-Bregman KL identity, Generalized Pythagorean projection, exact Fisher-Rao geodesic distance, Variational Free Energy ELBO identity, and epistemic vs. pragmatic Expected Free Energy.",
    defaults: { prior_bull: 0.60, signal_lik_bull: 0.20, sensor_precision: 0.92 },
    presets: [
      { label: "High-Precision Research", values: { prior_bull: 0.60, signal_lik_bull: 0.20, sensor_precision: 0.92 } },
      { label: "Surprising Bear Signal", values: { prior_bull: 0.85, signal_lik_bull: 0.10, sensor_precision: 0.95 } },
      { label: "Noisy Market Signal", values: { prior_bull: 0.55, signal_lik_bull: 0.45, sensor_precision: 0.60 } },
    ],
    controls: [
      { key: "prior_bull", label: "Prior Regime Belief p(Bull)", min: 0.10, max: 0.90, step: 0.05 },
      { key: "signal_lik_bull", label: "Signal Likelihood p(o|Bull)", min: 0.10, max: 0.90, step: 0.05 },
      { key: "sensor_precision", label: "Research Sensor Precision", min: 0.55, max: 0.98, step: 0.03 },
    ],
  },
  tensorlqr: {
    endpoint: "/api/tensor-contagion-lqr",
    title: "Tensor-Network Credit Contagion & DARE Macro LQR",
    note: "Exact 1D Ising transfer-matrix credit contagion chain, MPS entanglement area law (Product S=0, GHZ S=ln 2), scalar golden-ratio DARE P=phi, and infinite-horizon Bellman LQR macro stabilization.",
    defaults: { coupling_J: 0.85, field_h: 0.25, instability_rate: 1.05, policy_penalty_R: 0.50 },
    presets: [
      { label: "Unstable Credit Cycle", values: { coupling_J: 0.85, field_h: 0.25, instability_rate: 1.05, policy_penalty_R: 0.50 } },
      { label: "High-Coupling Stress", values: { coupling_J: 1.50, field_h: 0.50, instability_rate: 1.18, policy_penalty_R: 0.30 } },
      { label: "Mild Decoupled Banks", values: { coupling_J: 0.30, field_h: 0.05, instability_rate: 0.98, policy_penalty_R: 1.50 } },
    ],
    controls: [
      { key: "coupling_J", label: "Interbank Coupling J", min: 0.15, max: 1.80, step: 0.15 },
      { key: "field_h", label: "Macro Liquidity Field h", min: -0.80, max: 0.80, step: 0.10 },
      { key: "instability_rate", label: "Open-Loop Growth Rate", min: 0.95, max: 1.22, step: 0.03 },
      { key: "policy_penalty_R", label: "Control Cost Weight R", min: 0.10, max: 2.50, step: 0.20 },
    ],
  },
  operadic: {
    endpoint: "/api/operadic-urban-governance",
    title: "Operadic Urban VCG Budgeting & Social-Choice Hodge",
    note: "Compositional VCG neighborhood budgets preserving global DSIC & non-negative Clarke revenue, contrasted with K_3 Condorcet Hodge curl (100%) vs. Black's single-peaked median-voter escape.",
    defaults: { plaza_cost: 10.0, greenway_cost: 12.0, transit_cost: 18.0 },
    presets: [
      { label: "2 of 3 Projects Funded", values: { plaza_cost: 10.0, greenway_cost: 12.0, transit_cost: 18.0 } },
      { label: "All 3 Funded (Lower Cost)", values: { plaza_cost: 8.0, greenway_cost: 10.0, transit_cost: 10.0 } },
      { label: "Tight Civic Budget", values: { plaza_cost: 14.0, greenway_cost: 16.0, transit_cost: 20.0 } },
    ],
    controls: [
      { key: "plaza_cost", label: "Plaza Cost (Vals=15)", min: 6.0, max: 18.0, step: 1.0 },
      { key: "greenway_cost", label: "Greenway Cost (Vals=15)", min: 6.0, max: 18.0, step: 1.0 },
      { key: "transit_cost", label: "Transit Cost (Vals=12)", min: 6.0, max: 22.0, step: 1.0 },
    ],
  },
  citylqr: {
    endpoint: "/api/active-inference-city",
    title: "Adaptive Active-Inference City & Heat-Congestion LQR",
    note: "Neighborhood Markov-blanket Fisher-Rao belief adaptation and epistemic urban sensing coupled with infinite-horizon DARE optimal stabilization of congestion and urban heat-island anomalies.",
    defaults: { sensor_precision: 0.90, urban_heat_growth: 1.04, control_cost_R: 0.40 },
    presets: [
      { label: "Heat-Island Growth + Smart", values: { sensor_precision: 0.90, urban_heat_growth: 1.04, control_cost_R: 0.40 } },
      { label: "Severe Heat Growth", values: { sensor_precision: 0.96, urban_heat_growth: 1.15, control_cost_R: 0.20 } },
      { label: "Expensive Mitigation", values: { sensor_precision: 0.75, urban_heat_growth: 1.02, control_cost_R: 1.80 } },
    ],
    controls: [
      { key: "sensor_precision", label: "Civic Sensor Precision", min: 0.55, max: 0.98, step: 0.03 },
      { key: "urban_heat_growth", label: "Heat Anomaly Growth Rate", min: 0.95, max: 1.18, step: 0.03 },
      { key: "control_cost_R", label: "Mitigation Effort Cost R", min: 0.10, max: 2.00, step: 0.15 },
    ],
  },
  goodwin: {
    endpoint: "/api/symplectic-goodwin-rg",
    title: "Symplectic Goodwin Macro Cycles & Wilson-Kadanoff RG",
    note: "4th-order Yoshida symplectic integration of Darboux-log Goodwin wage-employment orbits preserving det(DF)=1 and bounded shadow Hamiltonian vs. Euler blowup, coupled with cusp leverage hysteresis and Wilson-Fisher scaling.",
    defaults: { alpha: 1.0, beta: 1.5, dt: 0.06, leverage_coupling: 2.5, effective_dim: 3.0 },
    presets: [
      { label: "Canonical 3D Goodwin+Cusp", values: { alpha: 1.0, beta: 1.5, dt: 0.06, leverage_coupling: 2.5, effective_dim: 3.0 } },
      { label: "Deep Leverage Hysteresis", values: { alpha: 1.2, beta: 1.6, dt: 0.08, leverage_coupling: 3.4, effective_dim: 2.8 } },
      { label: "Near-Gaussian 3.6D", values: { alpha: 0.9, beta: 1.4, dt: 0.05, leverage_coupling: 1.8, effective_dim: 3.6 } },
    ],
    controls: [
      { key: "alpha", label: "Employment Growth alpha", min: 0.5, max: 2.0, step: 0.1 },
      { key: "beta", label: "Wage Drag beta", min: 0.8, max: 2.5, step: 0.1 },
      { key: "dt", label: "Symplectic Step dt", min: 0.02, max: 0.10, step: 0.01 },
      { key: "leverage_coupling", label: "Credit Leverage Coupling", min: 1.4, max: 3.6, step: 0.2 },
      { key: "effective_dim", label: "Wilson-Fisher Dim d", min: 2.4, max: 3.7, step: 0.1 },
    ],
  },
  toposecon: {
    endpoint: "/api/topos-institutions",
    title: "Regulatory Heyting Topos & Coalgebraic Bisimulation",
    note: "4-zone cross-border regulatory open-set Heyting algebra failing classical Excluded Middle, repaired by Lawvere-Tierney double-negation & treaty modalities, paired with 6->3 institutional bisimulation quotient.",
    defaults: { enforcement_drift: 0.20, discount: 0.85 },
    presets: [
      { label: "Cross-Border Drift 0.20", values: { enforcement_drift: 0.20, discount: 0.85 } },
      { label: "Exact Harmonized (0.00)", values: { enforcement_drift: 0.00, discount: 0.85 } },
      { label: "High Divergence (0.35)", values: { enforcement_drift: 0.35, discount: 0.90 } },
    ],
    controls: [
      { key: "enforcement_drift", label: "Enforcement Drift delta", min: 0.0, max: 0.40, step: 0.02 },
      { key: "discount", label: "Kantorovich Discount gamma", min: 0.50, max: 0.95, step: 0.05 },
    ],
  },
  urbanscale: {
    endpoint: "/api/urban-scaling-catastrophe",
    title: "Bettencourt-West Urban Scaling & Transit Hysteresis",
    note: "Exact superlinear innovation (7/6) and sublinear infrastructure (5/6) allometric exponents obeying beta_sup + beta_sub = 2, coupled with car-dependency cusp hysteresis and symplectic land-rent cycles.",
    defaults: { fractal_H: 1.0, sprawl_strength: 1.5, rent_dt: 0.05 },
    presets: [
      { label: "Planar Street H=1 (7/6, 5/6)", values: { fractal_H: 1.0, sprawl_strength: 1.5, rent_dt: 0.05 } },
      { label: "High Sprawl Lock-In", values: { fractal_H: 1.2, sprawl_strength: 2.6, rent_dt: 0.05 } },
      { label: "Compact Walkable Core", values: { fractal_H: 0.8, sprawl_strength: 0.7, rent_dt: 0.04 } },
    ],
    controls: [
      { key: "fractal_H", label: "Fractal Access Dim H", min: 0.5, max: 1.8, step: 0.1 },
      { key: "sprawl_strength", label: "Sprawl Lock-In |a|", min: 0.5, max: 2.8, step: 0.1 },
      { key: "rent_dt", label: "Land-Rent Step dt", min: 0.02, max: 0.09, step: 0.01 },
    ],
  },
  zoning: {
    endpoint: "/api/urban-topos-coalgebra",
    title: "Urban Zoning Heyting Topos & RP10 Street Coalgebra",
    note: "Intuitionistic multi-layer zoning overlays breaking classical Boolean boundaries alongside Lawvere-Tierney sheafification and coinductive diurnal street bisimulation & Hankel RP10 Inf->Fin compression.",
    defaults: { street_perturbation: 0.15, diurnal_amp: 1.0 },
    presets: [
      { label: "Mixed-Use Block + Diurnal", values: { street_perturbation: 0.15, diurnal_amp: 1.0 } },
      { label: "Exact Diurnal Symmetry", values: { street_perturbation: 0.00, diurnal_amp: 1.5 } },
      { label: "High Street Disruption", values: { street_perturbation: 0.30, diurnal_amp: 2.0 } },
    ],
    controls: [
      { key: "street_perturbation", label: "Street Perturbation eps", min: 0.0, max: 0.35, step: 0.05 },
      { key: "diurnal_amp", label: "Diurnal Pedestrian Amp", min: 0.5, max: 2.5, step: 0.25 },
    ],
  },
  cyberprice: {
    endpoint: "/api/cybernetic-pricing-fitness",
    title: "Categorical Cybernetic Pricing & Economic Fitness",
    note: "Parameterized actegory optics & Bellman value iteration (Capucci-Hedges 2024-2026) auditing Bertrand algorithmic pricing collusion Delta vs. nonlinear Tacchella-Pietronero trade fitness-complexity.",
    defaults: { demand_intercept: 12.0, unit_cost: 2.0, subst_d: 0.50, collusion_weight: 0.40, discount_gamma: 0.80 },
    presets: [
      { label: "Partial Algorithmic Collusion", values: { demand_intercept: 12.0, unit_cost: 2.0, subst_d: 0.50, collusion_weight: 0.40, discount_gamma: 0.80 } },
      { label: "Competitive Nash (lam=0)", values: { demand_intercept: 12.0, unit_cost: 2.0, subst_d: 0.50, collusion_weight: 0.00, discount_gamma: 0.80 } },
      { label: "Full Cartel Monopoly (lam=1)", values: { demand_intercept: 12.0, unit_cost: 2.0, subst_d: 0.50, collusion_weight: 1.00, discount_gamma: 0.85 } },
    ],
    controls: [
      { key: "demand_intercept", label: "Demand Intercept a", min: 8.0, max: 20.0, step: 1.0 },
      { key: "subst_d", label: "Product Substitutability d", min: 0.15, max: 0.80, step: 0.05 },
      { key: "collusion_weight", label: "Algorithmic Collusion lam", min: 0.00, max: 1.00, step: 0.05 },
      { key: "discount_gamma", label: "Bellman Discount gamma", min: 0.50, max: 0.90, step: 0.05 },
    ],
  },
  housekeep: {
    endpoint: "/api/housekeeping-markets",
    title: "Geometric Excess-Housekeeping & Interbank Dirac",
    note: "Yoshimura-Ito (2023-2025) orthogonal Onsager-Hodge decomposition Sigma_tot = Sigma_ex + Sigma_hk with discrete Wasserstein speed limit, paired with massive Topological Dirac interbank sync.",
    defaults: { payment_drive: 3.0, liquidity_skew: 0.60, dirac_mass: 0.50, bank_coupling: 2.50 },
    presets: [
      { label: "Driven Clearing + Skew", values: { payment_drive: 3.0, liquidity_skew: 0.60, dirac_mass: 0.50, bank_coupling: 2.50 } },
      { label: "High Payment Velocity", values: { payment_drive: 5.0, liquidity_skew: 0.72, dirac_mass: 0.80, bank_coupling: 3.50 } },
      { label: "Near-Steady Ring (0.35)", values: { payment_drive: 3.0, liquidity_skew: 0.35, dirac_mass: 0.40, bank_coupling: 2.00 } },
    ],
    controls: [
      { key: "payment_drive", label: "Clearing Cycle Drive k+", min: 1.4, max: 5.5, step: 0.2 },
      { key: "liquidity_skew", label: "Liquidity Imbalance Skew", min: 0.35, max: 0.78, step: 0.03 },
      { key: "dirac_mass", label: "Topological Dirac Mass m", min: 0.1, max: 1.5, step: 0.1 },
      { key: "bank_coupling", label: "Dirac-Kuramoto Coupling", min: 1.0, max: 4.5, step: 0.25 },
    ],
  },
  diraccity: {
    endpoint: "/api/dirac-urban-sync",
    title: "Higher-Order Urban Dirac Sync & Commuter Speed Limit",
    note: "Bianconi-Carletti-Zaid (2024-2026) massive Topological Dirac synchronization across coupled plaza nodes and arterial corridor edges, paired with commuter geometric excess-housekeeping dissipation.",
    defaults: { dirac_mass: 0.60, sync_coupling: 2.50, rush_hour_drive: 3.50, cbd_concentration: 0.65 },
    presets: [
      { label: "Metro Peak Sync + Rush", values: { dirac_mass: 0.60, sync_coupling: 2.50, rush_hour_drive: 3.50, cbd_concentration: 0.65 } },
      { label: "Strong Corridor Lock-In", values: { dirac_mass: 1.00, sync_coupling: 4.00, rush_hour_drive: 4.50, cbd_concentration: 0.72 } },
      { label: "Weak Coupling Rhythm", values: { dirac_mass: 0.30, sync_coupling: 1.20, rush_hour_drive: 2.20, cbd_concentration: 0.50 } },
    ],
    controls: [
      { key: "dirac_mass", label: "Metro Dirac Mass m", min: 0.1, max: 1.5, step: 0.1 },
      { key: "sync_coupling", label: "Plaza-Corridor Coupling", min: 0.8, max: 4.5, step: 0.2 },
      { key: "rush_hour_drive", label: "Rush-Hour Loop Drive", min: 1.5, max: 5.5, step: 0.25 },
      { key: "cbd_concentration", label: "CBD Peak Share", min: 0.38, max: 0.78, step: 0.03 },
    ],
  },
  cityfit: {
    endpoint: "/api/urban-fitness-optics",
    title: "Urban Capability Fitness & Bellman Optic Tolling",
    note: "Amalgamates nonlinear Tacchella-Pietronero metropolitan capability fitness-complexity (NODF nestedness) with categorical Bellman optic value iteration for dynamic urban congestion tolling.",
    defaults: { discount_gamma: 0.85, freeflow_reward: 4.0, congested_reward: 1.0 },
    presets: [
      { label: "Canonical 4-Tier Metro", values: { discount_gamma: 0.85, freeflow_reward: 4.0, congested_reward: 1.0 } },
      { label: "High Free-Flow Value", values: { discount_gamma: 0.90, freeflow_reward: 6.5, congested_reward: 0.8 } },
      { label: "Short Planning Horizon", values: { discount_gamma: 0.60, freeflow_reward: 3.5, congested_reward: 1.2 } },
    ],
    controls: [
      { key: "discount_gamma", label: "Planner Discount gamma", min: 0.45, max: 0.90, step: 0.05 },
      { key: "freeflow_reward", label: "Free-Flow Regime Reward", min: 2.5, max: 7.5, step: 0.5 },
      { key: "congested_reward", label: "Congested Baseline Reward", min: 0.4, max: 1.6, step: 0.2 },
    ],
  },
  aumann: {
    endpoint: "/api/aumann-sheaf-markets",
    title: "Aumann Common-Knowledge Markets, Sheaf H^0/H^1 & Koopman",
    note: "Aumann (1976) no-trade agreement under common priors vs heterogeneous speculative divergence, cellular sheaf consensus obstruction (dim H^0 = 0 on twisted ring), and exact finite-dimensional Koopman EDMD.",
    defaults: { event_weight_w: 0.20, hetero_shift: 0.15, koopman_alpha: 0.85, koopman_beta: 0.60 },
    presets: [
      { label: "Aumann + Twisted Sheaf", values: { event_weight_w: 0.20, hetero_shift: 0.15, koopman_alpha: 0.85, koopman_beta: 0.60 } },
      { label: "Zero Speculation (Common)", values: { event_weight_w: 0.25, hetero_shift: 0.00, koopman_alpha: 0.80, koopman_beta: 0.55 } },
      { label: "High Prior Divergence", values: { event_weight_w: 0.18, hetero_shift: 0.24, koopman_alpha: 0.92, koopman_beta: 0.70 } },
    ],
    controls: [
      { key: "event_weight_w", label: "Common Prior Event Weight w", min: 0.08, max: 0.42, step: 0.02 },
      { key: "hetero_shift", label: "Heterogeneous Prior Shift", min: 0.00, max: 0.24, step: 0.02 },
      { key: "koopman_alpha", label: "Koopman Eigenvalue alpha", min: 0.40, max: 0.94, step: 0.04 },
      { key: "koopman_beta", label: "Koopman Eigenvalue beta", min: 0.30, max: 0.90, step: 0.05 },
    ],
  },
  ramanujan: {
    endpoint: "/api/ramanujan-expanders-mdl",
    title: "Ihara Graph Zeta, Ramanujan Expanders & Market MDL",
    note: "Exact Bass-Hashimoto Ihara zeta function verifying Ramanujan optimal shock-mixing spectral expansion on K_4, paired with LZ76 algorithmic complexity, KT minimax coding regret, and Rissanen MDL model recovery.",
    defaults: { zeta_u: 0.25, mdl_noise: 0.08, kt_hits: 32 },
    presets: [
      { label: "K4 Ramanujan + MDL d*=2", values: { zeta_u: 0.25, mdl_noise: 0.08, kt_hits: 32 } },
      { label: "High-Noise MDL Test", values: { zeta_u: 0.35, mdl_noise: 0.18, kt_hits: 48 } },
      { label: "Low-u Zeta Regime", values: { zeta_u: 0.12, mdl_noise: 0.04, kt_hits: 16 } },
    ],
    controls: [
      { key: "zeta_u", label: "Ihara Zeta Parameter u", min: 0.05, max: 0.45, step: 0.05 },
      { key: "mdl_noise", label: "Signal Noise Amplitude", min: 0.02, max: 0.22, step: 0.02 },
      { key: "kt_hits", label: "KT Positive Hits (of 64)", min: 8, max: 56, step: 4 },
    ],
  },
  koopcity: {
    endpoint: "/api/urban-koopman-quantum",
    title: "Urban Metastable Commuting Basins & Quantum-Walk Plazas",
    note: "Perron-Frobenius almost-invariant metropolitan sub-regions (exact lambda_2 = 1 - 2*eps, coherence 1 - eps) coupled with exact Koopman lifting and unitary CTQW periodic revival vs classical diffusion on K_4.",
    defaults: { bridge_eps: 0.05, intra_mix: 0.35, koopman_alpha: 0.85, koopman_beta: 0.60 },
    presets: [
      { label: "Metastable Basins (eps=0.05)", values: { bridge_eps: 0.05, intra_mix: 0.35, koopman_alpha: 0.85, koopman_beta: 0.60 } },
      { label: "Tightly Isolated Suburbs", values: { bridge_eps: 0.02, intra_mix: 0.40, koopman_alpha: 0.88, koopman_beta: 0.65 } },
      { label: "Well-Mixed Bridges", values: { bridge_eps: 0.18, intra_mix: 0.30, koopman_alpha: 0.80, koopman_beta: 0.50 } },
    ],
    controls: [
      { key: "bridge_eps", label: "Inter-Basin Leakage eps", min: 0.02, max: 0.22, step: 0.02 },
      { key: "intra_mix", label: "Intra-Basin Mixing m", min: 0.15, max: 0.45, step: 0.05 },
      { key: "koopman_alpha", label: "Urban Koopman alpha", min: 0.40, max: 0.94, step: 0.04 },
      { key: "koopman_beta", label: "Urban Koopman beta", min: 0.30, max: 0.90, step: 0.05 },
    ],
  },
  civicmdl: {
    endpoint: "/api/epistemic-civic-mdl",
    title: "Civic Deliberation Sheaf & Urban Morphology LZ76/MDL",
    note: "Aumann public deliberation agreement and sheaf H^0/H^1 coalition frustration paired with exact Lempel-Ziv 76 urban morphology complexity ordering (Grid < Rhythmic < Organic) and Rissanen MDL selection.",
    defaults: { prior_w: 0.25, polarization_shift: 0.15, mdl_noise: 0.08 },
    presets: [
      { label: "Polarized Cycle + Morph LZ76", values: { prior_w: 0.25, polarization_shift: 0.15, mdl_noise: 0.08 } },
      { label: "Consensus Prior (Shift=0)", values: { prior_w: 0.30, polarization_shift: 0.00, mdl_noise: 0.06 } },
      { label: "High Civic Polarization", values: { prior_w: 0.20, polarization_shift: 0.20, mdl_noise: 0.14 } },
    ],
    controls: [
      { key: "prior_w", label: "Civic Prior Event Weight w", min: 0.08, max: 0.42, step: 0.02 },
      { key: "polarization_shift", label: "Prior Polarization Shift", min: 0.00, max: 0.20, step: 0.02 },
      { key: "mdl_noise", label: "Morphology Noise Amp", min: 0.02, max: 0.22, step: 0.02 },
    ],
  },
  sigrmt: {
    endpoint: "/api/signature-rmt-markets",
    title: "Rough-Path Lead-Lag Signatures & Marchenko-Pastur / BBP RMT",
    note: "Level-2 truncated rough-path signatures certifying exact Chen concatenation, shuffle product, reparametrization invariance, and antisymmetric Levy lead-lag area alongside Voiculescu free cumulants and BBP systemic outlier detachment.",
    defaults: { phase_lag_rad: 1.05, aspect_ratio_q: 0.25, spike_theta: 1.10 },
    presets: [
      { label: "Supercritical BBP + Lead-Lag", values: { phase_lag_rad: 1.05, aspect_ratio_q: 0.25, spike_theta: 1.10 } },
      { label: "Subcritical Noise Bulk", values: { phase_lag_rad: 0.50, aspect_ratio_q: 0.36, spike_theta: 0.40 } },
      { label: "Reversed Lead-Lag Crisis", values: { phase_lag_rad: -1.57, aspect_ratio_q: 0.40, spike_theta: 1.80 } },
    ],
    controls: [
      { key: "phase_lag_rad", label: "Market Phase Lag (rad)", min: -2.80, max: 2.80, step: 0.15 },
      { key: "aspect_ratio_q", label: "RMT Aspect Ratio q = N/T", min: 0.10, max: 0.80, step: 0.05 },
      { key: "spike_theta", label: "Systemic Factor Spike theta", min: 0.10, max: 2.40, step: 0.10 },
    ],
  },
  lorauct: {
    endpoint: "/api/lorentzian-auctions",
    title: "Lorentzian Polynomial Auctions & Cole-Hopf Liquidity Shocks",
    note: "Branden-Huh / Ardila-Mantilla Lorentzian Hessian signature (+,-,...,-) certifying M^natural-concave Gross-Substitutes auctions vs complementarity failure, coupled with exact Cole-Hopf Rankine-Hugoniot order-book shocks.",
    defaults: { pair_synergy: 2.50, inverse_temp_beta: 1.00, shock_viscosity: 0.18 },
    presets: [
      { label: "GS vs Complementarity + Shock", values: { pair_synergy: 2.50, inverse_temp_beta: 1.00, shock_viscosity: 0.18 } },
      { label: "Zero Synergy (Lorentzian)", values: { pair_synergy: 0.00, inverse_temp_beta: 1.00, shock_viscosity: 0.15 } },
      { label: "Sharp Liquidity Shock", values: { pair_synergy: 3.20, inverse_temp_beta: 1.25, shock_viscosity: 0.08 } },
    ],
    controls: [
      { key: "pair_synergy", label: "Complementary Pair Synergy", min: 0.00, max: 3.60, step: 0.20 },
      { key: "inverse_temp_beta", label: "Generating Inv-Temp beta", min: 0.40, max: 1.80, step: 0.10 },
      { key: "shock_viscosity", label: "Order-Book Viscosity nu", min: 0.06, max: 0.40, step: 0.02 },
    ],
  },
  kpzcity: {
    endpoint: "/api/kpz-urban-fronts",
    title: "Cole-Hopf KPZ Urban Traffic Fronts & Sensor BBP Filtering",
    note: "Exact spectral Cole-Hopf linearization of nonlinear viscous Burgers/KPZ arterial congestion fronts converging to tropical Hopf-Lax inviscid limits, paired with exact 1D KPZ Galilean exponents and urban sensor BBP event detection.",
    defaults: { viscosity: 0.12, wave_amp: 0.60, event_spike_theta: 1.20 },
    presets: [
      { label: "Post-Breaking Urban Shock", values: { viscosity: 0.12, wave_amp: 0.60, event_spike_theta: 1.20 } },
      { label: "Sharp Near-Inviscid Front", values: { viscosity: 0.06, wave_amp: 0.75, event_spike_theta: 1.60 } },
      { label: "Diffusive Smooth Flow", values: { viscosity: 0.32, wave_amp: 0.45, event_spike_theta: 0.45 } },
    ],
    controls: [
      { key: "viscosity", label: "Traffic Viscosity nu", min: 0.05, max: 0.40, step: 0.01 },
      { key: "wave_amp", label: "Initial Wave Amplitude", min: 0.25, max: 0.90, step: 0.05 },
      { key: "event_spike_theta", label: "IoT Event Spike theta", min: 0.15, max: 2.20, step: 0.15 },
    ],
  },
  sigcurb: {
    endpoint: "/api/signature-mobility-matroids",
    title: "Commuter Rough-Path Signatures & Lorentzian Curb Matroids",
    note: "Reparametrization-invariant level-2 trajectory signature and signed Levy loop circulation area on diurnal urban commutes, paired with Lorentzian Gross-Substitutes curb-space matroid allocation vs complementary bundling.",
    defaults: { loop_aspect: 0.80, curb_bundle_synergy: 2.20, inverse_temp_beta: 1.00 },
    presets: [
      { label: "Elliptical Commute + Curb GS", values: { loop_aspect: 0.80, curb_bundle_synergy: 2.20, inverse_temp_beta: 1.00 } },
      { label: "Wide Loop + Additive Curb", values: { loop_aspect: 1.40, curb_bundle_synergy: 0.00, inverse_temp_beta: 1.00 } },
      { label: "Strong Curb Bundling Failure", values: { loop_aspect: 0.50, curb_bundle_synergy: 3.20, inverse_temp_beta: 1.20 } },
    ],
    controls: [
      { key: "loop_aspect", label: "Commute Loop Aspect Ratio", min: 0.20, max: 1.60, step: 0.10 },
      { key: "curb_bundle_synergy", label: "Curb Bundle Synergy", min: 0.00, max: 3.40, step: 0.20 },
      { key: "inverse_temp_beta", label: "Matroid Inv-Temp beta", min: 0.40, max: 1.80, step: 0.10 },
    ],
  },
  nhskin: {
    endpoint: "/api/non-hermitian-supply-chains",
    title: "Non-Hermitian Supply-Chain Skin Effect & Schrodinger Liquidity Bridge",
    note: "Hatano-Nelson asymmetric transport certifying bulk-boundary spectral winding and exponential skin localization alongside PT-symmetric exceptional points and exact minimum-KL Graph Schrodinger Bridges.",
    defaults: { t_forward: 1.80, t_backward: 0.60, pt_gain_loss: 0.60 },
    presets: [
      { label: "Asymmetric Skin + Bridge", values: { t_forward: 1.80, t_backward: 0.60, pt_gain_loss: 0.60 } },
      { label: "Reciprocal Limit (W=0)", values: { t_forward: 1.20, t_backward: 1.20, pt_gain_loss: 1.00 } },
      { label: "PT Broken + Strong Skin", values: { t_forward: 2.40, t_backward: 0.50, pt_gain_loss: 1.35 } },
    ],
    controls: [
      { key: "t_forward", label: "Forward Hopping t_R", min: 0.40, max: 2.60, step: 0.10 },
      { key: "t_backward", label: "Backward Hopping t_L", min: 0.40, max: 2.60, step: 0.10 },
      { key: "pt_gain_loss", label: "PT Gain-Loss gamma", min: 0.10, max: 1.60, step: 0.10 },
    ],
  },
  simplicial: {
    endpoint: "/api/simplicial-systemic-contagion",
    title: "Simplicial Explosive Contagion, Condorcet w_1 & Market GW Vulnerability",
    note: "Higher-order 2-simplex group contagion displaying discontinuous first-order saddle-node hysteresis below the pairwise threshold, non-orientable Condorcet preference surfaces (w_1=1), and coordinate-free GW_2 network distortion.",
    defaults: { beta1: 0.75, beta2: 4.00, mu: 1.00 },
    presets: [
      { label: "Explosive Bistable Crisis", values: { beta1: 0.75, beta2: 4.00, mu: 1.00 } },
      { label: "Continuous 2nd-Order SIS", values: { beta1: 0.85, beta2: 0.60, mu: 1.00 } },
      { label: "Extreme Group Synergy", values: { beta1: 0.50, beta2: 5.50, mu: 1.00 } },
    ],
    controls: [
      { key: "beta1", label: "Pairwise Rate beta_1", min: 0.20, max: 1.50, step: 0.05 },
      { key: "beta2", label: "2-Simplex Group beta_2", min: 0.40, max: 5.60, step: 0.20 },
      { key: "mu", label: "Recovery Rate mu", min: 0.60, max: 1.60, step: 0.10 },
    ],
  },
  sbcity: {
    endpoint: "/api/schrodinger-urban-flows",
    title: "Dynamic Urban Graph Schrodinger Flows & One-Way Arterial Skin",
    note: "Chapman-Kolmogorov minimum-KL Graph Schrodinger Bridge interpolating urban mobility densities from suburbs to CBD paired with Hatano-Nelson one-way arterial boundary piling.",
    defaults: { diffusion_alpha: 0.40, cbd_target_share: 0.65, outbound_flow: 1.60 },
    presets: [
      { label: "Morning CBD Rush Bridge", values: { diffusion_alpha: 0.40, cbd_target_share: 0.65, outbound_flow: 1.60 } },
      { label: "High Diffusion Mixing", values: { diffusion_alpha: 0.75, cbd_target_share: 0.55, outbound_flow: 1.40 } },
      { label: "Extreme One-Way Arterial", values: { diffusion_alpha: 0.35, cbd_target_share: 0.78, outbound_flow: 2.30 } },
    ],
    controls: [
      { key: "diffusion_alpha", label: "Markov Diffusion alpha", min: 0.20, max: 0.80, step: 0.05 },
      { key: "cbd_target_share", label: "Target CBD Share", min: 0.30, max: 0.82, step: 0.04 },
      { key: "outbound_flow", label: "Outbound Arterial Flow", min: 0.50, max: 2.50, step: 0.10 },
    ],
  },
  gromov: {
    endpoint: "/api/gromov-transit-geometry",
    title: "Gromov Urban Transit Hyperbolicity, GW Criticality & Simplicial Adoption",
    note: "Exact 4-point Gromov delta-hyperbolicity (trees delta=0 vs rings delta=1), coordinate-free GW_2 link-cut vulnerability, and higher-order simplicial neighborhood green-technology tipping.",
    defaults: { peer_beta1: 0.70, group_beta2: 3.60 },
    presets: [
      { label: "Explosive Green Tipping", values: { peer_beta1: 0.70, group_beta2: 3.60 } },
      { label: "Sub-Critical Continuous", values: { peer_beta1: 0.80, group_beta2: 0.80 } },
      { label: "Deep Bistable Regime", values: { peer_beta1: 0.45, group_beta2: 4.80 } },
    ],
    controls: [
      { key: "peer_beta1", label: "Peer Contagion beta_1", min: 0.20, max: 1.40, step: 0.05 },
      { key: "group_beta2", label: "Group Reinforcement beta_2", min: 0.60, max: 5.20, step: 0.20 },
    ],
  },
  gift: {
    title: "41. Gift Generative Diplomacy & Huang Fading Test",
    note: "Runs Huang's Operational Fading Test (g -> 0) separating genuine self-reproducing gift diplomacy from Trojan-horse dependency, quantifies irreversible commodification crowding-out hysteresis, and certifies anti-cloning invariance & the Section 3.6 refusal firewall.",
    endpoint: "/api/gift-generative-diplomacy",
    defaults: { external_g: 0.30, t_fade: 6.0, c_shock: 0.55, sybil_clones: 5 },
    presets: [
      { label: "Genuine Gift & Shock", values: { external_g: 0.30, t_fade: 6.0, c_shock: 0.55, sybil_clones: 5 } },
      { label: "Deep Commodification", values: { external_g: 0.36, t_fade: 7.0, c_shock: 0.85, sybil_clones: 10 } },
    ],
    controls: [
      { key: "external_g", label: "Scaffolding Gift Flux g", min: 0.10, max: 0.60, step: 0.02 },
      { key: "t_fade", label: "Fading Cutoff Time t_fade", min: 3.0, max: 10.0, step: 0.5 },
      { key: "c_shock", label: "Commodification Shock c", min: 0.20, max: 1.00, step: 0.05 },
      { key: "sybil_clones", label: "Sybil Clone Count k", min: 1, max: 16, step: 1 },
    ],
  },
  urbgen: {
    title: "42. Urban Generative Wealth, Sorites Veto & Reserves",
    note: "Audits multi-stratum equivalence capture p_dom >= 1 - eps/Delta, baseline-anchored Sorites cumulative veto, Hill-2 participation scaffolding s_crit, land-conserving protected reserves (g_1 + g_2 <= 1), and exhaustive 210/210 mod-210 urban cadaster CRT.",
    endpoint: "/api/generative-wealth-design",
    defaults: { p_dom: 0.85, epsilon: 0.10, delta_non_dom: 0.50, reserve_floor: 0.25 },
    presets: [
      { label: "Equivalence Capture", values: { p_dom: 0.85, epsilon: 0.10, delta_non_dom: 0.50, reserve_floor: 0.25 } },
      { label: "Strong Reserve Floor", values: { p_dom: 0.88, epsilon: 0.08, delta_non_dom: 0.60, reserve_floor: 0.35 } },
    ],
    controls: [
      { key: "p_dom", label: "Dominant Stratum Share p_dom", min: 0.50, max: 0.95, step: 0.01 },
      { key: "epsilon", label: "Tolerance epsilon", min: 0.04, max: 0.24, step: 0.02 },
      { key: "delta_non_dom", label: "Minority Harm Delta", min: 0.20, max: 0.90, step: 0.05 },
      { key: "reserve_floor", label: "Protected Reserve Floor R", min: 0.10, max: 0.40, step: 0.05 },
    ],
  },
  tomo: {
    title: "43. Four-Formalism Market Tomography & Dual-Place ATF",
    note: "Verifies exact Boolean Mobius 2-simplex recovery (h_i, J_ij, K_012), 4-quadrature non-negative classical tomography of U(1) FX holonomy, rank-1 spectral trace-probe reconstruction of 4x4 Hermitian H=K+iA, 2-adic LTE valuation, mod-210 CRT, and F_p rank-probe defect detection.",
    endpoint: "/api/four-formalism-market-tomography",
    defaults: { k012_systemic: 0.75, fx_holonomy_total: 1.65, clearing_flux: 1.75, lte_exp_n: 8 },
    presets: [
      { label: "Full 4-Formalism Audit", values: { k012_systemic: 0.75, fx_holonomy_total: 1.65, clearing_flux: 1.75, lte_exp_n: 8 } },
      { label: "Deep 2-Adic Tower (n=16)", values: { k012_systemic: 1.10, fx_holonomy_total: 2.10, clearing_flux: 2.25, lte_exp_n: 16 } },
    ],
    controls: [
      { key: "k012_systemic", label: "3-Asset Coupling K_012", min: -1.50, max: 1.50, step: 0.05 },
      { key: "fx_holonomy_total", label: "FX Loop Holonomy (rad)", min: -2.50, max: 2.50, step: 0.05 },
      { key: "clearing_flux", label: "Clearing Gauge Flux (rad)", min: -2.50, max: 2.50, step: 0.05 },
      { key: "lte_exp_n", label: "2-Adic LTE Exponent n", min: 2, max: 16, step: 2 },
    ],
  },
  standing: {
    title: "44. 4D Epistemic Standing & Hybrid Civic Commons",
    note: "Computes the 4D standing-to-judge poset (subjection, recognition, history, analogy), certifies Type I status-quotient Pareto reversal, Type III criticality asymmetry, Type IV procedural-horizon truncation, anti-cloning invariance, and civic Mobius/spectral commons tomography.",
    endpoint: "/api/epistemic-standing-commons",
    defaults: { resident_formation: 0.88, judge_attractor_depth: 3.50, judge_horizon: 2, commons_flux_rad: 1.40 },
    presets: [
      { label: "Type I/III/IV Injustice", values: { resident_formation: 0.88, judge_attractor_depth: 3.50, judge_horizon: 2, commons_flux_rad: 1.40 } },
      { label: "Full Horizon Remedy", values: { resident_formation: 0.90, judge_attractor_depth: 1.20, judge_horizon: 5, commons_flux_rad: 1.40 } },
    ],
    controls: [
      { key: "resident_formation", label: "Resident History Formation", min: 0.30, max: 0.98, step: 0.02 },
      { key: "judge_attractor_depth", label: "Judge Attractor Depth D", min: 0.80, max: 4.50, step: 0.10 },
      { key: "judge_horizon", label: "Judge Horizon H_judge", min: 0, max: 5, step: 1 },
      { key: "commons_flux_rad", label: "Commons Gauge Flux (rad)", min: -2.40, max: 2.40, step: 0.10 },
    ],
  },
  crnecon: {
    title: "45. CRN Production Cycles & Catalytic Majorization",
    note: "Unites Feinberg Deficiency-Zero Horn-Jackson Lyapunov global stability vs Deficiency-One Schlogl autocatalytic capital bistability with Jonathan-Plenio catalytic Lorenz majorization trumping.",
    endpoint: "/api/crn-production-cycles",
    defaults: { k1p: 1.60, k2p: 1.40, b_drive: 15.0, catalyst_p: 0.60 },
    presets: [
      { label: "Bistable + Catalytic", values: { k1p: 1.60, k2p: 1.40, b_drive: 15.0, catalyst_p: 0.60 } },
      { label: "High Capital Drive", values: { k1p: 2.20, k2p: 1.80, b_drive: 17.0, catalyst_p: 0.60 } },
    ],
    controls: [
      { key: "k1p", label: "Cycle Rate k1+", min: 0.50, max: 2.80, step: 0.10 },
      { key: "k2p", label: "Cycle Rate k2+", min: 0.50, max: 2.80, step: 0.10 },
      { key: "b_drive", label: "Autocatalytic Drive b", min: 11.0, max: 19.0, step: 0.50 },
      { key: "catalyst_p", label: "Catalyst Share c_0", min: 0.25, max: 0.80, step: 0.05 },
    ],
  },
  hodgegame: {
    title: "46. Candogan Game Hodge, OGDA & Bochner Risk Gaps",
    note: "Computes exact Potential-Harmonic orthogonal Hodge decomposition of bimatrix markets, contrasts divergent GDA vs Hamiltonian-conserving Symplectic GDA vs last-iterate OGDA, and certifies Bochner-Weitzenbock simplicial spectral gaps.",
    endpoint: "/api/hodge-optimistic-markets",
    defaults: { mix_weight: 0.50, step_eta: 0.25, coupling_a: 1.00 },
    presets: [
      { label: "Mixed Saddle + OGDA", values: { mix_weight: 0.50, step_eta: 0.25, coupling_a: 1.00 } },
      { label: "Pure Harmonic Curl", values: { mix_weight: 1.00, step_eta: 0.28, coupling_a: 1.00 } },
    ],
    controls: [
      { key: "mix_weight", label: "Harmonic Mix Weight w", min: 0.0, max: 1.0, step: 0.05 },
      { key: "step_eta", label: "Learning Step eta", min: 0.08, max: 0.36, step: 0.02 },
      { key: "coupling_a", label: "Bilinear Coupling a", min: 0.50, max: 1.30, step: 0.05 },
    ],
  },
  crnurban: {
    title: "47. Urban Metabolic CRN & Petz Census Recovery",
    note: "Models circular urban water-energy-waste CRN Lyapunov relaxation and autocatalytic district emergence alongside exact Petz transpose recovery across neighborhood-to-metropolitan census coarse-graining.",
    endpoint: "/api/metabolic-crn-catalysis",
    defaults: { k_recycle: 1.60, b_demand: 15.0, district_asymmetry: 0.22, sensor_mix_noise: 0.12 },
    presets: [
      { label: "Circular + Exact Petz", values: { k_recycle: 1.60, b_demand: 15.0, district_asymmetry: 0.22, sensor_mix_noise: 0.12 } },
      { label: "High Asymmetry Census", values: { k_recycle: 2.00, b_demand: 15.0, district_asymmetry: 0.34, sensor_mix_noise: 0.20 } },
    ],
    controls: [
      { key: "k_recycle", label: "Circular Recycle Rate", min: 0.60, max: 2.80, step: 0.10 },
      { key: "b_demand", label: "District Demand Drive b", min: 11.0, max: 19.0, step: 0.50 },
      { key: "district_asymmetry", label: "Neighborhood Asymmetry", min: 0.04, max: 0.36, step: 0.02 },
      { key: "sensor_mix_noise", label: "Noisy Channel Mixing", min: 0.0, max: 0.30, step: 0.02 },
    ],
  },
  yamabe: {
    title: "48. Conformal Discrete Yamabe City & Routing Curl",
    note: "Runs convex combinatorial discrete Yamabe conformal metric flow homogenizing core-periphery urban curvature and widening Fiedler connectivity, coupled with Braess-curl Hodge routing and Optimistic adaptive traffic convergence.",
    endpoint: "/api/yamabe-accessibility-routing",
    defaults: { hub_asymmetry: 2.50, k_target: 3.00, braess_curl_weight: 0.65, step_eta: 0.25 },
    presets: [
      { label: "Core-Periphery Yamabe", values: { hub_asymmetry: 2.50, k_target: 3.00, braess_curl_weight: 0.65, step_eta: 0.25 } },
      { label: "Extreme Sprawl Contrast", values: { hub_asymmetry: 4.00, k_target: 3.50, braess_curl_weight: 0.85, step_eta: 0.25 } },
    ],
    controls: [
      { key: "hub_asymmetry", label: "Core Hub Asymmetry", min: 1.20, max: 4.40, step: 0.20 },
      { key: "k_target", label: "Uniform Target Curvature", min: 2.00, max: 5.00, step: 0.25 },
      { key: "braess_curl_weight", label: "Braess Routing Curl w", min: 0.0, max: 1.0, step: 0.05 },
      { key: "step_eta", label: "Adaptive Step eta", min: 0.10, max: 0.34, step: 0.02 },
    ],
  },
  neutral: {
    title: "49. Dynamical Neutrality Clearing, Deterrence & Gramian",
    note: "Realizes Wanhong Huang's Strategies of Neutrality: pitchfork destabilization kappa_c, NESS dissipative floor E_crit, cubic fold hysteresis, Leontief-Katz deterrence resolvent with crash shield, anti-capture, and 625x Controllability-Gramian blowup.",
    endpoint: "/api/neutrality-clearing-deterrence",
    defaults: { delta_tight: 0.20, asym_b0: 0.05, r_drift: 0.80 },
    presets: [
      { label: "Tight Neutral Corridor", values: { delta_tight: 0.20, asym_b0: 0.05, r_drift: 0.80 } },
      { label: "Extreme Constraint", values: { delta_tight: 0.12, asym_b0: 0.03, r_drift: 1.10 } },
    ],
    controls: [
      { key: "delta_tight", label: "Corridor Radius delta", min: 0.10, max: 0.34, step: 0.02 },
      { key: "asym_b0", label: "Asymmetric Coupling b_0", min: 0.02, max: 0.30, step: 0.02 },
      { key: "r_drift", label: "Attempted Capture Drift r", min: 0.30, max: 1.30, step: 0.05 },
    ],
  },
  injust: {
    title: "50. Behavioral Credit Injustice & Multilateral Clearing",
    note: "Realizes Wanhong Huang's Injustice in a Generative Behavioral Taxonomy: 3-actor bilateral-credit exclusion cured by multilateral cycle clearing, 8-state [D,Q]!=0 noncommutativity, nonlinear lock-in trap vs independent-custody hitting time T*, and Pearl SCM divergence.",
    endpoint: "/api/behavioral-credit-injustice",
    defaults: { lam_trap: 0.80, theta: 0.50, custody_c0: 0.70, alpha_mix: 0.50 },
    presets: [
      { label: "Canonical T*=2 Escape", values: { lam_trap: 0.80, theta: 0.50, custody_c0: 0.70, alpha_mix: 0.50 } },
      { label: "Slower Custody Mixing", values: { lam_trap: 0.85, theta: 0.50, custody_c0: 0.75, alpha_mix: 0.35 } },
    ],
    controls: [
      { key: "lam_trap", label: "Endogenous Decay lambda", min: 0.50, max: 0.92, step: 0.02 },
      { key: "theta", label: "Participation Threshold theta", min: 0.40, max: 0.58, step: 0.02 },
      { key: "custody_c0", label: "Independent Custody c_0", min: 0.62, max: 0.92, step: 0.02 },
      { key: "alpha_mix", label: "Custody Mixing Rate alpha", min: 0.25, max: 0.75, step: 0.05 },
    ],
  },
  manif: {
    title: "51. Three-Register Manifesture Urban Norm Commons",
    note: "Realizes Wanhong Huang's Three-Register Operator Formalism for Initial Manifesture Norm Formation: quintic retentive crystallization/dissolution thresholds and Theorem 1 symbolic-vacuum closure vs relation-seeded coformation and peer maintenance.",
    endpoint: "/api/manifesture-norm-commons",
    defaults: { kappa_m: 0.60, c_m: 2.40, beta_n: 1.60, beta_c: 1.50, peer_sigma: 1.80 },
    presets: [
      { label: "Supercritical Coformation", values: { kappa_m: 0.60, c_m: 2.40, beta_n: 1.60, beta_c: 1.50, peer_sigma: 1.80 } },
      { label: "Strong Peer Commons", values: { kappa_m: 0.50, c_m: 2.60, beta_n: 2.00, beta_c: 1.80, peer_sigma: 2.40 } },
    ],
    controls: [
      { key: "kappa_m", label: "Manifesture Decay kappa_m", min: 0.30, max: 0.90, step: 0.05 },
      { key: "c_m", label: "Cubic Retention c_m", min: 2.15, max: 3.00, step: 0.05 },
      { key: "beta_n", label: "Norm Coupling beta_n", min: 1.20, max: 2.40, step: 0.10 },
      { key: "peer_sigma", label: "Peer Maintenance sigma", min: 1.25, max: 2.80, step: 0.10 },
    ],
  },
  corridor: {
    title: "52. Neutral Civic Corridors & Anti-Capture Plazas",
    note: "Couples dynamical neutrality maintenance floors, critical slowing down prior to corridor polarization collapse, and anti-capture protection of non-appropriable public squares with center-free distributed neighborhood norm coformation.",
    endpoint: "/api/neutral-civic-corridors",
    defaults: { delta_tight: 0.20, r_drift: 0.80, peer_sigma: 1.80 },
    presets: [
      { label: "Protected Civic Corridor", values: { delta_tight: 0.20, r_drift: 0.80, peer_sigma: 1.80 } },
      { label: "High Peer Maintenance", values: { delta_tight: 0.16, r_drift: 1.00, peer_sigma: 2.50 } },
    ],
    controls: [
      { key: "delta_tight", label: "Corridor Tolerance delta", min: 0.10, max: 0.34, step: 0.02 },
      { key: "r_drift", label: "Capture Drift r", min: 0.30, max: 1.30, step: 0.05 },
      { key: "peer_sigma", label: "Peer Maintenance sigma", min: 1.25, max: 2.80, step: 0.10 },
    ],
  },
  hjbi: {
    title: "53. HJBI Ambiguity Stabilization & Hopf-Cole Liquidity",
    note: "Solves stationary risk-sensitive Hamilton-Jacobi-Bellman-Isaacs (HJBI) differential games under Knightian model ambiguity, tracing Whittle neurotic breakdown as gamma approaches gamma_crit alongside exact Hopf-Cole / Donsker-Varadhan liquidity control duality.",
    endpoint: "/api/hjbi-ambiguity-stabilization",
    defaults: { macro_drift_a: 0.50, policy_leverage_b: 1.00, shock_loading_d: 1.00, gamma_robust: 1.50, kl_temperature: 1.20 },
    presets: [
      { label: "Canonical P*=3 Exact", values: { macro_drift_a: 0.50, policy_leverage_b: 1.00, shock_loading_d: 1.00, gamma_robust: 1.50, kl_temperature: 1.20 } },
      { label: "Near Neurotic Breakdown", values: { macro_drift_a: 0.65, policy_leverage_b: 1.00, shock_loading_d: 1.00, gamma_robust: 1.12, kl_temperature: 0.80 } },
    ],
    controls: [
      { key: "macro_drift_a", label: "Open-Loop Drift a", min: -0.20, max: 1.00, step: 0.05 },
      { key: "gamma_robust", label: "Ambiguity Bound gamma", min: 1.08, max: 3.50, step: 0.04 },
      { key: "kl_temperature", label: "KL Temperature lambda", min: 0.40, max: 2.60, step: 0.10 },
    ],
  },
  sheafurb: {
    title: "54. O(2) Cellular Sheaf Multicultural Urban Commons",
    note: "Contrasts three regimes of cellular sheaf heat diffusion across a polycentric two-cluster city: trivial scalar oversmoothing (zero equilibrium variance), balanced O(2) rotational transport preserving pluralistic diversity at zero energy, and frustrated zoning holonomy stalemate.",
    endpoint: "/api/sheaf-multicultural-commons",
    defaults: { translation_angle_phi: 2.09, horizon_t: 18.0 },
    presets: [
      { label: "120-deg O(2) Pluralism", values: { translation_angle_phi: 2.09, horizon_t: 18.0 } },
      { label: "180-deg Antipolar Sheaf", values: { translation_angle_phi: 3.14, horizon_t: 18.0 } },
    ],
    controls: [
      { key: "translation_angle_phi", label: "Transport Angle phi (rad)", min: 0.40, max: 3.14, step: 0.05 },
      { key: "horizon_t", label: "Diffusion Horizon T", min: 8.0, max: 26.0, step: 1.0 },
    ],
  },
  submod: {
    title: "55. Submodular Facility Siting, Curvature & Lovasz Duality",
    note: "Certifies diminishing-returns metropolitan facility siting, computing Conforti-Cornuejols total curvature c to sharpen the Nemhauser-Wolsey (1 - 1/e) bound to (1 - exp(-c))/c alongside exact Lovasz convex extension and multilinear envelope duality.",
    endpoint: "/api/submodular-facility-siting",
    defaults: { budget_k: 3, spillover_decay: 0.45 },
    presets: [
      { label: "3-Hub Metro Siting", values: { budget_k: 3, spillover_decay: 0.45 } },
      { label: "High-Overlap Spillover", values: { budget_k: 2, spillover_decay: 0.80 } },
    ],
    controls: [
      { key: "budget_k", label: "Facility Budget k", min: 1, max: 5, step: 1 },
      { key: "spillover_decay", label: "Cross-District Overlap s", min: 0.15, max: 0.85, step: 0.05 },
    ],
  },
  bethe: {
    title: "56. Bethe-Hessian Trade Blocs & Kesten-Stigum Transition",
    note: "Computes exact Bethe-Hessian operator H(r) = (r^2 - 1)I - r A + D across the Kesten-Stigum / Ramanujan detectability threshold (mu^2 > 4(d - 1)) and demonstrates 100% hub-robust entrepot trade-bloc recovery where naive adjacency degrades to 87.5%.",
    endpoint: "/api/bethe-trade-blocs",
    defaults: { d_in_super: 6, d_out_super: 1 },
    presets: [
      { label: "Supercritical (6, 1)", values: { d_in_super: 6, d_out_super: 1 } },
      { label: "Strong Blocs (7, 0)", values: { d_in_super: 7, d_out_super: 0 } },
    ],
    controls: [
      { key: "d_in_super", label: "Intra-Bloc Degree d_in", min: 4, max: 7, step: 1 },
      { key: "d_out_super", label: "Inter-Bloc Degree d_out", min: 0, max: 3, step: 1 },
    ],
  },
  kikuchi: {
    title: "57. Bethe-Peierls Credit Trees & Chertkov-Chernyak Loops",
    note: "Verifies exact Bethe-Peierls belief propagation on hierarchical interbank trees (zero free-energy and marginal error) versus exact Chertkov-Chernyak loop-series corrections on ferromagnetic and frustrated odd-negative clearinghouse cycles.",
    endpoint: "/api/kikuchi-credit-loops",
    defaults: { tree_coupling: 0.55, cycle_coupling: 0.70 },
    presets: [
      { label: "Canonical Contagion", values: { tree_coupling: 0.55, cycle_coupling: 0.70 } },
      { label: "Strong Cyclic Coupling", values: { tree_coupling: 0.85, cycle_coupling: 1.05 } },
    ],
    controls: [
      { key: "tree_coupling", label: "Tree Coupling J_tree", min: 0.20, max: 1.10, step: 0.05 },
      { key: "cycle_coupling", label: "Cycle Coupling J_cycle", min: 0.25, max: 1.15, step: 0.05 },
    ],
  },
  jarzynski: {
    title: "58. Urban Jarzynski/Crooks Shocks & Harada-Sasa Crowds",
    note: "Computes exact discrete Jarzynski equality, Crooks fluctuation theorem, and Kawai-Parrondo path-KL irreversibility for abrupt urban congestion-pricing regime shifts, paired with exact Harada-Sasa active-crowd dissipation equality.",
    endpoint: "/api/active-crowd-fluctuation",
    defaults: { shock_beta: 1.20, active_temp_ta: 2.00, persistence_tau: 0.50 },
    presets: [
      { label: "Canonical J_HS = 8/3", values: { shock_beta: 1.20, active_temp_ta: 2.00, persistence_tau: 0.50 } },
      { label: "High-Activity Rush Hour", values: { shock_beta: 1.60, active_temp_ta: 3.50, persistence_tau: 0.35 } },
    ],
    controls: [
      { key: "shock_beta", label: "Inverse Temp beta", min: 0.50, max: 2.20, step: 0.10 },
      { key: "active_temp_ta", label: "Active Temp T_a", min: 0.50, max: 4.50, step: 0.25 },
      { key: "persistence_tau", label: "Persistence tau", min: 0.20, max: 2.00, step: 0.05 },
    ],
  },
  hodgeflow: {
    title: "59. Urban Street-Segment 1-Hodge Traffic Scattering",
    note: "Decomposes street-segment edge flows orthogonally into commuting gradient, cruising-for-parking triangular curl, and ring-road harmonic circulation with exact Parseval conservation and topological harmonic-preserving spectral heat filtering.",
    endpoint: "/api/hodge-traffic-scattering",
    defaults: { commute_grad_w: 1.00, parking_curl_w: 0.80, ring_harm_w: 0.65, filter_time: 1.50 },
    presets: [
      { label: "Balanced 3-Subspace", values: { commute_grad_w: 1.00, parking_curl_w: 0.80, ring_harm_w: 0.65, filter_time: 1.50 } },
      { label: "Heavy Beltway Flow", values: { commute_grad_w: 0.70, parking_curl_w: 0.60, ring_harm_w: 1.50, filter_time: 2.00 } },
    ],
    controls: [
      { key: "commute_grad_w", label: "Commute Grad w_g", min: 0.20, max: 2.00, step: 0.10 },
      { key: "parking_curl_w", label: "Parking Curl w_c", min: 0.20, max: 2.00, step: 0.10 },
      { key: "ring_harm_w", label: "Ring Harmonic w_h", min: 0.20, max: 2.00, step: 0.05 },
      { key: "filter_time", label: "Filter Time t", min: 0.50, max: 2.80, step: 0.10 },
    ],
  },
  myerson: {
    title: "60. Municipal Land Auctions, Bulow-Klemperer & Ironing",
    note: "Certifies exact Revenue Equivalence across First-Price, Second-Price, and All-Pay land auctions, proves Bulow-Klemperer dominance of one extra bidder over optimal monopoly reserves, and runs Greatest-Convex-Minorant Myerson ironing on bimodal developer bids.",
    endpoint: "/api/myerson-land-auctions",
    defaults: { n_developers: 2, luxury_bid_top: 10.0 },
    presets: [
      { label: "2-Bidder BK & Ironing", values: { n_developers: 2, luxury_bid_top: 10.0 } },
      { label: "5-Bidder Competition", values: { n_developers: 5, luxury_bid_top: 12.0 } },
    ],
    controls: [
      { key: "n_developers", label: "Bidders n", min: 1, max: 10, step: 1 },
      { key: "luxury_bid_top", label: "Luxury Valuation v_top", min: 7.0, max: 14.0, step: 0.5 },
    ],
  },
  realopt: {
    title: "61. Urban Redevelopment Real Options & Binomial Snell",
    note: "Solves the exact Dixit-Pindyck irreversible redevelopment free-boundary problem (value matching and smooth pasting) showing why waiting strictly dominates positive Marshallian NPV below X*, paired with discrete-time American binomial Snell envelope optimal stopping.",
    endpoint: "/api/redevelopment-real-options",
    defaults: { rent_volatility: 0.40, rent_drift: 0.00, discount_r: 0.16, construction_cost: 10.0 },
    presets: [
      { label: "Canonical beta_1 = 2", values: { rent_volatility: 0.40, rent_drift: 0.00, discount_r: 0.16, construction_cost: 10.0 } },
      { label: "High Rent Volatility", values: { rent_volatility: 0.60, rent_drift: 0.00, discount_r: 0.16, construction_cost: 10.0 } },
    ],
    controls: [
      { key: "rent_volatility", label: "Rent Volatility sigma", min: 0.20, max: 0.75, step: 0.05 },
      { key: "discount_r", label: "Discount Rate r", min: 0.08, max: 0.28, step: 0.02 },
      { key: "construction_cost", label: "Sunk Cost I", min: 6.0, max: 20.0, step: 1.0 },
    ],
  },
  braess: {
    title: "62. Street Effective Resistance & Pigouvian Braess Cure",
    note: "Contrasts exact Foster effective-resistance invariance (sum w_e R_eff = n - 1) and Rayleigh monotonicity in passive resistor networks against the selfish Wardrop Braess road-diet paradox (PoA = 4/3) and its exact marginal-cost Pigouvian congestion-toll cure.",
    endpoint: "/api/braess-resistance-tolling",
    defaults: { shortcut_conductance: 2.0, shortcut_latency_eps: 0.0 },
    presets: [
      { label: "Full Braess PoA = 4/3", values: { shortcut_conductance: 2.0, shortcut_latency_eps: 0.0 } },
      { label: "Partial Tolled Shortcut", values: { shortcut_conductance: 3.0, shortcut_latency_eps: 0.25 } },
    ],
    controls: [
      { key: "shortcut_conductance", label: "Shortcut Conductance w_sc", min: 0.5, max: 5.5, step: 0.25 },
      { key: "shortcut_latency_eps", label: "Shortcut Latency eps", min: 0.0, max: 0.70, step: 0.05 },
    ],
  },
  cvar: {
    title: "63. Systemic Tail-Risk Coherence: VaR Failure vs CVaR",
    note: "Demonstrates Artzner-Delbaen-Eber-Heath VaR subadditivity failure (+100 capital penalty on two independent 4% default bonds) versus exact Rockafellar-Uryasev primal-dual coherent CVaR diversification savings of 35.5%.",
    endpoint: "/api/cvar-tail-coherence",
    defaults: { confidence_alpha: 0.95, default_prob: 0.04, bond_face: 100.0 },
    presets: [
      { label: "Canonical 95% / 4% Bonds", values: { confidence_alpha: 0.95, default_prob: 0.04, bond_face: 100.0 } },
      { label: "Stressed 95% / 6% Bonds", values: { confidence_alpha: 0.95, default_prob: 0.06, bond_face: 100.0 } },
    ],
    controls: [
      { key: "confidence_alpha", label: "Confidence Level alpha", min: 0.88, max: 0.98, step: 0.01 },
      { key: "default_prob", label: "Bond Default Prob p", min: 0.02, max: 0.09, step: 0.01 },
      { key: "bond_face", label: "Bond Face Value", min: 50.0, max: 200.0, step: 25.0 },
    ],
  },
  matching: {
    title: "64. Knuth-Conway Matching Lattice & Rural Hospitals",
    note: "Exhaustively enumerates all 10 stable matchings of the 4x4 Knuth-Conway instance, proving Gale-Shapley proposer/receiver polarization duality (rank 1.0 vs 4.0), distributive join/meet lattice closure, and exact Rural Hospitals unmatched-applicant invariance.",
    endpoint: "/api/matching-lattice-markets",
    defaults: {},
    presets: [
      { label: "4x4 Lattice + 5x4 Rural", values: {} },
    ],
    controls: [],
  },
  impact: {
    title: "65. Financial Second Law & Almgren-Chriss Execution",
    note: "Verifies the Financial Second Law of price impact: Bochner positive-definite exponential propagators forbid round-trip arbitrage (W_diss > 0), whereas non-PD delayed-peak kernels admit strictly negative price-manipulation cycles, paired with exact Almgren-Chriss optimal execution.",
    endpoint: "/api/financial-second-law-impact",
    defaults: { decay_rho: 0.60, risk_aversion_lam: 4.0, volatility_sigma: 0.50 },
    presets: [
      { label: "Canonical kappa = 1", values: { decay_rho: 0.60, risk_aversion_lam: 4.0, volatility_sigma: 0.50 } },
      { label: "Urgent High-Vol Liquidation", values: { decay_rho: 0.90, risk_aversion_lam: 9.0, volatility_sigma: 0.70 } },
    ],
    controls: [
      { key: "decay_rho", label: "Propagator Decay rho", min: 0.20, max: 1.80, step: 0.10 },
      { key: "risk_aversion_lam", label: "Risk Aversion lambda", min: 1.0, max: 10.0, step: 0.5 },
      { key: "volatility_sigma", label: "Asset Volatility sigma", min: 0.20, max: 1.00, step: 0.05 },
    ],
  },
  hypercity: {
    title: "66. Latent Hyperbolic Geometry of Intercity Systems",
    note: "Certifies exact Poincare-disk and hyperboloid H^2 distance equivalence, SU(1,1) Mobius isometry invariance, Gauss-Bonnet negative-curvature triangle area, and Sarkar hyperbolic tree embedding cutting hierarchical city distortion by over 3x versus flat R^2.",
    endpoint: "/api/hyperbolic-intercity-hierarchy",
    defaults: { shell_step_r: 2.40, mobius_shift: 0.35 },
    presets: [
      { label: "Sarkar Urban Tree (r=2.4)", values: { shell_step_r: 2.40, mobius_shift: 0.35 } },
      { label: "Deep Hyperbolic Scale (r=3.6)", values: { shell_step_r: 3.60, mobius_shift: -0.40 } },
    ],
    controls: [
      { key: "shell_step_r", label: "Hyperbolic Shell Step r", min: 1.0, max: 3.8, step: 0.2 },
      { key: "mobius_shift", label: "Mobius Shift Re(a)", min: -0.50, max: 0.50, step: 0.05 },
    ],
  },
  bopgraph: {
    title: "67. Global BoP Spectral Stability & Syndication Hypergraph",
    note: "Computes exact Perron-Frobenius Balance-of-Payments spectral stability margin 1 - rho(A), Leontief-Neumann systemic risk amplification, banking consolidation fragility, and Zhou-Huang-Scholkopf normalized hypergraph Laplacian Fiedler and Cheeger conductance bounds.",
    endpoint: "/api/bop-hypergraph-systemic-risk",
    defaults: { bop_coupling: 0.75, bridge_weight: 0.40 },
    presets: [
      { label: "Canonical SIRI = 4.0", values: { bop_coupling: 0.75, bridge_weight: 0.40 } },
      { label: "Near-Critical BoP Stress", values: { bop_coupling: 0.88, bridge_weight: 1.20 } },
    ],
    controls: [
      { key: "bop_coupling", label: "BoP Spectral Coupling rho", min: 0.20, max: 0.90, step: 0.05 },
      { key: "bridge_weight", label: "Syndicate Bridge Weight", min: 0.10, max: 2.00, step: 0.10 },
    ],
  },
  rochet: {
    title: "68. Multidimensional Zoning & Rochet Cyclical Monotonicity",
    note: "Certifies Rochet's multidimensional mechanism-design theorem via Floyd-Warshall min-plus tropical potentials: efficient 2D transit-green urban zoning has zero negative cycles and exact zero-regret DSIC payments, while twisted rules cross alpha = 0.5 into cyclic obstruction.",
    endpoint: "/api/multidimensional-zoning-mechanisms",
    defaults: { twist_alpha: 0.75 },
    presets: [
      { label: "Twisted Obstruction (0.75)", values: { twist_alpha: 0.75 } },
      { label: "Boundary Implementable (0.40)", values: { twist_alpha: 0.40 } },
    ],
    controls: [
      { key: "twist_alpha", label: "Allocation Twist alpha", min: 0.0, max: 1.0, step: 0.05 },
    ],
  },
  hodgemob: {
    title: "69. Metropolitan OD Hodge Potential Landscapes & Telework",
    note: "Decomposes skew-symmetric urban Origin-Destination mobility matrices orthogonally into commuting attractiveness potentials and divergence-free circular curl residuals, quantifying how telework shocks flatten monocentric CBD potential variance while amplifying local loop share.",
    endpoint: "/api/tokyo-hodge-mobility-landscapes",
    defaults: { cbd_pull_pre: 4.0, cbd_pull_post: 1.2, loop_curl_w: 1.5 },
    presets: [
      { label: "Tokyo Telework Shift", values: { cbd_pull_pre: 4.0, cbd_pull_post: 1.2, loop_curl_w: 1.5 } },
      { label: "Strong Local Loop City", values: { cbd_pull_pre: 4.0, cbd_pull_post: 0.8, loop_curl_w: 2.4 } },
    ],
    controls: [
      { key: "cbd_pull_pre", label: "Pre-Shock CBD Pull", min: 2.0, max: 7.0, step: 0.2 },
      { key: "cbd_pull_post", label: "Post-Shock CBD Pull", min: 0.4, max: 3.0, step: 0.2 },
      { key: "loop_curl_w", label: "Circular Loop Strength", min: 0.5, max: 3.5, step: 0.25 },
    ],
  },
  onsager: {
    title: "70. Onsager-Casimir Macro Reciprocity & Prigogine Min-EP",
    note: "Verifies Onsager reciprocal transport symmetry, Sylvester Second-Law positivity, Prigogine's Minimum Entropy Production theorem at zero secondary flux (J2 = 0), and dissipationless Casimir antisymmetric Hall cross-fluxes.",
    endpoint: "/api/onsager-macro-reciprocity",
    defaults: { l11: 4.0, l22: 3.0, l12: 1.5, casimir_b: 0.8 },
    presets: [
      { label: "Canonical Det = 9.75", values: { l11: 4.0, l22: 3.0, l12: 1.5, casimir_b: 0.8 } },
      { label: "Strong Cross-Coupling", values: { l11: 5.0, l22: 3.0, l12: 2.2, casimir_b: 1.5 } },
    ],
    controls: [
      { key: "l11", label: "Goods Conductance L11", min: 2.0, max: 7.0, step: 0.25 },
      { key: "l22", label: "Capital Conductance L22", min: 1.5, max: 5.5, step: 0.25 },
      { key: "l12", label: "Onsager Coupling L12", min: -1.5, max: 2.2, step: 0.1 },
      { key: "casimir_b", label: "Casimir Hall Field b", min: 0.0, max: 2.0, step: 0.1 },
    ],
  },
  ftap: {
    title: "71. Complete vs Incomplete FTAP I & II & Doob Stopping",
    note: "Certifies unique risk-neutral martingale pricing and zero-error replication in complete markets (FTAP II), exact no-arbitrage bid-ask intervals in incomplete trinomial markets, explicit FTAP I arbitrage witnesses, and 4-step Doob Optional Stopping invariance.",
    endpoint: "/api/martingale-pricing-ftap",
    defaults: { risk_free_R: 1.05, up_factor: 1.25, down_factor: 0.85, strike_K: 1.00 },
    presets: [
      { label: "Canonical q = 0.50", values: { risk_free_R: 1.05, up_factor: 1.25, down_factor: 0.85, strike_K: 1.00 } },
      { label: "High-Vol Incomplete Band", values: { risk_free_R: 1.08, up_factor: 1.40, down_factor: 0.75, strike_K: 1.00 } },
    ],
    controls: [
      { key: "risk_free_R", label: "Risk-Free Factor R", min: 0.98, max: 1.15, step: 0.01 },
      { key: "up_factor", label: "Up Factor u", min: 1.18, max: 1.45, step: 0.01 },
      { key: "down_factor", label: "Down Factor d", min: 0.70, max: 0.92, step: 0.01 },
    ],
  },
  nucleolus: {
    title: "72. Cooperative Cost Sharing: Shapley, Core & Nucleolus",
    note: "Solves asymmetric inter-municipal transit-hub cooperative cost sharing: verifies convexity and Core inclusion of the Shapley value, exact Schmeidler Nucleolus minimax excess improvement over Shapley, and Bondareva-Shapley empty-core deficit on majority voting.",
    endpoint: "/api/cooperative-infrastructure-cost-sharing",
    defaults: { hub_synergy: 12.0 },
    presets: [
      { label: "Convex Hub (vN = 12)", values: { hub_synergy: 12.0 } },
      { label: "High Synergy (vN = 18)", values: { hub_synergy: 18.0 } },
    ],
    controls: [
      { key: "hub_synergy", label: "Grand Coalition Surplus v(N)", min: 10.0, max: 18.0, step: 1.0 },
    ],
  },
  relay: {
    title: "73. Stabilizer-Dissipative Material Relay Infrastructure",
    note: "Realizes ADR 0305: alternates Edge-of-Arrest stabilizers (97.75% idle-power savings) with partial-resorption unfolding bursts, avoiding both the Snowflake Trap (p=0) and Polymer-Tar Dissolution (p=1), plus 3-phase inverse compiler ablation impossibility.",
    endpoint: "/api/pulsed-adaptive-infrastructure",
    defaults: { gamma_arrest: 0.85, p_resorb: 0.30, bond_energy_kbt: 12.0 },
    presets: [
      { label: "Canonical Relay (g=0.85, p=0.30)", values: { gamma_arrest: 0.85, p_resorb: 0.30, bond_energy_kbt: 12.0 } },
      { label: "Exact Cubic Peak (p=0.33)", values: { gamma_arrest: 0.90, p_resorb: 0.33, bond_energy_kbt: 15.0 } },
    ],
    controls: [
      { key: "gamma_arrest", label: "Arrest Stability gamma", min: 0.20, max: 0.98, step: 0.01 },
      { key: "p_resorb", label: "Resorption Fraction p", min: 0.0, max: 1.0, step: 0.01 },
      { key: "bond_energy_kbt", label: "Bond Energy (kBT)", min: 1.0, max: 36.0, step: 1.0 },
    ],
  },
  embodied: {
    title: "74. Embodied Optimization Participation (P1-P4) vs GA",
    note: "Realizes ADR 0306/0307 v2.0: contrasts full P1-P4 embodied participation (zero polling, topological Betti surgery, reward-hacking closure, outward co-optimization) against External GA (Betti=1 freeze), direct scripting, and 4-way single-interface ablations.",
    endpoint: "/api/embodied-market-participation",
    defaults: { horizon_cycles: 80, drift_rate: 0.08, coopt_lift: 0.25 },
    presets: [
      { label: "Canonical 80-Cycle Arena", values: { horizon_cycles: 80, drift_rate: 0.08, coopt_lift: 0.25 } },
      { label: "Fast-Drift Co-Opt", values: { horizon_cycles: 100, drift_rate: 0.16, coopt_lift: 0.35 } },
    ],
    controls: [
      { key: "horizon_cycles", label: "Horizon Cycles T", min: 24, max: 144, step: 8 },
      { key: "drift_rate", label: "Environment Drift delta", min: 0.02, max: 0.25, step: 0.01 },
      { key: "coopt_lift", label: "Outward Co-Opt Lift eta", min: 0.10, max: 0.50, step: 0.05 },
    ],
  },
  cotrans: {
    title: "75. Cotranscriptional Dual-Language Urban Zoning",
    note: "Realizes ADR 0279: exact 4-state initiation 2-complex renewal exhibiting the Sign-Reversal phase transition (repression vs rescue), K3 Hodge Parseval orthogonal split, TUR >= 2, and Dual-Language Obstructions I (braid commutator) and II (monoid erasure).",
    endpoint: "/api/cotranscriptional-code-zoning",
    defaults: { slippage_s0: 2.0, rescue_alpha: 4.0, forward_bias: 3.0 },
    presets: [
      { label: "Rescue Regime (alpha=4.0)", values: { slippage_s0: 2.0, rescue_alpha: 4.0, forward_bias: 3.0 } },
      { label: "Repression Regime (alpha=0.2)", values: { slippage_s0: 2.0, rescue_alpha: 0.2, forward_bias: 2.0 } },
    ],
    controls: [
      { key: "slippage_s0", label: "Slippage Propensity s0", min: 0.5, max: 6.0, step: 0.25 },
      { key: "rescue_alpha", label: "Rescue Boost alpha_r", min: 0.1, max: 8.0, step: 0.1 },
      { key: "forward_bias", label: "Cycle Bias k+/k-", min: 1.2, max: 6.0, step: 0.2 },
    ],
  },
  metapop: {
    title: "76. Metapopulation Coupling Window & Innovation Arenas",
    note: "Realizes ADR 0306 v2.0: certifies the spatial coupling window D_min < D_edge < D_max separating extinction from homogenization, the exact geometric-mean optimum sqrt(D_min*D_max), and all three kinetic SNR lock criteria (Da_lock > 1, SNR >= 3, tau hierarchy).",
    endpoint: "/api/metapopulation-innovation-arenas",
    defaults: { d_edge: 0.40, extinction_mu: 0.30, niche_heterogeneity: 1.60, k_rxn: 1.20 },
    presets: [
      { label: "Interior Sweet Spot", values: { d_edge: 0.40, extinction_mu: 0.30, niche_heterogeneity: 1.60, k_rxn: 1.20 } },
      { label: "Homogenization Collapse", values: { d_edge: 0.90, extinction_mu: 0.30, niche_heterogeneity: 1.60, k_rxn: 1.20 } },
    ],
    controls: [
      { key: "d_edge", label: "Edge Coupling D_edge", min: 0.05, max: 1.10, step: 0.05 },
      { key: "extinction_mu", label: "Extinction Hazard mu", min: 0.10, max: 0.60, step: 0.05 },
      { key: "niche_heterogeneity", label: "Niche Contrast delta_r", min: 0.80, max: 2.40, step: 0.10 },
      { key: "k_rxn", label: "Reaction Lock k_rxn", min: 0.40, max: 2.40, step: 0.10 },
    ],
  },
  alignmd: {
    title: "77. AI Alignment & One-Sided Capability Mechanism Design",
    note: "Implements Bergemann-Koh-Morris (arXiv:2609.01595): capability is concealable (sandbagging) but non-counterfeitable. Certifies exact 0.0 one-sided IC regret, naive sandbagging regret 0.5*cH, information rent 1.5*cH, and surplus gain over pooling.",
    endpoint: "/api/ai-alignment-incentive-markets",
    defaults: { effort_cost_cH: 2.0, drift_rent_rho: 3.0, high_value_vH: 12.0 },
    presets: [
      { label: "Canonical (cH=2, rho=3)", values: { effort_cost_cH: 2.0, drift_rent_rho: 3.0, high_value_vH: 12.0 } },
      { label: "High Verification Cost", values: { effort_cost_cH: 3.5, drift_rent_rho: 4.0, high_value_vH: 16.0 } },
    ],
    controls: [
      { key: "effort_cost_cH", label: "High-Capability Effort cH", min: 0.50, max: 4.00, step: 0.25 },
      { key: "drift_rent_rho", label: "Alignment Slope Bonus rho", min: 1.00, max: 6.00, step: 0.50 },
      { key: "high_value_vH", label: "High-Aligned Principal vH", min: 8.0, max: 20.0, step: 1.0 },
    ],
  },
  leakage: {
    title: "78. Information Leakage-Proof Auctions vs Eavesdropping FPA",
    note: "Implements Hafner-Pycia-Zeng (arXiv:2511.00715): compares eavesdropping-vulnerable First-Price Auctions (revenue (2-lambda)/6, efficiency 1-lambda/8) against leakage-invariant Vickrey (1/3) and Myerson optimal reserve (5/12).",
    endpoint: "/api/information-leakage-auctions",
    defaults: { leakage_prob: 0.60, reserve_price: 0.50 },
    presets: [
      { label: "Moderate Eavesdropping (0.60)", values: { leakage_prob: 0.60, reserve_price: 0.50 } },
      { label: "Full Network Leak (1.00)", values: { leakage_prob: 1.00, reserve_price: 0.50 } },
    ],
    controls: [
      { key: "leakage_prob", label: "Eavesdropping Prob lambda", min: 0.0, max: 1.0, step: 0.05 },
      { key: "reserve_price", label: "Leakage-Proof Reserve r", min: 0.0, max: 0.90, step: 0.05 },
    ],
  },
  wealthcond: {
    title: "79. Nonequilibrium Yard-Sale Wealth Condensation",
    note: "Implements Bouchaud-Mezard / Boghosian wealth condensation: certifies Pareto exponent alpha = 1 + tau/sigma^2, exact Pareto Gini 1/(2*alpha-1), critical oligarchy threshold tau_c = zeta, and exact 4-agent exchange conservation.",
    endpoint: "/api/yard-sale-wealth-condensation",
    defaults: { tax_tau: 0.50, sigma_sq: 0.50, oligarchy_zeta: 0.25 },
    presets: [
      { label: "Supercritical Stabilized (tau=0.5)", values: { tax_tau: 0.50, sigma_sq: 0.50, oligarchy_zeta: 0.25 } },
      { label: "Oligarchic Condensation (tau=0.1)", values: { tax_tau: 0.10, sigma_sq: 0.50, oligarchy_zeta: 0.40 } },
    ],
    controls: [
      { key: "tax_tau", label: "Redistribution Tax tau", min: 0.0, max: 1.20, step: 0.05 },
      { key: "sigma_sq", label: "Exchange Volatility sigma^2", min: 0.20, max: 1.50, step: 0.10 },
      { key: "oligarchy_zeta", label: "Oligarchy Bias zeta", min: 0.10, max: 0.80, step: 0.05 },
    ],
  },
  lagrmob: {
    title: "80. Lagrange-d'Alembert Nonholonomic Urban Redistribution",
    note: "Implements Vaquero del Pino et al. (arXiv:2510.01787) variational thermodynamics with entropy coordinate S: certifies exact First Law conservation E(t)+T*S(t)=E0, Second Law dS/dt >= 0, and critical damping gamma_c = 2*sqrt(m*k).",
    endpoint: "/api/lagrangian-population-redistribution",
    defaults: { mass_m: 1.0, stiffness_k: 4.0, damping_gamma: 4.0, env_temp: 2.0, init_q0: 3.0 },
    presets: [
      { label: "Critically Damped (gamma=4)", values: { mass_m: 1.0, stiffness_k: 4.0, damping_gamma: 4.0, env_temp: 2.0, init_q0: 3.0 } },
      { label: "Underdamped Oscillatory (gamma=1.2)", values: { mass_m: 1.0, stiffness_k: 4.0, damping_gamma: 1.2, env_temp: 2.0, init_q0: 3.0 } },
    ],
    controls: [
      { key: "damping_gamma", label: "Friction Damping gamma", min: 0.50, max: 9.0, step: 0.25 },
      { key: "stiffness_k", label: "Attractiveness Stiffness k", min: 1.0, max: 8.0, step: 0.5 },
      { key: "env_temp", label: "Bath Temperature T_env", min: 0.5, max: 4.0, step: 0.5 },
    ],
  },
  uot: {
    title: "81. Unbalanced Optimal Transport (Hellinger-Kantorovich Migration)",
    note: "Solves KL-relaxed Unbalanced Sinkhorn OT between unequal urban population masses (4.0 -> 6.0): certifies vanishing primal-dual gap, KKT marginal potentials, and exact diagonal Hellinger geometric-mean scaling.",
    endpoint: "/api/unbalanced-migration-transport",
    defaults: { eps: 0.25, tau_kl: 1.00, growth_scale: 1.50 },
    presets: [
      { label: "Growing Metro (4 -> 6)", values: { eps: 0.25, tau_kl: 1.00, growth_scale: 1.50 } },
      { label: "Strict Marginal Penalty (tau=3)", values: { eps: 0.25, tau_kl: 3.00, growth_scale: 1.50 } },
    ],
    controls: [
      { key: "tau_kl", label: "Marginal KL Penalty tau", min: 0.20, max: 4.00, step: 0.20 },
      { key: "eps", label: "Entropic Regularization eps", min: 0.10, max: 1.00, step: 0.05 },
      { key: "growth_scale", label: "Destination Mass Factor", min: 0.75, max: 2.25, step: 0.25 },
    ],
  },
  urbscale: {
    title: "82. Temporal vs Cross-Sectional Urban Scaling Non-Ergodicity",
    note: "Demonstrates exact ergodicity breaking in urban scaling laws: positive endowment confounding makes cross-sectional OLS falsely appear superlinear (1.15) while every individual city grows sublinearly (0.95), cured by within-city fixed effects.",
    endpoint: "/api/temporal-vs-cross-sectional-scaling",
    defaults: { beta_long_true: 0.95, gamma_confound: 0.20, growth_shock: 0.25 },
    presets: [
      { label: "Spurious Superlinearity (0.95 vs 1.15)", values: { beta_long_true: 0.95, gamma_confound: 0.20, growth_shock: 0.25 } },
      { label: "Unconfounded Ergodic (gamma=0)", values: { beta_long_true: 0.95, gamma_confound: 0.00, growth_shock: 0.25 } },
    ],
    controls: [
      { key: "beta_long_true", label: "True Longitudinal beta_long", min: 0.70, max: 1.25, step: 0.05 },
      { key: "gamma_confound", label: "Endowment Confound gamma", min: -0.25, max: 0.40, step: 0.05 },
    ],
  },
  fenchel: {
    title: "83. Categorical Fenchel-Rockafellar Market Clearing",
    note: "Implements Applied Category Theory (arXiv:2603.09429) convex duality over Hadamard 2-sector clearing: certifies exact zero duality gap (Primal=Dual=2.0), Fenchel-Young equalities, biconjugate involution f**=f, and lax-monoidal additivity.",
    endpoint: "/api/fenchel-rockafellar-market-clearing",
    defaults: { a1: 2.0, a2: 4.0, kappa: 1.0, d1: 5.0, d2: 1.0 },
    presets: [
      { label: "Canonical Integer Opt (x*=2,1)", values: { a1: 2.0, a2: 4.0, kappa: 1.0, d1: 5.0, d2: 1.0 } },
      { label: "Tight Clearing (kappa=4)", values: { a1: 2.0, a2: 4.0, kappa: 4.0, d1: 5.0, d2: 1.0 } },
    ],
    controls: [
      { key: "kappa", label: "Clearing Stiffness kappa", min: 0.25, max: 6.0, step: 0.25 },
      { key: "d1", label: "Aggregate Demand d1", min: 2.0, max: 10.0, step: 0.5 },
      { key: "a1", label: "Sector 1 Cost Slope a1", min: 1.0, max: 8.0, step: 0.5 },
    ],
  },
  tours: {
    title: "84. Zipf-Heaps Mobility Tours & Proximal-Distal Mixing",
    note: "Couples Zipf location frequency (zeta=1.25) with exact reciprocal Heaps sublinear discovery (gamma=1/zeta=0.80), and decomposes urban segregation across proximal, medial, and distal mobility scales.",
    endpoint: "/api/proximal-distal-segregation-tours",
    defaults: { zipf_zeta: 1.25, distal_weight: 0.30, medial_weight: 0.30 },
    presets: [
      { label: "Balanced Metro (wD=0.30)", values: { zipf_zeta: 1.25, distal_weight: 0.30, medial_weight: 0.30 } },
      { label: "High Transit Access (wD=0.55)", values: { zipf_zeta: 1.25, distal_weight: 0.55, medial_weight: 0.25 } },
    ],
    controls: [
      { key: "zipf_zeta", label: "Zipf Exponent zeta", min: 1.10, max: 2.20, step: 0.05 },
      { key: "distal_weight", label: "Distal Transit Share wD", min: 0.00, max: 0.65, step: 0.05 },
      { key: "medial_weight", label: "Medial District Share wM", min: 0.10, max: 0.40, step: 0.05 },
    ],
  },
  dirsheaf: {
    title: "85. Directed Magnetic Cellular Sheaf Traffic Forecasting",
    note: "Computes exact Bloch eigenvalues of a phase-twisted Hermitian sheaf Laplacian on a C4 ring: contrasts trivial undirected oversmoothing (lambda_min=0) against magnetic half-flux frustration (lambda_min=2-sqrt(2), det=4.0).",
    endpoint: "/api/directed-traffic-sheaf-forecast",
    defaults: { twist_theta: 0.7853981633974483 },
    presets: [
      { label: "Half-Flux Frustration (pi/4)", values: { twist_theta: 0.7853981633974483 } },
      { label: "Trivial Undirected (0.0)", values: { twist_theta: 0.0 } },
    ],
    controls: [
      { key: "twist_theta", label: "Directional Phase Twist theta", min: 0.0, max: 1.57, step: 0.05 },
    ],
  },
  pdmp: {
    title: "86. PDMP Velocity-Jump Crowd Evacuation & Chaos",
    note: "Models 2-mode Piecewise Deterministic Markov Process crowd dynamics: certifies exact equilibrium p*, spectral gap, O(1/N) entropic propagation-of-chaos variance scaling, and Log-Sobolev KL contraction.",
    endpoint: "/api/jump-process-crowd-evacuation",
    defaults: { lambda_in: 3.0, lambda_out: 1.0, p0: 0.25, population_N: 100 },
    presets: [
      { label: "Exit-Biased Corridor (3:1, N=100)", values: { lambda_in: 3.0, lambda_out: 1.0, p0: 0.25, population_N: 100 } },
      { label: "Large Crowd (N=400)", values: { lambda_in: 3.0, lambda_out: 1.0, p0: 0.25, population_N: 400 } },
    ],
    controls: [
      { key: "lambda_in", label: "Exit Alignment Rate lin", min: 0.5, max: 6.0, step: 0.25 },
      { key: "lambda_out", label: "Reversal Rate lout", min: 0.5, max: 5.0, step: 0.25 },
      { key: "population_N", label: "Crowd Size N", min: 20, max: 500, step: 20 },
    ],
  },
  mot: {
    title: "87. Model-Free Option Bounds via Martingale OT",
    note: "Solves the exact 1-parameter discrete Martingale Optimal Transport polytope under Strassen convex order: certifies exact model-free variance-swap invariance (2.0) and exact forward-start straddle no-arbitrage band [2/3, 1].",
    endpoint: "/api/robust-option-mot-bounds",
    defaults: { tail_weight: 0.125 },
    presets: [
      { label: "Canonical Tail w=1/8 (Band [2/3,1])", values: { tail_weight: 0.125 } },
      { label: "Fat Tail w=0.20", values: { tail_weight: 0.20 } },
    ],
    controls: [
      { key: "tail_weight", label: "Marginal Tail Weight w_tail", min: 0.06, max: 0.24, step: 0.01 },
    ],
  },
  persuade: {
    title: "88. Bayesian Persuasion & Central-Bank Stress Tests",
    note: "Computes exact Kamenica-Gentzkow concavification cav(V)(mu0): certifies Bayes plausibility, optimal partial-disclosure stress-test gain over both full transparency (2x at mu0=0.3) and opacity, and strategic pooling rate 3/7.",
    endpoint: "/api/information-design-stress-tests",
    defaults: { prior_mu0: 0.30, threshold_theta: 0.50 },
    presets: [
      { label: "Canonical Stress Test (0.30, 0.50)", values: { prior_mu0: 0.30, threshold_theta: 0.50 } },
      { label: "Strict Regulator (0.30, 0.70)", values: { prior_mu0: 0.30, threshold_theta: 0.70 } },
    ],
    controls: [
      { key: "prior_mu0", label: "Solvency Prior mu0", min: 0.10, max: 0.85, step: 0.05 },
      { key: "threshold_theta", label: "Investment Threshold theta", min: 0.25, max: 0.80, step: 0.05 },
    ],
  },
  lcpnash: {
    title: "89. Bimatrix LCP & Lemke-Howson Odd-Index Nash Equilibria",
    note: "Certifies the exact odd-count Nash theorem (#NE=3), Lemke-Howson topological index sum (+1+1-1=+1), zero LCP complementarity residual, and mixed-equilibrium Price of Anarchy (s+1)^2/(2s).",
    endpoint: "/api/tropical-bimatrix-nash-equilibria",
    defaults: { synergy_s: 3.0 },
    presets: [
      { label: "Canonical Standards (s=3)", values: { synergy_s: 3.0 } },
      { label: "Strong Lock-In (s=7)", values: { synergy_s: 7.0 } },
    ],
    controls: [
      { key: "synergy_s", label: "Standard Synergy s", min: 1.5, max: 9.5, step: 0.5 },
    ],
  },
  pontryagin: {
    title: "90. Pontryagin Symplectic Saddle-Path & Ramsey Turnpike",
    note: "Computes exact discounted symplectic saddle-path eigenvalues (mu_+=3, mu_-=-1 at rho=2, a=1, c=4), exact co-state feedback slope lam*/k = -2, undiscounted Hamiltonian conservation, and explosive off-manifold divergence.",
    endpoint: "/api/hamiltonian-ramsey-turnpike",
    defaults: { discount_rho: 2.0, drift_a: 1.0, costate_c: 4.0, init_k0: 4.0 },
    presets: [
      { label: "Canonical Integer Roots (+3, -1)", values: { discount_rho: 2.0, drift_a: 1.0, costate_c: 4.0, init_k0: 4.0 } },
      { label: "Zero-Discount Symplectic (rho=0)", values: { discount_rho: 0.0, drift_a: 0.0, costate_c: 4.0, init_k0: 4.0 } },
    ],
    controls: [
      { key: "discount_rho", label: "Discount Rate rho", min: 0.0, max: 4.0, step: 0.5 },
      { key: "costate_c", label: "Curvature Stiffness c", min: 1.0, max: 8.0, step: 0.5 },
    ],
  },
  bottleneck: {
    title: "91. Persistent Network Resilience & Bottleneck Stability",
    note: "Certifies the Cohen-Steiner-Edelsbrunner-Harer persistence stability theorem d_B(Dgm(f), Dgm(g)) <= ||f - g||_inf on an adversarially pinched 5-node drainage profile: tight d_B = eps below 1.5, diagonal saturation at 1.5 above.",
    endpoint: "/api/persistent-network-resilience-bounds",
    defaults: { noise_eps: 0.60 },
    presets: [
      { label: "Tight Stability Regime (eps=0.60)", values: { noise_eps: 0.60 } },
      { label: "Diagonal Collapse (eps=2.00)", values: { noise_eps: 2.00 } },
    ],
    controls: [
      { key: "noise_eps", label: "Sensor Noise ||delta||_inf", min: 0.10, max: 2.40, step: 0.10 },
    ],
  },
  coreauct: {
    title: "92. Day-Milgrom Core-Selecting Land & Spectrum Auctions",
    note: "Contrasts VCG Clarke-Pivot Core violation under complements (R_VCG=8 < bundle bid 10, zero collapse when v_bundle=v_local) against Day-Milgrom nearest-VCG Core-selecting payments (R_core=10, zero blocking deficit, bounded shading).",
    endpoint: "/api/spectrum-land-core-auctions",
    defaults: { v_local: 6.0, v_bundle: 10.0 },
    presets: [
      { label: "Complements Tension (6, 10)", values: { v_local: 6.0, v_bundle: 10.0 } },
      { label: "Near-Zero VCG Collapse (6, 6.5)", values: { v_local: 6.0, v_bundle: 6.5 } },
    ],
    controls: [
      { key: "v_local", label: "Local Parcel Value v_loc", min: 5.0, max: 10.0, step: 0.5 },
      { key: "v_bundle", label: "Global Bundle Bid v_AB", min: 6.0, max: 11.5, step: 0.5 },
    ],
  },
  fwescape: {
    title: "93. Rare Crisis Escapes via Freidlin-Wentzell Quasipotential",
    note: "Computes exact Landau double-well instanton quasipotential V(1,0) = 2*Delta_U, Eyring-Kramers mean escape time, and exact Arrhenius halving-noise log-ratio 3*V/eps^2.",
    endpoint: "/api/rare-crisis-escape-rates",
    defaults: { stiffness_a: 4.0, noise_eps: 1.0 },
    presets: [
      { label: "Canonical Well (a=4, eps=1)", values: { stiffness_a: 4.0, noise_eps: 1.0 } },
      { label: "Deep Barrier (a=8, eps=0.8)", values: { stiffness_a: 8.0, noise_eps: 0.8 } },
    ],
    controls: [
      { key: "stiffness_a", label: "Stability Well Stiffness a", min: 2.0, max: 10.0, step: 0.5 },
      { key: "noise_eps", label: "Macro Noise Intensity eps", min: 0.45, max: 2.0, step: 0.05 },
    ],
  },
  graphonmfg: {
    title: "94. Heterogeneous Commuting via Rank-2 Graphon MFG",
    note: "Solves the continuum 2-block Graphon Mean-Field Game operator W(x,y) exactly via aggregate/polarization eigenvalues, Banach contraction rate beta*lambda_+ < 1, and 60-step Picard convergence.",
    endpoint: "/api/heterogeneous-graphon-commuting",
    defaults: { w_in: 0.80, w_out: 0.20, coupling_beta: 0.50, h_core: 4.0, h_periph: 2.0 },
    presets: [
      { label: "Homophilic Metro (0.8 / 0.2)", values: { w_in: 0.80, w_out: 0.20, coupling_beta: 0.50, h_core: 4.0, h_periph: 2.0 } },
      { label: "Integrated Metro (0.6 / 0.5)", values: { w_in: 0.60, w_out: 0.50, coupling_beta: 0.50, h_core: 4.0, h_periph: 2.0 } },
    ],
    controls: [
      { key: "w_in", label: "Intra-Block Density w_in", min: 0.30, max: 1.00, step: 0.05 },
      { key: "w_out", label: "Cross-Block Density w_out", min: 0.05, max: 0.60, step: 0.05 },
      { key: "coupling_beta", label: "Peer Coupling beta", min: 0.10, max: 0.85, step: 0.05 },
    ],
  },
  cramer: {
    title: "95. Cramer-Sanov Large Deviations & Chernoff Tail Risk",
    note: "Verifies exact coincidence of the Legendre-Fenchel Cramer rate I(x) with Sanov relative entropy D_KL, Pinsker quadratic lower bound 2(x-p)^2, and exact combinatorial binomial tail vs Chernoff upper bound exp(-n I(x)).",
    endpoint: "/api/cramer-sanov-tail-risk",
    defaults: { base_prob_p: 0.25, threshold_x: 0.50, sample_n: 20 },
    presets: [
      { label: "Canonical Default Tail (p=0.25, x=0.50)", values: { base_prob_p: 0.25, threshold_x: 0.50, sample_n: 20 } },
      { label: "Extreme Tail (p=0.15, x=0.55)", values: { base_prob_p: 0.15, threshold_x: 0.55, sample_n: 30 } },
    ],
    controls: [
      { key: "base_prob_p", label: "Baseline Event Prob p", min: 0.10, max: 0.45, step: 0.05 },
      { key: "threshold_x", label: "Tail Threshold x", min: 0.35, max: 0.85, step: 0.05 },
      { key: "sample_n", label: "Portfolio Size n", min: 10, max: 40, step: 5 },
    ],
  },
  arrow: {
    title: "96. Participatory Budgeting: Arrow, Sen, Gibbard & Black Median",
    note: "Exhibits exact finite witnesses for Arrow/Condorcet cycling, Sen's Liberal Paradox, and Gibbard-Satterthwaite Borda manipulation (+1 gain), contrasted with Black's single-peaked median-voter strategyproofness (0.0 gain) vs manipulable mean.",
    endpoint: "/api/participatory-budgeting-impossibility",
    defaults: { peak0: 1.0, peak1: 4.0, peak2: 9.0 },
    presets: [
      { label: "Canonical Peaks (1, 4, 9)", values: { peak0: 1.0, peak1: 4.0, peak2: 9.0 } },
      { label: "Skewed Coalition (1, 2, 10)", values: { peak0: 1.0, peak1: 2.0, peak2: 10.0 } },
    ],
    controls: [
      { key: "peak0", label: "Voter 0 Peak", min: 0.0, max: 4.0, step: 0.5 },
      { key: "peak1", label: "Voter 1 Peak", min: 2.0, max: 8.0, step: 0.5 },
      { key: "peak2", label: "Voter 2 Peak", min: 6.0, max: 11.0, step: 0.5 },
    ],
  },
  dec: {
    title: "97. Discrete Exterior Calculus (DEC) Urban Heat-Island Flux",
    note: "Constructs exact circumcentric Hodge stars and coboundaries d0, d1 on a 2-triangle urban block complex: certifies exact nilpotency d1*d0=0, Discrete Stokes interior cancellation, and cotangent Dirichlet energy 12*sqrt(3).",
    endpoint: "/api/dec-urban-heat-island-flux",
    defaults: { side_length_L: 2.0, peak_temp_u2: 6.0 },
    presets: [
      { label: "Canonical Block (L=2, u2=6)", values: { side_length_L: 2.0, peak_temp_u2: 6.0 } },
      { label: "Heatwave Spike (L=2, u2=12)", values: { side_length_L: 2.0, peak_temp_u2: 12.0 } },
    ],
    controls: [
      { key: "side_length_L", label: "Block Edge Length L", min: 1.0, max: 6.0, step: 0.5 },
      { key: "peak_temp_u2", label: "Core Heat Excess u2", min: 1.0, max: 15.0, step: 1.0 },
    ],
  },
  hactfp: {
    title: "98. Scharfetter-Gummel HACT Fokker-Planck Wealth PDE",
    note: "Solves the continuous-time heterogeneous-agent Fokker-Planck PDE via exact Bernoulli-function Scharfetter-Gummel finite volumes: certifies exact discrete Boltzmann detailed balance, mass conservation, and positivity at Pe=9 > 2.",
    endpoint: "/api/fokker-planck-heterogeneous-agents",
    defaults: { drift_kappa: 2.0, diffusion_D: 0.25, target_wbar: 2.5 },
    presets: [
      { label: "High-Peclet HACT (Pe=9)", values: { drift_kappa: 2.0, diffusion_D: 0.25, target_wbar: 2.5 } },
      { label: "Diffusive Regime (D=1.0)", values: { drift_kappa: 2.0, diffusion_D: 1.00, target_wbar: 2.5 } },
    ],
    controls: [
      { key: "drift_kappa", label: "Savings Mean-Reversion kappa", min: 0.5, max: 4.0, step: 0.25 },
      { key: "diffusion_D", label: "Idiosyncratic Diffusion D", min: 0.15, max: 1.50, step: 0.05 },
      { key: "target_wbar", label: "Target Wealth w_bar", min: 1.5, max: 3.5, step: 0.25 },
    ],
  },
  percolate: {
    title: "99. Bethe-Lattice & Molloy-Reed Cascading Grid Percolation",
    note: "Solves the exact self-consistency bond percolation phase transition p_c = 1/(z-1), giant component S(3/4) = 26/27, exact critical slope 12.0 at z=3, and Molloy-Reed heterogeneous threshold 1/4.",
    endpoint: "/api/cascading-grid-percolation",
    defaults: { degree_z: 3, bond_prob_p: 0.75 },
    presets: [
      { label: "Supercritical Cubic Grid (z=3, p=0.75)", values: { degree_z: 3, bond_prob_p: 0.75 } },
      { label: "High-Degree Grid (z=5, p=0.45)", values: { degree_z: 5, bond_prob_p: 0.45 } },
    ],
    controls: [
      { key: "degree_z", label: "Grid Coordination z", min: 3, max: 6, step: 1 },
      { key: "bond_prob_p", label: "Active Link Prob p", min: 0.10, max: 0.95, step: 0.05 },
    ],
  },
  votingpwr: {
    title: "100. Weighted Governance Power: Shapley-Shubik & Banzhaf",
    note: "Exhaustively enumerates all 24 permutations and 16 coalitions on 4-member governance councils [q; w]: certifies exact Shapley-Shubik (2/3,1/6,1/6,0) vs Banzhaf (3/5,1/5,1/5,0), 1/15 divergence, Veto, and Dummy-Player paradox.",
    endpoint: "/api/weighted-voting-governance-power",
    defaults: { quota_q: 6, w0: 4, w1: 2, w2: 2, w3: 1 },
    presets: [
      { label: "EEC Dummy Paradox [6; 4,2,2,1]", values: { quota_q: 6, w0: 4, w1: 2, w2: 2, w3: 1 } },
      { label: "Supermajority [7; 4,3,2,1]", values: { quota_q: 7, w0: 4, w1: 3, w2: 2, w3: 1 } },
    ],
    controls: [
      { key: "quota_q", label: "Passing Quota q", min: 5, max: 9, step: 1 },
      { key: "w0", label: "Anchor Weight w0", min: 2, max: 6, step: 1 },
      { key: "w3", label: "Minor Member w3", min: 1, max: 3, step: 1 },
    ],
  },
  ergodicity: {
    title: "101. Ergodicity Economics & Exact Kelly Leverage",
    note: "Separates multiplicative time-average growth g_time(f) from ensemble-average expectation g_ens(f): full stake (+50%/-40%) exhibits positive expectation ln(1.05) yet almost-sure ruin (1/2)*ln(0.90) < 0, cured by exact Kelly f* = 1/4.",
    endpoint: "/api/ergodicity-kelly-growth",
    defaults: { r_up: 0.50, r_dn: 0.40, leverage_f: 0.25 },
    presets: [
      { label: "Peters Coin Toss (f*=0.25)", values: { r_up: 0.50, r_dn: 0.40, leverage_f: 0.25 } },
      { label: "Full-Stake Ruin (f=1.00)", values: { r_up: 0.50, r_dn: 0.40, leverage_f: 1.00 } },
    ],
    controls: [
      { key: "r_up", label: "Upside Return r_up", min: 0.30, max: 0.80, step: 0.05 },
      { key: "r_dn", label: "Downside Loss r_dn", min: 0.15, max: 0.50, step: 0.05 },
      { key: "leverage_f", label: "Stake Fraction f", min: 0.00, max: 1.00, step: 0.05 },
    ],
  },
  contracts: {
    title: "102. Algorithmic Contract Design: Linear vs Optimal",
    note: "Computes exact optimal limited-liability hidden-action contracts, agent information rent p0*c/(p1-p0), first-best surplus decomposition, and the 3-outcome optimal-vs-linear approximation gap 18/13.",
    endpoint: "/api/linear-vs-optimal-contracts",
    defaults: { reward_R: 20.0, effort_cost_c: 3.0, prob_shirk_p0: 0.25, prob_effort_p1: 0.75 },
    presets: [
      { label: "Canonical Moral Hazard (R=20,c=3)", values: { reward_R: 20.0, effort_cost_c: 3.0, prob_shirk_p0: 0.25, prob_effort_p1: 0.75 } },
      { label: "High Effort Cost (c=5)", values: { reward_R: 20.0, effort_cost_c: 5.0, prob_shirk_p0: 0.25, prob_effort_p1: 0.75 } },
    ],
    controls: [
      { key: "reward_R", label: "High Outcome Reward R", min: 12.0, max: 40.0, step: 2.0 },
      { key: "effort_cost_c", label: "Effort Cost c", min: 1.0, max: 7.0, step: 0.5 },
      { key: "prob_effort_p1", label: "Effort Success p1", min: 0.50, max: 0.90, step: 0.05 },
    ],
  },
  clearing: {
    title: "103. Eisenberg-Noe Complete-Lattice Interbank Clearing",
    note: "Solves Knaster-Tarski greatest & least fixed points on a 4-bank directed liability ring: certifies unique clearing p* = (86/15, 118/15, 134/15, 142/15), 4-bank default cascade, and exact 2.0x contagion multiplier.",
    endpoint: "/api/interbank-clearing-lattice",
    defaults: { bank0_cash_e0: 1.0, interbank_share: 0.50 },
    presets: [
      { label: "4-Bank Cascade (e0=1, share=0.5)", values: { bank0_cash_e0: 1.0, interbank_share: 0.50 } },
      { label: "Solvent Ring (e0=5, share=0.5)", values: { bank0_cash_e0: 5.0, interbank_share: 0.50 } },
    ],
    controls: [
      { key: "bank0_cash_e0", label: "Bank 0 Cash Endowment e0", min: 0.0, max: 6.0, step: 0.5 },
      { key: "interbank_share", label: "Interbank Ring Share", min: 0.20, max: 0.80, step: 0.05 },
    ],
  },
  divisia: {
    title: "104. Malaney-Weinstein Divisia Price-Index Gauge Curvature",
    note: "Computes exact closed-loop Divisia inflation holonomy oint A = dw*dx, verifies Stokes 2-form curvature F = dw ^ d(ln p1/p2), Cobb-Douglas zero-curvature flatness, and exact numeraire gauge invariance.",
    endpoint: "/api/malaney-weinstein-price-gauge",
    defaults: { share_swing_dw: 0.25, rel_logprice_dx: 0.80, numeraire_shift: 0.50 },
    presets: [
      { label: "Curved Basket Cycle (dw=0.25,dx=0.8)", values: { share_swing_dw: 0.25, rel_logprice_dx: 0.80, numeraire_shift: 0.50 } },
      { label: "Flat Cobb-Douglas (dw=0)", values: { share_swing_dw: 0.00, rel_logprice_dx: 0.80, numeraire_shift: 0.50 } },
    ],
    controls: [
      { key: "share_swing_dw", label: "Budget Share Swing dw", min: 0.00, max: 0.50, step: 0.05 },
      { key: "rel_logprice_dx", label: "Relative Log-Price dx", min: 0.20, max: 1.60, step: 0.10 },
      { key: "numeraire_shift", label: "Numeraire Gauge Shift phi", min: 0.00, max: 1.50, step: 0.10 },
    ],
  },
  tasep: {
    title: "105. TASEP Matrix Product Ansatz Corridor Phase Diagram",
    note: "Solves the Derrida-Evans-Hakim-Pasquier open-boundary TASEP phase diagram (LD, HD, Maximal-Current J_max=1/4, Shock line alpha=beta<1/2) plus exact finite-L MC current (L+2)/(2*(2L+1)) and particle-hole symmetry.",
    endpoint: "/api/tasep-corridor-phase-diagram",
    defaults: { alpha: 0.30, beta: 0.60, length_L: 10 },
    presets: [
      { label: "Low-Density Corridor (0.3, 0.6)", values: { alpha: 0.30, beta: 0.60, length_L: 10 } },
      { label: "Maximal-Current Plateau (0.75, 0.8)", values: { alpha: 0.75, beta: 0.80, length_L: 10 } },
    ],
    controls: [
      { key: "alpha", label: "Entry Rate alpha", min: 0.10, max: 0.95, step: 0.05 },
      { key: "beta", label: "Exit Rate beta", min: 0.10, max: 0.95, step: 0.05 },
      { key: "length_L", label: "Corridor Length L", min: 4, max: 50, step: 2 },
    ],
  },
  hawkes: {
    title: "106. Self-Exciting Hawkes Orderbook Branching Endogeneity",
    note: "Quantifies Galton-Watson branching endogeneity n=alpha/beta in limit order books: exact stationary rate mu/(1-n), cluster size 1/(1-n), super-Poisson Fano factor 1/(1-n)^2, and zero-frequency Bartlett spectral divergence.",
    endpoint: "/api/hawkes-orderbook-branching",
    defaults: { baseline_mu: 2.0, excitation_alpha: 3.0, decay_beta: 5.0 },
    presets: [
      { label: "Endogenous Orderbook (n=0.60)", values: { baseline_mu: 2.0, excitation_alpha: 3.0, decay_beta: 5.0 } },
      { label: "Near-Critical Reflexive (n=0.80)", values: { baseline_mu: 2.0, excitation_alpha: 4.0, decay_beta: 5.0 } },
    ],
    controls: [
      { key: "baseline_mu", label: "Exogenous Arrival mu", min: 0.5, max: 5.0, step: 0.5 },
      { key: "excitation_alpha", label: "Self-Excitation alpha", min: 0.0, max: 4.25, step: 0.25 },
      { key: "decay_beta", label: "Memory Decay beta", min: 4.5, max: 10.0, step: 0.5 },
    ],
  },
  contact: {
    title: "107. 5D Contact Geometry Thermodynamics & Legendrian Metabolism",
    note: "Certifies 5D contact manifold (R^5, eta = dU - TdS + PdV) Legendrian equilibrium on homogeneous urban energy U = c0*S^2/V: exact Euler relation U=TS-PV, Gibbs-Duhem S*dT-V*dP=0, and Weinhold Hessian scale null mode.",
    endpoint: "/api/contact-legendrian-metabolism",
    defaults: { stiffness_c0: 1.0, entropy_S: 4.0, volume_V: 2.0 },
    presets: [
      { label: "Canonical Legendrian (S=4,V=2)", values: { stiffness_c0: 1.0, entropy_S: 4.0, volume_V: 2.0 } },
      { label: "Compact Dense City (S=5,V=1.5)", values: { stiffness_c0: 1.0, entropy_S: 5.0, volume_V: 1.5 } },
    ],
    controls: [
      { key: "stiffness_c0", label: "Metabolic Stiffness c0", min: 0.5, max: 3.0, step: 0.25 },
      { key: "entropy_S", label: "Entropy S", min: 2.0, max: 8.0, step: 0.5 },
      { key: "volume_V", label: "Urban Footprint V", min: 1.0, max: 6.0, step: 0.5 },
    ],
  },
  facloc: {
    title: "108. Strategyproof Facility Location Without Money",
    note: "Audits Procaccia-Tennenholtz money-free siting on 4 strategic citizens: 1-facility median achieves exact 1.0 optimality & 0 manipulation gain; 2-facility endpoints vs Lu-Sun-Wang-Zhu Proportional exact expected ratio.",
    endpoint: "/api/strategyproof-two-facility-siting",
    defaults: { x1: 2.0, x2: 4.0, x3: 10.0 },
    presets: [
      { label: "Canonical Asymmetric (0,2,4,10)", values: { x1: 2.0, x2: 4.0, x3: 10.0 } },
      { label: "Worst-Case Tight Bound (0,5,5,10)", values: { x1: 4.5, x2: 5.0, x3: 10.0 } },
    ],
    controls: [
      { key: "x1", label: "Citizen 1 Position x1", min: 1.0, max: 4.5, step: 0.5 },
      { key: "x2", label: "Citizen 2 Position x2", min: 4.0, max: 7.5, step: 0.5 },
      { key: "x3", label: "Right Anchor x3", min: 8.5, max: 16.0, step: 0.5 },
    ],
  },
  cluster: {
    title: "109. Type A2 Cluster Algebras & LGV Total-Positivity Supply Flows",
    note: "Certifies Fomin-Zelevinsky A2 pentagon 5-periodicity x_{k+1}=(1+x_k)/x_{k-1}, positive Laurent phenomenon, and Lindstrom-Gessel-Viennot 2x2 planar DAG total positivity for non-crossing supply flows.",
    endpoint: "/api/total-positivity-supply-flows",
    defaults: { seed_x1: 2.0, seed_x2: 3.0, lgv_w1: 2.0, lgv_w4: 3.0 },
    presets: [
      { label: "Integer Pentagon (2,3 -> 2,1,1)", values: { seed_x1: 2.0, seed_x2: 3.0, lgv_w1: 2.0, lgv_w4: 3.0 } },
      { label: "Fibonacci Unit Seed (1,1)", values: { seed_x1: 1.0, seed_x2: 1.0, lgv_w1: 2.0, lgv_w4: 3.0 } },
    ],
    controls: [
      { key: "seed_x1", label: "Initial Seed x1", min: 0.5, max: 5.0, step: 0.5 },
      { key: "seed_x2", label: "Initial Seed x2", min: 0.5, max: 5.0, step: 0.5 },
      { key: "lgv_w1", label: "LGV Source Weight w1", min: 0.5, max: 5.0, step: 0.5 },
    ],
  },
  sparsify: {
    title: "110. Spielman-Srivastava Spectral Transit Sparsification",
    note: "Computes exact trace-preserving Loewner spectral bounds (1-eps)L_G <= L_H <= (1+eps)L_G across K4 -> C4 transit sparsification, Foster effective-resistance sum n-1=3, and condition number (1+d)/(1-d/2).",
    endpoint: "/api/spectral-transit-sparsification",
    defaults: { sparsify_delta: 0.25 },
    presets: [
      { label: "Balanced Sparsifier (delta=0.25)", values: { sparsify_delta: 0.25 } },
      { label: "Pure 4-Edge C4 Cut (delta=0.50)", values: { sparsify_delta: 0.50 } },
    ],
    controls: [
      { key: "sparsify_delta", label: "Chord Sparsification delta", min: 0.00, max: 0.50, step: 0.05 },
    ],
  },
  zigzag: {
    title: "111. Dynamic Zigzag Persistence Corridor Topology",
    note: "Tracks Carlsson-de Silva A5 quiver zigzag homology across opening and closing urban transit links: certifies Gabriel indecomposable H1 interval barcodes {[1,1],[3,3],[3,4]} and exact Euler-Poincare invariance.",
    endpoint: "/api/dynamic-zigzag-corridor-topology",
    defaults: { chord_present: 1 },
    presets: [
      { label: "With Express Chord (3 Bars, Len=4)", values: { chord_present: 1 } },
      { label: "Without Chord (2 Bars, Len=2)", values: { chord_present: 0 } },
    ],
    controls: [
      { key: "chord_present", label: "Express Chord at t=3 (0/1)", min: 0, max: 1, step: 1 },
    ],
  },
  walras: {
    title: "112. Debreu-Dierker Algebraic Walrasian Multiplicity & Index",
    note: "Solves depressed cubic excess demand Z(p) = -p^3 + a*p + b via exact Cardano/Vieta roots: certifies cusp bifurcation Delta = 4a^3 - 27b^2 = 0 and universal Poincare-Hopf / Dierker index sum +1.",
    endpoint: "/api/algebraic-walrasian-multiplicity",
    defaults: { linear_a: 3.0, shift_b: 0.0 },
    presets: [
      { label: "3 Equilibria (a=3, b=0, Delta=108)", values: { linear_a: 3.0, shift_b: 0.0 } },
      { label: "Cusp Bifurcation (a=3, b=2, Delta=0)", values: { linear_a: 3.0, shift_b: 2.0 } },
    ],
    controls: [
      { key: "linear_a", label: "Cubic Slope Parameter a", min: -1.0, max: 5.0, step: 0.5 },
      { key: "shift_b", label: "Excess Demand Shift b", min: -3.0, max: 3.0, step: 0.5 },
    ],
  },
  sshband: {
    title: "113. SSH Chiral Topological Band & Protected Edge Transit",
    note: "Computes Bloch band dispersion, quantized Zak-Berry phase {0, pi}, discrete Brillouin-zone winding nu in {0, 1}, and exponentially localized zero-energy edge transit modes on the 1D Su-Schrieffer-Heeger chain.",
    endpoint: "/api/topological-edge-transit-modes",
    defaults: { intra_v: 1.0, inter_w: 2.0 },
    presets: [
      { label: "Topological Edge Mode (v=1,w=2)", values: { intra_v: 1.0, inter_w: 2.0 } },
      { label: "Trivial Insulator (v=2,w=1)", values: { intra_v: 2.0, inter_w: 1.0 } },
    ],
    controls: [
      { key: "intra_v", label: "Intracell Coupling v", min: 0.5, max: 3.0, step: 0.25 },
      { key: "inter_w", label: "Intercell Coupling w", min: 0.5, max: 3.0, step: 0.25 },
    ],
  },
  roughvol: {
    title: "114. Rough Heston Volatility & Fractional Volterra Kernel",
    note: "Certifies Gatheral-Jaisson-Rosenbaum rough volatility (H < 1/2): fractional Riemann-Liouville Volterra L2 variance, power-law ATM skew explosion tau^(H-1/2), and exact H=1/2 Brownian collapse.",
    endpoint: "/api/rough-heston-microstructure",
    defaults: { hurst_H: 0.25, skew_c: 1.0, horizon_T: 1.0 },
    presets: [
      { label: "Rough Market (H=0.25)", values: { hurst_H: 0.25, skew_c: 1.0, horizon_T: 1.0 } },
      { label: "Classical Brownian (H=0.50)", values: { hurst_H: 0.50, skew_c: 1.0, horizon_T: 1.0 } },
    ],
    controls: [
      { key: "hurst_H", label: "Hurst Exponent H", min: 0.10, max: 0.50, step: 0.05 },
      { key: "horizon_T", label: "Maturity Horizon T", min: 0.5, max: 3.0, step: 0.25 },
    ],
  },
  covercrp: {
    title: "115. Cover Universal Portfolio & Shannon's Demon CRP",
    note: "Demonstrates Shannon's Demon volatility pumping on zero-return oscillatory assets (u=2, d=1/2): 50/50 CRP achieves exact 9/8 cycle wealth while Cover's uniform-prior universal portfolio achieves 13/12 and 47/40 with sublinear regret.",
    endpoint: "/api/cover-universal-rebalancing",
    defaults: { up_u: 2.0, down_d: 0.5, weight_b: 0.5 },
    presets: [
      { label: "Shannon's Demon 50/50 (9/8)", values: { up_u: 2.0, down_d: 0.5, weight_b: 0.5 } },
      { label: "High Volatility (u=3, d=1/3)", values: { up_u: 3.0, down_d: 0.3333, weight_b: 0.5 } },
    ],
    controls: [
      { key: "up_u", label: "Up-Step Factor u", min: 1.5, max: 3.5, step: 0.25 },
      { key: "down_d", label: "Down-Step Factor d", min: 0.30, max: 0.80, step: 0.05 },
      { key: "weight_b", label: "Rebalance Weight b", min: 0.0, max: 1.0, step: 0.10 },
    ],
  },
  ttcbarter: {
    title: "116. Barter Housing & Kidney Exchange Gale TTC Unique Core",
    note: "Runs Gale's Top Trading Cycles on a 4-agent Shapley-Scarf barter market and exhaustively audits all 24 permutations and 15 nonempty coalitions to prove exact Core uniqueness, Pareto efficiency, and individual rationality.",
    endpoint: "/api/barter-housing-top-trading-cycles",
    defaults: { cycle_mode: 0 },
    presets: [
      { label: "3-Cycle + Singleton (2 Rounds)", values: { cycle_mode: 0 } },
      { label: "Full 4-Cycle (1 Round, All #1)", values: { cycle_mode: 1 } },
    ],
    controls: [
      { key: "cycle_mode", label: "Cycle Topology (0=3-Cycle, 1=4-Cycle)", min: 0, max: 1, step: 1 },
    ],
  },
  kppwave: {
    title: "117. Urban Sprawl Fisher-KPP Reaction-Diffusion Front",
    note: "Certifies Fisher-KPP pulled-front minimal speed c_min = 2*sqrt(r*D), subcritical positivity violation, and exact zero-residual Ablowitz-Zeppetella nonlinear traveling wave solution at c_AZ = (5/sqrt(6))*sqrt(r*D).",
    endpoint: "/api/urban-sprawl-kpp-front",
    defaults: { growth_r: 2.0, diffusion_D: 2.0 },
    presets: [
      { label: "Canonical Sprawl (r=2, D=2 -> c=4)", values: { growth_r: 2.0, diffusion_D: 2.0 } },
      { label: "Rapid Diffusion (r=2, D=4.5)", values: { growth_r: 2.0, diffusion_D: 4.5 } },
    ],
    controls: [
      { key: "growth_r", label: "Urban Growth Rate r", min: 0.5, max: 6.0, step: 0.5 },
      { key: "diffusion_D", label: "Spatial Diffusion D", min: 0.5, max: 6.0, step: 0.5 },
    ],
  },
  qot: {
    title: "118. Noncommutative 1-Qubit Quantum Risk Optimal Transport",
    note: "Computes exact 1-qubit Bloch trace distance T(rho,sigma), Uhlmann fidelity F, noncommutative Frobenius commutator ||[rho,sigma]||_F, Bures distance, and verifies the universal Fuchs-van de Graaf sandwich 1-sqrt(F) <= T <= sqrt(1-F).",
    endpoint: "/api/noncommutative-quantum-risk-ot",
    defaults: { bloch_rx: 0.60, bloch_sz: 0.80 },
    presets: [
      { label: "3-4-5 Noncommuting (T=0.5, F=0.74)", values: { bloch_rx: 0.60, bloch_sz: 0.80 } },
      { label: "Commuting Classical (rx=0)", values: { bloch_rx: 0.00, bloch_sz: 0.80 } },
    ],
    controls: [
      { key: "bloch_rx", label: "State rho Bloch x (rx)", min: 0.00, max: 0.95, step: 0.05 },
      { key: "bloch_sz", label: "State sigma Bloch z (sz)", min: 0.05, max: 0.95, step: 0.05 },
    ],
  },
  clincher: {
    title: "119. Ausubel-Dobzinski Budget-Constrained Clinching Auctions",
    note: "Solves the continuous clock adaptive clinching auction under hard financial budgets: eliminates classical VCG budget violation while delivering exact DSIC, Pareto-optimal allocations x1=B1/v2, x2=1-B1/v2 and revenue B1*(1+ln(v2/B1)).",
    endpoint: "/api/ausubel-clinching-budget-auctions",
    defaults: { val_v1: 10.0, budget_B1: 4.0, val_v2: 6.0, budget_B2: 8.0 },
    presets: [
      { label: "Tight Winner Budget (B1=4 < v2=6)", values: { val_v1: 10.0, budget_B1: 4.0, val_v2: 6.0, budget_B2: 8.0 } },
      { label: "Severe Liquidity Crunch (B1=2)", values: { val_v1: 10.0, budget_B1: 2.0, val_v2: 6.0, budget_B2: 8.0 } },
    ],
    controls: [
      { key: "budget_B1", label: "Bidder 1 Budget B1", min: 1.0, max: 5.5, step: 0.5 },
      { key: "val_v1", label: "Bidder 1 Value v1", min: 7.0, max: 16.0, step: 1.0 },
      { key: "val_v2", label: "Bidder 2 Value v2", min: 5.0, max: 8.0, step: 0.5 },
    ],
  },
  helmholtz: {
    title: "120. 2D Discrete Torus Urban Wind Helmholtz-Hodge Decomposition",
    note: "Projects any 8-edge wind/traffic 1-cochain on the 2x2 periodic urban torus T^2 into mutually orthogonal Gradient (im d0), Curl (im d1^T), and 2D Harmonic (ker d0^T intersect ker d1) subspaces with exact 3-way Parseval energy conservation.",
    endpoint: "/api/urban-wind-corridor-helmholtz",
    defaults: { grad_amp: 1.0, curl_amp: 1.0, harm_x: 1.5, harm_y: 0.5 },
    presets: [
      { label: "Balanced 3-Way Field (E=34)", values: { grad_amp: 1.0, curl_amp: 1.0, harm_x: 1.5, harm_y: 0.5 } },
      { label: "Pure Harmonic Prevailing Wind", values: { grad_amp: 0.0, curl_amp: 0.0, harm_x: 2.0, harm_y: 1.0 } },
    ],
    controls: [
      { key: "grad_amp", label: "Gradient Potential Amplitude", min: 0.0, max: 3.0, step: 0.25 },
      { key: "curl_amp", label: "Vortex Stream Amplitude", min: 0.0, max: 3.0, step: 0.25 },
      { key: "harm_x", label: "Harmonic East-West Wind hx", min: 0.0, max: 3.0, step: 0.25 },
    ],
  },
  blahut: {
    title: "121. Sims Rational Inattention: Blahut-Arimoto & Water-Filling",
    note: "Converges iterative Blahut-Arimoto to exact BSC(p) capacity 1 - H2(p) bits with zero sandwich gap, and computes optimal 2-channel Gaussian attention water-filling strictly dominating uniform attention.",
    endpoint: "/api/rational-inattention-capacity",
    defaults: { bsc_error_p: 0.25, power_budget_P: 4.0, noise_s1: 1.0, noise_s2: 3.0 },
    presets: [
      { label: "Canonical BSC(1/4) & WF (P=4)", values: { bsc_error_p: 0.25, power_budget_P: 4.0, noise_s1: 1.0, noise_s2: 3.0 } },
      { label: "High Attention Budget (P=8)", values: { bsc_error_p: 0.10, power_budget_P: 8.0, noise_s1: 1.0, noise_s2: 3.0 } },
    ],
    controls: [
      { key: "bsc_error_p", label: "BSC Flip Error p", min: 0.05, max: 0.45, step: 0.05 },
      { key: "power_budget_P", label: "Attention Power Budget P", min: 3.0, max: 12.0, step: 1.0 },
    ],
  },
  curieweiss: {
    title: "122. Herding Curie-Weiss Mean-Field Magnetization",
    note: "Solves the Curie-Weiss mean-field self-consistency equation m = tanh(beta*J*m) across the pitchfork phase transition K = beta*J = 1: certifies exact subcritical susceptibility beta/(1-K) and ferromagnetic free-energy symmetry breaking.",
    endpoint: "/api/herding-curie-weiss-magnetization",
    defaults: { beta: 1.5, coupling_J: 1.0 },
    presets: [
      { label: "Herding Ferromagnet (K=1.5)", values: { beta: 1.5, coupling_J: 1.0 } },
      { label: "Uncorrelated Paramagnet (K=0.5)", values: { beta: 0.5, coupling_J: 1.0 } },
    ],
    controls: [
      { key: "beta", label: "Choice Intensity beta", min: 0.30, max: 2.50, step: 0.10 },
      { key: "coupling_J", label: "Peer Herding Coupling J", min: 0.50, max: 2.00, step: 0.25 },
    ],
  },
  cournot: {
    title: "123. Singh-Vives Differentiated Oligopoly Cournot-Bertrand Duality",
    note: "Proves exact Singh-Vives duality across substitutes (gamma > 0) and complements (gamma < 0): Bertrand always delivers lower prices & higher output, while profit reverses cleanly as 2*M^2*gamma^3 / ((1+g)(4-g^2)^2).",
    endpoint: "/api/differentiated-oligopoly-duality",
    defaults: { market_M: 12.0, gamma: 0.50 },
    presets: [
      { label: "Substitutes (gamma=+0.5: pi_C > pi_B)", values: { market_M: 12.0, gamma: 0.50 } },
      { label: "Complements (gamma=-0.5: pi_B > pi_C)", values: { market_M: 12.0, gamma: -0.50 } },
    ],
    controls: [
      { key: "gamma", label: "Differentiation gamma (<0 Comp, >0 Sub)", min: -0.60, max: 0.60, step: 0.10 },
      { key: "market_M", label: "Net Market Size M = a - c", min: 6.0, max: 24.0, step: 2.0 },
    ],
  },
  siscontrol: {
    title: "124. Spectral SIS Urban Transit Epidemic Threshold & Hub Fragility",
    note: "Contrasts Star Hub K_{1,m} (threshold 1/sqrt(m)) against a 2-regular Ring Mesh (threshold 1/2) with exact closed-form NIMFA endemic equilibrium: at m=9, tau=0.5 the ring is disease-free while the star sustains (5/11, 5/27) infection.",
    endpoint: "/api/urban-transit-sis-threshold",
    defaults: { hub_spokes_m: 9, infection_tau: 0.50 },
    presets: [
      { label: "Hub Fragility Paradox (m=9, tau=0.5)", values: { hub_spokes_m: 9, infection_tau: 0.50 } },
      { label: "Mega-Hub 16 Spokes (m=16, tau=0.4)", values: { hub_spokes_m: 16, infection_tau: 0.40 } },
    ],
    controls: [
      { key: "hub_spokes_m", label: "Central Hub Spokes m", min: 4, max: 25, step: 1 },
      { key: "infection_tau", label: "Effective Infection Ratio tau", min: 0.20, max: 1.10, step: 0.05 },
    ],
  },
  netcalc: {
    title: "125. Min-Plus Tropical Transit Network Calculus (PBOO)",
    note: "Certifies Le Boudec-Thiran min-plus inf-convolution (beta1 (x) beta2)(t) = min(R1,R2)*max(0, t-T1-T2), Pay-Bursts-Only-Once worst-case delay savings over naive additive bounds, and exact maximum transit backlog.",
    endpoint: "/api/minplus-transit-network-calculus",
    defaults: { burst_b: 6.0, rate_r: 2.0, rate_R1: 4.0, lat_T1: 1.0, rate_R2: 3.0, lat_T2: 2.0 },
    presets: [
      { label: "Tandem Bottleneck (D_PBOO=5, B=12)", values: { burst_b: 6.0, rate_r: 2.0, rate_R1: 4.0, lat_T1: 1.0, rate_R2: 3.0, lat_T2: 2.0 } },
      { label: "Peak Rush Burst (b=12)", values: { burst_b: 12.0, rate_r: 2.0, rate_R1: 4.0, lat_T1: 1.0, rate_R2: 3.0, lat_T2: 2.0 } },
    ],
    controls: [
      { key: "burst_b", label: "Arrival Burst b", min: 2.0, max: 16.0, step: 1.0 },
      { key: "rate_R2", label: "Bottleneck Service Rate R2", min: 2.5, max: 6.0, step: 0.5 },
      { key: "lat_T2", label: "Hub 2 Latency T2", min: 0.5, max: 4.0, step: 0.5 },
    ],
  },
  noethergro: {
    title: "126. Sato-Weitzman Noether Conservation in Optimal Growth",
    note: "Audits exact Lie-symmetry conservation invariants I1 = c/k == rho and I2 = lam*k == 1/rho along balanced AK growth, plus Weitzman's Green-NNP Hamiltonian theorem H_CV(t) == rho*W(t) with zero orbital drift.",
    endpoint: "/api/sato-noether-growth-invariants",
    defaults: { productivity_A: 0.08, discount_rho: 0.04, init_k0: 10.0 },
    presets: [
      { label: "Balanced 50% Saving (A=0.08, rho=0.04)", values: { productivity_A: 0.08, discount_rho: 0.04, init_k0: 10.0 } },
      { label: "High-Growth Regime (A=0.12, rho=0.03)", values: { productivity_A: 0.12, discount_rho: 0.03, init_k0: 10.0 } },
    ],
    controls: [
      { key: "productivity_A", label: "Capital Productivity A", min: 0.06, max: 0.18, step: 0.01 },
      { key: "discount_rho", label: "Time Preference rho", min: 0.02, max: 0.05, step: 0.01 },
    ],
  },
  cheeger: {
    title: "127. Alon-Milman-Chung Spectral District Cheeger Partition",
    note: "Computes exact closed-form normalized Laplacian Fiedler eigenvalue lambda_2 = (11-sqrt(73))/12 on a 6-node urban barbell K3--w--K3, verifies explicit 6x6 eigenvector residual, sign-cut bisection, and Cheeger sandwich lambda_2/2 <= h_G <= sqrt(2*lambda_2).",
    endpoint: "/api/spectral-district-partitioning",
    defaults: { bridge_weight_w: 1.0 },
    presets: [
      { label: "Unit Bridge (h_G=1/7, lam2=0.2047)", values: { bridge_weight_w: 1.0 } },
      { label: "Weak Bottleneck Bridge (w=0.25)", values: { bridge_weight_w: 0.25 } },
    ],
    controls: [
      { key: "bridge_weight_w", label: "Inter-District Bridge Weight w", min: 0.25, max: 2.50, step: 0.25 },
    ],
  },
  myersatt: {
    title: "128. Myerson-Satterthwaite Bilateral Trade Impossibility",
    note: "Certifies exact VCG budget deficit -1/6 impossibility for Uniform[0,1] bilateral trade, exact virtual-surplus factorization BB(delta) = (4d-1)(1-d)^2/6, and Chatterjee-Samuelson second-best efficiency 27/32 at delta* = 1/4.",
    endpoint: "/api/bilateral-trade-impossibility",
    defaults: { scale_L: 1.0, threshold_delta: 0.25 },
    presets: [
      { label: "Chatterjee-Samuelson Opt (delta=0.25)", values: { scale_L: 1.0, threshold_delta: 0.25 } },
      { label: "First-Best VCG Deficit (delta=0.00)", values: { scale_L: 1.0, threshold_delta: 0.00 } },
    ],
    controls: [
      { key: "threshold_delta", label: "Trade Gap Threshold delta", min: 0.00, max: 0.75, step: 0.05 },
      { key: "scale_L", label: "Valuation Support Scale L", min: 1.0, max: 10.0, step: 1.0 },
    ],
  },
  fptdefault: {
    title: "129. Kramers-Moyal First-Passage Structural Default Barrier",
    note: "Computes exact Inverse Gaussian (Wald) hitting-time density, mean a/mu, variance a*sigma^2/mu^3, Péclet number Pe = a*mu/sigma^2, exact Laplace transform solving the Kolmogorov backward ODE, and two-sided corridor splitting probability.",
    endpoint: "/api/first-passage-default-barrier",
    defaults: { equity_cushion_a: 4.0, erosion_drift_mu: 1.0, asset_vol_sigma: 2.0, risk_free_r: 0.25 },
    presets: [
      { label: "Unit Péclet Default (a=4, mu=1, sig=2)", values: { equity_cushion_a: 4.0, erosion_drift_mu: 1.0, asset_vol_sigma: 2.0, risk_free_r: 0.25 } },
      { label: "High-Péclet Drift (a=6, mu=2, sig=1)", values: { equity_cushion_a: 6.0, erosion_drift_mu: 2.0, asset_vol_sigma: 1.0, risk_free_r: 0.50 } },
    ],
    controls: [
      { key: "equity_cushion_a", label: "Barrier Distance a", min: 1.0, max: 7.0, step: 0.5 },
      { key: "erosion_drift_mu", label: "Distress Drift mu", min: 0.25, max: 2.5, step: 0.25 },
      { key: "asset_vol_sigma", label: "Volatility sigma", min: 0.5, max: 3.0, step: 0.25 },
      { key: "risk_free_r", label: "Discount Rate r", min: 0.05, max: 1.0, step: 0.05 },
    ],
  },
  morseflow: {
    title: "130. Forman Discrete Morse Urban Terrain Watershed Flow",
    note: "Constructs an explicit acyclic Forman discrete gradient vector field on 3x3 urban disk (chi=1) and periodic torus (chi=0) complexes, certifying weak & strong Morse inequalities, exact cell-matching accounting, and levee-breach cancellation persistence.",
    endpoint: "/api/morse-terrain-watershed-flow",
    defaults: { catchment_topology: 0, retention_depth: 2.5, levee_saddle_height: 1.5 },
    presets: [
      { label: "Twin-Basin Disk (c=(2,1,0), chi=1)", values: { catchment_topology: 0, retention_depth: 2.5, levee_saddle_height: 1.5 } },
      { label: "Twin-Basin Torus (c=(2,3,1), chi=0)", values: { catchment_topology: 1, retention_depth: 2.5, levee_saddle_height: 1.5 } },
    ],
    controls: [
      { key: "catchment_topology", label: "Topology (0=Disk, 1=Torus)", min: 0, max: 1, step: 1 },
      { key: "retention_depth", label: "Basin Depth d", min: 0.25, max: 4.0, step: 0.25 },
      { key: "levee_saddle_height", label: "Saddle Wall Height b", min: 0.5, max: 3.5, step: 0.25 },
    ],
  },
  renyirisk: {
    title: "131. Rényi Alpha-Divergence Tail-Risk Aggregation",
    note: "Certifies exact order monotonicity D_{1/2} <= D_KL <= D_2 <= D_infty, Bhattacharyya-Hellinger and ln(1+chi^2) bridges, skew symmetry, tensor-product additivity, and strict coarse-graining Data Processing Inequality contraction.",
    endpoint: "/api/renyi-tail-risk-aggregation",
    defaults: { aversion_alpha: 2.0, stressed_crisis_prob: 0.4, baseline_crisis_prob: 0.1 },
    presets: [
      { label: "Chi-Squared Stress (a=2, D2=ln2)", values: { aversion_alpha: 2.0, stressed_crisis_prob: 0.4, baseline_crisis_prob: 0.1 } },
      { label: "Extreme Tail Aversion (a=5.0)", values: { aversion_alpha: 5.0, stressed_crisis_prob: 0.5, baseline_crisis_prob: 0.1 } },
    ],
    controls: [
      { key: "aversion_alpha", label: "Rényi Order alpha", min: 0.5, max: 6.0, step: 0.25 },
      { key: "stressed_crisis_prob", label: "Stressed Crisis p", min: 0.10, max: 0.75, step: 0.05 },
      { key: "baseline_crisis_prob", label: "Baseline Crisis q", min: 0.05, max: 0.40, step: 0.05 },
    ],
  },
  schoolchoice: {
    title: "132. Gale-Shapley Deferred Acceptance vs Boston School Choice",
    note: "Contrasts Boston immediate acceptance (justified envy + strategic manipulability) against Student-Proposing and School-Proposing Deferred Acceptance (0 blocking pairs, 0 unilateral manipulation gain across all 24 misreports, and Knuth-Conway lattice polarization).",
    endpoint: "/api/school-choice-boston-vs-da",
    defaults: { district_mode: 0 },
    presets: [
      { label: "Abdulkadiroglu-Sonmez Boston Failure", values: { district_mode: 0 } },
      { label: "Knuth-Conway Lattice Polarization", values: { district_mode: 1 } },
    ],
    controls: [
      { key: "district_mode", label: "Instance Mode (0=Boston Fail, 1=Lattice)", min: 0, max: 1, step: 1 },
    ],
  },
  maxplussync: {
    title: "133. Max-Plus Tropical Eigen-Synchronization & Rail Buffers",
    note: "Computes Karp's exact critical circuit mean lambda, idempotent normalized Kleene star B*, exact max-plus eigenvector A (x) v = lambda + v, and knock-on delay propagation across a coupled 3-station rail loop.",
    endpoint: "/api/maxplus-rail-buffer-propagation",
    defaults: { leg_ca_min: 6.0, initial_delay_min: 3.0, recovery_buffer_min: 1.5 },
    presets: [
      { label: "3-Cycle Critical (lam=5.0, residual=1.5)", values: { leg_ca_min: 6.0, initial_delay_min: 3.0, recovery_buffer_min: 1.5 } },
      { label: "2-Cycle Express Critical (lam=4.0)", values: { leg_ca_min: 1.5, initial_delay_min: 3.0, recovery_buffer_min: 1.5 } },
    ],
    controls: [
      { key: "leg_ca_min", label: "Return Leg w20 (min)", min: 1.0, max: 9.0, step: 0.5 },
      { key: "initial_delay_min", label: "Initial Shock Delay", min: 0.5, max: 6.0, step: 0.5 },
      { key: "recovery_buffer_min", label: "Recovery Buffer Slack", min: 0.0, max: 4.0, step: 0.5 },
    ],
  },
  boltzmannh: {
    title: "134. Kinetic Wealth Exchange Boltzmann H-Theorem",
    note: "Integrates exact mass- and wealth-conserving discrete binary Boltzmann collisions, certifying analytical dH/dt <= 0, exact relative-entropy Lyapunov identity H(f) - H(f_eq) == D_KL(f || f_eq), and relaxation to geometric Gibbs equilibrium (8,4,2,1)/15.",
    endpoint: "/api/kinetic-wealth-boltzmann-h",
    defaults: { wealth_polarization: 0.6, trade_horizon_T: 6.0 },
    presets: [
      { label: "Polarized Relaxation (p=0.6, T=6)", values: { wealth_polarization: 0.6, trade_horizon_T: 6.0 } },
      { label: "Strong Polarization (p=0.8, T=10)", values: { wealth_polarization: 0.8, trade_horizon_T: 10.0 } },
    ],
    controls: [
      { key: "wealth_polarization", label: "Initial Polarization p", min: 0.05, max: 0.85, step: 0.05 },
      { key: "trade_horizon_T", label: "Relaxation Horizon T", min: 1.0, max: 14.0, step: 1.0 },
    ],
  },
  w2bary: {
    title: "135. 2-Wasserstein Multimodal Travel-Time Fréchet Barycenter",
    note: "Certifies Agueh-Carlier Bures-Wasserstein barycenter fusion vs naive Euclidean mixtures, proving the exact identity Var_mix - (sigma_bary)^2 == lambda*(1-lambda)*W2^2 == Fréchet optimal transport objective along a constant-speed geodesic.",
    endpoint: "/api/wasserstein-multimodal-barycenter",
    defaults: { bus_mode_share: 0.5, bus_mean_min: 8.0, bus_std_min: 3.0 },
    presets: [
      { label: "Midpoint Fusion (W2^2=40, Infl=10)", values: { bus_mode_share: 0.5, bus_mean_min: 8.0, bus_std_min: 3.0 } },
      { label: "Quarter Share (lam=0.25, Infl=7.5)", values: { bus_mode_share: 0.25, bus_mean_min: 8.0, bus_std_min: 3.0 } },
    ],
    controls: [
      { key: "bus_mode_share", label: "Mode Share lambda", min: 0.05, max: 0.95, step: 0.05 },
      { key: "bus_mean_min", label: "Bus Mean Travel Time", min: 4.0, max: 14.0, step: 1.0 },
      { key: "bus_std_min", label: "Bus Std Dispersion", min: 1.0, max: 5.0, step: 0.5 },
    ],
  },
  rubinstein: {
    title: "136. Rubinstein Alternating-Offers Subgame-Perfect Bargaining",
    note: "Computes exact Rubinstein unique SPE shares x1* = (1-d2)/(1-d1*d2), Shaked-Sutton indifference residuals, zero-delay Pareto efficiency, 40-round backward induction convergence, and Binmore-Rubinstein-Wolinsky continuous-time asymmetric Nash limit.",
    endpoint: "/api/rubinstein-subgame-bargaining",
    defaults: { match_surplus_S: 10.0, firm_discount_d1: 0.8, worker_discount_d2: 0.6 },
    presets: [
      { label: "Asymmetric Patience (d1=0.8, d2=0.6)", values: { match_surplus_S: 10.0, firm_discount_d1: 0.8, worker_discount_d2: 0.6 } },
      { label: "Symmetric First-Mover (d1=d2=0.8)", values: { match_surplus_S: 10.0, firm_discount_d1: 0.8, worker_discount_d2: 0.8 } },
    ],
    controls: [
      { key: "firm_discount_d1", label: "Firm Patience d1", min: 0.15, max: 0.95, step: 0.05 },
      { key: "worker_discount_d2", label: "Worker Patience d2", min: 0.15, max: 0.95, step: 0.05 },
      { key: "match_surplus_S", label: "Total Surplus S", min: 5.0, max: 25.0, step: 5.0 },
    ],
  },
  evacflow: {
    title: "137. Urban Evacuation Edmonds-Karp Max-Flow = Min-Cut",
    note: "Executes genuine Edmonds-Karp BFS augmenting paths on a 6-node directed evacuation corridor, certifying Ford-Fulkerson strong duality (duality gap = 0), Kirchhoff conservation, complementary slackness across the residual cut, and bridge shadow-price saturation.",
    endpoint: "/api/urban-evacuation-maxflow-mincut",
    defaults: { primary_bridge_cap: 4.0, north_arterial_cap: 10.0 },
    presets: [
      { label: "Bridge Bottleneck (cb=4 -> Cut=13)", values: { primary_bridge_cap: 4.0, north_arterial_cap: 10.0 } },
      { label: "Saturated Upstream Cut (cb=10 -> Cut=17)", values: { primary_bridge_cap: 10.0, north_arterial_cap: 10.0 } },
    ],
    controls: [
      { key: "primary_bridge_cap", label: "Primary Bridge Cap cb", min: 0.0, max: 12.0, step: 1.0 },
      { key: "north_arterial_cap", label: "North Arterial Cap s1", min: 4.0, max: 14.0, step: 1.0 },
    ],
  },
  stochres: {
    title: "138. Benzi-McNamara-Wiesenfeld Stochastic Resonance Policy Signal",
    note: "Audits bistable double-well Kramers escape and two-state adiabatic SNR(D), proving strict non-monotonicity peaking uniquely at exact optimal noise intensity D* = dV / 2 with universal low-noise amplification e^6 / 16 ~ 25.21x.",
    endpoint: "/api/stochastic-resonance-policy-signal",
    defaults: { regime_barrier_dV: 2.0, market_noise_D: 1.0 },
    presets: [
      { label: "Exact Optimal Resonance (D = dV/2 = 1.0)", values: { regime_barrier_dV: 2.0, market_noise_D: 1.0 } },
      { label: "Frozen Low-Noise Regime (D = 0.30)", values: { regime_barrier_dV: 2.0, market_noise_D: 0.3 } },
    ],
    controls: [
      { key: "regime_barrier_dV", label: "Barrier Height dV", min: 1.0, max: 4.0, step: 0.5 },
      { key: "market_noise_D", label: "Ambient Noise D", min: 0.2, max: 4.0, step: 0.1 },
    ],
  },
  hedgenash: {
    title: "139. Freund-Schapire Hedge MWU & Zero-Sum Minimax Equilibrium",
    note: "Runs coupled Multiplicative Weights Update learning on asymmetric zero-sum inspection games L = diag(1, r), certifying exact minimax saddle value V* = r/(1+r), Hoeffding O(1/sqrt(T)) regret bounds, and exact zero-sum duality gap equality.",
    endpoint: "/api/hedge-regret-zero-sum-nash",
    defaults: { inspection_penalty_r: 3.0, trading_rounds_T: 400 },
    presets: [
      { label: "Asymmetric Inspection (r=3, V*=0.75)", values: { inspection_penalty_r: 3.0, trading_rounds_T: 400 } },
      { label: "Matching Pennies (r=1, V*=0.50)", values: { inspection_penalty_r: 1.0, trading_rounds_T: 400 } },
    ],
    controls: [
      { key: "inspection_penalty_r", label: "Asymmetric Penalty r", min: 0.5, max: 4.0, step: 0.25 },
      { key: "trading_rounds_T", label: "Learning Horizon T", min: 100, max: 1600, step: 100 },
    ],
  },
  spencesig: {
    title: "140. Spence Labor Credential Signaling & Cho-Kreps Refinement",
    note: "Certifies Spence single-crossing separating continuum [e_min, e_max], Cho-Kreps Intuitive Criterion elimination of pooling, and the exact Pareto-inefficiency paradox threshold lambda* = 1 - theta_L/theta_H where zero-credential pooling beats Riley separation for both types.",
    endpoint: "/api/spence-labor-credential-signaling",
    defaults: { high_productivity: 10.0, low_productivity: 4.0, high_worker_share: 0.7 },
    presets: [
      { label: "Pareto Paradox (lam=0.7 > lam*=0.6)", values: { high_productivity: 10.0, low_productivity: 4.0, high_worker_share: 0.7 } },
      { label: "Efficient Separation (lam=0.4 < 0.6)", values: { high_productivity: 10.0, low_productivity: 4.0, high_worker_share: 0.4 } },
    ],
    controls: [
      { key: "high_worker_share", label: "High-Type Share lambda", min: 0.15, max: 0.90, step: 0.05 },
      { key: "high_productivity", label: "High Productivity tH", min: 6.0, max: 16.0, step: 1.0 },
      { key: "low_productivity", label: "Low Productivity tL", min: 2.0, max: 5.0, step: 1.0 },
    ],
  },
  trafficca: {
    title: "141. Nagel-Schreckenberg / Rule-184 Traffic Fundamental Diagram",
    note: "Simulates exact periodic-ring cellular automaton traffic dynamics, certifying microscopic vehicle conservation, zero collisions, sharp triangular fundamental diagram J(rho) = min(v_max*rho, 1-rho), and backward jam shockwave speed -1.",
    endpoint: "/api/nagel-schreckenberg-fundamental-diagram",
    defaults: { road_cells_L: 60, vehicle_count_N: 15, speed_limit_vmax: 3 },
    presets: [
      { label: "Exact Critical Peak (N=15, vmax=3 -> J=0.75)", values: { road_cells_L: 60, vehicle_count_N: 15, speed_limit_vmax: 3 } },
      { label: "Jammed Shockwave (N=36 -> J=0.40)", values: { road_cells_L: 60, vehicle_count_N: 36, speed_limit_vmax: 3 } },
    ],
    controls: [
      { key: "vehicle_count_N", label: "Vehicles N (of 60 cells)", min: 3, max: 54, step: 3 },
      { key: "speed_limit_vmax", label: "Speed Limit v_max", min: 1, max: 5, step: 1 },
    ],
  },
  thermolen: {
    title: "142. Jarzynski-Crooks Work Bounds & Thermodynamic Length",
    note: "Certifies exact Gaussian Jarzynski equality, Crooks fluctuation ratio, and Sivak-Crooks geodesic lower bound W_opt = L^2 / tau vs naive linear-ramp dissipation (exact 45/32 excess work / 28.89% geodesic savings for stiffness 1 -> 4).",
    endpoint: "/api/irreversible-transition-cost-bounds",
    defaults: { init_tax_stiffness: 1.0, target_tax_stiffness: 4.0, transition_years_tau: 2.0 },
    presets: [
      { label: "Canonical Stiffness 1 -> 4 (28.9% Saved)", values: { init_tax_stiffness: 1.0, target_tax_stiffness: 4.0, transition_years_tau: 2.0 } },
      { label: "Steep Transition 1 -> 9 (49.4% Saved)", values: { init_tax_stiffness: 1.0, target_tax_stiffness: 9.0, transition_years_tau: 2.0 } },
    ],
    controls: [
      { key: "target_tax_stiffness", label: "Target Stiffness lam1", min: 2.0, max: 12.0, step: 0.5 },
      { key: "transition_years_tau", label: "Transition Horizon tau", min: 0.5, max: 6.0, step: 0.5 },
    ],
  },
  csensor: {
    title: "143. Compressed Sensing Welch Bound & L1 Sparse Sensor Recovery",
    note: "Contrasts exact l1 Basis Pursuit localization (0.0000 error!) against minimum-l2 pseudoinverse leakage on the 2x3 Mercedes-Benz Equiangular Tight Frame achieving the exact Welch mutual coherence bound mu = 1/2.",
    endpoint: "/api/sparse-urban-sensor-l1-recovery",
    defaults: { frame_coherence_c: 0.5, leak_magnitude_s: 6.0 },
    presets: [
      { label: "Mercedes-Benz ETF (c=0.5, Welch Tight)", values: { frame_coherence_c: 0.5, leak_magnitude_s: 6.0 } },
      { label: "High-Coherence Deformed Frame (c=0.8)", values: { frame_coherence_c: 0.8, leak_magnitude_s: 6.0 } },
    ],
    controls: [
      { key: "frame_coherence_c", label: "Frame Cosine c", min: 0.25, max: 0.85, step: 0.05 },
      { key: "leak_magnitude_s", label: "Sparse Leak Source s", min: 2.0, max: 14.0, step: 1.0 },
    ],
  },
  hotelling: {
    title: "144. Hotelling Quadratic-Transport Linear City Differentiation",
    note: "Certifies d'Aspremont-Gabszewicz-Thisse maximal spatial differentiation SPE (a*=0, p*=c+t, pi*=t/2) driven by strictly negative strategic derivative d(pi1)/da = -(t/6)(1+4a) < 0, yielding an exact 4.0x consumer transport Price of Anarchy over social optimum a=1/4.",
    endpoint: "/api/hotelling-linear-city-pricing",
    defaults: { quadratic_transport_t: 12.0, retail_cost_c: 2.0, store_inward_a: 0.0 },
    presets: [
      { label: "SPE Maximal Differentiation (a=0, PoA=4x)", values: { quadratic_transport_t: 12.0, retail_cost_c: 2.0, store_inward_a: 0.0 } },
      { label: "Social Planner Optimum (a=0.25)", values: { quadratic_transport_t: 12.0, retail_cost_c: 2.0, store_inward_a: 0.25 } },
    ],
    controls: [
      { key: "store_inward_a", label: "Store Inward Shift a", min: 0.0, max: 0.45, step: 0.05 },
      { key: "quadratic_transport_t", label: "Transport Coefficient t", min: 4.0, max: 36.0, step: 4.0 },
    ],
  },
  vasicek: {
    title: "145. Vasicek Affine Yield Curve & OU Spectral Gap",
    note: "Solves the Ornstein-Uhlenbeck Fokker-Planck spectrum lambda_n = n*theta and exact Vasicek zero-coupon affine bond pricing P(0,T) = A(T)exp(-B(T)r0), certifying Riccati ODE residuals and long-end convexity asymptote R_inf = r_bar - sigma^2/(2*theta^2).",
    endpoint: "/api/vasicek-yield-curve-spectral",
    defaults: { short_rate_r0: 0.03, mean_rate_rbar: 0.06, reversion_theta: 0.5, rate_vol_sigma: 0.04, maturity_T: 10.0 },
    presets: [
      { label: "Upward Normal Curve (r0=3%, rbar=6%)", values: { short_rate_r0: 0.03, mean_rate_rbar: 0.06, reversion_theta: 0.5, rate_vol_sigma: 0.04, maturity_T: 10.0 } },
      { label: "Inverted Curve (r0=9%, rbar=4%)", values: { short_rate_r0: 0.09, mean_rate_rbar: 0.04, reversion_theta: 0.5, rate_vol_sigma: 0.04, maturity_T: 10.0 } },
    ],
    controls: [
      { key: "short_rate_r0", label: "Short Rate r0", min: 0.01, max: 0.12, step: 0.01 },
      { key: "mean_rate_rbar", label: "Long-Run Mean r_bar", min: 0.02, max: 0.10, step: 0.01 },
      { key: "reversion_theta", label: "Mean Reversion theta", min: 0.2, max: 1.5, step: 0.1 },
      { key: "rate_vol_sigma", label: "Rate Volatility sigma", min: 0.01, max: 0.10, step: 0.01 },
    ],
  },
  kirchtree: {
    title: "146. Kirchhoff Matrix-Tree Spanning-Tree Grid Redundancy",
    note: "Certifies Kirchhoff's exact Matrix-Tree Theorem det(L_red) = 4(1+w)(1+c) by exhaustive 16-tree enumeration on K4 (Cayley 16 at w=c=1), exact chord criticality p_w = w/(1+w), and Foster's n-1=3 inclusion-probability conservation.",
    endpoint: "/api/spanning-tree-grid-redundancy",
    defaults: { main_chord_conductance: 1.0, cross_chord_conductance: 1.0 },
    presets: [
      { label: "Complete K4 Grid (Cayley tau=16)", values: { main_chord_conductance: 1.0, cross_chord_conductance: 1.0 } },
      { label: "Single-Chord Diamond (tau=8)", values: { main_chord_conductance: 1.0, cross_chord_conductance: 0.0 } },
    ],
    controls: [
      { key: "main_chord_conductance", label: "Main Chord Weight w", min: 0.0, max: 4.0, step: 0.25 },
      { key: "cross_chord_conductance", label: "Cross Chord Weight c", min: 0.0, max: 4.0, step: 0.25 },
    ],
  },
  kalmanric: {
    title: "147. Steady-State Kalman Filter & Discrete Riccati Nowcasting",
    note: "Computes the exact unique stabilizing positive root P* of the scalar Discrete Algebraic Riccati Equation, steady-state Kalman weight K* = P*/(P*+R), optimal noise filtering percentage, and guaranteed closed-loop contraction |a(1-K*)| < 1.",
    endpoint: "/api/kalman-macro-nowcasting-riccati",
    defaults: { gdp_persistence_a: 0.8, shock_variance_Q: 1.0, survey_noise_R: 2.0 },
    presets: [
      { label: "Canonical Macro AR(1) (a=0.8, Q=1, R=2)", values: { gdp_persistence_a: 0.8, shock_variance_Q: 1.0, survey_noise_R: 2.0 } },
      { label: "Random-Walk GDP (a=1.0, High Noise R=5)", values: { gdp_persistence_a: 1.0, shock_variance_Q: 1.0, survey_noise_R: 5.0 } },
    ],
    controls: [
      { key: "gdp_persistence_a", label: "GDP Persistence a", min: 0.2, max: 1.1, step: 0.1 },
      { key: "shock_variance_Q", label: "Process Shock Q", min: 0.25, max: 4.0, step: 0.25 },
      { key: "survey_noise_R", label: "Survey Noise R", min: 0.25, max: 6.0, step: 0.25 },
    ],
  },
  lemons: {
    title: "148. Akerlof Lemons Market Unraveling & Quality Floors",
    note: "Solves the exact adverse-selection fixed point p* = min(1, alpha*q0/(2-alpha)) and full-trade threshold alpha_c = 2/(1+q0), demonstrating total market collapse at q0=0, alpha<2 vs partial survival rescued by minimum quality certification.",
    endpoint: "/api/adverse-selection-lemons-collapse",
    defaults: { buyer_valuation_alpha: 1.5, minimum_quality_floor: 0.2 },
    presets: [
      { label: "Partial Survival (alpha=1.5, floor=0.2)", values: { buyer_valuation_alpha: 1.5, minimum_quality_floor: 0.2 } },
      { label: "Total Akerlof Collapse (alpha=1.5, floor=0)", values: { buyer_valuation_alpha: 1.5, minimum_quality_floor: 0.0 } },
    ],
    controls: [
      { key: "buyer_valuation_alpha", label: "Buyer Valuation Ratio alpha", min: 1.1, max: 2.4, step: 0.05 },
      { key: "minimum_quality_floor", label: "Minimum Quality Floor q0", min: 0.0, max: 0.45, step: 0.05 },
    ],
  },
  pagerank: {
    title: "149. Perron-Frobenius PageRank Urban Transit Hub Centrality",
    note: "Computes exact closed-form teleported stationary centrality pi = G^T pi on a 4-station directed urban hub network, certifying exact agreement with power iteration, Dobrushin ergodicity contraction 1-alpha, and hub dominance growth to 4/9.",
    endpoint: "/api/pagerank-transit-hub-centrality",
    defaults: { transfer_damping_alpha: 0.8 },
    presets: [
      { label: "Standard Damping (alpha=0.80)", values: { transfer_damping_alpha: 0.8 } },
      { label: "Strong Hub Concentration (alpha=0.95)", values: { transfer_damping_alpha: 0.95 } },
    ],
    controls: [
      { key: "transfer_damping_alpha", label: "Transfer Damping alpha", min: 0.1, max: 0.95, step: 0.05 },
    ],
  },
  goodwinlv: {
    title: "150. Goodwin Class-Struggle Growth Cycle & Lotka-Volterra Invariant",
    note: "Integrates the conservative Goodwin-Lotka-Volterra employment/wage-share oscillator in canonical log-coordinates via symplectic Stormer-Verlet, conserving the exact non-quadratic Hamiltonian H(u,v) = delta*u - gamma*ln(u) + beta*v - alpha*ln(v).",
    endpoint: "/api/goodwin-growth-cycle-invariant",
    defaults: { profit_growth_alpha: 1.0, wage_drag_beta: 1.0, wage_decay_gamma: 1.0, phillips_slope_delta: 1.0, initial_boom_amp: 0.4 },
    presets: [
      { label: "Canonical Symmetric Cycle (amp=0.4)", values: { profit_growth_alpha: 1.0, wage_drag_beta: 1.0, wage_decay_gamma: 1.0, phillips_slope_delta: 1.0, initial_boom_amp: 0.4 } },
      { label: "Large-Amplitude Boom-Bust (amp=0.75)", values: { profit_growth_alpha: 1.2, wage_drag_beta: 1.0, wage_decay_gamma: 0.9, phillips_slope_delta: 1.0, initial_boom_amp: 0.75 } },
    ],
    controls: [
      { key: "initial_boom_amp", label: "Initial Boom Amplitude", min: 0.1, max: 0.8, step: 0.05 },
      { key: "profit_growth_alpha", label: "Profit Growth alpha", min: 0.5, max: 2.0, step: 0.1 },
      { key: "wage_decay_gamma", label: "Wage Decay gamma", min: 0.5, max: 2.0, step: 0.1 },
    ],
  },
  blackwell: {
    title: "151. Blackwell Garbling Informativeness & Decision-Value Dominance",
    note: "Certifies Blackwell's 1953 statistical experiment order Q = G(eps)*P(p): exact matrix garbling factorization, zonoid determinant contraction (1-2*eps), Bayes decision-value monotonicity, and Shannon mutual-information Data Processing Inequality.",
    endpoint: "/api/blackwell-information-dominance",
    defaults: { signal_error_p: 0.10, disclosure_noise_eps: 0.20 },
    presets: [
      { label: "Partial Disclosure Garbling (p=0.1, eps=0.2)", values: { signal_error_p: 0.10, disclosure_noise_eps: 0.20 } },
      { label: "Near-Uninformative Noise (eps=0.45)", values: { signal_error_p: 0.10, disclosure_noise_eps: 0.45 } },
    ],
    controls: [
      { key: "signal_error_p", label: "Base Signal Error p", min: 0.05, max: 0.40, step: 0.05 },
      { key: "disclosure_noise_eps", label: "Garbling Noise eps", min: 0.00, max: 0.50, step: 0.05 },
    ],
  },
  tiebout: {
    title: "152. Tiebout Foot-Voting Fiscal Sorting & KL Welfare Dividend",
    note: "Proves Tiebout residential sorting into specialized public-good jurisdictions strictly Pareto-dominates a unified Samuelson city for BOTH high- and low-demand groups, with exact aggregate gain equal to theta_bar * D_KL(p_theta || Uniform).",
    endpoint: "/api/tiebout-jurisdiction-sorting",
    defaults: { high_demand_taste: 12.0, low_demand_taste: 4.0, public_good_cost: 1.0 },
    presets: [
      { label: "3:1 Preference Divergence (12 vs 4)", values: { high_demand_taste: 12.0, low_demand_taste: 4.0, public_good_cost: 1.0 } },
      { label: "Extreme Polarized Tastes (24 vs 4)", values: { high_demand_taste: 24.0, low_demand_taste: 4.0, public_good_cost: 1.0 } },
    ],
    controls: [
      { key: "high_demand_taste", label: "High-Demand Taste tH", min: 4.0, max: 28.0, step: 2.0 },
      { key: "low_demand_taste", label: "Low-Demand Taste tL", min: 2.0, max: 10.0, step: 1.0 },
    ],
  },
  laguerre: {
    title: "153. Semi-Discrete Optimal Transport Laguerre Service Catchment",
    note: "Computes exact Kantorovich-Laguerre dual potentials w* = 8(q - 4) balancing 3 urban service hubs to exact capacity quotas on [0,12], verifying zero radical-axis power-distance tie error and exact quadratic commute cost excess over unweighted Voronoi.",
    endpoint: "/api/laguerre-service-catchment",
    defaults: { west_hub_quota: 5.0, east_hub_quota: 3.0 },
    presets: [
      { label: "Capacity-Shifted Quotas (5, 4, 3)", values: { west_hub_quota: 5.0, east_hub_quota: 3.0 } },
      { label: "Unweighted Voronoi Min (4, 4, 4)", values: { west_hub_quota: 4.0, east_hub_quota: 4.0 } },
    ],
    controls: [
      { key: "west_hub_quota", label: "West Hub Quota q0", min: 1.5, max: 6.5, step: 0.5 },
      { key: "east_hub_quota", label: "East Hub Quota q2", min: 1.5, max: 6.5, step: 0.5 },
    ],
  },
  brusselhopf: {
    title: "154. Kaldor-Brusselator Supercritical Hopf Business Cycle",
    note: "Audits the exact nonlinear Brusselator / Kaldor accelerator Hopf threshold b_c = 1 + a^2, Jacobian trace b - 1 - a^2, determinant a^2, onset frequency omega_0 = a, and live RK4 emergence of self-sustaining endogenous economic limit cycles.",
    endpoint: "/api/kaldor-hopf-business-cycle",
    defaults: { baseline_output_a: 1.0, accelerator_b: 2.5 },
    presets: [
      { label: "Supercritical Limit Cycle (a=1, b=2.5 > 2)", values: { baseline_output_a: 1.0, accelerator_b: 2.5 } },
      { label: "Damped Subcritical Focus (a=1, b=1.4 < 2)", values: { baseline_output_a: 1.0, accelerator_b: 1.4 } },
    ],
    controls: [
      { key: "baseline_output_a", label: "Baseline Drive a", min: 0.6, max: 1.8, step: 0.1 },
      { key: "accelerator_b", label: "Accelerator Drive b", min: 0.8, max: 4.5, step: 0.1 },
    ],
  },
  kellymi: {
    title: "155. Kelly-Shannon Exact Mutual Information Value of Side Info",
    note: "Certifies Kelly's (1956) and Cover-Thomas's exact 1-for-1 identity Delta g* = g*(X|Y) - g*(X) == I(X;Y) bits/round: every Shannon bit of forecast mutual information converts without loss into exponential log2-wealth compounding speed.",
    endpoint: "/api/value-of-side-information-kelly",
    defaults: { event_prior_p: 0.5, forecast_error_q: 0.1 },
    presets: [
      { label: "Sharp Forecast (p=0.5, q=0.10)", values: { event_prior_p: 0.5, forecast_error_q: 0.1 } },
      { label: "Noisy Forecast (p=0.5, q=0.35)", values: { event_prior_p: 0.5, forecast_error_q: 0.35 } },
    ],
    controls: [
      { key: "event_prior_p", label: "Event Prior p", min: 0.1, max: 0.9, step: 0.05 },
      { key: "forecast_error_q", label: "Forecast Error q", min: 0.02, max: 0.50, step: 0.02 },
    ],
  },
  airportshap: {
    title: "156. Littlechild-Owen Airport Runway Shapley Cost Sharing",
    note: "Computes exact O(n) nested-cost Shapley charges for 4 aircraft classes, verifying 0.0000 discrepancy against all 4!=24 marginal-contribution permutations, exact budget balance sum phi_i = c3, and Core stability across all 15 coalitions.",
    endpoint: "/api/airport-runway-cost-sharing",
    defaults: { commuter_cost: 12.0, regional_cost: 24.0, narrowbody_cost: 36.0, widebody_cost: 60.0 },
    presets: [
      { label: "Canonical 4-Class Hub (12, 24, 36, 60)", values: { commuter_cost: 12.0, regional_cost: 24.0, narrowbody_cost: 36.0, widebody_cost: 60.0 } },
      { label: "Heavy Widebody Extension (12, 24, 36, 96)", values: { commuter_cost: 12.0, regional_cost: 24.0, narrowbody_cost: 36.0, widebody_cost: 96.0 } },
    ],
    controls: [
      { key: "commuter_cost", label: "Commuter Cost c0", min: 4.0, max: 20.0, step: 2.0 },
      { key: "narrowbody_cost", label: "Narrowbody Cost c2", min: 24.0, max: 48.0, step: 4.0 },
      { key: "widebody_cost", label: "Widebody Cost c3", min: 48.0, max: 108.0, step: 6.0 },
    ],
  },
  mengerpath: {
    title: "157. Menger k-Disjoint Corridor Redundancy & Cross-Tie Rerouting",
    note: "Executes exact 6-node Edmonds-Karp unit-capacity max-flow & residual min-cut duality (gap == 0), proving lateral cross-ties rescue staggered opposite-side corridor faults to maintain N-1 and N-2 metropolitan throughput resilience.",
    endpoint: "/api/k-disjoint-corridor-redundancy",
    defaults: { trunks: 4, cross_ties: 2, staggered_faults: 2, capacity_per_corridor_kph: 12.0 },
    presets: [
      { label: "Cross-Tie Rescue (4 Trunks, 2 Ties, 2 Faults)", values: { trunks: 4, cross_ties: 2, staggered_faults: 2, capacity_per_corridor_kph: 12.0 } },
      { label: "Isolated Trunks (0 Ties, 2 Faults -> 2 Left)", values: { trunks: 4, cross_ties: 0, staggered_faults: 2, capacity_per_corridor_kph: 12.0 } },
    ],
    controls: [
      { key: "trunks", label: "Parallel Trunks k", min: 2, max: 4, step: 1 },
      { key: "cross_ties", label: "Lateral Cross-Ties", min: 0, max: 3, step: 1 },
      { key: "staggered_faults", label: "Staggered Faults f", min: 0, max: 3, step: 1 },
    ],
  },
  swifthoh: {
    title: "158. Swift-Hohenberg Polycentric Urban Pattern Morphogenesis",
    note: "Computes exact Swift-Hohenberg dispersion sigma(k) = r - (k^2 - k0^2)^2, preferred metropolitan subcenter spacing lambda* = 2*pi/k0, universal 1/sqrt(3) Eckhaus secondary stability band, and Lyapunov free-energy drop -r^2/6.",
    endpoint: "/api/urban-polycentric-pattern-scale",
    defaults: { agglomeration_drive_r: 0.36, preferred_wavenumber_k0: 1.5, corridor_length_km: 30.0, probe_wavenumber_k: 1.6 },
    presets: [
      { label: "Eckhaus-Stable Polycentric (r=0.36, k=1.6)", values: { agglomeration_drive_r: 0.36, preferred_wavenumber_k0: 1.5, corridor_length_km: 30.0, probe_wavenumber_k: 1.6 } },
      { label: "Subcritical Monocentric (r=-0.10)", values: { agglomeration_drive_r: -0.10, preferred_wavenumber_k0: 1.5, corridor_length_km: 30.0, probe_wavenumber_k: 1.6 } },
    ],
    controls: [
      { key: "agglomeration_drive_r", label: "Agglomeration Drive r", min: -0.20, max: 0.90, step: 0.04 },
      { key: "preferred_wavenumber_k0", label: "Preferred Wavenumber k0", min: 0.8, max: 2.4, step: 0.1 },
      { key: "probe_wavenumber_k", label: "Probe Wavenumber k", min: 0.8, max: 2.4, step: 0.1 },
    ],
  },
  markowitz: {
    title: "159. Markowitz Efficient Frontier & Two-Fund Separation",
    note: "Computes exact analytical Merton hyperbola scalars (A, B, C, Delta), Global Minimum Variance portfolio (strictly dominating both assets), Max-Sharpe Tangency KKT solution, Two-Fund Separation weights, and Capital Market Line risk reduction.",
    endpoint: "/api/markowitz-two-fund-separation",
    defaults: { mu1: 0.08, mu2: 0.14, sigma1: 0.12, sigma2: 0.24, rho: 0.20, risk_free_rate: 0.03, target_return: 0.11 },
    presets: [
      { label: "Diversified Frontier (rho=0.20, w_GMV=6/7)", values: { mu1: 0.08, mu2: 0.14, sigma1: 0.12, sigma2: 0.24, rho: 0.20, risk_free_rate: 0.03, target_return: 0.11 } },
      { label: "Hedged Negative Corr (rho=-0.40)", values: { mu1: 0.08, mu2: 0.14, sigma1: 0.12, sigma2: 0.24, rho: -0.40, risk_free_rate: 0.03, target_return: 0.11 } },
    ],
    controls: [
      { key: "rho", label: "Asset Correlation rho", min: -0.80, max: 0.80, step: 0.10 },
      { key: "target_return", label: "Target Return mu*", min: 0.06, max: 0.16, step: 0.01 },
      { key: "risk_free_rate", label: "Risk-Free Rate rf", min: 0.01, max: 0.06, step: 0.01 },
    ],
  },
  coasebar: {
    title: "160. Coase Theorem Bargaining, Pigouvian Tax & Friction Wedge",
    note: "Certifies Coase Theorem output invariance q_P == q_V == q* == q_Pigou at zero transaction cost (kappa=0), exact 50/50 Nash distributional transfer shift, and the exact friction wedge q_P - q_V = 2*kappa/b breaking property-rights invariance.",
    endpoint: "/api/coase-externality-property-rights",
    defaults: { benefit_intercept_a: 100.0, benefit_slope_b: 2.0, private_cost_c: 20.0, marginal_damage_d: 30.0, transaction_cost_kappa: 6.0 },
    presets: [
      { label: "Coasean Friction Wedge (kappa=6 -> Wedge=6)", values: { benefit_intercept_a: 100.0, benefit_slope_b: 2.0, private_cost_c: 20.0, marginal_damage_d: 30.0, transaction_cost_kappa: 6.0 } },
      { label: "Zero-Friction Coase Invariance (kappa=0)", values: { benefit_intercept_a: 100.0, benefit_slope_b: 2.0, private_cost_c: 20.0, marginal_damage_d: 30.0, transaction_cost_kappa: 0.0 } },
    ],
    controls: [
      { key: "transaction_cost_kappa", label: "Transaction Cost kappa", min: 0.0, max: 24.0, step: 2.0 },
      { key: "marginal_damage_d", label: "Marginal Damage d", min: 10.0, max: 50.0, step: 5.0 },
    ],
  },
  blackscholes: {
    title: "161. Feynman-Kac Black-Scholes PDE & Exact Greeks",
    note: "Solves the exact analytical Black-Scholes-Merton call/put pricing equations and Greeks (Delta, Gamma, Vega, Theta, Rho), certifying zero parabolic PDE residual and exact Put-Call parity C - P == S - K*exp(-rT).",
    endpoint: "/api/black-scholes-greeks-pde",
    defaults: { spot_S: 100.0, strike_K: 100.0, rate_r: 0.05, vol_sigma: 0.20, maturity_T: 1.0 },
    presets: [
      { label: "ATM Benchmark (S=K=100, sig=20%)", values: { spot_S: 100.0, strike_K: 100.0, rate_r: 0.05, vol_sigma: 0.20, maturity_T: 1.0 } },
      { label: "High-Vol ITM Call (S=120, sig=40%)", values: { spot_S: 120.0, strike_K: 100.0, rate_r: 0.05, vol_sigma: 0.40, maturity_T: 1.0 } },
    ],
    controls: [
      { key: "spot_S", label: "Spot Price S", min: 60.0, max: 140.0, step: 5.0 },
      { key: "vol_sigma", label: "Volatility sigma", min: 0.05, max: 0.60, step: 0.05 },
      { key: "rate_r", label: "Risk-Free Rate r", min: 0.00, max: 0.12, step: 0.01 },
    ],
  },
  kuramotosync: {
    title: "162. Kuramoto Smart-Grid Bimodal Phase Synchronization",
    note: "Certifies exact 4-bus bimodal microgrid synchronization onset at Kc = 2*omega, phase-locked lag asin(Kc/K), exact order parameter r(K) = sqrt((1 + sqrt(1-(Kc/K)^2))/2), and 1,200-step 4-oscillator RK4 convergence.",
    endpoint: "/api/smart-grid-kuramoto-sync",
    defaults: { line_susceptance_K: 3.0, power_imbalance_omega: 1.0 },
    presets: [
      { label: "Supercritical Locked Grid (K=3 > Kc=2)", values: { line_susceptance_K: 3.0, power_imbalance_omega: 1.0 } },
      { label: "Subcritical Desync Collapse (K=1.5 < 2)", values: { line_susceptance_K: 1.5, power_imbalance_omega: 1.0 } },
    ],
    controls: [
      { key: "line_susceptance_K", label: "Line Coupling K", min: 0.5, max: 6.0, step: 0.25 },
      { key: "power_imbalance_omega", label: "Generator-Load Detuning w", min: 0.5, max: 2.5, step: 0.25 },
    ],
  },
  jsmetric: {
    title: "163. Jensen-Shannon Bounded Metric & Pinsker-Lin Sandwich",
    note: "Computes exact symmetric Jensen-Shannon divergence and Endres-Schindelin Hilbertian metric sqrt(D_JS) across 4-state macro regime shifts, certifying zero symmetry/entropy error, triangle inequality slack >= 0, and TV sandwich (1/2)TV^2 <= D_JS <= TV*ln(2).",
    endpoint: "/api/distributional-js-regime-distance",
    defaults: { regime_shift_lam: 0.80 },
    presets: [
      { label: "Strong Regime Shift (lam=0.80)", values: { regime_shift_lam: 0.80 } },
      { label: "Full Expansion-Recession Flip (lam=1.00)", values: { regime_shift_lam: 1.00 } },
    ],
    controls: [
      { key: "regime_shift_lam", label: "Regime Shift Weight lambda", min: 0.00, max: 1.00, step: 0.05 },
    ],
  },
  clarkepivot: {
    title: "164. Clarke-Groves Pivotal Public Park Mechanism (3,000-Thm Seal)",
    note: "Runs the exact 4-district Groves-Clarke pivotal public-good mechanism deciding whether to fund a metropolitan park: certifies efficient build decisions, zero budget deficit, Green-Laffont pivot tax burn, and 0.0000 unilateral misreport gain (DSIC).",
    endpoint: "/api/pivotal-public-park-mechanism",
    defaults: { park_cost_C: 100.0, district0_val: 45.0, district1_val: 30.0, district2_val: 20.0, district3_val: 15.0 },
    presets: [
      { label: "Park Built — District 0 Pivotal (C=100)", values: { park_cost_C: 100.0, district0_val: 45.0, district1_val: 30.0, district2_val: 20.0, district3_val: 15.0 } },
      { label: "Park Rejected — District 3 Pivotal (C=120)", values: { park_cost_C: 120.0, district0_val: 45.0, district1_val: 30.0, district2_val: 20.0, district3_val: 15.0 } },
    ],
    controls: [
      { key: "park_cost_C", label: "Public Park Cost C", min: 60.0, max: 140.0, step: 5.0 },
      { key: "district0_val", label: "District 0 Valuation v0", min: 10.0, max: 70.0, step: 5.0 },
    ],
  },
  reentryhelix: {
    title: "165. Life-Morphic Constitutive Re-Entry Helix & Anti-Arrest",
    note: "Models non-erasing constitutive re-entry (Dn -> Sn -> Dn+1) inside the Goldilocks energy band E_act < E_cyc < E_erase, contrasting super-critical helical state-space expansion against passive crystalline archives and thermal remelt erasure.",
    endpoint: "/api/alluvial-morphodynamic-reentry",
    defaults: { sediment_retention: 0.74, levee_feedback_kappa: 0.52, flood_cycle_energy: 3.0, flood_cycles: 12 },
    presets: [
      { label: "Goldilocks Anti-Arrest Helix (E=3.0)", values: { sediment_retention: 0.74, levee_feedback_kappa: 0.52, flood_cycle_energy: 3.0, flood_cycles: 12 } },
      { label: "Remelt Avulsion Erasure (E=5.4)", values: { sediment_retention: 0.74, levee_feedback_kappa: 0.52, flood_cycle_energy: 5.4, flood_cycles: 12 } },
    ],
    controls: [
      { key: "flood_cycle_energy", label: "Cyclic Driving Energy E_cyc", min: 0.5, max: 6.0, step: 0.1 },
      { key: "levee_feedback_kappa", label: "Constitutive Coupling kappa", min: 0.0, max: 0.9, step: 0.04 },
      { key: "sediment_retention", label: "Memory Retention rho", min: 0.3, max: 0.9, step: 0.02 },
    ],
  },
  cyclicholonomy: {
    title: "166. Geo-Scallop Cyclic Holonomy & State-Dependent Connection",
    note: "Computes exact enclosed driving-loop area A = pi*A1*A2*cos(delta), chiral orientation reversal, state-dependent back-reacting holonomy Psi_n, and non-Abelian seasonal commutator norm ||[X,Y]||_F defeating Fourier triviality traps.",
    endpoint: "/api/cyclic-landscape-holonomy",
    defaults: { thermal_forcing_amp: 1.25, moisture_forcing_amp: 0.95, monsoon_phase_lag_rad: 0.30, geomorphic_backreaction: 0.10, years: 10 },
    presets: [
      { label: "Back-Reacting Seasonal Holonomy", values: { thermal_forcing_amp: 1.25, moisture_forcing_amp: 0.95, monsoon_phase_lag_rad: 0.30, geomorphic_backreaction: 0.10, years: 10 } },
      { label: "Geo-Scallop Degenerate Trap (delta=pi/2)", values: { thermal_forcing_amp: 1.25, moisture_forcing_amp: 0.95, monsoon_phase_lag_rad: 1.57, geomorphic_backreaction: 0.10, years: 10 } },
    ],
    controls: [
      { key: "monsoon_phase_lag_rad", label: "Phase Lag delta (rad)", min: -3.14, max: 3.14, step: 0.07 },
      { key: "geomorphic_backreaction", label: "Back-Reaction beta", min: -0.15, max: 0.25, step: 0.02 },
      { key: "moisture_forcing_amp", label: "Second Drive Amp A2", min: 0.0, max: 2.0, step: 0.05 },
    ],
  },
  paretohasse: {
    title: "167. Multi-Criteria Pareto Hasse Poset & Scalarization Gap",
    note: "Computes exact 4-objective Pareto dominance, Hasse cover reduction, incomparable pair count, and antichain certification across 8 geographical regimes (B0, M1-M6, M8), showing why single linear weights miss frontier diversity.",
    endpoint: "/api/landscape-pareto-frontier",
    defaults: { bio_amplification: 1.0, tectonic_timescale: 1.0, dormancy_lift: 0.45, weight_retention: 0.25, weight_reentry: 0.25 },
    presets: [
      { label: "Canonical 4-Axis Landscape Poset", values: { bio_amplification: 1.0, tectonic_timescale: 1.0, dormancy_lift: 0.45, weight_retention: 0.25, weight_reentry: 0.25 } },
      { label: "Salt Dormancy Frontier Lift (M5)", values: { bio_amplification: 1.0, tectonic_timescale: 1.0, dormancy_lift: 1.05, weight_retention: 0.45, weight_reentry: 0.15 } },
    ],
    controls: [
      { key: "bio_amplification", label: "Bio-Amplification (M8)", min: 0.5, max: 1.2, step: 0.05 },
      { key: "dormancy_lift", label: "Dormancy Lift (M5)", min: 0.2, max: 1.2, step: 0.05 },
      { key: "weight_retention", label: "Scalar Weight Retention", min: 0.05, max: 0.70, step: 0.05 },
    ],
  },
  counterflow: {
    title: "168. Energy-Information Counter-Flow & Sagawa-Ueda Steering",
    note: "Couples top-down thermodynamic free-energy dissipation across hierarchical scales with bottom-up structural information feedback bits, verifying the Sagawa-Ueda generalized second law and causal steering leverage Lambda >> 1.",
    endpoint: "/api/abiotic-escape-counterflow",
    defaults: { macro_energy_throughput: 120.0, tier_dissipation_alpha: 0.20, supply_tiers: 6, protocol_info_bits: 5.0, steering_efficiency: 0.30 },
    presets: [
      { label: "High-Leverage Steering (Lambda > 10)", values: { macro_energy_throughput: 120.0, tier_dissipation_alpha: 0.20, supply_tiers: 6, protocol_info_bits: 5.0, steering_efficiency: 0.30 } },
      { label: "Deep 10-Tier Cascade", values: { macro_energy_throughput: 180.0, tier_dissipation_alpha: 0.28, supply_tiers: 10, protocol_info_bits: 4.0, steering_efficiency: 0.40 } },
    ],
    controls: [
      { key: "macro_energy_throughput", label: "Top-Down Free Energy F_in", min: 20.0, max: 300.0, step: 10.0 },
      { key: "tier_dissipation_alpha", label: "Per-Tier Loss alpha", min: 0.05, max: 0.60, step: 0.05 },
      { key: "protocol_info_bits", label: "Feedback Info Bits I_fb", min: 1.0, max: 16.0, step: 0.5 },
    ],
  },
  gamesheaf: {
    title: "169. Game Sheaf Cohomology & H1 Cyclic Nash Obstruction",
    note: "Constructs the exact 3-player game sheaf Laplacian L_F = B^T B on a cyclic market triangle: certifies det(L_F) = w01*w12*w20*(1 - mu)^2 so global pure Nash sections exist (H0=1) if and only if holonomy mu = +1.",
    endpoint: "/api/sheaf-nash-obstruction",
    defaults: { link_01: 1.0, link_12: 1.0, link_20: -1.0, stake_01: 1.2, stake_12: 1.0, stake_20: 1.5 },
    presets: [
      { label: "Frustrated 3-Cycle (mu=-1, H1=1)", values: { link_01: 1.0, link_12: 1.0, link_20: -1.0, stake_01: 1.2, stake_12: 1.0, stake_20: 1.5 } },
      { label: "Harmonious Nash Section (mu=+1, H0=1)", values: { link_01: 1.0, link_12: 1.0, link_20: 1.0, stake_01: 1.2, stake_12: 1.0, stake_20: 1.5 } },
    ],
    controls: [
      { key: "link_20", label: "Closing Restriction alpha_20", min: -1.5, max: 1.5, step: 0.1 },
      { key: "stake_01", label: "Edge Stake w01", min: 0.4, max: 3.0, step: 0.2 },
      { key: "stake_20", label: "Edge Stake w20", min: 0.4, max: 3.0, step: 0.2 },
    ],
  },
  hedonicot: {
    title: "170. Galichon Hedonic Matching OT & Becker Supermodularity",
    note: "Solves the exact 3x3 primal-dual Kantorovich hedonic matching problem across all 6 Monge assignments, certifying zero duality gap, Becker positive assortative spread (gamma/3)*(x3-x1)*(y3-y1), and equilibrium wage dispersion.",
    endpoint: "/api/hedonic-labor-housing-ot",
    defaults: { skill_low: 1.0, skill_mid: 2.0, skill_high: 3.5, amenity_low: 1.0, amenity_mid: 2.2, amenity_high: 4.0, complementarity_gamma: 1.5 },
    presets: [
      { label: "Supermodular Positive Assortative (gamma=+1.5)", values: { skill_low: 1.0, skill_mid: 2.0, skill_high: 3.5, amenity_low: 1.0, amenity_mid: 2.2, amenity_high: 4.0, complementarity_gamma: 1.5 } },
      { label: "Submodular Negative Assortative (gamma=-1.2)", values: { skill_low: 1.0, skill_mid: 2.0, skill_high: 3.5, amenity_low: 1.0, amenity_mid: 2.2, amenity_high: 4.0, complementarity_gamma: -1.2 } },
    ],
    controls: [
      { key: "complementarity_gamma", label: "Complementarity gamma", min: -2.0, max: 3.0, step: 0.1 },
      { key: "skill_high", label: "Top Worker Skill x3", min: 2.5, max: 6.0, step: 0.25 },
      { key: "amenity_high", label: "Top Firm Amenity y3", min: 2.5, max: 6.0, step: 0.25 },
    ],
  },
  jumpot: {
    title: "171. Schmiedl-Seifert Finite-Time OT Policy Jump Shortcuts",
    note: "Proves that discontinuous policy jumps Delta_lambda = lambda_f/(tau+2) at t=0+ and t=tf- achieve exact minimal dissipation W_opt = k*lambda_f^2/(tau+2), strictly beating continuous linear ramps and instantaneous quenches for every finite horizon.",
    endpoint: "/api/finite-time-policy-jump-ot",
    defaults: { adjustment_stiffness: 2.0, market_friction: 1.5, policy_shift: 3.0, transition_horizon: 2.0 },
    presets: [
      { label: "Moderate Finite Horizon (tf=2.0)", values: { adjustment_stiffness: 2.0, market_friction: 1.5, policy_shift: 3.0, transition_horizon: 2.0 } },
      { label: "Fast Transition Regime (tf=0.8)", values: { adjustment_stiffness: 2.0, market_friction: 1.5, policy_shift: 3.0, transition_horizon: 0.8 } },
    ],
    controls: [
      { key: "transition_horizon", label: "Finite Horizon tf", min: 0.2, max: 8.0, step: 0.2 },
      { key: "adjustment_stiffness", label: "Trap Stiffness k", min: 0.5, max: 5.0, step: 0.25 },
      { key: "policy_shift", label: "Target Shift lambda_f", min: 1.0, max: 6.0, step: 0.25 },
    ],
  },
  branchfusion: {
    title: "172. Minimal Branching-and-Fusion Spatial Network Morphogenesis",
    note: "Traces the continuous urban morphogenesis from radial Steiner tree (phi=0, Betti_1=0) to fused ring-radial mesh (phi=1, Betti_1=N), optimizing wiring cost, pairwise detour shortcuts, and 2-edge-cut loop fault resilience.",
    endpoint: "/api/street-branching-fusion-opt",
    defaults: { district_spokes: 12, district_radius_km: 5.0, ring_fusion_ratio: 0.50, construction_cost_weight: 0.45, loop_resilience_value: 0.22 },
    presets: [
      { label: "Balanced Hybrid Fusion (phi=0.50)", values: { district_spokes: 12, district_radius_km: 5.0, ring_fusion_ratio: 0.50, construction_cost_weight: 0.45, loop_resilience_value: 0.22 } },
      { label: "Full Fused Wheel Mesh (phi=1.00)", values: { district_spokes: 12, district_radius_km: 5.0, ring_fusion_ratio: 1.00, construction_cost_weight: 0.45, loop_resilience_value: 0.22 } },
    ],
    controls: [
      { key: "ring_fusion_ratio", label: "Ring Fusion Fraction phi", min: 0.0, max: 1.0, step: 0.05 },
      { key: "district_spokes", label: "Peripheral Spokes N", min: 6, max: 24, step: 2 },
      { key: "construction_cost_weight", label: "Wiring Weight alpha", min: 0.1, max: 0.9, step: 0.05 },
    ],
  },
  turingspots: {
    title: "173. Turing Reaction-Diffusion Urban Zoning Morphogenesis",
    note: "Diagnoses exact activator-inhibitor diffusion-driven symmetry breaking: a homogeneously stable city (tr J < 0, det J > 0) spontaneously forms polycentric zoning spots once rent spillover ratio Dv/Du exceeds critical threshold dc.",
    endpoint: "/api/turing-urban-zoning-spots",
    defaults: { agglomeration_a: 1.0, rent_crowding_b: -2.0, demand_pressure_c: 1.5, rent_decay_d: -2.2, firm_mobility_du: 1.0, rent_spillover_dv: 12.0 },
    presets: [
      { label: "Supercritical Turing Spots (Dv/Du=12)", values: { agglomeration_a: 1.0, rent_crowding_b: -2.0, demand_pressure_c: 1.5, rent_decay_d: -2.2, firm_mobility_du: 1.0, rent_spillover_dv: 12.0 } },
      { label: "Subcritical Uniform City (Dv/Du=3)", values: { agglomeration_a: 1.0, rent_crowding_b: -2.0, demand_pressure_c: 1.5, rent_decay_d: -2.2, firm_mobility_du: 1.0, rent_spillover_dv: 3.0 } },
    ],
    controls: [
      { key: "rent_spillover_dv", label: "Inhibitor Diffusivity Dv", min: 1.0, max: 24.0, step: 0.5 },
      { key: "firm_mobility_du", label: "Activator Diffusivity Du", min: 0.5, max: 3.0, step: 0.25 },
      { key: "agglomeration_a", label: "Self-Activation a", min: 0.5, max: 1.8, step: 0.1 },
    ],
  },
  replicatoress: {
    title: "174. Maynard Smith Replicator ESS & Shahshahani KL Lyapunov",
    note: "Integrates the exact Hawk-Dove market replicator ODE dp/dt = (1/2)p(1-p)(V - Cp), certifying global convergence to ESS p* = V/C via monotone Shahshahani KL Lyapunov decay dD_KL/dt = -(C/2)(p - p*)^2 <= 0.",
    endpoint: "/api/evolutionary-ess-market-shares",
    defaults: { monopoly_prize_v: 4.0, price_war_cost_c: 10.0, initial_aggressive_share: 0.15, time_horizon: 6.0 },
    presets: [
      { label: "Interior Mixed ESS (p*=0.40)", values: { monopoly_prize_v: 4.0, price_war_cost_c: 10.0, initial_aggressive_share: 0.15, time_horizon: 6.0 } },
      { label: "High-Stakes Aggressive Entry (p0=0.85)", values: { monopoly_prize_v: 5.0, price_war_cost_c: 12.0, initial_aggressive_share: 0.85, time_horizon: 6.0 } },
    ],
    controls: [
      { key: "monopoly_prize_v", label: "Prize Value V", min: 1.0, max: 9.0, step: 0.5 },
      { key: "price_war_cost_c", label: "Conflict Cost C", min: 4.0, max: 20.0, step: 0.5 },
      { key: "initial_aggressive_share", label: "Initial Hawk Share p0", min: 0.05, max: 0.95, step: 0.05 },
    ],
  },
  fdivergedual: {
    title: "175. Csiszar f-Divergence Legendre Duality & Ambiguity Pricing",
    note: "Evaluates TV, squared Hellinger, KL, and Pearson chi-square divergences alongside exact Legendre-Fenchel variational dual witnesses (zero duality gap) and certifies the complete Pinsker / Le Cam / log(1+chi2) inequality chain.",
    endpoint: "/api/f-divergence-ambiguity-pricing",
    defaults: { stress_shift: 0.20, risk_aversion_theta: 2.0, crash_loss: 10.0 },
    presets: [
      { label: "Moderate Crash Ambiguity (shift=0.20)", values: { stress_shift: 0.20, risk_aversion_theta: 2.0, crash_loss: 10.0 } },
      { label: "Extreme Tail Stress (shift=0.50)", values: { stress_shift: 0.50, risk_aversion_theta: 3.0, crash_loss: 10.0 } },
    ],
    controls: [
      { key: "stress_shift", label: "Crash Mass Shift s", min: 0.02, max: 0.60, step: 0.02 },
      { key: "risk_aversion_theta", label: "Ambiguity Multiplier theta", min: 0.5, max: 5.0, step: 0.25 },
    ],
  },
  krugmancp: {
    title: "176. Krugman Core-Periphery Tomahawk Bifurcation (NEG)",
    note: "Computes exact Forslid-Ottaviano-Krugman break point phi_B, sustain point phi_S, and hysteresis width separating symmetric urban dispersion from full core agglomeration under iceberg transport costs.",
    endpoint: "/api/krugman-new-econ-geography",
    defaults: { variety_elasticity_sigma: 3.0, urban_mfg_share_mu: 0.60, trade_freeness_phi: 0.35 },
    presets: [
      { label: "Tomahawk Hysteresis Overlap (phi=0.35)", values: { variety_elasticity_sigma: 3.0, urban_mfg_share_mu: 0.60, trade_freeness_phi: 0.35 } },
      { label: "High-Freeness Core Lock-In (phi=0.68)", values: { variety_elasticity_sigma: 3.0, urban_mfg_share_mu: 0.60, trade_freeness_phi: 0.68 } },
    ],
    controls: [
      { key: "trade_freeness_phi", label: "Trade Freeness phi", min: 0.10, max: 0.95, step: 0.02 },
      { key: "variety_elasticity_sigma", label: "Elasticity sigma", min: 2.5, max: 9.0, step: 0.5 },
      { key: "urban_mfg_share_mu", label: "Mfg Share mu", min: 0.15, max: 0.70, step: 0.05 },
    ],
  },
  heatkernel: {
    title: "177. Spectral Heat Kernel Signature & Urban Diffusion Distance",
    note: "Evaluates closed-form Graph Laplacian heat kernels H_t = exp(-tL) across Star Hub vs Ring Cycle districts, certifying exact trace sum identity, strict hub diffusion advantage HKS_hub < HKS_leaf, and diffusion distance squared.",
    endpoint: "/api/heat-kernel-district-signature",
    defaults: { stations_n: 12, diffusion_scale_t: 0.45 },
    presets: [
      { label: "12-Station Metro Hub (t=0.45)", values: { stations_n: 12, diffusion_scale_t: 0.45 } },
      { label: "24-Station High-Degree Hub (t=0.25)", values: { stations_n: 24, diffusion_scale_t: 0.25 } },
    ],
    controls: [
      { key: "diffusion_scale_t", label: "Diffusion Time Scale t", min: 0.05, max: 2.0, step: 0.05 },
      { key: "stations_n", label: "District Nodes n", min: 4, max: 32, step: 2 },
    ],
  },
  tullockrent: {
    title: "178. All-Pay Tullock Contest & Rent-Seeking Dissipation",
    note: "Computes exact symmetric n-player Nash effort x* = r(n-1)V/n^2, rent dissipation ratio r(n-1)/n reaching 100% full waste at r_max = n/(n-1), and exact 2-player asymmetric contest dissipation V1*V2/(V1+V2).",
    endpoint: "/api/tullock-rent-seeking-dissipation",
    defaults: { lobby_firms: 5, license_rent: 100.0, lobbying_sensitivity_r: 1.0, incumbent_val: 140.0, entrant_val: 70.0 },
    presets: [
      { label: "5-Firm Lottery Contest (r=1.0, 80% Waste)", values: { lobby_firms: 5, license_rent: 100.0, lobbying_sensitivity_r: 1.0, incumbent_val: 140.0, entrant_val: 70.0 } },
      { label: "Full Dissipation Limit (r=1.25, 100% Waste)", values: { lobby_firms: 5, license_rent: 100.0, lobbying_sensitivity_r: 1.25, incumbent_val: 140.0, entrant_val: 70.0 } },
    ],
    controls: [
      { key: "lobbying_sensitivity_r", label: "Decisiveness Exponent r", min: 0.1, max: 1.25, step: 0.05 },
      { key: "lobby_firms", label: "Contestants n", min: 2, max: 16, step: 1 },
      { key: "license_rent", label: "Prize Rent V", min: 40.0, max: 200.0, step: 10.0 },
    ],
  },
  jamesstein: {
    title: "179. James-Stein Shrinkage Dominance & Exact SURE Risk",
    note: "Proves via exact Poisson-weighted noncentral chi-square series and analytical SURE that James-Stein shrinkage strictly dominates MLE everywhere in p >= 3 dimensions, collapsing risk from p*sigma^2 to 2*sigma^2 at the origin.",
    endpoint: "/api/james-stein-portfolio-shrinkage",
    defaults: { num_assets_p: 10, estimation_sigma: 1.0, true_alpha_norm: 2.0, sample_alpha_norm: 3.5 },
    presets: [
      { label: "10-Asset Portfolio Shrinkage (||theta||=2)", values: { num_assets_p: 10, estimation_sigma: 1.0, true_alpha_norm: 2.0, sample_alpha_norm: 3.5 } },
      { label: "High-Dimensional 24-Asset Origin Gain", values: { num_assets_p: 24, estimation_sigma: 1.0, true_alpha_norm: 0.5, sample_alpha_norm: 4.5 } },
    ],
    controls: [
      { key: "num_assets_p", label: "Portfolio Dimension p", min: 3, max: 32, step: 1 },
      { key: "true_alpha_norm", label: "True Signal Norm ||theta||", min: 0.0, max: 8.0, step: 0.25 },
      { key: "sample_alpha_norm", label: "Observed Norm ||y||", min: 1.5, max: 10.0, step: 0.25 },
    ],
  },
  condorcetjury: {
    title: "180. Condorcet Epistemic Jury & Correlated Ceiling (360° Seal)",
    note: "Seals the 360-module / 180-room / 3,300-theorem milestone: computes exact odd-jury majority accuracy P_n(p), exact binomial marginal increment, anti-wisdom reversal for p < 0.5, and the common-shock correlation ceiling 1 - rho(1-p).",
    endpoint: "/api/civic-jury-aggregation-bounds",
    defaults: { assembly_half_m: 6, citizen_signal_p: 0.62, media_correlation_rho: 0.18 },
    presets: [
      { label: "Competent Civic Assembly (p=0.62, rho=0.18)", values: { assembly_half_m: 6, citizen_signal_p: 0.62, media_correlation_rho: 0.18 } },
      { label: "Anti-Wisdom Reversal (p=0.38)", values: { assembly_half_m: 6, citizen_signal_p: 0.38, media_correlation_rho: 0.18 } },
    ],
    controls: [
      { key: "citizen_signal_p", label: "Individual Competence p", min: 0.20, max: 0.85, step: 0.02 },
      { key: "media_correlation_rho", label: "Common-Shock Correlation rho", min: 0.0, max: 0.75, step: 0.03 },
      { key: "assembly_half_m", label: "Half Jury m (n=2m+1)", min: 1, max: 15, step: 1 },
    ],
  },
  similitude: {
    title: "181. Buckingham Pi Similitude & 1g Compression Wall",
    note: "Quantifies the exact Froude-Reynolds similitude clash under 1g laboratory scaling (Re_lab/Re_field = lambda_L^(3/2)*sqrt(lambda_g)/lambda_nu) and the cubic centrifuge gravity lambda_L^(-3) required to defeat the compression wall.",
    endpoint: "/api/landscape-similitude-wall",
    defaults: { basin_scale_ratio: 0.01, centrifuge_g_ratio: 1.0, fluid_viscosity_ratio: 1.0 },
    presets: [
      { label: "1:100 Lab Flume at 1g (10^3 Re Loss)", values: { basin_scale_ratio: 0.01, centrifuge_g_ratio: 1.0, fluid_viscosity_ratio: 1.0 } },
      { label: "50g Geotechnical Centrifuge Flume", values: { basin_scale_ratio: 0.05, centrifuge_g_ratio: 50.0, fluid_viscosity_ratio: 1.0 } },
    ],
    controls: [
      { key: "basin_scale_ratio", label: "Scale Ratio lambda_L", min: 0.005, max: 0.50, step: 0.005 },
      { key: "centrifuge_g_ratio", label: "Centrifuge Gravity g_lab/g", min: 1.0, max: 100.0, step: 1.0 },
      { key: "fluid_viscosity_ratio", label: "Viscosity Ratio nu_lab/nu", min: 0.1, max: 2.0, step: 0.1 },
    ],
  },
  expandermix: {
    title: "182. Alon-Boppana Ramanujan Expander & Transit Mixing",
    note: "Certifies whether a d-regular metropolitan hub graph meets the optimal Ramanujan spectral bound |lambda_2| <= 2*sqrt(d-1), computing Cheeger expansion bounds, random-walk mixing time, and Expander Mixing Lemma edge discrepancy.",
    endpoint: "/api/expander-transit-mixing",
    defaults: { hub_degree_d: 6, second_eig_lam: 4.2, stations_n: 1000 },
    presets: [
      { label: "Optimal Ramanujan 6-Regular Hub", values: { hub_degree_d: 6, second_eig_lam: 4.2, stations_n: 1000 } },
      { label: "Bottlenecked Sub-Expander (lam=5.4)", values: { hub_degree_d: 6, second_eig_lam: 5.4, stations_n: 1000 } },
    ],
    controls: [
      { key: "second_eig_lam", label: "Second Eigenvalue |lam_2|", min: 1.0, max: 5.8, step: 0.1 },
      { key: "hub_degree_d", label: "Hub Degree d", min: 3, max: 12, step: 1 },
    ],
  },
  vickreyrev: {
    title: "183. Myerson Revenue Equivalence Across Standard Auctions",
    note: "Verifies exact equality of expected seller revenue V_max*(n-1)/(n+1) across first-price sealed-bid, second-price Vickrey, and all-pay auctions while contrasting equilibrium bid shading schedules.",
    endpoint: "/api/auction-revenue-equivalence",
    defaults: { bidders_n: 5, license_max_val: 100.0, bidder_type_frac: 0.70 },
    presets: [
      { label: "5-Bidder Spectrum Auction (E[R]=66.7)", values: { bidders_n: 5, license_max_val: 100.0, bidder_type_frac: 0.70 } },
      { label: "10-Bidder Competitive Market", values: { bidders_n: 10, license_max_val: 100.0, bidder_type_frac: 0.80 } },
    ],
    controls: [
      { key: "bidders_n", label: "Number of Bidders n", min: 2, max: 15, step: 1 },
      { key: "bidder_type_frac", label: "Probe Valuation v/V_max", min: 0.10, max: 1.00, step: 0.05 },
      { key: "license_max_val", label: "Max Valuation V_max", min: 50.0, max: 200.0, step: 10.0 },
    ],
  },
  ramseysaddle: {
    title: "184. Ramsey-Cass-Koopmans Optimal Growth & Saddle Path",
    note: "Computes exact Modified Golden Rule capital k* < k_GR, certifies dynamic efficiency, Jacobian trace rho > 0, det < 0, unique saddle eigenvalues lambda_s < 0 < lambda_u, and convergence half-life.",
    endpoint: "/api/ramsey-saddle-path-capital",
    defaults: { capital_share_alpha: 0.35, depreciation_delta: 0.06, patience_rho: 0.04, risk_aversion_theta: 2.0 },
    presets: [
      { label: "Canonical Balanced Growth (alpha=0.35)", values: { capital_share_alpha: 0.35, depreciation_delta: 0.06, patience_rho: 0.04, risk_aversion_theta: 2.0 } },
      { label: "Patient High-Capital Economy (rho=0.015)", values: { capital_share_alpha: 0.40, depreciation_delta: 0.05, patience_rho: 0.015, risk_aversion_theta: 1.5 } },
    ],
    controls: [
      { key: "capital_share_alpha", label: "Capital Share alpha", min: 0.20, max: 0.60, step: 0.05 },
      { key: "patience_rho", label: "Discount Rate rho", min: 0.01, max: 0.12, step: 0.005 },
      { key: "risk_aversion_theta", label: "CRRA Elasticity theta", min: 0.5, max: 4.0, step: 0.25 },
    ],
  },
  fishercrlb: {
    title: "185. Fisher-Rao Poincare Geodesic & Cramer-Rao Lower Bound",
    note: "Computes exact Gaussian Fisher information, Cramer-Rao variance lower bound vs sample median efficiency 2/pi, and exact hyperbolic Poincare half-plane Fisher-Rao geodesic distance between macro regimes.",
    endpoint: "/api/fisher-efficiency-macro-est",
    defaults: { base_vol: 1.0, regime_mean: 1.2, regime_vol: 1.6, quarters_n: 25 },
    presets: [
      { label: "Mean + Volatility Regime Shift", values: { base_vol: 1.0, regime_mean: 1.2, regime_vol: 1.6, quarters_n: 25 } },
      { label: "Pure Volatility Shift (mu=0, exact sqrt(2)|ln r|)", values: { base_vol: 1.0, regime_mean: 0.0, regime_vol: 2.0, quarters_n: 25 } },
    ],
    controls: [
      { key: "regime_mean", label: "Regime Mean Shift mu2", min: 0.0, max: 3.5, step: 0.1 },
      { key: "regime_vol", label: "Regime Volatility sigma2", min: 0.4, max: 3.0, step: 0.1 },
      { key: "quarters_n", label: "Sample Size n", min: 5, max: 100, step: 5 },
    ],
  },
  councilpower: {
    title: "186. Shapley-Shubik & Banzhaf Metropolitan Council Power",
    note: "Enumerates all 24 permutations and 16 coalitions on a 4-district metropolitan council, exposing dummy voters (0 swings despite positive seats) and exact Shapley-Shubik vs Banzhaf power index divergence.",
    endpoint: "/api/metropolitan-council-power",
    defaults: { seat_core: 4, seat_north: 3, seat_south: 2, seat_port: 1, quota: 6 },
    presets: [
      { label: "Asymmetric Metro Council [4,3,2,1], q=6", values: { seat_core: 4, seat_north: 3, seat_south: 2, seat_port: 1, quota: 6 } },
      { label: "Classic EEC Dummy-Voter Paradox [4,4,4,1], q=7", values: { seat_core: 4, seat_north: 4, seat_south: 4, seat_port: 1, quota: 7 } },
    ],
    controls: [
      { key: "quota", label: "Decision Quota q", min: 4, max: 12, step: 1 },
      { key: "seat_core", label: "Core District Seats", min: 1, max: 6, step: 1 },
      { key: "seat_port", label: "Port District Seats", min: 1, max: 4, step: 1 },
    ],
  },
  landauphase: {
    title: "187. Landau-Ginzburg Urban Segregation Phase Order",
    note: "Solves the exact quartic Landau free energy F(phi) = (1/2)r*phi^2 + (1/4)u*phi^4 - h*phi, certifying spontaneous Z2 symmetry breaking for r < 0, barrier height r^2/(4u), and universal factor-of-2 susceptibility ratio chi(-|r|)/chi(+|r|) = 1/2.",
    endpoint: "/api/landau-urban-segregation-phase",
    defaults: { mixing_temp_r: -0.8, congestion_u: 1.0, zoning_bias_h: 0.0 },
    presets: [
      { label: "Broken-Symmetry Segregated Phase (r=-0.8)", values: { mixing_temp_r: -0.8, congestion_u: 1.0, zoning_bias_h: 0.0 } },
      { label: "Symmetric Mixed City (r=+0.8)", values: { mixing_temp_r: 0.8, congestion_u: 1.0, zoning_bias_h: 0.0 } },
    ],
    controls: [
      { key: "mixing_temp_r", label: "Reduced Temp r = a(T-Tc)", min: -2.0, max: 2.0, step: 0.1 },
      { key: "zoning_bias_h", label: "External Zoning Field h", min: -0.6, max: 0.6, step: 0.05 },
      { key: "congestion_u", label: "Quartic Stiffness u", min: 0.4, max: 3.0, step: 0.2 },
    ],
  },
  waterfillrd: {
    title: "188. Shannon Gaussian Rate-Distortion Water-Filling (3,500-Thm Seal)",
    note: "Seals 3,500 pure-Init Lean theorems across 103 libraries: computes exact reverse water-filling across 4 economic factor modes solving sum min(sigma_i^2, theta) = D with zero KKT error and optimal information bit rate R(D).",
    endpoint: "/api/gaussian-rate-distortion-pricing",
    defaults: { var_macro: 4.0, var_sector: 2.0, var_credit: 1.0, var_idiosyncratic: 0.4, target_tracking_mse: 2.8 },
    presets: [
      { label: "3 Active Modes Exact theta=0.8 (D=2.8)", values: { var_macro: 4.0, var_sector: 2.0, var_credit: 1.0, var_idiosyncratic: 0.4, target_tracking_mse: 2.8 } },
      { label: "High-Precision All 4 Modes (D=1.0)", values: { var_macro: 4.0, var_sector: 2.0, var_credit: 1.0, var_idiosyncratic: 0.4, target_tracking_mse: 1.0 } },
    ],
    controls: [
      { key: "target_tracking_mse", label: "Target Distortion D", min: 0.4, max: 7.0, step: 0.2 },
      { key: "var_macro", label: "Macro Mode Variance s1^2", min: 1.0, max: 8.0, step: 0.5 },
    ],
  },
  mertonport: {
    endpoint: "/api/merton-consumption-portfolio",
    title: "189. Merton Continuous-Time ICAPM HJB",
    note: "Exact CRRA portfolio allocation pi*=(mu-r)/(gamma*sigma^2) and consumption rate nu with machine-zero HJB cancellation.",
    defaults: { equity_return: 0.09, bond_yield: 0.03, equity_vol: 0.20, risk_aversion_gamma: 2.5, discount_rho: 0.04 },
    presets: [
      { label: "Balanced CRRA (g=2.5)", values: { equity_return: 0.09, bond_yield: 0.03, equity_vol: 0.20, risk_aversion_gamma: 2.5, discount_rho: 0.04 } },
      { label: "Log Myopic (g=1.0)", values: { equity_return: 0.09, bond_yield: 0.03, equity_vol: 0.20, risk_aversion_gamma: 1.0, discount_rho: 0.04 } },
      { label: "Conservative (g=6.0)", values: { equity_return: 0.08, bond_yield: 0.04, equity_vol: 0.25, risk_aversion_gamma: 6.0, discount_rho: 0.03 } },
    ],
    controls: [
      { key: "equity_return", label: "Equity Return mu", min: 0.04, max: 0.16, step: 0.005 },
      { key: "bond_yield", label: "Risk-Free Yield r", min: 0.005, max: 0.07, step: 0.005 },
      { key: "equity_vol", label: "Volatility sigma", min: 0.10, max: 0.45, step: 0.01 },
      { key: "risk_aversion_gamma", label: "CRRA gamma", min: 0.75, max: 8.0, step: 0.25 },
      { key: "discount_rho", label: "Impatience rho", min: 0.01, max: 0.10, step: 0.005 },
    ],
  },
  kramerskronig: {
    endpoint: "/api/causal-macro-impulse-response",
    title: "190. Kramers-Kronig Causal Dispersion",
    note: "Causal Lorentzian impulse susceptibility certifying exact Hilbert sum rule (2/pi)*int(Im chi/w)dw = chi(0).",
    defaults: { static_multiplier: 2.0, cycle_freq_w0: 2.0, friction_gamma: 0.8, shock_freq_w: 2.0 },
    presets: [
      { label: "Resonant Peak (w=w0)", values: { static_multiplier: 2.0, cycle_freq_w0: 2.0, friction_gamma: 0.8, shock_freq_w: 2.0 } },
      { label: "Low-Freq Static", values: { static_multiplier: 2.5, cycle_freq_w0: 2.0, friction_gamma: 0.8, shock_freq_w: 0.4 } },
      { label: "High-Q Sharp Cycle", values: { static_multiplier: 2.0, cycle_freq_w0: 3.0, friction_gamma: 0.4, shock_freq_w: 3.0 } },
    ],
    controls: [
      { key: "static_multiplier", label: "Static chi(0)", min: 0.5, max: 5.0, step: 0.1 },
      { key: "cycle_freq_w0", label: "Resonance w0", min: 0.5, max: 4.0, step: 0.1 },
      { key: "friction_gamma", label: "Damping gamma", min: 0.2, max: 2.5, step: 0.1 },
      { key: "shock_freq_w", label: "Probe Freq w", min: 0.0, max: 6.0, step: 0.1 },
    ],
  },
  shapleyfolkman: {
    endpoint: "/api/nonconvex-market-convexification",
    title: "191. Shapley-Folkman Starr Convexification",
    note: "Aggregate non-convexity radius sqrt(min(N,d))*L/N vanishes as O(1/N) across lumpy market economies.",
    defaults: { lumpy_firms_n: 20, commodity_dim_d: 4, plant_lumpiness: 2.0 },
    presets: [
      { label: "20 Firms / 4 Goods", values: { lumpy_firms_n: 20, commodity_dim_d: 4, plant_lumpiness: 2.0 } },
      { label: "Small Oligopoly (N=4)", values: { lumpy_firms_n: 4, commodity_dim_d: 4, plant_lumpiness: 2.0 } },
      { label: "Large Market (N=80)", values: { lumpy_firms_n: 80, commodity_dim_d: 4, plant_lumpiness: 2.0 } },
    ],
    controls: [
      { key: "lumpy_firms_n", label: "Lumpy Firms N", min: 1, max: 100, step: 1 },
      { key: "commodity_dim_d", label: "Commodity Dim d", min: 1, max: 12, step: 1 },
      { key: "plant_lumpiness", label: "Lumpiness Radius L", min: 0.5, max: 5.0, step: 0.25 },
    ],
  },
  heatisland2d: {
    endpoint: "/api/urban-heat-green-diffusion",
    title: "192. Fourier Green Heat-Island Kernel",
    note: "Exact 1D/2D Gaussian heat kernel, MSD=2dDt, FWHM radius, and conserved thermal plume integral.",
    defaults: { thermal_diffusivity: 1.5, elapsed_hours: 2.0, probe_km: 2.0, plume_energy: 100.0 },
    presets: [
      { label: "Evening Plume (t=2h)", values: { thermal_diffusivity: 1.5, elapsed_hours: 2.0, probe_km: 2.0, plume_energy: 100.0 } },
      { label: "Sharp Peak (t=0.5h)", values: { thermal_diffusivity: 1.5, elapsed_hours: 0.5, probe_km: 1.0, plume_energy: 100.0 } },
      { label: "Dispersed (t=6h)", values: { thermal_diffusivity: 2.5, elapsed_hours: 6.0, probe_km: 4.0, plume_energy: 120.0 } },
    ],
    controls: [
      { key: "thermal_diffusivity", label: "Diffusivity D", min: 0.2, max: 4.0, step: 0.1 },
      { key: "elapsed_hours", label: "Elapsed Time t", min: 0.2, max: 8.0, step: 0.2 },
      { key: "probe_km", label: "Probe Radius r (km)", min: 0.0, max: 8.0, step: 0.2 },
      { key: "plume_energy", label: "Plume Energy Q", min: 20.0, max: 200.0, step: 10.0 },
    ],
  },
  arrowpratt: {
    endpoint: "/api/certainty-equivalent-crra",
    title: "193. Arrow-Pratt CRRA Risk Premium",
    note: "Exact CRRA certainty equivalent vs local Arrow-Pratt quadratic approximation (1/2)*(gamma/W)*sigma^2.",
    defaults: { wealth_w: 100.0, shock_sigma: 30.0, crra_gamma: 3.0 },
    presets: [
      { label: "Standard (g=3, s=30)", values: { wealth_w: 100.0, shock_sigma: 30.0, crra_gamma: 3.0 } },
      { label: "Harmonic Exact (g=2, s=20)", values: { wealth_w: 100.0, shock_sigma: 20.0, crra_gamma: 2.0 } },
      { label: "Log Exact (g=1, s=20)", values: { wealth_w: 100.0, shock_sigma: 20.0, crra_gamma: 1.0 } },
      { label: "Tail Shock (g=4, s=45)", values: { wealth_w: 100.0, shock_sigma: 45.0, crra_gamma: 4.0 } },
    ],
    controls: [
      { key: "wealth_w", label: "Wealth W", min: 40.0, max: 200.0, step: 5.0 },
      { key: "shock_sigma", label: "Gamble Shock sigma", min: 2.0, max: 60.0, step: 2.0 },
      { key: "crra_gamma", label: "CRRA gamma", min: 0.5, max: 6.0, step: 0.25 },
    ],
  },
  zipfgibrat: {
    endpoint: "/api/city-size-zipf-law",
    title: "194. Gabaix-Gibrat Zipf City-Size Law",
    note: "Reflecting-floor Gibrat diffusion yields Pareto tail zeta=1/(1-s_min), exact Zipf limit as s_min->0, and Gini=1/(2*zeta-1).",
    defaults: { floor_share_smin: 0.05, primate_pop_m: 10.0, city_count: 16 },
    presets: [
      { label: "Near-Zipf (s_min=0.05)", values: { floor_share_smin: 0.05, primate_pop_m: 10.0, city_count: 16 } },
      { label: "Moderate Floor (0.20)", values: { floor_share_smin: 0.20, primate_pop_m: 10.0, city_count: 16 } },
      { label: "Flat Polycentric (0.40)", values: { floor_share_smin: 0.40, primate_pop_m: 12.0, city_count: 20 } },
    ],
    controls: [
      { key: "floor_share_smin", label: "Min Share Floor s_min", min: 0.01, max: 0.45, step: 0.01 },
      { key: "primate_pop_m", label: "Primate City (M)", min: 2.0, max: 30.0, step: 1.0 },
      { key: "city_count", label: "Ranked Cities K", min: 6, max: 32, step: 2 },
    ],
  },
  kraftentropy: {
    endpoint: "/api/civic-telemetry-kraft-coding",
    title: "195. Kraft-McMillan Optimal Source Coding",
    note: "Exact 4-symbol prefix-free Huffman vs Shannon coding certifying Kraft sum <= 1 and H <= L_huff < H+1.",
    defaults: { p_normal: 0.50, p_advisory: 0.25, p_warning: 0.125, p_emergency: 0.125 },
    presets: [
      { label: "Dyadic Tight (0 redundancy)", values: { p_normal: 0.50, p_advisory: 0.25, p_warning: 0.125, p_emergency: 0.125 } },
      { label: "Uniform Balanced [2,2,2,2]", values: { p_normal: 0.25, p_advisory: 0.25, p_warning: 0.25, p_emergency: 0.25 } },
      { label: "Heavy Calm Skew [1,2,3,3]", values: { p_normal: 0.70, p_advisory: 0.15, p_warning: 0.10, p_emergency: 0.05 } },
    ],
    controls: [
      { key: "p_normal", label: "Weight Normal", min: 0.05, max: 0.85, step: 0.025 },
      { key: "p_advisory", label: "Weight Advisory", min: 0.05, max: 0.50, step: 0.025 },
      { key: "p_warning", label: "Weight Warning", min: 0.025, max: 0.40, step: 0.025 },
      { key: "p_emergency", label: "Weight Emergency", min: 0.025, max: 0.40, step: 0.025 },
    ],
  },
  bordavoting: {
    endpoint: "/api/ranked-choice-transit-vote",
    title: "196. Borda-Condorcet Voting Paradox",
    note: "Exact 3-alternative plurality, Borda count, and pairwise majority margins witnessing Condorcet cycles and Borda flips.",
    defaults: { rail_first: 40, bus_first: 35, bike_first: 25, compromise_bus: 0 },
    presets: [
      { label: "Condorcet Cycle + Flip", values: { rail_first: 40, bus_first: 35, bike_first: 25, compromise_bus: 0 } },
      { label: "Compromise Bus Winner", values: { rail_first: 30, bus_first: 25, bike_first: 15, compromise_bus: 30 } },
      { label: "Symmetric Tie (33/33/33)", values: { rail_first: 33, bus_first: 33, bike_first: 33, compromise_bus: 0 } },
    ],
    controls: [
      { key: "rail_first", label: "Bloc ABC (Rail>Bus>Bike)", min: 0, max: 80, step: 1 },
      { key: "bus_first", label: "Bloc BCA (Bus>Bike>Rail)", min: 0, max: 80, step: 1 },
      { key: "bike_first", label: "Bloc CAB (Bike>Rail>Bus)", min: 0, max: 80, step: 1 },
      { key: "compromise_bus", label: "Bloc BAC (Bus>Rail>Bike)", min: 0, max: 80, step: 1 },
    ],
  },
  gibbsfree: {
    endpoint: "/api/logit-gibbs-discrete-choice",
    title: "197. Gibbs-Helmholtz Logit Partition",
    note: "Exact McFadden log-sum consumer surplus F = E[u] + H/beta, zero Legendre duality gap, and variance heat capacity.",
    defaults: { u_rail: 3.0, u_car: 2.2, u_bus: 1.4, u_walk: 0.5, rationality_beta: 1.5 },
    presets: [
      { label: "Moderate Rationality (b=1.5)", values: { u_rail: 3.0, u_car: 2.2, u_bus: 1.4, u_walk: 0.5, rationality_beta: 1.5 } },
      { label: "High-Noise Limit (b=0.25)", values: { u_rail: 3.0, u_car: 2.2, u_bus: 1.4, u_walk: 0.5, rationality_beta: 0.25 } },
      { label: "Sharp Argmax (b=5.0)", values: { u_rail: 3.0, u_car: 2.2, u_bus: 1.4, u_walk: 0.5, rationality_beta: 5.0 } },
    ],
    controls: [
      { key: "u_rail", label: "Utility Rail", min: 0.0, max: 5.0, step: 0.1 },
      { key: "u_car", label: "Utility Car", min: 0.0, max: 5.0, step: 0.1 },
      { key: "u_bus", label: "Utility Bus", min: 0.0, max: 5.0, step: 0.1 },
      { key: "rationality_beta", label: "Inverse Temp beta", min: 0.15, max: 6.0, step: 0.15 },
    ],
  },
  leontiefio: {
    endpoint: "/api/leontief-input-output-multiplier",
    title: "198. Leontief Perron-Frobenius IO",
    note: "Closed-form Hawkins-Simon Leontief inverse (I-A)^(-1) verified against exact 40-term Neumann series and Perron root rho(A).",
    defaults: { intra_sector_a: 0.20, cross_sector_a: 0.15, demand_energy: 100.0, demand_mfg: 80.0, demand_services: 60.0 },
    presets: [
      { label: "Balanced 2x Multiplier", values: { intra_sector_a: 0.20, cross_sector_a: 0.15, demand_energy: 100.0, demand_mfg: 80.0, demand_services: 60.0 } },
      { label: "High Interdependence", values: { intra_sector_a: 0.30, cross_sector_a: 0.22, demand_energy: 100.0, demand_mfg: 90.0, demand_services: 70.0 } },
      { label: "Decoupled Light IO", values: { intra_sector_a: 0.10, cross_sector_a: 0.05, demand_energy: 100.0, demand_mfg: 80.0, demand_services: 60.0 } },
    ],
    controls: [
      { key: "intra_sector_a", label: "Intra-Sector a_diag", min: 0.02, max: 0.42, step: 0.02 },
      { key: "cross_sector_a", label: "Cross-Sector a_off", min: 0.02, max: 0.24, step: 0.01 },
      { key: "demand_energy", label: "Demand Energy", min: 20.0, max: 200.0, step: 10.0 },
      { key: "demand_mfg", label: "Demand Mfg", min: 20.0, max: 200.0, step: 10.0 },
    ],
  },
  bellmanval: {
    endpoint: "/api/infrastructure-bellman-renewal",
    title: "199. Banach-Bellman Renewal Contraction",
    note: "Blackwell-Banach sup-norm contraction value iteration certifying geometric decay <= beta and optimal replacement threshold.",
    defaults: { discount_beta: 0.85, decay_cost_slope: 3.0, rebuild_capex: 18.0 },
    presets: [
      { label: "Standard Asset (b=0.85)", values: { discount_beta: 0.85, decay_cost_slope: 3.0, rebuild_capex: 18.0 } },
      { label: "Cheap Capex Rebuild", values: { discount_beta: 0.85, decay_cost_slope: 4.5, rebuild_capex: 10.0 } },
      { label: "Patient Horizon (b=0.94)", values: { discount_beta: 0.94, decay_cost_slope: 3.0, rebuild_capex: 22.0 } },
    ],
    controls: [
      { key: "discount_beta", label: "Discount Factor beta", min: 0.30, max: 0.96, step: 0.02 },
      { key: "decay_cost_slope", label: "Decay Cost Slope", min: 1.0, max: 8.0, step: 0.5 },
      { key: "rebuild_capex", label: "Rebuild Capex R", min: 6.0, max: 40.0, step: 2.0 },
    ],
  },
  noethercorridor: {
    endpoint: "/api/noether-corridor-conservation",
    title: "200. Discrete Veselov-Noether (4,000-Thm Seal)",
    note: "SO(2)-invariant symplectic Stormer-Verlet variational orbit conserving discrete angular momentum to machine precision (<1e-13).",
    defaults: { traffic_inertia: 1.0, cbd_attraction_k: 1.0, step_dt: 0.12, start_radius: 2.0, tangential_speed: 1.2 },
    presets: [
      { label: "Elliptic Corridor (dt=0.12)", values: { traffic_inertia: 1.0, cbd_attraction_k: 1.0, step_dt: 0.12, start_radius: 2.0, tangential_speed: 1.2 } },
      { label: "Circular Orbit (v=2.0)", values: { traffic_inertia: 1.0, cbd_attraction_k: 1.0, step_dt: 0.15, start_radius: 2.0, tangential_speed: 2.0 } },
      { label: "Large Step Symplectic", values: { traffic_inertia: 1.0, cbd_attraction_k: 1.5, step_dt: 0.28, start_radius: 2.4, tangential_speed: 1.4 } },
    ],
    controls: [
      { key: "cbd_attraction_k", label: "Central Stiffness k", min: 0.25, max: 3.0, step: 0.25 },
      { key: "step_dt", label: "Symplectic Step dt", min: 0.04, max: 0.32, step: 0.02 },
      { key: "start_radius", label: "Initial Radius r0", min: 0.8, max: 3.5, step: 0.2 },
      { key: "tangential_speed", label: "Tangential Speed v0", min: 0.4, max: 3.0, step: 0.2 },
    ],
  },
};

const FIBER_LABELS = ["grad","hol","ord","syn","pad","deg","fish","dev","mem","mod","prob","coh","ent","ep","alg","cont","coind"];
const LANG_LABELS = ["L1 Field", "L2 Lang", "L3 Info", "L4 Spec"];

let activeRoom = "rosetta";
let roomState = {};
let lastResult = null;
for (const [k, r] of Object.entries(ROOMS)) roomState[k] = { ...r.defaults };

const fmt = (x, d = 4) => (typeof x === "number" && Number.isFinite(x) ? (Math.abs(x) < 1e-12 ? 0 : x).toFixed(d) : String(x));
const fmtTick = (x, d = 2) => (typeof x === "number" && Number.isFinite(x) ? (Math.abs(x) < 0.5 * Math.pow(10, -d) ? 0 : x).toFixed(d) : String(x));
const fmtSci = (x) => (typeof x === "number" && Number.isFinite(x) ? (Math.abs(x) < 1e-12 ? "0.0000" : (Math.abs(x) < 1e-3 ? x.toExponential(2) : x.toFixed(4))) : String(x));

function cssVar(name) {
  return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
}

function renderBarSVG(labels, values, maxVal, colorVar, opts = {}) {
  const W = opts.width || 460, H = opts.height || 205;
  const padL = 42, padR = 14, padT = 14, padB = 34;
  const pw = W - padL - padR, ph = H - padT - padB;
  const minRaw = Math.min(0, ...values);
  const maxRaw = Math.max(0, ...values);
  const hasNeg = minRaw < -1e-12;
  const ymax = hasNeg ? Math.max(1e-6, maxRaw * 1.15, (maxVal || 0) * 0.5) : (maxVal || Math.max(1e-6, maxRaw) * 1.15);
  const ymin = hasNeg ? Math.min(-1e-6, minRaw * 1.15) : 0;
  const span = Math.max(1e-9, ymax - ymin);
  const mapY = (v) => padT + ph - ((v - ymin) / span) * ph;
  const y0 = mapY(0);
  const barW = pw / Math.max(1, labels.length);
  const col = cssVar(colorVar || "--accent");
  const grid = cssVar("--grid");
  const muted = cssVar("--muted");
  const yDec = span < 0.25 ? 3 : (Math.max(Math.abs(ymax), Math.abs(ymin)) >= 10 ? 0 : 2);
  let s = `<svg viewBox="0 0 ${W} ${H}">`;
  for (let g = 0; g <= 4; g++) {
    const y = padT + (ph * g) / 4;
    const v = ymax - (span * g) / 4;
    s += `<line x1="${padL}" y1="${y}" x2="${W - padR}" y2="${y}" stroke="${grid}" stroke-width="1"/>`;
    s += `<text x="${padL - 5}" y="${y + 3}" text-anchor="end" fill="${muted}" font-size="9">${fmtTick(v, yDec)}</text>`;
  }
  if (hasNeg) {
    s += `<line x1="${padL}" y1="${y0.toFixed(1)}" x2="${W - padR}" y2="${y0.toFixed(1)}" stroke="${muted}" stroke-dasharray="3 2" stroke-width="1.1"/>`;
  }
  values.forEach((v, i) => {
    const clamped = Math.max(ymin, Math.min(ymax, v));
    const yv = mapY(clamped);
    const y = Math.min(y0, yv);
    const h = Math.max(0, Math.abs(yv - y0));
    const x = padL + i * barW + barW * 0.16;
    const w = Math.max(4, barW * 0.68);
    const fill = opts.colors ? cssVar(opts.colors[i % opts.colors.length]) : col;
    s += `<rect x="${x}" y="${y.toFixed(1)}" width="${w}" height="${h.toFixed(1)}" rx="3" fill="${fill}" opacity="0.88"/>`;
    const lbl = labels[i];
    const fs = labels.length > 10 ? 8 : 9.5;
    s += `<text x="${x + w / 2}" y="${H - 12}" text-anchor="middle" fill="${muted}" font-size="${fs}">${lbl}</text>`;
  });
  s += `</svg>`;
  return s;
}

function renderLineSVG(xs, series, opts = {}) {
  const W = opts.width || 460, H = opts.height || 205;
  const padL = 44, padR = 16, padT = 14, padB = opts.xLabel ? 42 : 28;
  const pw = W - padL - padR, ph = H - padT - padB;
  const allY = series.flatMap((s) => s.ys);
  let ymin = opts.ymin !== undefined ? opts.ymin : Math.min(...allY);
  let ymax = opts.ymax !== undefined ? opts.ymax : Math.max(...allY);
  if (Math.abs(ymax - ymin) < 1e-9) { ymin -= 0.5; ymax += 0.5; }
  const xmin = Math.min(...xs), xmax = Math.max(...xs);
  const mapX = (x) => padL + ((x - xmin) / Math.max(1e-12, xmax - xmin)) * pw;
  const mapY = (y) => padT + ph - ((y - ymin) / Math.max(1e-12, ymax - ymin)) * ph;
  const grid = cssVar("--grid"), muted = cssVar("--muted");
  let s = `<svg viewBox="0 0 ${W} ${H}">`;
  const yDec = (ymax - ymin) < 0.15 ? 3 : (Math.abs(ymax) >= 10 ? 1 : 2);
  for (let g = 0; g <= 4; g++) {
    const y = padT + (ph * g) / 4;
    const val = ymax - ((ymax - ymin) * g) / 4;
    s += `<line x1="${padL}" y1="${y}" x2="${W - padR}" y2="${y}" stroke="${grid}" stroke-width="1"/>`;
    s += `<text x="${padL - 5}" y="${y + 3}" text-anchor="end" fill="${muted}" font-size="9">${fmtTick(val, yDec)}</text>`;
  }
  if (opts.vline !== undefined && opts.vline >= xmin && opts.vline <= xmax) {
    const vx = mapX(opts.vline);
    s += `<line x1="${vx}" y1="${padT}" x2="${vx}" y2="${padT + ph}" stroke="${cssVar("--accent-warm")}" stroke-dasharray="4 3" stroke-width="1.5"/>`;
  }
  series.forEach((ser) => {
    const col = cssVar(ser.color || "--accent");
    const pts = xs.map((x, i) => `${mapX(x).toFixed(1)},${mapY(ser.ys[i]).toFixed(1)}`).join(" ");
    s += `<polyline fill="none" stroke="${col}" stroke-width="2.2" points="${pts}"/>`;
    if (xs.length <= 25) {
      xs.forEach((x, i) => {
        s += `<circle cx="${mapX(x).toFixed(1)}" cy="${mapY(ser.ys[i]).toFixed(1)}" r="2.7" fill="${col}"/>`;
      });
    }
  });
  const tickY = padT + ph + 13;
  s += `<text x="${padL}" y="${tickY}" fill="${muted}" font-size="9">${opts.xMinLabel ?? fmtTick(xmin, 2)}</text>`;
  s += `<text x="${W - padR}" y="${tickY}" text-anchor="end" fill="${muted}" font-size="9">${opts.xMaxLabel ?? fmtTick(xmax, 2)}</text>`;
  if (opts.xLabel) s += `<text x="${padL + pw / 2}" y="${H - 5}" text-anchor="middle" fill="${muted}" font-size="9">${opts.xLabel}</text>`;
  s += `</svg>`;
  return s;
}

function renderMatrixSVG(matrix, labels) {
  const W = 440, H = 205;
  const padL = 74, padT = 26, cellW = 84, cellH = 38;
  const ink = cssVar("--ink"), muted = cssVar("--muted"), acc = cssVar("--accent");
  let s = `<svg viewBox="0 0 ${W} ${H}">`;
  labels.forEach((l, j) => {
    s += `<text x="${padL + j * cellW + cellW / 2}" y="16" text-anchor="middle" fill="${muted}" font-size="10" font-weight="600">${l}</text>`;
  });
  matrix.forEach((row, i) => {
    s += `<text x="${padL - 8}" y="${padT + i * cellH + cellH / 2 + 4}" text-anchor="end" fill="${muted}" font-size="10" font-weight="600">${labels[i]}</text>`;
    row.forEach((v, j) => {
      const x = padL + j * cellW + 3, y = padT + i * cellH + 3;
      const op = (0.12 + 0.72 * Math.max(0, Math.min(1, v))).toFixed(2);
      s += `<rect x="${x}" y="${y}" width="${cellW - 6}" height="${cellH - 6}" rx="5" fill="${acc}" opacity="${op}"/>`;
      s += `<text x="${x + (cellW - 6) / 2}" y="${y + (cellH - 6) / 2 + 4}" text-anchor="middle" fill="${v > 0.65 ? "#ffffff" : ink}" font-size="11" font-family="ui-monospace, monospace" font-weight="700">${(v * 100).toFixed(1)}%</text>`;
    });
  });
  s += `</svg>`;
  return s;
}

function cardHTML(title, tag, bodyHTML, footHTML = "", wide = false) {
  return `<article class="card${wide ? " wide" : ""}"><div class="card-head"><h3 class="card-title">${title}</h3><span class="card-tag">${tag}</span></div>${bodyHTML}${footHTML ? `<div class="card-foot">${footHTML}</div>` : ""}</article>`;
}

function escHtml(v) {
  return String(v).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function kpiHTML(label, value, sub = "") {
  return `<div class="kpi"><div class="kpi-label">${escHtml(label)}</div><div class="kpi-value">${escHtml(value)}</div><div class="kpi-sub">${escHtml(sub)}</div></div>`;
}

function renderKPIs(items) {
  document.getElementById("kpi-strip").innerHTML = items.map(
    (k) => kpiHTML(k.label, k.value, k.sub)
  ).join("");
}

function renderRoomResult(room, data) {
  const kpi = document.getElementById("kpi-strip");
  const grid = document.getElementById("plot-grid");
  if (room === "rosetta") {
    const mcf = data.indpro_mcf, op = data.open_language, rg = data.trans_cardinality_rg, ch = data.extended_chomsky;
    renderKPIs([
      { label: "IndPro MCF Decode Err", value: fmtSci(mcf.max_decode_error), sub: `${mcf.dynamic_sound_of_17}/17 dynamic sound` },
      { label: "L2^open Parse [rho1,rho2]", value: fmt(op.commutator_norm, 3), sub: `Clock reparam err ${fmtSci(op.clock_reparam_error)}` },
      { label: "UV->IR RG Conservation", value: fmtSci(rg.max_conservation_error), sub: `Exported ${fmt(rg.exported_env_energy, 2)} / ${fmt(rg.initial_total_energy, 1)}` },
      { label: "Extended Chomsky Tier", value: `Rank ${ch.rank}/7`, sub: ch.tier_label },
    ]);
    const steps = rg.curve_ir.map((_, i) => i);
    const hubRows = data.star_hubs.map((h) =>
      `<tr><td>${h.hub}</td><td>${(h.mean_non_hub_amplification * 100).toFixed(2)}%</td><td>${(h.mean_triangle_cocycle * 100).toFixed(2)}%</td><td>${h.dynamic_sound_of_17}/17</td></tr>`
    ).join("");
    grid.innerHTML = [
      cardHTML("17-Fiber Ind/Pro MCF-IR Profile", "phainein::rosetta",
        renderBarSVG(FIBER_LABELS, data.fibers, 1.0, "--accent", {
          colors: ["--accent","--accent-warm","--accent-plum","--accent-teal","--accent-ochre","--accent","--accent-forest","--accent-warm","--accent-plum","--accent-teal","--accent-forest","--accent-plum","--accent-warm","--accent-ochre","--accent","--accent-teal","--accent-plum"]
        }),
        `<span>Classical [0..9] · Stochastic-Quantum [10..13] · Trans-Finite [14..16]</span>`),
      cardHTML("4x4 Direct Pairwise Compilation Fidelity", "ADR 0282",
        renderMatrixSVG(data.direct_fidelity_matrix, LANG_LABELS),
        `<span>CRT mod-30030 exact: ${mcf.crt_reconstructed_mod_30030} · PID XOR synergy: ${fmt(data.pid_xor.synergy_bits, 3)} bits</span>`),
      cardHTML("UV -> IR Trans-Cardinality Energy Export Conservation", "Inf -> Fin",
        renderLineSVG(steps, [
          { ys: rg.curve_uv, color: "--accent-warm" },
          { ys: rg.curve_env, color: "--accent-forest" },
          { ys: rg.curve_ir, color: "--accent" },
        ], { ymin: 0, ymax: 15, xLabel: "RG Decimation Step" }),
        `<span>Orange: UV system modes · Green: Exported Env energy · Blue: Relevant IR modes (E_sys + E_env = const)</span>`),
      cardHTML("Pure Star-Hub Obstructions vs Ind/Pro MCF-IR", "2-Cocycle",
        `<table class="mini-table"><thead><tr><th>Hub</th><th>Non-Hub Amp</th><th>2-Cocycle</th><th>Dyn Sound</th></tr></thead><tbody>${hubRows}<tr><td><strong>IndPro MCF-IR</strong></td><td><strong>0.00%</strong></td><td><strong>0.00%</strong></td><td><strong>17/17</strong></td></tr></tbody></table>`,
        `<span>${ch.separation_witness}</span>`),
    ].join("");
  } else if (room === "econ") {
    const wl = data.wilson_loop, th = data.thermo_circulation, vf = data.value_field_economy, co = data.co_firewall, ve = data.embedded_verifier, io = data.io_lrg_atf;
    renderKPIs([
      { label: "GL(2) Wilson Curvature", value: fmt(wl.nonabelian_curvature, 4), sub: `det=${fmt(wl.determinant, 3)} · gauge err ${fmtSci(wl.gauge_invariance_error)}` },
      { label: "Schnakenberg / TUR Q", value: `${fmt(th.schnakenberg_sigma, 2)} / ${fmt(th.tur_Q, 3)}`, sub: `TUR Q >= 2 (eff ${(th.tur_efficiency * 100).toFixed(1)}%)` },
      { label: "C-O Firewall Shadow Cost", value: fmt(co.shadow_cost, 1), sub: `Util viol: ${co.utilitarian_violations} · C-O viol: ${co.co_violations}` },
      { label: "IO-LRG Commutator", value: fmt(io.aggregation_commutator_defect, 4), sub: `ATF det=${io.clearing_det_real}, sing primes [${io.clearing_singular_primes.join(",")}]` },
    ]);
    grid.innerHTML = [
      cardHTML("Non-Abelian GL(2) Arbitrage vs Scalar Deficit", "economics::nonabelian_gauge",
        renderBarSVG(["|Abelian def|", "Non-Ab ||W-I||", "Comm ||[U,V]||", "YM Action"], [
          Math.abs(wl.abelian_deficit), wl.nonabelian_curvature, wl.pair_commutator, wl.yang_mills_frob_action
        ], null, "--accent-warm", { colors: ["--accent", "--accent-warm", "--accent-plum", "--accent-ochre"] }),
        `<span>Even when det(W)=1 (zero scalar deficit), non-Abelian shear creates order-dependent redistribution.</span>`),
      cardHTML("C-O Firewall & Embedded Verifier Political Economy", "economics::generative_wealth",
        renderBarSVG(["Util Output", "C-O Output", "Capture Tempt", "Single Sanct", "Dual Cost"], [
          co.utilitarian_output, co.co_output, ve.capture_temptation, ve.expected_sanction,
          ve.dual_detection_prob * 120 + (roomState.econ.bounty || 25)
        ], null, "--accent-forest", { colors: ["--accent-warm", "--accent-forest", "--accent-warm", "--accent-ochre", "--accent"] }),
        `<span class="badge ${ve.embedded_captured ? "warn" : "ok"}">Embedded: ${ve.embedded_captured ? "CAPTURED" : "HONEST"}</span><span class="badge ok">Blind-Pool: HONEST</span><span class="badge ${ve.dual_coaudit_honest ? "ok" : "warn"}">Dual Co-Audit: ${ve.dual_coaudit_honest ? "HONEST" : "CAPTURED"}</span>`),
      cardHTML("Ginzburg-Landau Noether Current & Relational Wealth", "phainein::field",
        renderBarSVG(["Accumulation", "Circulation", "TUR Eff", "R_wealth"], [
          vf.noether_accumulation_share, vf.noether_circulation_share, th.tur_efficiency, Math.min(1.0, io.relational_wealth_index)
        ], 1.0, "--accent-teal", { colors: ["--accent", "--accent-teal", "--accent-forest", "--accent-plum"] }),
        `<span>Field energy relaxed ${fmt(vf.initial_energy, 3)} -> ${fmt(vf.relaxed_energy, 3)} · U(1) gauge err ${fmtSci(vf.gauge_invariance_error)}</span>`),
      cardHTML("Multiscale IO-LRG & Dual-Place Clearing ATF", "economics::multiscale_value",
        renderBarSVG(["Fine Mult", "Macro Mult", "Agg Defect", "Sigma LB"], [
          io.mean_fine_multiplier, io.mean_macro_multiplier, io.aggregation_commutator_defect, th.tur_sigma_lower_bound
        ], null, "--accent-plum", { colors: ["--accent", "--accent-teal", "--accent-warm", "--accent-forest"] }),
        `<span>Real clearing det=${io.clearing_det_real}; singular discrete prime lots: [${io.clearing_singular_primes.join(", ") || "none"}]</span>`),
    ].join("");
  } else if (room === "market") {
    const sh = data.observer_sheaf, rf = data.reflexivity, ct = data.consent_and_topology, gc = data.generative_cases;
    renderKPIs([
      { label: "Observer Sheaf H^0 / H^1", value: `${sh.dim_h0} / ${sh.dim_h1}`, sub: sh.globally_consistent ? "Consistent global price exists" : "Frustrated loop: no consensus" },
      { label: "Robinson Consistency", value: fmt(sh.robinson_radius, 3), sub: `Post-diffusion E = ${fmtSci(sh.final_disagreement)}` },
      { label: "Reflexive |[O, T]|", value: fmt(rf.commutator, 4), sub: `O(T)=${fmt(rf.trans_then_obs, 3)} vs T(O)=${fmt(rf.obs_then_trans, 3)}` },
      { label: "Price Eq Residual", value: fmtSci(gc.price_identity_residual), sub: `Sel=${fmt(gc.price_selection_term, 3)} + Trans=${fmt(gc.price_transmission_term, 3)}` },
    ]);
    const tIdx = gc.cobweb_trajectory.map((_, i) => i);
    grid.innerHTML = [
      cardHTML("Cobweb Price Trajectory & Stability Bifurcation", "markets::sheaf_observers (U §9)",
        renderLineSVG(tIdx, [{ ys: gc.cobweb_trajectory, color: gc.cobweb_convergent ? "--accent-forest" : "--accent-warm" }],
          { xLabel: "Market Period t" }),
        `<span>|b_s / b_d| = ${fmt(gc.cobweb_stability_ratio, 3)} (${gc.cobweb_convergent ? "Convergent" : "Explosive"}) · p* = ${fmt(gc.cobweb_equilibrium_price, 2)}</span>`),
      cardHTML("Observer Sheaf Consensus Valuations & Disagreement", "ploke::sheaf_gauge (H2)",
        renderBarSVG(["Obs 0", "Obs 1", "Obs 2", "Init E", "Final E"], [
          ...sh.consensus_valuations, sh.initial_disagreement, sh.final_disagreement
        ], null, "--accent", { colors: ["--accent", "--accent-teal", "--accent-plum", "--accent-warm", "--accent-forest"] }),
        `<span>Kind-creation delta chi = ${ct.delta_euler}, delta b1 = ${ct.delta_betti1} · Deposit run: ${gc.deposit_run_withdrawn}/8 (${gc.deposit_run_insolvent ? "INSOLVENT" : "SOLVENT"})</span>`),
    ].join("");
  } else if (room === "spinfoam") {
    const rd = data.regge_dirac, ci = data.circulation, ob = data.urban_observer_sheaf, hg = data.higher_gauge_braid;
    renderKPIs([
      { label: "Regge Gauss-Bonnet Err", value: fmtSci(rd.gauss_bonnet_error), sub: `chi=${rd.euler_characteristic} · Dirac D^2 err ${fmtSci(rd.dirac_squaring_error)}` },
      { label: "Schnakenberg Street sigma", value: fmt(ci.schnakenberg_sigma, 2), sub: `TUR lower bound ${fmt(ci.tur_sigma_lower_bound, 2)}` },
      { label: "SO(2) Spin-Foam Action", value: fmt(ci.spin_foam_action, 4), sub: `Gauge invariance err ${fmtSci(ci.gauge_invariance_error)}` },
      { label: "Braid Mixing h_top", value: fmt(hg.topological_entropy, 4), sub: `${hg.chaotic_mixing ? "Pseudo-Anosov 2 ln(phi)" : "Integrable (0)"} · Mixing ${(hg.physical_mixing_efficiency * 100).toFixed(1)}%` },
    ]);
    grid.innerHTML = [
      cardHTML("Hodge-Schnakenberg Street Power Decomposition", "urban::spin_foam",
        renderBarSVG(["Grad Share", "Curl Share", "Harm Share", "Mixing Eff"], [
          ci.gradient_share, ci.curl_share, ci.harmonic_share, hg.physical_mixing_efficiency
        ], 1.0, "--accent-teal", { colors: ["--accent", "--accent-warm", "--accent-plum", "--accent-forest"] }),
        `<span>Potential power=${fmt(ci.potential_power, 2)} · Topological power=${fmt(ci.topological_power, 2)} · Orth err ${fmtSci(ci.hodge_orthogonality_err)}</span>`),
      cardHTML("Regge Vertex Curvatures, Sheaf & 2-Gauge Verification", "ploke::higher_gauge",
        renderBarSVG(["kappa(v0)", "kappa(v1)", "kappa(v2)", "h_top", "Sheaf H^0"], [
          ...rd.vertex_curvatures, hg.topological_entropy, ob.dim_h0
        ], null, "--accent-plum", { colors: ["--accent", "--accent", "--accent", "--accent-warm", "--accent-forest"] }),
        `<span class="badge ok">Peiffer Valid: ${hg.peiffer_valid}</span><span class="badge ok">YB Err: ${fmtSci(hg.yang_baxter_error)}</span><span class="badge ${ob.unified_dominance ? "ok" : "warn"}">Urban Sheaf: ${ob.unified_dominance ? "UNIFIED" : "FRUSTRATED"}</span>`),
    ].join("");
  } else if (room === "urbanrg") {
    const lrg = data.lrg, mix = data.multiscale_mixing, fl = data.lwr_fluid, mk = data.mckean_pinning;
    renderKPIs([
      { label: "LRG Mesoscale Peak tau*", value: fmt(lrg.characteristic_tau, 3), sub: `Max specific heat C = ${fmt(lrg.max_specific_heat, 3)}` },
      { label: "Theil Mixing Conservation", value: fmtSci(mix.conservation_residual), sub: `Between ${(mix.mesoscale_share * 100).toFixed(1)}% · Total M=${fmt(mix.total_M, 3)}` },
      { label: "LWR Mass Conservation", value: fmtSci(fl.mass_conservation_error), sub: `${fl.local_centers_count} urban centers detected` },
      { label: "McKean Pinning d_crit", value: fmt(mk.exact_critical_d, 3), sub: mk.numerically_pinned ? `PINNED (d=${fmt(mk.coupling_d, 2)}, v=0)` : `PROPAGATING (v=${fmt(mk.front_velocity, 2)})` },
    ]);
    const logTau = lrg.tau_grid.map((t) => Math.log10(Math.max(1e-6, t)));
    const cells = fl.final_density.map((_, i) => i);
    grid.innerHTML = [
      cardHTML("Urban Laplacian RG: Spectral Entropy & Specific Heat", "urban::renormalization",
        renderLineSVG(logTau, [
          { ys: lrg.spectral_entropy, color: "--accent" },
          { ys: lrg.specific_heat, color: "--accent-warm" },
        ], { xLabel: "log10(diffusion scale tau)" }),
        `<span>Blue: Spectral entropy S(tau) · Orange: Specific heat C(tau) mesoscale peak</span>`),
      cardHTML("McKean Discrete Street Front Pinning Phase Transition", "d_crit = a(1-a)/(1-2a)^2",
        renderLineSVG(mk.sweep_d, [{ ys: mk.sweep_velocity, color: "--accent-plum" }],
          { vline: mk.exact_critical_d, ymin: 0, xLabel: "Street Coupling d (dashed = exact d_crit)" }),
        `<span>Active holdings: ${mk.initial_active} -> ${mk.final_active} · Exact analytical threshold d_crit(${fmt(mk.threshold_a, 2)}) = ${fmt(mk.exact_critical_d, 3)}</span>`),
      cardHTML("Conservative Viscous LWR Urban Corridor Density", "Exact Mass Conservation",
        renderLineSVG(cells, [{ ys: fl.final_density, color: "--accent-teal" }],
          { width: 920, height: 215, ymin: 0, ymax: 1.0, xLabel: "Corridor Cell i" }),
        `<span>Initial mass ${fmt(fl.initial_mass, 4)} == Final mass ${fmt(fl.final_mass, 4)}</span>`, true),
    ].join("");
  } else if (room === "quantum") {
    const lb = data.lindblad, ep = data.exceptional_point, flq = data.floquet_monodromy, fc = data.four_formalism_city;
    renderKPIs([
      { label: "Lindblad Trace Drift", value: fmtSci(lb.trace_drift), sub: `Purity ${fmt(lb.initial_purity, 2)} -> ${fmt(lb.final_purity, 3)}` },
      { label: "Policy Commutator ||[HA,HB]||", value: fmt(lb.policy_commutator_norm, 3), sub: `l1-coherence ${fmt(lb.final_l1_coherence, 3)}` },
      { label: "Liouvillian EP Slope", value: fmt(ep.puiseux_slope, 4), sub: `Diabolic slope ${fmt(ep.diabolic_slope, 2)} (exact 1/2 vs 1)` },
      { label: "4-Formalism City Tier", value: `Rank ${fc.chomsky_rank}/7`, sub: `${fc.mcf_dynamic_sound_of_17}/17 sound · decode err ${fmtSci(fc.mcf_max_decode_error)}` },
    ]);
    grid.innerHTML = [
      cardHTML("GKSL Lindblad Urban Decoherence & Purity Trajectory", "urban::quantum_relational",
        renderLineSVG(lb.t_grid, [
          { ys: lb.purity_curve, color: "--accent" },
          { ys: lb.coherence_curve, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.05, xLabel: "Evolution Time t" }),
        `<span>Blue: Purity Tr(rho^2) · Orange: Off-diagonal l1 coherence · Hermiticity drift ${fmtSci(lb.hermiticity_drift)}</span>`),
      cardHTML("Four-Formalism Living City 17-Fiber Profile", "E3(E) IndProMCF",
        renderBarSVG(FIBER_LABELS, fc.mcf_17_fibers, 1.0, "--accent-plum"),
        `<span>Floquet Magnus curvature=${fmt(flq.magnus_order_curvature, 4)} · Chirality=${fmt(flq.cycle_chirality_asymmetry, 4)} · Pure L2 hub amp=${(fc.hub_amplification_via_lang * 100).toFixed(2)}%</span>`),
    ].join("");
  } else if (room === "dowker") {
    const dd = data.dowker_duality, ob = data.fourway_obstruction, mx = data.multiplex_transition, en = data.horizon_entrenchment, mz = data.mori_zwanzig;
    renderKPIs([
      { label: "Dowker Homology Duality", value: `b0=${dd.row_betti0}, b1=${dd.row_betti1}`, sub: dd.duality_holds ? "Exact row == col Betti match" : "Mismatch" },
      { label: "4-Way Obstruction L1 Gap", value: fmt(ob.joint_l1_separation, 2), sub: `Pairwise marginal diff ${fmtSci(ob.max_pairwise_marginal_diff)} · Witness err ${fmtSci(ob.witness_recovery_err)}` },
      { label: "Radicchi-Arenas D_x*", value: fmt(mx.critical_dx_upper_bound, 3), sub: `Fused Fiedler lambda_2(L_avg) = ${fmt(mx.fused_average_fiedler, 3)}` },
      { label: "Mori-Zwanzig Memory Err", value: fmt(mz.max_memory_projection_error, 4), sub: `Integrated memory weight ${fmt(mz.integrated_memory_weight, 2)}` },
    ]);
    const tSteps = mz.nonmarkov_trajectory.map((_, i) => i * 0.05);
    grid.innerHTML = [
      cardHTML("Radicchi-Arenas Multiplex Supra-Laplacian Transition", "ploke::dowker_multiplex",
        renderLineSVG(mx.dx_grid, [{ ys: mx.lambda2_curve, color: "--accent" }],
          { vline: mx.critical_dx_upper_bound, ymin: 0, xLabel: "Inter-layer Coupling D_x (dashed = fused/M)" }),
        `<span>Linear decoupled slope M*D_x transitions smoothly to fused systemic Fiedler ${fmt(mx.fused_average_fiedler, 3)}</span>`),
      cardHTML("Non-Markovian Mori-Zwanzig Volterra vs Markov Limit", "klimax::horizon_entrenchment",
        renderLineSVG(tSteps, [
          { ys: mz.nonmarkov_trajectory, color: "--accent-warm" },
          { ys: mz.markov_trajectory, color: "--accent-teal" },
        ], { xLabel: "Time t" }),
        `<span>Orange: Non-Markovian memory kernel · Teal: Memoryless Markovian projection</span>`),
      cardHTML("Wimsatt Generative Entrenchment & Horizon Persistence", "4-Layer Urban-Institutional DAG",
        renderBarSVG(["Arch Cost", "Grid Cost", "Zone Cost", "Popup Cost", "Arch Fast", "Popup Fast"], [
          ...en.entrenchment_costs, en.fast_persistence[0], en.fast_persistence[3]
        ], null, "--accent-plum", { width: 920, height: 215, colors: ["--accent", "--accent-teal", "--accent-plum", "--accent-ochre", "--accent-forest", "--accent-warm"] }),
        `<span>Upstream architectural layers carry strictly higher cascading alteration cost and shock persistence.</span>`, true),
    ].join("");
  } else if (room === "metabolism") {
    const pc = data.power_care, al = data.circulatory_alignment, ws = data.urban_water_soc, cn = data.climate_urban_nature;
    renderKPIs([
      { label: "Care Omission Inflation", value: `${fmt(pc.care_omission_inflation, 2)}x`, sub: pc.hidden_care_floor_breach ? "HIDDEN CARE FLOOR BREACH" : "Care continuity floor upheld" },
      { label: "Circulatory vs Scalar Min", value: `${fmt(al.circulatory_min_stock, 1)} vs ${fmt(al.scalar_min_stock, 2)}`, sub: al.scalar_collapse ? "Scalar collapses periphery" : "Stable" },
      { label: "Urban Water Overflow", value: fmt(ws.sponge_overflow, 1), sub: `Gray-only ${fmt(ws.gray_overflow, 1)} · WHO ${fmt(ws.who_supply_lpd, 1)} L/d` },
      { label: "3-Layer Cooling Resilience", value: `${fmt(cn.resilience_gain_ratio, 2)}x`, sub: `Cyclic scaffold H = ${fmt(cn.scaffold_entropy_bits, 3)} bits` },
    ]);
    grid.innerHTML = [
      cardHTML("Climate-Urban-Nature 3-Layer Multiplex Fiedler Curve", "urban::metabolic_criticality",
        renderLineSVG(cn.dx_grid, [{ ys: cn.lambda2_curve, color: "--accent-forest" }],
          { ymin: 0, xLabel: "Ecological-Infrastructure Coupling D_x" }),
        `<span>Built Street Grid + Green Canopy + Blue Thermal Refuge fused Fiedler = ${fmt(cn.fused_fiedler, 3)}</span>`),
      cardHTML("Circulatory Value Balance vs Scalar Proxy Peripheral Collapse", "economics::power_mediation",
        renderBarSVG(["Scalar N0", "Scalar N1", "Scalar N2", "Circ N0", "Circ N1", "Circ N2"], [
          ...al.scalar_stocks, ...al.circulatory_stocks
        ], null, "--accent", { colors: ["--accent-warm", "--accent-warm", "--accent-warm", "--accent-forest", "--accent-forest", "--accent-forest"] }),
        `<span class="badge ${pc.hidden_care_floor_breach ? "warn" : "ok"}">Care Floor: ${pc.hidden_care_floor_breach ? "BREACHED" : "UPHELD"}</span><span class="badge ok">WHO 50 L/cap/d: ${ws.who_floor_upheld ? "UPHELD" : "BREACHED"}</span>`),
    ].join("");
  } else if (room === "ricci") {
    const ic = data.interbank_curvature, rf = data.ricci_flow, td = data.topological_defects;
    renderKPIs([
      { label: "Bridge Ollivier-Ricci", value: fmt(ic.bridge_ollivier_ricci, 3), sub: `Clique=${fmt(ic.clique_ollivier_ricci, 3)} · gap ${fmtSci(ic.max_duality_gap)}` },
      { label: "2D Forman Clearing Lift", value: `+${fmt(ic.clearing_triangle_gain, 3)}`, sub: `Graph=${fmt(ic.mean_forman_graph, 2)} -> 2D=${fmt(ic.mean_forman_2complex, 2)}` },
      { label: "Ricci Flow Gap Ratio", value: `${fmt(rf.final_gap_ratio, 2)}x`, sub: `${rf.bottleneck_count} negative bottleneck edge(s)` },
      { label: "Poincare-Hopf Charge", value: fmt(td.total_charge, 1), sub: `Defects +${td.positive_count} / -${td.negative_count} · E=${fmt(td.coulomb_energy, 2)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Discrete Ollivier-Ricci Flow: Bridge Stretch vs Clique Contraction", "ploke::discrete_ricci",
        renderLineSVG(rf.iterations, [
          { ys: rf.bridge_weight_curve, color: "--accent-warm" },
          { ys: rf.clique_weight_curve, color: "--accent" },
        ], { ymin: 0, xLabel: "Ricci Flow Step t" }),
        `<span>Orange: Inter-cluster bridge weight stretches · Blue: Intra-clique weight contracts</span>`),
      cardHTML("Curvature Signatures: Exact Benchmarks & 2-Complex Forman", "economics::financial_curvature",
        renderBarSVG(["K4 Exact", "Clique", "2D Forman", "Bridge", "Star-Br"], [
          Math.max(0, ic.k4_exact_orc), Math.max(0, ic.clique_ollivier_ricci),
          Math.max(0, ic.clearing_triangle_gain), Math.abs(ic.bridge_ollivier_ricci), Math.abs(ic.star_bridge_exact_orc)
        ], null, "--accent-teal", { colors: ["--accent", "--accent-teal", "--accent-forest", "--accent-warm", "--accent-plum"] }),
        `<span class="badge ok">Poincare-Hopf Sum=0: ${td.poincare_hopf_conserved}</span><span class="badge ok">K4=2/3, Star-Bridge=-2/3</span>`),
    ].join("");
  } else if (room === "otgames") {
    const sp = data.spatial_commuting, og = data.open_game_supply_chain;
    renderKPIs([
      { label: "Transit Cost Reduction", value: fmt(sp.cost_reduction, 4), sub: `Before ${fmt(sp.baseline_cost, 3)} -> After ${fmt(sp.upgraded_cost, 3)}` },
      { label: "Kantorovich Duality Gap", value: fmtSci(sp.duality_gap), sub: `Sinkhorn self-div ${fmtSci(sp.sinkhorn_self_div)}` },
      { label: "Double Marginalization", value: fmt(og.double_marginalization_loss, 2), sub: `Int profit ${fmt(og.integrated_profit, 1)} vs Nash ${fmt(og.nash_total_profit, 1)}` },
      { label: "Metric 2-delta Bound", value: fmt(og.perturbed_max_regret, 3), sub: `<= ${fmt(og.lipschitz_bound_2delta, 2)} (${og.lipschitz_verified ? "VERIFIED" : "CHECK"})` },
    ]);
    grid.innerHTML = [
      cardHTML("Kantorovich Dual Residential Land Rents (Before vs After Rail)", "klimax::optimal_transport",
        renderBarSVG(["Base R0", "Base R1", "Base R2", "Rail R0", "Rail R1", "Rail R2"], [
          ...sp.baseline_rents, ...sp.upgraded_rents
        ], null, "--accent", { colors: ["--accent", "--accent", "--accent", "--accent-forest", "--accent-forest", "--accent-forest"] }),
        `<span>Inner ring commands prime Kantorovich rent; rail upgrade reallocates L1 flow ${fmt(sp.flow_l1_reallocation, 3)}.</span>`),
      cardHTML("Compositional Open-Game Supply Chain (Upstream ; Downstream)", "hermeneia::open_games",
        renderBarSVG(["Int p*", "Nash p", "Int Prof", "Nash Prof", "DM Loss"], [
          og.integrated_price, og.nash_retail_price, og.integrated_profit, og.nash_total_profit, og.double_marginalization_loss
        ], null, "--accent-warm", { colors: ["--accent-forest", "--accent-warm", "--accent", "--accent-teal", "--accent-plum"] }),
        `<span class="badge ${og.lipschitz_verified ? "ok" : "warn"}">2-delta Lipschitz: ${og.lipschitz_verified ? "VERIFIED" : "CHECK"}</span>`),
    ].join("");
  } else if (room === "mfg") {
    const cf = data.city_formation, w2 = data.maas_w2_flow, sd = data.street_disclinations;
    renderKPIs([
      { label: "Monocentric HHI (gamma<0)", value: fmt(cf.monocentric_hhi, 4), sub: `Entropy H = ${fmt(cf.monocentric_entropy, 3)}` },
      { label: "Polycentric HHI (gamma>0)", value: fmt(cf.polycentric_hhi, 4), sub: `Entropy H = ${fmt(cf.polycentric_entropy, 3)}` },
      { label: "Maas W2 Free-Energy Drop", value: fmt(w2.free_energy_drop, 4), sub: `Mass drift ${fmtSci(w2.max_mass_drift)} · Monotone=${w2.strictly_monotone}` },
      { label: "Nematic Street Defects", value: `+${sd.plus_half_count} / -${sd.minus_half_count}`, sub: `Net charge ${fmt(sd.net_charge, 1)} (Poincare-Hopf exact)` },
    ]);
    grid.innerHTML = [
      cardHTML("Urban MFG Spatial Density: Monocentric vs Polycentric", "urban::spatial_mfg",
        renderBarSVG(["M-Z0", "M-Z1", "M-Core", "M-Z3", "M-Z4", "P-Z0", "P-Z1", "P-Core", "P-Z3", "P-Z4"], [
          ...cf.monocentric_density, ...cf.polycentric_density
        ], 1.0, "--accent", { colors: ["--accent-warm","--accent-warm","--accent-warm","--accent-warm","--accent-warm","--accent-teal","--accent-teal","--accent-teal","--accent-teal","--accent-teal"] }),
        `<span>Orange: Agglomerated monocentric core · Teal: Congestion-dispersed polycentric city</span>`),
      cardHTML("Maas Discrete Wasserstein-2 Free-Energy Lyapunov Descent", "dF/dt <= 0 Exact",
        renderLineSVG(w2.steps, [{ ys: w2.free_energy_curve, color: "--accent-forest" }],
          { xLabel: "Maas W2 Gradient Flow Step" }),
        `<span>Strictly monotone Lyapunov relaxation conserving total urban population mass to ${fmtSci(w2.max_mass_drift)}.</span>`),
    ].join("");
  } else if (room === "keldysh") {
    const km = data.keldysh_market, ub = data.uhlmann_bures, pb = data.petri_bitemporal, tj = data.trajectory_justice_basins;
    renderKPIs([
      { label: "Keldysh FDT Violation", value: fmt(km.mean_fdt_violation, 4), sub: km.efficient_equilibrium ? "Equilibrium FDT exact" : `Heat flux J=${fmt(km.heat_flux, 3)} · EP=${fmt(km.entropy_production, 3)}` },
      { label: "Uhlmann Fidelity / Bures", value: `${fmt(ub.fidelity, 3)} / ${fmt(ub.bures_distance, 3)}`, sub: `Purity=${fmt(ub.purity, 3)} · det=${fmt(ub.determinant, 3)}` },
      { label: "Petri P-Invariant & Bitemp", value: `${pb.initial_invariant} == ${pb.final_invariant}`, sub: `Rev delta=${fmt(pb.revision_delta, 1)} · Causal=${pb.causal_monotone}` },
      { label: "Jain Fairness / Escape", value: `${fmt(tj.balanced_jain, 3)} vs ${fmt(tj.monopoly_jain, 3)}`, sub: tj.escaped_dead_attractor ? `ESCAPED (barrier=${fmt(tj.dead_escape_barrier, 2)})` : `TRAPPED (dead=${(tj.dead_capture_fraction * 100).toFixed(0)}%)` },
    ]);
    grid.innerHTML = [
      cardHTML("Keldysh Spectral Density A(w) & FDT Violation", "phainein::keldysh_gft",
        renderLineSVG(km.w_grid, [
          { ys: km.spectral_density_curve, color: "--accent" },
          { ys: km.fdt_violation_curve, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Frequency omega" }),
        `<span>Blue: Lorentzian spectral density A(w) (sum rule ${fmt(km.spectral_sum_rule, 3)}) · Orange: Non-equilibrium FDT violation</span>`),
      cardHTML("Trajectory-Justice Turn-Taking & Civic Dead-Attractor Escape", "urban::bitemporal_civic",
        renderBarSVG(["Bal Jain", "Mon Jain", "Escape Bar", "Plural H", "Fidelity", "Bures d"], [
          tj.balanced_jain, tj.monopoly_jain, tj.dead_escape_barrier, tj.plural_diversity, ub.fidelity, ub.bures_distance
        ], null, "--accent-plum", { colors: ["--accent-forest", "--accent-warm", "--accent-ochre", "--accent-teal", "--accent", "--accent-plum"] }),
        `<span class="badge ok">Petri P-Semiflow: ${pb.p_semiflow_exact}</span><span class="badge ${tj.escaped_dead_attractor ? "ok" : "warn"}">Civic Basin: ${tj.escaped_dead_attractor ? "ESCAPED" : "TRAPPED"}</span>`),
    ].join("");
  } else if (room === "tropical") {
    const pm = data.product_mix, ew = data.ewl_cooperation;
    renderKPIs([
      { label: "Walrasian Welfare", value: fmt(pm.walrasian_welfare, 1), sub: pm.market_cleared ? `Cleared p=(${fmt(pm.clearing_prices[0], 2)}, ${fmt(pm.clearing_prices[1], 2)})` : "Excess demand" },
      { label: "Unimodularity Audit", value: pm.substitutes_unimodular ? "PASS" : "FAIL", sub: `Non-unimodular trap flagged: ${pm.non_unimodular_detected}` },
      { label: "EWL (Q,Q) vs (D,D)", value: `${fmt(ew.quantum_qq_payoff, 2)} vs ${fmt(ew.classical_dd_payoff, 2)}`, sub: `Pareto gain +${fmt(ew.pareto_gain, 2)} · drift ${fmtSci(ew.unitarity_drift)}` },
      { label: "Quantum Nash Regret", value: fmtSci(ew.quantum_nash_regret), sub: ew.dilemma_resolved ? "DILEMMA RESOLVED" : "Unresolved (increase gamma)" },
    ]);
    grid.innerHTML = [
      cardHTML("EWL Entanglement Phase Transition: (Q,Q) Payoff & Regret", "hermeneia::causal_quantum_games",
        renderLineSVG(ew.gamma_frac_grid, [
          { ys: ew.qq_payoff_curve, color: "--accent-forest" },
          { ys: ew.qq_regret_curve, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Entanglement Fraction gamma / (pi/2)" }),
        `<span>Green: (Q,Q) mutual payoff · Orange: Unilateral deviation regret vanishes to 0 at gamma = pi/2</span>`),
      cardHTML("Baldwin-Klemperer Product-Mix Clearing & Welfare", "ploke::tropical_geometry",
        renderBarSVG(["Welfare", "Lyapunov", "Price A", "Price B", "EWL Q", "Class D"], [
          pm.walrasian_welfare, pm.dual_lyapunov_value, pm.clearing_prices[0], pm.clearing_prices[1], ew.quantum_qq_payoff, ew.classical_dd_payoff
        ], null, "--accent", { colors: ["--accent-forest","--accent","--accent-teal","--accent-plum","--accent-ochre","--accent-warm"] }),
        `<span class="badge ok">Cleared: ${pm.market_cleared}</span><span class="badge ${ew.dilemma_resolved ? "ok" : "warn"}">Quantum Nash: ${ew.dilemma_resolved}</span>`),
    ].join("");
  } else if (room === "metriplectic") {
    const gm = data.generic_macro, ph = data.port_hamiltonian, fp = data.financial_persistence;
    renderKPIs([
      { label: "GENERIC Energy Drift", value: fmtSci(gm.max_energy_drift), sub: `Degeneracy exact=${gm.degeneracy_exact} · S monotone=${gm.entropy_monotone}` },
      { label: "Macro Entropy Produced", value: fmt(gm.total_entropy_produced, 4), sub: "Second Law dS/dt >= 0 exact" },
      { label: "PHS Power Balance Err", value: fmtSci(ph.power_balance_residual), sub: `Supplied ${fmt(ph.supplied_work, 3)} · Diss ${fmt(ph.dissipated_energy, 3)}` },
      { label: "Crash H1 Persistence", value: `${fmt(fp.calm_h1_persistence, 3)} -> ${fmt(fp.panic_h1_persistence, 3)}`, sub: `b1: ${fp.calm_betti1} -> ${fp.panic_betti1} · Fiedler=${fmt(fp.panic_fiedler, 2)}` },
    ]);
    grid.innerHTML = [
      cardHTML("GENERIC Reversible Capital Cycle & Irreversible Entropy", "klimax::metriplectic_phs",
        renderLineSVG(gm.time_grid, [
          { ys: gm.capital_curve, color: "--accent" },
          { ys: gm.entropy_curve, color: "--accent-warm" },
        ], { xLabel: "Time t" }),
        `<span>Blue: Damped reversible capital oscillation q(t) · Orange: Monotone entropy s(t) with E(t) exact to ${fmtSci(gm.max_energy_drift)}</span>`),
      cardHTML("Port-Hamiltonian Passivity & Correlation Persistence Collapse", "economics::metriplectic_macro",
        renderBarSVG(["Supplied", "Dissipated", "Calm H1", "Panic H1", "Panic Fied"], [
          Math.max(0, ph.supplied_work), ph.dissipated_energy, fp.calm_h1_persistence, fp.panic_h1_persistence, fp.panic_fiedler
        ], null, "--accent-teal", { colors: ["--accent","--accent-warm","--accent-forest","--accent-plum","--accent-teal"] }),
        `<span class="badge ok">PHS Passive: ${ph.passive}</span><span class="badge ${fp.crash_detected ? "warn" : "ok"}">Panic Collapse: ${fp.crash_detected}</span>`),
    ].join("");
  } else if (room === "metro") {
    const mt = data.metro_timetable, gr = data.urban_energy_phs;
    renderKPIs([
      { label: "Karp Min Headway", value: `${fmt(mt.baseline_headway, 2)} min`, sub: `Upgraded: ${fmt(mt.upgraded_headway, 2)} min (save ${fmt(mt.headway_savings, 2)})` },
      { label: "Tropical Eigen Residual", value: fmtSci(mt.eigen_residual), sub: `Critical hubs: [${mt.critical_stations.join(",")}]` },
      { label: "Urban PHS Balance Err", value: fmtSci(gr.power_balance_residual), sub: `Passive=${gr.grid_passive} · Losses=${fmt(gr.distribution_losses, 3)}` },
      { label: "Renewable Port Work", value: fmt(gr.renewable_work, 3), sub: `Energy ${fmt(gr.initial_energy, 3)} -> ${fmt(gr.final_energy, 3)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Multi-Vector Urban Electricity-Heat PHS Stored Energy", "urban::tropical_transit_phs",
        renderLineSVG(gr.time_grid, [{ ys: gr.energy_curve, color: "--accent-forest" }],
          { ymin: 0, xLabel: "Diurnal Cycle Time t" }),
        `<span>3-vector battery + electric flux + district thermal buffer obeys exact power balance to ${fmtSci(gr.power_balance_residual)}.</span>`),
      cardHTML("Max-Plus Metro Headway & Synchronized Hub Offsets", "Karp Exact Eigenpair",
        renderBarSVG(["Base lam", "Upg lam", "Hub 0 v", "Hub 1 v", "Hub 2 v"], [
          mt.baseline_headway, mt.upgraded_headway, ...mt.synchronized_offsets
        ], null, "--accent", { colors: ["--accent-warm","--accent-forest","--accent","--accent-teal","--accent-plum"] }),
        `<span class="badge ok">Exact Eigenvector ||Av-(lam+v)|| = ${fmtSci(mt.eigen_residual)}</span>`),
    ].join("");
  } else if (room === "persistent") {
    const up = data.urban_persistence, pc = data.pearl_causal_te;
    renderKPIs([
      { label: "Intact vs Damaged H1", value: `${fmt(up.intact_h1_persistence, 3)} vs ${fmt(up.damaged_h1_persistence, 3)}`, sub: `Spectral-homology match: ${up.persistent_spectral_match}` },
      { label: "Pearl do(X) True ACE", value: `+${fmt(pc.pearl_do_ace, 3)}`, sub: `Naive obs diff: ${fmt(pc.naive_obs_diff, 3)}` },
      { label: "Simpson's Reversal", value: pc.simpsons_reversal ? "REVERSED" : "ALIGNED", sub: `Confounding bias ${fmt(pc.confounding_bias, 3)}` },
      { label: "Transfer Entropy Fwd/Bwd", value: `${fmt(pc.te_fwd_bits, 3)} / ${fmt(pc.te_bwd_bits, 3)} b`, sub: pc.causal_direction_ok ? "Upstream -> Downstream" : "Symmetric" },
    ]);
    grid.innerHTML = [
      cardHTML("Persistent 1-Hodge Laplacian: Betti_1(1,t) & Fiedler(1,t)", "ploke::persistent_hodge",
        renderLineSVG(up.scale_t_grid, [
          { ys: up.betti1_curve, color: "--accent-warm" },
          { ys: up.fiedler_curve, color: "--accent" },
        ], { ymin: 0, xLabel: "Upper Filtration Scale t (square diag = sqrt(2))" }),
        `<span>Orange: Persistent Betti_1 drops 1->0 at sqrt(2) · Blue: Persistent Fiedler eigenvalue jumps cleanly</span>`),
      cardHTML("Pearl Backdoor Causal Lift vs Confounded Bias & Transfer Entropy", "urban::persistent_urban_causal",
        renderBarSVG(["Pearl ACE", "|Obs Diff|", "|Bias|", "TE Fwd", "TE Bwd"], [
          Math.max(0, pc.pearl_do_ace), Math.abs(pc.naive_obs_diff), Math.abs(pc.confounding_bias), pc.te_fwd_bits, pc.te_bwd_bits
        ], null, "--accent-plum", { colors: ["--accent-forest","--accent-warm","--accent-ochre","--accent","--accent-teal"] }),
        `<span class="badge ${pc.simpsons_reversal ? "warn" : "ok"}">Simpson Reversal: ${pc.simpsons_reversal}</span><span class="badge ok">TE Direction: ${pc.causal_direction_ok}</span>`),
    ].join("");
  } else if (room === "activeinf") {
    const am = data.amari_geometry, ai = data.active_inference;
    renderKPIs([
      { label: "Amari Pythagorean Err", value: fmtSci(am.pythagorean_residual), sub: `Legendre duality err ${fmtSci(am.duality_residual)}` },
      { label: "Fisher-Rao Regime Dist", value: fmt(am.fisher_rao_regime_dist, 4), sub: `Orthogonal corner d_FR = ${fmt(am.fisher_rao_orthogonal_pi, 4)}` },
      { label: "VFE Exact Identity Err", value: fmtSci(ai.vfe_identity_residual), sub: `F[prior]=${fmt(ai.vfe_approx, 3)} -> F[post]=${fmt(ai.vfe_exact_posterior, 3)}` },
      { label: "Epistemic Info Gain", value: `${fmt(ai.epistemic_info_gain, 3)} nats`, sub: `Smart G=${fmt(ai.epistemic_G, 3)} < Blind G=${fmt(ai.blind_G, 3)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Expected Free Energy G(pi) & Epistemic Information Gain", "phainein::information_geometry",
        renderLineSVG(ai.precision_grid, [
          { ys: ai.efe_G_curve, color: "--accent-warm" },
          { ys: ai.info_gain_curve, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Sensor Precision p" }),
        `<span>Orange: Expected Free Energy G drops · Green: Epistemic mutual information I(S;O) rises with precision</span>`),
      cardHTML("Amari Dually Flat & VFE Market Diagnostics", "economics::active_inference_markets",
        renderBarSVG(["FR Dist", "VFE Pri", "VFE Post", "Info Gain", "Smart G", "Blind G"], [
          am.fisher_rao_regime_dist, ai.vfe_approx, ai.vfe_exact_posterior, ai.epistemic_info_gain, ai.epistemic_G, ai.blind_G
        ], null, "--accent", { colors: ["--accent","--accent-warm","--accent-forest","--accent-teal","--accent-plum","--accent-ochre"] }),
        `<span class="badge ok">Epistemic Policy Preferred: ${ai.epistemic_preferred}</span>`),
    ].join("");
  } else if (room === "tensorlqr") {
    const tc = data.tensor_contagion, lq = data.dare_lqr;
    renderKPIs([
      { label: "MPS Area Law (Prod/GHZ)", value: `${fmt(tc.product_mps_entropy, 2)} / ${fmt(tc.ghz_mps_entropy, 4)}`, sub: `Exact 0 / ln(2) · Area law=${tc.area_law_verified}` },
      { label: "Ising Credit Corr Length", value: fmt(tc.correlation_length_xi, 3), sub: `Magnetization m = ${fmt(tc.default_magnetization, 4)}` },
      { label: "Golden-Ratio DARE P*", value: fmt(lq.scalar_golden_P, 5), sub: `K* = 1/phi = ${fmt(lq.scalar_golden_K, 5)}` },
      { label: "LQR Bellman Gap", value: fmtSci(lq.bellman_gap), sub: `Contract=${fmt(lq.closed_loop_contract, 3)} · V=${fmt(lq.bellman_exact_value, 2)}` },
    ]);
    grid.innerHTML = [
      cardHTML("DARE Optimal Macro-Prudential Stabilization Trajectory", "klimax::stochastic_control",
        renderLineSVG(lq.steps, [{ ys: lq.state_norm_curve, color: "--accent-forest" }],
          { ymin: 0, xLabel: "Discrete Period t" }),
        `<span>Stabilizes open-loop unstable plant to ||x_T|| = ${fmtSci(lq.final_state_norm)} with Bellman gap ${fmtSci(lq.bellman_gap)}.</span>`),
      cardHTML("1D Tensor-Network Transfer Matrix & MPS Spectrum", "ploke::tensor_networks",
        renderBarSVG(["GHZ S", "Corr xi", "Mag |m|", "Golden P", "Contract"], [
          tc.ghz_mps_entropy, tc.correlation_length_xi, Math.abs(tc.default_magnetization), lq.scalar_golden_P, lq.closed_loop_contract
        ], null, "--accent-plum", { colors: ["--accent-plum","--accent-warm","--accent-teal","--accent","--accent-forest"] }),
        `<span class="badge ok">Area Law S <= ln(chi): ${tc.area_law_verified}</span><span class="badge ok">Stabilized: ${lq.stabilized}</span>`),
    ].join("");
  } else if (room === "operadic") {
    const vc = data.operadic_vcg, sc = data.social_choice_hodge;
    renderKPIs([
      { label: "Neighborhoods Funded", value: `${vc.neighborhoods_funded} / 3`, sub: `Net surplus ${fmt(vc.total_net_surplus, 1)} · Clarke rev ${fmt(vc.total_clarke_revenue, 1)}` },
      { label: "Citywide Operadic DSIC", value: vc.citywide_dsic_preserved ? "VERIFIED" : "FAIL", sub: `Max misreport gain = ${fmtSci(vc.max_misreport_gain)}` },
      { label: "Condorcet Paradox Curl", value: `${(sc.paradox_curl_fraction * 100).toFixed(1)}%`, sub: `Winner exists: ${sc.paradox_has_winner}` },
      { label: "Black Single-Peaked", value: `Winner #${sc.single_peaked_median_winner}`, sub: `Acyclic=${sc.single_peaked_acyclic} · Curl=${(sc.single_peaked_curl_fraction * 100).toFixed(1)}%` },
    ]);
    grid.innerHTML = [
      cardHTML("Operadic VCG Participatory Budgeting & Clarke Surplus", "hermeneia::operadic_social_choice",
        renderBarSVG(["Funded", "Net Surplus", "Clarke Rev", "Max Misrep"], [
          vc.neighborhoods_funded, vc.total_net_surplus, vc.total_clarke_revenue, Math.max(0, vc.max_misreport_gain)
        ], null, "--accent-forest", { colors: ["--accent","--accent-forest","--accent-teal","--accent-warm"] }),
        `<span class="badge ok">Operadic DSIC Preserved: ${vc.citywide_dsic_preserved}</span><span class="badge ok">Balanced Zero Curl: ${fmtSci(sc.balanced_curl_energy)}</span>`),
      cardHTML("Social-Choice K_3 Hodge Curl: Paradox vs Single-Peaked Escape", "urban::operadic_governance",
        renderBarSVG(["Condorcet Curl", "Single-Peak Curl", "Balanced Curl"], [
          sc.paradox_curl_fraction, sc.single_peaked_curl_fraction, sc.balanced_curl_energy
        ], 1.05, "--accent-warm", { colors: ["--accent-warm","--accent-teal","--accent-forest"] }),
        `<span>Condorcet cycle carries 100% Hodge curl; Black single-peakedness restores exact median-voter acyclicity.</span>`),
    ].join("");
  } else if (room === "citylqr") {
    const us = data.urban_sensing, ul = data.urban_lqr;
    renderKPIs([
      { label: "Neighborhood Fisher-Rao", value: fmt(us.belief_fisher_rao_shift, 4), sub: `VFE drop ${fmt(us.vfe_reduction, 4)} · id err ${fmtSci(us.vfe_identity_residual)}` },
      { label: "Smart Civic Sensor Gain", value: `${fmt(us.smart_sensor_info_gain, 3)} nats`, sub: `Smart G=${fmt(us.smart_sensor_G, 3)} < Blind=${fmt(us.blind_policy_G, 3)}` },
      { label: "Urban LQR Contraction", value: fmt(ul.closed_loop_contract, 4), sub: `Bellman V=${fmt(ul.bellman_value, 2)} · gap ${fmtSci(ul.bellman_gap)}` },
      { label: "Adaptive City Status", value: ul.adaptive_city_stabilized ? "STABILIZED" : "CHECK", sub: `Final anomaly ||x_T|| = ${fmtSci(ul.final_congestion_norm)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Multi-District Urban Congestion & Heat LQR Stabilization", "urban::active_inference_city",
        renderLineSVG(ul.steps, [
          { ys: ul.state_norm_curve, color: "--accent-warm" },
          { ys: ul.control_norm_curve, color: "--accent" },
        ], { ymin: 0, xLabel: "Control Step t" }),
        `<span>Orange: Congestion-heat anomaly norm ||x_t|| decays exponentially · Blue: Optimal policy effort ||u_t||</span>`),
      cardHTML("Active-Inference Civic Sensing & Bellman Optimality", "Amari + DARE Bridge",
        renderBarSVG(["FR Shift", "VFE Drop", "Info Gain", "Smart G", "Blind G"], [
          us.belief_fisher_rao_shift, us.vfe_reduction, us.smart_sensor_info_gain, us.smart_sensor_G, us.blind_policy_G
        ], null, "--accent-teal", { colors: ["--accent","--accent-forest","--accent-teal","--accent-plum","--accent-warm"] }),
        `<span class="badge ok">Adaptive City Stabilized: ${ul.adaptive_city_stabilized}</span>`),
    ].join("");
  } else if (room === "goodwin") {
    const gw = data.symplectic_goodwin, mc = data.macro_cusp_rg;
    renderKPIs([
      { label: "Yoshida-4 Max H Error", value: fmtSci(gw.yoshida4_max_H_err), sub: `Euler blowup: ${fmtSci(gw.euler_max_H_err)} · det err ${fmtSci(gw.yoshida_det_err)}` },
      { label: "Kepler Noether L Err", value: fmtSci(gw.kepler_noether_L_err), sub: `Symplectic form err ${fmtSci(gw.yoshida_symplectic_err)}` },
      { label: "Credit Hysteresis Width", value: fmt(mc.exact_rescue_hysteresis_width, 4), sub: `Numeric ${fmt(mc.numeric_hysteresis_width, 4)} · b_fold=${fmt(mc.exact_crisis_threshold_b, 3)}` },
      { label: "Wilson-Fisher (u*, nu)", value: `${fmt(mc.wf_u_star, 3)} / ${fmt(mc.wf_nu, 3)}`, sub: `4/4 Scaling laws exact: ${mc.all_scaling_laws_exact}` },
    ]);
    grid.innerHTML = [
      cardHTML("Symplectic Goodwin Wage-Share & Employment Orbit (Yoshida-4)", "ploke::symplectic_integrators",
        renderLineSVG(gw.time_grid, [
          { ys: gw.yoshida_u_curve, color: "--accent" },
          { ys: gw.yoshida_v_curve, color: "--accent-forest" },
        ], { xLabel: "Macroeconomic Cycle Time t" }),
        `<span>Blue: Wage share u(t) · Green: Employment rate v(t) · Zero secular drift under Yoshida-4</span>`),
      cardHTML("Credit-Leverage Cusp Catastrophe Forward vs Backward Hysteresis", "klimax::nonlinear_rg_criticality",
        renderLineSVG(mc.b_sweep, [
          { ys: mc.x_forward, color: "--accent-warm" },
          { ys: mc.x_backward, color: "--accent-plum" },
        ], { xLabel: "External Liquidity Stress b" }),
        `<span class="badge ok">Symplectic Dominates Euler: ${gw.symplectic_dominates_euler}</span><span class="badge ok">RG Scaling Exact: ${mc.all_scaling_laws_exact}</span>`),
    ].join("");
  } else if (room === "toposecon") {
    const rt = data.regulatory_topos, ib = data.institutional_bisim;
    renderKPIs([
      { label: "Heyting Residuation Err", value: fmt(rt.residuation_violations, 0), sub: `${rt.num_open_jurisdictions} open jurisdictions · ${rt.lem_failures} LEM failures` },
      { label: "Boolean Sheafification", value: rt.double_negation_restores_boolean ? `RESTORED (${rt.boolean_sheaf_size})` : "FAIL", sub: `Treaty harmonized=${rt.treaty_restores_boolean} (mask ${rt.treaty_harmonized_mask})` },
      { label: "Coalgebra Compression", value: `${fmt(ib.compression_ratio, 1)}x (${ib.raw_states}->${ib.harmonized_classes})`, sub: `Lump residual ${fmtSci(ib.harmonized_lump_residual)} · Kernel=${ib.harmonized_kernel_exact}` },
      { label: "Kantorovich Drift Dist", value: fmt(ib.drift_behavioral_distance, 4), sub: `Drifted classes: ${ib.drifted_classes} · Kernel=${ib.drift_kernel_exact}` },
    ]);
    grid.innerHTML = [
      cardHTML("Kantorovich Behavioral Pseudometric vs Enforcement Drift", "phainein::coalgebra_bisimulation",
        renderLineSVG(ib.drift_grid, [{ ys: ib.d_beh_curve, color: "--accent-warm" }],
          { ymin: 0, xLabel: "Asymmetric Enforcement Drift delta" }),
        `<span>Exact fixed-point Kantorovich distance grows linearly from 0 (exact bisimulation) as compliance offices diverge.</span>`),
      cardHTML("Regulatory Topos & Lawvere-Tierney Modality Diagnostics", "hermeneia::sheaf_logic_topos",
        renderBarSVG(["Opens", "LEM Fail", "DNE Fail", "Bool Sheaf", "Quotient"], [
          rt.num_open_jurisdictions, rt.lem_failures, rt.dne_failures, rt.boolean_sheaf_size, ib.harmonized_classes
        ], null, "--accent-plum", { colors: ["--accent","--accent-warm","--accent-ochre","--accent-forest","--accent-teal"] }),
        `<span class="badge warn">Classical LEM Fails: ${rt.excluded_middle_fails}</span><span class="badge ok">LT Modality Valid: ${rt.double_negation_modality_valid}</span>`),
    ].join("");
  } else if (room === "urbanscale") {
    const bw = data.urban_allometry, tr = data.transit_hysteresis;
    renderKPIs([
      { label: "Super / Sub Exponents", value: `${fmt(bw.beta_superlinear, 4)} / ${fmt(bw.beta_sublinear, 4)}`, sub: `Exact sum = ${fmt(bw.conservation_sum, 4)} (err ${fmtSci(bw.conservation_residual)})` },
      { label: "10x City Innovation/Infra", value: `${fmt(bw.ten_x_innovation_factor, 2)}x / ${fmt(bw.ten_x_infra_factor, 2)}x`, sub: `Per-capita gain +${((bw.per_capita_gain_10x - 1)*100).toFixed(1)}% · Infra saved ${(bw.per_capita_infra_saving_10x*100).toFixed(1)}%` },
      { label: "Transit Hysteresis Width", value: fmt(tr.exact_hysteresis_width, 4), sub: `Fold b=${fmt(tr.fold_tipping_b, 3)} · Err ${fmtSci(tr.width_error)}` },
      { label: "Urban Rent Yoshida Err", value: fmtSci(tr.yoshida_urban_cycle_H_err), sub: `Symplectic=${tr.yoshida_urban_symplectic} · RG exact=${bw.rg_hyperscaling_exact}` },
    ]);
    grid.innerHTML = [
      cardHTML("Bettencourt-West Log-Log Urban Scaling (GDP vs Infrastructure)", "urban::critical_scaling_cities",
        renderLineSVG(bw.log10_pop_grid, [
          { ys: bw.log10_gdp_curve, color: "--accent-forest" },
          { ys: bw.log10_infra_curve, color: "--accent" },
        ], { ymin: 0, xLabel: "log10 Metropolitan Population N" }),
        `<span>Green: Superlinear innovation slope ${fmt(bw.beta_superlinear, 3)} · Blue: Sublinear infrastructure slope ${fmt(bw.beta_sublinear, 3)}</span>`),
      cardHTML("Transit Mode-Share vs Car-Dependency Cusp Hysteresis", "Cusp Catastrophe Lock-In",
        renderLineSVG(tr.b_sweep, [
          { ys: tr.transit_forward, color: "--accent-teal" },
          { ys: tr.car_backward, color: "--accent-warm" },
        ], { xLabel: "Transit Fare / Disutility Bias b" }),
        `<span class="badge ok">Allometric Sum == 2: ${bw.conservation_residual < 1e-12}</span><span class="badge ok">Urban Symplectic: ${tr.yoshida_urban_symplectic}</span>`),
    ].join("");
  } else if (room === "zoning") {
    const zt = data.zoning_topos, sg = data.street_coalgebra;
    renderKPIs([
      { label: "Zoning Heyting Overlays", value: `${zt.num_open_overlays} opens`, sub: `Residuation err=${zt.residuation_violations} · Glivenko err=${zt.glivenko_violations}` },
      { label: "Boundary Breaks Boolean", value: zt.boundary_breaks_boolean_zoning ? "YES (5/7 LEM)" : "NO", sub: `Sheafification Boolean states: ${zt.boolean_zoning_states}` },
      { label: "Street Bisimulation", value: `${fmt(sg.bisimulation_compression, 1)}x (${sg.raw_street_states}->${sg.canonical_archetypes})`, sub: `Perturb d_beh=${fmt(sg.pedestrian_perturbation_dist, 4)} · Kernel=${sg.metric_matches_bisimulation}` },
      { label: "RP10 Hankel Inf->Fin", value: `${fmt(sg.rp10_inf_to_fin_compression, 1)}x (rank ${sg.hankel_effective_rank})`, sub: `Stream len ${sg.diurnal_stream_length} -> minimal rank ${sg.hankel_effective_rank}` },
    ]);
    grid.innerHTML = [
      cardHTML("Coinductive Diurnal Street Hankel Singular Spectrum (ADR 0282 RP10)", "urban::topos_zoning_coalgebra",
        renderBarSVG(sg.sv_index.map((i) => `s${i}`), sg.hankel_singular_values, null, "--accent-teal",
          { colors: ["--accent","--accent-forest","--accent-teal","--accent-plum","--muted","--muted","--muted","--muted"] }),
        `<span>Exact sharp rank-${sg.hankel_effective_rank} cliff certifies lossless RP10 Inf->Fin diurnal street grammar compression.</span>`),
      cardHTML("Urban Zoning Topos & Street Coalgebra Certification", "Heyting + Coalgebra Bridge",
        renderBarSVG(["Overlays", "LEM Fail", "Bool Sheaf", "Archetypes", "Hankel Rk"], [
          zt.num_open_overlays, zt.lem_failures, zt.boolean_zoning_states, sg.canonical_archetypes, sg.hankel_effective_rank
        ], null, "--accent-plum", { colors: ["--accent","--accent-warm","--accent-forest","--accent-teal","--accent-plum"] }),
        `<span class="badge ok">Sheafification Boolean: ${zt.sheafification_restores_boolean}</span><span class="badge ok">Bisim Kernel Exact: ${sg.metric_matches_bisimulation}</span>`),
    ].join("");
  } else if (room === "cyberprice") {
    const cp = data.cybernetic_pricing, tf = data.trade_fitness;
    renderKPIs([
      { label: "Nash / Realized / Mono", value: `${fmt(cp.nash_price, 2)} / ${fmt(cp.realized_price, 2)} / ${fmt(cp.monopoly_price, 2)}`, sub: `Algorithmic collusion Delta = ${fmt(cp.collusion_index_delta, 4)}` },
      { label: "Optic Assoc & Chain Err", value: fmtSci(cp.optic_assoc_err), sub: `Actegory lens laws valid: ${cp.optic_composition_valid}` },
      { label: "Bellman Optic V*(0)/V*(1)", value: `${fmt(cp.bellman_low_stock_V, 2)} / ${fmt(cp.bellman_high_stock_V, 2)}`, sub: `Contraction <= gamma: ${cp.bellman_contraction_ok}` },
      { label: "Trade NODF / Fit Ratio", value: `${fmt(tf.nodf_nestedness, 4)} / ${fmt(tf.hub_vs_periphery_fitness, 2)}x`, sub: `Complexity ratio ${fmt(tf.rare_vs_common_complexity, 2)}x · Strict=${tf.fitness_complexity_ordered}` },
    ]);
    grid.innerHTML = [
      cardHTML("Algorithmic Pricing Optic: Price & Collusion Index vs Weight", "hermeneia::categorical_cybernetics",
        renderLineSVG(cp.collusion_grid, [
          { ys: cp.price_curve, color: "--accent-warm" },
        ], { xLabel: "Collusion Weight lambda in [0, 1]" }),
        `<span>Realized Bertrand price climbs smoothly from exact Nash (${fmt(cp.nash_price, 2)}) to Monopoly (${fmt(cp.monopoly_price, 2)}).</span>`),
      cardHTML("Nonlinear Trade Fitness (F_c) & Capability Complexity (Q_p)", "phainein::fitness_complexity",
        renderBarSVG(["F_Hub", "F_T2", "F_T3", "F_Per", "Q_Rare"], [
          tf.country_fitness[0], tf.country_fitness[1], tf.country_fitness[2], tf.country_fitness[3], tf.sector_complexity[4]
        ], null, "--accent-teal", { colors: ["--accent-forest","--accent","--accent-teal","--accent-ochre","--accent-plum"] }),
        `<span class="badge ok">Optic Valid: ${cp.optic_composition_valid}</span><span class="badge ok">Hierarchy Strict: ${tf.fitness_complexity_ordered}</span>`),
    ].join("");
  } else if (room === "housekeep") {
    const pt = data.payment_thermo, id = data.interbank_dirac;
    renderKPIs([
      { label: "Excess / Housekeeping", value: `${fmt(pt.transient_sigma_excess, 3)} / ${fmt(pt.transient_sigma_housekeeping, 3)}`, sub: `Total=${fmt(pt.transient_sigma_total, 3)} · Pyth err ${fmtSci(pt.pythagorean_residual)}` },
      { label: "Wasserstein Speed Limit", value: `${(pt.speed_limit_efficiency * 100).toFixed(1)}% eff`, sub: `Bound ${fmt(pt.speed_limit_bound, 4)} <= Ex · Valid=${pt.speed_limit_satisfied}` },
      { label: "Dirac H_m^2 & Mass Gap", value: `2m = ${fmt(id.dirac_spectral_gap, 3)}`, sub: `SUSY squaring residual ${fmtSci(id.dirac_sq_residual)}` },
      { label: "Interbank Dirac Sync R", value: fmt(id.dirac_sync_order_R, 4), sub: `Edge mismatch ${fmtSci(id.dirac_edge_mismatch)} · Sync=${id.interbank_synchronized}` },
    ]);
    grid.innerHTML = [
      cardHTML("Onsager-Hodge Excess vs Housekeeping Entropy Across Skew", "klimax::geometric_excess_housekeeping",
        renderLineSVG(pt.skew_grid, [
          { ys: pt.sigma_ex_curve, color: "--accent" },
          { ys: pt.sigma_hk_curve, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Liquidity Imbalance Share" }),
        `<span>Orange: Cyclic housekeeping circulation · Blue: Excess rebalancing vanishes at NESS (1/3).</span>`),
      cardHTML("Payment Thermodynamics & Dirac Diagnostics", "economics::housekeeping_markets",
        renderBarSVG(["NESS hk", "Trans tot", "Trans ex", "TSL bnd", "Dirac gap"], [
          pt.ness_sigma_housekeeping, pt.transient_sigma_total, pt.transient_sigma_excess, pt.speed_limit_bound, id.dirac_spectral_gap
        ], null, "--accent-plum", { colors: ["--accent-warm","--accent-plum","--accent","--accent-teal","--accent-forest"] }),
        `<span class="badge ok">TSL Holds: ${pt.speed_limit_satisfied}</span><span class="badge ok">Interbank Sync: ${id.interbank_synchronized}</span>`),
    ].join("");
  } else if (room === "diraccity") {
    const ud = data.urban_dirac, ct = data.commuter_thermo;
    renderKPIs([
      { label: "Metro Dirac Gap & Modes", value: `${fmt(ud.dirac_mass_gap, 2)} / ${fmt(ud.dirac_harmonic_modes, 0)}`, sub: `SUSY sq err ${fmtSci(ud.dirac_sq_residual)} · disp ${fmtSci(ud.dirac_dispersion_residual)}` },
      { label: "Plaza-Corridor Sync R", value: `${fmt(ud.initial_plaza_order_R, 2)} -> ${fmt(ud.final_plaza_order_R, 4)}`, sub: `Corridor mismatch ${fmtSci(ud.final_corridor_mismatch)}` },
      { label: "Commuter Ex / Hk Diss.", value: `${fmt(ct.sigma_excess, 3)} / ${fmt(ct.sigma_housekeeping, 3)}`, sub: `Pyth residual ${fmtSci(ct.pythagorean_residual)}` },
      { label: "Mobility Speed Limit", value: `${(ct.speed_limit_efficiency * 100).toFixed(1)}% eff`, sub: `Bound ${fmt(ct.speed_limit_bound, 4)} · Holds=${ct.speed_limit_holds}` },
    ]);
    grid.innerHTML = [
      cardHTML("Higher-Order Topological Dirac-Kuramoto Metro Rhythm Sync", "ploke::topological_dirac_sync",
        renderLineSVG(ud.time_grid, [
          { ys: ud.plaza_R_curve, color: "--accent-forest" },
          { ys: ud.corridor_mismatch_curve, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Synchronization Time t" }),
        `<span>Green: Plaza order parameter R(t) -> 1 · Orange: Arterial edge mismatch collapses -> 0.</span>`),
      cardHTML("Metropolitan Dirac Gap & Commuter Dissipation Split", "urban::dirac_urban_sync",
        renderBarSVG(["Gap 2m", "Zero Modes", "Sync R", "Comm Ex", "Comm Hk"], [
          ud.dirac_mass_gap, ud.dirac_harmonic_modes, ud.final_plaza_order_R, ct.sigma_excess, ct.sigma_housekeeping
        ], null, "--accent-teal", { colors: ["--accent","--accent-plum","--accent-forest","--accent-teal","--accent-warm"] }),
        `<span class="badge ok">Metro Sync: ${ud.metropolitan_sync_achieved}</span><span class="badge ok">Speed Limit Holds: ${ct.speed_limit_holds}</span>`),
    ].join("");
  } else if (room === "cityfit") {
    const uf = data.urban_fitness, to = data.tolling_optics;
    renderKPIs([
      { label: "City NODF / Tri NODF", value: `${fmt(uf.urban_nodf_nestedness, 4)} / ${fmt(uf.strict_triangular_nodf, 2)}`, sub: `Megacity/Town fitness ${fmt(uf.megacity_to_town_fitness_ratio, 2)}x` },
      { label: "Deep-Tech / Retail Q", value: `${fmt(uf.deep_tech_to_retail_complexity_ratio, 2)}x`, sub: `Strict urban capability hierarchy: ${uf.urban_hierarchy_strict}` },
      { label: "Bellman Toll V*(C)/V*(F)", value: `${fmt(to.bellman_congested_V, 2)} / ${fmt(to.bellman_freeflow_V, 2)}`, sub: `Optic contraction ${fmt(to.contraction_ratio, 3)} <= gamma` },
      { label: "Actegory Optic Laws", value: to.optic_associativity_ok ? "EXACT" : "FAIL", sub: `Bellman contraction valid: ${to.contraction_valid}` },
    ]);
    grid.innerHTML = [
      cardHTML("Bellman Optic Value Iteration Convergence (Dynamic Tolling)", "urban::urban_fitness_optics",
        renderLineSVG(to.bellman_steps, [{ ys: to.bellman_residual_curve, color: "--accent" }],
          { ymin: 0, xLabel: "Bellman Optic Iteration k" }),
        `<span>Exact geometric contraction ||V_{k+1} - V_k|| <= gamma * ||V_k - V_{k-1}|| under iterated optic pullback.</span>`),
      cardHTML("4-Tier Metropolitan Fitness (F_c) & Deep-Tech Complexity (Q_p)", "Urban Complexity Synthesis",
        renderBarSVG(["Mega F", "Reg F", "Mid F", "Town F", "Tech Q"], [
          uf.city_fitness[0], uf.city_fitness[1], uf.city_fitness[2], uf.city_fitness[3], uf.industry_complexity[4]
        ], null, "--accent-forest", { colors: ["--accent-forest","--accent","--accent-teal","--accent-ochre","--accent-plum"] }),
        `<span class="badge ok">Hierarchy Strict: ${uf.urban_hierarchy_strict}</span><span class="badge ok">Contraction Valid: ${to.contraction_valid}</span>`),
    ].join("");
  } else if (room === "aumann") {
    const au = data.aumann_sheaf, kp = data.koopman_macro;
    renderKPIs([
      { label: "Aumann No-Trade Gap", value: fmtSci(au.common_prior_disagreement), sub: `Common CK q=${fmt(au.common_prior_q, 2)} · Hetero gap=${fmt(au.hetero_speculative_gap, 2)}` },
      { label: "Flat vs Twisted H^0", value: `${fmt(au.flat_dim_H0, 0)} vs ${fmt(au.twisted_dim_H0, 0)}`, sub: `Euler-Poincare res=${fmt(au.euler_poincare_residual, 0)} · Frustr=${fmt(au.twisted_frustration_energy, 2)}` },
      { label: "Koopman EDMD Matrix Err", value: fmtSci(kp.recovery_err), sub: `20-step prediction err ${fmtSci(kp.pred_err)}` },
      { label: "Finite Koopman Closure", value: kp.exact_closure ? "EXACT" : "CHECK", sub: `No-trade agreement verified: ${au.no_trade_agreement_holds}` },
    ]);
    grid.innerHTML = [
      cardHTML("Exact Nonlinear Macro Trajectory vs Linear Lifted Koopman EDMD", "klimax::koopman_edmd",
        renderLineSVG(kp.steps, [
          { ys: kp.true_macro_x2, color: "--accent-warm" },
          { ys: kp.koopman_macro_x2, color: "--accent" },
        ], { xLabel: "Discrete Step t" }),
        `<span>Lifted 3D linear Koopman operator matches nonlinear trajectory identically (max error ${fmtSci(kp.pred_err)}).</span>`),
      cardHTML("Aumann Belief Gap & Cellular Sheaf Cohomology Obstruction", "hermeneia::sheaf_cohomology_games",
        renderBarSVG(["CK Gap", "Het Gap", "Flat H0", "Twist H0", "Frustr."], [
          au.common_prior_disagreement, au.hetero_speculative_gap, au.flat_dim_H0, au.twisted_dim_H0, au.twisted_frustration_energy
        ], null, "--accent-plum", { colors: ["--accent-forest","--accent-warm","--accent","--accent-ochre","--accent-plum"] }),
        `<span class="badge ok">Aumann Agreement: ${au.no_trade_agreement_holds}</span><span class="badge ok">Koopman Exact: ${kp.exact_closure}</span>`),
    ].join("");
  } else if (room === "ramanujan") {
    const iz = data.ihara_ramanujan, md = data.algorithmic_mdl;
    renderKPIs([
      { label: "K_4 Ramanujan Margin", value: `+${fmt(iz.ramanujan_margin, 3)}`, sub: `Bound 2sqrt(2)=${fmt(iz.ramanujan_bound, 3)} · Gap=${fmt(iz.spectral_gap, 1)}` },
      { label: "Bass == Hashimoto Err", value: fmtSci(iz.bass_hashimoto_residual), sub: `1/zeta(u) = ${fmt(iz.bass_inv_zeta, 4)}` },
      { label: "LZ76 Calm vs Turbulent", value: `${fmt(md.lz_calm_phrases, 0)} vs ${fmt(md.lz_turbulent_phrases, 0)}`, sub: `Norm ${fmt(md.lz_calm_norm, 3)} vs ${fmt(md.lz_turbulent_norm, 3)}` },
      { label: "Rissanen MDL Degree d*", value: `d* = ${fmt(md.mdl_selected_degree, 0)}`, sub: `KT regret ${fmt(md.kt_universal_regret, 2)} <= ${fmt(md.kt_minimax_bound, 1)} b` },
    ]);
    grid.innerHTML = [
      cardHTML("Ihara Inverse Zeta Function 1/zeta_{K4}(u) via Bass Determinant", "ploke::quantum_walks_spectral_zeta",
        renderLineSVG(iz.u_grid, [{ ys: iz.bass_inv_curve, color: "--accent" }],
          { xLabel: "Spectral Variable u" }),
        `<span>Matches explicit 12x12 Hashimoto non-backtracking matrix determinant to ${fmtSci(iz.bass_hashimoto_residual)}.</span>`),
      cardHTML("Rissanen Two-Part MDL Score Across Candidate Degrees d = 0..4", "phainein::algorithmic_kolmogorov_mdl",
        renderBarSVG(["d=0", "d=1", "d=2*", "d=3", "d=4"],
          md.mdl_by_degree.map((v) => v - Math.min(...md.mdl_by_degree) + 1.0), null, "--accent-teal",
          { colors: ["--accent-warm","--accent-ochre","--accent-forest","--accent","--accent-plum"] }),
        `<span class="badge ok">K4 Ramanujan: ${iz.k4_is_ramanujan}</span><span class="badge ok">MDL d*=2 Exact: ${md.mdl_recovers_quadratic}</span>`),
    ].join("");
  } else if (room === "koopcity") {
    const mb = data.metastable_basins, qw = data.quantum_walk;
    renderKPIs([
      { label: "Metastable lambda_2", value: fmt(mb.metastable_lambda_2, 4), sub: `Coherence rho=${fmt(mb.basin_coherence_rho, 3)} · tau=${fmt(mb.implied_timescale_tau, 2)}` },
      { label: "PF Eig & Koopman Err", value: fmtSci(Math.max(mb.pf_eigen_residual, mb.koopman_recovery_err)), sub: `Exact Koopman urban closure: ${mb.koopman_exact}` },
      { label: "CTQW Unitarity Err", value: fmtSci(qw.unitarity_err), sub: `Max target hit prob = ${fmt(qw.max_target_prob, 4)}` },
      { label: "Quantum Revival Fidelity", value: fmt(qw.revival_fidelity, 4), sub: `Exact 1.000 revival at t = pi/2 on K_4` },
    ]);
    grid.innerHTML = [
      cardHTML("Continuous-Time Quantum Walk vs Classical Diffusion on Urban K_4", "urban::koopman_urban_dynamics",
        renderLineSVG(qw.time_grid, [
          { ys: qw.quantum_origin_curve, color: "--accent-plum" },
          { ys: qw.quantum_target_curve, color: "--accent" },
          { ys: qw.classical_target_curve, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Walk Time t in [0, pi]" }),
        `<span>Purple: Quantum origin revives to 1.0 · Blue: Quantum target oscillates · Green: Classical diffusion decays.</span>`),
      cardHTML("Perron-Frobenius Metastable Urban Basins & Quantum Coherence", "Koopman + CTQW Bridge",
        renderBarSVG(["lambda_2", "Coherence", "Revival", "Q Target", "tau/10"], [
          mb.metastable_lambda_2, mb.basin_coherence_rho, qw.revival_fidelity, qw.max_target_prob, mb.implied_timescale_tau / 10.0
        ], null, "--accent-teal", { colors: ["--accent","--accent-forest","--accent-plum","--accent-teal","--accent-warm"] }),
        `<span class="badge ok">Koopman Exact: ${mb.koopman_exact}</span><span class="badge ok">Unitarity < 1e-13: ${qw.unitarity_err < 1e-12}</span>`),
    ].join("");
  } else if (room === "civicmdl") {
    const cd = data.civic_deliberation, um = data.urban_morphology_mdl;
    renderKPIs([
      { label: "Civic Aumann Agreement", value: cd.deliberation_agreement_holds ? "EXACT (0)" : "FAIL", sub: `Polarized prior gap = ${fmt(cd.polarized_prior_gap, 3)}` },
      { label: "Coalition H^0 (Align/Pol)", value: `${fmt(cd.aligned_coalition_H0, 0)} vs ${fmt(cd.polarized_cycle_H0, 0)}`, sub: `Polarized sheaf frustration = ${fmt(cd.polarized_frustration_energy, 3)}` },
      { label: "Urban LZ76 Morphology", value: `${fmt(um.grid_lz_phrases, 0)} < ${fmt(um.rhythmic_lz_phrases, 0)} < ${fmt(um.organic_lz_phrases, 0)}`, sub: `Grid < Rhythmic < Organic: ${um.morphology_complexity_ordered}` },
      { label: "Morphology MDL & KT", value: `d* = ${fmt(um.mdl_selected_order, 0)}`, sub: `KT regret ${fmt(um.kt_universal_regret, 2)} bits · Minimax=${um.kt_minimax_holds}` },
    ]);
    grid.innerHTML = [
      cardHTML("Algorithmic LZ76 Generativity Spectrum of Urban Morphologies", "urban::epistemic_civic_mdl",
        renderBarSVG(["Uniform Grid", "Rhythmic Arterial", "Organic Core"], [
          um.grid_lz_norm, um.rhythmic_lz_norm, um.organic_lz_norm
        ], null, "--accent-forest", { colors: ["--accent","--accent-teal","--accent-warm"] }),
        `<span>Normalized LZ76 production complexity cleanly separates grid, periodic, and generative urban fabrics.</span>`),
      cardHTML("Civic Sheaf Consensus & Rissanen Occam Factor", "Epistemic + MDL Bridge",
        renderBarSVG(["Align H0", "Polar H0", "Frustr.", "Polar Gap", "KT Reg/4"], [
          cd.aligned_coalition_H0, cd.polarized_cycle_H0, cd.polarized_frustration_energy, cd.polarized_prior_gap, um.kt_universal_regret / 4.0
        ], null, "--accent-plum", { colors: ["--accent-forest","--accent-ochre","--accent-warm","--accent-plum","--accent"] }),
        `<span class="badge ok">Morphology Ordered: ${um.morphology_complexity_ordered}</span><span class="badge ok">MDL Exact: ${um.mdl_recovers_order}</span>`),
    ].join("");
  } else if (room === "sigrmt") {
    const ll = data.lead_lag, rmt = data.systemic_rmt;
    renderKPIs([
      { label: "Levy Lead-Lag Area", value: fmt(ll.levy_signed_area, 3), sub: `Reversed=${fmt(ll.reversed_levy_area, 3)} · Chen err ${fmtSci(ll.chen_identity_err)}` },
      { label: "Rough-Path Laws", value: ll.all_rough_path_laws_exact ? "EXACT" : "CHECK", sub: `Shuffle ${fmtSci(ll.shuffle_identity_err)} · Reparam ${fmtSci(ll.reparam_invariance_err)}` },
      { label: "MP Bulk [lam-, lam+]", value: `[${fmt(rmt.mp_lambda_minus, 2)}, ${fmt(rmt.mp_lambda_plus, 2)}]`, sub: `BBP threshold sqrt(q)=${fmt(rmt.bbp_threshold_theta, 3)}` },
      { label: "BBP Outlier / Overlap", value: `${fmt(rmt.bbp_outlier_lambda, 3)} (${fmt(rmt.bbp_overlap_sq, 2)})`, sub: `Spike detached: ${rmt.spike_detached} · R-add ${fmtSci(rmt.r_transform_additivity_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("BBP Spiked Correlation Phase Transition vs Marchenko-Pastur Bulk", "phainein::free_probability_rmt",
        renderLineSVG(rmt.theta_sweep, [{ ys: rmt.bbp_curve, color: "--accent-warm" }],
          { vline: rmt.bbp_threshold_theta, xLabel: "Factor Spike Strength theta (dashed: sqrt(q))" }),
        `<span>Top eigenvalue sticks to lambda_+ below sqrt(q), then detaches sharply as (1+theta)(1+q/theta).</span>`),
      cardHTML("Rough-Path Signed Levy Lead-Lag Area Across Phase Lag [-pi, pi]", "ploke::rough_path_signatures",
        renderLineSVG(ll.lag_sweep, [{ ys: ll.area_sweep, color: "--accent" }],
          { vline: ll.phase_lag_rad, xLabel: "Phase Lag phi (rad)" }),
        `<span class="badge ok">Chen+Shuffle+Reparam: ${ll.all_rough_path_laws_exact}</span><span class="badge ok">BBP Detached: ${rmt.spike_detached}</span>`),
    ].join("");
  } else if (room === "lorauct") {
    const au = data.auction, ls = data.liquidity_shock;
    renderKPIs([
      { label: "GS Matroid Lorentzian", value: au.gs_all_slices_lorentzian ? "CERTIFIED" : "FAIL", sub: `M^natural=${au.gs_m_natural_concave} · Greedy gap=${fmtSci(au.gs_greedy_gap)}` },
      { label: "Comp. Pos Hessian Eigs", value: `${fmt(au.comp_positive_eigs, 0)} (lam2=${fmt(au.comp_lambda_2, 2)})`, sub: `Greedy optimality gap = ${fmt(au.comp_greedy_gap, 2)}` },
      { label: "Rankine-Hugoniot Speed", value: fmt(ls.shock_speed, 3), sub: `Cole-Hopf tanh err ${fmtSci(ls.cole_hopf_match_err)}` },
      { label: "Burgers / KPZ PDE Err", value: fmtSci(ls.burgers_pde_residual + ls.kpz_pde_residual), sub: `Momentum err ${fmtSci(ls.momentum_err)} · Galilean ${fmtSci(ls.kpz_galilean_residual)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Second Hessian Eigenvalue lambda_2 & Greedy Gap vs Complementarity", "hermeneia::lorentzian_matroids",
        renderLineSVG(au.synergy_sweep, [
          { ys: au.lambda2_sweep, color: "--accent-warm" },
          { ys: au.greedy_gap_sweep, color: "--accent-plum" },
        ], { xLabel: "Complementary Pair Synergy S" }),
        `<span>Orange: lambda_2 crosses 0 breaking Lorentzian signature (+,-,-,-) · Purple: Greedy welfare gap opens.</span>`),
      cardHTML("Exact Cole-Hopf Order-Book Liquidity Shock Profile u(x, t)", "klimax::cole_hopf_kpz",
        renderLineSVG(ls.x_grid, [{ ys: ls.shock_profile, color: "--accent" }],
          { xLabel: "Order-Book Price Coordinate x" }),
        `<span class="badge ok">GS Lorentzian: ${au.gs_all_slices_lorentzian}</span><span class="badge ok">PDE Exact: ${(ls.burgers_pde_residual + ls.kpz_pde_residual) < 1e-10}</span>`),
    ].join("");
  } else if (room === "kpzcity") {
    const fr = data.front, sr = data.sensor_rmt;
    renderKPIs([
      { label: "1D KPZ (alpha, z, beta)", value: `(${fmt(fr.kpz_alpha, 2)}, ${fmt(fr.kpz_z, 2)}, ${fmt(fr.kpz_beta, 3)})`, sub: `Galilean |alpha+z-2|=${fmtSci(fr.galilean_residual)} · EW beta=0.25` },
      { label: "Cole-Hopf PDE & Mom.", value: fmtSci(fr.burgers_pde_max_res), sub: `Momentum conservation err ${fmtSci(fr.momentum_conservation_err)}` },
      { label: "Shock Grad / Hopf-Lax", value: `${fmt(fr.max_congestion_gradient, 2)} / ${fmt(fr.hopf_lax_inviscid_gap, 3)}`, sub: `nu=${fmt(fr.viscosity, 2)} · Shock speed c=${fmt(fr.shock_speed, 2)}` },
      { label: "Urban IoT BBP Detect", value: sr.event_detectable ? `YES (${fmt(sr.bbp_top_eigenvalue, 2)})` : "BULK", sub: `MP edge=${fmt(sr.mp_lambda_plus, 2)} · Overlap=${fmt(sr.signal_overlap_sq, 2)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Spectral Cole-Hopf Urban Congestion Wave u(x, t) vs Initial u_0(x)", "urban::kpz_urban_fronts",
        renderLineSVG(fr.x_grid, [
          { ys: fr.u_initial, color: "--accent-teal" },
          { ys: fr.u_evolved, color: "--accent-warm" },
        ], { xLabel: "Corridor Coordinate x in [0, 2pi]" }),
        `<span>Teal: Smooth initial demand wave · Orange: Nonlinear steepened Cole-Hopf traffic shock.</span>`),
      cardHTML("KPZ Height h(x, t) Converging to Tropical Inviscid Hopf-Lax Limit", "Cole-Hopf + Tropical Bridge",
        renderLineSVG(fr.x_grid, [
          { ys: fr.h_evolved, color: "--accent" },
          { ys: fr.h_hopf_lax, color: "--accent-forest" },
        ], { xLabel: "Corridor Coordinate x in [0, 2pi]" }),
        `<span class="badge ok">Galilean Exact: ${fr.galilean_residual < 1e-13}</span><span class="badge ok">IoT BBP Event: ${sr.event_detectable}</span>`),
    ].join("");
  } else if (room === "sigcurb") {
    const ms = data.mobility_signature, cm = data.curb_matroid;
    renderKPIs([
      { label: "Commute Levy Loop Area", value: fmt(ms.levy_loop_area, 3), sub: `Net disp=(${fmt(ms.displacement_x, 2)}, ${fmt(ms.displacement_y, 2)}) · Exact=${ms.all_rough_path_laws_exact}` },
      { label: "Chen / Reparam Err", value: fmtSci(Math.max(ms.chen_split_err, ms.reparam_err)), sub: `Shuffle err ${fmtSci(ms.shuffle_err)}` },
      { label: "Unit-Demand Curb GS", value: cm.unit_demand_lorentzian ? "LORENTZIAN" : "FAIL", sub: `M^natural=${cm.unit_demand_m_natural} · Greedy gap=${fmtSci(cm.unit_demand_greedy_gap)}` },
      { label: "Bundle Comp. Failure", value: `${fmt(cm.bundle_comp_pos_eigs, 0)} pos eigs`, sub: `lambda_2=${fmt(cm.bundle_comp_lambda_2, 2)} · Greedy gap=${fmt(cm.bundle_comp_greedy_gap, 2)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Curb-Space Hessian Eigenvalue lambda_2 Across Complementary Bundling", "urban::signature_mobility_matroids",
        renderLineSVG(cm.curb_synergy_sweep, [{ ys: cm.curb_lambda2_sweep, color: "--accent-warm" }],
          { xLabel: "Curb Bundle Synergy S" }),
        `<span>lambda_2 <= 0 certifies Lorentzian Gross-Substitutes clearing; S > 0 drives lambda_2 > 0 (matroid failure).</span>`),
      cardHTML("Commuter Rough-Path Signature & Curb Matroid Diagnostics", "Signature + Matroid Bridge",
        renderBarSVG(["Levy Area", "GS Gap", "Comp Eigs", "Comp lam2", "Comp Gap"], [
          ms.levy_loop_area, cm.unit_demand_greedy_gap, cm.bundle_comp_pos_eigs, Math.max(0, cm.bundle_comp_lambda_2), cm.bundle_comp_greedy_gap
        ], null, "--accent-teal", { colors: ["--accent","--accent-forest","--accent-warm","--accent-ochre","--accent-plum"] }),
        `<span class="badge ok">Signature Exact: ${ms.all_rough_path_laws_exact}</span><span class="badge ok">Unit-Demand GS: ${cm.unit_demand_lorentzian}</span>`),
    ].join("");
  } else if (room === "nhskin") {
    const sk = data.supply_skin, lb = data.liquidity_bridge;
    renderKPIs([
      { label: "Skin Winding / Weight", value: `W=${fmt(sk.spectral_winding, 0)} (${fmt(sk.boundary_skin_weight * 100, 1)}%)`, sub: `Sim err ${fmtSci(sk.similarity_hermitian_err)} · Eig err ${fmtSci(sk.obc_eigen_max_res)}` },
      { label: "OBC vs PBC Radius", value: `${fmt(sk.obc_spectral_radius, 2)} < ${fmt(sk.pbc_spectral_radius, 2)}`, sub: `Bloch area=${fmt(sk.pbc_ellipse_area, 2)} · PT disc=${fmt(sk.pt_discriminant, 2)}` },
      { label: "Schrodinger Bridge KL", value: fmt(lb.kl_bridge, 4), sub: `Beats product by +${fmt(lb.kl_optimality_gain, 4)} nats` },
      { label: "Bridge Mass & Marginals", value: lb.converged ? "EXACT" : "CHECK", sub: `Mass err ${fmtSci(lb.max_interp_mass_err)} · Marg ${fmtSci(lb.row_marginal_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Hatano-Nelson Non-Hermitian Supply-Chain Boundary Skin Density", "ploke::non_hermitian_skin",
        renderLineSVG(sk.site_index, [{ ys: sk.skin_density, color: "--accent-warm" }],
          { ymin: 0, xLabel: "Supply-Chain Tier Index j = 0..11" }),
        `<span>Asymmetric hopping (t_R != t_L) piles eigenstates exponentially onto one boundary (winding W=${fmt(sk.spectral_winding, 0)}).</span>`),
      cardHTML("Dynamic Graph Schrodinger Bridge Liquidity Reallocation", "klimax::schrodinger_bridges",
        renderLineSVG(lb.step_grid, [
          { ys: lb.hub0_trajectory, color: "--accent" },
          { ys: lb.hub2_trajectory, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Chapman-Kolmogorov Step s = 0..6" }),
        `<span class="badge ok">Skin Active: ${sk.skin_effect_active}</span><span class="badge ok">Bridge KL Optimal: ${lb.kl_optimality_gain > 0}</span>`),
    ].join("");
  } else if (room === "simplicial") {
    const cr = data.crisis, mg = data.market_geometry;
    renderKPIs([
      { label: "Saddle-Node / Bistab.", value: `${fmt(cr.saddle_node_beta1, 3)} / ${fmt(cr.bistability_width, 3)}`, sub: `Explosive regime=${cr.explosive_regime} · Jump=${fmt(cr.explosive_jump_size, 3)}` },
      { label: "Hysteresis (Low / High)", value: `${fmt(cr.forward_final_rho, 3)} vs ${fmt(cr.backward_final_rho, 3)}`, sub: `ODE fixed-point residual ${fmtSci(cr.ode_fixed_point_err)}` },
      { label: "Condorcet Non-Orient.", value: `w_1=${fmt(cr.condorcet_w1, 0)} (cover chi=${fmt(cr.condorcet_double_cover_euler, 0)})`, sub: `Transitive w_1=${fmt(cr.transitive_w1, 0)} (orientable)` },
      { label: "Gromov Tree/Ring & GW", value: `${fmt(mg.tree_delta_hyperbolicity, 1)} / ${fmt(mg.ring_delta_hyperbolicity, 1)}`, sub: `GW_2^2(C4,P4)=${fmt(mg.gw_link_disruption_sq, 3)} · Iso err ${fmtSci(mg.gw_isometry_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Higher-Order 2-Simplex Explosive Crisis Hysteresis Diagram", "hermeneia::nonorientable_simplicial",
        renderLineSVG(cr.beta1_sweep, [
          { ys: cr.rho_forward_sweep, color: "--accent" },
          { ys: cr.rho_backward_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.0, xLabel: "Pairwise Spreading Rate beta_1" }),
        `<span>Blue: Low-seed forward collapse · Orange: High-seed backward hysteresis locking crisis below beta_1=mu.</span>`),
      cardHTML("Non-Orientable Condorcet & Gromov Market Geometry Metrics", "Topology + GW Bridge",
        renderBarSVG(["Bistab.", "Jump", "Cond w1", "Ring del", "GW_2"], [
          cr.bistability_width, cr.explosive_jump_size, cr.condorcet_w1, mg.ring_delta_hyperbolicity, mg.gw_link_disruption_dist
        ], null, "--accent-plum", { colors: ["--accent-warm","--accent-ochre","--accent-plum","--accent","--accent-teal"] }),
        `<span class="badge ok">Explosive Regime: ${cr.explosive_regime}</span><span class="badge ok">GW Iso Exact: ${mg.gw_isometry_err < 1e-12}</span>`),
    ].join("");
  } else if (room === "sbcity") {
    const ub = data.urban_bridge, as_ = data.arterial_skin;
    renderKPIs([
      { label: "Urban Bridge KL / Gain", value: `${fmt(ub.kl_bridge, 3)} (+${fmt(ub.kl_gain, 3)})`, sub: `Natural evolution KL=${fmtSci(ub.natural_evolution_kl)}` },
      { label: "Chapman-Kolmogorov", value: ub.converged ? "CONSERVED" : "CHECK", sub: `Max mass err ${fmtSci(ub.max_interp_mass_err)}` },
      { label: "Arterial Skin Piling", value: `${fmt(as_.boundary_piling_fraction * 100, 1)}%`, sub: `Winding W=${fmt(as_.winding_number, 0)} · Eig err ${fmtSci(as_.obc_eigen_err)}` },
      { label: "Imaginary-Gauge Sym.", value: fmtSci(as_.similarity_err), sub: `Skin localized: ${as_.skin_localized}` },
    ]);
    grid.innerHTML = [
      cardHTML("Dynamic Urban Graph Schrodinger Bridge (Suburb -> CBD Rush)", "urban::schrodinger_urban_flows",
        renderLineSVG(ub.time_steps, [
          { ys: ub.cbd_density_curve, color: "--accent-forest" },
          { ys: ub.suburb_density_curve, color: "--accent" },
        ], { ymin: 0, xLabel: "Transition Step s = 0..6" }),
        `<span>Green: CBD share rises smoothly to target · Blue: Suburb share drains via minimum-KL Markov bridge.</span>`),
      cardHTML("One-Way Urban Arterial Hatano-Nelson Boundary Skin Density", "Non-Hermitian Mobility Bridge",
        renderLineSVG(as_.corridor_pos, [{ ys: as_.mode_density, color: "--accent-warm" }],
          { ymin: 0, xLabel: "Arterial Corridor Segment j = 0..9" }),
        `<span class="badge ok">Zero-KL Natural: ${ub.natural_evolution_kl < 1e-11}</span><span class="badge ok">Arterial Skin: ${as_.skin_localized}</span>`),
    ].join("");
  } else if (room === "gromov") {
    const tg = data.transit_geometry, ad = data.adoption;
    renderKPIs([
      { label: "Tree vs Ring delta", value: `${fmt(tg.hub_tree_delta, 1)} vs ${fmt(tg.grid_ring_delta, 1)}`, sub: `Ring rel. hyperbolicity = ${fmt(tg.grid_relative_delta, 3)}` },
      { label: "GW_2 Link Criticality", value: fmt(tg.gw_cut_link_dist, 3), sub: `Ring-vs-Tree=${fmt(tg.gw_ring_vs_tree_dist, 3)} · Iso err ${fmtSci(tg.gw_isometry_err)}` },
      { label: "Green-Tech Tipping", value: `SN=${fmt(ad.saddle_node_beta1, 3)}`, sub: `Bistab=${fmt(ad.bistability_width, 3)} · Jump=${fmt(ad.jump_adoption_size, 3)}` },
      { label: "Civic Condorcet Surface", value: `w_1=${fmt(ad.civic_condorcet_w1, 0)}`, sub: `Orientable 2-cover chi=${fmt(ad.civic_double_cover_chi, 0)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Neighborhood Simplicial Green-Technology Adoption Hysteresis", "urban::gromov_transit_geometry",
        renderLineSVG(ad.beta1_sweep, [
          { ys: ad.forward_curve, color: "--accent-forest" },
          { ys: ad.backward_curve, color: "--accent-plum" },
        ], { ymin: 0, ymax: 1.0, xLabel: "Peer Contagion Rate beta_1" }),
        `<span>Group peer reinforcement creates explosive adoption lock-in across [beta_1^SN, 1.0].</span>`),
      cardHTML("Gromov Hyperbolicity & Coordinate-Free GW_2 Transit Criticality", "Gromov-Wasserstein + Simplicial",
        renderBarSVG(["Tree del", "Ring del", "GW R-T", "GW Cut", "Jump"], [
          tg.hub_tree_delta, tg.grid_ring_delta, tg.gw_ring_vs_tree_dist, tg.gw_cut_link_dist, ad.jump_adoption_size
        ], null, "--accent-teal", { colors: ["--accent-forest","--accent","--accent-teal","--accent-warm","--accent-plum"] }),
        `<span class="badge ok">Tree delta=0: ${tg.hub_tree_delta < 1e-12}</span><span class="badge ok">Explosive Tipping: ${ad.explosive_tipping}</span>`),
    ].join("");
  } else if (room === "gift") {
    const fd = data.fading, co = data.crowding_out, gs = data.governance_standing;
    renderKPIs([
      { label: "Fading Test (g -> 0)", value: `${fmt(fd.gift_final_reciprocity, 3)} vs ${fmt(fd.trojan_final_reciprocity, 4)}`, sub: `Gift passes=${fd.gift_passes_fading_test} · Trojan fails=${fd.trojan_fails_fading_test}` },
      { label: "Commodification Collapse", value: `${fmt(co.baseline_reciprocity, 3)} -> ${fmt(co.unassisted_post_shock_reciprocity, 4)}`, sub: `Irreversible crowding-out=${co.irreversible_crowding_out}` },
      { label: "Scaffolded Restoration", value: fmt(co.scaffolded_restored_reciprocity, 3), sub: `Gift helix restored=${co.scaffolding_restores_gift}` },
      { label: "Anti-Cloning & Firewall", value: gs.manipulation_firewall_refused ? "REFUSED" : "OPEN", sub: `Clone err ${fmtSci(gs.clone_power_invariant_err)} · Certified=${data.genuine_gift_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Huang's Operational Fading Test (External Flux g -> 0 at t_fade)", "klimax::scaffolding_helix",
        renderLineSVG(fd.time_grid, [
          { ys: fd.gift_curve, color: "--accent-forest" },
          { ys: fd.trojan_curve, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.0, vline: roomState.gift.t_fade, xLabel: "Time t (Dashed = Fading Cutoff t_fade)" }),
        `<span>Green: Genuine generative gift sustains endogenous reciprocity after g->0 · Orange: Trojan-horse aid collapses.</span>`),
      cardHTML("Commodification Crowding-Out Hysteresis & Restoration Audit", "economics::gift_generative_diplomacy",
        renderBarSVG(["Baseline", "Shocked", "Unassist", "Restored", "Gift End"], [
          co.baseline_reciprocity, co.shocked_reciprocity, co.unassisted_post_shock_reciprocity, co.scaffolded_restored_reciprocity, fd.gift_final_reciprocity
        ], 1.0, "--accent-teal", { colors: ["--accent-forest","--accent-ochre","--accent-warm","--accent","--accent-teal"] }),
        `<span class="badge ok">Gift Certified: ${data.genuine_gift_certified}</span><span class="badge ok">Sec 3.6 Firewall: ${gs.manipulation_firewall_refused}</span>`),
    ].join("");
  } else if (room === "urbgen") {
    const eq = data.equivalence_capture, ps = data.participation_scaffolding, pr = data.protected_reserves, cr = data.cadaster_crt;
    renderKPIs([
      { label: "Equiv. Capture Threshold", value: fmt(eq.capture_threshold, 3), sub: `p_dom=${fmt(eq.p_dom, 2)} · Captured=${eq.equivalence_captured}` },
      { label: "Sorites Baseline Veto", value: `${fmt(eq.step_d_just, 2)} -> ${fmt(eq.cumulative_d_just, 2)}`, sub: `Veto triggered=${eq.sorites_veto_triggered} (eps=${fmt(eq.epsilon, 2)})` },
      { label: "Hill-2 Scaffolding s_crit", value: fmt(ps.exact_s_crit, 4), sub: `Sub=${fmt(ps.sub_scaff_final_x, 3)} vs Super=${fmt(ps.super_scaff_final_x, 3)}` },
      { label: "Reserves & Mod-210 CRT", value: `${fmt(pr.protected_final_minority_share, 2)} / ${fmt(cr.exact_reconstructions, 0)}`, sub: `Land<=1=${pr.land_conserved} · Unprot=${fmt(pr.unprotected_final_minority_share, 3)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Land-Conserving Protected Reserves vs Competitive Exclusion (g_1+g_2<=1)", "urban::generative_wealth_design",
        renderLineSVG(pr.time_grid, [
          { ys: pr.protected_trajectory, color: "--accent-forest" },
          { ys: pr.unprotected_trajectory, color: "--accent-warm" },
        ], { ymin: 0, ymax: 0.55, xLabel: "Urban Evolution Time t" }),
        `<span>Green: Protected reserve preserves minority niche at >=R=${fmt(pr.reserve_floor, 2)} · Orange: Unprotected niche excluded -> 0.</span>`),
      cardHTML("Hill-2 Civic Participation Scaffolding Bifurcation Sweep", "Relational-Poverty Unlock",
        renderLineSVG(ps.s_sweep, [{ ys: ps.final_x_sweep, color: "--accent" }],
          { ymin: 0, vline: ps.exact_s_crit, xLabel: "Scaffolding Flux s (Dashed = Exact s_crit)" }),
        `<span class="badge ok">Land Conserved: ${pr.land_conserved}</span><span class="badge ok">CRT 210/210: ${cr.bijection_exact}</span>`),
    ].join("");
  } else if (room === "tomo") {
    const mb = data.orderbook_mobius, q4 = data.fx_quadrature_holonomy, sp = data.clearing_spectral_probe, atf = data.dual_place_atf;
    renderKPIs([
      { label: "Mobius 2-Simplex Err", value: fmtSci(mb.max_recovery_err), sub: `Exact K_012=${fmt(mb.true_k012, 2)} recovery=${mb.exact_recovery}` },
      { label: "4-Quad FX Holonomy", value: `${fmt(q4.recovered_holonomy_rad, 3)} rad`, sub: `Err ${fmtSci(q4.holonomy_err)} · Nonneg=${q4.all_quadratures_nonneg}` },
      { label: "Rank-1 Spectral Probe", value: `${fmt(sp.probe_count, 0)} probes`, sub: `H err ${fmtSci(sp.max_entry_err)} · V6 sep=${fmt(sp.cospectral_v6_trace_diff, 0)}` },
      { label: "2-Adic LTE & CRT-210", value: `v_2=${fmt(atf.exact_v2_direct, 0)} (${fmt(atf.crt_reconstructions, 0)}/210)`, sub: `LTE match=${atf.lte_matches_exact} · F_${fmt(atf.prime_p, 0)} defect=${atf.fp_defect_detected}` },
    ]);
    grid.innerHTML = [
      cardHTML("Exact 2-Adic LTE Valuation Tower v_2(7^n - 1) = 3 + v_2(n)", "ploke::arithmetic_tensor_probes",
        renderLineSVG(atf.lte_ns, [{ ys: atf.lte_v2s, color: "--accent-plum" }],
          { ymin: 0, xLabel: "Exponent n (Archimedean 7^n -> inf while |7^n-1|_2 -> 0)" }),
        `<span>Along n = 2^k, Archimedean magnitude diverges while 2-adic valuation climbs linearly (norm 2^{-v_2} -> 0).</span>`),
      cardHTML("Four-Formalism Reconstruction & Dual-Place Clearing Metrics", "economics::four_formalism_market_tomography",
        renderBarSVG(["K_012", "FX Hol", "Sp Flux", "v_2(7^n-1)", "Rank F_p"], [
          Math.abs(mb.true_k012), Math.abs(q4.recovered_holonomy_rad), Math.abs(sp.recovered_flux_rad), atf.exact_v2_direct, atf.rank_full
        ], null, "--accent", { colors: ["--accent","--accent-forest","--accent-teal","--accent-plum","--accent-ochre"] }),
        `<span class="badge ok">All 4 Exact: ${data.all_four_formalisms_exact}</span><span class="badge ok">F_p Defect: ${atf.fp_defect_detected}</span>`),
    ].join("");
  } else if (room === "standing") {
    const st = data.standing, ct = data.commons_tomography;
    renderKPIs([
      { label: "Type I Status Reversal", value: st.binary_quotient_reverses_pareto ? "DETECTED" : "NONE", sub: `4D Pareto gap=+${fmt(data.fairness_gap_index, 3)}` },
      { label: "Type III Criticality", value: st.type3_criticality_asymmetry ? "ASYMMETRIC" : "ALIGNED", sub: `Deep attractor vs near-critical ridge` },
      { label: "Type IV Horizon Value", value: `${fmt(st.truncated_judge_value, 1)} vs +${fmt(st.true_horizon_value, 1)}`, sub: `Truncation sign flip=${st.type4_horizon_truncation}` },
      { label: "Commons Tomography", value: fmtSci(Math.max(ct.mobius_max_err, ct.spectral_max_err)), sub: `Clone err ${fmtSci(st.clone_power_invariant_err)} · Refused=${st.manipulation_firewall_refused}` },
    ]);
    grid.innerHTML = [
      cardHTML("Type IV Procedural-Horizon Cumulative Payoff Trajectory", "hermeneia::standing_judgment_poset",
        renderLineSVG(st.horizon_steps, [{ ys: st.cumulative_payoffs, color: "--accent-forest" }],
          { vline: roomState.standing.judge_horizon, xLabel: "Procedure Stage t = 0..5 (Dashed = H_judge)" }),
        `<span>Truncating evaluation at H_judge <= 2 yields negative cumulative value (-2.5) despite positive full payoff (+3.5).</span>`),
      cardHTML("Epistemic Injustice & Commons Gauge Tomography Summary", "urban::epistemic_standing_commons",
        renderBarSVG(["4D Gap", "True V", "|Trunc V|", "Flux rad", "Refusal"], [
          data.fairness_gap_index, Math.max(0, st.true_horizon_value), Math.abs(st.truncated_judge_value), Math.abs(ct.recovered_flux_rad), st.manipulation_firewall_refused ? 1.0 : 0.0
        ], null, "--accent-plum", { colors: ["--accent","--accent-forest","--accent-warm","--accent-teal","--accent-plum"] }),
        `<span class="badge ok">4D Pareto: ${st.pareto_dominates_4d}</span><span class="badge ok">Commons Exact: ${ct.mobius_exact && ct.spectral_exact}</span>`),
    ].join("");
  } else if (room === "crnecon") {
    const cc = data.clearing_cycle, ca = data.capital_autocatalysis, cm = data.catalytic_redistribution;
    renderKPIs([
      { label: "Deficiency-0 Lyapunov", value: fmtSci(cc.final_lyapunov), sub: `delta=${fmt(cc.deficiency, 0)} · Affinity=${fmt(cc.wegscheider_affinity, 3)}` },
      { label: "Schlogl Roots (delta=1)", value: `${fmt(ca.low_root, 1)} / ${fmt(ca.saddle_root, 1)} / ${fmt(ca.high_root, 1)}`, sub: `Disc=${fmt(ca.cubic_discriminant, 0)} · Bistable=${ca.bistable_autocatalysis}` },
      { label: "Catalytic Trumping", value: cm.catalytic_xc_maj_yc ? "UNLOCKED" : "BLOCKED", sub: `Direct incomp=${cm.directly_incomparable} · Min margin=${fmt(cm.min_catalytic_margin, 3)}` },
      { label: "Entropy Ordering", value: `${fmt(cm.shannon_entropy_x, 3)} > ${fmt(cm.shannon_entropy_y, 3)}`, sub: `Full certified=${data.production_catalysis_certified}` },
    ]);
    const idx8 = cm.lorenz_xc.map((_, i) => i + 1);
    grid.innerHTML = [
      cardHTML("Deficiency-1 Schlogl Autocatalytic Capital Hysteresis", "klimax::crn_deficiency_thermo",
        renderLineSVG(ca.drive_b_sweep, [
          { ys: ca.low_branch_x, color: "--accent" },
          { ys: ca.high_branch_x, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Chemostatted Capital Drive b" }),
        `<span>Deficiency delta=1 enables two stable autocatalytic equilibria separated by unstable saddle x=3.</span>`),
      cardHTML("Catalytic Lorenz Partial Sums (x*c <= y*c Enabled by Catalyst c)", "phainein::catalytic_resource_petz",
        renderLineSVG(idx8, [
          { ys: cm.lorenz_xc, color: "--accent-forest" },
          { ys: cm.lorenz_yc, color: "--accent-plum" },
        ], { ymin: 0, ymax: 1.05, xLabel: "Sorted Tensor Component k = 1..8" }),
        `<span class="badge ok">Delta=0 Monotone: ${cc.lyapunov_monotone_decreasing}</span><span class="badge ok">Catalytic Majorization: ${cm.catalytic_xc_maj_yc}</span>`),
    ].join("");
  } else if (room === "hodgegame") {
    const gh = data.game_hodge, sd = data.saddle_dynamics, cb = data.clearing_bochner;
    renderKPIs([
      { label: "Harmonic Game Share", value: `${fmt(gh.mixed_harmonic_fraction * 100, 1)}%`, sub: `Ortho err ${fmtSci(gh.mixed_orthogonality_err)} · Pyth ${fmtSci(gh.mixed_pythagorean_err)}` },
      { label: "GDA vs OGDA Radius", value: `${fmt(sd.gda_final_radius, 1)} vs ${fmt(sd.ogda_final_radius, 4)}`, sub: `OGDA spectral rho=${fmt(sd.ogda_spectral_radius, 4)}` },
      { label: "Symplectic H_mod Drift", value: fmtSci(sd.symplectic_max_H_drift), sub: `Exact conserved modified Hamiltonian` },
      { label: "Bochner K_3 / K_4 Gap", value: `${fmt(cb.k3_lambda_min, 1)} / ${fmt(cb.k4_lambda_min, 1)}`, sub: `Hollow C_4 beta_1=${fmt(cb.c4_betti1, 0)} · Certified=${data.hodge_market_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Symplectic Alternating GDA vs Optimistic GDA Last-Iterate Convergence", "hermeneia::game_hodge_optimistic",
        renderLineSVG(sd.step_grid, [
          { ys: sd.symp_radii, color: "--accent" },
          { ys: sd.ogda_radii, color: "--accent-forest" },
        ], { ymin: 0, ymax: 1.35, xLabel: "Iteration t = 0..120 (Vanilla GDA diverges to >30)" }),
        `<span>Blue: Symplectic alternating orbit stays bounded · Green: OGDA contracts geometrically to Nash (0,0).</span>`),
      cardHTML("Bochner-Weitzenbock 1-Laplacian Curvature Gaps & Hodge Norm", "ploke::yamabe_bochner_geometry",
        renderBarSVG(["K3 Gap", "K4 Gap", "C4 b1", "Harm %", "OGDA rho"], [
          cb.k3_lambda_min, cb.k4_lambda_min, cb.c4_betti1, gh.mixed_harmonic_fraction, sd.ogda_spectral_radius
        ], null, "--accent-plum", { colors: ["--accent-forest","--accent","--accent-warm","--accent-plum","--accent-teal"] }),
        `<span class="badge ok">Symplectic Exact: ${sd.symplectic_conserves_H}</span><span class="badge ok">Bochner Vanishing: ${cb.bochner_vanishing_verified}</span>`),
    ].join("");
  } else if (room === "crnurban") {
    const cm = data.circular_metabolism, da = data.district_autocatalysis, pz = data.census_petz;
    renderKPIs([
      { label: "Circular CRN Lyapunov", value: fmtSci(cm.final_lyapunov), sub: `delta=${fmt(cm.deficiency, 0)} · Mass err ${fmtSci(cm.mass_conservation_err)}` },
      { label: "Exact Petz Eq. Err", value: fmtSci(Math.abs(pz.exact_gap_residual)), sub: `DPI drop=${fmt(pz.exact_dpi_drop, 4)} == Petz KL` },
      { label: "Prior / Suff. Recovery", value: fmtSci(Math.max(pz.prior_preservation_err, pz.sufficient_recovery_err)), sub: `Noisy bound holds=${pz.noisy_bound_holds}` },
      { label: "District Autocatalysis", value: `${fmt(da.low_root, 1)} / ${fmt(da.high_root, 1)}`, sub: `Bistable=${da.bistable_autocatalysis} · Cert=${data.urban_crn_petz_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Horn-Jackson Relative Entropy Decay in Circular Urban Metabolism", "urban::metabolic_crn_catalysis",
        renderLineSVG(cm.time_grid, [{ ys: cm.lyapunov_curve, color: "--accent-forest" }],
          { ymin: 0, xLabel: "Relaxation Time t (Deficiency delta = 0)" }),
        `<span>Deficiency-zero weakly reversible circular metabolism guarantees global Lyapunov convergence to unique steady state.</span>`),
      cardHTML("Petz Coarse-Graining Recovery & Data-Processing Decomposition", "Census Scale Reversibility",
        renderBarSVG(["KL Fine", "KL Coarse", "DPI Drop", "Petz Exact", "Petz Noisy"], [
          pz.exact_kl_fine, pz.exact_kl_coarse, pz.exact_dpi_drop, pz.exact_kl_petz, pz.noisy_kl_petz
        ], null, "--accent-teal", { colors: ["--accent","--accent-slate","--accent-warm","--accent-forest","--accent-plum"] }),
        `<span class="badge ok">Petz Equality Exact: ${Math.abs(pz.exact_gap_residual) < 1e-12}</span><span class="badge ok">Noisy Bound: ${pz.noisy_bound_holds}</span>`),
    ].join("");
  } else if (room === "yamabe") {
    const ye = data.yamabe_equalization, sb = data.street_bochner, rh = data.routing_hodge;
    renderKPIs([
      { label: "Curvature Max Dev", value: fmtSci(ye.final_max_dev), sub: `Init var=${fmt(ye.initial_curv_variance, 2)} -> ${fmtSci(ye.final_curv_variance)}` },
      { label: "Fiedler Gap Boost", value: `${fmt(ye.initial_fiedler_gap, 3)} -> ${fmt(ye.final_fiedler_gap, 3)}`, sub: `Monotone Yamabe energy=${ye.energy_monotone_decreasing}` },
      { label: "Routing Braess Curl", value: `${fmt(rh.harmonic_fraction * 100, 1)}%`, sub: `Pyth err ${fmtSci(rh.pythagorean_err)} · OGDA=${fmt(rh.ogda_final_radius, 4)}` },
      { label: "Street Bochner K3/K4", value: `${fmt(sb.k3_lambda_min, 1)} / ${fmt(sb.k4_lambda_min, 1)}`, sub: `Bochner verified=${sb.bochner_vanishing_verified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Discrete Yamabe Conformal Flow: Spatial Accessibility Variance Collapse", "urban::yamabe_accessibility_routing",
        renderLineSVG(ye.step_grid, [{ ys: ye.variance_curve, color: "--accent-warm" }],
          { ymin: 0, xLabel: "Yamabe Gradient Step (Drives K_i -> K_target)" }),
        `<span>Strictly convex conformal flow eliminates center-periphery curvature disparity while boosting Fiedler connectivity.</span>`),
      cardHTML("Adaptive Traffic Routing: Symplectic Orbit vs Optimistic Convergence", "Hodge Routing Control",
        renderLineSVG(rh.step_grid, [
          { ys: rh.symp_radii, color: "--accent" },
          { ys: rh.ogda_radii, color: "--accent-forest" },
        ], { ymin: 0, ymax: 1.35, xLabel: "Routing Update Step t = 0..120" }),
        `<span class="badge ok">Uniform Curvature: ${ye.converged_uniform_curvature}</span><span class="badge ok">Yamabe+Routing OK: ${data.yamabe_routing_certified}</span>`),
    ].join("");
  } else if (room === "neutral") {
    const ni = data.naive_instability, df = data.dissipative_floor, hy = data.hysteresis, dt = data.deterrence;
    renderKPIs([
      { label: "Pitchfork kappa_c", value: fmt(ni.kappa_c, 4), sub: `lam_low=${fmt(ni.lam_low, 2)} · lam_high=${fmt(ni.lam_high, 2)}` },
      { label: "NESS Floor (Loose/Tight)", value: `${fmt(df.e_crit_loose, 3)} / ${fmt(df.e_crit_tight, 3)}`, sub: `T_exh=${fmt(df.t_exhaustion, 1)} · Var inf=${fmt(hy.variance_inflation_ratio, 1)}x` },
      { label: "Leontief Deterrence", value: `${fmt(dt.du0_asym, 3)} -> ${fmt(dt.du0_with_shield, 3)}`, sub: `K_crash=${fmt(dt.k_crash_threshold, 3)} · Anti-cap=${dt.util_non_appropriable < 0}` },
      { label: "Gramian Blowup Ratio", value: `${fmt(dt.blowup_ratio, 0)}x`, sub: `ISS max theta=${fmt(dt.iss_max_theta, 3)} · Cert=${data.neutrality_clearing_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("NESS Stabilization Power Floor Across Corridor Tolerance delta", "phainein::neutrality_dynamical_stability",
        renderLineSVG(df.delta_sweep, [{ ys: df.power_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: roomState.neutral.delta_tight, xLabel: "Neutrality Corridor Radius delta (Tighter -> Power Blowup)" }),
        `<span>Tightening corridor delta below R* forces quadratic NESS stabilization power blowup above loose floor E_crit=0.05.</span>`),
      cardHTML("Controllability-Gramian Actuation Energy vs Sovereign Leverage eps", "ploke::multilateral_clearing_operators",
        renderLineSVG(dt.eps_grid.slice().reverse(), [{ ys: dt.ctrl_energy_curve.slice().reverse(), color: "--accent-plum" }],
          { ymin: 0, xLabel: "Sovereign Actuation Leverage eps (0.02 -> 0.50)" }),
        `<span class="badge ok">Thm 4.1 Deterrence: ${dt.theorem41_verified}</span><span class="badge ok">625x Asymmetry: ${dt.asymmetry_verified}</span>`),
    ].join("");
  } else if (room === "injust") {
    const tx = data.taxonomy, mc = data.multilateral_clearing;
    renderKPIs([
      { label: "Procedural [D, Q] != 0", value: `${fmt(tx.differing_dq_qd_states, 0)} / 8 states`, sub: `Count blindness=${tx.count_blindness_verified} · Stigma div=${tx.terminal_norm_equal_stigma_divergent}` },
      { label: "Lock-In vs Escape T*", value: `T* = ${fmt(tx.escape_t_star_formula, 0)} steps`, sub: `Sim hit=${fmt(tx.escape_first_hit_sim, 0)} · Trap r24=${fmt(tx.trap_r24, 4)}` },
      { label: "Cycle Clearing Repair", value: `${fmt(mc.bilateral_channels_for_a1, 0)} -> ${fmt(mc.post_clearing_channels_for_a1, 0)} ch.`, sub: `Net a3=${fmt(mc.net_balance_a3, 0)} · Deadlock cured=${mc.compositional_deadlock_cured}` },
      { label: "Pearl SCM Divergence", value: `tau=${fmt(tx.scm_tau_m1, 0)} vs ${fmt(tx.scm_tau_m2, 0)}`, sub: `Conjunctive sep=${tx.conjunctive_separability_verified} · Cert=${data.credit_injustice_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Endogenous Monotone Lock-In Trap vs Exogenous Custody Escape", "hermeneia::behavioral_injustice_taxonomy",
        renderLineSVG(tx.t_grid, [
          { ys: tx.escape_curve, color: "--accent-forest" },
          { ys: tx.trap_curve, color: "--accent-warm" },
        ], { ymin: 0, ymax: 0.72, vline: tx.escape_t_star_formula, xLabel: "Time Step t (Dashed = Exact Hitting Time T*)" }),
        `<span>Orange: Endogenous effort stays trapped below theta forever · Green: Independent custody escapes at exact T*.</span>`),
      cardHTML("Behavioral Injustice Taxonomy & Multilateral Clearing Audits", "economics::behavioral_credit_injustice",
        renderBarSVG(["[D,Q] Diff", "T* Hit", "Cleared", "SCM tau1", "Lin Lim"], [
          tx.differing_dq_qd_states, tx.escape_t_star_formula, mc.post_clearing_channels_for_a1, tx.scm_tau_m1, tx.linear_gap_limit
        ], null, "--accent", { colors: ["--accent-plum","--accent-forest","--accent-teal","--accent","--accent-ochre"] }),
        `<span class="badge ok">Deadlock Cured: ${mc.compositional_deadlock_cured}</span><span class="badge ok">Formula Match: ${tx.custody_escape_matches_formula}</span>`),
    ].join("");
  } else if (room === "manif") {
    const mt = data.manifesture_thresholds, cf = data.coformation;
    renderKPIs([
      { label: "Manifesture Forcings", value: `+${fmt(mt.f_cryst, 3)} / ${fmt(mt.f_diss, 3)}`, sub: `Ordered 0 < m_- < m_u < m_+ < m_s: ${mt.retentive_ordered}` },
      { label: "Coformation R_0", value: `${fmt(cf.r0_supercritical, 2)} vs ${fmt(cf.r0_subcritical, 2)}`, sub: `Vacuum drift ${fmtSci(cf.vacuum_max_drift)} · Dulac < 0` },
      { label: "Supercritical u*", value: fmt(cf.super_final_u, 4), sub: `Analytic err ${fmtSci(cf.super_equilibrium_err)}` },
      { label: "Peer Maintenance u*", value: fmt(cf.peer_final_u, 4), sub: `Exact 1-dn/sig=${fmt(cf.peer_analytic_u, 4)} · Err ${fmtSci(cf.peer_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Theorem 1: Relation-Seeded Coformation vs Subcritical Collapse & Peer Maintenance", "klimax::three_register_norms",
        renderLineSVG(cf.time_grid, [
          { ys: cf.peer_u_curve, color: "--accent-forest" },
          { ys: cf.super_u_curve, color: "--accent" },
          { ys: cf.sub_u_curve, color: "--accent-warm" },
        ], { ymin: 0, ymax: 0.72, vline: 4.0, xLabel: "Time t (Dashed = Finite Seed Withdrawal T_0 = 4)" }),
        `<span>Blue: Supercritical R_0>1 persists · Green: Center-free peer persists · Orange: Subcritical decays -> 0.</span>`),
      cardHTML("Quintic Retentive Manifesture Equilibria & Fold Thresholds", "urban::manifesture_norm_commons",
        renderBarSVG(["m_-", "m_u", "m_+", "m_s", "F_cryst"], [
          mt.m_minus, mt.m_u, mt.m_plus, mt.m_s, mt.f_cryst
        ], null, "--accent-teal", { colors: ["--accent-slate","--accent-ochre","--accent-plum","--accent-forest","--accent-warm"] }),
        `<span class="badge ok">Retentive Ordered: ${mt.retentive_ordered}</span><span class="badge ok">Theorem 1 Certified: ${cf.theorem1_certified}</span>`),
    ].join("");
  } else if (room === "corridor") {
    const mf = data.maintenance_floor, ph = data.polarization_hysteresis, pa = data.plaza_anti_capture, pn = data.peer_norm_coformation;
    renderKPIs([
      { label: "Corridor Power Floor", value: `${fmt(mf.e_crit_loose, 3)} -> ${fmt(mf.e_crit_tight, 3)}`, sub: `Exhaustion horizon T=${fmt(mf.t_exhaustion, 1)}` },
      { label: "Polarization Fold mu_c", value: fmt(ph.mu_c, 4), sub: `Width=${fmt(ph.hysteresis_width, 4)} · Var inf=${fmt(ph.variance_inflation_ratio, 1)}x` },
      { label: "Plaza Anti-Capture", value: pa.anti_capture_separated ? "SHIELDED" : "RISK", sub: `Trust=${fmt(pa.util_non_appropriable, 3)} vs Rent=${fmt(pa.util_appropriable, 3)}` },
      { label: "Peer Corridor Norm", value: fmt(pn.peer_final_u, 4), sub: `Exact=${fmt(pn.peer_analytic_u, 4)} · Cert=${data.neutral_corridor_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Civic Corridor Neutrality Maintenance Power vs Tolerance delta", "urban::neutral_civic_corridors",
        renderLineSVG(mf.delta_sweep, [{ ys: mf.power_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: roomState.corridor.delta_tight, xLabel: "Civic Corridor Tolerance Radius delta" }),
        `<span>Active stabilization of contested civic corridors obeys exact quadratic NESS power scaling below R*.</span>`),
      cardHTML("Center-Free Distributed Neighborhood Norm Maintenance Trajectory", "Three-Register Corridor Commons",
        renderLineSVG(pn.time_grid, [{ ys: pn.peer_u_curve, color: "--accent-forest" }],
          { ymin: 0, ymax: 0.72, vline: 4.0, xLabel: "Time t (Dashed = External Seed Withdrawal)" }),
        `<span class="badge ok">Anti-Capture Shield: ${pa.anti_capture_separated}</span><span class="badge ok">Corridor Certified: ${data.neutral_corridor_certified}</span>`),
    ].join("");
  } else if (room === "hjbi") {
    const mh = data.macro_hjbi, hc = data.liquidity_hopf_cole;
    renderKPIs([
      { label: "HJBI Riccati P*", value: fmt(mh.p_riccati, 4), sub: `LQR=${fmt(mh.p_lqr_neutral, 4)} · Infl=${fmt(mh.robustness_inflation, 3)}x` },
      { label: "Breakdown gamma_crit", value: fmt(mh.gamma_crit, 4), sub: `Closed drift=${fmt(mh.closed_loop_drift, 4)} · Res=${fmtSci(mh.riccati_residual)}` },
      { label: "Hopf-Cole Duality Err", value: fmtSci(hc.max_variational_duality_err), sub: `Bellman err=${fmtSci(hc.max_hopf_bellman_err)}` },
      { label: "Liquidity Savings (s0)", value: fmt(hc.control_savings_s0, 3), sub: `Passive=${fmt(hc.passive_cost_s0, 2)} -> Opt=${fmt(hc.optimal_cost_s0, 2)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Whittle Neurotic Breakdown: Precautionary Riccati P*(gamma)", "klimax::hjbi_stochastic_duality",
        renderLineSVG(mh.gamma_sweep, [{ ys: mh.p_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: roomState.hjbi.gamma_robust, xLabel: "Attenuation gamma (Dashed = Active)" }),
        `<span class="badge ok">Breakdown Detected Below gamma_crit: ${data.ambiguity_breakdown_detected}</span>`),
      cardHTML("Hopf-Cole Optimal vs Passive Regime Costs (Calm / Tight / Stress)", "economics::hjbi_ambiguity_stabilization",
        renderBarSVG(["Opt Calm", "Pass Calm", "Opt Tight", "Pass Tight", "Opt Stress", "Pass Stress"],
          [hc.value_hopf_cole[0], hc.value_passive[0], hc.value_hopf_cole[1], hc.value_passive[1], hc.value_hopf_cole[2], hc.value_passive[2]],
          null, "--accent-forest"),
        `<span class="badge ok">Donsker-Varadhan Exact: ${data.liquidity_duality_exact}</span><span class="badge">KL Effort: ${fmt(hc.kl_control_effort_s0, 3)}</span>`),
    ].join("");
  } else if (room === "sheafurb") {
    const tr = data.trivial_oversmoothing, ba = data.balanced_pluralistic, fr = data.frustrated_stalemate;
    renderKPIs([
      { label: "Balanced O(2) Var", value: fmt(ba.final_variance, 4), sub: `Retained=${fmt(data.diversity_preservation_ratio * 100, 1)}% · H0=${ba.dim_h0}` },
      { label: "Trivial Oversmooth Var", value: fmtSci(tr.final_variance), sub: `Loss=${fmt(data.homogenization_loss_ratio * 100, 2)}% · H0=${tr.dim_h0}` },
      { label: "Frustrated Stalemate", value: `H0=${fr.dim_h0}`, sub: `Gap=${fmt(fr.lambda_min, 4)} · ||x||^2=${fmtSci(fr.final_norm_sq)}` },
      { label: "C_3 Holonomy Formula", value: fmt(data.frustrated_cycle_lambda_min, 4), sub: `Exact err=${fmtSci(data.frustrated_cycle_formula_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Spatial Opinion Variance: Balanced O(2) vs Trivial vs Frustrated", "ploke::sheaf_diffusion_dynamics",
        renderLineSVG(data.time_grid, [
          { ys: ba.variance_curve, color: "--accent-forest" },
          { ys: tr.variance_curve, color: "--accent-warm" },
          { ys: fr.variance_curve, color: "--accent" },
        ], { ymin: 0, xLabel: "Time t (Green=O(2), Orange=Trivial, Blue=Frust)" }),
        `<span class="badge ok">Pluralistic Commons Verified: ${data.pluralistic_commons_verified}</span>`),
      cardHTML("Balanced O(2) Sheaf Dirichlet Energy Relaxation to Zero", "urban::sheaf_multicultural_commons",
        renderLineSVG(data.time_grid, [{ ys: ba.energy_curve, color: "--accent" }],
          { ymin: 0, xLabel: "Time t (Energy -> 0; Diversity Persists)" }),
        `<span>Final Dirichlet energy ${fmtSci(ba.final_energy)} proves exact non-constant harmonic equilibrium.</span>`),
    ].join("");
  } else if (room === "submod") {
    const fa = data.facility_audit;
    renderKPIs([
      { label: "Total Curvature c", value: fmt(fa.total_curvature_c, 4), sub: `Submodular=${fa.is_submodular} · k=${fa.budget_k}` },
      { label: "Curvature Bound", value: fmt(fa.curvature_sharpened_bound, 4), sub: `vs NW 1-1/e=${fmt(fa.nemhauser_wolsey_bound, 4)}` },
      { label: "Greedy / Exact OPT", value: fmt(fa.greedy_opt_ratio, 4), sub: `Greedy=${fmt(fa.greedy_value, 2)} / OPT=${fmt(fa.exact_opt_value, 2)}` },
      { label: "Lovasz Convexity", value: fmt(fa.lovasz_jensen_gap, 4), sub: `F-L gap=${fmt(fa.envelope_gap_F_minus_L, 3)} · Vtx=${fmtSci(fa.max_lovasz_vertex_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Conforti-Cornuejols Bound (1 - exp(-c))/c Across Concavity alpha", "hermeneia::submodular_lovasz_curvature",
        renderLineSVG(data.alpha_sweep, [
          { ys: data.bound_sweep, color: "--accent-forest" },
          { ys: data.curvature_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.08, xLabel: "Concavity alpha (Green=Bound, Orange=c)" }),
        `<span class="badge ok">Siting Certificate Valid: ${data.siting_certificate_valid}</span>`),
      cardHTML("Welfare & Convex Envelope Comparison (NW / Curvature / Greedy / Lovasz)", "urban::submodular_facility_siting",
        renderBarSVG(["NW 1-1/e", "Curv Bnd", "Greedy/OPT", "Lovasz", "Multilin"],
          [fa.nemhauser_wolsey_bound, fa.curvature_sharpened_bound, fa.greedy_opt_ratio, fa.lovasz_at_probe / fa.exact_opt_value, fa.multilinear_at_probe / fa.exact_opt_value],
          1.15, "--accent"),
        `<span>Exact Lovasz lower envelope f_hat(x) = ${fmt(fa.lovasz_at_probe, 3)} <= Multilinear F(x) = ${fmt(fa.multilinear_at_probe, 3)}.</span>`),
    ].join("");
  } else if (room === "bethe") {
    const sb = data.supercritical_blocs, ub = data.subcritical_blocs, hb = data.entrepot_hub_audit;
    renderKPIs([
      { label: "Supercritical KS SNR", value: fmt(sb.ks_snr_regular, 4), sub: `mu=${fmt(sb.community_bias_mu, 0)} vs 2*sqrt(d-1)=${fmt(sb.ramanujan_edge, 3)}` },
      { label: "Bethe Outlier h_1", value: fmt(sb.h_eig1_community, 4), sub: `Neg eigs=${sb.negative_eigenvalue_count} · Err=${fmtSci(sb.h_eig1_formula_err)}` },
      { label: "Subcritical Bulk h_1", value: fmt(ub.h_eig1_community, 4), sub: `Neg eigs=${ub.negative_eigenvalue_count} · SNR=${fmt(ub.ks_snr_regular, 4)}` },
      { label: "Hub Entrepot Recovery", value: `${fmt(hb.bethe_recovery_accuracy * 100, 1)}%`, sub: `vs Naive Adj ${fmt(hb.adjacency_recovery_accuracy * 100, 1)}% (+${fmt(hb.bethe_advantage * 100, 1)}pp)` },
    ]);
    grid.innerHTML = [
      cardHTML("Bethe-Hessian Community Eigenvalue h_1(mu) Crossing Zero at KS Limit", "phainein::graphon_bethe_hessian",
        renderLineSVG(data.mu_sweep, [{ ys: data.h_eig1_sweep, color: "--accent-warm" }],
          { vline: sb.ramanujan_edge, xLabel: "Bias mu = d_in - d_out (KS = 2*sqrt(6))" }),
        `<span class="badge ok">Phase Transition Certified: ${data.phase_transition_certified}</span>`),
      cardHTML("Degree-Heterogeneous Entrepot Hub: Bethe-Hessian vs Naive Adjacency", "economics::bethe_trade_blocs",
        renderBarSVG(["Super Acc", "Hub Bethe", "Hub Adj", "Super SNR", "Sub SNR"],
          [sb.recovery_accuracy, hb.bethe_recovery_accuracy, hb.adjacency_recovery_accuracy, Math.min(sb.ks_snr_regular, 1.5), ub.ks_snr_regular],
          1.35, "--accent-forest"),
        `<span class="badge ok">Hub Recovery 100%: ${hb.bethe_recovers_perfectly}</span><span class="badge">r_nb = ${fmt(hb.r_nonbacktracking, 3)}</span>`),
    ].join("");
  } else if (room === "kikuchi") {
    const tr = data.banking_tree, fc = data.ferro_clearing_cycle, xc = data.frustrated_clearing_cycle;
    renderKPIs([
      { label: "Tree Bethe Error", value: fmtSci(tr.bethe_error), sub: `Marginal err=${fmtSci(tr.max_marginal_error)} · BP=${tr.bp_converged}` },
      { label: "Ferro Loop r > 0", value: fmt(fc.loop_correction_r, 4), sub: `Bethe err=${fmt(fc.bethe_error, 4)} -> CC=${fmtSci(fc.loop_series_error)}` },
      { label: "Frust Loop r < 0", value: fmt(xc.loop_correction_r, 4), sub: `Bethe err=${fmt(xc.bethe_error, 4)} -> CC=${fmtSci(xc.loop_series_error)}` },
      { label: "Frust Exact F", value: fmt(xc.free_energy_exact, 4), sub: `vs Bethe=${fmt(xc.free_energy_bethe, 4)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Ferromagnetic Bethe Error vs Frustrated Loop Factor Across J", "ploke::bethe_kikuchi_variational",
        renderLineSVG(data.coupling_sweep, [
          { ys: data.ferro_bethe_err_sweep, color: "--accent-warm" },
          { ys: data.frust_loop_r_sweep, color: "--accent" },
        ], { xLabel: "Coupling J (Orange=Ferro Error, Blue=Frust r)" }),
        `<span class="badge ok">Credit Loops Certified: ${data.credit_loops_certified}</span>`),
      cardHTML("Free Energy Comparison: Tree, Ferro Cycle & Frustrated Cycle", "economics::kikuchi_credit_loops",
        renderBarSVG(["Tree F", "Ferro Ex", "Ferro BP", "Frust Ex", "Frust BP"],
          [-tr.free_energy_exact, -fc.free_energy_exact, -fc.free_energy_bethe, -xc.free_energy_exact, -xc.free_energy_bethe],
          null, "--accent-forest"),
        `<span class="badge ok">Chertkov-Chernyak Exact: ${fc.loop_series_exact && xc.loop_series_exact}</span>`),
    ].join("");
  } else if (room === "jarzynski") {
    const pj = data.policy_shock_jarzynski, hs = data.crowd_harada_sasa;
    renderKPIs([
      { label: "Jarzynski Error", value: fmtSci(pj.jarzynski_err), sub: `Crooks err=${fmtSci(pj.max_crooks_log_err)}` },
      { label: "Shock Work Diss.", value: fmt(pj.dissipated_work, 4), sub: `KL=${fmt(pj.path_kl_div, 4)} · KPV=${fmtSci(pj.kawai_parrondo_err)}` },
      { label: "Harada-Sasa J_HS", value: fmt(hs.dissipation_exact, 4), sub: `Quad=${fmt(hs.dissipation_quadrature, 4)} · Err=${fmtSci(hs.harada_sasa_err)}` },
      { label: "Equilibrium dF", value: fmt(pj.delta_f_exact, 4), sub: `Mean W=${fmt(pj.mean_work_forward, 4)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Active Crowd FDT-Violation Spectrum Delta(omega)", "klimax::active_matter_fluctuation",
        renderLineSVG(hs.omega_grid, [{ ys: hs.fdt_violation_spectrum, color: "--accent-warm" }],
          { ymin: 0, xLabel: "Angular Frequency omega" }),
        `<span class="badge ok">Urban Fluctuations Certified: ${data.urban_fluctuation_certified}</span>`),
      cardHTML("Harada-Sasa Active Crowd Dissipation vs Persistence tau", "urban::active_crowd_fluctuation",
        renderLineSVG(data.tau_sweep, [{ ys: data.dissipation_sweep, color: "--accent-forest" }],
          { ymin: 0, vline: roomState.jarzynski.persistence_tau, xLabel: "Persistence tau (Dashed = Active)" }),
        `<span>Exact contour law J_HS = gamma*T_a / (tau*(gamma + k*tau)).</span>`),
    ].join("");
  } else if (room === "hodgeflow") {
    const sh = data.street_hodge;
    renderKPIs([
      { label: "Parseval Error", value: fmtSci(sh.parseval_err), sub: `Ortho=${fmtSci(sh.max_orthogonality_err)} · B1B2=${fmtSci(sh.boundary_sq_err)}` },
      { label: "Hodge Shares", value: `${fmt(sh.grad_fraction * 100, 1)} / ${fmt(sh.curl_fraction * 100, 1)}%`, sub: `Grad / Curl · Harm=${fmt(sh.harm_fraction * 100, 1)}%` },
      { label: "Harmonic Invariance", value: fmtSci(sh.harmonic_filter_invariance_err), sub: `Betti_1=${sh.betti_1} · E_h=${fmt(sh.harm_energy, 3)}` },
      { label: "Noise Rejection", value: `${fmt(data.noise_rejection_ratio * 100, 1)}%`, sub: `Atten=${fmt(sh.filtered_nonharm_attenuation, 3)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Spectral Heat Filter exp(-t L1): Total vs Harmonic Energy", "phainein::hodge_signal_scattering",
        renderLineSVG(sh.filter_t_grid, [
          { ys: sh.filter_total_energy_curve, color: "--accent-warm" },
          { ys: sh.filter_harm_energy_curve, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Filter Time t (Orange=Total, Green=Harmonic)" }),
        `<span class="badge ok">Traffic Hodge Certified: ${data.traffic_hodge_certified}</span>`),
      cardHTML("Orthogonal 3-Way Street Flow Energy Budget (Grad / Curl / Harm)", "urban::hodge_traffic_scattering",
        renderBarSVG(["Total", "Gradient", "Curl", "Harmonic"],
          [sh.total_energy, sh.grad_energy, sh.curl_energy, sh.harm_energy],
          null, "--accent"),
        `<span>Exact 3-way Parseval energy decomposition across 8 street segments and 2 filled blocks.</span>`),
    ].join("");
  } else if (room === "myerson") {
    const bk = data.bulow_klemperer, bi = data.bimodal_ironing;
    renderKPIs([
      { label: "Bulow-Klemperer Gap", value: `+${fmt(bk.bulow_klemperer_margin, 4)}`, sub: `VCG(n+1)=${fmt(bk.rev_vcg_n_plus_1, 4)} > Mye(n)=${fmt(bk.rev_myerson_optimal, 4)}` },
      { label: "Rev. Equiv. Error", value: fmtSci(bk.rev_equivalence_err), sub: `FP=SP=AP=${fmt(bk.rev_second_price, 4)} (n=${bk.n_bidders})` },
      { label: "GCM Ironing", value: bi.ironed_is_monotone ? "MONOTONE" : "FAIL", sub: `Raw non-reg=${bi.raw_is_non_regular} · Hull gap=${fmt(bi.hull_dominance_min_gap, 3)}` },
      { label: "Optimal Land Rev", value: fmt(bi.optimal_monopoly_rev, 3), sub: `Ironed peak=${fmt(bi.ironed_peak_rev, 3)} · Err=${fmtSci(bi.optimal_rev_match_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Bulow-Klemperer Dominance: VCG(n+1) vs Myerson(n) Across n", "hermeneia::myerson_ironing_duality",
        renderLineSVG(bk.n_grid, [
          { ys: bk.vcg_plus1_curve, color: "--accent-forest" },
          { ys: bk.myerson_curve, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.0, xLabel: "Bidders n (Green=VCG(n+1), Orange=Myerson(n))" }),
        `<span class="badge ok">Auction Design Certified: ${data.auction_design_certified}</span>`),
      cardHTML("Greatest Convex Minorant (Upper Concave Hull) Revenue Ironing", "economics::myerson_land_auctions",
        renderLineSVG(bi.quantiles_s, [
          { ys: bi.ironed_rev_curve, color: "--accent-forest" },
          { ys: bi.raw_rev_curve, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Top Quantile s (Green=Ironed Hull, Orange=Raw R(s))" }),
        `<span>Ironing eliminates non-monotone virtual-value dips while preserving peak monopoly revenue.</span>`),
    ].join("");
  } else if (room === "realopt") {
    const dp = data.parcel_redevelopment, sn = data.conversion_snell;
    renderKPIs([
      { label: "Option Trigger X*", value: fmt(dp.trigger_x_star, 3), sub: `beta_1=${fmt(dp.beta_1, 3)} · Mult=${fmt(dp.option_multiplier, 3)}x I` },
      { label: "Waiting Premium", value: `+${fmt(dp.waiting_premium, 3)}`, sub: `F(${fmt(dp.probe_x, 1)})=${fmt(dp.probe_option_val, 3)} > NPV=${fmt(dp.probe_npv, 2)}` },
      { label: "Free-Boundary Err", value: fmtSci(dp.value_matching_err + dp.smooth_pasting_err), sub: `Quad res=${fmtSci(dp.quadratic_residual)}` },
      { label: "Snell Early Prem.", value: `+${fmt(sn.early_exercise_premium, 4)}`, sub: `Amer=${fmt(sn.american_put_value, 3)} vs Euro=${fmt(sn.european_put_value, 3)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Dixit-Pindyck Irreversible Redevelopment Trigger X*(sigma)", "klimax::snell_real_options",
        renderLineSVG(dp.sigma_sweep, [{ ys: dp.trigger_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: dp.sigma, xLabel: "Rent Volatility sigma (Dashed = Active)" }),
        `<span class="badge ok">Real Options Certified: ${data.urban_real_options_certified}</span>`),
      cardHTML("Waiting Option vs Marshallian NPV & Binomial Snell Values", "urban::redevelopment_real_options",
        renderBarSVG(["Sunk I", "NPV(1.2I)", "Wait F", "Amer Put", "Euro Put"],
          [dp.sunk_cost_I, dp.probe_npv, dp.probe_option_val, sn.american_put_value, sn.european_put_value],
          null, "--accent-forest"),
        `<span>Waiting option strictly beats Marshallian NPV; CRR risk-neutral p = ${fmt(sn.risk_neutral_p, 4)}.</span>`),
    ].join("");
  } else if (room === "braess") {
    const fr = data.foster_resilience, wb = data.wardrop_braess;
    renderKPIs([
      { label: "Foster Invariant", value: fmt(fr.foster_sum_shortcut, 4), sub: `Base=${fmt(fr.foster_sum_base, 4)} · Err=${fmtSci(fr.foster_err_shortcut)}` },
      { label: "Rayleigh R_eff(s,t)", value: `${fmt(fr.r_eff_st_base, 3)} -> ${fmt(fr.r_eff_st_shortcut, 3)}`, sub: `Shortcut lowers physical resistance: ${fr.rayleigh_monotone}` },
      { label: "Braess Travel Time", value: `${fmt(wb.travel_time_with_shortcut, 3)} (PoA ${fmt(wb.price_of_anarchy, 3)})`, sub: `No-shortcut=${fmt(wb.travel_time_no_shortcut, 2)} · SC flow=${fmt(wb.shortcut_flow, 2)}` },
      { label: "Pigouvian Cure", value: fmt(wb.travel_time_pigouvian, 3), sub: `Tolled SC flow=${fmt(wb.pigouvian_shortcut_flow, 2)} · Cured=${data.street_braess_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Selfish Wardrop Braess Travel Time vs Pigouvian Toll Across eps", "ploke::effective_resistance_braess",
        renderLineSVG(wb.eps_sweep, [
          { ys: wb.wardrop_time_sweep, color: "--accent-warm" },
          { ys: wb.pigou_time_sweep, color: "--accent-forest" },
        ], { ymin: 1.2, ymax: 2.15, vline: wb.shortcut_latency_eps, xLabel: "Shortcut Latency eps (Orange=Wardrop, Green=Pigou)" }),
        `<span class="badge ok">Foster + Pigou Certified: ${data.street_braess_certified}</span>`),
      cardHTML("Physical Rayleigh Monotonicity vs Selfish Wardrop Paradox", "urban::braess_resistance_tolling",
        renderBarSVG(["R_eff Base", "R_eff SC", "No-SC Time", "Braess T", "Pigou T"],
          [fr.r_eff_st_base, fr.r_eff_st_shortcut, wb.travel_time_no_shortcut, wb.travel_time_with_shortcut, wb.travel_time_pigouvian],
          2.25, "--accent"),
        `<span>Adding a link lowers passive resistance (0.75 -> 0.70) yet worsens selfish travel time (1.50 -> 2.00).</span>`),
    ].join("");
  } else if (room === "cvar") {
    const bp = data.bond_portfolio;
    renderKPIs([
      { label: "VaR Subadd. Violation", value: `+${fmt(bp.var_subadditivity_violation, 1)}`, sub: `2*VaR(L1)=${fmt(2 * bp.var_single, 1)} vs VaR(L1+L2)=${fmt(bp.var_portfolio, 1)}` },
      { label: "CVaR Diversif. Gain", value: `-${fmt(bp.cvar_diversification_gain, 2)}`, sub: `Saved ${fmt(data.diversification_pct_saved * 100, 1)}% (${fmt(2 * bp.cvar_single, 1)} -> ${fmt(bp.cvar_portfolio, 1)})` },
      { label: "RU Primal-Dual Err", value: fmtSci(bp.max_primal_dual_err), sub: `Exact Rockafellar-Uryasev = Dual distortion` },
      { label: "Artzner Axioms Err", value: fmtSci(bp.translation_equiv_err + bp.pos_homogeneity_err), sub: `Coherent CVaR certified: ${data.tail_coherence_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Portfolio VaR Step-Jump Discontinuity vs Coherent CVaR Across alpha", "phainein::coherent_cvar_duality",
        renderLineSVG(bp.alpha_sweep, [
          { ys: bp.cvar_port_sweep, color: "--accent-forest" },
          { ys: bp.var_port_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: bp.alpha, xLabel: "Confidence alpha (Green=CVaR, Orange=VaR)" }),
        `<span class="badge ok">Tail Coherence Certified: ${data.tail_coherence_certified}</span>`),
      cardHTML("Capital Requirement: Standalone Sum vs Diversified Portfolio", "economics::cvar_tail_coherence",
        renderBarSVG(["2*VaR(L1)", "VaR(L1+L2)", "2*CVaR(L1)", "CVaR(L1+L2)", "CVaR Gain"],
          [2 * bp.var_single, bp.var_portfolio, 2 * bp.cvar_single, bp.cvar_portfolio, bp.cvar_diversification_gain],
          null, "--accent-forest"),
        `<span>VaR penalizes diversification (+100); coherent CVaR rewards diversification (-${fmt(bp.cvar_diversification_gain, 1)}).</span>`),
    ].join("");
  } else if (room === "matching") {
    const kl = data.knuth_lattice, rh = data.rural_hospitals;
    renderKPIs([
      { label: "Stable Lattice Size", value: `${fmt(kl.total_stable_matchings, 0)} matchings`, sub: `Join/meet closed=${kl.lattice_join_meet_closed} · Dist=${kl.lattice_distributive_verified}` },
      { label: "DA_P Polarization", value: `P=${fmt(kl.prop_mean_rank_da_p, 1)} / R=${fmt(kl.recv_mean_rank_da_p, 1)}`, sub: `Proposer-optimal = Receiver-pessimal` },
      { label: "DA_R Polarization", value: `P=${fmt(kl.prop_mean_rank_da_r, 1)} / R=${fmt(kl.recv_mean_rank_da_r, 1)}`, sub: `Total rank swing = ${fmt(data.polarization_rank_swing, 1)} ranks` },
      { label: "Rural Hospitals", value: `Unmatched #${fmt(rh.invariant_unmatched_applicant, 0)}`, sub: `Exact across all ${fmt(rh.total_stable_matchings, 0)} stable matchings` },
    ]);
    grid.innerHTML = [
      cardHTML("Gale-Shapley Polarization Duality: Mean Partner Rank (1=Best, 4=Worst)", "hermeneia::stable_matching_lattice",
        renderBarSVG(["P in DA_P", "R in DA_P", "P in DA_R", "R in DA_R", "Rank Swing"],
          [kl.prop_mean_rank_da_p, kl.recv_mean_rank_da_p, kl.prop_mean_rank_da_r, kl.recv_mean_rank_da_r, data.polarization_rank_swing],
          4.5, "--accent"),
        `<span class="badge ok">Distributive Lattice Certified: ${data.matching_market_certified}</span>`),
      cardHTML("Knuth-Conway Lattice & 5x4 Rural Hospitals Exhaustive Audit", "economics::matching_lattice_markets",
        renderBarSVG(["4x4 Stables", "5x4 Stables", "Unmatched ID", "DA_P Stable", "Distributive"],
          [kl.total_stable_matchings, rh.total_stable_matchings, rh.invariant_unmatched_applicant, kl.da_prop_is_stable ? 1 : 0, kl.lattice_distributive_verified ? 1 : 0],
          11.5, "--accent-forest"),
        `<span>Every one of the 10 stable 5x4 matchings leaves exact same applicant #${fmt(rh.invariant_unmatched_applicant, 0)} unmatched.</span>`),
    ].join("");
  } else if (room === "impact") {
    const sl = data.second_law, lq = data.liquidation;
    renderKPIs([
      { label: "Exp Round-Trip Work", value: `+${fmt(sl.round_trip_exp_work, 3)}`, sub: `Perm loop=${fmtSci(sl.round_trip_perm_work)} · Bochner min=${fmt(sl.bochner_min_eigenvalue, 3)}` },
      { label: "Non-PD Manipulation", value: fmt(sl.manipulation_round_trip_work, 3), sub: `Min eig=${fmt(sl.non_pd_kernel_min_eig, 3)} · Arbitrage=${sl.non_pd_manipulation_witnessed}` },
      { label: "Optimal vs TWAP", value: fmt(lq.optimal_cost, 2), sub: `TWAP=${fmt(lq.twap_cost, 2)} · Saved=${fmt(lq.optimal_savings, 2)} (${fmt(data.twap_savings_pct * 100, 2)}%)` },
      { label: "Urgency kappa", value: fmt(lq.urgency_kappa, 3), sub: `Euler-Lagrange err=${fmtSci(lq.euler_lagrange_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Almgren-Chriss Optimal sinh Trajectory vs Linear TWAP Liquidation", "klimax::price_impact_second_law",
        renderLineSVG(lq.t_grid, [
          { ys: lq.optimal_inventory, color: "--accent-forest" },
          { ys: lq.twap_inventory, color: "--accent-warm" },
        ], { ymin: 0, ymax: 10.5, xLabel: "Time t in [0, T] (Green=Optimal, Orange=TWAP)" }),
        `<span class="badge ok">Financial Second Law Certified: ${data.execution_thermo_certified}</span>`),
      cardHTML("Round-Trip Dissipated Execution Work Across Decay Rate rho", "economics::financial_second_law_impact",
        renderLineSVG(sl.rho_sweep, [{ ys: sl.dissipated_work_sweep, color: "--accent" }],
          { ymin: 0, vline: sl.decay_rho, xLabel: "Transient Impact Decay rho (Dashed = Active)" }),
        `<span>Every Bochner exponential kernel obeys W_diss > 0; non-PD kernels leak W = ${fmt(sl.manipulation_round_trip_work, 2)}.</span>`),
    ].join("");
  } else if (room === "hypercity") {
    const gm = data.geometry;
    renderKPIs([
      { label: "H^2 Tree Distortion", value: fmt(gm.tree_embedding_distortion_h2, 4), sub: `vs Flat R^2=${fmt(gm.tree_embedding_distortion_e2, 4)} (${fmt(gm.distortion_improvement_ratio, 2)}x better)` },
      { label: "Distortion Saved", value: `${fmt(data.distortion_reduction_pct * 100, 1)}%`, sub: `Exact Sarkar cone embedding on 7-city tree` },
      { label: "Gauss-Bonnet Area", value: fmt(gm.gauss_bonnet_area, 4), sub: `Angle sum=${fmt(gm.triangle_angle_sum, 4)} < pi (K = -1)` },
      { label: "SU(1,1) Mobius Err", value: fmtSci(gm.mobius_isometry_err), sub: `Polar vs Poincare err=${fmtSci(gm.polar_vs_poincare_err)}` },
    ]);
    grid.innerHTML = [
      cardHTML("Sarkar H^2 Urban Hierarchy Tree Distortion vs Radial Shell Scale r", "ploke::hyperbolic_city_embedding",
        renderLineSVG(gm.radius_sweep, [{ ys: gm.h2_distortion_sweep, color: "--accent-forest" }],
          { ymin: 1.0, xLabel: "Hyperbolic Shell Step r (Approaches Ideal 1.0)" }),
        `<span class="badge ok">Hyperbolic Hierarchy Certified: ${data.intercity_hyperbolic_certified}</span>`),
      cardHTML("Hyperbolic H^2 vs Flat Euclidean R^2 Crowding & Gauss-Bonnet Defect", "urban::hyperbolic_intercity_hierarchy",
        renderBarSVG(["H2 Dist", "E2 Dist", "Improv x", "Angle Sum", "GB Area"],
          [gm.tree_embedding_distortion_h2, gm.tree_embedding_distortion_e2, gm.distortion_improvement_ratio, gm.triangle_angle_sum, gm.gauss_bonnet_area],
          3.8, "--accent"),
        `<span>Negative curvature provides exponential space for city hierarchies without Euclidean crowding.</span>`),
    ].join("");
  } else if (room === "bopgraph") {
    const bo = data.bop_imbalances, hg = data.syndicate_hypergraph;
    renderKPIs([
      { label: "BoP Margin 1 - rho", value: fmt(bo.stability_margin, 4), sub: `rho(A)=${fmt(bo.spectral_radius, 4)} · Consol rho=${fmt(bo.consolidated_radius, 3)}` },
      { label: "Neumann SIRI", value: fmt(bo.neumann_amplification, 3), sub: `Exact (1-rho)^-1 · Inv err=${fmtSci(bo.neumann_series_err)}` },
      { label: "Hypergraph Fiedler", value: fmt(hg.fiedler_lambda2, 4), sub: `lambda_0=${fmtSci(hg.lambda_0)} · Trace=${fmt(hg.trace_L, 3)}` },
      { label: "Cheeger Conductance", value: fmt(hg.cheeger_conductance, 4), sub: `lam2/2 <= h <= sqrt(2*lam2): ${hg.cheeger_inequality_holds}` },
    ]);
    grid.innerHTML = [
      cardHTML("Critical Slowing Down: BoP Neumann Amplification SIRI = (1 - rho)^-1", "phainein::hypergraph_spectral_stability",
        renderLineSVG(bo.alpha_sweep, [{ ys: bo.siri_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: bo.coupling_alpha, xLabel: "BoP Coupling rho(A) (Dashed = Active)" }),
        `<span class="badge ok">Systemic Spectral Certified: ${data.systemic_spectral_certified}</span>`),
      cardHTML("Normalized Syndication Hypergraph Fiedler Gap lambda_2(w_bridge)", "economics::bop_hypergraph_systemic_risk",
        renderLineSVG(hg.w_bridge_sweep, [{ ys: hg.fiedler_sweep, color: "--accent-forest" }],
          { ymin: 0, vline: hg.bridge_weight, xLabel: "Cross-Bloc Hyperedge Bridge Weight" }),
        `<span>Hypergraph Fiedler gap tracks inter-syndicate liquidity shock transmission cleanly.</span>`),
    ].join("");
  } else if (room === "rochet") {
    const rz = data.rochet_zoning;
    renderKPIs([
      { label: "Efficient Min Cycle", value: `+${fmt(rz.eff_min_cycle, 2)}`, sub: `Cyclically monotone=${rz.eff_cyclically_monotone} · Regret=${fmtSci(rz.eff_max_ic_regret)}` },
      { label: "Twisted Min Cycle", value: fmt(rz.twist_min_cycle, 2), sub: `Twist alpha=${fmt(rz.twist_param_alpha, 2)} · Impl=${rz.twist_cyclically_monotone}` },
      { label: "DSIC Payments", value: `[${fmt(rz.eff_payments[0], 0)}, ${fmt(rz.eff_payments[1], 0)}, ${fmt(rz.eff_payments[2], 0)}]`, sub: `Utilities=[${fmt(rz.eff_utilities[0], 0)}, ${fmt(rz.eff_utilities[1], 0)}, ${fmt(rz.eff_utilities[2], 0)}]` },
      { label: "Twist IC Regret", value: fmt(rz.twist_max_ic_regret, 3), sub: `Rochet certified=${data.zoning_mechanism_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Rochet Phase Transition: Min Directed Cycle Weight vs Twist alpha", "hermeneia::rochet_cyclical_monotonicity",
        renderLineSVG(rz.twist_sweep, [{ ys: rz.min_cycle_sweep, color: "--accent-warm" }],
          { vline: 0.50, xLabel: "Allocation Twist alpha (Dashed = Transition 0.50)" }),
        `<span class="badge ok">Rochet Theorem Certified: ${data.zoning_mechanism_certified}</span>`),
      cardHTML("Efficient Tropical DSIC Payments & Agent Utilities vs Obstruction", "urban::multidimensional_zoning_mechanisms",
        renderBarSVG(["Eff Cyc", "Pay t1", "Util t1", "Util t2", "|Tw Cyc|"],
          [rz.eff_min_cycle, rz.eff_payments[1], rz.eff_utilities[1], rz.eff_utilities[2], Math.abs(rz.twist_min_cycle)],
          9.5, "--accent-forest"),
        `<span>Zero negative cycles guarantee exact min-plus Bellman-Ford DSIC zoning transfers.</span>`),
    ].join("");
  } else if (room === "hodgemob") {
    const pre = data.pre_shock, post = data.post_shock;
    renderKPIs([
      { label: "CBD Potential phi_0", value: `${fmt(pre.potentials[0], 2)} -> ${fmt(post.potentials[0], 2)}`, sub: `Var flattening ratio = ${fmt(data.potential_flattening_ratio, 3)}` },
      { label: "Gradient vs Curl Shift", value: `${fmt(pre.curl_fraction * 100, 1)}% -> ${fmt(post.curl_fraction * 100, 1)}%`, sub: `Curl gain = +${fmt(data.curl_share_increase * 100, 1)}pp` },
      { label: "Parseval & Ortho Err", value: fmtSci(pre.parseval_err + pre.orthogonality_err), sub: `Div-free curl err = ${fmtSci(pre.div_free_curl_err)}` },
      { label: "Max Triangle Curl", value: fmt(pre.max_triangle_curl, 2), sub: `Shift certified = ${data.mobility_landscape_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Hodge Gradient vs Circular Curl Share Across Telework Shock", "ploke::hodge_potential_mobility",
        renderLineSVG(data.telework_sweep, [
          { ys: data.grad_frac_sweep, color: "--accent" },
          { ys: data.curl_frac_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.0, xLabel: "Telework Shock Intensity (Blue=Grad, Orange=Curl)" }),
        `<span class="badge ok">Mobility Landscape Certified: ${data.mobility_landscape_certified}</span>`),
      cardHTML("Pre-Shock vs Post-Shock Hodge Energy & District Potential", "urban::tokyo_hodge_mobility_landscapes",
        renderBarSVG(["Pre Grad%", "Pre Curl%", "Post Grad%", "Post Curl%", "Var Ratio"],
          [pre.gradient_fraction, pre.curl_fraction, post.gradient_fraction, post.curl_fraction, data.potential_flattening_ratio],
          1.1, "--accent-forest"),
        `<span>Complete-graph Poisson potential phi_i = -div(F)_i/n extracts monocentric flattening exactly.</span>`),
    ].join("");
  } else if (room === "onsager") {
    const tr = data.transport;
    renderKPIs([
      { label: "Prigogine Min-EP", value: fmt(tr.prigogine_sigma_min, 3), sub: `Off-eq=${fmt(tr.off_eq_sigma, 2)} · Saved ${fmt(data.entropy_reduction_pct * 100, 2)}%` },
      { label: "Stationary Force X2*", value: fmt(tr.prigogine_x2_star, 3), sub: `Flux J2(X2*)=${fmtSci(tr.prigogine_j2_at_star)}` },
      { label: "Sylvester Det L", value: fmt(tr.sylvester_det, 3), sub: `Prigogine sq err=${fmtSci(tr.prigogine_excess_err)}` },
      { label: "Casimir Hall Err", value: fmtSci(tr.casimir_dissipation_err), sub: `Hall shift=${fmt(tr.casimir_cross_flux_shift, 2)} (dissipationless)` },
    ]);
    grid.innerHTML = [
      cardHTML("Prigogine Minimum Entropy Production Bowl sigma(X1, X2)", "klimax::fluctuation_dissipation_onsager",
        renderLineSVG(tr.x2_sweep, [{ ys: tr.sigma_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: tr.prigogine_x2_star, xLabel: "Free Secondary Force X2 (Dashed = X2* where J2=0)" }),
        `<span class="badge ok">Onsager-Prigogine Certified: ${data.macro_onsager_certified}</span>`),
      cardHTML("Onsager Conductance, Prigogine Minimum & Off-Equilibrium Dissipation", "economics::onsager_macro_reciprocity",
        renderBarSVG(["Det L", "Min EP", "Off-Eq EP", "Hall Shift", "|X2*|"],
          [tr.sylvester_det, tr.prigogine_sigma_min, tr.off_eq_sigma, tr.casimir_cross_flux_shift, Math.abs(tr.prigogine_x2_star)],
          null, "--accent"),
        `<span>Antisymmetric Casimir Hall coupling redirects cross-fluxes with exact zero entropy production.</span>`),
    ].join("");
  } else if (room === "ftap") {
    const mk = data.market;
    renderKPIs([
      { label: "FTAP II Unique Call", value: fmt(mk.complete_call_price, 4), sub: `q=${fmt(mk.rn_prob_q, 4)} · Repl err=${fmtSci(mk.replication_err)}` },
      { label: "Incomplete Bid-Ask", value: `[${fmt(mk.incomplete_call_inf, 3)}, ${fmt(mk.incomplete_call_sup, 3)}]`, sub: `Width = ${fmt(mk.incomplete_bid_ask_width, 4)}` },
      { label: "Doob Stopping E[M]", value: fmtSci(mk.doob_optional_stopping_err), sub: `Exact E[M(min(tau, 4))] = 0 across all 16 paths` },
      { label: "FTAP I Arbitrage", value: `+${fmt(mk.arbitrage_profit_witness, 2)}`, sub: `Riskless profit when R > u · Cert=${data.asset_pricing_certified}` },
    ]);
    grid.innerHTML = [
      cardHTML("Incomplete Trinomial No-Arbitrage Call Price Band vs q_m", "phainein::martingale_doob_optional",
        renderLineSVG(mk.qm_sweep, [{ ys: mk.incomplete_price_sweep, color: "--accent-forest" }],
          { ymin: 0, xLabel: "Middle-State Risk-Neutral Weight q_m" }),
        `<span class="badge ok">FTAP & Doob Certified: ${data.asset_pricing_certified}</span>`),
      cardHTML("Complete FTAP II Call vs Incomplete Super/Sub-Replication Bounds", "economics::martingale_pricing_ftap",
        renderBarSVG(["RN Prob q", "Comp Call", "Inc Inf", "Inc Sup", "Band Width"],
          [mk.rn_prob_q, mk.complete_call_price, mk.incomplete_call_inf, mk.incomplete_call_sup, mk.incomplete_bid_ask_width],
          0.65, "--accent"),
        `<span>Complete market pins down a unique price; incomplete trinomial market spans exact interval.</span>`),
    ].join("");
  } else if (room === "nucleolus") {
    const cg = data.game;
    renderKPIs([
      { label: "Shapley Allocation", value: `[${fmt(cg.shapley[0], 2)}, ${fmt(cg.shapley[1], 2)}, ${fmt(cg.shapley[2], 2)}]`, sub: `In Core=${cg.shapley_in_core} · Max ex=${fmt(cg.shapley_max_excess, 3)}` },
      { label: "Schmeidler Nucleolus", value: `[${fmt(cg.nucleolus[0], 2)}, ${fmt(cg.nucleolus[1], 2)}, ${fmt(cg.nucleolus[2], 2)}]`, sub: `In Core=${cg.nucleolus_in_core} · Minimax=${fmt(cg.nucleolus_max_excess, 3)}` },
      { label: "Nucleolus Fair Gain", value: `+${fmt(data.nucleolus_fairness_gain, 3)}`, sub: `Tighter worst-case coalition safety margin` },
      { label: "Empty Core Deficit", value: `+${fmt(cg.empty_core_bondareva_deficit, 2)}`, sub: `3-player majority game violates Bondareva-Shapley` },
    ]);
    grid.innerHTML = [
      cardHTML("Worst-Case Coalition Core Margin: Nucleolus vs Shapley Across v(N)", "hermeneia::shapley_core_nucleolus",
        renderLineSVG(cg.synergy_sweep, [
          { ys: cg.nucleolus_margin_sweep, color: "--accent-forest" },
          { ys: cg.shapley_margin_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Grand Coalition Surplus v(N) (Green=Nucleolus)" }),
        `<span class="badge ok">Cooperative Duality Certified: ${data.municipal_sharing_certified}</span>`),
      cardHTML("Shapley Value vs Schmeidler Nucleolus Municipal Allocations", "urban::cooperative_infrastructure_cost_sharing",
        renderBarSVG(["Shap M0", "Nuc M0", "Shap M1", "Nuc M1", "Shap M2", "Nuc M2"],
          [cg.shapley[0], cg.nucleolus[0], cg.shapley[1], cg.nucleolus[1], cg.shapley[2], cg.nucleolus[2]],
          null, "--accent-forest"),
        `<span>Nucleolus strictly improves worst-case coalition fairness from ${fmt(-cg.shapley_max_excess, 3)} to ${fmt(-cg.nucleolus_max_excess, 3)}.</span>`),
    ].join("");
  } else if (room === "relay") {
    const rl = data.relay;
    kpi.innerHTML = [
      kpiHTML("Idle Power Saved", `${fmt(rl.idle_power_savings * 100, 2)}%`, `Idle frac = ${fmt(rl.idle_power_fraction, 4)}`),
      kpiHTML("Relay Gain G(g,p)", fmt(rl.relay_complexity_gain, 4), `Peak @ p*=${fmt(rl.optimal_p_resorb, 3)}: ${fmt(rl.optimal_complexity_gain, 4)}`),
      kpiHTML("Retention (1-p)", fmt(rl.retention_fidelity, 3), `Bond [3,30] kBT: ${rl.bond_corridor_valid}`),
      kpiHTML("3-Phase Ablation", rl.two_phase_ablation_impossible ? "IMPOSSIBLE" : "OPEN", `Full=${fmt(rl.full_three_phase_capacity, 1)} vs 0`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Snowflake Trap (p=0) vs Optimal Corridor vs Tar Collapse (p=1)", "klimax::stabilizer_dissipative_relay",
        renderLineSVG(rl.p_sweep, [
          { ys: rl.gain_sweep, color: "--accent-forest" },
          { ys: rl.retention_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Resorption p (Green=Relay Gain, Warm=Retention)" }),
        `<span class="badge ok">Relay Certified: ${data.relay_infrastructure_certified}</span>`),
      cardHTML("Three-Phase Inverse Compiler vs Two-Phase Ablations", "urban::pulsed_adaptive_infrastructure",
        renderBarSVG(["Full 3-Ph", "-Escape", "-Ratchet", "-Filter"],
          [rl.full_three_phase_capacity, rl.ablate_escape_capacity, rl.ablate_ratchet_capacity, rl.ablate_filter_capacity],
          14.0, "--accent-forest"),
        `<span>Efficiency ratio = ${fmt(data.adaptive_efficiency_index * 100, 2)}% of exact cubic optimum.</span>`),
    ].join("");
  } else if (room === "embodied") {
    const pa = data.participation;
    kpi.innerHTML = [
      kpiHTML("Full P1-P4 / GA", `${fmt(pa.frontier_escape_ratio, 2)}x`, `Full=${fmt(pa.full_complexity, 2)} vs GA=${fmt(pa.ga_complexity, 2)}`),
      kpiHTML("Topological Betti", `${fmt(pa.full_betti, 0)} vs ${fmt(pa.ga_betti, 0)}`, "Surgery vs GA freeze"),
      kpiHTML("Polling Saved", fmt(pa.polling_savings_vs_ga, 1), `Full=0.0 vs GA=${fmt(pa.ga_polling, 1)}`),
      kpiHTML("RH Closure (-P3)", fmt(pa.ablate_p3_complexity, 2), `Leak = ${fmt(pa.ablate_p3_rh_leak, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Co-Optimization Frontier Escape: Full P1-P4 vs -P4 vs GA", "hermeneia::embodied_participation_interfaces",
        renderLineSVG(pa.cycle_axis, [
          { ys: pa.full_trajectory, color: "--accent-forest" },
          { ys: pa.no_p4_trajectory, color: "--accent-warm" },
          { ys: pa.ga_trajectory, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Cycle T (Green=P1-P4, Warm=-P4, Rose=GA)" }),
        `<span class="badge ok">Embodied Certified: ${data.embodied_markets_certified}</span>`),
      cardHTML("Four-Way Single-Interface Ablation Hierarchy", "economics::embodied_market_participation",
        renderBarSVG(["Full", "-P4", "-P1", "GA", "-P2", "-P3"],
          [pa.full_complexity, pa.ablate_p4_complexity, pa.ablate_p1_complexity, pa.ga_complexity, pa.ablate_p2_complexity, pa.ablate_p3_complexity],
          null, "--accent-forest"),
        `<span>Removing P3 triggers Physical Reward Hacking collapse (${fmt(pa.ablate_p3_complexity, 2)}).</span>`),
    ].join("");
  } else if (room === "cotrans") {
    const df = data.dual_field;
    kpi.innerHTML = [
      kpiHTML("Sign Reversal dQ", fmt(df.delta_q_rescue, 4), `Repress=${fmt(df.delta_q_repress, 4)}`),
      kpiHTML("Plaquette Affinity", fmt(df.plaquette_affinity, 4), `TUR Q = ${fmt(df.tur_product, 3)} >= 2`),
      kpiHTML("Hodge Parseval Err", fmtSci(df.hodge_parseval_err), `Grad=${fmt(df.hodge_grad_energy, 1)}, Curl=${fmt(df.hodge_curl_energy, 1)}`),
      kpiHTML("Obstructions I & II", `${fmt(df.braid_commutator_frobenius_sq, 1)} / ${fmt(df.soft_clip_erasure_bits, 1)}b`, "Braid ||[TU,TA]||^2 / Erasure"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Sign-Reversal Phase Transition dQ(alpha_r)", "ploke::cotranscriptional_dual_field",
        renderLineSVG(df.alpha_sweep, [
          { ys: df.delta_q_sweep, color: "--accent-forest" },
          { ys: df.alpha_sweep.map(() => 0.0), color: "--accent-rose" },
        ], { xLabel: "Rescue Boost alpha_r (Crosses 0: Repression -> Rescue)" }),
        `<span class="badge ok">Dual-Field Certified: ${data.dual_zoning_certified}</span>`),
      cardHTML("Initiation 2-Complex Hodge Energy Split & Drive Commitment", "urban::cotranscriptional_code_zoning",
        renderBarSVG(["Grad E", "Curl E", "10*q(lo)", "10*q(hi)"],
          [df.hodge_grad_energy, df.hodge_curl_energy, 10 * df.q_low_drive, 10 * df.q_high_drive],
          null, "--accent-warm"),
        `<span>q(low)=${fmt(df.q_low_drive, 4)} vs q(high)=${fmt(df.q_high_drive, 4)}; TUR=${fmt(df.tur_product, 3)}.</span>`),
    ].join("");
  } else if (room === "metapop") {
    const ar = data.arena;
    kpi.innerHTML = [
      kpiHTML("Coupling Window", `[${fmt(ar.d_min, 2)}, ${fmt(ar.d_max, 2)}]`, `Inside: ${ar.inside_coupling_window}`),
      kpiHTML("Joint Generativity", fmt(ar.joint_generativity_score, 4), `Opt D* = ${fmt(ar.optimal_d_midpoint, 4)}`),
      kpiHTML("Damkohler Lock", fmt(ar.damkohler_lock, 2), `SNR = ${fmt(ar.catalytic_snr, 2)} >= 3.0`),
      kpiHTML("Kinetic Criteria", ar.all_kinetic_criteria_met ? "ALL 3 MET" : "VIOLATED", "Da>1, SNR>=3, tau order"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Metapopulation Persistence, Diversity & Sweet-Spot Window", "phainein::metapopulation_coupling_window",
        renderLineSVG(ar.d_sweep, [
          { ys: ar.persistence_sweep, color: "--accent-warm" },
          { ys: ar.diversity_sweep, color: "--accent-rose" },
          { ys: ar.joint_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Coupling D_edge (Green=Joint, Warm=Persist, Rose=Divers)" }),
        `<span class="badge ok">Arena Certified: ${data.innovation_arenas_certified}</span>`),
      cardHTML("Current Arena Scores & Kinetic Lock Ratios", "economics::metapopulation_innovation_arenas",
        renderBarSVG(["Persist", "Divers", "Joint", "Da/3", "SNR/4"],
          [ar.persistence_score, ar.niche_diversity_score, ar.joint_generativity_score, ar.damkohler_lock / 3.0, ar.catalytic_snr / 4.0],
          1.25, "--accent-forest"),
        `<span>Window width = ${fmt(ar.window_width, 3)}; geometric optimum D* = sqrt(D_min*D_max) = ${fmt(ar.optimal_d_midpoint, 4)}.</span>`),
    ].join("");
  } else if (room === "alignmd") {
    const m = data.mechanism;
    kpi.innerHTML = [
      kpiHTML("One-Sided IC Regret", fmtSci(m.max_one_sided_ic_regret), `Counterfeit blocked: ${m.counterfeiting_blocked}`),
      kpiHTML("Naive Sandbag Regret", fmt(m.naive_sandbagging_regret, 3), `Info rent = ${fmt(m.sandbagging_info_rent, 2)}`),
      kpiHTML("Principal Surplus", fmt(m.principal_net_surplus, 3), `Pooling = ${fmt(m.pooling_surplus, 2)}`),
      kpiHTML("Surplus Gain", `+${fmt(m.surplus_gain_over_pooling, 3)}`, `Nested CM: ${m.nested_cyclical_monotone}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Principal Surplus & Sandbagging Info Rent vs Capability Cost cH", "hermeneia::alignment_capability_mechanism",
        renderLineSVG(m.cH_sweep, [
          { ys: m.principal_surplus_sweep, color: "--accent-forest" },
          { ys: m.info_rent_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Execution Cost cH (Green=Principal Surplus, Rose=Info Rent)" }),
        `<span class="badge ok">Alignment Mechanism Certified: ${data.alignment_market_certified}</span>`),
      cardHTML("Optimal Payments (-t_i) & Agent Utilities by Type", "economics::ai_alignment_incentive_markets",
        renderBarSVG(["p0", "p1", "p2", "p3", "u3"],
          [-m.opt_transfers[0], -m.opt_transfers[1], -m.opt_transfers[2], -m.opt_transfers[3], m.opt_utilities[3]],
          null, "--accent-warm"),
        `<span>Optimal transfers = (${m.opt_transfers.map((x) => fmt(x, 2)).join(", ")}); exact 0.0 IC regret.</span>`),
    ].join("");
  } else if (room === "leakage") {
    const l = data.leakage;
    kpi.innerHTML = [
      kpiHTML("Myerson LP Rev", fmt(l.myerson_lp_revenue, 4), `Lift vs Vickrey = +${fmt(l.reserve_lift_over_vickrey, 4)}`),
      kpiHTML("Vickrey LP Rev", fmt(l.vickrey_revenue, 4), `Leakage invariant: ${l.vickrey_leakage_invariant}`),
      kpiHTML("Eavesdropped FPA", fmt(l.fpa_revenue, 4), `Loss = ${fmt(l.leakage_revenue_loss_fpa, 4)}`),
      kpiHTML("FPA Efficiency", `${fmt(l.fpa_efficiency * 100, 1)}%`, `Vickrey = 100.0%`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Auction Revenue vs Network Eavesdropping Probability lambda", "phainein::leakage_proof_mechanisms",
        renderLineSVG(l.lambda_sweep, [
          { ys: l.myerson_rev_sweep, color: "--accent-forest" },
          { ys: l.vickrey_rev_sweep, color: "--accent-warm" },
          { ys: l.fpa_rev_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Leakage lambda (Green=Myerson LP, Warm=Vickrey, Rose=FPA)" }),
        `<span class="badge ok">Leakage-Proof Certified: ${data.leakage_auction_certified}</span>`),
      cardHTML("Mechanism Revenue & Efficiency Comparison", "economics::information_leakage_auctions",
        renderBarSVG(["Myerson", "Vickrey", "FPA", "FPA Eff"],
          [l.myerson_lp_revenue, l.vickrey_revenue, l.fpa_revenue, l.fpa_efficiency],
          1.1, "--accent-forest"),
        `<span>Dominant-strategy Vickrey & Myerson reserve stay completely invariant to eavesdropping.</span>`),
    ].join("");
  } else if (room === "wealthcond") {
    const c = data.condensation;
    kpi.innerHTML = [
      kpiHTML("Pareto Exponent", fmt(c.pareto_alpha, 3), `Gini = ${fmt(c.pareto_gini, 4)}`),
      kpiHTML("Condensed Share", `${fmt(c.condensed_share * 100, 1)}%`, `Prevented: ${c.condensation_prevented}`),
      kpiHTML("Subcritical Share", `${fmt(c.subcritical_condensed_share * 100, 1)}%`, "At tau = zeta / 2"),
      kpiHTML("Wealth Conserv Err", fmtSci(c.total_wealth_conservation_err), "4-agent exact step"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Pareto Gini & Oligarchic Condensation Phase Transition vs Tax tau", "klimax::nonequilibrium_wealth_condensation",
        renderLineSVG(c.tau_sweep, [
          { ys: c.gini_sweep, color: "--accent-warm" },
          { ys: c.condensed_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Linear Tax tau (Warm=Pareto Gini, Rose=Condensed Share Y2)" }),
        `<span class="badge ok">Wealth Condensation Certified: ${data.wealth_condensation_certified}</span>`),
      cardHTML("Key Condensation & Inequality Observables", "economics::yard_sale_wealth_condensation",
        renderBarSVG(["Alpha/3", "Gini", "Cond Y2", "Subcrit Y2"],
          [c.pareto_alpha / 3.0, c.pareto_gini, c.condensed_share, c.subcritical_condensed_share],
          1.15, "--accent-rose"),
        `<span>Crossing tau >= zeta annihilates oligarchic condensation while lowering Gini smoothly.</span>`),
    ].join("");
  } else if (room === "lagrmob") {
    const mc = data.mechanics;
    kpi.innerHTML = [
      kpiHTML("First Law Err", fmtSci(mc.first_law_conservation_err), `E0 = ${fmt(mc.init_energy_E0, 2)}`),
      kpiHTML("Damping Ratio", fmt(mc.damping_ratio_zeta, 3), `gamma_c = ${fmt(mc.critical_gamma, 2)}`),
      kpiHTML("Final Entropy S", fmt(mc.final_entropy, 4), `Asymptotic = ${fmt(mc.asymptotic_entropy_dS, 2)}`),
      kpiHTML("Second Law dS>=0", mc.second_law_monotone ? "MONOTONE" : "FAIL", `q(4) = ${fmt(mc.final_q, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("First Law Conservation: Mechanical E(t) vs Dissipated Heat T*S(t)", "ploke::lagrangian_dAlembert_mobility",
        renderLineSVG(mc.time_axis, [
          { ys: mc.energy_trajectory, color: "--accent-warm" },
          { ys: mc.entropy_heat_trajectory, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Time t (Warm=Mechanical E(t), Green=Heat T*S(t))" }),
        `<span class="badge ok">Lagrange-d'Alembert Certified: ${data.lagrangian_mobility_certified}</span>`),
      cardHTML("Population Coordinate Relaxation q(t)", "urban::lagrangian_population_redistribution",
        renderLineSVG(mc.time_axis, [
          { ys: mc.q_trajectory, color: "--accent-rose" },
        ], { xLabel: "Time t (Urban Displacement Coordinate q(t))" }),
        `<span>Critical damping gamma_c = ${fmt(mc.critical_gamma, 2)}; total E(t)+T*S(t) = ${fmt(mc.init_energy_E0, 2)}.</span>`),
    ].join("");
  } else if (room === "uot") {
    const u = data.uot;
    kpi.innerHTML = [
      kpiHTML("Transported Mass", fmt(u.transported_mass, 4), `Src=${fmt(u.total_mass_a, 1)} -> Dst=${fmt(u.total_mass_b, 1)}`),
      kpiHTML("Primal-Dual Gap", fmtSci(u.duality_gap), `Primal = ${fmt(u.primal_cost, 3)}`),
      kpiHTML("KKT Residual", fmtSci(u.kkt_marginal_residual), "Marginal potentials"),
      kpiHTML("Diag Hellinger", fmt(u.exact_diag_plan, 4), `Geom mean = ${fmt(u.exact_hellinger_geom_mean, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Transported Mass vs Marginal KL Penalty tau", "klimax::unbalanced_sinkhorn_hellinger",
        renderLineSVG(u.tau_sweep, [
          { ys: u.mass_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Marginal Relaxation tau_KL (Growing Metro Mass)" }),
        `<span class="badge ok">Unbalanced OT Certified: ${data.unbalanced_migration_certified}</span>`),
      cardHTML("Origin, Transported, Destination & Hellinger Masses", "urban::unbalanced_migration_transport",
        renderBarSVG(["Origin a", "Plan Pi", "Target b", "Diag 1x1", "Geom Mean"],
          [u.total_mass_a, u.transported_mass, u.total_mass_b, u.exact_diag_plan, u.exact_hellinger_geom_mean],
          null, "--accent-warm"),
        `<span>Exact Fenchel dual = ${fmt(u.dual_value, 4)} matches primal to ${fmtSci(u.duality_gap)}.</span>`),
    ].join("");
  } else if (room === "urbscale") {
    const s = data.scaling;
    kpi.innerHTML = [
      kpiHTML("Cross-Section OLS", fmt(s.beta_cross_ols, 3), s.spurious_superlinear_paradox ? "SPURIOUS > 1" : "Regular"),
      kpiHTML("Longitudinal FE", fmt(s.beta_long_fe, 3), `Recovery err = ${fmtSci(s.fe_recovery_err)}`),
      kpiHTML("Ergodicity Bias", fmt(s.ergodicity_bias, 3), `Cov/Var = ${fmt(s.cov_var_ratio, 3)}`),
      kpiHTML("Bias Identity Err", fmtSci(s.bias_identity_err), "Exact panel decomposition"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Cross-Sectional OLS vs Longitudinal FE Across Confounding gamma", "phainein::longitudinal_urban_scaling",
        renderLineSVG(s.gamma_sweep, [
          { ys: s.beta_cross_sweep, color: "--accent-rose" },
          { ys: s.beta_fe_sweep, color: "--accent-forest" },
        ], { xLabel: "Endowment Confound gamma (Rose=Cross OLS, Green=True FE)" }),
        `<span class="badge ok">Scaling Audit Certified: ${data.temporal_scaling_certified}</span>`),
      cardHTML("Scaling Exponent Decomposition", "urban::temporal_vs_cross_sectional_scaling",
        renderBarSVG(["True FE", "Cross OLS", "Bias (5x)"],
          [s.beta_long_fe, s.beta_cross_ols, Math.abs(s.ergodicity_bias) * 5.0],
          1.5, "--accent-rose"),
        `<span>Spurious superlinearity paradox = ${s.spurious_superlinear_paradox} (beta_long vs beta_cross).</span>`),
    ].join("");
  } else if (room === "fenchel") {
    const d = data.duality;
    kpi.innerHTML = [
      kpiHTML("Primal / Dual Opt", `${fmt(d.primal_opt, 3)} / ${fmt(d.dual_opt, 3)}`, `Gap = ${fmtSci(d.duality_gap)}`),
      kpiHTML("Clearing x*", `(${fmt(d.x_star[0], 2)}, ${fmt(d.x_star[1], 2)})`, `y** = (${fmt(d.y_dual_star[0], 2)}, ${fmt(d.y_dual_star[1], 2)})`),
      kpiHTML("Fenchel-Young Err", fmtSci(d.fenchel_young_err_f + d.fenchel_young_err_g), "Exact subdifferential"),
      kpiHTML("Biconjugate f**=f", fmtSci(d.biconjugate_involution_err), `Monoidal err = ${fmtSci(d.lax_monoidal_additivity_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Strong Duality: Primal & Dual Clearing Value Across Stiffness kappa", "hermeneia::categorical_convex_duality",
        renderLineSVG(d.kappa_sweep, [
          { ys: d.primal_sweep, color: "--accent-forest" },
          { ys: d.dual_sweep, color: "--accent-warm" },
        ], { xLabel: "Clearing Stiffness kappa (Exact Coincidence Primal == Dual)" }),
        `<span class="badge ok">Strong Duality Certified: ${data.market_clearing_certified}</span>`),
      cardHTML("Primal Equilibrium Quantities & Dual Price Magnitudes", "economics::fenchel_rockafellar_market_clearing",
        renderBarSVG(["x1*", "x2*", "|y1**|", "|y2**|", "Opt Val"],
          [d.x_star[0], d.x_star[1], Math.abs(d.y_dual_star[0]), Math.abs(d.y_dual_star[1]), Math.abs(d.primal_opt)],
          null, "--accent-forest"),
        `<span>Exact zero duality gap (${fmtSci(d.duality_gap)}) and lax-monoidal conjugate separability.</span>`),
    ].join("");
  } else if (room === "tours") {
    const t = data.tours;
    kpi.innerHTML = [
      kpiHTML("Heaps gamma = 1/zeta", fmt(t.heaps_gamma, 4), `Product err = ${fmtSci(t.zipf_heaps_product_err)}`),
      kpiHTML("Unique S(20)", fmt(t.expected_unique_n20, 2), `Sublinear S/n = ${fmt(t.sublinear_ratio_n20, 3)}`),
      kpiHTML("Experienced Seg.", fmt(t.experienced_segregation, 3), `Proximal wP = ${fmt(t.proximal_weight, 2)}`),
      kpiHTML("Distal Mixing Gain", fmt(t.distal_mixing_gain, 3), `Id err = ${fmtSci(t.mixing_identity_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Heaps Sublinear Unique Location Discovery S(n)", "ploke::tour_scaling_heaps_zipf",
        renderLineSVG(t.trip_n_axis, [
          { ys: t.unique_locations_curve, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Cumulative Trips n (Sublinear Discovery S(n))" }),
        `<span class="badge ok">Tour Scaling Certified: ${data.segregation_tours_certified}</span>`),
      cardHTML("Experienced Urban Segregation vs Distal Transit Share wD", "urban::proximal_distal_segregation_tours",
        renderLineSVG(t.distal_w_sweep, [
          { ys: t.segregation_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Distal Mobility Share wD (Lower = Higher Social Mixing)" }),
        `<span>Distal mixing reduces segregation by ${fmt(t.distal_mixing_gain, 3)} from home baseline 0.80.</span>`),
    ].join("");
  } else if (room === "dirsheaf") {
    const s = data.sheaf;
    kpi.innerHTML = [
      kpiHTML("Magnetic Gap l_min", fmt(s.lambda_min, 4), `Trivial = ${fmt(s.trivial_lambda_min, 4)}`),
      kpiHTML("Spectral Det", fmt(s.spectral_det, 4), `Trace = ${fmt(s.spectral_trace, 2)}`),
      kpiHTML("Rayleigh 8x8 Err", fmtSci(s.rayleigh_verification_err), "Realified Hermitian L"),
      kpiHTML("Oversmoothing", s.oversmoothing_prevented ? "PREVENTED" : "COLLAPSE", `l_max = ${fmt(s.lambda_max, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Magnetic Sheaf Spectral Gap & Determinant vs Phase Twist theta", "ploke::directed_sheaf_laplacian",
        renderLineSVG(s.theta_sweep, [
          { ys: s.lambda_min_sweep, color: "--accent-forest" },
          { ys: s.det_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Phase Twist theta (Green=Gap lambda_min, Warm=Det)" }),
        `<span class="badge ok">Directed Sheaf Certified: ${data.directed_sheaf_certified}</span>`),
      cardHTML("Bloch Eigenvalue Spectrum on C4 Directed Ring", "urban::directed_traffic_sheaf_forecast",
        renderBarSVG(["eig 0", "eig 1", "eig 2", "eig 3"], s.eigenvalues, 4.2, "--accent-forest"),
        `<span>Half-flux frustration peaks at theta = pi/4 with exact det(L) = 4.0 and gap 2 - sqrt(2).</span>`),
    ].join("");
  } else if (room === "pdmp") {
    const p = data.pdmp;
    kpi.innerHTML = [
      kpiHTML("Equilibrium p*", fmt(p.p_star, 4), `Spectral gap = ${fmt(p.spectral_gap, 2)}`),
      kpiHTML("Finite-N Var", fmtSci(p.finite_n_variance), `N*Var = ${fmt(p.scaled_fluctuation_const, 4)}`),
      kpiHTML("KL Contraction", fmt(p.kl_contraction_ratio, 4), `LSI holds: ${p.log_sobolev_decay_holds}`),
      kpiHTML("Chaos O(1/N)", p.chaos_scaling_exact ? "EXACT" : "ERR", `Bound = ${fmt(p.entropic_chaos_bound, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("PDMP Mean-Field Relaxation Trajectory p_+(t) -> p*", "klimax::pdmp_propagation_chaos",
        renderLineSVG(p.time_axis, [
          { ys: p.p_trajectory, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Time t (Right-Moving Evacuee Fraction)" }),
        `<span class="badge ok">PDMP Chaos Certified: ${data.crowd_evacuation_certified}</span>`),
      cardHTML("O(1/N) Finite-Population Variance Decay Across Crowd Size N", "urban::jump_process_crowd_evacuation",
        renderLineSVG(p.n_sweep, [
          { ys: p.var_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Crowd Size N (Exact 1/N Propagation-of-Chaos Decay)" }),
        `<span>KL decays from ${fmt(p.kl_t0, 4)} to ${fmt(p.kl_t1, 4)}; N*Var invariant = ${fmt(p.scaled_fluctuation_const, 4)}.</span>`),
    ].join("");
  } else if (room === "mot") {
    const m = data.mot;
    kpi.innerHTML = [
      kpiHTML("MOT Straddle Band", `[${fmt(m.straddle_mot_inf, 3)}, ${fmt(m.straddle_mot_sup, 3)}]`, `Width = ${fmt(m.straddle_band_width, 4)}`),
      kpiHTML("Variance Swap", fmt(m.variance_swap_exact, 4), `Invar err = ${fmtSci(m.variance_swap_invariance_err)}`),
      kpiHTML("Convex Order", m.convex_order_holds ? "HOLDS" : "FAIL", `Var(nu)=${fmt(m.var_nu, 2)} > ${fmt(m.var_mu, 1)}`),
      kpiHTML("Martingale Err", fmtSci(m.martingale_mean_err), `t_max = ${fmt(m.t_max, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Model-Free Straddle Price vs Invariant Variance Swap Along Coupling t", "phainein::martingale_optimal_transport",
        renderLineSVG(m.t_sweep, [
          { ys: m.varswap_sweep, color: "--accent-warm" },
          { ys: m.straddle_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Martingale Coupling Coordinate t (Warm=VarSwap, Green=Straddle)" }),
        `<span class="badge ok">MOT Bounds Certified: ${data.mot_bounds_certified}</span>`),
      cardHTML("MOT Bounds & Marginal Variance Structure", "economics::robust_option_mot_bounds",
        renderBarSVG(["Strad Inf", "Strad Sup", "Band W", "VarSwap", "Var(nu)"],
          [m.straddle_mot_inf, m.straddle_mot_sup, m.straddle_band_width, m.variance_swap_exact, m.var_nu],
          null, "--accent-forest"),
        `<span>All martingale couplings yield identical variance swap ${fmt(m.variance_swap_exact, 3)} while straddle spans [${fmt(m.straddle_mot_inf, 3)}, ${fmt(m.straddle_mot_sup, 3)}].</span>`),
    ].join("");
  } else if (room === "persuade") {
    const p = data.persuasion;
    kpi.innerHTML = [
      kpiHTML("Optimal cav(V)", fmt(p.optimal_cav_val, 4), `Gain vs full = +${fmt(p.persuasion_gain_over_full, 4)}`),
      kpiHTML("Full / No Discl.", `${fmt(p.full_disclosure_val, 2)} / ${fmt(p.no_disclosure_val, 2)}`, `Strictly better: ${p.strictly_improves_transparency}`),
      kpiHTML("Bayes Plaus. Err", fmtSci(p.bayes_plausibility_err), "Exact posterior split"),
      kpiHTML("Insolvent Pass", fmt(p.insolvent_pass_prob, 4), "Optimal pooling rate"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Kamenica-Gentzkow Concavification cav(V) vs Full & No Disclosure", "hermeneia::bayesian_persuasion_kamenica",
        renderLineSVG(p.mu_sweep, [
          { ys: p.cav_sweep, color: "--accent-forest" },
          { ys: p.full_sweep, color: "--accent-warm" },
          { ys: p.none_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Prior mu0 (Green=cav(V), Warm=Full, Rose=No Disclosure)" }),
        `<span class="badge ok">Persuasion Certified: ${data.stress_test_certified}</span>`),
      cardHTML("Disclosure Regimes & Strategic Pooling Rate", "economics::information_design_stress_tests",
        renderBarSVG(["No Discl", "Full", "Optimal", "Pool P(P|0)"],
          [p.no_disclosure_val, p.full_disclosure_val, p.optimal_cav_val, p.insolvent_pass_prob],
          1.1, "--accent-forest"),
        `<span>Optimal stress test lifts investment probability from ${fmt(p.full_disclosure_val, 3)} to ${fmt(p.optimal_cav_val, 3)}.</span>`),
    ].join("");
  } else if (room === "lcpnash") {
    const l = data.lcp;
    kpi.innerHTML = [
      kpiHTML("Nash Count / Index", `${fmt(l.nash_count, 0)} (Odd) / +${fmt(l.index_sum, 0)}`, "Lemke-Howson parity"),
      kpiHTML("Mixed Payoff", fmt(l.mixed_payoff_each, 4), `Total = ${fmt(l.mixed_total_welfare, 3)}`),
      kpiHTML("Mixed PoA", fmt(l.mixed_poa_ratio, 4), `Loss = ${fmt(l.coordination_loss, 3)}`),
      kpiHTML("LCP Comp. Err", fmtSci(l.lcp_complementarity_err), `Indiff err = ${fmtSci(l.indifference_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Mixed Price of Anarchy & Equilibrium Welfare vs Synergy s", "ploke::tropical_lcp_lemke",
        renderLineSVG(l.s_sweep, [
          { ys: l.poa_sweep, color: "--accent-rose" },
          { ys: l.mixed_welfare_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Standard Synergy s (Rose=PoA, Green=Mixed Welfare)" }),
        `<span class="badge ok">Bimatrix LCP Certified: ${data.nash_lcp_certified}</span>`),
      cardHTML("Pure vs Mixed Equilibrium Welfare & Coordination Loss", "economics::tropical_bimatrix_nash_equilibria",
        renderBarSVG(["Pure W", "Mixed W", "Coord Loss", "Mixed PoA"],
          [l.pure_total_welfare, l.mixed_total_welfare, l.coordination_loss, l.mixed_poa_ratio],
          null, "--accent-warm"),
        `<span>Exact topological degree (+1) + (+1) + (-1) = +1 across all 3 equilibria.</span>`),
    ].join("");
  } else if (room === "pontryagin") {
    const p = data.pontryagin;
    kpi.innerHTML = [
      kpiHTML("Saddle Eigenvalues", `${fmt(p.mu_stable, 2)} / +${fmt(p.mu_unstable, 2)}`, `Tr=${fmt(p.trace_M, 1)}, Det=${fmt(p.det_M, 1)}`),
      kpiHTML("Feedback lam*/k", fmt(p.saddle_feedback_slope, 3), `Eig err = ${fmtSci(p.saddle_eigen_residual)}`),
      kpiHTML("Turnpike k(2)", fmt(p.turnpike_k_t2, 4), "Stable manifold"),
      kpiHTML("Symplectic H0 Err", fmtSci(p.undiscounted_H_err), "Exact rho=0 invariant"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Stable Ramsey Turnpike vs 1% Off-Manifold Explosive Divergence", "klimax::symplectic_pontryagin_control",
        renderLineSVG(p.time_axis, [
          { ys: p.off_manifold_k_traj, color: "--accent-rose" },
          { ys: p.turnpike_k_traj, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Time t (Green=Stable Turnpike, Rose=Off-Manifold Instability)" }),
        `<span class="badge ok">Pontryagin Certified: ${data.ramsey_turnpike_certified}</span>`),
      cardHTML("Hamiltonian Spectrum & Feedback Structure", "economics::hamiltonian_ramsey_turnpike",
        renderBarSVG(["mu_+", "|mu_-|", "|lam*/k|", "|det M|"],
          [p.mu_unstable, Math.abs(p.mu_stable), Math.abs(p.saddle_feedback_slope), Math.abs(p.det_M)],
          null, "--accent-forest"),
        `<span>Trace equals discount rate rho=${fmt(p.trace_M, 2)}; stable feedback slope = ${fmt(p.saddle_feedback_slope, 3)}.</span>`),
    ].join("");
  } else if (room === "bottleneck") {
    const s = data.stability;
    kpi.innerHTML = [
      kpiHTML("Bottleneck d_B", fmt(s.exact_bottleneck_dist, 4), `||f-g||_inf = ${fmt(s.linf_perturbation, 2)}`),
      kpiHTML("Stability Ratio", fmt(s.stability_ratio, 4), `Tight: ${s.tight_bound_attained}`),
      kpiHTML("1-Wasserstein W1", fmt(s.exact_wasserstein1_dist, 4), "2-feature diagram"),
      kpiHTML("Total Persistence", fmt(s.perturbed_total_persistence, 3), `Base = ${fmt(s.base_total_persistence, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Bottleneck Distance d_B vs L_inf Stability Ceiling", "phainein::bottleneck_wasserstein_stability",
        renderLineSVG(s.eps_sweep, [
          { ys: s.linf_sweep, color: "--accent-rose" },
          { ys: s.bottleneck_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Noise eps (Rose=L_inf Upper Bound, Green=Exact d_B)" }),
        `<span class="badge ok">Bottleneck Stability Certified: ${data.resilience_stability_certified}</span>`),
      cardHTML("Persistence & Diagram Distances", "urban::persistent_network_resilience_bounds",
        renderBarSVG(["Base L1", "Pert L1", "W1", "d_B", "eps"],
          [s.base_total_persistence, s.perturbed_total_persistence, s.exact_wasserstein1_dist, s.exact_bottleneck_dist, s.linf_perturbation],
          null, "--accent-forest"),
        `<span>Exact stability bound d_B <= ||f-g||_inf saturates cleanly at diagonal cutoff 1.50.</span>`),
    ].join("");
  } else if (room === "coreauct") {
    const c = data.core_auction;
    kpi.innerHTML = [
      kpiHTML("Core vs VCG Rev", `${fmt(c.core_total_revenue, 2)} vs ${fmt(c.vcg_total_revenue, 2)}`, `Lift = +${fmt(c.core_revenue_lift, 2)}`),
      kpiHTML("VCG Core Deficit", fmt(c.vcg_core_blocking_deficit, 2), `VCG in Core: ${c.vcg_in_core}`),
      kpiHTML("Nearest-VCG Core", c.nearest_vcg_in_core ? "IN CORE" : "OUT", `Deficit = ${fmt(c.core_blocking_deficit, 2)}`),
      kpiHTML("Max Shading Bound", fmt(c.max_shading_incentive, 2), `VCG equal-v = ${fmt(c.vcg_collapse_at_equal_v, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Core-Selecting Revenue vs VCG Collapse Across Bundle Bid v_AB", "hermeneia::vickrey_combinatorial_core",
        renderLineSVG(c.vb_sweep, [
          { ys: c.core_rev_sweep, color: "--accent-forest" },
          { ys: c.vcg_rev_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Bundle Bid v_AB (Green=Core Revenue, Rose=VCG Revenue)" }),
        `<span class="badge ok">Core Auction Certified: ${data.land_core_certified}</span>`),
      cardHTML("Payment Comparison: Welfare, Core, VCG & Blocking Deficit", "urban::spectrum_land_core_auctions",
        renderBarSVG(["Welfare", "Core Rev", "VCG Rev", "Deficit", "Shade Bnd"],
          [c.efficient_welfare, c.core_total_revenue, c.vcg_total_revenue, c.vcg_core_blocking_deficit, c.max_shading_incentive],
          null, "--accent-warm"),
        `<span>Day-Milgrom nearest-VCG eliminates the ${fmt(c.vcg_core_blocking_deficit, 2)} blocking deficit cleanly.</span>`),
    ].join("");
  } else if (room === "fwescape") {
    const f = data.fw;
    kpi.innerHTML = [
      kpiHTML("Quasipotential V", fmt(f.quasipotential_V, 3), `Barrier = ${fmt(f.barrier_height, 3)}`),
      kpiHTML("Kramers Time tau", fmt(f.kramers_escape_time, 3), `Prefactor = ${fmt(f.kramers_prefactor, 4)}`),
      kpiHTML("Halving Log-Ratio", fmt(f.log_escape_halving_ratio, 3), `Err = ${fmtSci(f.arrhenius_slope_err)}`),
      kpiHTML("Instanton Action", f.instanton_action_exact ? "EXACT" : "ERR", `U''(1)=${fmt(f.well_curvature, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Arrhenius Linear Law: ln(tau) vs Inverse Noise Variance 1/eps^2", "klimax::freidlin_wentzell_quasipotential",
        renderLineSVG(f.inv_eps_sq_sweep, [
          { ys: f.log_tau_sweep, color: "--accent-rose" },
        ], { xLabel: "Inverse Noise Variance 1/eps^2 (Exact Slope = Quasipotential V)" }),
        `<span class="badge ok">Freidlin-Wentzell Certified: ${data.crisis_escape_certified}</span>`),
      cardHTML("Double-Well Barrier, Quasipotential & Curvature Metrics", "economics::rare_crisis_escape_rates",
        renderBarSVG(["Barrier", "Quasipot V", "Halv LogR", "Kramers tau"],
          [f.barrier_height, f.quasipotential_V, f.log_escape_halving_ratio, Math.min(20, f.kramers_escape_time)],
          null, "--accent-warm"),
        `<span>Halving macro noise multiplies escape time by exp(${fmt(f.log_escape_halving_ratio, 2)}).</span>`),
    ].join("");
  } else if (room === "graphonmfg") {
    const g = data.graphon;
    kpi.innerHTML = [
      kpiHTML("Graphon Spectrum", `${fmt(g.lambda_plus, 3)} / ${fmt(g.lambda_minus, 3)}`, `Contraction = ${fmt(g.contraction_rate, 3)}`),
      kpiHTML("Equilibrium (C, P)", `(${fmt(g.eq_core, 2)}, ${fmt(g.eq_periph, 2)})`, `Mean = ${fmt(g.eq_symmetric_mean, 3)}`),
      kpiHTML("Polarization Gap", fmt(g.eq_polarization_gap, 4), "Core minus Periphery"),
      kpiHTML("Picard Err", fmtSci(g.picard_convergence_err), `FP res = ${fmtSci(g.fixed_point_residual)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Core Equilibrium & Core-Periphery Polarization Gap vs Coupling beta", "ploke::graphon_mean_field_games",
        renderLineSVG(g.beta_sweep, [
          { ys: g.core_eq_sweep, color: "--accent-forest" },
          { ys: g.gap_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Peer Coupling beta (Green=Core Eq, Rose=Polarization Gap)" }),
        `<span class="badge ok">Graphon MFG Certified: ${data.graphon_commuting_certified}</span>`),
      cardHTML("Block Equilibria & Spectral Eigenvalues", "urban::heterogeneous_graphon_commuting",
        renderBarSVG(["Core u*", "Periph u*", "Mean", "Gap", "lam+"],
          [g.eq_core, g.eq_periph, g.eq_symmetric_mean, g.eq_polarization_gap, g.lambda_plus],
          null, "--accent-forest"),
        `<span>Banach contraction ${fmt(g.contraction_rate, 3)} < 1 guarantees unique continuum equilibrium.</span>`),
    ].join("");
  } else if (room === "cramer") {
    const c = data.cramer;
    kpi.innerHTML = [
      kpiHTML("Cramer Rate I(x)", fmt(c.cramer_rate_I, 4), `Tilt theta* = ${fmt(c.optimal_tilt_theta, 4)}`),
      kpiHTML("Sanov KL Match", fmtSci(c.cramer_sanov_err), `Pinsker = ${fmt(c.pinsker_lower_bound, 4)}`),
      kpiHTML("Chernoff Bound", fmt(c.chernoff_upper_bound, 5), `Holds: ${c.chernoff_bound_holds}`),
      kpiHTML("Exact Binom Tail", fmt(c.exact_binomial_tail, 5), "Exact combinatorial sum"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Cramer-Sanov Rate Function I(x) vs Quadratic Pinsker Lower Bound", "phainein::large_deviations_cramer",
        renderLineSVG(c.x_sweep, [
          { ys: c.cramer_sweep, color: "--accent-forest" },
          { ys: c.pinsker_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Threshold x (Green=Exact Cramer/Sanov I(x), Warm=Pinsker)" }),
        `<span class="badge ok">Large Deviations Certified: ${data.tail_risk_certified}</span>`),
      cardHTML("Rate Functions & Tail Probability Comparison", "economics::cramer_sanov_tail_risk",
        renderBarSVG(["I(x)", "Pinsker", "Chernoff", "Exact Tail"],
          [c.cramer_rate_I, c.pinsker_lower_bound, c.chernoff_upper_bound, c.exact_binomial_tail],
          null, "--accent-rose"),
        `<span>Exact binomial tail ${fmt(c.exact_binomial_tail, 5)} <= Chernoff bound ${fmt(c.chernoff_upper_bound, 5)}.</span>`),
    ].join("");
  } else if (room === "arrow") {
    const sc = data.social_choice;
    kpi.innerHTML = [
      kpiHTML("Arrow & Sen Cycles", `${sc.condorcet_cycle_detected ? "3-CYC" : "OK"} / ${fmt(sc.sen_cycle_length, 0)}-CYC`, "Condorcet & Liberal Paradox"),
      kpiHTML("Gibbard Borda Gain", `+${fmt(sc.borda_manipulator_gain, 0)}`, "Strict single-voter manip"),
      kpiHTML("Black Median", fmt(sc.black_median_outcome, 2), `Manip gain = ${fmtSci(sc.black_max_manipulation_gain)}`),
      kpiHTML("Mean Rule Gain", `+${fmt(sc.mean_rule_manipulation_gain, 3)}`, `Condorcet win: ${sc.black_condorcet_winner_verified}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Voter 2 Utility vs Reported Budget: Strategyproof Median vs Manipulable Mean", "hermeneia::arrow_gibbard_obstruction",
        renderLineSVG(sc.report_sweep, [
          { ys: sc.median_utility_sweep, color: "--accent-forest" },
          { ys: sc.mean_utility_sweep, color: "--accent-rose" },
        ], { xLabel: "Voter 2 Reported Budget (Green=Flat Median, Rose=Manipulable Mean)" }),
        `<span class="badge ok">Social Choice Certified: ${data.social_choice_certified}</span>`),
      cardHTML("Manipulation Gain Comparison Across Aggregation Rules", "urban::participatory_budgeting_impossibility",
        renderBarSVG(["Borda Gain", "Mean Gain", "Black Med Gain", "Sen Cycle"],
          [sc.borda_manipulator_gain, sc.mean_rule_manipulation_gain, sc.black_max_manipulation_gain, sc.sen_cycle_length],
          null, "--accent-warm"),
        `<span>Black's single-peaked median achieves exact 0.0 manipulation gain and universal Condorcet victory.</span>`),
    ].join("");
  } else if (room === "dec") {
    const d = data.dec;
    kpi.innerHTML = [
      kpiHTML("d1 * d0 Nilpotency", fmtSci(d.nilpotency_err), `Stokes err = ${fmtSci(d.stokes_theorem_err)}`),
      kpiHTML("Dirichlet Heat E", fmt(d.dirichlet_heat_energy, 4), `Id err = ${fmtSci(d.dirichlet_identity_err)}`),
      kpiHTML("Hodge Star *1", `${fmt(d.star1_interior, 4)} / ${fmt(d.star1_boundary, 4)}`, "Interior / Boundary"),
      kpiHTML("Triangle Area", fmt(d.triangle_area, 4), `Row-sum err = ${fmtSci(d.row_sum_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Urban Heat-Island Quadratic Cotangent Dirichlet Energy vs Peak u2", "ploke::discrete_exterior_calculus",
        renderLineSVG(d.temp_sweep, [
          { ys: d.dirichlet_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Peak Core Temperature Excess u2 (Exact Quadratic Scaling)" }),
        `<span class="badge ok">DEC Certified: ${data.heat_island_dec_certified}</span>`),
      cardHTML("Circumcentric Hodge Stars & Area Invariants", "urban::dec_urban_heat_island_flux",
        renderBarSVG(["Area", "*1 Int", "*1 Bnd", "*2 Dual"],
          [d.triangle_area, d.star1_interior, d.star1_boundary, d.star2_value],
          null, "--accent-forest"),
        `<span>Exact exterior calculus nilpotency d1*d0=0 and Discrete Stokes cancellation verified.</span>`),
    ].join("");
  } else if (room === "hactfp") {
    const f = data.fp;
    kpi.innerHTML = [
      kpiHTML("Max Peclet Pe", fmt(f.max_peclet, 2), `Central coeff = ${fmt(f.central_diff_high_pe_coeff, 2)}`),
      kpiHTML("Detailed Balance", fmtSci(f.detailed_balance_flux_err), "Exact Boltzmann zero flux"),
      kpiHTML("Mass Conserv Err", fmtSci(f.mass_conservation_err), `Min SG g = ${fmtSci(f.sg_min_density)}`),
      kpiHTML("SG Positivity", f.sg_positivity_preserved ? "STRICT > 0" : "FAIL", `Central fails: ${f.central_diff_violates_positivity}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Stationary Boltzmann Wealth Density vs Evolved Scharfetter-Gummel Density", "klimax::fokker_planck_scharfetter",
        renderLineSVG(f.w_grid, [
          { ys: f.stationary_density, color: "--accent-forest" },
          { ys: f.evolved_density, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Wealth Grid w (Green=Exact Boltzmann g*, Warm=Evolved SG)" }),
        `<span class="badge ok">HACT Fokker-Planck Certified: ${data.hact_fp_certified}</span>`),
      cardHTML("Peclet Stability Diagnostics", "economics::fokker_planck_heterogeneous_agents",
        renderBarSVG(["Max Pe", "|Central|", "Bern Err", "Mass Err"],
          [f.max_peclet, Math.abs(f.central_diff_high_pe_coeff), f.bernoulli_identity_err, f.mass_conservation_err],
          null, "--accent-rose"),
        `<span>Scharfetter-Gummel maintains strict positivity at Pe = ${fmt(f.max_peclet, 2)} where central differences break.</span>`),
    ].join("");
  } else if (room === "percolate") {
    const pc = data.percolation;
    kpi.innerHTML = [
      kpiHTML("Critical p_c", fmt(pc.critical_p_c, 4), `Molloy-Reed = ${fmt(pc.molloy_reed_pc, 4)}`),
      kpiHTML("Giant Component S", fmt(pc.giant_component_S, 4), `Extinction u* = ${fmt(pc.extinction_u, 4)}`),
      kpiHTML("Subcritical S", fmt(pc.subcritical_S, 4), `FP res = ${fmtSci(pc.fixed_point_residual)}`),
      kpiHTML("Critical Slope z=3", fmt(pc.critical_slope_z3, 1), `Giant exists: ${pc.supercritical_giant_exists}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Bethe-Lattice Giant Connected Component Phase Transition S(p)", "phainein::bond_percolation_bethe",
        renderLineSVG(pc.p_sweep, [
          { ys: pc.giant_S_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Active Link Probability p (Sharp Transition at p_c = 1/(z-1))" }),
        `<span class="badge ok">Percolation Certified: ${data.grid_percolation_certified}</span>`),
      cardHTML("Percolation Thresholds & Order Parameters", "urban::cascading_grid_percolation",
        renderBarSVG(["Bethe p_c", "MR p_c", "Extinct u*", "Giant S(p)"],
          [pc.critical_p_c, pc.molloy_reed_pc, pc.extinction_u, pc.giant_component_S],
          1.1, "--accent-warm"),
        `<span>Degree heterogeneity halves the critical percolation threshold from 0.50 to ${fmt(pc.molloy_reed_pc, 2)}.</span>`),
    ].join("");
  } else if (room === "votingpwr") {
    const pw = data.power;
    kpi.innerHTML = [
      kpiHTML("Top Power SS / Bz", `${fmt(pw.shapley_shubik[0], 3)} / ${fmt(pw.banzhaf[0], 3)}`, `Nominal = ${fmt(pw.nominal_shares[0], 3)}`),
      kpiHTML("SS vs Bz Gap", fmt(pw.top_player_ss_banzhaf_diff, 4), `L1 gap = ${fmt(pw.ss_vs_banzhaf_l1_gap, 4)}`),
      kpiHTML("Dummy Paradox", pw.dummy_player_detected ? "DUMMY w3=0" : "ACTIVE", `w3 share = ${fmt(pw.nominal_shares[3], 3)}`),
      kpiHTML("Anchor Veto", pw.top_player_has_veto ? "VETO" : "NONE", `Sum err = ${fmtSci(pw.shapley_sum_err + pw.banzhaf_sum_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Anchor Member Power vs Quota q: Shapley-Shubik vs Banzhaf", "hermeneia::shapley_shubik_banzhaf_power",
        renderLineSVG(pw.quota_sweep, [
          { ys: pw.p0_ss_sweep, color: "--accent-forest" },
          { ys: pw.p0_bz_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Quota q (Green=Shapley-Shubik, Warm=Banzhaf -> 0.25 at Unanimity)" }),
        `<span class="badge ok">Governance Power Certified: ${data.governance_power_certified}</span>`),
      cardHTML("Member Power Distribution: Nominal vs Shapley-Shubik vs Banzhaf", "economics::weighted_voting_governance_power",
        renderBarSVG(["SS 0", "Bz 0", "Nom 0", "SS 1", "Bz 1", "SS 3"],
          [pw.shapley_shubik[0], pw.banzhaf[0], pw.nominal_shares[0], pw.shapley_shubik[1], pw.banzhaf[1], pw.shapley_shubik[3]],
          0.8, "--accent-forest"),
        `<span>Nominal shares mislead: member 3 holds ${fmt(pw.nominal_shares[3] * 100, 1)}% of votes yet ${fmt(pw.shapley_shubik[3] * 100, 1)}% power.</span>`),
    ].join("");
  } else if (room === "ergodicity") {
    const er = data.ergodicity;
    kpi.innerHTML = [
      kpiHTML("Ensemble vs Time (f=1)", `${fmt(er.full_ensemble_growth, 4)} / ${fmt(er.full_time_growth, 4)}`, er.non_ergodic_ruin_paradox ? "RUIN PARADOX" : "POSITIVE"),
      kpiHTML("Kelly Leverage f*", fmt(er.kelly_f_star, 4), `g_time(f*) = ${fmt(er.kelly_time_growth, 5)}`),
      kpiHTML("Active Time Growth", fmt(er.current_time_growth, 5), `f = ${fmt(er.leverage_f, 2)}`),
      kpiHTML("Ergodicity Wedge", fmt(er.ergodicity_wedge, 4), `g_ens(1) - g_time(1)`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Time-Average vs Ensemble Growth across Leverage f", "klimax::ergodicity_time_average",
        renderLineSVG(er.f_sweep, [
          { ys: er.time_growth_sweep, color: "--accent-forest" },
          { ys: er.ens_growth_sweep, color: "--accent-warm" },
        ], { xLabel: "Leverage Fraction f (Green=Time-Average g_time, Warm=Ensemble g_ens)" }),
        `<span class="badge ok">Ergodicity Kelly Certified: ${data.ergodicity_kelly_certified}</span>`),
      cardHTML("Growth Regime Comparison (Full Stake vs Kelly Optimal)", "economics::ergodicity_kelly_growth",
        renderBarSVG(["g_ens(1)", "g_time(1)", "g_time(f*)", "Wedge"],
          [er.full_ensemble_growth, er.full_time_growth, er.kelly_time_growth, er.ergodicity_wedge],
          Math.max(0.12, er.ergodicity_wedge * 1.25), "--accent-forest"),
        `<span>Exact Kelly f*=${fmt(er.kelly_f_star, 3)} turns negative full-stake decay into positive compounding.</span>`),
    ].join("");
  } else if (room === "contracts") {
    const ct = data.contract;
    kpi.innerHTML = [
      kpiHTML("Optimal Principal Profit", fmt(ct.opt_principal_profit, 3), `First-Best = ${fmt(ct.first_best_surplus, 3)}`),
      kpiHTML("Agent Info Rent", fmt(ct.agent_info_rent, 3), `Bonus b* = ${fmt(ct.opt_high_bonus, 3)}`),
      kpiHTML("3-Outcome OPT/Linear", fmt(ct.opt_over_linear_ratio, 4), `9.0 / 6.5 = 18/13`),
      kpiHTML("IC Binding Error", fmtSci(ct.ic_binding_err), `Linear share alpha* = ${fmt(ct.opt_linear_share_alpha, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Principal Profit & Information Rent vs Effort Cost c", "hermeneia::algorithmic_contract_design",
        renderLineSVG(ct.c_sweep, [
          { ys: ct.opt_profit_sweep, color: "--accent-forest" },
          { ys: ct.info_rent_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Effort Cost c (Green=Principal Profit, Warm=Agent Limited-Liability Rent)" }),
        `<span class="badge ok">Contract Design Certified: ${data.contract_design_certified}</span>`),
      cardHTML("Surplus Decomposition & 3-Outcome Linear Gap", "economics::linear_vs_optimal_contracts",
        renderBarSVG(["FirstBest", "OptProfit", "InfoRent", "3-Out OPT", "3-Out Lin"],
          [ct.first_best_surplus, ct.opt_principal_profit, ct.agent_info_rent, ct.three_outcome_opt_profit, ct.three_outcome_lin_profit],
          Math.max(15, ct.first_best_surplus * 1.2), "--accent-warm"),
        `<span>Exact moral-hazard identity: First-Best = Principal Profit + Limited-Liability Information Rent.</span>`),
    ].join("");
  } else if (room === "clearing") {
    const cl = data.clearing;
    kpi.innerHTML = [
      kpiHTML("Defaulting Banks", `${cl.defaulting_banks} / 4`, `Total Shortfall = ${fmt(cl.total_shortfall, 3)}`),
      kpiHTML("Contagion Multiplier", `${fmt(cl.contagion_multiplier, 3)}x`, `Bank 0 p0 = ${fmt(cl.clearing_p[0], 3)}`),
      kpiHTML("Tarski Fixed-Pt Err", fmtSci(cl.tarski_fixed_point_err), `Greatest-Least Gap = ${fmtSci(cl.tarski_greatest_least_gap)}`),
      kpiHTML("Unique Lattice FP", cl.tarski_unique_clearing ? "CERTIFIED" : "CHECK", `Interbank share = ${fmt(cl.interbank_share, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Systemic Shortfall & Bank 0 Clearing vs Endowment e0", "ploke::eisenberg_noe_lattice",
        renderLineSVG(cl.e0_sweep, [
          { ys: cl.shortfall_sweep, color: "--accent-warm" },
          { ys: cl.bank0_pay_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Bank 0 Cash e0 (Warm=Network Shortfall, Green=Bank 0 Payment p0)" }),
        `<span class="badge ok">Tarski Clearing Certified: ${data.clearing_lattice_certified}</span>`),
      cardHTML("4-Bank Clearing Vector p* (Nominal Liability = 10.0)", "economics::interbank_clearing_lattice",
        renderBarSVG(["Bank 0", "Bank 1", "Bank 2", "Bank 3"],
          [cl.clearing_p[0], cl.clearing_p[1], cl.clearing_p[2], cl.clearing_p[3]],
          11.0, "--accent-forest"),
        `<span>Single liquidity shock at Bank 0 propagates around the cycle until external sinks absorb losses.</span>`),
    ].join("");
  } else if (room === "divisia") {
    const gg = data.gauge;
    kpi.innerHTML = [
      kpiHTML("Loop Holonomy oint A", fmt(gg.line_integral_holonomy, 4), `Stokes flux = ${fmt(gg.stokes_curvature_flux, 4)}`),
      kpiHTML("Stokes Error", fmtSci(gg.stokes_gauge_err), `Numeraire err = ${fmtSci(gg.numeraire_invariance_err)}`),
      kpiHTML("Drift exp(Holonomy)", fmt(gg.multiplicative_drift_factor, 4), `Cobb-Douglas = ${fmt(gg.cobb_douglas_holonomy, 1)}`),
      kpiHTML("Gauge Curvature F", gg.gauge_curvature_nonzero ? "NONZERO" : "FLAT", `dw=${fmt(gg.share_swing_dw, 2)}, dx=${fmt(gg.rel_logprice_dx, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Divisia Inflation Holonomy vs Budget-Share Swing dw", "phainein::divisia_gauge_curvature",
        renderLineSVG(gg.dw_sweep, [
          { ys: gg.holonomy_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Budget Share Amplitude dw (Flat Cobb-Douglas at dw=0 -> Linear Curvature Flux)" }),
        `<span class="badge ok">Divisia Price Gauge Certified: ${data.price_gauge_certified}</span>`),
      cardHTML("Gauge Invariants: Holonomy, Stokes Flux & Drift Factor", "economics::malaney_weinstein_price_gauge",
        renderBarSVG(["oint A", "int_S F", "Cobb-Doug", "exp(Hol)-1"],
          [gg.line_integral_holonomy, gg.stokes_curvature_flux, gg.cobb_douglas_holonomy, gg.multiplicative_drift_factor - 1.0],
          Math.max(0.5, gg.multiplicative_drift_factor - 0.8), "--accent-warm"),
        `<span>Path-dependent index drift equals exact 2-form curvature flux and is invariant under numeraire shifts.</span>`),
    ].join("");
  } else if (room === "tasep") {
    const t = data.tasep;
    kpi.innerHTML = [
      kpiHTML("Stationary Phase", t.phase, `Bulk rho = ${fmt(t.bulk_density, 3)}`),
      kpiHTML("Corridor Current J", fmt(t.stationary_current, 4), `Universal cap = 0.2500`),
      kpiHTML("Finite-L MC Current", fmt(t.finite_L_mc_current, 4), `L = ${t.length_L} Derrida MPA`),
      kpiHTML("Shock Jump Delta_rho", fmt(t.shock_density_jump, 3), `Sym err = ${fmtSci(t.particle_hole_current_err + t.particle_hole_density_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("TASEP Current J & Bulk Density vs Entry Rate alpha", "klimax::tasep_matrix_product",
        renderLineSVG(t.alpha_sweep, [
          { ys: t.current_sweep, color: "--accent-forest" },
          { ys: t.density_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Entry Rate alpha (Green=Current J capped at 1/4, Warm=Bulk Density rho)" }),
        `<span class="badge ok">TASEP Corridor Certified: ${data.tasep_corridor_certified}</span>`),
      cardHTML("Phase Metrics: Current, Density, Shock Jump & Finite-L MC", "urban::tasep_corridor_phase_diagram",
        renderBarSVG(["Current J", "J_max 1/4", "Density", "Shock Jump", "J_L(1,1)"],
          [t.stationary_current, t.maximal_current_bound, t.bulk_density, t.shock_density_jump, t.finite_L_mc_current],
          1.0, "--accent-forest"),
        `<span>Boundary rates trigger sharp LD/HD/MC phase transitions bounded universally by J_max = 1/4.</span>`),
    ].join("");
  } else if (room === "hawkes") {
    const h = data.hawkes;
    kpi.innerHTML = [
      kpiHTML("Branching Ratio n", fmt(h.branching_ratio_n, 3), `Endogenous share = ${fmt(h.branching_ratio_n * 100, 1)}%`),
      kpiHTML("Stationary Rate lam", fmt(h.stationary_intensity, 3), `Cluster size = ${fmt(h.expected_cluster_size, 3)}`),
      kpiHTML("Fano Factor 1/(1-n)^2", fmt(h.asymptotic_fano_factor, 3), `Excess = ${fmt(h.excess_dispersion, 3)}`),
      kpiHTML("Zero-Freq Spectrum", fmt(h.zero_freq_spectrum_2pi, 2), `Cluster var = ${fmt(h.cluster_variance, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Super-Poisson Fano Factor & Rate vs Branching Ratio n", "phainein::hawkes_self_exciting",
        renderLineSVG(h.n_sweep, [
          { ys: h.fano_sweep, color: "--accent-warm" },
          { ys: h.intensity_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Branching Ratio n (Warm=Fano 1/(1-n)^2, Green=Stationary Intensity)" }),
        `<span class="badge ok">Hawkes Branching Certified: ${data.orderbook_hawkes_certified}</span>`),
      cardHTML("Endogeneity Amplification: Poisson vs Hawkes Cascade", "economics::hawkes_orderbook_branching",
        renderBarSVG(["Exog mu", "Rate lam", "Cluster C", "Fano", "ClustVar"],
          [h.baseline_mu, h.stationary_intensity, h.expected_cluster_size, h.asymptotic_fano_factor, h.cluster_variance],
          Math.max(12, h.cluster_variance * 1.25), "--accent-warm"),
        `<span>Self-excitation inflates orderbook variance quadratically as 1/(1-n)^2 relative to Poisson arrivals.</span>`),
    ].join("");
  } else if (room === "contact") {
    const c = data.contact;
    kpi.innerHTML = [
      kpiHTML("Energy U / Helmholtz F", `${fmt(c.internal_energy_U, 2)} / ${fmt(c.helmholtz_F, 2)}`, `T=${fmt(c.temperature_T, 2)}, P=${fmt(c.pressure_P, 2)}`),
      kpiHTML("Euler & Legendrian Err", fmtSci(c.euler_residual + c.legendrian_eta_residual), `U = TS - PV exact`),
      kpiHTML("Gibbs-Duhem Residual", fmtSci(c.gibbs_duhem_residual), `S*dT - V*dP == 0`),
      kpiHTML("Weinhold Hess det / tr", `${fmtSci(c.hessian_det)} / ${fmt(c.hessian_trace, 2)}`, `Scale null mode certified`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Legendrian Equilibrium Energy U(S) & Temperature T(S)", "ploke::contact_thermodynamics",
        renderLineSVG(c.S_sweep, [
          { ys: c.U_sweep, color: "--accent-forest" },
          { ys: c.T_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Entropy S at fixed Volume V (Green=Energy U, Warm=Temperature T)" }),
        `<span class="badge ok">Contact Legendrian Certified: ${data.contact_metabolism_certified}</span>`),
      cardHTML("5D Contact State Coordinates & Weinhold Trace", "urban::contact_legendrian_metabolism",
        renderBarSVG(["Energy U", "Temp T", "Press P", "Hess Trace", "|Helmholtz|"],
          [c.internal_energy_U, c.temperature_T, c.pressure_P, c.hessian_trace, Math.abs(c.helmholtz_F)],
          Math.max(10, c.internal_energy_U * 1.25), "--accent-forest"),
        `<span>Degree-1 homogeneity forces det(Hess U) = 0 along the radial scale direction while transverse curvature is strictly positive.</span>`),
    ].join("");
  } else if (room === "facloc") {
    const s = data.siting;
    kpi.innerHTML = [
      kpiHTML("1-Fac Median vs OPT", `${fmt(s.one_fac_median_cost, 2)} / ${fmt(s.one_fac_opt_cost, 2)}`, `Manip gain = ${fmtSci(s.one_fac_max_manip_gain)}`),
      kpiHTML("2-Fac Endpoints Ratio", fmt(s.two_fac_endpoints_ratio, 4), `Cost ${fmt(s.two_fac_endpoints_cost, 2)} / OPT ${fmt(s.two_fac_opt_cost, 2)}`),
      kpiHTML("Proportional Ratio", fmt(s.two_fac_prop_ratio, 4), `E[Cost] = ${fmt(s.two_fac_prop_expected_cost, 3)}`),
      kpiHTML("Det SP Bound n - 2", fmt(s.worst_case_det_bound, 2), `4 strategic citizens`),
    ].join("");
    grid.innerHTML = [
      cardHTML("2-Facility Approximation Ratios vs Rightmost Citizen x3", "hermeneia::facility_location_no_money",
        renderLineSVG(s.x3_sweep, [
          { ys: s.endpoints_ratio_sweep, color: "--accent-forest" },
          { ys: s.prop_ratio_sweep, color: "--accent-warm" },
        ], { ymin: 1, xLabel: "Right Anchor x3 (Green=Deterministic Endpoints <= 2.0, Warm=Randomized Proportional)" }),
        `<span class="badge ok">Strategyproof Siting Certified: ${data.facility_siting_certified}</span>`),
      cardHTML("Mechanism Social Cost Comparison (1-Fac vs 2-Fac)", "urban::strategyproof_two_facility_siting",
        renderBarSVG(["1-Fac Med", "2-Fac OPT", "Endpoints", "Proportional"],
          [s.one_fac_median_cost, s.two_fac_opt_cost, s.two_fac_endpoints_cost, s.two_fac_prop_expected_cost],
          Math.max(14, s.one_fac_median_cost * 1.2), "--accent-warm"),
        `<span>Money-free strategyproofness is exact for 1 facility (ratio 1.0) and tightly bounded by n-2 = 2.0 for 2 facilities.</span>`),
    ].join("");
  } else if (room === "cluster") {
    const cl = data.cluster;
    kpi.innerHTML = [
      kpiHTML("A2 Pentagon Closure", fmtSci(cl.pentagon_closure_err), `x6=x1, x7=x2 exact`),
      kpiHTML("Laurent x4 Residual", fmtSci(cl.laurent_x4_identity_err), `x4 = ${fmt(cl.cluster_seq[3], 3)}`),
      kpiHTML("5-Cycle Product", fmt(cl.cycle_product, 3), `All positive: ${cl.all_cluster_positive}`),
      kpiHTML("LGV 2x2 Determinant", fmt(cl.lgv_determinant, 3), `Totally Positive: ${cl.totally_positive_lgv}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Laurent x4 & 5-Cycle Product across Initial Seed x1", "ploke::cluster_algebra_positivity",
        renderLineSVG(cl.x1_sweep, [
          { ys: cl.product_sweep, color: "--accent-forest" },
          { ys: cl.x4_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Initial Seed x1 (Green=5-Cycle Product, Warm=Laurent Variable x4)" }),
        `<span class="badge ok">Cluster & LGV Positivity Certified: ${data.supply_positivity_certified}</span>`),
      cardHTML("Exact 5-Periodic A2 Cluster Orbit (x1..x6)", "economics::total_positivity_supply_flows",
        renderBarSVG(["x1", "x2", "x3", "x4", "x5", "x6=x1"],
          [cl.cluster_seq[0], cl.cluster_seq[1], cl.cluster_seq[2], cl.cluster_seq[3], cl.cluster_seq[4], cl.cluster_seq[5]],
          Math.max(4, Math.max(...cl.cluster_seq) * 1.25), "--accent-forest"),
        `<span>Every cluster mutation yields a positive Laurent polynomial and closes cleanly after exact period 5.</span>`),
    ].join("");
  } else if (room === "sparsify") {
    const sp = data.sparsifier;
    kpi.innerHTML = [
      kpiHTML("Loewner Distortion eps", fmt(sp.loewner_epsilon, 4), `delta = ${fmt(sp.sparsify_delta, 2)}`),
      kpiHTML("Eigenvalues lam_max/min", `${fmt(sp.lambda_max_H, 2)} / ${fmt(sp.lambda_min_H, 2)}`, `Condition = ${fmt(sp.spectral_condition, 3)}`),
      kpiHTML("Foster Sum / Trace Err", `${fmt(sp.foster_resistance_sum, 1)} / ${fmtSci(sp.trace_conservation_err)}`, `R_eff(K4) = ${fmt(sp.k4_edge_resistance, 2)}`),
      kpiHTML("Weights Cycle / Chord", `${fmt(sp.edge_weight_cycle, 2)} / ${fmt(sp.edge_weight_chord, 2)}`, `Total weight = 6.00`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Sparsifier Laplacian Eigenvalue Fan vs Chord Reduction delta", "phainein::spectral_graph_sparsifier",
        renderLineSVG(sp.delta_sweep, [
          { ys: sp.lam_max_sweep, color: "--accent-warm" },
          { ys: sp.lam_min_sweep, color: "--accent-forest" },
        ], { ymin: 2, xLabel: "Sparsification delta (0=Full K4, 0.5=Pure 4-Edge C4; Warm=lam_max, Green=lam_min)" }),
        `<span class="badge ok">Loewner Sparsifier Certified: ${data.transit_sparsifier_certified}</span>`),
      cardHTML("Spectral & Weight Preservation across K4 -> H(delta)", "urban::spectral_transit_sparsification",
        renderBarSVG(["lam_max", "K4 lam", "lam_min", "CondNum", "w_cycle"],
          [sp.lambda_max_H, 4.0, sp.lambda_min_H, sp.spectral_condition, sp.edge_weight_cycle],
          6.8, "--accent-forest"),
        `<span>Dropping both chords completely preserves exact Laplacian trace 12 within a 2x spectral condition factor.</span>`),
    ].join("");
  } else if (room === "zigzag") {
    const zz = data.zigzag;
    kpi.innerHTML = [
      kpiHTML("H1 Barcode Count", `${zz.h1_bar_count} bars`, `Chord = ${zz.chord_present ? "ACTIVE" : "OFF"}`),
      kpiHTML("Total H1 Persistence", `${zz.total_h1_length} slices`, `Max bar len = ${zz.max_h1_bar_length}`),
      kpiHTML("Barcode Betti Err", `${zz.betti_barcode_err}`, `Exact quiver match`),
      kpiHTML("Euler-Poincare Err", `${zz.euler_poincare_err}`, `V - E == beta0 - beta1`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Dynamic Corridor H1 Betti & Euler Characteristic across t=0..4", "ploke::zigzag_persistence_modules",
        renderLineSVG(zz.t_axis, [
          { ys: zz.beta1_curve, color: "--accent-forest" },
          { ys: zz.euler_curve, color: "--accent-warm" },
        ], { xLabel: "Dynamic Time Slice t (Green=Cycles beta1, Warm=Euler Characteristic chi)" }),
        `<span class="badge ok">Zigzag Barcode Certified: ${data.zigzag_corridor_certified}</span>`),
      cardHTML("Cycle Betti Profile beta1(t) across Opening & Closing Links", "urban::dynamic_zigzag_corridor_topology",
        renderBarSVG(["t=0", "t=1 (C4)", "t=2 (P4)", "t=3 (K4-e)", "t=4"],
          zz.beta1, 2.5, "--accent-forest"),
        `<span>Zigzag homology tracks non-monotonic birth/death cycles cleanly as corridor links open and close.</span>`),
    ].join("");
  } else if (room === "walras") {
    const w = data.walras;
    kpi.innerHTML = [
      kpiHTML("Discriminant Delta", fmt(w.discriminant_delta, 2), `Cusp |b_c| = ${fmt(w.cusp_critical_b, 3)}`),
      kpiHTML("Real Equilibria", `${w.real_equilibria_count}`, `Stable=${w.stable_count}, Unstable=${w.unstable_count}`),
      kpiHTML("Dierker Index Sum", `+${w.dierker_index_sum}`, `Odd regular equilibria`),
      kpiHTML("Max Root Residual", fmtSci(w.max_root_residual), `Exact Vieta/Cardano`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Cubic Walrasian Excess Demand Z(p) = -p^3 + a*p + b", "hermeneia::bezout_nash_algebraic",
        renderLineSVG(w.p_sweep, [
          { ys: w.z_sweep, color: "--accent-forest" },
        ], { xLabel: "Relative Price p (Zero Crossings = Walrasian Equilibria)" }),
        `<span class="badge ok">Dierker Index Theorem Certified: ${data.walrasian_index_certified}</span>`),
      cardHTML("Equilibrium Multiplicity & Poincare-Hopf Index Counts", "economics::algebraic_walrasian_multiplicity",
        renderBarSVG(["Total Eq", "Stable +1", "Unstab -1", "Index Sum", "Cusp b_c"],
          [w.real_equilibria_count, w.stable_count, w.unstable_count, w.dierker_index_sum, w.cusp_critical_b],
          Math.max(3.6, w.cusp_critical_b * 1.25), "--accent-warm"),
        `<span>Crossing the cusp discriminant 4a^3 = 27b^2 splits 1 equilibrium into 3 while preserving total index +1.</span>`),
    ].join("");
  } else if (room === "sshband") {
    const s = data.ssh;
    kpi.innerHTML = [
      kpiHTML("Chiral Winding nu", `${s.winding_number}`, `Discrete integral = ${fmt(s.numerical_winding, 4)}`),
      kpiHTML("Zak-Berry Phase", `${fmt(s.zak_phase, 4)} rad`, s.winding_number === 1 ? "TOPOLOGICAL (pi)" : "TRIVIAL (0)"),
      kpiHTML("Bulk Band Gap", fmt(s.bulk_band_gap, 3), `Max band E = ${fmt(s.max_band_energy, 3)}`),
      kpiHTML("Edge Decay / Length", `${fmt(s.edge_decay_ratio, 3)} / ${fmt(s.penetration_length, 3)}`, `Bulk res = ${fmtSci(s.edge_bulk_eq_residual)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("SSH Upper Bloch Band Dispersion E_+(k) over Brillouin Zone [-pi, pi]", "ploke::berry_phase_ssh_band",
        renderLineSVG(s.k_sweep, [
          { ys: s.energy_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Crystal Momentum k in [-pi, pi] (Gap = 2|w-v| at k = +/-pi)" }),
        `<span class="badge ok">SSH Topological Band Certified: ${data.edge_transit_certified}</span>`),
      cardHTML("Bulk-Boundary Metrics: Gap, Bandwidth, Zak/pi & Edge Localization", "urban::topological_edge_transit_modes",
        renderBarSVG(["Band Gap", "Max E", "Zak/pi", "Decay v/w", "Length xi"],
          [s.bulk_band_gap, s.max_band_energy, s.zak_phase / Math.PI, s.edge_decay_ratio, Math.min(4.0, s.penetration_length)],
          Math.max(4.0, s.max_band_energy * 1.25), "--accent-forest"),
        `<span>Intercell dominance w > v induces Zak phase pi and a disorder-protected zero-energy edge transit mode.</span>`),
    ].join("");
  } else if (room === "roughvol") {
    const r = data.rough;
    kpi.innerHTML = [
      kpiHTML("ATM Skew Exponent", fmt(r.skew_exponent, 3), `H = ${fmt(r.hurst_H, 2)} (${r.rough_regime_active ? "ROUGH" : "BROWNIAN"})`),
      kpiHTML("Quarter-Mat Ratio", fmt(r.quarter_maturity_ratio, 4), `2^(1-2H) skew blowup`),
      kpiHTML("Volterra L2 Variance", fmt(r.volterra_L2_variance, 4), `Brownian ref = ${fmt(r.brownian_limit_variance, 2)}`),
      kpiHTML("Log-Log Slope Err", fmtSci(r.log_log_slope_err), `K_H(T) = ${fmt(r.kernel_at_T, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("ATM Implied Volatility Skew Explosion vs Maturity tau", "klimax::rough_volatility_volterra",
        renderLineSVG(r.tau_sweep, [
          { ys: r.rough_skew_sweep, color: "--accent-warm" },
          { ys: r.classic_skew_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Time to Maturity tau (Warm=Rough Power-Law tau^(H-1/2), Green=Classical Flat)" }),
        `<span class="badge ok">Rough Volterra Certified: ${data.rough_heston_certified}</span>`),
      cardHTML("Fractional Volterra vs Brownian Microstructure Scaling", "economics::rough_heston_microstructure",
        renderBarSVG(["|Slope|", "Qtr Ratio", "VolterraVar", "BrownVar", "K_H(T)"],
          [Math.abs(r.skew_exponent), r.quarter_maturity_ratio, r.volterra_L2_variance, r.brownian_limit_variance, r.kernel_at_T],
          Math.max(2.5, Math.max(r.volterra_L2_variance, r.brownian_limit_variance) * 1.2), "--accent-warm"),
        `<span>Rough volatility (H < 1/2) reproduces short-maturity power-law skew explosion impossible in Markovian Heston models.</span>`),
    ].join("");
  } else if (room === "covercrp") {
    const cv = data.cover;
    kpi.innerHTML = [
      kpiHTML("Optimal CRP Wealth", fmt(cv.opt_crp_cycle_wealth, 4), `b* = ${fmt(cv.opt_crp_b_star, 3)} vs B&H = ${fmt(cv.buy_hold_best_wealth, 2)}`),
      kpiHTML("Volatility Pump g_CRP", fmt(cv.opt_crp_per_step_growth, 5), `Per-step log growth > 0`),
      kpiHTML("Cover Univ 1 / 2 Cyc", `${fmt(cv.cover_univ_1cycle, 4)} / ${fmt(cv.cover_univ_2cycle, 4)}`, `No hindsight needed`),
      kpiHTML("2-Cycle Cover Regret", fmt(cv.cover_2cycle_regret, 4), `Bound <= ${fmt(cv.cover_regret_bound, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Shannon's Demon 2-Step Rebalancing Wealth W_2(b) vs Weight b", "phainein::universal_portfolio_cover",
        renderLineSVG(cv.b_sweep, [
          { ys: cv.cycle_wealth_sweep, color: "--accent-forest" },
        ], { ymin: 0.95, xLabel: "Volatile Asset Weight b (Peaks at b*=0.5 -> 9/8 = 1.125 above 1.0 Buy-and-Hold)" }),
        `<span class="badge ok">Universal Portfolio Certified: ${data.cover_rebalancing_certified}</span>`),
      cardHTML("Buy-and-Hold vs Cover Universal vs Best Hindsight CRP", "economics::cover_universal_rebalancing",
        renderBarSVG(["Buy&Hold", "Cover 1C", "Best CRP", "Cover 2C"],
          [cv.buy_hold_best_wealth, cv.cover_univ_1cycle, cv.opt_crp_cycle_wealth, cv.cover_univ_2cycle],
          1.4, "--accent-forest"),
        `<span>Constant rebalancing harvests strictly positive growth from zero-return oscillatory volatility.</span>`),
    ].join("");
  } else if (room === "ttcbarter") {
    const t = data.ttc;
    kpi.innerHTML = [
      kpiHTML("Unique Core Count", `${t.total_core_allocations} / 24`, `Blocking coalitions = ${t.blocking_coalitions}`),
      kpiHTML("TTC Rounds & Pareto", `${t.ttc_rounds} rounds`, `Pareto dominators = ${t.pareto_dominating_count}`),
      kpiHTML("Welfare Rank Gain", `+${t.welfare_rank_gain}`, `IR = ${t.individually_rational}`),
      kpiHTML("TTC Allocation", `[${t.ttc_allocation.join(",")}]`, `Ranks = [${t.achieved_ranks.join(",")}]`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Agent Preference Rank Before (Endowment) vs After Gale TTC (Lower = Better)", "hermeneia::kidney_exchange_cycles",
        renderLineSVG(t.agent_axis, [
          { ys: t.endow_rank_curve, color: "--accent-warm" },
          { ys: t.ttc_rank_curve, color: "--accent-forest" },
        ], { ymin: 0.5, xLabel: "Agent Index (Warm=Initial Endowment Rank, Green=TTC Achieved Rank)" }),
        `<span class="badge ok">Gale TTC Unique Core Certified: ${data.housing_ttc_certified}</span>`),
      cardHTML("Achieved House Preference Rank by Agent (1 = Top Choice)", "urban::barter_housing_top_trading_cycles",
        renderBarSVG(["Agent 0", "Agent 1", "Agent 2", "Agent 3"],
          t.achieved_ranks, 4.5, "--accent-forest"),
        `<span>Exhaustive 24-matching and 15-coalition audit certifies Roth-Postlewaite unique Core efficiency.</span>`),
    ].join("");
  } else if (room === "kppwave") {
    const k = data.kpp;
    kpi.innerHTML = [
      kpiHTML("Min Speed c_min", fmt(k.c_min_speed, 4), `2*sqrt(r*D), lam* = ${fmt(k.critical_decay_lam, 3)}`),
      kpiHTML("Analytic Speed c_AZ", fmt(k.az_wave_speed, 4), `c_AZ / c_min = ${fmt(k.az_over_cmin_ratio, 4)}`),
      kpiHTML("Max AZ ODE Residual", fmtSci(k.max_az_ode_residual), `Midpoint u(0) = ${fmt(k.az_midpoint_u0, 2)}`),
      kpiHTML("Subcritical Disc", fmt(k.subcritical_disc, 3), `Negative => positivity fail`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Ablowitz-Zeppetella Traveling Wave Density u(xi) & Front Gradient -u'(xi)", "klimax::fisher_kpp_traveling_wave",
        renderLineSVG(k.xi_sweep, [
          { ys: k.u_profile, color: "--accent-forest" },
          { ys: k.ux_gradient, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Co-Moving Coordinate xi = x - c*t (Green=Urban Density u, Warm=Sprawl Front Steepness)" }),
        `<span class="badge ok">Fisher-KPP Wavefront Certified: ${data.sprawl_kpp_certified}</span>`),
      cardHTML("Wave Speed Thresholds & Critical Leading-Edge Decay", "urban::urban_sprawl_kpp_front",
        renderBarSVG(["c_min", "c_AZ", "Ratio", "Decay lam*", "u(0)"],
          [k.c_min_speed, k.az_wave_speed, k.az_over_cmin_ratio, k.critical_decay_lam, k.az_midpoint_u0],
          Math.max(5.0, k.az_wave_speed * 1.25), "--accent-forest"),
        `<span>Pulled urban sprawl fronts propagate at exact speed c_min = 2*sqrt(r*D); slower waves violate positivity.</span>`),
    ].join("");
  } else if (room === "qot") {
    const q = data.qot;
    kpi.innerHTML = [
      kpiHTML("Trace Distance T", fmt(q.trace_distance_T, 4), `FVG: [${fmt(q.fvg_lower_bound, 3)}, ${fmt(q.fvg_upper_bound, 3)}]`),
      kpiHTML("Uhlmann Fidelity F", fmt(q.uhlmann_fidelity_F, 4), `Bures D^2 = ${fmt(q.bures_dist_sq, 4)}`),
      kpiHTML("Commutator ||[r,s]||_F", fmt(q.commutator_frobenius, 4), q.commutator_frobenius > 1e-9 ? "NONCOMMUTATIVE" : "CLASSICAL"),
      kpiHTML("State Purities", `${fmt(q.purity_rho, 3)} / ${fmt(q.purity_sigma, 3)}`, `Bloch rx=${fmt(q.bloch_rx, 2)}, sz=${fmt(q.bloch_sz, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Fuchs-van de Graaf Sandwich across Bloch Coherence rx", "phainein::quantum_wasserstein_ot",
        renderLineSVG(q.rx_sweep, [
          { ys: q.fvg_hi_sweep, color: "--accent-warm" },
          { ys: q.T_sweep, color: "--accent-forest" },
          { ys: q.fvg_lo_sweep, color: "--accent-slate" },
        ], { ymin: 0, xLabel: "Bloch Coordinate rx (Warm=sqrt(1-F), Green=Trace Dist T, Slate=1-sqrt(F))" }),
        `<span class="badge ok">Quantum OT & FVG Certified: ${data.quantum_risk_ot_certified}</span>`),
      cardHTML("Noncommutative Quantum Information Metrics", "economics::noncommutative_quantum_risk_ot",
        renderBarSVG(["FVG Low", "Trace T", "FVG High", "Fidelity F", "Commutator"],
          [q.fvg_lower_bound, q.trace_distance_T, q.fvg_upper_bound, q.uhlmann_fidelity_F, q.commutator_frobenius],
          1.0, "--accent-warm"),
        `<span>Trace distance sits strictly inside the universal Fuchs-van de Graaf fidelity sandwich for every noncommuting state pair.</span>`),
    ].join("");
  } else if (room === "clincher") {
    const c = data.clincher;
    kpi.innerHTML = [
      kpiHTML("Allocations x1 / x2", `${fmt(c.alloc_x1, 3)} / ${fmt(c.alloc_x2, 3)}`, `Clearing err = ${fmtSci(c.clearing_err)}`),
      kpiHTML("Payments t1 / t2", `${fmt(c.pay_t1, 3)} / ${fmt(c.pay_t2, 3)}`, `Total Rev = ${fmt(c.total_revenue, 3)}`),
      kpiHTML("Bidder Utilities u1/u2", `${fmt(c.util_u1, 3)} / ${fmt(c.util_u2, 3)}`, `Strictly IR & DSIC`),
      kpiHTML("VCG Budget Deficit", fmt(c.vcg_budget_deficit, 2), `Cured to 0.0 by clinching`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Clinching Revenue & Winner Share x1 vs Bidder 1 Budget B1", "hermeneia::budget_constrained_clincher",
        renderLineSVG(c.B1_sweep, [
          { ys: c.rev_sweep, color: "--accent-forest" },
          { ys: c.x1_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Bidder 1 Hard Budget B1 (Green=Total Revenue B1*(1+ln(v2/B1)), Warm=Share x1)" }),
        `<span class="badge ok">Budget Clinching Certified: ${data.budget_auction_certified}</span>`),
      cardHTML("Payments, Utilities & VCG Budget Violation Comparison", "economics::ausubel_clinching_budget_auctions",
        renderBarSVG(["Rev Tot", "Pay t1", "Pay t2", "Util u1", "VCG Def"],
          [c.total_revenue, c.pay_t1, c.pay_t2, c.util_u1, c.vcg_budget_deficit],
          Math.max(6.5, c.total_revenue * 1.2), "--accent-forest"),
        `<span>Adaptive clinching preserves truthfulness and Pareto efficiency when hard liquidity budgets break VCG.</span>`),
    ].join("");
  } else if (room === "helmholtz") {
    const h = data.helmholtz;
    kpi.innerHTML = [
      kpiHTML("Total / Grad Energy", `${fmt(h.total_energy, 2)} / ${fmt(h.grad_energy, 2)}`, `Parseval err = ${fmtSci(h.parseval_err)}`),
      kpiHTML("Curl / Harmonic Energy", `${fmt(h.curl_energy, 2)} / ${fmt(h.harmonic_energy, 2)}`, `Orthog err = ${fmtSci(h.max_orthogonality_err)}`),
      kpiHTML("Cochain d1*d0 Err", fmtSci(h.d1_d0_cochain_err), `T^2 beta1 = 2, chi = 0`),
      kpiHTML("Harmonic Div+Curl Err", fmtSci(h.harm_div_curl_err), `Exact cohomology mode`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Harmonic Prevailing-Wind Energy Share vs East-West Flux hx", "ploke::hodge_magnetic_helmholtz",
        renderLineSVG(h.harm_sweep, [
          { ys: h.harm_share_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Harmonic Torus Wind Flux hx (Fraction of Total Energy in H^1(T^2))" }),
        `<span class="badge ok">3-Way Helmholtz-Hodge Certified: ${data.wind_helmholtz_certified}</span>`),
      cardHTML("Exact 3-Way Parseval Energy Decomposition on Periodic Urban Torus", "urban::urban_wind_corridor_helmholtz",
        renderBarSVG(["Total E", "Gradient", "Vortex Curl", "Harmonic"],
          [h.total_energy, h.grad_energy, h.curl_energy, h.harmonic_energy],
          Math.max(15, h.total_energy * 1.15), "--accent-forest"),
        `<span>Every discrete torus wind field splits orthogonally into exact potential, solenoidal vortex, and global harmonic circulation.</span>`),
    ].join("");
  } else if (room === "blahut") {
    const c = data.capacity;
    kpi.innerHTML = [
      kpiHTML("BA BSC Capacity", `${fmt(c.ba_capacity_bits, 4)} bits`, `Conv err = ${fmtSci(c.ba_convergence_err)}`),
      kpiHTML("Water-Fill Capacity", `${fmt(c.wf_capacity_nats, 4)} nats`, `Gain = +${fmt(c.wf_attention_gain, 4)}`),
      kpiHTML("Optimal Powers P1/P2", `${fmt(c.wf_power_1, 2)} / ${fmt(c.wf_power_2, 2)}`, `Water level nu = ${fmt(c.wf_water_level, 2)}`),
      kpiHTML("BA Prior / Gap", `q*=${fmt(c.ba_opt_prior_q0, 4)}`, `Gap = ${fmtSci(c.ba_sandwich_gap)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Shannon BSC Channel Capacity C(p) = 1 - H2(p) across Flip Error p", "phainein::blahut_arimoto_capacity",
        renderLineSVG(c.p_sweep, [
          { ys: c.cap_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Channel Flip Probability p (1.0 bit noiseless -> 0.0 bit at p=0.5)" }),
        `<span class="badge ok">Rational Inattention Certified: ${data.rational_inattention_certified}</span>`),
      cardHTML("Gaussian Attention Allocation: Optimal Water-Filling vs Uniform", "economics::rational_inattention_capacity",
        renderBarSVG(["Power P1*", "Power P2*", "WF Cap", "Unif Cap", "BA Bits"],
          [c.wf_power_1, c.wf_power_2, c.wf_capacity_nats, c.uniform_capacity_nats, c.ba_capacity_bits],
          Math.max(4.0, c.wf_power_1 * 1.25), "--accent-forest"),
        `<span>Rationally inattentive agents allocate strictly more cognitive bandwidth to lower-noise signals.</span>`),
    ].join("");
  } else if (room === "curieweiss") {
    const cw = data.curie_weiss;
    kpi.innerHTML = [
      kpiHTML("Herding Order |m*|", fmt(cw.magnetization_m, 4), cw.symmetry_broken ? "SYMMETRY BROKEN" : "PARAMAGNETIC"),
      kpiHTML("Coupling K = beta*J", fmt(cw.coupling_K, 3), `Critical K_c = 1.000`),
      kpiHTML("Susceptibility chi", fmt(cw.susceptibility_chi, 4), `Self-cons err = ${fmtSci(cw.self_consistency_err)}`),
      kpiHTML("Free Energy Drop", fmt(cw.free_energy_gain, 4), `f(0)-f(m*) >= 0`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Curie-Weiss Pitchfork Bifurcation m*(K) across Coupling K = beta*J", "klimax::curie_weiss_mean_field",
        renderLineSVG(cw.K_sweep, [
          { ys: cw.m_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Dimensionless Herding Coupling K = beta*J (Critical Transition at K = 1.0)" }),
        `<span class="badge ok">Curie-Weiss Herding Certified: ${data.herding_curie_weiss_certified}</span>`),
      cardHTML("Mean-Field Order Parameter, Coupling & Susceptibility", "economics::herding_curie_weiss_magnetization",
        renderBarSVG(["Order m*", "Coupling K", "chi", "FE Gain"],
          [cw.magnetization_m, cw.coupling_K, Math.min(3.5, cw.susceptibility_chi), cw.free_energy_gain],
          Math.max(2.5, Math.min(4.0, Math.max(cw.coupling_K, cw.susceptibility_chi) * 1.2)), "--accent-warm"),
        `<span>Above K_c = 1, peer imitation breaks Z2 neutrality spontaneously and lowers Landau free energy.</span>`),
    ].join("");
  } else if (room === "cournot") {
    const d = data.duality;
    kpi.innerHTML = [
      kpiHTML("Cournot vs Bertrand pi", `${fmt(d.cournot_profit, 2)} / ${fmt(d.bertrand_profit, 2)}`, d.complements_reversal ? "COMPLEMENTS REVERSAL" : "SUBSTITUTES"),
      kpiHTML("Profit Gap pi_C - pi_B", fmt(d.profit_gap_C_minus_B, 4), `Identity err = ${fmtSci(d.singh_vives_identity_err)}`),
      kpiHTML("Price Gap p_C - p_B", fmt(d.price_gap_C_minus_B, 4), `Bertrand always cheaper`),
      kpiHTML("Output q_B vs q_C", `${fmt(d.bertrand_q, 3)} / ${fmt(d.cournot_q, 3)}`, `gamma = ${fmt(d.gamma, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Singh-Vives Equilibrium Profit vs Differentiation gamma (-0.6..+0.6)", "hermeneia::cournot_bertrand_duality",
        renderLineSVG(d.gamma_sweep, [
          { ys: d.cournot_pi_sweep, color: "--accent-forest" },
          { ys: d.bertrand_pi_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Differentiation gamma (Green=Cournot Profit, Warm=Bertrand Profit; Reversal at gamma=0)" }),
        `<span class="badge ok">Singh-Vives Duality Certified: ${data.oligopoly_duality_certified}</span>`),
      cardHTML("Cournot vs Bertrand Equilibrium Margins, Quantities & Profits", "economics::differentiated_oligopoly_duality",
        renderBarSVG(["pi_C", "pi_B", "q_C", "q_B", "Margin C", "Margin B"],
          [d.cournot_profit, d.bertrand_profit, d.cournot_q, d.bertrand_q, d.cournot_margin, d.bertrand_margin],
          Math.max(30, Math.max(d.cournot_profit, d.bertrand_profit) * 1.15), "--accent-forest"),
        `<span>For complements (gamma < 0), Bertrand price competition Pareto-dominates Cournot for BOTH firms and consumers.</span>`),
    ].join("");
  } else if (room === "siscontrol") {
    const s = data.sis;
    kpi.innerHTML = [
      kpiHTML("Star vs Ring tau_c", `${fmt(s.star_threshold_tc, 4)} / ${fmt(s.ring_threshold_tc, 2)}`, `Fragility = ${fmt(s.fragility_ratio, 3)}x`),
      kpiHTML("Star Hub / Spoke x*", `${fmt(s.star_hub_endemic, 4)} / ${fmt(s.star_spoke_endemic, 4)}`, `NIMFA err = ${fmtSci(s.nimfa_fixed_point_err)}`),
      kpiHTML("Ring Mesh x_ring*", fmt(s.ring_endemic, 4), s.hub_fragility_paradox ? "HUB PARADOX!" : "COMPARED"),
      kpiHTML("Spectral Radius lam", fmt(s.star_lambda_max, 3), `m = ${s.hub_spokes_m} spokes`),
    ].join("");
    grid.innerHTML = [
      cardHTML("NIMFA Endemic Prevalence vs Infection Ratio tau: Star Hub vs Ring Mesh", "ploke::spectral_sis_epidemic_control",
        renderLineSVG(s.tau_sweep, [
          { ys: s.star_hub_sweep, color: "--accent-warm" },
          { ys: s.ring_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Infection Ratio tau = beta/delta (Warm=Star Hub erupts at 1/sqrt(m), Green=Ring at 0.5)" }),
        `<span class="badge ok">Spectral SIS Threshold Certified: ${data.transit_sis_certified}</span>`),
      cardHTML("Threshold & Endemic Prevalence Comparison at Active tau", "urban::urban_transit_sis_threshold",
        renderBarSVG(["Star tc", "Ring tc", "Hub x0*", "Spoke x1*", "Ring x*"],
          [s.star_threshold_tc, s.ring_threshold_tc, s.star_hub_endemic, s.star_spoke_endemic, s.ring_endemic],
          1.0, "--accent-warm"),
        `<span>Concentrating transit connections into a central hub shrinks the epidemic threshold by sqrt(m)/2.</span>`),
    ].join("");
  } else if (room === "netcalc") {
    const mp = data.minplus;
    kpi.innerHTML = [
      kpiHTML("PBOO Delay Bound", fmt(mp.pboo_delay, 3), `Naive = ${fmt(mp.naive_delay, 3)}`),
      kpiHTML("PBOO Delay Saving", `+${fmt(mp.pboo_delay_saving, 4)}`, `Pay bursts only once`),
      kpiHTML("Max Transit Backlog", fmt(mp.max_backlog, 2), `b + r*(T1 + T2)`),
      kpiHTML("Inf-Conv Grid Err", fmtSci(mp.inf_conv_grid_err), `R_min=${fmt(mp.bottleneck_R, 1)}, T=${fmt(mp.total_latency_T, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Min-Plus Arrival Envelope alpha(t) & Concatenated Service Curve (beta1 (x) beta2)(t)", "ploke::tropical_bellman_minplus",
        renderLineSVG(mp.t_sweep, [
          { ys: mp.arrival_sweep, color: "--accent-warm" },
          { ys: mp.service_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Time t (Warm=Token-Bucket Arrival alpha, Green=Min-Plus Tandem Service Curve)" }),
        `<span class="badge ok">Min-Plus Network Calculus Certified: ${data.transit_minplus_certified}</span>`),
      cardHTML("PBOO Delay Advantage & Worst-Case Backlog Bounds", "urban::minplus_transit_network_calculus",
        renderBarSVG(["PBOO Delay", "Naive Delay", "PBOO Save", "Backlog B"],
          [mp.pboo_delay, mp.naive_delay, mp.pboo_delay_saving, mp.max_backlog],
          Math.max(14, mp.max_backlog * 1.2), "--accent-forest"),
        `<span>Tropical min-plus convolution eliminates redundant burst double-counting across tandem transit hubs.</span>`),
    ].join("");
  } else if (room === "noethergro") {
    const ng = data.noether;
    kpi.innerHTML = [
      kpiHTML("Growth g & Save s*", `${fmt(ng.growth_rate_g, 3)} / ${fmt(ng.optimal_saving_rate, 3)}`, `A=${fmt(ng.productivity_A, 2)}, rho=${fmt(ng.discount_rho, 2)}`),
      kpiHTML("Noether I1 / I2", `${fmt(ng.noether_I1_ratio, 3)} / ${fmt(ng.noether_I2_shadow_k, 2)}`, `Drift = ${fmtSci(ng.max_noether_drift)}`),
      kpiHTML("Weitzman Green NNP", fmt(ng.weitzman_nnp_t0, 4), `H_CV - rho*W err = ${fmtSci(ng.weitzman_nnp_err)}`),
      kpiHTML("Transversality (t=50)", fmt(ng.transversality_t50, 4), `Decays to 0 as t -> inf`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Balanced Capital Accumulation k(t) & Weitzman Hamiltonian H_CV(t)", "klimax::noether_growth_conservation",
        renderLineSVG(ng.t_sweep, [
          { ys: ng.capital_sweep, color: "--accent-forest" },
          { ys: ng.nnp_sweep, color: "--accent-warm" },
        ], { xLabel: "Time Horizon t (Green=Capital Stock k(t), Warm=Weitzman Green-NNP H_CV(t))" }),
        `<span class="badge ok">Sato-Noether Invariants Certified: ${data.sato_noether_certified}</span>`),
      cardHTML("Conservation Ratios, Saving Rate & Growth Speed", "economics::sato_noether_growth_invariants",
        renderBarSVG(["Save s*", "Growth 10g", "I1 = 10rho", "I2 / 25", "Transv/5"],
          [ng.optimal_saving_rate, 10 * ng.growth_rate_g, 10 * ng.noether_I1_ratio, ng.noether_I2_shadow_k / 25.0, ng.transversality_t50 / 5.0],
          1.4, "--accent-forest"),
        `<span>Lie scaling symmetry locks c(t)/k(t) == rho and lam(t)*k(t) == 1/rho with zero drift along optimal growth.</span>`),
    ].join("");
  } else if (room === "cheeger") {
    const ch = data.cheeger;
    kpi.innerHTML = [
      kpiHTML("Cheeger Conductance h_G", fmt(ch.cheeger_h_G, 4), `w / (6 + w)`),
      kpiHTML("Fiedler Eigenvalue lam2", fmt(ch.fiedler_lambda2, 4), `Eig res = ${fmtSci(ch.fiedler_eig_residual)}`),
      kpiHTML("Cheeger Sandwich", `[${fmt(ch.cheeger_lower, 3)}, ${fmt(ch.cheeger_upper, 3)}]`, `lam2/2 <= h_G <= sqrt(2*lam2)`),
      kpiHTML("Spectral Bisection", ch.exact_bisection_recovered ? "EXACT {0,1,2}|{3,4,5}" : "CHECK", `Bridge w = ${fmt(ch.bridge_weight_w, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Discrete Cheeger Sandwich across Inter-District Bridge Weight w", "phainein::fiedler_cheeger_partition",
        renderLineSVG(ch.w_sweep, [
          { ys: ch.sqrt_2lam2_sweep, color: "--accent-warm" },
          { ys: ch.h_G_sweep, color: "--accent-forest" },
          { ys: ch.lam2_half_sweep, color: "--accent-slate" },
        ], { ymin: 0, xLabel: "Bridge Weight w (Warm=sqrt(2*lam2), Green=Conductance h_G, Slate=lam2/2)" }),
        `<span class="badge ok">Cheeger Sandwich Certified: ${data.district_cheeger_certified}</span>`),
      cardHTML("Active Barbell Spectral Bounds & Conductance", "urban::spectral_district_partitioning",
        renderBarSVG(["lam2/2", "h_G Cut", "Fiedler lam2", "sqrt(2*lam2)"],
          [ch.cheeger_lower, ch.cheeger_h_G, ch.fiedler_lambda2, ch.cheeger_upper],
          Math.max(0.8, ch.cheeger_upper * 1.2), "--accent-forest"),
        `<span>Fiedler sign-partitioning isolates the exact minimal-conductance urban district boundary cleanly.</span>`),
    ].join("");
  } else if (room === "myersatt") {
    const tr = data.trade;
    kpi.innerHTML = [
      kpiHTML("First-Best vs VCG BB", `${fmt(tr.first_best_welfare, 4)} / ${fmt(tr.vcg_budget_balance, 4)}`, `IMPOSSIBLE (< 0)`),
      kpiHTML("Second-Best Welfare", fmt(tr.second_best_welfare, 4), `Eff = ${fmt(tr.second_best_eff_ratio * 100, 3)}% (27/32)`),
      kpiHTML("Active Budget BB(d)", fmt(tr.active_budget_balance, 4), tr.active_budget_feasible ? "BUDGET FEASIBLE" : "DEFICIT ZONE"),
      kpiHTML("Info Deadweight Loss", fmt(tr.info_deadweight_loss, 4), `Trade prob = ${fmt(tr.second_best_trade_prob, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Welfare W(delta) & Virtual Budget Balance BB(delta) across Trade Gap delta", "hermeneia::myerson_satterthwaite_trade",
        renderLineSVG(tr.delta_sweep, [
          { ys: tr.welfare_sweep, color: "--accent-forest" },
          { ys: tr.budget_sweep, color: "--accent-warm" },
        ], { xLabel: "Trade Threshold delta (Green=Welfare W, Warm=Budget BB crosses 0 at exact delta* = 1/4!)" }),
        `<span class="badge ok">Myerson-Satterthwaite Certified: ${data.bilateral_impossibility_certified}</span>`),
      cardHTML("First-Best Impossibility vs Chatterjee-Samuelson Second-Best", "economics::bilateral_trade_impossibility",
        renderBarSVG(["FirstBest", "SecondBest", "Active W", "DWL Loss", "|VCG Def|"],
          [tr.first_best_welfare, tr.second_best_welfare, tr.active_welfare, tr.info_deadweight_loss, Math.abs(tr.vcg_budget_balance)],
          Math.max(0.22, tr.first_best_welfare * 1.3), "--accent-warm"),
        `<span>Private information forces an unavoidable 5/32 efficiency loss to restore BIC/IR budget balance at delta* = 1/4.</span>`),
    ].join("");
  } else if (room === "fptdefault") {
    const f = data.fpt;
    kpi.innerHTML = [
      kpiHTML("Mean / Mode Time", `${fmt(f.mean_tau, 2)} / ${fmt(f.mode_tau, 2)}`, `Var = ${fmt(f.var_tau, 2)}`),
      kpiHTML("Péclet Number Pe", fmt(f.peclet_number, 3), `CV^2 = ${fmt(f.cv_squared, 3)}, Skew = ${fmt(f.skewness, 2)}`),
      kpiHTML("Laplace Price E[e^-rT]", fmt(f.laplace_transform, 4), `Backward ODE err = ${fmtSci(f.backward_ode_err)}`),
      kpiHTML("Early Default P(T<=E)", fmt(f.cdf_at_mean, 4), `Split p_up = ${fmt(f.splitting_prob_upper, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Inverse Gaussian Hitting-Time Density f(t) & Reflection CDF", "klimax::kramers_moyal_fpt",
        renderLineSVG(f.t_sweep, [
          { ys: f.cdf_sweep, color: "--accent-forest" },
          { ys: f.pdf_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Time t (Green=Reflection CDF P(tau<=t), Warm=Wald Density f(t))" }),
        `<span class="badge ok">First-Passage Default Certified: ${data.default_barrier_certified}</span>`),
      cardHTML("Default Timing & Martingale Pricing Observables", "economics::first_passage_default_barrier",
        renderBarSVG(["Mode", "Mean", "Pe", "Price", "CDF(Mean)"],
          [f.mode_tau, f.mean_tau, f.peclet_number, f.laplace_transform, f.cdf_at_mean],
          null, "--accent-warm"),
        `<span>Exact Kolmogorov backward ODE & splitting residuals verified to ${fmtSci(f.backward_ode_err + f.splitting_ode_err)}.</span>`),
    ].join("");
  } else if (room === "morseflow") {
    const m = data.morse;
    kpi.innerHTML = [
      kpiHTML("Critical Cells (c0,c1,c2)", `(${m.c0}, ${m.c1}, ${m.c2})`, `Betti = (${m.beta0}, ${m.beta1}, ${m.beta2})`),
      kpiHTML("Euler-Morse Sum", `${m.morse_euler_sum} == ${m.euler_chi}`, `Err = ${m.euler_morse_err}`),
      kpiHTML("Levee Breach Margin", fmt(m.cancellation_persistence, 3), m.cancellation_persistence > 0 ? "TWIN BASIN" : "SINGLE BASIN"),
      kpiHTML("Forman Gradient", m.gradient_acyclic ? "ACYCLIC EXACT" : "CYCLE", `Matched: ${m.matched_01} + ${m.matched_12}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Morse Pair Creation & Cancellation Persistence vs Basin Depth d", "ploke::discrete_morse_forman",
        renderLineSVG(m.d_sweep, [
          { ys: m.crit_total_sweep, color: "--accent-forest" },
          { ys: m.persistence_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Basin Depth d (Green=Total Critical Cells, Warm=Cancellation Margin)" }),
        `<span class="badge ok">Forman Morse Certified: ${data.watershed_morse_certified}</span>`),
      cardHTML("Weak & Strong Morse Cell Decomposition", "urban::morse_terrain_watershed_flow",
        renderBarSVG(["c0 Sinks", "c1 Saddles", "c2 Peaks", "beta0", "beta1", "beta2"],
          [m.c0, m.c1, m.c2, m.beta0, m.beta1, m.beta2],
          null, "--accent-forest"),
        `<span>Exact alternating sum c0 - c1 + c2 = chi = ${m.euler_chi} preserved across all basin creations.</span>`),
    ].join("");
  } else if (room === "renyirisk") {
    const ry = data.renyi;
    kpi.innerHTML = [
      kpiHTML("Active D_alpha(P||Q)", fmt(ry.d_alpha, 4), `alpha = ${fmt(ry.alpha, 2)}`),
      kpiHTML("KL / Chi2 / Max Div", `${fmt(ry.d_kl, 3)} / ${fmt(ry.d_chi2_renyi, 3)} / ${fmt(ry.d_infty, 3)}`, `Monotone order holds`),
      kpiHTML("DPI Contraction", fmt(ry.dpi_contraction, 4), `Coarse = ${fmt(ry.dpi_coarse_d_alpha, 4)}`),
      kpiHTML("Tail Amp D_a / D_KL", `${fmt(ry.tail_amplification_ratio, 3)}x`, `Add err = ${fmtSci(ry.additivity_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Rényi Divergence Monotonicity & Coarse-Graining DPI across alpha", "phainein::renyi_divergence_sandwiched",
        renderLineSVG(ry.alpha_sweep, [
          { ys: ry.d_alpha_sweep, color: "--accent-rose" },
          { ys: ry.coarse_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Order alpha (Rose=Fine 3-State D_alpha, Green=Coarse DPI Bound)" }),
        `<span class="badge ok">Rényi Tail-Risk Certified: ${data.tail_risk_certified}</span>`),
      cardHTML("Ordered Divergence Ladder (Hellinger -> Max-Div)", "economics::renyi_tail_risk_aggregation",
        renderBarSVG(["D_1/2", "D_KL", "D_2", "D_alpha", "D_inf"],
          [ry.d_half, ry.d_kl, ry.d_chi2_renyi, ry.d_alpha, ry.d_infty],
          null, "--accent-rose"),
        `<span>Bhattacharyya, chi^2, skew-symmetry and tensor additivity errors all < 1e-12.</span>`),
    ].join("");
  } else if (room === "schoolchoice") {
    const ch = data.choice;
    kpi.innerHTML = [
      kpiHTML("Boston Blocking Pairs", String(ch.boston_blocking_pairs), ch.boston_blocking_pairs > 0 ? "JUSTIFIED ENVY" : "None"),
      kpiHTML("DA Blocking Pairs", `${ch.student_da_blocking_pairs} / ${ch.school_da_blocking_pairs}`, `EXACT STABLE (${ch.da_rounds} rounds)`),
      kpiHTML("Max Manip Gain (Bos/DA)", `${ch.boston_max_manip_gain} / ${ch.student_da_max_manip_gain}`, `DA = STRATEGYPROOF`),
      kpiHTML("Lattice Polarization", `+${ch.lattice_student_advantage} / +${ch.lattice_school_advantage}`, `Student vs School DA`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Assigned Preference Rank per Student (1 = Best Choice)", "hermeneia::gale_shapley_deferred_choice",
        renderLineSVG(ch.student_axis, [
          { ys: ch.boston_rank_curve, color: "--accent-rose" },
          { ys: ch.da_rank_curve, color: "--accent-forest" },
          { ys: ch.school_da_rank_curve, color: "--accent-slate" },
        ], { ymin: 0.5, ymax: 3.5, xLabel: "Student ID (Rose=Boston, Green=Student-DA, Slate=School-DA)" }),
        `<span class="badge ok">School Choice Certified: ${data.school_choice_certified}</span>`),
      cardHTML("Stability, Manipulation & Lattice Polarization Audit", "urban::school_choice_boston_vs_da",
        renderBarSVG(["Bos Envy", "Bos Manip", "DA Envy", "DA Manip", "Lat Adv"],
          [ch.boston_blocking_pairs, ch.boston_max_manip_gain, ch.student_da_blocking_pairs, ch.student_da_max_manip_gain, ch.lattice_student_advantage],
          3.0, "--accent-forest"),
        `<span>Deferred Acceptance eliminates justified envy & strategic gaming across all 24 unilateral misreports.</span>`),
    ].join("");
  } else if (room === "maxplussync") {
    const sy = data.sync;
    kpi.innerHTML = [
      kpiHTML("Critical Headway lam", fmt(sy.maxplus_eigenvalue, 3), `Critical ${sy.critical_circuit_len}-cycle`),
      kpiHTML("2-Cycle / 3-Cycle Mean", `${fmt(sy.cycle2_mean, 2)} / ${fmt(sy.cycle3_mean, 2)}`, `Self dwell = ${fmt(sy.self_dwell, 1)}`),
      kpiHTML("Buffered Knock-On", fmt(sy.buffered_residual_delay, 2), `Shock ${fmt(sy.shock_delay, 1)} - Buf ${fmt(sy.buffer_slack, 1)}`),
      kpiHTML("Eigen & Kleene Err", fmtSci(sy.eigen_residual + sy.kleene_idempotent_err), `A (x) v == lam + v`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Tropical Eigenvalue Kink & Residual Delay vs Leg w20", "ploke::tropical_eigen_maxplus_sync",
        renderLineSVG(sy.w20_sweep, [
          { ys: sy.lambda_sweep, color: "--accent-forest" },
          { ys: sy.residual_delay_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Return Leg w20 (Green=Critical Headway lam, Warm=Residual Delay)" }),
        `<span class="badge ok">Max-Plus Sync Certified: ${data.rail_sync_certified}</span>`),
      cardHTML("Cycle Bottlenecks & Buffer Absorption (min)", "urban::maxplus_rail_buffer_propagation",
        renderBarSVG(["Self", "2-Cycle", "3-Cycle", "Headway", "Residual"],
          [sy.self_dwell, sy.cycle2_mean, sy.cycle3_mean, sy.maxplus_eigenvalue, sy.buffered_residual_delay],
          null, "--accent-forest"),
        `<span>Kleene star B* idempotency & eigenvector residual verified to machine zero.</span>`),
    ].join("");
  } else if (room === "boltzmannh") {
    const b = data.boltzmann;
    kpi.innerHTML = [
      kpiHTML("H(0) -> H(T) -> H_eq", `${fmt(b.H_init, 3)} -> ${fmt(b.H_final, 3)}`, `H_gibbs = ${fmt(b.H_gibbs, 3)}`),
      kpiHTML("Initial Dissipation dH/dt", fmt(b.dH_dt_init, 4), `Strict <= 0 H-Theorem`),
      kpiHTML("KL Decay D_KL(f||eq)", `${fmt(b.kl_init, 4)} -> ${fmt(b.kl_final, 4)}`, `Lyapunov err = ${fmtSci(b.kl_lyapunov_err)}`),
      kpiHTML("Mass / Wealth Drift", fmtSci(b.mass_conservation_err + b.energy_conservation_err), `U = ${fmt(b.mean_energy_U, 4)} (11/15)`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Boltzmann H(t) & Relative Entropy D_KL(f(t) || f_gibbs) Decay", "klimax::boltzmann_kinetic_h_theorem",
        renderLineSVG(b.t_sweep, [
          { ys: b.kl_sweep, color: "--accent-warm" },
          { ys: b.H_sweep, color: "--accent-forest" },
        ], { xLabel: "Time t (Warm=KL Lyapunov Distance >= 0, Green=Boltzmann H(t))" }),
        `<span class="badge ok">Boltzmann H-Theorem Certified: ${data.kinetic_wealth_certified}</span>`),
      cardHTML("Entropy Production & Conservation Audit", "economics::kinetic_wealth_boltzmann_h",
        renderBarSVG(["KL(0)", "KL(T)", "Entropy Gain", "|dH/dt(0)|"],
          [b.kl_init, b.kl_final, b.entropy_production_gain, Math.abs(b.dH_dt_init)],
          null, "--accent-warm"),
        `<span>Detailed balance holds identically at geometric Gibbs wealth (8,4,2,1)/15.</span>`),
    ].join("");
  } else if (room === "w2bary") {
    const by = data.bary;
    kpi.innerHTML = [
      kpiHTML("W2 Barycenter (m*, s*)", `(${fmt(by.bary_mean, 2)}, ${fmt(by.bary_std, 2)})`, `Var = ${fmt(by.bary_var, 2)}`),
      kpiHTML("Mixture Std vs Bary Std", `${fmt(by.mixture_std, 2)} vs ${fmt(by.bary_std, 2)}`, `Mix Var = ${fmt(by.mixture_var, 2)}`),
      kpiHTML("Variance Inflation == F", fmt(by.variance_inflation, 3), `Fréchet = ${fmt(by.frechet_objective, 3)}`),
      kpiHTML("Identity & Geodesic Err", fmtSci(by.inflation_identity_err + by.geodesic_speed_err), `W2 = ${fmt(by.w2_distance, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Sharp W2 Barycenter Std vs Blurred Mixture Std across lambda", "phainein::sinkhorn_barycenter_wasserstein",
        renderLineSVG(by.lam_sweep, [
          { ys: by.mix_std_sweep, color: "--accent-rose" },
          { ys: by.bary_std_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Mode Share lambda (Rose=Blurred Mixture Std, Green=W2 Geodesic Std)" }),
        `<span class="badge ok">W2 Barycenter Certified: ${data.multimodal_barycenter_certified}</span>`),
      cardHTML("Variance Blurring vs Exact Fréchet Transport Objective", "urban::wasserstein_multimodal_barycenter",
        renderBarSVG(["Bary Var", "Mix Var", "Inflation", "Fréchet Obj"],
          [by.bary_var, by.mixture_var, by.variance_inflation, by.frechet_objective],
          null, "--accent-rose"),
        `<span>Exact identity: Var_mix - (s*)^2 == lam*(1-lam)*W2^2 == Fréchet objective.</span>`),
    ].join("");
  } else if (room === "rubinstein") {
    const bg = data.barg;
    kpi.innerHTML = [
      kpiHTML("SPE Split (x1*, x2*)", `${fmt(bg.spe_x1, 3)} / ${fmt(bg.spe_x2, 3)}`, `S = ${fmt(bg.surplus_S, 1)}, 0 delay`),
      kpiHTML("BRW Nash Limit x1", fmt(bg.brw_nash_x1, 3), `d1=${fmt(bg.delta1, 2)}, d2=${fmt(bg.delta2, 2)}`),
      kpiHTML("First-Mover Premium", fmt(bg.first_mover_gap, 3), `Odd y1 = ${fmt(bg.odd_y1, 3)}`),
      kpiHTML("Indiff & T=40 Conv Err", fmtSci(bg.p1_indiff_err + bg.p2_indiff_err + bg.finite_conv_err), `Eff err = ${fmtSci(bg.efficiency_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Rubinstein SPE Share x1* vs BRW Nash Limit across Patience d1", "hermeneia::rubinstein_alternating_bargaining",
        renderLineSVG(bg.d1_sweep, [
          { ys: bg.x1_sweep, color: "--accent-forest" },
          { ys: bg.nash_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Firm Discount d1 (Green=Discrete SPE x1*, Warm=Continuous Nash)" }),
        `<span class="badge ok">Rubinstein SPE Certified: ${data.bargaining_certified}</span>`),
      cardHTML("Equilibrium Shares, Odd-Round Proposals & Nash Benchmark", "economics::rubinstein_subgame_bargaining",
        renderBarSVG(["SPE x1*", "SPE x2*", "Odd y1*", "Odd y2*", "BRW x1"],
          [bg.spe_x1, bg.spe_x2, bg.odd_y1, bg.odd_y2, bg.brw_nash_x1],
          null, "--accent-forest"),
        `<span>Shaked-Sutton indifference & immediate t=0 efficiency hold to machine precision.</span>`),
    ].join("");
  } else if (room === "evacflow") {
    const nw = data.network;
    kpi.innerHTML = [
      kpiHTML("Max-Flow == Min-Cut", `${fmt(nw.max_flow, 2)} == ${fmt(nw.min_cut_cap, 2)}`, `Gap = ${fmtSci(nw.duality_gap)}`),
      kpiHTML("Bridge Shadow Price", fmt(nw.bridge_shadow_price, 2), nw.bridge_is_binding ? "BRIDGE BINDING" : "UPSTREAM SATURATED"),
      kpiHTML("Residual Cut Size |S|", `${nw.cut_size_S} / 6 nodes`, `${nw.augmenting_paths} EK BFS paths`),
      kpiHTML("Kirchhoff & Slack Err", fmtSci(nw.max_conservation_err + nw.comp_slackness_err), `Exact analytic = ${fmt(nw.analytic_formula, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Max-Flow = Min-Cut Saturation Kink across Bridge Capacity cb", "ploke::graph_cut_maxflow_mincut",
        renderLineSVG(nw.cb_sweep, [
          { ys: nw.flow_sweep, color: "--accent-forest" },
          { ys: nw.cut_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Bridge Capacity cb (Coincident Max-Flow & Min-Cut saturate at cb*=s1-2)" }),
        `<span class="badge ok">Max-Flow Min-Cut Certified: ${data.evacuation_certified}</span>`),
      cardHTML("Active Evacuation Capacity & Cut Regime", "urban::urban_evacuation_maxflow_mincut",
        renderBarSVG(["Bridge cb", "Max-Flow", "Min-Cut", "Analytic", "Shadow*10"],
          [nw.bridge_cb, nw.max_flow, nw.min_cut_cap, nw.analytic_formula, nw.bridge_shadow_price * 10.0],
          null, "--accent-forest"),
        `<span>Ford-Fulkerson strong duality and complementary slackness certified across residual cut (S, T).</span>`),
    ].join("");
  } else if (room === "stochres") {
    const sr = data.sr;
    kpi.innerHTML = [
      kpiHTML("Optimal Noise D* = dV/2", fmt(sr.optimal_noise_D_star, 3), `Active D = ${fmt(sr.active_noise_D, 2)}`),
      kpiHTML("Active vs Peak SNR", `${fmt(sr.snr_active, 4)} / ${fmt(sr.snr_peak, 4)}`, `Eff = ${fmt(sr.snr_efficiency_ratio * 100, 1)}%`),
      kpiHTML("Low / High Noise Gain", `${fmt(sr.resonance_gain_vs_low, 2)}x / ${fmt(sr.resonance_gain_vs_high, 2)}x`, `Universal e^6/16`),
      kpiHTML("Peak Stationarity Err", fmtSci(sr.stationarity_err), `d2 ln SNR = ${fmt(sr.log_concavity_at_peak, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Stochastic Resonance Bell Curve SNR(D) & Kramers Rate r_K(D)", "klimax::stochastic_resonance_kramers",
        renderLineSVG(sr.D_sweep, [
          { ys: sr.snr_sweep, color: "--accent-rose" },
          { ys: sr.kramers_sweep, color: "--accent-slate" },
        ], { ymin: 0, vline: sr.optimal_noise_D_star, xLabel: "Noise D (Rose=SNR peaks at exact D*=dV/2, Slate=Kramers Rate)" }),
        `<span class="badge ok">Stochastic Resonance Certified: ${data.policy_resonance_certified}</span>`),
      cardHTML("Resonance SNR Across Noise Regimes (Low / Opt / Active / High)", "economics::stochastic_resonance_policy_signal",
        renderBarSVG(["Low D*/4", "Peak D*", "Active D", "High 4D*"],
          [sr.snr_low_noise, sr.snr_peak, sr.snr_active, sr.snr_high_noise],
          null, "--accent-rose"),
        `<span>Both too little and too much noise suppress detection; intermediate D* = dV/2 maximizes SNR.</span>`),
    ].join("");
  } else if (room === "hedgenash") {
    const m = data.mwu;
    kpi.innerHTML = [
      kpiHTML("Exact Minimax V*", fmt(m.minimax_value, 4), `p* = ${fmt(m.nash_p0_star, 4)}, Saddle err = ${fmtSci(m.saddle_err)}`),
      kpiHTML("Empirical Nash Gap", fmt(m.nash_duality_gap, 4), `Bound = ${fmt(2 * m.theoretical_regret_bound, 4)}`),
      kpiHTML("Avg Regret (Row / Col)", `${fmt(m.avg_regret_row, 4)} / ${fmt(m.avg_regret_col, 4)}`, `T = ${m.horizon_T}`),
      kpiHTML("Gap-Regret Identity Err", fmtSci(m.gap_regret_slack), `p_bar = ${fmt(m.emp_p0_bar, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Hedge MWU Zero-Sum Duality Gap Decay vs O(1/sqrt(T)) Bound", "phainein::matrix_multiplicative_weights",
        renderLineSVG(m.t_sweep, [
          { ys: m.bound_sweep, color: "--accent-slate" },
          { ys: m.gap_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Round t (Slate=Theoretical 2*Regret Bound, Green=Empirical Nash Gap)" }),
        `<span class="badge ok">Hedge Minimax Certified: ${data.hedge_nash_certified}</span>`),
      cardHTML("Minimax Payoff, Empirical Play & Regret Decomposition", "economics::hedge_regret_zero_sum_nash",
        renderBarSVG(["V* Exact", "Emp Val", "Nash Gap", "Row Reg", "Col Reg"],
          [m.minimax_value, m.emp_game_val, m.nash_duality_gap, m.avg_regret_row, m.avg_regret_col],
          null, "--accent-forest"),
        `<span>Freund-Schapire theorem certified: empirical duality gap equals exact sum of average regrets.</span>`),
    ].join("");
  } else if (room === "spencesig") {
    const sp = data.spence;
    kpi.innerHTML = [
      kpiHTML("Riley Band [e_min, e_max]", `[${fmt(sp.e_min_riley, 1)}, ${fmt(sp.e_max_sep, 1)}]`, `Width = ${fmt(sp.sep_interval_width, 1)}`),
      kpiHTML("Pooling vs Riley u_H", `${fmt(sp.w_pool, 2)} vs ${fmt(sp.u_H_riley, 2)}`, sp.pooling_pareto_dominates ? "PARETO PARADOX!" : "Sep Preferred"),
      kpiHTML("Threshold lam* = 1-tL/tH", fmt(sp.pareto_threshold_lam, 3), `Active lam = ${fmt(sp.high_share_lam, 2)}`),
      kpiHTML("Signaling DWL Waste", fmt(sp.signaling_dwl, 3), `Cho-Kreps breaks pool: ${sp.cho_kreps_breaks_pooling}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Pooling Wage vs Riley Separating Utility across High-Type Share", "hermeneia::spence_signaling_separating",
        renderLineSVG(sp.lam_sweep, [
          { ys: sp.w_pool_sweep, color: "--accent-warm" },
          { ys: sp.u_riley_sweep, color: "--accent-forest" },
        ], { vline: sp.pareto_threshold_lam, xLabel: "High Share lambda (Warm=Pooling Wage crosses Green=Riley u_H at lam*)" }),
        `<span class="badge ok">Spence Cho-Kreps Certified: ${data.signaling_certified}</span>`),
      cardHTML("Equilibrium Wages, Net Utilities & Deadweight Waste", "economics::spence_labor_credential_signaling",
        renderBarSVG(["w_pool", "u_H Riley", "u_L Riley", "DWL Waste"],
          [sp.w_pool, sp.u_H_riley, sp.u_L_riley, sp.signaling_dwl],
          null, "--accent-warm"),
        `<span>Above lam* = ${fmt(sp.pareto_threshold_lam, 2)}, Cho-Kreps destroys pooling even though both types strictly prefer it.</span>`),
    ].join("");
  } else if (room === "trafficca") {
    const ca = data.ca;
    kpi.innerHTML = [
      kpiHTML("Density vs Critical rho_c", `${fmt(ca.density_rho, 3)} / ${fmt(ca.critical_rho_c, 3)}`, ca.jammed_phase ? "JAMMED PHASE" : "FREE FLOW"),
      kpiHTML("Sim vs Exact Flux J", `${fmt(ca.simulated_flux_J, 4)} / ${fmt(ca.analytic_flux_J, 4)}`, `Err = ${fmtSci(ca.flux_diagram_err)}`),
      kpiHTML("Peak Capacity J_max", fmt(ca.max_capacity_J, 4), `Util = ${fmt(ca.capacity_utilization * 100, 1)}%`),
      kpiHTML("Mean Speed / Wave c", `${fmt(ca.mean_velocity, 2)} / ${fmt(ca.wave_speed, 1)}`, `Mass err = ${ca.mass_conservation_err}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Triangular Traffic Fundamental Diagram J(rho) & Velocity v(rho)", "ploke::cellular_automata_conservation",
        renderLineSVG(ca.rho_sweep, [
          { ys: ca.flux_sweep, color: "--accent-forest" },
          { ys: ca.velocity_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: ca.critical_rho_c, xLabel: "Density rho (Green=Triangular Flux J(rho), Warm=Speed v(rho))" }),
        `<span class="badge ok">Traffic CA Certified: ${data.traffic_ca_certified}</span>`),
      cardHTML("Microscopic CA Observables & Shockwave Sign", "urban::nagel_schreckenberg_fundamental_diagram",
        renderBarSVG(["Flux J", "J_max", "Speed v", "Wave c"],
          [ca.simulated_flux_J, ca.max_capacity_J, ca.mean_velocity, ca.wave_speed],
          null, "--accent-forest"),
        `<span>Discrete cellular automaton matches exact triangular diagram min(v_max*rho, 1-rho) to 0.0000.</span>`),
    ].join("");
  } else if (room === "thermolen") {
    const jc = data.jc;
    kpi.innerHTML = [
      kpiHTML("Thermo Length L", fmt(jc.thermo_length_L, 4), `lam: ${fmt(jc.lam0, 1)} -> ${fmt(jc.lam1, 1)}`),
      kpiHTML("Optimal vs Linear Work", `${fmt(jc.w_diss_optimal, 4)} / ${fmt(jc.w_diss_linear, 4)}`, `Ratio = ${fmt(jc.linear_over_opt_ratio, 3)}x`),
      kpiHTML("Geodesic Cost Saved", `${fmt(jc.geodesic_savings_frac * 100, 2)}%`, `P(W < dF) = ${fmt(jc.second_law_viol_prob, 3)}`),
      kpiHTML("Jarz & Crooks Err", fmtSci(jc.jarzynski_lhs_err + jc.crooks_symmetry_err), `Var(W) = ${fmt(jc.work_variance_opt, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Geodesic Optimal vs Linear-Ramp Dissipation across Duration tau", "klimax::jarzynski_crooks_work_bounds",
        renderLineSVG(jc.tau_sweep, [
          { ys: jc.w_lin_sweep, color: "--accent-rose" },
          { ys: jc.w_opt_sweep, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Transition Duration tau (Rose=Naive Linear Ramp, Green=Geodesic L^2/tau)" }),
        `<span class="badge ok">Jarzynski Length Certified: ${data.transition_bounds_certified}</span>`),
      cardHTML("Work Dissipation Bounds & Variance (FDT)", "economics::irreversible_transition_cost_bounds",
        renderBarSVG(["W_opt", "W_linear", "Saved", "Var(W)"],
          [jc.w_diss_optimal, jc.w_diss_linear, jc.w_diss_linear - jc.w_diss_optimal, jc.work_variance_opt],
          null, "--accent-rose"),
        `<span>Sivak-Crooks geodesic pacing strictly beats linear ramps for every transition lam1 > lam0.</span>`),
    ].join("");
  } else if (room === "csensor") {
    const cs = data.cs;
    kpi.innerHTML = [
      kpiHTML("L1 vs L2 Recovery Err", `${fmtSci(cs.l1_recovery_err)} / ${fmt(cs.l2_recovery_err, 3)}`, `EXACT L1 RECOVERY`),
      kpiHTML("Coherence mu vs Welch", `${fmt(cs.mutual_coherence_mu, 3)} / ${fmt(cs.welch_lower_bound, 3)}`, `ETF err = ${fmtSci(cs.tight_frame_err)}`),
      kpiHTML("Nullspace Ratio (NSP)", fmt(cs.nullspace_ratio, 3), cs.nsp_certified ? "STRICT < 1 (EXACT)" : "FAIL"),
      kpiHTML("L2 False-Alarm Leakage", fmt(cs.l2_false_alarm_leakage, 3), `L1 margin = ${fmt(cs.l1_vertex_margin, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("L2 Leakage Error & Mutual Coherence across Frame Cosine c", "phainein::compressed_sensing_rip_l1",
        renderLineSVG(cs.c_sweep, [
          { ys: cs.l2_err_sweep, color: "--accent-rose" },
          { ys: cs.mu_sweep, color: "--accent-slate" },
        ], { ymin: 0, vline: 0.5, xLabel: "Frame Cosine c (Rose=L2 Leakage Err, Slate=Coherence hits Welch 0.5)" }),
        `<span class="badge ok">Compressed Sensing Certified: ${data.sensor_recovery_certified}</span>`),
      cardHTML("Exact L1 Basis Pursuit vs Naive L2 Pseudoinverse Error", "urban::sparse_urban_sensor_l1_recovery",
        renderBarSVG(["L1 Err", "L2 Err", "False Leak", "L1 Margin"],
          [cs.l1_recovery_err, cs.l2_recovery_err, cs.l2_false_alarm_leakage, cs.l1_vertex_margin],
          null, "--accent-forest"),
        `<span>2 sensors recover 3-district sparse leaks with 0.0000 L1 error while L2 smears false alarms.</span>`),
    ].join("");
  } else if (room === "hotelling") {
    const h = data.hotelling;
    kpi.innerHTML = [
      kpiHTML("Active Price / Profit", `${fmt(h.active_price, 2)} / ${fmt(h.active_profit, 2)}`, `SPE: p=${fmt(h.spe_price, 1)}, pi=${fmt(h.spe_profit, 1)}`),
      kpiHTML("Strategic d(pi1)/da", fmt(h.strategic_loc_deriv, 3), `STRICT < 0 => MAX DIFF`),
      kpiHTML("Transport PoA Ratio", `${fmt(h.transport_poa_ratio, 2)}x`, `T(0)/T(1/4) == EXACT 4.0`),
      kpiHTML("Active vs Social T(a)", `${fmt(h.active_transport_cost, 3)} / ${fmt(h.social_min_transport, 3)}`, `Quad err = ${fmtSci(h.transport_quad_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Firm Profit pi(a) vs Consumer Transport Cost T(a) across Shift a", "hermeneia::hotelling_spatial_differentiation",
        renderLineSVG(h.a_sweep, [
          { ys: h.profit_sweep, color: "--accent-forest" },
          { ys: h.transport_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: 0.25, xLabel: "Inward Shift a (Green=Profit peaks at a=0, Warm=Transport min at a=0.25)" }),
        `<span class="badge ok">Hotelling Spatial Certified: ${data.hotelling_city_certified}</span>`),
      cardHTML("Maximal Differentiation SPE vs Social Planner Cost & Derivative", "urban::hotelling_linear_city_pricing",
        renderBarSVG(["SPE pi*", "Act pi", "T_eq", "T_soc", "d(pi)/da"],
          [h.spe_profit, h.active_profit, h.spe_transport_cost, h.social_min_transport, h.strategic_loc_deriv],
          null, "--accent-warm"),
        `<span>Quadratic transport drives stores to endpoints (0, 1), quadrupling social travel costs.</span>`),
    ].join("");
  } else if (room === "vasicek") {
    const ou = data.ou;
    kpi.innerHTML = [
      kpiHTML("Spot Yield Y(T) / R_inf", `${fmt(ou.spot_yield_Y * 100, 2)}% / ${fmt(ou.long_rate_R_inf * 100, 2)}%`, `Spread = ${fmt(data.term_spread_bps, 1)} bps`),
      kpiHTML("Bond Price P(0, T)", fmt(ou.bond_price_P, 4), `Duration B(T) = ${fmt(ou.B_T, 3)}`),
      kpiHTML("Convexity Bias", `${fmt(data.convexity_bias_bps, 1)} bps`, `OU gap lam_1 = ${fmt(ou.spectral_gap_lam1, 2)}`),
      kpiHTML("Riccati ODE Residual", fmtSci(ou.riccati_B_ode_err + ou.riccati_A_ode_err), `Stat var = ${fmtSci(ou.stationary_var)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Vasicek Spot Yield Curve Y(T) vs Conditional Mean E[r_T]", "klimax::ornstein_uhlenbeck_spectral",
        renderLineSVG(ou.T_sweep, [
          { ys: ou.yield_sweep, color: "--accent-forest" },
          { ys: ou.trans_mean_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Maturity T (Green=Vasicek Yield Y(T), Warm=OU Mean E[r_T])" }),
        `<span class="badge ok">Vasicek Affine Certified: ${data.vasicek_curve_certified}</span>`),
      cardHTML("Yield Curve Components (Percent Rates & Convexity Scale)", "economics::vasicek_yield_curve_spectral",
        renderBarSVG(["r0 (%)", "Y(T) (%)", "R_inf (%)", "r_bar (%)", "Conv (bps/10)"],
          [ou.r0 * 100, ou.spot_yield_Y * 100, ou.long_rate_R_inf * 100, ou.r_bar * 100, data.convexity_bias_bps / 10],
          null, "--accent-forest"),
        `<span>Affine Riccati ODEs certify exact convexity discount below long-run mean r_bar.</span>`),
    ].join("");
  } else if (room === "kirchtree") {
    const k = data.kirchhoff;
    kpi.innerHTML = [
      kpiHTML("Spanning Trees tau(G)", fmt(k.det_reduced_L, 2), `16-Tree Err = ${fmtSci(k.matrix_tree_err)}`),
      kpiHTML("Redundancy vs Ring", `${fmt(data.redundancy_over_ring, 2)}x`, `ln(tau) = ${fmt(k.tree_entropy_log, 3)}`),
      kpiHTML("Chord Criticality p_w", fmt(k.prob_chord_w, 4), `R_eff(0,2) = ${fmt(k.reff_chord_w, 4)}`),
      kpiHTML("Foster Sum sum(p_e)", fmt(k.foster_prob_sum, 4), `Err = ${fmtSci(k.foster_sum_err)} (Exact n-1=3)`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Kirchhoff Spanning-Tree Redundancy tau(w) Across Chord Conductance w", "ploke::laplacian_kirchhoff_spanning",
        renderLineSVG(k.w_sweep, [
          { ys: k.tau_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: k.chord_w, xLabel: "Main Chord Conductance w (Linear Matrix-Tree Growth 4(1+w)(1+c))" }),
        `<span class="badge ok">Kirchhoff Matrix-Tree Certified: ${data.grid_redundancy_certified}</span>`),
      cardHTML("Kirchhoff Edge Inclusion Probabilities (Foster Sum = 3.0)", "urban::spanning_tree_grid_redundancy",
        renderBarSVG(["p_cycle", "p_chord w", "p_cross c", "R_eff(w)", "Foster/3"],
          [k.prob_cycle_edge, k.prob_chord_w, k.prob_cross_c, k.reff_chord_w, k.foster_prob_sum / 3.0],
          1.15, "--accent"),
        `<span>Exact determinant det(L_red) matches all 16 spanning trees of K4 identically.</span>`),
    ].join("");
  } else if (room === "kalmanric") {
    const kl = data.kalman;
    kpi.innerHTML = [
      kpiHTML("Steady Kalman Gain K*", fmt(kl.kalman_gain_K, 4), `Prior P* = ${fmt(kl.prior_var_P, 3)}`),
      kpiHTML("Posterior MSE P_post", fmt(kl.posterior_var, 4), `Filtered ${fmt(data.noise_filtering_pct, 1)}% of R`),
      kpiHTML("Closed-Loop Eig |a(1-K*)|", fmt(Math.abs(kl.closed_loop_eig), 4), `STRICT < 1 (Stable)`),
      kpiHTML("DARE & Iter Conv Err", fmtSci(kl.dare_residual + kl.iter_conv_err), `Innov S = ${fmt(kl.innovation_var_S, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Kalman Gain K*(R) & Posterior Nowcast MSE across Noise R", "phainein::kalman_riccati_steady",
        renderLineSVG(kl.R_sweep, [
          { ys: kl.post_var_sweep, color: "--accent-warm" },
          { ys: kl.gain_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: kl.obs_noise_R, xLabel: "Survey Noise R (Warm=Posterior MSE, Green=Kalman Weight K*)" }),
        `<span class="badge ok">Kalman DARE Certified: ${data.nowcasting_certified}</span>`),
      cardHTML("Variance Decomposition: Shock Q, Noise R, Prior P* & Post MSE", "economics::kalman_macro_nowcasting_riccati",
        renderBarSVG(["Shock Q", "Noise R", "Prior P*", "Post MSE", "Gain K*"],
          [kl.process_Q, kl.obs_noise_R, kl.prior_var_P, kl.posterior_var, kl.kalman_gain_K],
          null, "--accent-forest"),
        `<span>Steady-state Riccati filtering beats raw observations R by ${fmt(data.noise_filtering_pct, 1)}%.</span>`),
    ].join("");
  } else if (room === "lemons") {
    const lm = data.lemons;
    kpi.innerHTML = [
      kpiHTML("Equilibrium Cutoff p*", fmt(lm.eq_cutoff_p, 4), `Full-trade alpha_c = ${fmt(lm.full_trade_alpha_c, 3)}`),
      kpiHTML("Market Volume Traded", `${fmt(data.market_volume_pct, 1)}%`, lm.complete_collapse ? "TOTAL COLLAPSE" : (lm.full_trade_achieved ? "FULL TRADE" : "PARTIAL UNRAVEL")),
      kpiHTML("Welfare Retained", `${fmt(data.welfare_retained_pct, 1)}%`, `DWL = ${fmt(data.deadweight_loss, 4)}`),
      kpiHTML("Fixed-Point & Iter Err", fmtSci(lm.fixed_point_err + lm.iter_conv_err), `q0 floor = ${fmt(lm.quality_floor_q0, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Traded Volume & Welfare Efficiency across Buyer Multiplier alpha", "hermeneia::akerlof_lemons_unraveling",
        renderLineSVG(lm.alpha_sweep, [
          { ys: lm.traded_frac_sweep, color: "--accent-forest" },
          { ys: lm.efficiency_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.05, vline: lm.full_trade_alpha_c, xLabel: "Buyer Ratio alpha (Green=Volume, Warm=Efficiency, Dashed=alpha_c)" }),
        `<span class="badge ok">Akerlof Unraveling Certified: ${data.lemons_certified}</span>`),
      cardHTML("First-Best Surplus vs Equilibrium Welfare & Adverse-Selection DWL", "economics::adverse_selection_lemons_collapse",
        renderBarSVG(["First-Best", "Eq Welfare", "DWL Loss", "Cutoff p*", "Vol Frac"],
          [lm.first_best_welfare, lm.eq_welfare, lm.adverse_sel_dwl, lm.eq_cutoff_p, lm.traded_fraction],
          null, "--accent-rose"),
        `<span>Quality floor q0 = ${fmt(lm.quality_floor_q0, 2)} lowers full-trade threshold from 2.00 to ${fmt(lm.full_trade_alpha_c, 3)}.</span>`),
    ].join("");
  } else if (room === "pagerank") {
    const pr = data.pr;
    kpi.innerHTML = [
      kpiHTML("Central Hub Share pi_0", `${fmt(pr.pi_exact[0] * 100, 2)}%`, `Feeder pi_3 = ${fmt(pr.pi_exact[3] * 100, 2)}%`),
      kpiHTML("Hub Dominance pi_0/pi_3", `${fmt(pr.hub_to_feeder_ratio, 3)}x`, `Damping alpha = ${fmt(pr.damping_alpha, 2)}`),
      kpiHTML("Dobrushin Gap 1-alpha", fmt(pr.spectral_gap_bound, 3), `Entropy H = ${fmt(pr.shannon_entropy, 3)} nats`),
      kpiHTML("Eigen & Power Err", fmtSci(pr.eigen_residual_l1 + pr.power_conv_err), `Sum err = ${fmtSci(pr.prob_sum_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Central Hub pi_0 vs Peripheral Feeder pi_3 across Damping alpha", "ploke::pagerank_perron_frobenius",
        renderLineSVG(pr.alpha_sweep, [
          { ys: pr.hub_pi0_sweep, color: "--accent-forest" },
          { ys: pr.feeder_pi3_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 0.5, vline: pr.damping_alpha, xLabel: "Damping alpha (Green=Central Hub -> 4/9, Warm=Feeder -> 1/9)" }),
        `<span class="badge ok">Perron-Frobenius Certified: ${data.hub_centrality_certified}</span>`),
      cardHTML("Exact Stationary PageRank Centrality Across 4 Urban Stations", "urban::pagerank_transit_hub_centrality",
        renderBarSVG(["Hub 0", "Ring 1", "Branch 2", "Feeder 3"],
          pr.pi_exact, 0.5, "--accent"),
        `<span>Exact rational formula matches power iteration to ${fmtSci(pr.power_conv_err)}.</span>`),
    ].join("");
  } else if (room === "goodwinlv") {
    const lv = data.lv;
    kpi.innerHTML = [
      kpiHTML("Center (u*, v*)", `(${fmt(lv.u_star, 2)}, ${fmt(lv.v_star, 2)})`, `Orbit avg = (${fmt(lv.orbit_avg_u, 2)}, ${fmt(lv.orbit_avg_v, 2)})`),
      kpiHTML("Cycle Energy H - H_min", fmt(lv.H_excess, 4), `H_init = ${fmt(lv.H_init, 3)}`),
      kpiHTML("Symplectic H Drift", fmtSci(lv.max_H_drift), `dH/dt err = ${fmtSci(lv.dH_dt_analytic_err)}`),
      kpiHTML("Linear Period T0", fmt(lv.linear_period_T0, 3), `Peaks: u=${fmt(lv.u_max_orbit, 2)}, v=${fmt(lv.v_max_orbit, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Symplectic Goodwin Cycle: Employment u(t) & Wage Share v(t)", "klimax::lotka_volterra_hamiltonian",
        renderLineSVG(lv.t_sweep, [
          { ys: lv.u_sweep, color: "--accent-forest" },
          { ys: lv.v_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Time t (Green=Employment u(t), Rose=Wage Share v(t))" }),
        `<span class="badge ok">Goodwin Hamiltonian Certified: ${data.goodwin_cycle_certified}</span>`),
      cardHTML("Equilibrium Center vs Symplectic Orbit Averages & Peaks", "economics::goodwin_growth_cycle_invariant",
        renderBarSVG(["u*", "avg u", "max u", "v*", "avg v", "max v"],
          [lv.u_star, lv.orbit_avg_u, lv.u_max_orbit, lv.v_star, lv.orbit_avg_v, lv.v_max_orbit],
          null, "--accent-forest"),
        `<span>Canonical Verlet integration preserves non-quadratic H(u,v) across the full closed orbit.</span>`),
    ].join("");
  } else if (room === "blackwell") {
    const bw = data.bw;
    kpi.innerHTML = [
      kpiHTML("Bayes Value V(P) -> V(Q)", `${fmt(bw.bayes_value_P, 3)} -> ${fmt(bw.bayes_value_Q, 3)}`, `Retained ${fmt(data.decision_value_retained * 100, 1)}%`),
      kpiHTML("Mutual Info I(P) -> I(Q)", `${fmt(bw.mi_bits_P, 3)} -> ${fmt(bw.mi_bits_Q, 3)} b`, `Destroyed = ${fmt(bw.mi_loss_bits, 4)} b`),
      kpiHTML("Zonoid Det Contraction", fmt(data.zonoid_contraction_factor, 3), `det(Q)=${fmt(bw.det_zonoid_Q, 3)} <= ${fmt(bw.det_zonoid_P, 3)}`),
      kpiHTML("Garbling Factor Err", fmtSci(bw.factorization_err), `Dominates = ${bw.blackwell_dominates}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Blackwell Decision Value V(Q) & Mutual Info I(Q) across Garbling eps", "phainein::blackwell_garbling_order",
        renderLineSVG(bw.eps_sweep, [
          { ys: bw.bayes_val_sweep, color: "--accent-forest" },
          { ys: bw.mi_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.0, vline: bw.garbling_eps, xLabel: "Garbling Noise eps (Green=Bayes Value, Warm=Mutual Info Bits)" }),
        `<span class="badge ok">Blackwell Order Certified: ${data.blackwell_certified}</span>`),
      cardHTML("Direct Comparison: Informative Experiment P vs Garbled Q = G*P", "economics::blackwell_information_dominance",
        renderBarSVG(["V(P)", "V(Q)", "I(P)", "I(Q)", "det(P)", "det(Q)"],
          [bw.bayes_value_P, bw.bayes_value_Q, bw.mi_bits_P, bw.mi_bits_Q, bw.det_zonoid_P, bw.det_zonoid_Q],
          1.05, "--accent"),
        `<span>Every stochastic garbling strictly contracts Bayes value, zonoid volume, and mutual info.</span>`),
    ].join("");
  } else if (room === "tiebout") {
    const tb = data.tiebout;
    kpi.innerHTML = [
      kpiHTML("Sorting Dividend dW", `+${fmt(tb.avg_sorting_gain, 4)}`, `KL Err = ${fmtSci(tb.kl_identity_err)}`),
      kpiHTML("Pareto Gains (H / L)", `+${fmt(tb.gain_high_type, 3)} / +${fmt(tb.gain_low_type, 3)}`, `Strict Pareto: ${tb.strict_pareto_gain}`),
      kpiHTML("Fiscal Divergence G_H/G_L", `${fmt(data.fiscal_divergence_ratio, 2)}x`, `Mix=${fmt(tb.G_mixed, 1)}, H=${fmt(tb.G_sorted_H, 1)}, L=${fmt(tb.G_sorted_L, 1)}`),
      kpiHTML("Taste KL Heterogeneity", fmt(data.taste_heterogeneity_kl, 4), `Samuelson err = ${fmtSci(tb.samuelson_mixed_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Tiebout Pareto Gains (High, Low, Mean) across High-Type Taste tH", "hermeneia::tiebout_fiscal_sorting",
        renderLineSVG(tb.tH_sweep, [
          { ys: tb.gain_H_sweep, color: "--accent-forest" },
          { ys: tb.gain_L_sweep, color: "--accent-warm" },
          { ys: tb.avg_gain_sweep, color: "--accent" },
        ], { ymin: 0, vline: tb.taste_high, xLabel: "High Taste tH (Green=High Gain, Warm=Low Gain, Blue=KL Mean Gain)" }),
        `<span class="badge ok">Tiebout KL Certified: ${data.tiebout_certified}</span>`),
      cardHTML("Public-Good Levels & Exact Per-Capita Sorting Dividends", "urban::tiebout_jurisdiction_sorting",
        renderBarSVG(["G_sorted L", "G_mixed", "G_sorted H", "Gain H", "Gain L"],
          [tb.G_sorted_L, tb.G_mixed, tb.G_sorted_H, tb.gain_high_type, tb.gain_low_type],
          null, "--accent-forest"),
        `<span>Aggregate foot-voting gain equals exact KL divergence theta_bar * D_KL(p || Uniform).</span>`),
    ].join("");
  } else if (room === "laguerre") {
    const lg = data.laguerre;
    kpi.innerHTML = [
      kpiHTML("Hub Quotas (q0,q1,q2)", `(${fmt(lg.target_q[0], 1)}, ${fmt(lg.target_q[1], 1)}, ${fmt(lg.target_q[2], 1)})`, `Match err = ${fmtSci(lg.quota_match_err)}`),
      kpiHTML("Kantorovich Duals w*", `(${fmt(lg.dual_weights_w[0], 1)}, 0, ${fmt(lg.dual_weights_w[2], 1)})`, `Radical err = ${fmtSci(lg.radical_axis_err)}`),
      kpiHTML("Total Commute Cost", fmt(lg.total_transport_cost, 3), `Voronoi min = ${fmt(lg.voronoi_min_cost, 1)}`),
      kpiHTML("Rebalance Excess Cost", `+${fmt(lg.capacity_cost_excess, 3)}`, `Boundaries: ${fmt(lg.b01, 2)}, ${fmt(lg.b12, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Semi-Discrete Quadratic Commute Cost across West Quota q0", "ploke::voronoi_power_laguerre",
        renderLineSVG(lg.q0_sweep, [
          { ys: lg.cost_sweep, color: "--accent-forest" },
        ], { ymin: 14, vline: lg.target_q[0], xLabel: "West Hub Quota q0 (Parabolic Minimum at Unweighted Voronoi q0=4)" }),
        `<span class="badge ok">Laguerre OT Certified: ${data.catchment_certified}</span>`),
      cardHTML("Service Hub Catchments & Kantorovich Dual Weight Shifts", "urban::laguerre_service_catchment",
        renderBarSVG(["Cell 0", "Cell 1", "Cell 2", "w0 / 4", "w2 / 4"],
          [lg.cell_len[0], lg.cell_len[1], lg.cell_len[2], lg.dual_weights_w[0] / 4.0, lg.dual_weights_w[2] / 4.0],
          null, "--accent"),
        `<span>Power-diagram radical axes b01=${fmt(lg.b01, 2)}, b12=${fmt(lg.b12, 2)} hit every capacity quota exactly.</span>`),
    ].join("");
  } else if (room === "brusselhopf") {
    const hp = data.hopf;
    kpi.innerHTML = [
      kpiHTML("Hopf Onset b_c = 1+a^2", fmt(hp.hopf_threshold_bc, 3), hp.in_limit_cycle_regime ? "LIMIT CYCLE ACTIVE" : "DAMPED FOCUS"),
      kpiHTML("Eigenvalue Re(lam)", fmt(hp.eig_real_part, 3), `tr(J)=${fmt(hp.jac_trace, 2)}, det=${fmt(hp.jac_det, 2)}`),
      kpiHTML("Cycle Amplitude (x)", fmt(hp.limit_cycle_amp_x, 3), `Period T_H = ${fmt(hp.hopf_period_TH, 2)}`),
      kpiHTML("Fixed Point (a, b/a)", `(${fmt(hp.x_star, 2)}, ${fmt(hp.y_star, 2)})`, `Residual = ${fmtSci(hp.fixed_point_err)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("RK4 Endogenous Business Cycle: Output x(t) & Capital Stock y(t)", "klimax::brusselator_hopf_bifurcation",
        renderLineSVG(hp.t_sweep, [
          { ys: hp.x_sweep, color: "--accent-forest" },
          { ys: hp.y_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Time t (Green=Output x(t), Warm=Capital/Inventory y(t))" }),
        `<span class="badge ok">Brusselator Hopf Certified: ${data.kaldor_hopf_certified}</span>`),
      cardHTML("Bifurcation Stability Metrics & Sustained Cycle Amplitude", "economics::kaldor_hopf_business_cycle",
        renderBarSVG(["Drive b", "Onset bc", "tr(J)", "det(J)", "Amp x"],
          [hp.param_b, hp.hopf_threshold_bc, hp.jac_trace, hp.jac_det, hp.limit_cycle_amp_x],
          null, "--accent-rose"),
        `<span>Crossing b > 1 + a^2 flips tr(J) positive, spawning self-sustaining Kaldor business cycles.</span>`),
    ].join("");
  } else if (room === "kellymi") {
    const ks = data.ks;
    kpi.innerHTML = [
      kpiHTML("Kelly Gain Delta g*", `${fmt(ks.kelly_growth_gain, 4)} b`, `Exact I(X;Y) = ${fmt(ks.mutual_info_bits, 4)} b`),
      kpiHTML("Kelly-Shannon Err", fmtSci(ks.kelly_mi_err), `1-for-1 bit conversion`),
      kpiHTML("Growth (No / With Info)", `${fmt(ks.kelly_no_info_bits, 3)} / ${fmt(ks.kelly_with_info_bits, 3)}`, `H(X|Y) = ${fmt(ks.cond_entropy_bits, 3)} b`),
      kpiHTML("10-Round Wealth Mult", `${fmt(ks.doubling_factor_10, 2)}x`, `2^(10 * g*(X|Y))`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Kelly Growth Gain Delta g*(q) == Mutual Info I(X;Y) across Error q", "phainein::kelly_shannon_side_info",
        renderLineSVG(ks.q_sweep, [
          { ys: ks.kelly_gain_sweep, color: "--accent-forest" },
          { ys: ks.mi_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.05, vline: ks.signal_error_q, xLabel: "Forecast Error q (Coincident Kelly Gain & Shannon Mutual Info)" }),
        `<span class="badge ok">Kelly-Shannon Certified: ${data.kelly_shannon_certified}</span>`),
      cardHTML("Entropy & Log2-Compounding Rate Decomposition (Bits)", "economics::value_of_side_information_kelly",
        renderBarSVG(["H(X)", "H(X|Y)", "I(X;Y)", "g*(X)", "g*(X|Y)"],
          [ks.entropy_X_bits, ks.cond_entropy_bits, ks.mutual_info_bits, ks.kelly_no_info_bits, ks.kelly_with_info_bits],
          1.05, "--accent-forest"),
        `<span>Posterior Kelly betting extracts 100.0% of side-information mutual information into growth.</span>`),
    ].join("");
  } else if (room === "airportshap") {
    const gm = data.game;
    kpi.innerHTML = [
      kpiHTML("Total Runway Budget", fmt(gm.total_cost_c3, 1), `Sum phi = ${fmt(gm.sum_shapley, 1)} (Err=${fmtSci(gm.efficiency_err)})`),
      kpiHTML("Commuter / Widebody", `${fmt(gm.shapley_phi[0], 2)} / ${fmt(gm.shapley_phi[3], 2)}`, `Jumbo share = ${fmt(gm.jumbo_share_frac * 100, 1)}%`),
      kpiHTML("24-Perm Shapley Err", fmtSci(gm.perm_shapley_err), `Exact O(n) == 4! permutations`),
      kpiHTML("Core Stability (15 Coal.)", gm.in_core ? "0 BLOCKS (IN CORE)" : "BLOCKED", `Min slack = ${fmt(gm.min_core_slack, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Standalone Runway Requirement vs Fair Shapley Charge by Class", "hermeneia::shapley_airport_cost_game",
        renderLineSVG(gm.class_axis, [
          { ys: gm.req_curve, color: "--accent-warm" },
          { ys: gm.shapley_curve, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Aircraft Class 1..4 (Warm=Standalone Cost c_i, Green=Shapley Charge phi_i)" }),
        `<span class="badge ok">Airport Core Certified: ${data.runway_sharing_certified}</span>`),
      cardHTML("Exact Littlechild-Owen Shapley Charges by Aircraft Tier", "urban::airport_runway_cost_sharing",
        renderBarSVG(["Commuter", "Regional", "Narrow", "Widebody"],
          gm.shapley_phi, null, "--accent-forest"),
        `<span>Every one of the 15 non-empty aircraft coalitions strictly saves vs building solo.</span>`),
    ].join("");
  } else if (room === "mengerpath") {
    const mg = data.menger;
    kpi.innerHTML = [
      kpiHTML("Disjoint Paths == Cut", `${mg.surviving_corridors} == ${mg.min_cut_bottleneck}`, `Menger gap = ${mg.menger_duality_gap} (Whitney OK)`),
      kpiHTML("Cross-Tie Reroute Gain", `+${mg.rerouting_gain_corridors} corridor`, `No-tie baseline = ${mg.baseline_no_tie_corridors} / ${mg.trunks}`),
      kpiHTML("Surviving Throughput", `${fmt(mg.surviving_throughput_kph, 1)} kph`, `vs ${fmt(mg.baseline_throughput_kph, 1)} kph isolated`),
      kpiHTML("Resilience Ratio", `${fmt(mg.resilience_ratio * 100, 1)}%`, mg.n_minus_2_secure ? "N-2 SECURE" : (mg.n_minus_1_secure ? "N-1 SECURE" : "CRITICAL")),
    ].join("");
    grid.innerHTML = [
      cardHTML("Corridor Connectivity Degradation: Cross-Ties vs Isolated Trunks", "ploke::menger_connectivity_paths",
        renderLineSVG(mg.fault_axis, [
          { ys: mg.degradation_with_ties, color: "--accent-forest" },
          { ys: mg.degradation_no_ties, color: "--accent-rose" },
        ], { ymin: 0, ymax: mg.trunks + 0.5, vline: mg.staggered_faults, xLabel: "Staggered Faults f (Green=With Cross-Ties, Rose=Isolated Trunks)" }),
        `<span class="badge ok">Menger Duality Certified: ${data.menger_certified}</span>`),
      cardHTML("Active Fault Resilience & Rerouting Gain Comparison", "urban::k_disjoint_corridor_redundancy",
        renderBarSVG(["Trunks k", "With Ties", "Min Cut", "No Ties", "Gain"],
          [mg.trunks, mg.surviving_corridors, mg.min_cut_bottleneck, mg.baseline_no_tie_corridors, mg.rerouting_gain_corridors],
          null, "--accent-forest"),
        `<span>Lateral cross-ties unlock edge-disjoint detours across staggered opposite-side faults.</span>`),
    ].join("");
  } else if (room === "swifthoh") {
    const pt = data.pattern;
    kpi.innerHTML = [
      kpiHTML("Subcenter Spacing lam*", `${fmt(pt.subcenter_spacing_km, 2)} km`, `${fmt(pt.predicted_subcenters, 1)} centers along corridor`),
      kpiHTML("Roll Amplitude / Energy", `${fmt(pt.density_contrast_amplitude, 3)} / -${fmt(pt.morphogenetic_energy_drop, 4)}`, pt.is_polycentric ? "POLYCENTRIC ACTIVE" : "MONOCENTRIC"),
      kpiHTML("Eckhaus Band Ratio", fmt(pt.eckhaus_band_ratio, 4), `Universal 1/sqrt(3) = 0.5774`),
      kpiHTML("Probe Growth sigma(k)", fmt(pt.probe_growth_rate, 4), pt.probe_eckhaus_stable ? "ECKHAUS STABLE" : (pt.probe_in_neutral_band ? "ECKHAUS UNSTABLE" : "DAMPED")),
    ].join("");
    grid.innerHTML = [
      cardHTML("Swift-Hohenberg Linear Dispersion Spectrum sigma(k) = r - (k^2-k0^2)^2", "klimax::swift_hohenberg_pattern",
        renderLineSVG(pt.k_grid, [
          { ys: pt.growth_rate_grid, color: "--accent-forest" },
        ], { vline: roomState.swifthoh.preferred_wavenumber_k0, xLabel: "Spatial Wavenumber k (Peak Growth at Preferred k0)" }),
        `<span class="badge ok">Swift-Hohenberg Certified: ${data.pattern_certified}</span>`),
      cardHTML("Neutral Band vs Secondary Eckhaus Stability Boundaries", "urban::urban_polycentric_pattern_scale",
        renderBarSVG(["k_neut lo", "k_eck lo", "k_eck hi", "k_neut hi", "Amp A*"],
          [pt.k_neutral_lo, pt.k_eckhaus_lo, pt.k_eckhaus_hi, pt.k_neutral_hi, pt.density_contrast_amplitude],
          null, "--accent"),
        `<span>Eckhaus secondary instability carves a 1/sqrt(3) core inside the neutral Busse balloon.</span>`),
    ].join("");
  } else if (room === "markowitz") {
    const mk = data.mk;
    kpi.innerHTML = [
      kpiHTML("GMV Risk / Weight w1", `${fmt(mk.sigma_gmv * 100, 2)}% / ${fmt(mk.w_gmv_1, 3)}`, `Dominates both assets: ${mk.gmv_dominates_assets}`),
      kpiHTML("Max Sharpe Tangency", fmt(mk.max_sharpe_ratio, 4), `mu=${fmt(mk.mu_tan * 100, 1)}%, sig=${fmt(mk.sigma_tan * 100, 1)}%`),
      kpiHTML("CML Risk Saved", `-${fmt(mk.cml_risk_reduction * 100, 2)}%`, `Risky=${fmt(mk.target_sigma * 100, 2)}% -> CML=${fmt(mk.cml_sigma_at_target * 100, 2)}%`),
      kpiHTML("Hyperbola & KKT Err", fmtSci(mk.hyperbola_residual + mk.kkt_residual), `Two-fund alpha = ${fmt(mk.two_fund_alpha, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Markowitz Risk-Return Efficient Frontier Hyperbola", "phainein::markowitz_efficient_frontier",
        renderLineSVG(mk.frontier_sigma, [
          { ys: mk.frontier_mu, color: "--accent-forest" },
        ], { vline: mk.sigma_tan, xLabel: "Portfolio Volatility sigma (Dashed = Tangency Max-Sharpe sigma)" }),
        `<span class="badge ok">Two-Fund Separation Certified: ${data.markowitz_certified}</span>`),
      cardHTML("Portfolio Volatilities (Percent) & Optimal Weights Comparison", "economics::markowitz_two_fund_separation",
        renderBarSVG(["GMV sig%", "Target%", "CML sig%", "Tan sig%", "Sharpe*10"],
          [mk.sigma_gmv * 100, mk.target_sigma * 100, mk.cml_sigma_at_target * 100, mk.sigma_tan * 100, mk.max_sharpe_ratio * 10],
          null, "--accent-forest"),
        `<span>Every efficient risky portfolio spans linearly from GMV and Tangency with 0.0000 KKT residual.</span>`),
    ].join("");
  } else if (room === "coasebar") {
    const cs = data.coase;
    kpi.innerHTML = [
      kpiHTML("Coase Quantities (P / V)", `${fmt(cs.q_polluter_rights, 2)} / ${fmt(cs.q_victim_rights, 2)}`, `First-Best q* = ${fmt(cs.q_first_best, 2)} (LF=${fmt(cs.q_laissez_faire, 1)})`),
      kpiHTML("Invariance Wedge qP-qV", fmt(cs.invariance_wedge, 3), cs.coase_invariance_holds ? "EXACT COASE INVARIANCE" : "FRICTION WEDGE"),
      kpiHTML("Pigouvian Equivalence", `tau* = ${fmt(cs.pigouvian_tax_rate, 1)}`, `q_Pigou = ${fmt(cs.q_pigouvian_tax, 2)} == q*`),
      kpiHTML("Deadweight Loss (LF / P)", `${fmt(cs.dwl_laissez_faire, 1)} / ${fmt(cs.dwl_polluter_rights, 1)}`, `Nash T_P=${fmt(cs.nash_transfer_polluter_rights, 1)}, T_V=${fmt(cs.nash_transfer_victim_rights, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Property-Rights Invariance Wedge q_P - q_V across Friction kappa", "hermeneia::coase_theorem_bargaining",
        renderLineSVG(cs.kappa_grid, [
          { ys: cs.wedge_grid, color: "--accent-rose" },
        ], { ymin: 0, vline: roomState.coasebar.transaction_cost_kappa, xLabel: "Transaction Cost kappa (Zero Wedge at kappa=0 => Exact Coase Theorem)" }),
        `<span class="badge ok">Coase Theorem Certified: ${data.coase_certified}</span>`),
      cardHTML("Equilibrium Output Across Property-Rights & Pigouvian Regimes", "urban::coase_externality_property_rights",
        renderBarSVG(["Laissez-F", "Polluter P", "First-Best", "Pigou Tax", "Victim V"],
          [cs.q_laissez_faire, cs.q_polluter_rights, cs.q_first_best, cs.q_pigouvian_tax, cs.q_victim_rights],
          null, "--accent-warm"),
        `<span>Zero transaction costs collapse Polluter and Victim regimes onto first-best q* = ${fmt(cs.q_first_best, 1)}.</span>`),
    ].join("");
  } else if (room === "blackscholes") {
    const bs = data.bs;
    kpi.innerHTML = [
      kpiHTML("Call / Put Price", `${fmt(bs.call_price, 3)} / ${fmt(bs.put_price, 3)}`, `Time val = ${fmt(data.time_value_call, 3)}`),
      kpiHTML("Delta (C / P)", `${fmt(bs.delta_call, 4)} / ${fmt(bs.delta_put, 4)}`, `Gamma = ${fmt(bs.gamma, 4)} > 0`),
      kpiHTML("Vega / Theta", `${fmt(bs.vega, 2)} / ${fmt(bs.theta_call, 2)}`, `Rho = ${fmt(bs.rho_call, 2)}`),
      kpiHTML("PDE & Parity Residual", fmtSci(bs.pde_residual + bs.put_call_parity_err), `d1=${fmt(bs.d1, 2)}, d2=${fmt(bs.d2, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Black-Scholes Call Value C(S) Across Spot Price S", "klimax::feynman_kac_black_scholes",
        renderLineSVG(bs.S_sweep, [
          { ys: bs.call_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: bs.spot_S, xLabel: "Spot Price S (Convex Feynman-Kac Pricing Profile)" }),
        `<span class="badge ok">Black-Scholes PDE Certified: ${data.bs_pde_certified}</span>`),
      cardHTML("Option Prices & Analytical Greeks Profile", "economics::black_scholes_greeks_pde",
        renderBarSVG(["Call C", "Put P", "Vega", "Theta", "Delta*10"],
          [bs.call_price, bs.put_price, bs.vega, bs.theta_call, bs.delta_call * 10.0],
          null, "--accent-forest"),
        `<span>Exact Feynman-Kac PDE and Put-Call parity hold identically to machine precision.</span>`),
    ].join("");
  } else if (room === "kuramotosync") {
    const km = data.kuramoto;
    kpi.innerHTML = [
      kpiHTML("Order Parameter r(K)", fmt(km.order_param_r, 4), km.phase_locked ? "PHASE LOCKED" : "DESYNCHRONIZED"),
      kpiHTML("Stability Margin K/Kc", `${fmt(data.sync_stability_margin, 2)}x`, `Kc = 2*w = ${fmt(km.critical_Kc, 2)}`),
      kpiHTML("Locked Lag / Eigenval", `${fmt(km.locked_phase_lag, 3)} rad / ${fmt(km.stability_eig, 3)}`, `Coherence = ${fmt(data.phase_coherence_pct, 1)}%`),
      kpiHTML("RK4 Lock Residual", fmtSci(km.rk4_lock_err), `RK4 final r = ${fmt(km.rk4_final_r, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Kuramoto Synchronization Order Parameter r(K) & Phase Lag", "ploke::kuramoto_spectral_sync",
        renderLineSVG(km.K_sweep, [
          { ys: km.r_sweep, color: "--accent-forest" },
          { ys: km.lag_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: km.critical_Kc, xLabel: "Coupling K (Green=Order r(K) jumps at Kc, Warm=Phase Lag psi)" }),
        `<span class="badge ok">Kuramoto Sync Certified: ${data.grid_sync_certified}</span>`),
      cardHTML("Bimodal Microgrid Coupling, Coherence & Stability Eigenvalue", "urban::smart_grid_kuramoto_sync",
        renderBarSVG(["K / Kc", "Order r", "RK4 r", "Lag psi", "Eig lam"],
          [data.sync_stability_margin, km.order_param_r, km.rk4_final_r, km.locked_phase_lag, km.stability_eig],
          null, "--accent"),
        `<span>Live 1,200-step 4-oscillator RK4 locks onto exact bimodal order parameter r = ${fmt(km.order_param_r, 4)}.</span>`),
    ].join("");
  } else if (room === "jsmetric") {
    const js = data.js;
    kpi.innerHTML = [
      kpiHTML("JS Metric d_JS (Bits)", fmt(js.js_distance_bits, 4), `D_JS = ${fmt(js.js_bits, 4)} bits <= 1.0`),
      kpiHTML("Pinsker-Lin Sandwich", js.sandwich_holds ? "HOLDS STRICTLY" : "FAIL", `LB=${fmt(js.pinsker_lower_nats, 3)} <= ${fmt(js.js_nats, 3)} <= ${fmt(js.lin_upper_nats, 3)}`),
      kpiHTML("Triangle Slack (dPR+dRQ-dPQ)", `+${fmt(js.triangle_slack, 4)}`, `Endres-Schindelin Metric OK`),
      kpiHTML("Symm & Ent Identity Err", fmtSci(js.symmetry_err + js.entropy_identity_err), `TV(P, Q) = ${fmt(js.tv_distance, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Jensen-Shannon Metric d_JS & Total Variation across Shift lambda", "phainein::jensen_shannon_metric",
        renderLineSVG(js.lam_sweep, [
          { ys: js.djs_sweep, color: "--accent-forest" },
          { ys: js.tv_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 0.75, vline: js.regime_shift_lam, xLabel: "Regime Shift lambda (Green=JS Metric Bits, Warm=Total Variation)" }),
        `<span class="badge ok">JS Metric Certified: ${data.regime_metric_certified}</span>`),
      cardHTML("Pinsker-Lin Divergence Bounds & Endres-Schindelin Triangle Slack", "economics::distributional_js_regime_distance",
        renderBarSVG(["Pinsker LB", "D_JS nats", "Lin UB", "TV(P,Q)", "Tri Slack"],
          [js.pinsker_lower_nats, js.js_nats, js.lin_upper_nats, js.tv_distance, js.triangle_slack],
          null, "--accent-forest"),
        `<span>Square root of Jensen-Shannon divergence satisfies exact Hilbertian metric axioms.</span>`),
    ].join("");
  } else if (room === "clarkepivot") {
    const cl = data.clarke;
    kpi.innerHTML = [
      kpiHTML("Park Decision & Surplus", cl.project_built ? `BUILT (+${fmt(cl.total_net_surplus, 1)})` : `REJECT (${fmt(cl.total_net_surplus, 1)})`, `Sum v = ${fmt(cl.total_valuation, 1)} vs C = ${fmt(cl.project_cost_C, 1)}`),
      kpiHTML("Clarke Pivot Tax Burn", fmt(cl.total_pivot_revenue, 2), `${cl.pivotal_count} pivotal district(s) · No deficit`),
      kpiHTML("Exhaustive DSIC Gain", fmtSci(cl.max_misreport_gain), `Truthful dominant: ${cl.dsic_verified}`),
      kpiHTML("District Pivot Taxes", `[${cl.pivot_taxes.map((x) => fmt(x, 0)).join(", ")}]`, `Share ci = ${fmt(cl.cost_share_ci, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Net Social Surplus & Clarke Pivot Tax Burn across Park Cost C", "hermeneia::clarke_groves_public_goods",
        renderLineSVG(cl.cost_sweep, [
          { ys: cl.surplus_sweep, color: "--accent-forest" },
          { ys: cl.tax_sweep, color: "--accent-rose" },
        ], { vline: cl.project_cost_C, xLabel: "Park Cost C (Green=Net Surplus Sum v - C, Rose=Clarke Pivot Tax Burn)" }),
        `<span class="badge ok">Clarke-Groves DSIC Certified: ${data.park_mechanism_certified}</span>`),
      cardHTML("District Net Valuations vs Clarke Pivot Taxes", "urban::pivotal_public_park_mechanism",
        renderBarSVG(["n0", "n1", "n2", "n3", "Tax Sum"],
          [cl.net_vals[0], cl.net_vals[1], cl.net_vals[2], cl.net_vals[3], cl.total_pivot_revenue],
          null, "--accent-warm"),
        `<span>Only pivotal districts whose presence flips the civic decision pay the exact external harm.</span>`),
    ].join("");
  } else if (room === "reentryhelix") {
    kpi.innerHTML = [
      kpiHTML("Growth Factor lambda", fmt(data.growth_factor_lambda, 3), data.anti_arrest_active ? `Anti-arrest ACTIVE (+${fmt(data.anti_arrest_margin, 3)})` : (data.remelt_erased ? "REMELT ERASED" : "Sub-critical archive")),
      kpiHTML("Goldilocks Factor G", fmt(data.goldilocks_factor, 3), `Peak at E* = ${fmt(data.optimal_flood_energy, 2)}`),
      kpiHTML("Helix vs Archive C_N", `${fmt(data.helix_complexity_cn, 1)} vs ${fmt(data.passive_archive_cn, 1)}`, `Expansion = ${fmt(data.expansion_ratio, 2)}x`),
      kpiHTML("Passive Archive Ceiling", fmt(data.passive_archive_ceiling, 2), `Remelt reset = ${fmt(data.remelt_complexity_cn, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Constitutive Re-Entry Helix vs Passive Archive Across Cycles", "klimax::constitutive_reentry_helix",
        renderLineSVG(data.cycle_xs, [
          { ys: data.cycle_helix, color: "--accent-forest" },
          { ys: data.cycle_archive, color: "--accent-warm" },
        ], { xLabel: "Cycle n (Green=Constitutive Re-Entry Helix, Warm=Passive Archive B0)" }),
        `<span class="badge ok">Goldilocks Band: ${data.in_goldilocks_band}</span>`),
      cardHTML("Goldilocks Dome & Final Complexity Across Driving Energy E_cyc", "urban::alluvial_morphodynamic_reentry",
        renderLineSVG(data.e_sweep, [
          { ys: data.helix_sweep, color: "--accent-forest" },
          { ys: data.archive_sweep, color: "--accent-rose" },
        ], { vline: data.flood_cycle_energy, xLabel: "Cyclic Energy E_cyc (Green=Helix C_N, Rose=Archive Ceiling)" }),
        `<span>Non-erasing constitutive re-entry defeats equilibrium arrest inside E_act < E_cyc < E_erase.</span>`),
    ].join("");
  } else if (room === "cyclicholonomy") {
    kpi.innerHTML = [
      kpiHTML("Enclosed Loop Area A", fmt(data.enclosed_area, 3), data.scallop_trapped ? "SCALLOP TRAPPED (A=0)" : `Chiral flip = ${fmt(data.chiral_reversed_area, 3)}`),
      kpiHTML("Back-Reacted Psi_N", fmt(data.backreacted_psi_n, 3), `Linear = ${fmt(data.linear_accumulated_phase, 3)} (${fmt(data.backreaction_amplification, 2)}x)`),
      kpiHTML("Single-Cycle Phase", fmt(data.single_cycle_phase, 4), `Non-Abelian ||[X,Y]||_F = ${fmt(data.commutator_frobenius_norm, 3)}`),
      kpiHTML("Chiral Ratchet Drift", fmt(data.net_chiral_ratchet_drift, 3), `State-dependent A(lambda; Psi_n)`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Back-Reacting State-Dependent vs Linear Geometric Phase", "ploke::cyclic_holonomy_geometric_phase",
        renderLineSVG(data.cycle_xs, [
          { ys: data.cycle_psi_backreacted, color: "--accent-forest" },
          { ys: data.cycle_psi_linear, color: "--accent-warm" },
        ], { xLabel: "Seasonal Cycle n (Green=Back-Reacted Psi_n, Warm=Abelian Linear)" }),
        `<span class="badge ok">Geo-Scallop Escaped: ${!data.scallop_trapped}</span>`),
      cardHTML("Enclosed Driving Loop Area Across Phase Lag delta", "urban::cyclic_landscape_holonomy",
        renderLineSVG(data.delta_xs, [
          { ys: data.area_sweep, color: "--accent-forest" },
          { ys: data.phase_sweep, color: "--accent-rose" },
        ], { vline: data.monsoon_phase_lag_rad, xLabel: "Phase Lag delta rad (Green=Loop Area A, Rose=Single-Cycle Phase)" }),
        `<span>Phase lag delta = +/-pi/2 collapses enclosed area to zero (Geo-Scallop trap).</span>`),
    ].join("");
  } else if (room === "paretohasse") {
    kpi.innerHTML = [
      kpiHTML("Pareto Frontier |F|", `${data.frontier_count} / ${data.item_count}`, `${data.dominated_count} dominated · ${data.pareto_missed_by_scalar} missed by scalar`),
      kpiHTML("Hasse Cover vs Dom", `${data.hasse_cover_edges} / ${data.strict_dominance_edges}`, `Antichain internal edges = ${data.frontier_internal_edges}`),
      kpiHTML("Incomparable Pairs", `${data.incomparable_pairs}`, `True partial order (non-total)`),
      kpiHTML("Scalar Winner Index", `Regime #${data.scalar_winner_index}`, `Score = ${fmt(data.scalar_winner_score, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Linear Scalar Score Across 8 Landscape Regimes (B0, M1-M6, M8)", "hermeneia::pareto_hasse_poset",
        renderBarSVG(["B0", "M1", "M2", "M3", "M4", "M5", "M6", "M8"], data.linear_scalar_scores, null, "--accent-forest"),
        `<span class="badge ok">Antichain Certified (0 frontier edges): ${data.frontier_internal_edges === 0}</span>`),
      cardHTML("Dominance Out-Degree Across 8 Landscape Regimes", "urban::landscape_pareto_frontier",
        renderBarSVG(["B0", "M1", "M2", "M3", "M4", "M5", "M6", "M8"], data.dominance_out_degree, null, "--accent-warm"),
        `<span>Exact Hasse reduction preserves irreducibly incomparable Pareto regimes.</span>`),
    ].join("");
  } else if (room === "counterflow") {
    kpi.innerHTML = [
      kpiHTML("Causal Leverage Lambda", `${fmt(data.causal_leverage_lambda, 2)}x`, data.counterflow_amplified ? "Bottom-up steering >> Landauer" : "Sub-unity"),
      kpiHTML("Generalized Entropy Prod", fmt(data.generalized_entropy_prod, 2), `2nd Law OK: ${data.second_law_satisfied}`),
      kpiHTML("Dissipated / Residual", `${fmt(data.total_dissipated_energy, 1)} / ${fmt(data.residual_micro_energy, 1)}`, `Sagawa-Ueda UB = ${fmt(data.sagawa_ueda_work_bound, 1)}`),
      kpiHTML("Landauer Bit Floor", fmt(data.landauer_cost, 3), `Steered flux = ${fmt(data.steered_macro_flux, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Top-Down Free-Energy Cascade Across Hierarchical Scales", "phainein::energy_info_counterflow",
        renderLineSVG(data.tier_xs, [
          { ys: data.topdown_energy_cascade, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "Hierarchical Scale ell (Available Free Energy F_ell)" }),
        `<span class="badge ok">Sagawa-Ueda 2nd Law Certified: ${data.second_law_satisfied}</span>`),
      cardHTML("Bottom-Up Informational Causal Steering Leverage Lambda(ell)", "economics::abiotic_escape_counterflow",
        renderLineSVG(data.tier_xs, [
          { ys: data.bottomup_leverage_profile, color: "--accent-forest" },
        ], { ymin: 0, xLabel: "Hierarchical Scale ell (Causal Steering Leverage Ratio Lambda)" }),
        `<span>Tiny bottom-up Landauer bit costs steer macroscopic top-down free-energy flows.</span>`),
    ].join("");
  } else if (room === "gamesheaf") {
    kpi.innerHTML = [
      kpiHTML("Cohomology (H0, H1)", `H0=${data.h0_dim}, H1=${data.h1_obstruction}`, data.pure_nash_section_exists ? "Global Nash Section Exists" : "Cyclic Nash Obstruction!"),
      kpiHTML("det(L_F) Exact Formula", fmt(data.det_laplacian, 4), `Formula err = ${fmtSci(Math.abs(data.det_laplacian - data.exact_det_formula))}`),
      kpiHTML("Min Frustration lambda_min", fmt(data.lambda_min, 4), `Holonomy mu = ${fmt(data.holonomy_mu, 3)}`),
      kpiHTML("Trace(L_F)", fmt(data.trace_laplacian, 3), `Spectrum [${data.eigenvalues.map((x) => fmt(x, 2)).join(", ")}]`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Sheaf Laplacian Determinant & Min Eigenvalue Across Holonomy mu", "ploke::game_sheaf_nash_cohomology",
        renderLineSVG(data.mu_sweep, [
          { ys: data.det_sweep, color: "--accent-rose" },
          { ys: data.lmin_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: data.holonomy_mu, xLabel: "Cycle Holonomy mu (Rose=det(L_F), Green=Frustration lambda_min)" }),
        `<span class="badge ok">det(L_F) = w01*w12*w20*(1-mu)^2 Exact</span>`),
      cardHTML("Sheaf Laplacian Spectrum (Eigenvalues of L_F = B^T B)", "economics::sheaf_nash_obstruction",
        renderBarSVG(["lam_0", "lam_1", "lam_2", "det(L_F)", "tr(L_F)"],
          [data.lambda_min, data.lambda_mid, data.lambda_max, data.det_laplacian, data.trace_laplacian],
          null, "--accent-forest"),
        `<span>Zero kernel mode appears exclusively at exact harmony mu = +1.</span>`),
    ].join("");
  } else if (room === "hedonicot") {
    kpi.innerHTML = [
      kpiHTML("Optimal OT Surplus", fmt(data.optimal_surplus, 3), `Duality gap = ${fmtSci(data.duality_gap)}`),
      kpiHTML("PAM vs NAM Spread", fmt(data.pam_surplus - data.nam_surplus, 3), `Becker exact = ${fmt(data.exact_becker_spread, 3)}`),
      kpiHTML("Sorting Gain vs Random", `+${fmt(data.sorting_efficiency_gain, 3)}`, `Random = ${fmt(data.random_surplus, 3)}`),
      kpiHTML("Equilibrium Wage Spread", fmt(data.wage_spread_u3_u1, 3), `u = [${data.dual_u.map((x) => fmt(x, 1)).join(", ")}]`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Surplus Across All 6 Monge Permutations (PAM to NAM)", "phainein::galichon_hedonic_matching_ot",
        renderBarSVG(["012 PAM", "021", "102", "120", "201", "210 NAM"], data.permutation_surpluses, null, "--accent-forest"),
        `<span class="badge ok">Zero Kantorovich Duality Gap: ${fmtSci(data.duality_gap)}</span>`),
      cardHTML("Kantorovich Dual Equilibrium Potentials (Worker u & Firm v)", "economics::hedonic_labor_housing_ot",
        renderBarSVG(["u1", "u2", "u3", "v1", "v2", "v3"],
          [data.dual_u[0], data.dual_u[1], data.dual_u[2], data.dual_v[0], data.dual_v[1], data.dual_v[2]],
          null, "--accent-warm"),
        `<span>Dual potentials satisfy u_i + v_j >= Phi_ij with exact complementary slackness.</span>`),
    ].join("");
  } else if (room === "jumpot") {
    kpi.innerHTML = [
      kpiHTML("Optimal Jump Work W_opt", fmt(data.w_opt, 3), `vs Linear = ${fmt(data.w_linear, 3)} (${fmt(data.transition_cost_reduction_pct, 1)}% saved)`),
      kpiHTML("Endpoint Jump Delta_lam", fmt(data.endpoint_jump, 3), `${fmt(100 * data.initial_shock_fraction, 1)}% at t=0+ & t=tf-`),
      kpiHTML("Quench / BB Asymptotic", `${fmt(data.w_quench, 2)} / ${fmt(data.w_asymptotic_bb, 2)}`, `tau = ${fmt(data.dimensionless_tau, 2)}`),
      kpiHTML("Relaxation Rate omega", fmt(data.relaxation_rate, 3), `W_opt < W_lin < W_quench`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Dissipated Work vs Dimensionless Horizon tau (Jump OT vs Linear vs Quench)", "klimax::schmiedl_seifert_jump_ot",
        renderLineSVG(data.tau_sweep, [
          { ys: data.w_opt_sweep, color: "--accent-forest" },
          { ys: data.w_linear_sweep, color: "--accent-warm" },
          { ys: data.w_quench_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: data.dimensionless_tau, xLabel: "Dimensionless Horizon tau (Green=Jump OT, Warm=Linear Ramp, Rose=Quench)" }),
        `<span class="badge ok">Strict Dominance W_opt < W_lin < W_quench</span>`),
      cardHTML("Protocol Work Comparison at Active Horizon", "economics::finite_time_policy_jump_ot",
        renderBarSVG(["Jump OT", "Linear", "Quench", "BB Limit"],
          [data.w_opt, data.w_linear, data.w_quench, data.w_asymptotic_bb],
          null, "--accent-forest"),
        `<span>Discontinuous endpoint jumps strictly beat every continuous linear policy ramp.</span>`),
    ].join("");
  } else if (room === "branchfusion") {
    kpi.innerHTML = [
      kpiHTML("Loop Topology Betti_1", `${data.betti_1_loops} loops`, `Resilience = ${fmt(100 * data.fault_resilience, 1)}%`),
      kpiHTML("Detour Savings vs Tree", `${fmt(data.detour_savings_pct, 1)}%`, `Mean dist = ${fmt(data.effective_mean_distance, 2)} km`),
      kpiHTML("Normalized Wiring Cost", `${fmt(data.norm_wiring_cost, 3)}x`, `Length = ${fmt(data.fused_wiring_length, 1)} km`),
      kpiHTML("Optimal Fusion phi*", fmt(data.optimal_phi, 2), `Composite J = ${fmt(data.composite_cost, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Wiring Cost, Transport Distance & Composite J Across Fusion phi", "ploke::branching_fusion_morphogenesis",
        renderLineSVG(data.phi_sweep, [
          { ys: data.wire_sweep, color: "--accent-rose" },
          { ys: data.path_sweep, color: "--accent-forest" },
          { ys: data.cost_sweep, color: "--accent-warm" },
        ], { vline: data.ring_fusion_ratio, xLabel: "Ring Fusion Fraction phi (Rose=Wiring, Green=Path, Warm=Composite J)" }),
        `<span class="badge ok">Optimal Morphogenesis phi* = ${fmt(data.optimal_phi, 2)}</span>`),
      cardHTML("Tree vs Fused Mesh Structural Metrics", "urban::street_branching_fusion_opt",
        renderBarSVG(["Norm Wire", "Norm Path", "Resilience", "Composite J"],
          [data.norm_wiring_cost, data.norm_transport_cost, data.fault_resilience, data.composite_cost],
          null, "--accent-forest"),
        `<span>Minimal ring fusion captures most detour reduction and loop resilience before wiring saturates.</span>`),
    ].join("");
  } else if (room === "turingspots") {
    kpi.innerHTML = [
      kpiHTML("Turing Instability", data.turing_unstable ? "SPOTS ACTIVE" : "HOMOGENEOUS", `Dv/Du = ${fmt(data.diffusivity_ratio, 2)} vs dc = ${fmt(data.critical_ratio_dc, 2)}`),
      kpiHTML("District Spacing lambda_c", `${fmt(data.district_spacing_km, 2)} km`, `Critical k_c = ${fmt(data.critical_k, 3)}`),
      kpiHTML("Peak Mode Growth Re(s)", fmt(data.max_growth_rate, 4), `min det(J_k) = ${fmt(data.min_det_jk, 3)}`),
      kpiHTML("Homogeneous Stability", data.homogeneous_stable ? "STABLE" : "UNSTABLE", `tr(J)=${fmt(data.trace_j, 2)}, det(J)=${fmt(data.det_j, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Turing Dispersion Relation Re(sigma(k))", "klimax::turing_reaction_diffusion",
        renderLineSVG(data.k_sweep, [
          { ys: data.growth_re_sweep, color: "--accent-forest" },
        ], { vline: data.critical_k, xLabel: "Spatial Wavenumber k (Peak Growth Rate Re(sigma(k)); >0 => Turing Band)" }),
        `<span class="badge ok">Turing Symmetry Breaking: ${data.turing_unstable}</span>`),
      cardHTML("Mode Determinant det(J_k) Across Wavenumber k", "urban::turing_urban_zoning_spots",
        renderLineSVG(data.k_sweep, [
          { ys: data.det_jk_sweep, color: "--accent-rose" },
        ], { vline: data.critical_k, xLabel: "Spatial Wavenumber k (det(J_k) < 0 Drives Polycentric Zoning)" }),
        `<span>Fast rent spillover Dv > dc*Du destabilizes homogeneous equilibrium into finite-wavelength districts.</span>`),
    ].join("");
  } else if (room === "replicatoress") {
    kpi.innerHTML = [
      kpiHTML("Mixed ESS Hawk Share p*", fmt(data.ess_hawk_share, 3), `Final p(T) = ${fmt(data.final_hawk_share, 3)}`),
      kpiHTML("ESS Equilibrium Payoff", fmt(data.ess_mean_payoff, 3), `Interior ESS: ${data.interior_ess}`),
      kpiHTML("Shahshahani KL Decay", `${fmt(data.initial_kl, 3)} -> ${fmt(data.final_kl, 4)}`, `dKL/dt(0) = ${fmt(data.exact_dkl_dt_0, 3)}`),
      kpiHTML("RPS Conserved Volume", fmt(data.rps_conserved_volume, 4), `Exact 1/27 = 0.0370`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Replicator Hawk Share Trajectory p(t) Toward ESS p*", "hermeneia::replicator_ess_evolution",
        renderLineSVG(data.t_sweep, [
          { ys: data.hawk_sweep, color: "--accent-forest" },
        ], { ymin: 0, ymax: 1, xLabel: "Time t (Aggressive Market Share p(t) -> V/C)" }),
        `<span class="badge ok">Convergence Gap = ${fmt(data.convergence_gap, 4)}</span>`),
      cardHTML("Shahshahani KL-Divergence Lyapunov Function D_KL(p* || p(t))", "economics::evolutionary_ess_market_shares",
        renderLineSVG(data.t_sweep, [
          { ys: data.kl_sweep, color: "--accent-rose" },
        ], { ymin: 0, xLabel: "Time t (Strict Monotone Lyapunov Dissipation dD_KL/dt = -(C/2)(p-p*)^2)" }),
        `<span>Information-geometric KL divergence acts as exact global Lyapunov function for ESS.</span>`),
    ].join("");
  } else if (room === "fdivergedual") {
    kpi.innerHTML = [
      kpiHTML("KL / Chi2 Primal", `${fmt(data.kl_primal, 4)} / ${fmt(data.chi2_primal, 4)}`, `Max duality gap = ${fmtSci(data.max_duality_gap)}`),
      kpiHTML("TV / Hellinger^2", `${fmt(data.tv, 4)} / ${fmt(data.hellinger_sq, 4)}`, `Le Cam UB = ${fmt(data.lecam_upper_tv, 4)}`),
      kpiHTML("Inequality Chain", data.all_inequalities_hold ? "ALL 5 HOLD" : "FAIL", `Pinsker LB = ${fmt(data.pinsker_lower, 4)}`),
      kpiHTML("Robust Ambiguity Penalty", `${fmt(data.robust_kl_penalty, 2)} / ${fmt(data.robust_chi2_penalty, 2)}`, `KL vs Chi2 penalty`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Csiszar f-Divergence Hierarchy Across Mixture Stress alpha", "phainein::f_divergence_variational_dual",
        renderLineSVG(data.alpha_sweep, [
          { ys: data.chi2_sweep, color: "--accent-rose" },
          { ys: data.kl_sweep, color: "--accent-warm" },
          { ys: data.tv_sweep, color: "--accent-forest" },
          { ys: data.h2_sweep, color: "--ink" },
        ], { ymin: 0, xLabel: "Stress Mixture alpha (Rose=Chi2, Warm=KL, Green=TV, Ink=Hellinger^2)" }),
        `<span class="badge ok">Zero Legendre Dual Gap: ${fmtSci(data.max_duality_gap)}</span>`),
      cardHTML("Universal Divergence Bounds Comparison", "economics::f_divergence_ambiguity_pricing",
        renderBarSVG(["H^2", "TV", "2*TV^2", "KL", "ln(1+X2)", "Chi2"],
          [data.hellinger_sq, data.tv, data.pinsker_lower, data.kl_primal, data.log_chi2_upper, data.chi2_primal],
          null, "--accent-forest"),
        `<span>Exact ordering H^2 <= TV and 2*TV^2 <= KL <= ln(1+Chi2) <= Chi2 certified.</span>`),
    ].join("");
  } else if (room === "krugmancp") {
    const regNames = ["Symmetric Dispersion", "Tomahawk Hysteresis", "Core Agglomeration"];
    kpi.innerHTML = [
      kpiHTML("Active Spatial Regime", regNames[data.regime_code] || "Mixed", `Iceberg T = ${fmt(data.implied_iceberg_tau, 3)}`),
      kpiHTML("Sustain / Break (phi_S, phi_B)", `${fmt(data.sustain_point_phi_s, 3)} / ${fmt(data.break_point_phi_b, 3)}`, `Hysteresis width = ${fmt(data.hysteresis_width, 3)}`),
      kpiHTML("Core Real Wage omega2/omega1", fmt(data.real_wage_ratio_at_core, 3), data.core_sustainable ? "<= 1 (Core sustainable)" : "> 1 (Core breaks)"),
      kpiHTML("Dispersion Slope d(ln w)/dlam", fmt(data.sym_stability_slope, 3), data.dispersion_stable ? "<= 0 (Dispersion stable)" : "> 0 (Symmetry breaks)"),
    ].join("");
    grid.innerHTML = [
      cardHTML("Core-Periphery Real Wage Ratio omega2/omega1 Across Trade Freeness phi", "klimax::krugman_core_periphery",
        renderLineSVG(data.phi_sweep, [
          { ys: data.core_wage_sweep, color: "--accent-forest" },
        ], { vline: data.trade_freeness_phi, xLabel: "Trade Freeness phi (Below 1.0 => Core Agglomeration Sustainable)" }),
        `<span class="badge ok">No-Black-Hole Holds: ${data.no_black_hole_holds}</span>`),
      cardHTML("Symmetric Equilibrium Stability Slope d(ln omega)/d(lambda)", "urban::krugman_new_econ_geography",
        renderLineSVG(data.phi_sweep, [
          { ys: data.sym_slope_sweep, color: "--accent-rose" },
        ], { vline: data.trade_freeness_phi, xLabel: "Trade Freeness phi (Crosses 0 at Exact Break Point phi_B)" }),
        `<span>Between phi_S and phi_B, both dispersion and core agglomeration coexist (tomahawk hysteresis).</span>`),
    ].join("");
  } else if (room === "heatkernel") {
    kpi.innerHTML = [
      kpiHTML("Hub vs Leaf HKS(v, t)", `${fmt(data.hks_star_hub, 4)} vs ${fmt(data.hks_star_leaf, 4)}`, `Contrast = ${fmt(data.hub_centrality_contrast, 2)}x`),
      kpiHTML("Cycle Node HKS(t)", fmt(data.hks_cycle_node, 4), `Cycle trace = ${fmt(data.cycle_heat_trace, 3)}`),
      kpiHTML("Star Trace Identity Err", fmtSci(data.trace_identity_error), `Z_star = ${fmt(data.star_heat_trace, 3)}`),
      kpiHTML("Diffusion Dist^2 (Hub, Leaf)", fmt(data.diffusion_dist_sq_hub_leaf, 4), `Hub advantage = +${fmt(data.hub_diffusion_advantage, 4)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Spectral Heat Kernel Signatures Across Diffusion Scale t", "ploke::spectral_heat_kernel_signature",
        renderLineSVG(data.t_sweep, [
          { ys: data.leaf_sweep, color: "--accent-warm" },
          { ys: data.cycle_sweep, color: "--accent-rose" },
          { ys: data.hub_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: data.diffusion_scale_t, xLabel: "Diffusion Scale t (Warm=Star Leaf, Rose=Ring Cycle, Green=Star Hub)" }),
        `<span class="badge ok">Exact Trace Error = ${fmtSci(data.trace_identity_error)}</span>`),
      cardHTML("Topological Self-Return & Diffusion Metrics at Active t", "urban::heat_kernel_district_signature",
        renderBarSVG(["HKS Hub", "HKS Cycle", "HKS Leaf", "Dist^2"],
          [data.hks_star_hub, data.hks_cycle_node, data.hks_star_leaf, data.diffusion_dist_sq_hub_leaf],
          null, "--accent-forest"),
        `<span>Central hubs dissipate heat strictly faster into the periphery (HKS_hub < HKS_leaf).</span>`),
    ].join("");
  } else if (room === "tullockrent") {
    kpi.innerHTML = [
      kpiHTML("Rent Dissipation Ratio", `${fmt(data.social_waste_pct, 1)}%`, `Total waste = ${fmt(data.total_dissipation, 2)}`),
      kpiHTML("Nash Effort x* & Surplus", `${fmt(data.individual_effort, 2)} / ${fmt(data.per_player_surplus, 2)}`, `r_max = ${fmt(data.r_max_pure_nash, 3)}`),
      kpiHTML("Asymmetric Total Waste", fmt(data.asym_total_dissipation, 2), `x1=${fmt(data.asym_x1, 1)}, x2=${fmt(data.asym_x2, 1)}`),
      kpiHTML("Asymmetric Win Prob p1", `${fmt(100 * data.asym_p1, 1)}%`, `Net social rent = ${fmt(data.total_net_surplus, 2)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Rent Dissipation Ratio D(r) vs Decisiveness r", "hermeneia::all_pay_tullock_contest",
        renderLineSVG(data.r_sweep, [
          { ys: data.dissipation_sweep, color: "--accent-rose" },
        ], { ymin: 0, ymax: 1.05, vline: data.effective_r, xLabel: "Decisiveness r (Hits 100% Full Rent Dissipation at r = n/(n-1))" }),
        `<span class="badge ok">Exact Tullock Nash Certified</span>`),
      cardHTML("Per-Player Net Rent Surplus Across Decisiveness r", "economics::tullock_rent_seeking_dissipation",
        renderLineSVG(data.r_sweep, [
          { ys: data.surplus_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: data.effective_r, xLabel: "Decisiveness r (Vanishes at Full Dissipation Boundary)" }),
        `<span>Symmetric pure Nash equilibrium collapses rents linearly to zero as r -> n/(n-1).</span>`),
    ].join("");
  } else if (room === "jamesstein") {
    kpi.innerHTML = [
      kpiHTML("Exact JS Risk vs MLE", `${fmt(data.risk_js_exact, 3)} vs ${fmt(data.risk_mle, 2)}`, `MSE reduction = ${fmt(data.mse_reduction_pct, 1)}%`),
      kpiHTML("Analytical SURE Risk", fmt(data.sure_estimate, 3), `Global dominance: ${data.strictly_dominates_mle}`),
      kpiHTML("Origin Risk (theta=0)", fmt(data.risk_js_at_zero, 2), `Exact 2*sigma^2 (saving = ${fmt(data.risk_mle - data.risk_js_at_zero, 1)})`),
      kpiHTML("Shrinkage Multiplier", fmt(data.shrinkage_factor, 3), `Positive-part = ${fmt(data.positive_part_factor, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Exact James-Stein MSE Risk vs MLE Across Signal Norm ||theta||", "phainein::stein_shrinkage_james_stein",
        renderLineSVG(data.theta_sweep, [
          { ys: data.risk_mle_sweep, color: "--accent-rose" },
          { ys: data.risk_js_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: data.true_alpha_norm, xLabel: "True Signal Norm ||theta|| (Rose=Constant MLE p*s^2, Green=Exact JS Risk)" }),
        `<span class="badge ok">Strict Global MSE Dominance (p >= 3)</span>`),
      cardHTML("Risk Decomposition at Active Portfolio Dimension", "economics::james_stein_portfolio_shrinkage",
        renderBarSVG(["MLE Risk", "JS Exact", "SURE", "Origin 2s^2", "Saving"],
          [data.risk_mle, data.risk_js_exact, data.sure_estimate, data.risk_js_at_zero, data.risk_saving],
          null, "--accent-forest"),
        `<span>In p >= 3 dimensions, MLE is strictly inadmissible everywhere in R^p.</span>`),
    ].join("");
  } else if (room === "condorcetjury") {
    kpi.innerHTML = [
      kpiHTML("Indep Majority P_n(p)", `${fmt(100 * data.indep_majority_accuracy, 2)}%`, `n = ${data.jury_size_n} voters · Wisdom: ${data.wisdom_of_crowds_active}`),
      kpiHTML("Correlated Jury Accuracy", `${fmt(100 * data.correlated_accuracy, 2)}%`, `Ceiling = ${fmt(100 * data.correlation_ceiling, 1)}%`),
      kpiHTML("Marginal Step P_{n+2}-P_n", `${data.next_step_increment >= 0 ? "+" : ""}${fmt(data.next_step_increment, 4)}`, `Exact err = ${fmtSci(Math.abs(data.next_step_increment - data.exact_increment_formula))}`),
      kpiHTML("Complement Symmetry", fmt(data.indep_majority_accuracy + data.complement_accuracy, 6), `Loss from rho = ${fmt(100 * data.correlation_accuracy_loss, 2)}%`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Condorcet Jury Accuracy vs Odd Assembly Size n (Indep vs Correlated)", "hermeneia::condorcet_jury_epistemic",
        renderLineSVG(data.n_sweep, [
          { ys: data.indep_sweep, color: "--accent-forest" },
          { ys: data.corr_sweep, color: "--accent-warm" },
        ], { ymin: 0, ymax: 1.02, vline: data.jury_size_n, xLabel: "Odd Jury Size n (Green=Independent P_n(p), Warm=Correlated Common-Shock)" }),
        `<span class="badge ok">360° Full-Circle Seal (180 Rooms / 3,300 Thms)</span>`),
      cardHTML("Epistemic Aggregation Bounds & Correlation Penalty", "urban::civic_jury_aggregation_bounds",
        renderBarSVG(["Indep P_n", "Corr P_n", "Ceiling", "1-P_n(1-p)", "Corr Loss"],
          [data.indep_majority_accuracy, data.correlated_accuracy, data.correlation_ceiling, 1.0 - data.complement_accuracy, Math.abs(data.correlation_accuracy_loss)],
          null, "--accent-forest"),
        `<span>Common-shock media correlation caps asymptotic collective accuracy strictly below 1.</span>`),
    ].join("");
  } else if (room === "similitude") {
    kpi.innerHTML = [
      kpiHTML("Reynolds Loss (log10)", `${fmt(data.log10_reynolds_loss, 2)} decades`, `Re_lab/Re_field = ${fmtSci(data.reynolds_compression_ratio)}`),
      kpiHTML("1g Compression Wall", data.hits_1g_compression_wall ? "WALL HIT" : "RESOLVED", `Pi groups = ${fmt(data.pi_group_count, 0)} (Fr, Re)`),
      kpiHTML("Centrifuge Needed", `${fmt(data.exact_similitude_gravity, 0)} g`, `lambda_L^(-3) scaling`),
      kpiHTML("Froude Vel / Time Scale", `${fmt(data.froude_velocity_scale, 3)} / ${fmt(data.froude_time_scale, 3)}`, `Viscosity match = ${fmtSci(data.exact_similitude_viscosity)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Reynolds Compression log10(Re_lab/Re_field) vs Scale log10(lambda_L)", "klimax::buckingham_pi_similitude",
        renderLineSVG(data.log_l_sweep, [
          { ys: data.log_re_sweep, color: "--accent-rose" },
        ], { vline: data.log10_scale, xLabel: "log10(Scale Ratio lambda_L) (Slope +3/2 Forces 1g Reynolds Collapse)" }),
        `<span class="badge ok">1g Wall Flag: ${data.hits_1g_compression_wall}</span>`),
      cardHTML("Required Centrifuge Gravity log10(g_lab/g) for Exact (Fr, Re)", "urban::landscape_similitude_wall",
        renderLineSVG(data.log_l_sweep, [
          { ys: data.log_g_sweep, color: "--accent-forest" },
        ], { vline: data.log10_scale, xLabel: "log10(Scale Ratio lambda_L) (Cubic Explosion lambda_L^-3)" }),
        `<span>Exact simultaneous Froude and Reynolds match requires cubic centrifuge gravity at 1:100 scale.</span>`),
    ].join("");
  } else if (room === "expandermix") {
    kpi.innerHTML = [
      kpiHTML("Ramanujan Status", data.is_ramanujan ? "RAMANUJAN OPT" : "SUB-OPTIMAL", `Bound 2*sqrt(d-1) = ${fmt(data.alon_boppana_ramanujan, 3)}`),
      kpiHTML("Spectral Gap 1 - lam/d", fmt(data.spectral_gap_norm, 3), `Margin = ${fmt(data.ramanujan_margin, 3)}`),
      kpiHTML("Mixing Time Bound", `${fmt(data.mixing_time_bound, 2)} steps`, `Cheeger [${fmt(data.cheeger_lower, 2)}, ${fmt(data.cheeger_upper, 2)}]`),
      kpiHTML("EML Relative Discrepancy", fmt(data.relative_discrepancy, 3), `Expected edges = ${fmt(data.expected_edges_st, 1)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Random-Walk Mixing Steps vs Spectral Ratio |lambda_2|/d", "ploke::spectral_cheeger_expander",
        renderLineSVG(data.lr_sweep, [
          { ys: data.mix_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: data.lam_ratio_active, xLabel: "Spectral Ratio |lam_2|/d (Smaller Ratio => Faster Metropolitan Mixing)" }),
        `<span class="badge ok">Ramanujan Certified: ${data.is_ramanujan}</span>`),
      cardHTML("Expander Mixing Lemma Discrepancy Across Spectral Ratio", "urban::expander_transit_mixing",
        renderLineSVG(data.lr_sweep, [
          { ys: data.disc_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: data.lam_ratio_active, xLabel: "Spectral Ratio |lam_2|/d (Relative Edge-Density Discrepancy)" }),
        `<span>Ramanujan hub graphs achieve asymptotically optimal mixing and edge uniformity.</span>`),
    ].join("");
  } else if (room === "vickreyrev") {
    kpi.innerHTML = [
      kpiHTML("Equivalent E[Revenue]", fmt(data.expected_rev_first_price, 2), `Discrepancy = ${fmtSci(data.max_revenue_discrepancy)}`),
      kpiHTML("Seller Capture / Surplus", `${fmt(data.seller_capture_pct, 1)}%`, `Bidder surplus = ${fmt(data.expected_bidder_surplus, 2)}`),
      kpiHTML("1st / 2nd / All-Pay Bid", `${fmt(data.probe_bid_1st, 1)} / ${fmt(data.probe_bid_2nd, 1)} / ${fmt(data.probe_bid_allpay, 1)}`, `Shading = ${fmt(data.shading_factor, 3)}`),
      kpiHTML("Expected Max Value", fmt(data.expected_max_val, 2), `Rev + Surplus = E[max v]`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Equilibrium Bidding Curves (2nd-Price, 1st-Price, All-Pay)", "hermeneia::vickrey_revenue_equivalence",
        renderLineSVG(data.v_sweep, [
          { ys: data.b2_sweep, color: "--accent-forest" },
          { ys: data.b1_sweep, color: "--accent-warm" },
          { ys: data.bap_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: data.bidder_type_frac, xLabel: "Valuation v/V_max (Green=Vickrey 2nd, Warm=1st-Price, Rose=All-Pay)" }),
        `<span class="badge ok">Revenue Equivalence Gap = ${fmtSci(data.max_revenue_discrepancy)}</span>`),
      cardHTML("Expected Revenue & Surplus Across 3 Formats", "economics::auction_revenue_equivalence",
        renderBarSVG(["1st-Price", "Vickrey 2nd", "All-Pay", "Surplus", "E[max v]"],
          [data.expected_rev_first_price, data.expected_rev_second_price, data.expected_rev_all_pay, data.expected_bidder_surplus, data.expected_max_val],
          null, "--accent-forest"),
        `<span>Distinct equilibrium bid functions generate identical expected seller revenue V(n-1)/(n+1).</span>`),
    ].join("");
  } else if (room === "ramseysaddle") {
    kpi.innerHTML = [
      kpiHTML("Modified vs Golden Rule k", `${fmt(data.k_star, 2)} < ${fmt(data.k_golden_rule, 2)}`, `Dynamic efficient: ${data.dynamic_efficient}`),
      kpiHTML("Saddle Roots (lam_s, lam_u)", `${fmt(data.lambda_stable, 3)} / +${fmt(data.lambda_unstable, 3)}`, `Half-life = ${fmt(data.convergence_half_life, 1)} yrs`),
      kpiHTML("Jacobian Trace / Det", `${fmt(data.jacobian_trace, 3)} / ${fmt(data.jacobian_det, 4)}`, `Saddle certified: ${data.saddle_certified}`),
      kpiHTML("Steady Output / Cons", `${fmt(data.y_star, 2)} / ${fmt(data.c_star, 2)}`, `Saddle slope dc/dk = ${fmt(data.saddle_slope_dc_dk, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Ramsey Phase Diagram: k_dot=0 Locus & Stable Saddle Arm", "klimax::ramsey_cass_koopmans_saddle",
        renderLineSVG(data.k_sweep, [
          { ys: data.c_locus_sweep, color: "--accent-forest" },
          { ys: data.c_saddle_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: data.k_star, xLabel: "Capital k (Green=Steady Locus A*k^a - d*k, Rose=Stable Saddle Arm)" }),
        `<span class="badge ok">Unique Saddle Path Certified: ${data.saddle_certified}</span>`),
      cardHTML("Modified Golden Rule vs Golden Rule Benchmarks", "economics::ramsey_saddle_path_capital",
        renderBarSVG(["k*", "k_GR", "y*", "c*", "c_GR"],
          [data.k_star, data.k_golden_rule, data.y_star, data.c_star, data.c_golden_rule],
          null, "--accent-warm"),
        `<span>Positive impatience rho > 0 holds steady capital k* strictly below Golden Rule k_GR.</span>`),
    ].join("");
  } else if (room === "fishercrlb") {
    kpi.innerHTML = [
      kpiHTML("Fisher-Rao Geodesic d_FR", fmt(data.fisher_rao_geodesic, 4), `Pure scale = ${fmt(data.pure_scale_geodesic, 4)}`),
      kpiHTML("CRLB Mean Variance", fmt(data.crlb_mean_var, 4), `Std err = ${fmt(data.crlb_std_error, 4)}`),
      kpiHTML("Median Var & Efficiency", fmt(data.sample_median_var, 4), `Asymp eff = 2/pi = ${fmt(data.asymptotic_eff_median, 3)}`),
      kpiHTML("Fisher Info (I_mu, I_sig)", `${fmt(data.fisher_info_mu, 2)} / ${fmt(data.fisher_info_sigma, 2)}`, `KL forward = ${fmt(data.kl_forward, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Poincare Fisher-Rao Geodesic vs Symmetrized sqrt(KL)", "phainein::fisher_rao_cramer_rao_bound",
        renderLineSVG(data.mu_sweep, [
          { ys: data.fr_sweep, color: "--accent-forest" },
          { ys: data.kl_root_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: data.mean_gap, xLabel: "Mean Separation |mu2 - mu1| (Green=Fisher-Rao Geodesic, Rose=sqrt(Sym KL))" }),
        `<span class="badge ok">CRLB Dominates Sample Median (2/pi)</span>`),
      cardHTML("Variance Lower Bounds & Fisher Information Components", "economics::fisher_efficiency_macro_est",
        renderBarSVG(["CRLB mu", "CRLB sig", "Median Var", "d_FR", "KL"],
          [data.crlb_mean_var, data.crlb_sigma_var, data.sample_median_var, data.fisher_rao_geodesic, data.kl_forward],
          null, "--accent-forest"),
        `<span>Gaussian distributions form a constant-curvature hyperbolic Poincare half-plane.</span>`),
    ].join("");
  } else if (room === "councilpower") {
    kpi.innerHTML = [
      kpiHTML("Dummy Voters / Swings", `${data.dummy_count} dummy / ${data.total_swings} swings`, `Quota q=${data.quota} of ${data.total_weight}`),
      kpiHTML("Shapley-Shubik Index", `[${data.shapley_shubik.map((x) => fmt(x, 2)).join(", ")}]`, `Sum = ${fmt(data.shapley_sum, 3)}`),
      kpiHTML("Banzhaf Power Index", `[${data.banzhaf.map((x) => fmt(x, 2)).join(", ")}]`, `Sum = ${fmt(data.banzhaf_sum, 3)}`),
      kpiHTML("L1 Index Divergence", fmt(data.l1_index_divergence, 4), `Core bias = ${data.core_overrepresentation >= 0 ? "+" : ""}${fmt(data.core_overrepresentation, 3)}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Shapley-Shubik Power Across 4 Metropolitan Districts", "hermeneia::banzhaf_shapley_power_index",
        renderBarSVG(["Core", "North", "South", "Port"], data.shapley_shubik, null, "--accent-forest"),
        `<span class="badge ok">Exact 24-Perm & 16-Coalition Audit</span>`),
      cardHTML("Banzhaf Voting Power vs Raw Seat Shares", "urban::metropolitan_council_power",
        renderBarSVG(["Bz Core", "Bz North", "Bz South", "Bz Port"], data.banzhaf, null, "--accent-warm"),
        `<span>Under [4,4,4,1] with q=7, Port holds seats yet exercises exact zero voting power (dummy).</span>`),
    ].join("");
  } else if (room === "landauphase") {
    kpi.innerHTML = [
      kpiHTML("Phase & Order |phi*|", data.symmetry_broken ? `BROKEN (${fmt(data.segregation_index, 3)})` : `MIXED (${fmt(data.segregation_index, 3)})`, `r = ${fmt(data.mixing_temp_r, 2)} · beta = 1/2`),
      kpiHTML("Susceptibility chi", fmt(data.susceptibility_active, 3), `Universal chi(-r)/chi(+r) = 1/2`),
      kpiHTML("Free Energy F(phi*)", fmt(data.free_energy_eq, 4), `Barrier height = ${fmt(data.barrier_height, 4)}`),
      kpiHTML("Critical Exponent beta", fmt(data.critical_beta, 2), `Landau mean-field universality`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Spontaneous Order Parameter |phi*(r)| Across Temperature r", "klimax::landau_ginzburg_phase_order",
        renderLineSVG(data.r_sweep, [
          { ys: data.order_sweep, color: "--accent-forest" },
        ], { ymin: 0, vline: data.mixing_temp_r, xLabel: "Reduced Temp r (Breaks Z2 Symmetry Continuously at r = 0)" }),
        `<span class="badge ok">Symmetry Broken: ${data.symmetry_broken}</span>`),
      cardHTML("Susceptibility Divergence chi(r) with Universal Factor-of-2 Asymmetry", "urban::landau_urban_segregation_phase",
        renderLineSVG(data.r_sweep, [
          { ys: data.chi_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: data.mixing_temp_r, xLabel: "Reduced Temp r (chi(-|r|) = (1/2)*chi(+|r|) Strictly Below Tc)" }),
        `<span>Susceptibility diverges as 1/|r| with exact universal factor-of-2 suppression in the ordered phase.</span>`),
    ].join("");
  } else if (room === "waterfillrd") {
    kpi.innerHTML = [
      kpiHTML("Optimal Rate R(D)", `${fmt(data.rate_bits, 3)} bits`, `${fmt(data.rate_nats, 3)} nats · ${data.active_encoded_modes}/4 modes`),
      kpiHTML("Water Level theta*", fmt(data.water_level_theta, 4), `KKT err = ${fmtSci(data.distortion_kkt_error)}`),
      kpiHTML("Variance Explained", `${fmt(data.variance_explained_pct, 1)}%`, `D = ${fmt(data.achieved_distortion, 2)} / ${fmt(data.total_variance, 2)}`),
      kpiHTML("Mode Distortions", `[${data.mode_distortions.map((x) => fmt(x, 2)).join(", ")}]`, `min(sigma_i^2, theta*)`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Shannon Gaussian Rate-Distortion Curve R(D) & Water Level theta(D)", "phainein::rate_distortion_gaussian_waterfill",
        renderLineSVG(data.d_sweep, [
          { ys: data.rate_sweep, color: "--accent-forest" },
          { ys: data.theta_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: data.target_distortion, xLabel: "Target Distortion D (Green=Rate R(D) nats, Warm=Water Level theta)" }),
        `<span class="badge ok">3,500-Theorem Seal (103 Lean Libs / 376 Modules)</span>`),
      cardHTML("Reverse Water-Filling Distortion Allocation Across 4 Factor Modes", "economics::gaussian_rate_distortion_pricing",
        renderBarSVG(["Macro", "Sector", "Credit", "Idio"], data.mode_distortions, null, "--accent-forest"),
        `<span>Small-variance modes below theta* receive zero bits while large modes cap distortion at theta*.</span>`),
    ].join("");
  } else if (room === "mertonport") {
    kpi.innerHTML = [
      kpiHTML("Optimal Risky Share pi*", `${fmt(data.optimal_risky_share * 100, 1)}%`, `Bond share = ${fmt(data.bond_share * 100, 1)}%`),
      kpiHTML("Consumption Rate nu", `${fmt(data.optimal_cons_rate * 100, 2)}%`, `Cons = ${fmt(data.optimal_consumption, 2)} / yr`),
      kpiHTML("Sharpe / Certainty g", `${fmt(data.sharpe_ratio, 3)} / ${fmt(data.certainty_growth_g * 100, 2)}%`, `Well-posed: ${data.well_posed}`),
      kpiHTML("Exact HJB Residual", fmtSci(data.hjb_residual), `Analytical cancellation = 0`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Merton Risky Share pi*(gamma) Across CRRA Risk Aversion", "klimax::merton_icapm_hjb",
        renderLineSVG(data.gamma_sweep, [{ ys: data.risky_share_sweep, color: "--accent-forest" }],
          { ymin: 0, vline: data.risk_aversion_gamma, xLabel: "CRRA gamma (pi* decays inversely with risk aversion)" }),
        `<span class="badge ok">Exact HJB Cancellation: ${fmtSci(data.hjb_residual)}</span>`),
      cardHTML("Optimal Consumption Propensity nu(gamma) Across CRRA", "economics::merton_consumption_portfolio",
        renderLineSVG(data.gamma_sweep, [{ ys: data.cons_rate_sweep, color: "--accent-warm" }],
          { ymin: 0, vline: data.risk_aversion_gamma, xLabel: "CRRA gamma (Myopic log utility gamma=1 fixes nu = rho)" }),
        `<span>At log utility gamma = 1, income and substitution effects cancel so nu equals impatience rho exactly.</span>`),
    ].join("");
  } else if (room === "kramerskronig") {
    kpi.innerHTML = [
      kpiHTML("Real / Imag Susceptibility", `${fmt(data.re_chi, 3)} / ${fmt(data.im_chi, 3)}`, `|chi| = ${fmt(data.modulus_chi, 3)}`),
      kpiHTML("KK f-Sum Rule Integral", fmt(data.kk_zero_freq_identity, 4), `Err = ${fmtSci(data.numerical_kk_error)}`),
      kpiHTML("Quality Factor Q", fmt(data.quality_factor_q, 2), `Peak Im chi(w0) = ${fmt(data.peak_absorption_at_w0, 2)}`),
      kpiHTML("Phase Lag & Passivity", `${fmt(data.phase_lag_rad, 3)} rad`, `Dissipative: ${data.strictly_dissipative}`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Causal Susceptibility: Real Dispersion Re chi & Absorption Im chi", "ploke::kramers_kronig_causal_response",
        renderLineSVG(data.omega_sweep, [
          { ys: data.re_sweep, color: "--accent-forest" },
          { ys: data.im_sweep, color: "--accent-rose" },
        ], { vline: data.shock_freq_w, xLabel: "Shock Frequency omega (Green=Re chi dispersion, Rose=Im chi absorption)" }),
        `<span class="badge ok">Kramers-Kronig Sum Rule Error = ${fmtSci(data.numerical_kk_error)}</span>`),
      cardHTML("Dispersion, Absorption & Static Sum-Rule Comparison", "economics::causal_macro_impulse_response",
        renderBarSVG(["|chi|", "Im chi", "Peak w0", "KK chi0", "Q Factor"],
          [data.modulus_chi, data.im_chi, data.peak_absorption_at_w0, data.kk_zero_freq_identity, data.quality_factor_q],
          null, "--accent-warm"),
        `<span>Causality rigidly binds static macro response chi(0) to the full frequency absorption integral.</span>`),
    ].join("");
  } else if (room === "shapleyfolkman") {
    kpi.innerHTML = [
      kpiHTML("Max Non-Convex Terms", `${Math.round(data.max_nonconvex_terms)}`, `Bounded by min(N, d) always`),
      kpiHTML("Starr Per-Firm Bound", fmt(data.avg_starr_bound, 4), `Sum bound = ${fmt(data.sum_starr_bound, 3)}`),
      kpiHTML("Clearing Error %", `${fmt(data.clearing_error_pct, 2)}%`, `Binary gap = ${fmt(data.binary_avg_gap, 4)}`),
      kpiHTML("Convexification Ratio", fmt(data.convexification_factor, 4), `Vanishes as sqrt(d) / N`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Starr Per-Firm Non-Convexity Bound vs Binary Gap Across Firms N", "hermeneia::shapley_folkman_convexification",
        renderLineSVG(data.n_sweep, [
          { ys: data.starr_sweep, color: "--accent-forest" },
          { ys: data.binary_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: Math.min(data.firms_n, 30), xLabel: "Market Size N (Green=Starr sqrt(min(N,d))L/N, Rose=1D Binary Gap)" }),
        `<span class="badge ok">At Most ${Math.round(data.max_nonconvex_terms)} Lumpy Terms Active</span>`),
      cardHTML("Sum vs Per-Firm Non-Convexity Bounds", "economics::nonconvex_market_convexification",
        renderBarSVG(["Sum Bound", "Avg Starr", "Binary Gap", "Ratio x10"],
          [data.sum_starr_bound, data.avg_starr_bound, data.binary_avg_gap, data.convexification_factor * 10],
          null, "--accent-forest"),
        `<span>Large markets automatically smooth individual plant lumpiness into near-Walrasian equilibria.</span>`),
    ].join("");
  } else if (room === "heatisland2d") {
    kpi.innerHTML = [
      kpiHTML("Peak Temp (1D / 2D)", `${fmt(data.peak_temp_1d, 2)} / ${fmt(data.peak_temp_2d, 2)}`, `Decay = ${fmt(data.plume_decay_fraction * 100, 1)}%`),
      kpiHTML("Probe Temp (1D / 2D)", `${fmt(data.probe_temp_1d, 2)} / ${fmt(data.probe_temp_2d, 2)}`, `At r = ${fmt(data.probe_km, 1)} km`),
      kpiHTML("MSD (1D / 2D)", `${fmt(data.mean_sq_disp_1d, 2)} / ${fmt(data.mean_sq_disp_2d, 2)}`, `FWHM = ${fmt(data.fwhm_radius, 2)} km`),
      kpiHTML("Conserved Mass Q", fmt(data.mass_integral_1d, 3), `Exact Gaussian conservation`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Fourier Green Radial Thermal Profile (1D Corridor vs 2D Basin)", "klimax::fourier_green_heat_kernel",
        renderLineSVG(data.r_sweep, [
          { ys: data.temp_1d_sweep, color: "--accent-forest" },
          { ys: data.temp_2d_sweep, color: "--accent-warm" },
        ], { ymin: 0, vline: data.probe_km, xLabel: "Distance r (km) (Green=1D Corridor Kernel, Warm=2D Urban Plume)" }),
        `<span class="badge ok">Heat Integral Conserved: ${fmt(data.mass_integral_1d, 2)}</span>`),
      cardHTML("Diffusive Spread & Thermal Peak Summary", "urban::urban_heat_green_diffusion",
        renderBarSVG(["Peak 1D", "Peak 2D", "Probe 1D", "MSD 2D", "FWHM"],
          [data.peak_temp_1d, data.peak_temp_2d, data.probe_temp_1d, data.mean_sq_disp_2d, data.fwhm_radius],
          null, "--accent-rose"),
        `<span>Two-dimensional heat islands dilute inversely with time 1/(4*pi*D*t) while conserving total energy.</span>`),
    ].join("");
  } else if (room === "arrowpratt") {
    kpi.innerHTML = [
      kpiHTML("Exact CRRA Cert. Equiv.", fmt(data.certainty_equiv_crra, 3), `Risk-averse: ${data.strictly_risk_averse}`),
      kpiHTML("Exact vs Pratt Premium", `${fmt(data.exact_risk_premium, 3)} / ${fmt(data.pratt_local_approx, 3)}`, `${fmt(data.premium_pct_wealth, 2)}% of wealth`),
      kpiHTML("CARA Gaussian CE", fmt(data.cara_gaussian_ce, 3), `Quadratic benchmark`),
      kpiHTML("Arrow-Pratt (ARA / RRA)", `${fmt(data.ara_coef, 4)} / ${fmt(data.rra_coef, 2)}`, `A(W) = gamma / W`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Exact CRRA Risk Premium vs Local Arrow-Pratt Quadratic Bound", "phainein::arrow_pratt_risk_aversion",
        renderLineSVG(data.sigma_frac_sweep, [
          { ys: data.exact_prem_sweep, color: "--accent-forest" },
          { ys: data.pratt_prem_sweep, color: "--accent-rose" },
        ], { ymin: 0, vline: data.sigma_frac_active, xLabel: "Relative Shock sigma/W (Green=Exact CRRA, Rose=Arrow-Pratt 0.5*A*sigma^2)" }),
        `<span class="badge ok">Strict Jensen Risk Aversion Certified</span>`),
      cardHTML("Certainty Equivalent & Risk Premium Breakdown", "economics::certainty_equivalent_crra",
        renderBarSVG(["CRRA CE", "CARA CE", "Exact Prem", "Pratt App"],
          [data.certainty_equiv_crra, data.cara_gaussian_ce, data.exact_risk_premium, data.pratt_local_approx],
          null, "--accent-forest"),
        `<span>Large wealth shocks visibly separate exact CRRA risk premia from the local quadratic Pratt approximation.</span>`),
    ].join("");
  } else if (room === "zipfgibrat") {
    kpi.innerHTML = [
      kpiHTML("Gabaix Exponent zeta", fmt(data.gabaix_exponent_zeta, 4), `Zipf dev = +${fmt(data.zipf_deviation, 4)}`),
      kpiHTML("Pareto Gini Index", fmt(data.gini_pareto, 4), `Exact 1 / (2*zeta - 1)`),
      kpiHTML("Rank-2 / Rank-1 Ratio", fmt(data.top2_ratio, 3), `Top-3 share = ${fmt(data.top3_share * 100, 1)}%`),
      kpiHTML("Mean / Min Floor", fmt(data.mean_over_min, 2), `Exact zeta / (zeta - 1)`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Metropolitan Rank-Size Curve: Gabaix Reflecting Barrier vs Pure Zipf", "klimax::gibrat_kesten_zipf_tail",
        renderLineSVG(data.rank_sweep, [
          { ys: data.size_gabaix_sweep, color: "--accent-forest" },
          { ys: data.size_zipf_sweep, color: "--accent-warm" },
        ], { ymin: 0, xLabel: "City Rank r (Green=Gabaix zeta=1/(1-s_min), Warm=Pure Zipf s1/r)" }),
        `<span class="badge ok">Pareto Gini = ${fmt(data.gini_pareto, 3)}</span>`),
      cardHTML("Top-5 City Sizes Under Gabaix-Gibrat Steady State (Millions)", "urban::city_size_zipf_law",
        renderBarSVG(["Rank 1", "Rank 2", "Rank 3", "Rank 4", "Rank 5"],
          data.size_gabaix_sweep.slice(0, 5), null, "--accent-warm"),
        `<span>As the reflecting minimum-city share s_min approaches zero, Gibrat growth converges to exact Zipf zeta = 1.</span>`),
    ].join("");
  } else if (room === "kraftentropy") {
    kpi.innerHTML = [
      kpiHTML("Shannon Entropy H(p)", `${fmt(data.shannon_entropy_bits, 4)} bits`, `Sandwich certified: ${data.sandwich_certified}`),
      kpiHTML("Huffman / Shannon Len", `${fmt(data.avg_huffman_len, 4)} / ${fmt(data.avg_shannon_len, 4)}`, `Redundancy = ${fmt(data.coding_redundancy, 4)} bits`),
      kpiHTML("Kraft Sums (Huff / Shan)", `${fmt(data.kraft_sum_huffman, 3)} / ${fmt(data.kraft_sum_shannon, 3)}`, `Strictly <= 1.000`),
      kpiHTML("Gain vs Fixed 2-Bit", `${fmt(data.compression_ratio_vs_fixed, 3)}x`, `Lengths [${data.huffman_lengths.map((x) => Math.round(x)).join(",")}]`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Optimal Huffman vs Shannon Codeword Lengths by Alert Tier", "phainein::kraft_mcmillan_source_coding",
        renderBarSVG(["Huff 1", "Huff 2", "Huff 3", "Huff 4", "Shan 1", "Shan 4"],
          [data.huffman_lengths[0], data.huffman_lengths[1], data.huffman_lengths[2], data.huffman_lengths[3], data.shannon_lengths[0], data.shannon_lengths[3]],
          null, "--accent-forest"),
        `<span class="badge ok">H(p) <= L_huff < H(p) + 1 Certified</span>`),
      cardHTML("Entropy, Expected Lengths & Kraft Sum Comparison", "urban::civic_telemetry_kraft_coding",
        renderBarSVG(["Entropy H", "L_Huffman", "L_Shannon", "Fixed 2b", "Kraft Sum"],
          [data.shannon_entropy_bits, data.avg_huffman_len, data.avg_shannon_len, 2.0, data.kraft_sum_huffman],
          null, "--accent-warm"),
        `<span>Dyadic distributions [1/2, 1/4, 1/8, 1/8] achieve exact zero coding redundancy L_huff = H = 1.75 bits.</span>`),
    ].join("");
  } else if (room === "bordavoting") {
    const names = ["Rail (A)", "Bus (B)", "Bike (C)"];
    const cw = data.condorcet_winner < 0 ? "NONE (CYCLE)" : names[Math.round(data.condorcet_winner)];
    kpi.innerHTML = [
      kpiHTML("Condorcet Winner", cw, `Cycle detected: ${data.condorcet_cycle}`),
      kpiHTML("Plurality vs Borda", `${names[Math.round(data.plurality_winner)]} / ${names[Math.round(data.borda_winner)]}`, `Disagree: ${data.borda_plurality_disagree}`),
      kpiHTML("Pairwise Margins", `AB:${Math.round(data.margin_ab)} BC:${Math.round(data.margin_bc)} CA:${Math.round(data.margin_ca)}`, `Voters = ${Math.round(data.total_voters)}`),
      kpiHTML("Total Borda Points", `${Math.round(data.total_borda_points)}`, `Exact 3 * N invariant`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Borda Count Scores Across Three Metropolitan Transit Modes", "hermeneia::borda_condorcet_voting_paradox",
        renderBarSVG(["Rail (A)", "Bus (B)", "Bike (C)"], data.borda_scores, null, "--accent-forest"),
        `<span class="badge ${data.condorcet_cycle ? "warn" : "ok"}">${data.condorcet_cycle ? "Condorcet Majority Cycle Active" : "Transitive Condorcet Winner"}</span>`),
      cardHTML("Plurality First-Place Votes vs Pairwise Margins", "urban::ranked_choice_transit_vote",
        renderBarSVG(["Pl A", "Pl B", "Pl C", "A-B", "B-C", "C-A"],
          [data.plurality_scores[0], data.plurality_scores[1], data.plurality_scores[2], data.margin_ab, data.margin_bc, data.margin_ca],
          null, "--accent-rose"),
        `<span>Under [40, 35, 25], Rail wins Plurality, Bus wins Borda, and pairwise majorities cycle A > B > C > A.</span>`),
    ].join("");
  } else if (room === "gibbsfree") {
    kpi.innerHTML = [
      kpiHTML("Consumer Surplus F", fmt(data.free_energy, 4), `Exact (1/beta)*ln Z`),
      kpiHTML("Mean Util & Entropy", `${fmt(data.mean_utility, 3)} / ${fmt(data.entropy_nats, 3)}`, `F = E[u] + H/beta`),
      kpiHTML("Utility Variance", fmt(data.var_utility, 4), `d^2(ln Z) / d(beta)^2`),
      kpiHTML("Legendre Duality Gap", fmtSci(data.legendre_error), `Machine-zero Gibbs identity`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Gibbs Free Energy F(beta), Mean Utility E[u] & Entropy H(beta)", "klimax::gibbs_helmholtz_partition",
        renderLineSVG(data.beta_sweep, [
          { ys: data.free_energy_sweep, color: "--accent-forest" },
          { ys: data.mean_util_sweep, color: "--accent-warm" },
          { ys: data.entropy_sweep, color: "--ink" },
        ], { ymin: 0, vline: data.rationality_beta, xLabel: "Inverse Temp beta (Green=Surplus F, Warm=Mean u, Ink=Entropy H)" }),
        `<span class="badge ok">Legendre Gap = ${fmtSci(data.legendre_error)}</span>`),
      cardHTML("McFadden Logit Mode Choice Shares Across 4 Transit Alternatives", "economics::logit_gibbs_discrete_choice",
        renderBarSVG(["Rail", "Car", "Bus", "Walk"], data.probs, 1.0, "--accent-forest"),
        `<span>Log-sum surplus strictly dominates mean utility by the entropy bonus H(p)/beta for all finite beta.</span>`),
    ].join("");
  } else if (room === "leontiefio") {
    kpi.innerHTML = [
      kpiHTML("Perron Root rho(A)", fmt(data.perron_root, 3), `Hawkins-Simon: ${data.hawkins_simon_holds}`),
      kpiHTML("Aggregate Multiplier", `${fmt(data.aggregate_multiplier, 3)}x`, `Exact 1 / (1 - rho)`),
      kpiHTML("Total Gross Output", fmt(data.total_gross_output, 1), `Demand = ${fmt(data.total_demand, 1)}`),
      kpiHTML("Neumann 40-Term Err", fmtSci(data.neumann_series_error), `Interm share = ${fmt(data.intermediate_output_share * 100, 1)}%`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Gross Sector Output (I - A)^(-1) d vs Final Demand", "ploke::leontief_perron_frobenius",
        renderBarSVG(["Eng Out", "Mfg Out", "Srv Out", "Eng Dem", "Mfg Dem", "Srv Dem"],
          [data.gross_output[0], data.gross_output[1], data.gross_output[2], data.final_demand[0], data.final_demand[1], data.final_demand[2]],
          null, "--accent-forest"),
        `<span class="badge ok">Hawkins-Simon Certified (det = ${fmt(data.det_i_minus_a, 3)})</span>`),
      cardHTML("Sector Multipliers & Spectral Margin Diagnostics", "economics::leontief_input_output_multiplier",
        renderBarSVG(["Mult Eng", "Mult Mfg", "Mult Srv", "Perron rho", "1 - rho"],
          [data.sector_multipliers[0], data.sector_multipliers[1], data.sector_multipliers[2], data.perron_root, 1.0 - data.perron_root],
          null, "--accent-warm"),
        `<span>Exact circulant inverse matches the 40-term Neumann series expansion to ${fmtSci(data.neumann_series_error)}.</span>`),
    ].join("");
  } else if (room === "bellmanval") {
    kpi.innerHTML = [
      kpiHTML("Contraction Ratio", fmt(data.observed_contraction_ratio, 4), `Bound <= beta = ${fmt(data.discount_beta, 2)}`),
      kpiHTML("Optimal Renew State", `s* = ${Math.round(data.optimal_threshold_state)}`, `Steady V(0) = ${fmt(data.steady_asset_cost, 2)}`),
      kpiHTML("Bellman Residual", fmtSci(data.max_bellman_residual), `Certified: ${data.contraction_certified}`),
      kpiHTML("Replace Policy", `[${data.replace_policy.map((x) => Math.round(x)).join(",")}]`, `0=Keep · 1=Rebuild`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Geometric Banach Sup-Norm Residual Convergence ||T(V) - V||", "hermeneia::banach_bellman_contraction",
        renderLineSVG(data.iter_idx, [{ ys: data.residual_history, color: "--accent-forest" }],
          { ymin: 0, xLabel: "Value Iteration Step k (Monotone Contraction <= beta^k)" }),
        `<span class="badge ok">Blackwell-Banach Contraction Certified: ${data.contraction_certified}</span>`),
      cardHTML("Optimal Infinite-Horizon Asset Cost V*(s) Across Decay States", "urban::infrastructure_bellman_renewal",
        renderBarSVG(["State 0", "State 1", "State 2", "State 3", "State 4"], data.value_fn, null, "--accent-warm"),
        `<span>Monotone threshold renewal caps operating cost at R + beta*V*(0) for degraded states s >= s*.</span>`),
    ].join("");
  } else if (room === "noethercorridor") {
    kpi.innerHTML = [
      kpiHTML("Noether Angular Flux J", fmt(data.initial_angular_momentum, 4), `Conserved: ${data.noether_conserved}`),
      kpiHTML("Max Noether Drift", fmtSci(data.max_noether_drift), `Exact SO(2) discrete symmetry`),
      kpiHTML("Energy & Oscillation", fmt(data.initial_energy, 3), `Bounded dE = ${fmt(data.max_energy_oscillation, 4)}`),
      kpiHTML("Tetra-Millennium Seal", "400 / 200 / 4,000", `400 mods · 200 rooms · 4,000 thms`),
    ].join("");
    grid.innerHTML = [
      cardHTML("Symplectic Orbit Coordinates x(t) & y(t) Under Central Stiffness", "ploke::discrete_noether_lagrangian",
        renderLineSVG(data.step_sweep, [
          { ys: data.x_orbit, color: "--accent-forest" },
          { ys: data.y_orbit, color: "--accent-warm" },
        ], { xLabel: "Variational Step n (Green=x_n, Warm=y_n under Stormer-Verlet)" }),
        `<span class="badge ok">4,000-Theorem / 400-Module / 200-Room Master Seal</span>`),
      cardHTML("Discrete Noether Angular Momentum J_n vs Symplectic Energy E_n", "urban::noether_corridor_conservation",
        renderLineSVG(data.step_sweep, [
          { ys: data.angmom_sweep, color: "--accent-rose" },
          { ys: data.energy_sweep, color: "--ink" },
        ], { ymin: 0, xLabel: "Variational Step n (Rose=Exact Noether J_n, Ink=Bounded Energy E_n)" }),
        `<span>Veselov variational symmetry preserves discrete angular momentum to ${fmtSci(data.max_noether_drift)} with zero secular drift.</span>`),
    ].join("");
  }
}

function buildControls(room) {
  const cfg = ROOMS[room];
  const st = roomState[room];
  const deck = document.getElementById("control-deck");
  const presetsHTML = cfg.presets.map((p, idx) => `<button class="preset-btn" data-preset="${idx}">${p.label}</button>`).join("");
  const ctrlsHTML = cfg.controls.map((c) => {
    if (c.type === "select") {
      const opts = c.options.map((o) => `<option value="${o}"${st[c.key] === o ? " selected" : ""}>${o}</option>`).join("");
      return `<div class="ctrl"><div class="ctrl-head"><span>${c.label}</span></div><select data-key="${c.key}">${opts}</select></div>`;
    }
    return `<div class="ctrl"><div class="ctrl-head"><span>${c.label}</span><span class="ctrl-val" id="val-${c.key}">${Number(st[c.key]).toFixed(2)}</span></div><input type="range" data-key="${c.key}" min="${c.min}" max="${c.max}" step="${c.step}" value="${st[c.key]}"></div>`;
  }).join("");
  deck.innerHTML = `<h2 class="deck-title">${cfg.title}</h2><p class="deck-note">${cfg.note}</p><div class="preset-row">${presetsHTML}</div>${ctrlsHTML}`;

  deck.querySelectorAll(".preset-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      const idx = Number(btn.dataset.preset);
      roomState[room] = { ...cfg.presets[idx].values };
      buildControls(room);
      runActiveRoom();
    });
  });
  deck.querySelectorAll("input[type='range']").forEach((inp) => {
    inp.addEventListener("input", () => {
      const k = inp.dataset.key;
      roomState[room][k] = Number(inp.value);
      const vEl = document.getElementById(`val-${k}`);
      if (vEl) vEl.textContent = Number(inp.value).toFixed(2);
      runActiveRoom();
    });
  });
  deck.querySelectorAll("select").forEach((sel) => {
    sel.addEventListener("change", () => {
      roomState[room][sel.dataset.key] = sel.value;
      runActiveRoom();
    });
  });
}

let inflight = 0;
async function runActiveRoom() {
  const token = ++inflight;
  const room = activeRoom;
  const cfg = ROOMS[room];
  document.getElementById("status-line").textContent = "Computing in native C++20...";
  try {
    const resp = await fetch(cfg.endpoint, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(roomState[room]),
    });
    const json = await resp.json();
    if (token !== inflight) return;
    if (!json.ok) throw new Error(json.error || "Engine error");
    lastResult = json.result;
    renderRoomResult(room, lastResult);
    document.getElementById("status-line").textContent = `C++20 OK · Room: ${room}`;
  } catch (err) {
    document.getElementById("status-line").textContent = `Error: ${err.message}`;
  }
}

document.querySelectorAll(".tab").forEach((t) => {
  t.addEventListener("click", () => {
    document.querySelectorAll(".tab").forEach((x) => x.classList.remove("active"));
    t.classList.add("active");
    activeRoom = t.dataset.room;
    buildControls(activeRoom);
    runActiveRoom();
  });
});

document.getElementById("btn-theme").addEventListener("click", (e) => {
  const cur = document.documentElement.getAttribute("data-theme") || "day";
  const next = cur === "day" ? "night" : "day";
  document.documentElement.setAttribute("data-theme", next);
  e.target.textContent = next === "day" ? "Night Mode" : "Day Mode";
  if (lastResult) renderRoomResult(activeRoom, lastResult);
});

document.getElementById("btn-seal").addEventListener("click", async () => {
  const banner = document.getElementById("seal-banner");
  const resp = await fetch("/api/seal", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ room: activeRoom, params: roomState[activeRoom], result: lastResult }),
  });
  const json = await resp.json();
  banner.textContent = `SHA-256 SEAL [${activeRoom}]: ${json.sha256} (${json.bytes} canonical bytes)`;
  banner.classList.remove("hidden");
});

const urlParams = new URLSearchParams(window.location.search);
const initRoom = urlParams.get("room");
if (initRoom && ROOMS[initRoom]) {
  activeRoom = initRoom;
  let activeTabEl = null;
  document.querySelectorAll(".tab").forEach((x) => {
    const isAct = x.dataset.room === activeRoom;
    x.classList.toggle("active", isAct);
    if (isAct) activeTabEl = x;
  });
  const scrollActiveTab = () => {
    if (!activeTabEl) return;
    const nav = activeTabEl.parentElement;
    if (nav) {
      nav.scrollTop = Math.max(0, activeTabEl.offsetTop - nav.offsetTop - (nav.clientHeight - activeTabEl.clientHeight) / 2);
    }
  };
  requestAnimationFrame(scrollActiveTab);
  if (document.fonts && document.fonts.ready) {
    document.fonts.ready.then(() => requestAnimationFrame(scrollActiveTab));
  }
}
if (urlParams.get("theme") === "night") {
  document.documentElement.setAttribute("data-theme", "night");
  document.getElementById("btn-theme").textContent = "Day Mode";
}

const searchInput = document.getElementById("room-search");
const filterCountEl = document.getElementById("filter-count");
let activeRange = "all";

function applyRoomFilter() {
  const q = (searchInput ? searchInput.value : "").trim().toLowerCase();
  const [lo, hi] = activeRange === "all" ? [1, 9999] : activeRange.split("-").map(Number);
  let shown = 0;
  document.querySelectorAll(".tab").forEach((t, idx) => {
    const num = idx + 1;
    const key = t.dataset.room || "";
    const cfg = ROOMS[key] || {};
    const hay = `${num} #${num} ${t.textContent} ${key} ${cfg.title || ""} ${cfg.note || ""}`.toLowerCase();
    const match = (num >= lo && num <= hi) && (!q || hay.includes(q));
    t.style.display = match ? "" : "none";
    if (match) shown += 1;
  });
  if (filterCountEl) filterCountEl.textContent = `${shown} / 188`;
}

if (searchInput) {
  searchInput.addEventListener("input", applyRoomFilter);
  searchInput.addEventListener("keydown", (ev) => {
    if (ev.key === "Enter") {
      const first = Array.from(document.querySelectorAll(".tab")).find((t) => t.style.display !== "none");
      if (first) first.click();
    }
  });
}

document.querySelectorAll("#filter-pills .pill").forEach((p) => {
  p.addEventListener("click", () => {
    document.querySelectorAll("#filter-pills .pill").forEach((x) => x.classList.remove("active"));
    p.classList.add("active");
    activeRange = p.dataset.range || "all";
    applyRoomFilter();
  });
});

if (urlParams.get("q") && searchInput) {
  searchInput.value = urlParams.get("q");
  applyRoomFilter();
}

buildControls(activeRoom);
runActiveRoom();
