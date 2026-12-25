(() => {
  const ROOMS = {
    cell: {
      endpoint: "/api/cell-lab",
      title: "Cell Biology & ADR 0279 Bridge",
      note: "Perturb signalling saturation, axon current, mitotic DNA-damage checkpoints, oxygen supply, and pyrimidine metabolism feeding cotranscriptional 5' expansion.",
      presets: [
        { label: "Healthy Aerobic", vals: { o2_cap: 6.0, checkpoint_inhibition: 0.0, dhodh_activity: 1.0, uridine_salvage: 0.0, hh_current_uA_cm2: 10.0 } },
        { label: "DNA-Damage Arrest", vals: { o2_cap: 6.0, checkpoint_inhibition: 2.0, dhodh_activity: 1.0, uridine_salvage: 0.0, hh_current_uA_cm2: 10.0 } },
        { label: "DHODH Block", vals: { o2_cap: 6.0, checkpoint_inhibition: 0.0, dhodh_activity: 0.08, uridine_salvage: 0.0, hh_current_uA_cm2: 10.0 } },
        { label: "Uridine Rescue", vals: { o2_cap: 6.0, checkpoint_inhibition: 0.0, dhodh_activity: 0.08, uridine_salvage: 0.35, hh_current_uA_cm2: 10.0 } },
        { label: "Hypoxic Glycolysis", vals: { o2_cap: 0.0, checkpoint_inhibition: 0.0, dhodh_activity: 1.0, uridine_salvage: 0.0, hh_current_uA_cm2: 10.0 } },
      ],
      controls: [
        { key: "hh_current_uA_cm2", label: "Axon Current I_ext (uA/cm^2)", min: 0, max: 25, step: 0.5, val: 10.0 },
        { key: "checkpoint_inhibition", label: "DNA-Damage Checkpoint k_chk", min: 0, max: 2.5, step: 0.1, val: 0.0 },
        { key: "o2_cap", label: "FBA O2 Cap (mol/mol Glc)", min: 0, max: 6.0, step: 0.5, val: 6.0 },
        { key: "dhodh_activity", label: "DHODH Activity (de novo UTP)", min: 0.04, max: 1.0, step: 0.04, val: 0.12 },
        { key: "uridine_salvage", label: "Uridine Salvage Flux (mM/min)", min: 0.0, max: 0.5, step: 0.05, val: 0.0 },
        { key: "mapk_J3", label: "MAPK Tier-3 Saturation J3", min: 0.02, max: 0.4, step: 0.02, val: 0.08 },
      ],
    },
    microbe: {
      endpoint: "/api/microbe-lab",
      title: "Microbiology & Evolutionary Laws",
      note: "Explore Monod chemostat washout, Scott-Hwa proteome allocation, Luria-Delbruck fluctuations, Nowak-May antiviral eradication, and Regoes Mutant Selection Windows.",
      presets: [
        { label: "Optimal Chemostat", vals: { dilution_D: 0.84, kappa_t: 4.5, kappa_n: 3.0, luria_m: 1.5, drug_efficacy: 0.0, cross_feed_leakage: 0.35 } },
        { label: "Chloramphenicol Slow", vals: { dilution_D: 0.40, kappa_t: 1.4, kappa_n: 4.5, luria_m: 1.5, drug_efficacy: 0.0, cross_feed_leakage: 0.35 } },
        { label: "Antiviral Eradication", vals: { dilution_D: 0.40, kappa_t: 4.5, kappa_n: 3.0, luria_m: 1.5, drug_efficacy: 0.85, cross_feed_leakage: 0.35 } },
        { label: "No Cross-Feeding", vals: { dilution_D: 0.40, kappa_t: 4.5, kappa_n: 3.0, luria_m: 1.5, drug_efficacy: 0.0, cross_feed_leakage: 0.0 } },
      ],
      controls: [
        { key: "dilution_D", label: "Chemostat Dilution D (h^-1)", min: 0.05, max: 1.05, step: 0.02, val: 0.40 },
        { key: "kappa_t", label: "Translational Capacity k_t", min: 0.8, max: 6.0, step: 0.1, val: 4.5 },
        { key: "kappa_n", label: "Nutritional Capacity k_n", min: 0.6, max: 6.0, step: 0.1, val: 3.0 },
        { key: "luria_m", label: "Mutation Events m / culture", min: 0.3, max: 4.0, step: 0.1, val: 1.5 },
        { key: "drug_efficacy", label: "Antiviral Efficacy epsilon", min: 0.0, max: 0.95, step: 0.05, val: 0.0 },
        { key: "cross_feed_leakage", label: "Metabolic Leakage l (Syntrophy)", min: 0.0, max: 0.65, step: 0.05, val: 0.35 },
      ],
    },
    physiology: {
      endpoint: "/api/physiology-lab",
      title: "Physiology & anatomy::vessels",
      note: "Tune Murray's bifurcation exponent gamma on a live anatomy::vessels::Tree and inspect exact wall-shear optimality, arterial Windkessel waveforms, and glucose-insulin homeostasis.",
      presets: [
        { label: "Murray Optimal (gamma=3)", vals: { murray_gamma: 3.0, generations: 4, heart_rate_bpm: 72, arterial_compliance: 1.5, insulin_sensitivity_scale: 0.25 } },
        { label: "Area-Preserving (gamma=2)", vals: { murray_gamma: 2.0, generations: 4, heart_rate_bpm: 72, arterial_compliance: 1.5, insulin_sensitivity_scale: 0.25 } },
        { label: "Stiff Hypertensive Aorta", vals: { murray_gamma: 3.0, generations: 4, heart_rate_bpm: 88, arterial_compliance: 0.7, insulin_sensitivity_scale: 0.25 } },
      ],
      controls: [
        { key: "murray_gamma", label: "Murray Exponent gamma", min: 2.0, max: 3.6, step: 0.05, val: 3.0 },
        { key: "generations", label: "Tree Bifurcation Depth", min: 2, max: 5, step: 1, val: 4 },
        { key: "heart_rate_bpm", label: "Heart Rate (bpm)", min: 48, max: 140, step: 2, val: 72 },
        { key: "arterial_compliance", label: "Arterial Compliance C (mL/mmHg)", min: 0.5, max: 2.5, step: 0.1, val: 1.5 },
        { key: "insulin_sensitivity_scale", label: "IR Sensitivity Fraction", min: 0.1, max: 1.0, step: 0.05, val: 0.25 },
      ],
    },
    airsea: {
      endpoint: "/api/air-sea-lab",
      title: "Air–Sea Bridge & Surface Waves",
      note: "Compute COARE 3.5 Monin-Obukhov fluxes, Charnock wind stress, Weiss/Wanninkhof CO2 exchange, JONSWAP spectra, and exact finite-depth linear wave dispersion.",
      presets: [
        { label: "Trade-Wind Tropics", vals: { u10_m_s: 8.5, sst_C: 26.0, air_temp_C: 24.0, fetch_km: 150, wave_period_s: 10.0, pco2_sea: 370 } },
        { label: "North Atlantic Gale", vals: { u10_m_s: 18.0, sst_C: 10.0, air_temp_C: 7.0, fetch_km: 300, wave_period_s: 12.0, pco2_sea: 330 } },
        { label: "Cold Upwelling (Stable)", vals: { u10_m_s: 8.0, sst_C: 12.0, air_temp_C: 18.0, fetch_km: 80, wave_period_s: 8.0, pco2_sea: 490 } },
      ],
      controls: [
        { key: "u10_m_s", label: "10-m Wind Speed U10 (m/s)", min: 2.0, max: 24.0, step: 0.5, val: 12.0 },
        { key: "sst_C", label: "Sea Surface Temp SST (C)", min: 2.0, max: 30.0, step: 1.0, val: 20.0 },
        { key: "air_temp_C", label: "Air Temperature T_air (C)", min: 0.0, max: 30.0, step: 1.0, val: 18.0 },
        { key: "fetch_km", label: "Wind Fetch X (km)", min: 15, max: 600, step: 15, val: 150 },
        { key: "wave_period_s", label: "Wave Period T (s)", min: 4.0, max: 18.0, step: 0.5, val: 10.0 },
        { key: "pco2_sea", label: "Ocean Surface pCO2 (uatm)", min: 260, max: 540, step: 10, val: 360 },
      ],
    },
    biosphere: {
      endpoint: "/api/biosphere-earth",
      title: "Coupled Carbon & Rosetta Atlas",
      note: "Compare Ocean CO2 uptake (air-sea::fluxes) directly alongside C3 Leaf photosynthesis (physiology::plants) under warming, and inspect the 10-fiber Rosetta Cross-Domain Structural Atlas.",
      presets: [
        { label: "Baseline (+0 C)", vals: { warming_dT_C: 0.0, u10_m_s: 8.5, ppfd_umol_m2_s: 1200, rh: 0.65 } },
        { label: "Moderate (+2 C)", vals: { warming_dT_C: 2.0, u10_m_s: 8.5, ppfd_umol_m2_s: 1200, rh: 0.65 } },
        { label: "Extreme (+4.5 C)", vals: { warming_dT_C: 4.5, u10_m_s: 8.5, ppfd_umol_m2_s: 1200, rh: 0.50 } },
      ],
      controls: [
        { key: "warming_dT_C", label: "Climate Warming Delta T (C)", min: 0.0, max: 6.0, step: 0.25, val: 0.0 },
        { key: "u10_m_s", label: "Ocean Wind Speed U10 (m/s)", min: 3.0, max: 20.0, step: 0.5, val: 8.5 },
        { key: "ppfd_umol_m2_s", label: "Canopy Light PPFD (umol/m2/s)", min: 150, max: 2000, step: 50, val: 1200 },
        { key: "rh", label: "Relative Humidity (0-1)", min: 0.25, max: 0.90, step: 0.05, val: 0.65 },
      ],
    },
    planetary: {
      endpoint: "/api/planetary-climate",
      title: "Planetary Climate & Atmosphere",
      note: "Explore the coupled 3-box ocean-atmosphere carbon cycle on air-sea::fluxes, Jin (1997) ENSO recharge-discharge Hopf bifurcation, 400-kyr Milankovitch 65N insolation, moist sounding CAPE, and Ekman spirals.",
      presets: [
        { label: "Supercritical ENSO + 10 PgC/y", vals: { emission_PgC_yr: 10.0, mu_bjerknes: 0.72, sfc_temp_C: 27.0, dewpoint_dep_C: 6.5, ekman_lat_deg: 45 } },
        { label: "Subcritical Damped ENSO", vals: { emission_PgC_yr: 10.0, mu_bjerknes: 0.48, sfc_temp_C: 27.0, dewpoint_dep_C: 6.5, ekman_lat_deg: 45 } },
        { label: "Severe Convective CAPE + SH", vals: { emission_PgC_yr: 18.0, mu_bjerknes: 0.78, sfc_temp_C: 30.0, dewpoint_dep_C: 4.0, ekman_lat_deg: -45 } },
      ],
      controls: [
        { key: "emission_PgC_yr", label: "100-yr Emission Pulse (PgC/yr)", min: 0.0, max: 22.0, step: 1.0, val: 10.0 },
        { key: "mu_bjerknes", label: "ENSO Bjerknes Coupling mu_B", min: 0.40, max: 0.86, step: 0.02, val: 0.72 },
        { key: "sfc_temp_C", label: "Surface Parcel Temp (C)", min: 15.0, max: 33.0, step: 1.0, val: 27.0 },
        { key: "dewpoint_dep_C", label: "Dewpoint Depression T - Td (C)", min: 1.0, max: 15.0, step: 0.5, val: 6.5 },
        { key: "ekman_lat_deg", label: "Ekman Latitude (deg)", min: -75, max: 75, step: 5, val: 45 },
      ],
    },
    emergence: {
      endpoint: "/api/emergence-earth",
      title: "Emergence, Ocean & Ecology",
      note: "Explore Gierer-Meinhardt Turing morphogenesis, Roy-Mucci ocean acidification (pH_T & Omega_arag), Mackenzie SOFAR sound channel & Airy isostasy, and Ricker period-doubling chaos & Hawk-Dove ESS.",
      presets: [
        { label: "Turing Stripes + Himalaya", vals: { turing_Dv: 0.50, ta_umol_kg: 2300, ocean_temp_C: 20, mountain_elev_m: 5000, hawk_value_V: 4, hawk_cost_C: 10 } },
        { label: "Equal-Diffusivity Flat", vals: { turing_Dv: 0.06, ta_umol_kg: 2300, ocean_temp_C: 20, mountain_elev_m: 5000, hawk_value_V: 4, hawk_cost_C: 10 } },
        { label: "Polar Low-TA Acidified", vals: { turing_Dv: 0.65, ta_umol_kg: 2150, ocean_temp_C: 4, mountain_elev_m: 8000, hawk_value_V: 6, hawk_cost_C: 8 } },
      ],
      controls: [
        { key: "turing_Dv", label: "Inhibitor Diffusivity D_v (D_u=0.05)", min: 0.05, max: 1.00, step: 0.05, val: 0.50 },
        { key: "ta_umol_kg", label: "Ocean Total Alkalinity TA (umol/kg)", min: 2050, max: 2550, step: 25, val: 2300 },
        { key: "ocean_temp_C", label: "Surface Ocean Temperature (C)", min: 2, max: 30, step: 1, val: 20 },
        { key: "mountain_elev_m", label: "Mountain Elevation h (m, Airy)", min: 1000, max: 8500, step: 500, val: 5000 },
        { key: "hawk_value_V", label: "Hawk-Dove Resource Value V", min: 1, max: 10, step: 1, val: 4 },
        { key: "hawk_cost_C", label: "Hawk-Dove Injury Cost C", min: 2, max: 18, step: 1, val: 10 },
      ],
    },
    demography: {
      endpoint: "/api/demography-worlds",
      title: "Demography & Planetary Worlds",
      note: "Perturb Gompertz-Makeham senescence, Rogers-Castro retirement migration, differentiated planetary core radii & MoIF, Eddington gray greenhouse depth, and Jeans thermal escape.",
      presets: [
        { label: "Earth Baseline", vals: { gompertz_gamma: 0.090, retire_peak_a3: 0.015, core_fraction_f: 0.55, core_density: 10900, ir_optical_depth: 0.85, exobase_temp_K: 1000 } },
        { label: "High Greenhouse + Dense Core", vals: { gompertz_gamma: 0.080, retire_peak_a3: 0.025, core_fraction_f: 0.68, core_density: 13000, ir_optical_depth: 6.50, exobase_temp_K: 1600 } },
        { label: "Thin Air & Slow Senescence", vals: { gompertz_gamma: 0.070, retire_peak_a3: 0.000, core_fraction_f: 0.25, core_density: 7800, ir_optical_depth: 0.15, exobase_temp_K: 400 } },
      ],
      controls: [
        { key: "gompertz_gamma", label: "Gompertz Senescence Rate gamma (yr^-1)", min: 0.060, max: 0.120, step: 0.005, val: 0.090 },
        { key: "retire_peak_a3", label: "Rogers-Castro Retirement Peak a3", min: 0.000, max: 0.030, step: 0.003, val: 0.015 },
        { key: "core_fraction_f", label: "Planetary Core Radius f = R_c/R", min: 0.15, max: 0.85, step: 0.02, val: 0.55 },
        { key: "core_density", label: "Iron Core Bulk Density (kg/m^3)", min: 6000, max: 14000, step: 250, val: 10900 },
        { key: "ir_optical_depth", label: "Eddington IR Optical Depth tau_IR", min: 0.0, max: 10.0, step: 0.25, val: 0.85 },
        { key: "exobase_temp_K", label: "Exobase Temperature T_exo (K)", min: 200, max: 2000, step: 100, val: 1000 },
      ],
    },
    mechanics: {
      endpoint: "/api/mechanics-precision",
      title: "Mechanics, Exergy & Precision Spine",
      note: "Explore Kinesin-1 Brownian-ratchet motor thermodynamics, Second-Law exergy & circularity retention, Fukuzono-Voight accelerating-failure warning, 2D Direct Stiffness trusses, N-layer radiation & great-circle routes.",
      presets: [
        { label: "Baseline Earth & Kinesin", vals: { motor_k_plus: 100, outdoor_temp_C: 0, heat_pump_cop: 4.0, recycling_yield_r: 0.80, voight_alpha: 2.0, truss_load_kN: 10 } },
        { label: "Extreme Cold & 90% Circular", vals: { motor_k_plus: 160, outdoor_temp_C: -15, heat_pump_cop: 3.0, recycling_yield_r: 0.90, voight_alpha: 1.8, truss_load_kN: 28 } },
        { label: "Mild Climate & High Load", vals: { motor_k_plus: 60, outdoor_temp_C: 10, heat_pump_cop: 5.5, recycling_yield_r: 0.50, voight_alpha: 2.2, truss_load_kN: 36 } },
      ],
      controls: [
        { key: "motor_k_plus", label: "Kinesin Forward Rate k_+ (s^-1)", min: 20, max: 260, step: 10, val: 100 },
        { key: "outdoor_temp_C", label: "Outdoor Dead-State Temp T_0 (C)", min: -20, max: 14, step: 2, val: 0 },
        { key: "heat_pump_cop", label: "Heat Pump COP", min: 2.0, max: 6.0, step: 0.25, val: 4.0 },
        { key: "recycling_yield_r", label: "Recycling Retention Yield r", min: 0.10, max: 0.92, step: 0.02, val: 0.80 },
        { key: "voight_alpha", label: "Voight Creep Exponent alpha", min: 1.5, max: 2.3, step: 0.1, val: 2.0 },
        { key: "truss_load_kN", label: "Apex Truss Load P (kN)", min: 4, max: 40, step: 2, val: 10 },
      ],
    },
    wave7: {
      endpoint: "/api/earth-tissue-logic",
      title: "Earth Rotation, Seafloor, Histology & ASPIC+ Logic",
      note: "Explore Earth's elastic Chandler wobble & LOD conservation, oceanic lithospheric half-space vs cooling-plate subsidence, Krogh tissue-cylinder radial O2 diffusion, and formal ASPIC+ structured argumentation attack induction.",
      presets: [
        { label: "Modern Earth & Reinstated A0", vals: { love_k2: 0.30, delta_H_atm_1e25: 5.0, plate_thickness_km: 125, krogh_Rt_um: 30, krogh_M0_scale: 1.0, undercut_active: 1, undermine_active: 0 } },
        { label: "Rigid Earth & Thin GDH1 Plate", vals: { love_k2: 0.00, delta_H_atm_1e25: -10.0, plate_thickness_km: 95, krogh_Rt_um: 24, krogh_M0_scale: 0.8, undercut_active: 0, undermine_active: 0 } },
        { label: "Hypoxic Muscle & Undermined A0", vals: { love_k2: 0.45, delta_H_atm_1e25: 12.0, plate_thickness_km: 140, krogh_Rt_um: 46, krogh_M0_scale: 3.0, undercut_active: 1, undermine_active: 1 } },
      ],
      controls: [
        { key: "love_k2", label: "Tidal Love Number k_2 (0 = Rigid)", min: 0.0, max: 0.65, step: 0.05, val: 0.30 },
        { key: "delta_H_atm_1e25", label: "Atmos. Ang. Mom. dH (10^25 kg m^2/s)", min: -15, max: 15, step: 1, val: 5 },
        { key: "plate_thickness_km", label: "Oceanic Plate Thickness L (km)", min: 75, max: 155, step: 5, val: 125 },
        { key: "krogh_Rt_um", label: "Krogh Tissue Cylinder R_t (um)", min: 20, max: 48, step: 2, val: 30 },
        { key: "krogh_M0_scale", label: "Tissue O2 Demand M_0 (x baseline)", min: 0.5, max: 3.5, step: 0.25, val: 1.0 },
        { key: "undercut_active", label: "ASPIC+ Undercut A2 -> r2 (0/1)", min: 0, max: 1, step: 1, val: 1 },
        { key: "undermine_active", label: "ASPIC+ Undermine A3 -> p (0/1)", min: 0, max: 1, step: 1, val: 0 },
      ],
    },
  };

  const urlParams = new URLSearchParams(window.location.search);
  const urlRoom = urlParams.get("room");
  if (urlParams.get("theme") === "night") {
    document.documentElement.setAttribute("data-theme", "night");
    const bt = document.getElementById("btn-theme");
    if (bt) bt.textContent = "Day Mode";
  }
  let activeRoom = (urlRoom && ROOMS[urlRoom]) ? urlRoom : "cell";
  if (activeRoom !== "cell") {
    document.querySelectorAll(".tab").forEach((x) => {
      x.classList.toggle("active", x.dataset.room === activeRoom);
    });
  }
  let lastData = null;
  const state = {};
  for (const [rk, cfg] of Object.entries(ROOMS)) {
    state[rk] = {};
    for (const c of cfg.controls) state[rk][c.key] = c.val;
  }

  const fmt = (v, d = 2) => (Number.isFinite(v) ? v.toFixed(d) : "—");
  const getCSS = (v) => getComputedStyle(document.documentElement).getPropertyValue(v).trim();

  function svgPlot({ width = 520, height = 250, xLabel = "", yLabel = "", series = [], xLog = false, yLog = false, vlines = [], hlines = [], yMinFixed = null, yMaxFixed = null }) {
    const pad = { l: 54, r: 18, t: 16, b: 38 };
    const pw = width - pad.l - pad.r;
    const ph = height - pad.t - pad.b;

    let xs = [], ys = [];
    for (const s of series) {
      for (let i = 0; i < s.x.length; i++) {
        const xv = xLog ? Math.log10(Math.max(s.x[i], 1e-12)) : s.x[i];
        const yv = yLog ? Math.log10(Math.max(s.y[i], 1e-12)) : s.y[i];
        if (Number.isFinite(xv) && Number.isFinite(yv)) { xs.push(xv); ys.push(yv); }
      }
    }
    let xmin = Math.min(...xs), xmax = Math.max(...xs);
    let ymin = yMinFixed !== null ? (yLog ? Math.log10(yMinFixed) : yMinFixed) : Math.min(...ys);
    let ymax = yMaxFixed !== null ? (yLog ? Math.log10(yMaxFixed) : yMaxFixed) : Math.max(...ys);
    if (xmax - xmin < 1e-12) { xmin -= 1; xmax += 1; }
    if (ymax - ymin < 1e-12) { ymin -= 1; ymax += 1; }
    const ypad = 0.07 * (ymax - ymin);
    if (yMinFixed === null) ymin -= ypad;
    if (yMaxFixed === null) ymax += ypad;

    const sx = (v) => pad.l + ((v - xmin) / (xmax - xmin)) * pw;
    const sy = (v) => pad.t + ph - ((v - ymin) / (ymax - ymin)) * ph;

    const gridCol = getCSS("--grid");
    const muted = getCSS("--muted");
    let out = `<svg viewBox="0 0 ${width} ${height}" xmlns="http://www.w3.org/2000/svg">`;
    for (let i = 0; i <= 4; i++) {
      const f = i / 4;
      const yv = ymin + f * (ymax - ymin);
      const yp = sy(yv);
      out += `<line x1="${pad.l}" y1="${yp.toFixed(1)}" x2="${pad.l + pw}" y2="${yp.toFixed(1)}" stroke="${gridCol}" stroke-width="1"/>`;
      const lbl = yLog ? `1e${yv.toFixed(0)}` : (Math.abs(yv) >= 100 ? yv.toFixed(0) : (Math.abs(yv) < 0.01 && yv !== 0 ? yv.toExponential(1) : yv.toFixed(2)));
      out += `<text x="${pad.l - 7}" y="${(yp + 3.5).toFixed(1)}" text-anchor="end" font-size="10" fill="${muted}">${lbl}</text>`;

      const xv = xmin + f * (xmax - xmin);
      const xp = sx(xv);
      out += `<line x1="${xp.toFixed(1)}" y1="${pad.t}" x2="${xp.toFixed(1)}" y2="${pad.t + ph}" stroke="${gridCol}" stroke-width="0.7" stroke-dasharray="2,3"/>`;
      const xlbl = xLog ? `${Math.pow(10, xv).toPrecision(2)}` : (Math.abs(xv) >= 100 ? xv.toFixed(0) : xv.toFixed(1));
      out += `<text x="${xp.toFixed(1)}" y="${pad.t + ph + 15}" text-anchor="middle" font-size="10" fill="${muted}">${xlbl}</text>`;
    }

    for (const hl of hlines) {
      const yv = yLog ? Math.log10(Math.max(hl.v, 1e-12)) : hl.v;
      if (yv >= ymin && yv <= ymax) {
        const yp = sy(yv);
        out += `<line x1="${pad.l}" y1="${yp.toFixed(1)}" x2="${pad.l + pw}" y2="${yp.toFixed(1)}" stroke="${hl.color}" stroke-width="1.3" stroke-dasharray="4,3"/>`;
      }
    }
    for (const vl of vlines) {
      const xv = xLog ? Math.log10(Math.max(vl.v, 1e-12)) : vl.v;
      if (xv >= xmin && xv <= xmax) {
        const xp = sx(xv);
        out += `<line x1="${xp.toFixed(1)}" y1="${pad.t}" x2="${xp.toFixed(1)}" y2="${pad.t + ph}" stroke="${vl.color}" stroke-width="1.4" stroke-dasharray="4,3"/>`;
      }
    }

    for (const s of series) {
      if (s.bars) {
        const bw = Math.max(3, (pw / Math.max(s.x.length, 1)) * 0.36);
        for (let i = 0; i < s.x.length; i++) {
          const xp = sx(s.x[i]) + (s.offset || 0);
          const yp = sy(s.y[i]);
          const y0 = sy(Math.max(ymin, 0));
          out += `<rect x="${(xp - bw / 2).toFixed(1)}" y="${Math.min(yp, y0).toFixed(1)}" width="${bw.toFixed(1)}" height="${Math.abs(y0 - yp).toFixed(1)}" fill="${s.color}" opacity="0.86" rx="1.5"/>`;
        }
      } else if (s.dots) {
        const rad = s.radius || 1.45;
        for (let i = 0; i < s.x.length; i++) {
          const xv = xLog ? Math.log10(Math.max(s.x[i], 1e-12)) : s.x[i];
          const yv = yLog ? Math.log10(Math.max(s.y[i], 1e-12)) : s.y[i];
          if (Number.isFinite(xv) && Number.isFinite(yv)) {
            out += `<circle cx="${sx(xv).toFixed(1)}" cy="${sy(yv).toFixed(1)}" r="${rad}" fill="${s.color}" opacity="0.62"/>`;
          }
        }
      } else {
        const pts = [];
        for (let i = 0; i < s.x.length; i++) {
          const xv = xLog ? Math.log10(Math.max(s.x[i], 1e-12)) : s.x[i];
          const yv = yLog ? Math.log10(Math.max(s.y[i], 1e-12)) : s.y[i];
          if (Number.isFinite(xv) && Number.isFinite(yv)) {
            pts.push(`${sx(xv).toFixed(1)},${sy(yv).toFixed(1)}`);
          }
        }
        const dash = s.dash ? ` stroke-dasharray="${s.dash}"` : "";
        out += `<polyline fill="none" stroke="${s.color}" stroke-width="${s.width || 2.2}"${dash} points="${pts.join(" ")}"/>`;
      }
    }

    out += `<line x1="${pad.l}" y1="${pad.t + ph}" x2="${pad.l + pw}" y2="${pad.t + ph}" stroke="${muted}" stroke-width="1.1"/>`;
    out += `<line x1="${pad.l}" y1="${pad.t}" x2="${pad.l}" y2="${pad.t + ph}" stroke="${muted}" stroke-width="1.1"/>`;
    out += `<text x="${pad.l + pw / 2}" y="${height - 5}" text-anchor="middle" font-size="10.5" fill="${muted}">${xLabel}</text>`;
    out += `<text x="14" y="${pad.t + ph / 2}" text-anchor="middle" font-size="10.5" fill="${muted}" transform="rotate(-90 14 ${pad.t + ph / 2})">${yLabel}</text>`;
    out += `</svg>`;
    return out;
  }

  function svgVascularTree(vt) {
    const W = 520, H = 250, pad = 26;
    const segs = vt.segments;
    let xmin = Infinity, xmax = -Infinity, ymin = Infinity, ymax = -Infinity;
    for (const s of segs) {
      xmin = Math.min(xmin, s.x0, s.x1); xmax = Math.max(xmax, s.x0, s.x1);
      ymin = Math.min(ymin, s.y0, s.y1); ymax = Math.max(ymax, s.y0, s.y1);
    }
    const sx = (x) => pad + ((x - xmin) / Math.max(1e-6, xmax - xmin)) * (W - 2 * pad);
    const sy = (y) => pad + ((y - ymin) / Math.max(1e-6, ymax - ymin)) * (H - 2 * pad);
    const pColor = (p) => {
      const t = Math.max(0, Math.min(1, (p - 20) / 80));
      const r = Math.round(29 + t * 195);
      const g = Math.round(78 + (1 - Math.abs(t - 0.5) * 2) * 95);
      const b = Math.round(216 - t * 185);
      return `rgb(${r},${g},${b})`;
    };
    let out = `<svg viewBox="0 0 ${W} ${H}" xmlns="http://www.w3.org/2000/svg">`;
    for (const s of segs) {
      const pm = 0.5 * (s.p_start_mmHg + s.p_end_mmHg);
      const sw = Math.max(1.8, s.radius_mm * 2.1);
      out += `<line x1="${sx(s.x0).toFixed(1)}" y1="${sy(s.y0).toFixed(1)}" x2="${sx(s.x1).toFixed(1)}" y2="${sy(s.y1).toFixed(1)}" stroke="${pColor(pm)}" stroke-width="${sw.toFixed(1)}" stroke-linecap="round"><title>${s.name}: r=${s.radius_mm.toFixed(2)} mm | Q=${s.flow_mL_min.toFixed(1)} mL/min | P=${pm.toFixed(1)} mmHg | WSS=${s.wall_shear_stress_Pa.toFixed(3)} Pa</title></line>`;
    }
    out += `<text x="12" y="18" font-size="10.5" fill="${getCSS("--muted")}">Hover any vessel segment for exact Poiseuille-Kirchhoff pressure &amp; wall shear stress</text>`;
    out += `</svg>`;
    return out;
  }

  function svgRosettaHeatmap(be) {
    const W = 760, H = 265, padL = 175, padT = 22, padB = 40, padR = 20;
    const rows = be.rosetta_life_earth;
    const cols = be.fiber_names;
    const cw = (W - padL - padR) / cols.length;
    const rh = (H - padT - padB) / rows.length;
    const muted = getCSS("--muted");
    const ink = getCSS("--ink");
    let out = `<svg viewBox="0 0 ${W} ${H}" xmlns="http://www.w3.org/2000/svg">`;
    rows.forEach((r, ri) => {
      out += `<text x="${padL - 8}" y="${(padT + (ri + 0.65) * rh).toFixed(1)}" text-anchor="end" font-size="10" fill="${ink}">${r.id} (${r.domain})</text>`;
      r.fibers.forEach((val, ci) => {
        const a = Math.max(0.08, Math.min(1, val));
        const fill = `rgba(29, 78, 216, ${a.toFixed(2)})`;
        out += `<rect x="${(padL + ci * cw + 1).toFixed(1)}" y="${(padT + ri * rh + 1).toFixed(1)}" width="${(cw - 2).toFixed(1)}" height="${(rh - 2).toFixed(1)}" fill="${fill}" rx="2"><title>${r.name} · ${cols[ci]} = ${val.toFixed(2)}</title></rect>`;
        out += `<text x="${(padL + (ci + 0.5) * cw).toFixed(1)}" y="${(padT + (ri + 0.68) * rh).toFixed(1)}" text-anchor="middle" font-size="8.5" fill="${val > 0.55 ? "#ffffff" : ink}">${val.toFixed(2)}</text>`;
      });
    });
    cols.forEach((c, ci) => {
      out += `<text x="${(padL + (ci + 0.5) * cw).toFixed(1)}" y="${H - 12}" text-anchor="middle" font-size="10" fill="${muted}">${c}</text>`;
    });
    out += `</svg>`;
    return out;
  }

  const card = (title, tag, bodyHtml, footHtml, wide = false) => `
    <article class="card ${wide ? "wide" : ""}">
      <div class="card-head"><h3 class="card-title">${title}</h3><span class="card-tag">${tag}</span></div>
      ${bodyHtml}
      <div class="card-foot">${footHtml}</div>
    </article>`;

  const leg = (col, text) => `<span><span class="legend-dot" style="background:${col}"></span>${text}</span>`;

  function renderControls() {
    const cfg = ROOMS[activeRoom];
    const deck = document.getElementById("control-deck");
    let html = `<h2 class="deck-title">${cfg.title}</h2><p class="deck-note">${cfg.note}</p><div class="preset-row">`;
    cfg.presets.forEach((p, idx) => {
      html += `<button class="preset-btn" data-preset="${idx}">${p.label}</button>`;
    });
    html += `</div>`;
    for (const c of cfg.controls) {
      const v = state[activeRoom][c.key];
      html += `
        <div class="ctrl">
          <div class="ctrl-head"><span>${c.label}</span><span class="ctrl-val" id="val-${c.key}">${v}</span></div>
          <input type="range" id="inp-${c.key}" min="${c.min}" max="${c.max}" step="${c.step}" value="${v}">
        </div>`;
    }
    deck.innerHTML = html;

    deck.querySelectorAll(".preset-btn").forEach((btn) => {
      btn.addEventListener("click", () => {
        const p = cfg.presets[Number(btn.dataset.preset)];
        Object.assign(state[activeRoom], p.vals);
        renderControls();
        refresh();
      });
    });
    for (const c of cfg.controls) {
      const inp = document.getElementById(`inp-${c.key}`);
      inp.addEventListener("input", () => {
        state[activeRoom][c.key] = Number(inp.value);
        document.getElementById(`val-${c.key}`).textContent = inp.value;
      });
      inp.addEventListener("change", refresh);
    }
  }

  function renderKpis(items) {
    document.getElementById("kpi-strip").innerHTML = items.map((k) => `
      <div class="kpi">
        <div class="kpi-label">${k.label}</div>
        <div class="kpi-value">${k.val}</div>
        <div class="kpi-sub">${k.sub}</div>
      </div>`).join("");
  }

  function renderRoomData(d) {
    const cBlue = getCSS("--accent"), cWarm = getCSS("--accent-warm"), cFor = getCSS("--accent-forest"),
          cPlum = getCSS("--accent-plum"), cOch = getCSS("--accent-ochre"), cTeal = getCSS("--accent-teal");
    const grid = document.getElementById("plot-grid");

    if (activeRoom === "cell") {
      renderKpis([
        { label: "FBA ATP Yield", val: `${fmt(d.metabolism_fba.atp_yield, 1)} ATP`, sub: `O2 cap = ${fmt(d.metabolism_fba.o2_cap, 1)} | ker(S^T)=${d.metabolism_fba.conservation_law_count}` },
        { label: "MAPK Tier-3 Hill", val: `nH = ${fmt(d.mapk.hill_tier3, 2)}`, sub: `T1 ${fmt(d.mapk.hill_tier1, 2)} -> T2 ${fmt(d.mapk.hill_tier2, 2)}` },
        { label: "Cell Cycle State", val: d.cell_cycle.arrested ? "ARRESTED" : `${fmt(d.cell_cycle.mean_cycle_period_min, 1)} m`, sub: `Divisions: ${d.cell_cycle.division_count} | ln(2)/mu = ${fmt(d.cell_cycle.theoretical_period_min, 1)} m` },
        { label: "ADR 0279 Escape", val: `${fmt(d.pyrimidine_5prime_bridge.p_escape * 100, 1)}%`, sub: `[UTP] = ${fmt(d.pyrimidine_5prime_bridge.steady_utp_mM, 3)} mM | TUR = ${fmt(d.pyrimidine_5prime_bridge.tur_product, 2)}` },
      ]);
      grid.innerHTML = [
        card("Huang-Ferrell 3-Tier MAPK Cascade", "cell_biology::signalling",
          svgPlot({ xLabel: "Stimulus (log)", yLabel: "Active Fraction", xLog: true, yMinFixed: 0, yMaxFixed: 1.05, series: [
            { x: d.mapk.stimulus, y: d.mapk.tier1, color: cOch, dash: "4,3" },
            { x: d.mapk.stimulus, y: d.mapk.tier2, color: cBlue },
            { x: d.mapk.stimulus, y: d.mapk.tier3, color: cWarm, width: 2.6 },
          ]}),
          leg(cOch, `T1 nH=${fmt(d.mapk.hill_tier1,2)}`) + leg(cBlue, `T2 nH=${fmt(d.mapk.hill_tier2,2)}`) + leg(cWarm, `T3 nH=${fmt(d.mapk.hill_tier3,2)}`)),
        card("Hodgkin-Huxley Action Potential", "cell_biology::membranes",
          svgPlot({ xLabel: "Time (ms)", yLabel: "V_m (mV)", yMinFixed: -95, yMaxFixed: 65,
            hlines: [{ v: d.hodgkin_huxley.E_K_mV, color: cFor }, { v: d.hodgkin_huxley.E_Na_mV, color: cWarm }],
            series: [{ x: d.hodgkin_huxley.t_ms, y: d.hodgkin_huxley.V_mV, color: cBlue, width: 2.2 }] }),
          leg(cBlue, `${d.hodgkin_huxley.spike_count} spikes`) + leg(cFor, `E_K=${fmt(d.hodgkin_huxley.E_K_mV,1)} mV`) + leg(cWarm, `E_Na=${fmt(d.hodgkin_huxley.E_Na_mV,1)} mV`)),
        card("Tyson-Novak Mitotic Oscillator", "cell_biology::cycle",
          svgPlot({ xLabel: "Time (min)", yLabel: "CDK1 & Cell Mass", series: [
            { x: d.cell_cycle.t_min, y: d.cell_cycle.cdk1, color: cBlue, width: 2.3 },
            { x: d.cell_cycle.t_min, y: d.cell_cycle.mass, color: cFor, dash: "5,3" },
          ]}),
          leg(cBlue, "CDK1/CyclinB") + leg(cFor, "Cell Mass M") + `<span>Status: ${d.cell_cycle.arrested ? "DNA-Damage Arrest" : "Cycling"}</span>`),
        card("DHODH -> UTP -> ADR 0279 5' Expansion Rescue", "cell_biology::metabolism + genomics",
          svgPlot({ xLabel: "Relative DHODH Activity", yLabel: "Promoter Escape P_esc", yMinFixed: 0, yMaxFixed: 1.0,
            vlines: [{ v: d.pyrimidine_5prime_bridge.dhodh_activity, color: cPlum }],
            series: [
              { x: d.pyrimidine_5prime_bridge.dhodh_grid, y: d.pyrimidine_5prime_bridge.pesc_no_uri, color: cWarm, width: 2.4 },
              { x: d.pyrimidine_5prime_bridge.dhodh_grid, y: d.pyrimidine_5prime_bridge.pesc_with_uri, color: cFor, dash: "5,3", width: 2.4 },
            ]}),
          leg(cWarm, "No uridine") + leg(cFor, "+0.35 mM/min uridine salvage") + leg(cPlum, "Current DHODH")),
      ].join("");
    } else if (activeRoom === "microbe") {
      renderKpis([
        { label: "Chemostat Output", val: d.chemostat.washed_out ? "WASHOUT" : `${fmt(d.chemostat.productivity, 3)} g/Lh`, sub: `D_opt = ${fmt(d.chemostat.D_optimal, 3)} | D_crit = ${fmt(d.chemostat.D_critical, 3)}` },
        { label: "Scott-Hwa Growth", val: `${fmt(d.scott_hwa.growth_rate_per_hr, 2)} h^-1`, sub: `phi_R = ${fmt(d.scott_hwa.phi_R * 100, 1)}% | Td = ${fmt(d.scott_hwa.doubling_time_min, 0)} min` },
        { label: "Luria-Delbruck Fano", val: `${fmt(d.luria_delbruck.fano_factor, 1)}x`, sub: `Poisson null = 1.0x (m = ${fmt(d.luria_delbruck.m, 1)})` },
        { label: "Within-Host R0_eff", val: fmt(d.viral_infection.R0_effective, 2), sub: `eps_c = ${fmt(d.viral_infection.critical_efficacy, 2)} | ${d.viral_infection.endemic ? "Endemic" : "Cleared"}` },
      ]);
      const ks = d.luria_delbruck.prob.slice(0, 16).map((_, i) => i);
      const lambdaBadges = `<div class="badge-row">${d.lambda_switch.map((x) =>
        `<span class="badge ${x.lysogenic ? "lyso" : "lytic"}">MOI=${x.moi}: ${x.lysogenic ? "LYSOGENY (CI)" : "LYSIS (Cro)"}</span>`
      ).join("")}</div>`;
      grid.innerHTML = [
        card("Scott-Hwa (2010) Dual Linear Proteome Laws", "microbiology::growth",
          svgPlot({ xLabel: "Growth Rate lambda (h^-1)", yLabel: "Ribosome Fraction phi_R", series: [
            { x: d.scott_hwa.nutr_lambda, y: d.scott_hwa.nutr_phiR, color: cBlue, width: 2.4 },
            { x: d.scott_hwa.cm_lambda, y: d.scott_hwa.cm_phiR, color: cWarm, width: 2.4, dash: "5,3" },
          ]}),
          leg(cBlue, "Nutrient sweep (+1/k_t)") + leg(cWarm, "Chloramphenicol (-1/k_n)")),
        card("Luria-Delbruck vs. Poisson Fluctuations", "microbiology::growth",
          svgPlot({ xLabel: "Resistant Mutants k", yLabel: "Probability P(K=k)", yMinFixed: 0, series: [
            { x: ks, y: d.luria_delbruck.prob.slice(0, 16), color: cWarm, bars: true, offset: -5 },
            { x: ks, y: d.luria_delbruck.poisson_prob.slice(0, 16), color: cBlue, bars: true, offset: 5 },
          ]}),
          leg(cWarm, "Luria-Delbruck jackpot") + leg(cBlue, "Poisson null") + `<span>Cross-feeding survivors: ${d.cross_feeding.surviving_species}/2</span>`),
        card("Balaban Biphasic Persistence & Phage Lambda Switch", "microbiology::growth + phages",
          svgPlot({ xLabel: "Antibiotic Exposure (h)", yLabel: "log10 Survival", yLog: true, yMinFixed: 1e-5, yMaxFixed: 1.5, series: [
            { x: d.persistence.t_hr, y: d.persistence.total_survival, color: getCSS("--ink"), width: 2.5 },
            { x: d.persistence.t_hr, y: d.persistence.normal_frac.map((v) => Math.max(v, 1e-6)), color: cBlue, dash: "4,3" },
            { x: d.persistence.t_hr, y: d.persistence.persister_frac.map((v) => Math.max(v, 1e-6)), color: cWarm, dash: "2,2" },
          ]}) + lambdaBadges,
          leg(getCSS("--ink"), "Total") + leg(cBlue, "Normal") + leg(cWarm, "Persisters")),
        card("Regoes Pharmacodynamics & Mutant Selection Window", "microbiology::infection",
          svgPlot({ xLabel: "Antibiotic Conc (ug/mL, log)", yLabel: "Net Growth psi(a)", xLog: true,
            hlines: [{ v: 0, color: getCSS("--muted") }],
            vlines: [{ v: d.antibiotic_msw.msc_ug_mL, color: cOch }, { v: d.antibiotic_msw.mpc_ug_mL, color: cWarm }],
            series: [
              { x: d.antibiotic_msw.conc, y: d.antibiotic_msw.psi_wt, color: cBlue, width: 2.3 },
              { x: d.antibiotic_msw.conc, y: d.antibiotic_msw.psi_res, color: cWarm, width: 2.3 },
            ]}),
          leg(cBlue, `WT (MIC=${fmt(d.antibiotic_msw.mic_wt_ug_mL,1)})`) + leg(cWarm, `Mutant (MPC=${fmt(d.antibiotic_msw.mpc_ug_mL,1)})`) + leg(cOch, `MSC=${fmt(d.antibiotic_msw.msc_ug_mL,2)}`)),
      ].join("");
    } else if (activeRoom === "physiology") {
      renderKpis([
        { label: "Fitted Murray gamma", val: fmt(d.vascular_tree.fitted_murray_exponent, 3), sub: `Shear CV = ${d.vascular_tree.shear_stress_cv.toExponential(2)} (0 at 3.0)` },
        { label: "Vascular Flow", val: `${fmt(d.vascular_tree.total_flow_mL_min, 0)} mL/m`, sub: `Power = ${fmt(d.vascular_tree.hydraulic_power_mW, 1)} mW | Kirchhoff = ${d.vascular_tree.max_kirchhoff_residual.toExponential(1)}` },
        { label: "Aortic Pressure", val: `${fmt(d.windkessel.systolic_mmHg, 0)}/${fmt(d.windkessel.diastolic_mmHg, 0)}`, sub: `MAP = ${fmt(d.windkessel.mean_arterial_mmHg, 1)} mmHg | PWV = ${fmt(d.windkessel.pwv_aorta_m_s, 2)} m/s` },
        { label: "Fick O2 Extraction", val: `${fmt(d.respiration.extraction_ratio * 100, 1)}%`, sub: `DO2 = ${fmt(d.respiration.do2_mL_min, 0)} | VO2 = ${fmt(d.respiration.vo2_mL_min, 0)} mL/min` },
      ]);
      const tRel = d.windkessel.t_s.map((t) => t - d.windkessel.t_s[0]);
      grid.innerHTML = [
        card("Live Poiseuille-Kirchhoff Flow on anatomy::vessels::Tree", "physiology::circulation",
          svgVascularTree(d.vascular_tree),
          `<span>Segments: ${d.vascular_tree.segments.length}</span><span>Pressure gradient: 100 -> 20 mmHg</span>`),
        card("Murray's Law Constant-Shear Optimality Curve", "physiology::circulation",
          svgPlot({ xLabel: "Bifurcation Exponent gamma", yLabel: "Wall Shear Stress CV", yMinFixed: 0,
            vlines: [{ v: 3.0, color: cFor }, { v: d.vascular_tree.gamma, color: cWarm }],
            series: [{ x: d.vascular_tree.gamma_sweep, y: d.vascular_tree.cv_sweep, color: cBlue, width: 2.5 }] }),
          leg(cBlue, "Shear CV across tree") + leg(cFor, "Exact Murray gamma=3.0") + leg(cWarm, `Active gamma=${fmt(d.vascular_tree.gamma,2)}`)),
        card("3-Element Arterial Windkessel Pulse Waveform", "physiology::circulation",
          svgPlot({ xLabel: "Cardiac Cycle Time (s)", yLabel: "Aortic P(t) (mmHg)",
            hlines: [{ v: d.windkessel.theoretical_mean_mmHg, color: cBlue }],
            series: [{ x: tRel, y: d.windkessel.pressure_mmHg, color: cWarm, width: 2.5 }] }),
          leg(cWarm, `Pulse P = ${fmt(d.windkessel.pulse_pressure_mmHg, 1)} mmHg`) + leg(cBlue, `Exact MAP = ${fmt(d.windkessel.theoretical_mean_mmHg, 1)} mmHg`)),
        card("Bergman IVGTT Glucose-Insulin Homeostasis", "physiology::regulation",
          svgPlot({ xLabel: "Time (min)", yLabel: "Plasma Glucose (mg/dL)",
            hlines: [{ v: 92, color: getCSS("--muted") }],
            series: [
              { x: d.bergman_ivgtt.t_min, y: d.bergman_ivgtt.glucose_healthy, color: cFor, width: 2.4 },
              { x: d.bergman_ivgtt.t_min, y: d.bergman_ivgtt.glucose_resistant, color: cWarm, width: 2.4, dash: "5,3" },
            ]}),
          leg(cFor, `Healthy G(120)=${fmt(d.bergman_ivgtt.g120_healthy,0)}`) + leg(cWarm, `Insulin-Resistant G(120)=${fmt(d.bergman_ivgtt.g120_resistant,0)} mg/dL`)),
      ].join("");
    } else if (activeRoom === "airsea") {
      const p = d.coare35_point;
      renderKpis([
        { label: "COARE Wind Stress", val: `${fmt(p.wind_stress_N_m2, 3)} Pa`, sub: `CD10N = ${fmt(p.cd10n_x1e3, 2)}e-3 | zeta = ${fmt(p.zeta, 2)}` },
        { label: "Latent / Evaporation", val: `${fmt(p.latent_heat_W_m2, 0)} W/m^2`, sub: `Evap = ${fmt(p.evaporation_mm_day, 2)} mm/day | Q_H = ${fmt(p.sensible_heat_W_m2, 1)} W/m^2` },
        { label: "Ocean CO2 Flux", val: `${fmt(p.co2_flux_mol_m2_yr, 2)} mol/m^2/y`, sub: `${p.co2_flux_mol_m2_yr < 0 ? "Ocean Sink" : "Outgassing"} | K0 = ${fmt(p.co2_K0_mol_L_atm, 4)}` },
        { label: "JONSWAP Waves", val: `Hs = ${fmt(d.waves_spectrum.Hs_jonswap_m, 2)} m`, sub: `Tp = ${fmt(d.waves_spectrum.Tp_jonswap_s, 1)} s | La_t = ${fmt(d.waves_spectrum.langmuir_number, 2)}` },
      ]);
      grid.innerHTML = [
        card("COARE 3.5 Bulk Turbulent Heat Fluxes vs. Wind", "air_sea::fluxes",
          svgPlot({ xLabel: "Wind Speed U10 (m/s)", yLabel: "Heat Flux (W/m^2)",
            vlines: [{ v: p.u10_m_s, color: cPlum }],
            series: [
              { x: d.wind_sweep.u10, y: d.wind_sweep.latent_heat, color: cBlue, width: 2.5 },
              { x: d.wind_sweep.u10, y: d.wind_sweep.sensible_heat, color: cTeal, dash: "5,3", width: 2.1 },
            ]}),
          leg(cBlue, "Latent Heat Q_E") + leg(cTeal, "Sensible Heat Q_H") + leg(cPlum, `Active U10=${fmt(p.u10_m_s,1)} m/s`)),
        card("Charnock Wind Stress Growth vs. U10", "air_sea::fluxes",
          svgPlot({ xLabel: "Wind Speed U10 (m/s)", yLabel: "Wind Stress tau (N/m^2)",
            vlines: [{ v: p.u10_m_s, color: cPlum }],
            series: [{ x: d.wind_sweep.u10, y: d.wind_sweep.tau, color: cWarm, width: 2.6 }] }),
          leg(cWarm, "Super-quadratic stress tau = rho CD U^2")),
        card("JONSWAP Fetch-Limited vs. Pierson-Moskowitz", "air_sea::waves",
          svgPlot({ xLabel: "Wave Frequency f (Hz)", yLabel: "S(f) (m^2 / Hz)", yMinFixed: 0, series: [
            { x: d.waves_spectrum.freq_Hz, y: d.waves_spectrum.S_jonswap, color: cBlue, width: 2.5 },
            { x: d.waves_spectrum.pm_freq_Hz, y: d.waves_spectrum.S_pm, color: cWarm, dash: "5,3", width: 2.2 },
          ]}),
          leg(cBlue, `JONSWAP Hs=${fmt(d.waves_spectrum.Hs_jonswap_m,2)} m`) + leg(cWarm, `PM Hs=${fmt(d.waves_spectrum.Hs_pm_m,2)} m`)),
        card("Exact Finite-Depth Dispersion & Shoaling", "air_sea::waves",
          svgPlot({ xLabel: "Water Depth h (m, log)", yLabel: "Speed Ratio & Shoaling", xLog: true, yMinFixed: 0.45,
            hlines: [{ v: 0.5, color: getCSS("--muted") }, { v: 1.0, color: getCSS("--muted") }],
            series: [
              { x: d.dispersion_shoaling.depth_m, y: d.dispersion_shoaling.cg_over_cp, color: cBlue, width: 2.5 },
              { x: d.dispersion_shoaling.depth_m, y: d.dispersion_shoaling.shoaling_Ks, color: cWarm, dash: "5,3", width: 2.3 },
            ]}),
          leg(cBlue, "c_g / c_p (0.5 deep -> 1.0 shallow)") + leg(cWarm, "Shoaling K_s")),
      ].join("");
    } else if (activeRoom === "biosphere") {
      const mcf = d.rosetta_architectures_34.find((a) => a.arch_name === "Hybrid_MCF_IR");
      renderKpis([
        { label: "C3 Leaf A_net (420ppm)", val: `${fmt(d.at_420ppm.leaf_A_net_umol_m2_s, 2)}`, sub: `umol/m^2/s | ${d.at_420ppm.leaf_regime} | iWUE=${fmt(d.at_420ppm.leaf_iWUE, 1)}` },
        { label: "Ocean Uptake (420ppm)", val: `${fmt(d.at_420ppm.ocean_uptake_umol_m2_s, 3)}`, sub: `umol/m^2/s (${fmt(d.at_420ppm.ocean_uptake_mol_m2_yr, 2)} mol/m^2/yr)` },
        { label: "Thermal Sea pCO2", val: `${fmt(d.pco2_sea_thermal_uatm, 0)} uatm`, sub: `SST=${fmt(d.sst_C, 1)} C | Leaf=${fmt(d.leaf_temp_C, 1)} C` },
        { label: "34-Sys MCF-IR Fidelity", val: fmt(mcf.mean_pairwise_fidelity, 3), sub: `Round-trip = ${fmt(mcf.mean_round_trip_fidelity, 3)} | Cocycle = ${fmt(mcf.mean_triangle_cocycle, 3)}` },
      ]);
      grid.innerHTML = [
        card("Terrestrial C3 Leaf Photosynthesis vs. Atmospheric CO2", "physiology::plants",
          svgPlot({ xLabel: "Atmospheric pCO2 (ppm)", yLabel: "A_net (umol/m^2/s)",
            vlines: [{ v: 420, color: cPlum }],
            series: [{ x: d.co2_sweep.ca_ppm, y: d.co2_sweep.leaf_A_net, color: cFor, width: 2.6 }] }),
          leg(cFor, `Farquhar-Ball-Berry at T_leaf=${fmt(d.leaf_temp_C,1)} C`) + leg(cPlum, "Current 420 ppm")),
        card("Air-Sea Ocean CO2 Uptake vs. Atmospheric CO2", "air_sea::fluxes",
          svgPlot({ xLabel: "Atmospheric pCO2 (ppm)", yLabel: "Ocean Uptake (umol/m^2/s)",
            hlines: [{ v: 0, color: getCSS("--muted") }],
            vlines: [{ v: 420, color: cPlum }],
            series: [{ x: d.co2_sweep.ca_ppm, y: d.co2_sweep.ocean_uptake_umol_m2_s, color: cBlue, width: 2.6 }] }),
          leg(cBlue, `Weiss-Wanninkhof at SST=${fmt(d.sst_C,1)} C, pCO2_sea=${fmt(d.pco2_sea_thermal_uatm,0)} uatm`)),
        card("10-Fiber Rosetta Structural Atlas (10 Newly Founded Life-Earth Systems)", "kategoria::rosetta (ADR 0282)",
          svgRosettaHeatmap(d),
          `<span>Every system mapped into [f_grad, f_hol, f_ord, f_syn, f_pad, f_deg, f_fish, f_dev, f_mem, f_mod] — hover cells for exact fiber energy</span>`, true),
      ].join("");
    } else if (activeRoom === "planetary") {
      renderKpis([
        { label: "Coupled 200y pCO2", val: `${fmt(d.coupled_carbon.final_pco2_coupled, 0)} ppm`, sub: `dT = +${fmt(d.coupled_carbon.final_dT_K, 2)} K | Thermal feedback: +${fmt(d.coupled_carbon.final_pco2_coupled - d.coupled_carbon.final_pco2_fixedT, 0)} ppm` },
        { label: "ENSO Regime", val: d.enso.supercritical ? `T = ${fmt(d.enso.estimated_period_yr, 2)} yr` : "DAMPED", sub: `mu_c = ${fmt(d.enso.critical_mu_c, 3)} | h_W leads by ${fmt(d.enso.hw_lead_months, 0)} mo` },
        { label: "65N Eemian / Now", val: `${fmt(d.milankovitch.q65_eemian, 0)} W/m^2`, sub: `Now ${fmt(d.milankovitch.q65_now, 0)} | Holocene ${fmt(d.milankovitch.q65_holocene, 0)} | LGM ${fmt(d.milankovitch.q65_lgm, 0)}` },
        { label: "Sounding CAPE", val: `${fmt(d.moist_sounding.cape_J_kg, 0)} J/kg`, sub: `LCL ${fmt(d.moist_sounding.lcl_hPa, 0)} hPa | Ekman D_E=${fmt(d.ekman_spiral.ekman_depth_m, 0)} m (${fmt(d.ekman_spiral.surface_turning_deg, 0)} deg)` },
      ]);
      grid.innerHTML = [
        card("Coupled Ocean-Atmosphere CO2 (air_sea::fluxes)", "climate::coupled",
          svgPlot({ xLabel: "Simulation Year (100-yr Pulse + 100-yr ZEC)", yLabel: "Atmospheric pCO2 (ppm)",
            vlines: [{ v: 100, color: getCSS("--muted") }],
            series: [
              { x: d.coupled_carbon.year, y: d.coupled_carbon.pco2_coupled, color: cWarm, width: 2.5 },
              { x: d.coupled_carbon.year, y: d.coupled_carbon.pco2_fixedT, color: cBlue, dash: "5,3", width: 2.2 },
            ]}),
          leg(cWarm, "With Takahashi thermal feedback") + leg(cBlue, "Fixed-T ocean") + `<span>Mass err=${d.coupled_carbon.max_carbon_mass_error_PgC.toExponential(1)} PgC</span>`),
        card("Jin (1997) ENSO Recharge-Discharge Oscillator", "climate::variability",
          svgPlot({ xLabel: "Time (years)", yLabel: "SST T_E (K) & h_W / 10 (m)",
            hlines: [{ v: 0, color: getCSS("--muted") }],
            series: [
              { x: d.enso.t_yr, y: d.enso.T_E_K, color: cWarm, width: 2.4 },
              { x: d.enso.t_yr, y: d.enso.h_W_m.map((v) => v / 10.0), color: cBlue, dash: "4,3", width: 2.0 },
            ]}),
          leg(cWarm, `Eastern SST T_E (peak ${fmt(d.enso.peak_el_nino_K, 2)} K)`) + leg(cBlue, `Thermocline h_W/10 (leads ${fmt(d.enso.hw_lead_months,0)} mo)`)),
        card("400-kyr Milankovitch 65N Summer Solstice Insolation", "climate::orbital_forcing",
          svgPlot({ xLabel: "Time Before Present (kyr)", yLabel: "65N June Insolation (W/m^2)",
            vlines: [{ v: -127, color: cWarm }, { v: -21, color: cBlue }, { v: -10.5, color: cFor }],
            series: [{ x: d.milankovitch.t_kyr, y: d.milankovitch.insolation_65N, color: cOch, width: 2.3 }] }),
          leg(cWarm, "Eemian (-127 ka)") + leg(cBlue, "LGM (-21 ka)") + leg(cFor, "Holocene (-10.5 ka)")),
        card("Ekman Boundary-Layer Spiral Hodograph (u vs v)", "meteorology::boundary_layer + moist",
          svgPlot({ xLabel: "Geostrophic-Aligned Wind u (m/s)", yLabel: "Cross-Isobar Wind v (m/s)",
            hlines: [{ v: 0, color: getCSS("--muted") }],
            series: [{ x: d.ekman_spiral.u_m_s, y: d.ekman_spiral.v_m_s, color: cTeal, width: 2.6 }] }),
          leg(cTeal, `Lat ${fmt(d.ekman_spiral.latitude_deg,0)} deg | Surface angle ${fmt(d.ekman_spiral.surface_turning_deg,0)} deg | theta_e=${fmt(d.moist_sounding.theta_e_K,1)} K`)),
      ].join("");
    } else if (activeRoom === "emergence") {
      const tu = d.turing, oa = d.ocean_acidification, sf = d.sofar_and_isostasy, ec = d.ecology_emergence;
      renderKpis([
        { label: "Turing Patterning", val: tu.turing_unstable ? `${tu.peak_count} peaks` : "FLAT", sub: `D_v=${fmt(tu.turing_Dv, 2)} | amp=${fmt(tu.spatial_amplitude_u, 2)} | Hes7 T=${fmt(tu.seg_clock_period_min, 1)} m` },
        { label: "Seawater Carbonate", val: `pH ${fmt(oa.pH_at_2050, 2)}`, sub: `Omega_arag=${fmt(oa.omega_at_2050, 2)} | Revelle=${fmt(oa.revelle_at_2050, 1)} (DIC=2050)` },
        { label: "SOFAR & Airy Root", val: `${fmt(sf.himalaya_root_m / 1000, 1)} km`, sub: `h=${fmt(sf.mountain_elev_m / 1000, 1)} km | SOFAR min ${fmt(sf.sofar_min_c_m_s, 1)} m/s @ ${fmt(sf.sofar_axis_m, 0)} m` },
        { label: "Ecology & ESS", val: `p* = ${fmt(ec.hawk_dove_ess_p, 2)}`, sub: `MSY=${fmt(ec.schaefer_msy, 0)} | MVT t*=${fmt(ec.mvt_t_star, 2)} | res=${ec.mvt_tangent_residual.toExponential(1)}` },
      ]);
      grid.innerHTML = [
        card("Turing Gierer-Meinhardt 1D Morphogenesis", "developmental_biology::patterning",
          svgPlot({ xLabel: "Tissue Coordinate x", yLabel: "Activator Morphogen u(x)",
            series: [
              { x: tu.x, y: tu.u_turing, color: cBlue, width: 2.5 },
              { x: tu.x, y: tu.u_equal_diff, color: cWarm, dash: "5,3", width: 2.0 },
            ]}),
          leg(cBlue, `D_v=${fmt(tu.turing_Dv, 2)} (${tu.peak_count} peaks)`) + leg(cWarm, "Equal diffusivity control (flat)") + `<span>Waddington A=${fmt(tu.waddington_fate_A_frac*100,0)}%</span>`),
        card("Marine Ocean Acidification (pH_T & Aragonite Omega)", "oceanography::biogeochemistry",
          svgPlot({ xLabel: "Dissolved Inorganic Carbon DIC (umol/kg)", yLabel: "Omega_aragonite (solid) & pH-5 (dash)",
            hlines: [{ v: 1.0, color: cWarm }],
            series: [
              { x: oa.dic_umol_kg, y: oa.omega_aragonite, color: cTeal, width: 2.5 },
              { x: oa.dic_umol_kg, y: oa.pH_total.map((p) => p - 5.0), color: cPlum, dash: "4,3", width: 2.1 },
            ]}),
          leg(cTeal, "Omega_arag (coral < 1.0 undersat.)") + leg(cPlum, `pH_total - 5 (TA=${fmt(oa.ta_umol_kg,0)}, T=${fmt(oa.ocean_temp_C,0)} C)`)),
        card("Mackenzie SOFAR Sound Channel & Airy Isostasy", "oceanography::seawater + geophysics",
          svgPlot({ xLabel: "Ocean Depth z (m)", yLabel: "Sound Speed c(z) (m/s)",
            vlines: [{ v: sf.sofar_axis_m, color: cWarm }],
            series: [{ x: sf.depth_m, y: sf.sound_speed_m_s, color: cBlue, width: 2.6 }] }),
          leg(cBlue, `SOFAR axis ${fmt(sf.sofar_axis_m, 0)} m (${fmt(sf.sofar_min_c_m_s, 1)} m/s)`) + `<span>Airy abyss anti-root: ${fmt(sf.abyss_antiroot_m/1000, 1)} km</span>`),
        card("Ricker Period-Doubling Route to Chaos (r = 1.2..3.4)", "ecology::fisheries + behaviour",
          svgPlot({ xLabel: "Intrinsic Growth Rate r", yLabel: "Attractor Stock S_t / K",
            vlines: [{ v: 2.0, color: cFor }, { v: 2.6924, color: cWarm }],
            series: [{ x: ec.ricker_r, y: ec.ricker_s, color: cPlum, dots: true, radius: 1.55 }] }),
          leg(cFor, "Period-2 (r=2.0)") + leg(cWarm, "Chaos onset (r~2.69)") + `<span>Hawk-Dove ESS p*=${fmt(ec.hawk_dove_ess_p,2)}</span>`),
      ].join("");
    } else if (activeRoom === "demography") {
      const mo = d.mortality, km = d.kitagawa_migration, pi = d.planetary_interiors, pa = d.planetary_atmospheres;
      renderKpis([
        { label: "Gompertz Life Exp.", val: `${fmt(mo.e0_yr, 1)} yr`, sub: `Mode=${fmt(mo.pure_gompertz_modal_age, 1)} yr | H=${fmt(mo.keyfitz_H, 3)} | MRDT=${fmt(mo.doubling_time_yr, 1)} y` },
        { label: "Kitagawa Paradox", val: km.simpsons_paradox ? "DETECTED" : "NONE", sub: `Rate=${fmt(km.rate_effect*1000, 2)} vs Comp=+${fmt(km.composition_effect*1000, 2)} /1k | GMR=${fmt(km.gmr, 2)}` },
        { label: "Planetary MoIF", val: fmt(pi.moif, 4), sub: `P_c=${fmt(pi.central_pressure_GPa, 0)} GPa | Io flux=${fmt(pi.io_tidal_flux_W_m2, 2)} W/m^2` },
        { label: "Eddington T_sfc", val: `${fmt(pa.T_sfc_K, 1)} K`, sub: `dT=+${fmt(pa.greenhouse_dT_K, 1)} K | H=${fmt(pa.scale_height_km, 1)} km | Jeans H2=${fmt(pa.jeans_lambda_H2, 1)} N2=${fmt(pa.jeans_lambda_N2, 0)}` },
      ]);
      grid.innerHTML = [
        card("Gompertz-Makeham Survival S(x) & Death Density 15*f(x)", "demography::mortality",
          svgPlot({ xLabel: "Age x (years)", yLabel: "Survival S(x) & Scaled Density", yMinFixed: 0, yMaxFixed: 1.08,
            vlines: [{ v: mo.pure_gompertz_modal_age, color: cWarm }],
            series: [
              { x: mo.ages, y: mo.survival, color: cBlue, width: 2.5 },
              { x: mo.ages, y: mo.density.map((v) => v * 15.0), color: cWarm, dash: "4,3", width: 2.2 },
            ]}),
          leg(cBlue, `Survival S(x) (e0=${fmt(mo.e0_yr,1)} yr)`) + leg(cWarm, `15*f(x) (mode=${fmt(mo.pure_gompertz_modal_age,1)} yr)`)),
        card("Rogers-Castro Multi-Exponential Migration Schedule", "demography::migration",
          svgPlot({ xLabel: "Age x (years)", yLabel: "Annual Migration Rate m(x)", yMinFixed: 0,
            vlines: [{ v: km.labor_peak_exact, color: cFor }],
            series: [{ x: km.mig_ages, y: km.mig_rates, color: cTeal, width: 2.5 }] }),
          leg(cTeal, `GMR=${fmt(km.gmr,2)} (retire a3=${fmt(km.retire_peak_a3,3)})`) + leg(cFor, `Exact labor peak ${fmt(km.labor_peak_exact,1)} yr`)),
        card("Two-Layer Planetary MoIF I/(MR^2) vs Core Fraction f", "planetary_science::interiors",
          svgPlot({ xLabel: "Core Radius Fraction f = R_c / R", yLabel: "Dimensionless MoIF = I / (M R^2)",
            hlines: [{ v: 0.4, color: getCSS("--muted") }],
            vlines: [{ v: pi.core_fraction_f, color: cWarm }],
            series: [{ x: pi.f_grid, y: pi.moif_grid, color: cBlue, width: 2.6 }] }),
          leg(cBlue, "Differentiated MoIF < 0.400") + leg(cWarm, `Active f=${fmt(pi.core_fraction_f,2)}, MoIF=${fmt(pi.moif,3)} (inv=${fmt(pi.inverted_f,2)})`)),
        card("Eddington Two-Stream Gray Greenhouse Surface Temp", "planetary_science::atmospheres",
          svgPlot({ xLabel: "Infrared Optical Depth tau_IR", yLabel: "Surface Temperature T_sfc (K)",
            hlines: [{ v: pa.T_eq_K, color: getCSS("--muted") }],
            vlines: [{ v: pa.ir_optical_depth, color: cWarm }],
            series: [{ x: pa.tau_grid, y: pa.tsfc_grid, color: cPlum, width: 2.6 }] }),
          leg(cPlum, `T_sfc = T_eq (1 + 3*tau/4)^(1/4)`) + `<span>Jeans lambda: H2=${fmt(pa.jeans_lambda_H2,1)}, N2=${fmt(pa.jeans_lambda_N2,0)}</span>`),
      ].join("");
    } else if (activeRoom === "mechanics") {
      const bm = d.biomechanics, ex = d.exergy_circularity, wn = d.warning, sp = d.structures_and_precision;
      renderKpis([
        { label: "Kinesin Stall Force", val: `${fmt(bm.stall_force_pN, 2)} pN`, sub: `Peak power=${fmt(bm.peak_power_aW * 1000, 0)} zW @ ${fmt(bm.peak_power_force_pN, 2)} pN | MT buck=${fmt(bm.mt_buckling_pN, 0)} pN` },
        { label: "2nd-Law Exergy psi", val: `${fmt(ex.heat_pump_psi * 100, 1)}%`, sub: `HP COP=${fmt(ex.heat_pump_cop, 1)} vs 95% Furnace=${fmt(ex.furnace_psi * 100, 1)}% | Mult=${fmt(ex.cycle_multiplier, 1)}x` },
        { label: "Fukuzono Failure t_f", val: `${fmt(wn.predicted_tf, 1)} d`, sub: `Exact=${fmt(wn.exact_tf, 1)} | R^2=${fmt(wn.r_squared, 4)} | Lead=${fmt(wn.remaining_lead, 1)}` },
        { label: "Truss & Geodesics", val: `${fmt(sp.bottom_tension_N / 1000, 2)} kN`, sub: `Clapeyron=${sp.clapeyron_residual_J.toExponential(1)} | TYO-SF saves ${fmt(sp.gc_savings_km, 0)} km` },
      ]);
      grid.innerHTML = [
        card("Kinesin-1 Brownian-Ratchet Load-Velocity & Power", "cell_biology::mechanics",
          svgPlot({ xLabel: "Opposing Load Force F (pN)", yLabel: "Velocity (nm/s) & Power (zW)",
            hlines: [{ v: 0, color: getCSS("--muted") }],
            vlines: [{ v: bm.stall_force_pN, color: cWarm }],
            series: [
              { x: bm.force_pN, y: bm.velocity_nm_s, color: cBlue, width: 2.5 },
              { x: bm.force_pN, y: bm.power_aW.map((v) => v * 1000.0), color: cFor, dash: "4,3", width: 2.2 },
            ]}),
          leg(cBlue, "Velocity v(F) nm/s") + leg(cFor, "Power F*v (zW)") + leg(cWarm, `Stall=${fmt(bm.stall_force_pN,2)} pN`)),
        card("Closed-Loop Geometric Recycling Multiplier 1/(1-r)", "industrial_ecology::circularity + energy",
          svgPlot({ xLabel: "Recycling Retention Yield r", yLabel: "Service-Life Multiplier 1/(1-r)",
            vlines: [{ v: ex.recycling_yield_r, color: cWarm }],
            series: [{ x: ex.r_grid, y: ex.mult_grid, color: cTeal, width: 2.6 }] }),
          leg(cTeal, `Active r=${fmt(ex.recycling_yield_r,2)} -> ${fmt(ex.cycle_multiplier,2)}x lives`) + `<span>Carnot COP=${fmt(ex.carnot_cop,1)} | MCI: 0.10 -> 1.00</span>`),
        card("Fukuzono-Voight Inverse Velocity (alpha Creep Failure)", "disaster_risk::warning",
          svgPlot({ xLabel: "Elapsed Monitoring Time t", yLabel: "Generalized Inverse Velocity v^(1-alpha)", yMinFixed: 0,
            vlines: [{ v: wn.predicted_tf, color: cWarm }],
            series: [{ x: wn.t, y: wn.inv_v, color: cPlum, width: 2.6 }] }),
          leg(cPlum, `v^(1-alpha) linear collapse (alpha=${fmt(wn.alpha,1)})`) + leg(cWarm, `Zero-crossing t_f=${fmt(wn.predicted_tf,1)}`)),
        card("N-Layer Gray Atmospheric Greenhouse Stack", "meteorology::radiation_budget + metrology",
          svgPlot({ xLabel: "Opaque Infrared Atmospheric Layers N", yLabel: "Surface Temperature T_sfc (K)",
            series: [{ x: sp.rad_N, y: sp.rad_Tsfc_grid, color: cWarm, width: 2.6 }] }),
          leg(cWarm, `T_sfc = (N+1)^(1/4) * 255 K`) + `<span>2xCO2=${fmt(sp.myhre_2xco2_W_m2,2)} W/m^2 | WGS84 b=${fmt(sp.wgs84_b_m/1000,2)} km</span>`),
      ].join("");
    } else if (activeRoom === "wave7") {
      const rt = d.rotation, sf = d.seafloor, hi = d.histology, lg = d.logic;
      const inSet = new Set(lg.grounded_in.map((v) => Math.round(v)));
      const inNames = [...inSet].map((i) => `A${i}`).join(", ") || "none";
      renderKpis([
        { label: "Chandler Wobble", val: `${fmt(rt.chandler_period_days, 1)} d`, sub: `Euler=${fmt(rt.euler_period_days, 1)} d | dLOD=${fmt(rt.delta_lod_ms, 3)} ms | Prec=${fmt(rt.precession_total_arcsec_yr, 1)}"/y` },
        { label: "Seafloor Asymptote", val: `${fmt(sf.d_inf_m, 0)} m`, sub: `C_sub=${fmt(sf.c_sub_m_sqrtMyr, 1)} m/Myr^0.5 | tau0=${fmt(sf.tau0_Myr, 1)} Myr | q10=${fmt(sf.heat_flow_10Myr_mW_m2, 0)} mW/m^2` },
        { label: "Krogh Outer pO2", val: `${fmt(hi.po2_outer_mmHg, 1)} mmHg`, sub: `${hi.hypoxic ? "HYPOXIC" : "Normoxic"} | dP/dr(Rt)=${hi.grad_outer_mmHg_um.toExponential(0)} | Weibel Dt=${fmt(hi.weibel_Dt_mL_min_mmHg, 0)}` },
        { label: "ASPIC+ Grounded", val: `{${inNames}}`, sub: `Rebut=${lg.rebuttal_count} Undercut=${lg.undercut_count} Undermine=${lg.undermine_count} | MUS=${lg.mus_size}` },
      ]);

      // Custom crisp SVG for ASPIC+ directed argumentation graph (4 nodes A0..A3)
      const nodes = [
        { id: 0, x: 115, y: 74, title: "A0: p => q", sub: "rule r1, prem p" },
        { id: 1, x: 395, y: 74, title: "A1: => ~q", sub: "rule r2" },
        { id: 2, x: 395, y: 186, title: lg.undercut_active ? "A2: ~r2" : "A2: r", sub: lg.undercut_active ? "strict undercut" : "inactive" },
        { id: 3, x: 115, y: 186, title: lg.undermine_active ? "A3: ~p" : "A3: r", sub: lg.undermine_active ? "strict undermine" : "inactive" },
      ];
      const inkCol = getCSS("--ink"), mutCol = getCSS("--muted"), surfCol = getCSS("--surface-alt");
      const statusOf = (id) => {
        if (inSet.has(id)) return { tag: "IN", col: cFor };
        const attackedByIn = lg.attacks.some((a) => Math.round(a.to) === id && inSet.has(Math.round(a.from)));
        return attackedByIn ? { tag: "OUT", col: cWarm } : { tag: "UNDEC", col: cOch };
      };
      let aspicSvg = `<svg viewBox="0 0 520 250" xmlns="http://www.w3.org/2000/svg">`;
      aspicSvg += `<defs><marker id="arrW" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse"><path d="M0,1 L9,5 L0,9 z" fill="${cWarm}"/></marker>`;
      aspicSvg += `<marker id="arrP" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse"><path d="M0,1 L9,5 L0,9 z" fill="${cPlum}"/></marker>`;
      aspicSvg += `<marker id="arrO" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse"><path d="M0,1 L9,5 L0,9 z" fill="${cOch}"/></marker></defs>`;
      for (const atk of lg.attacks) {
        const u = nodes[Math.round(atk.from)], v = nodes[Math.round(atk.to)];
        const col = atk.kind === "rebuttal" ? cWarm : (atk.kind === "undercut" ? cPlum : cOch);
        const mk = atk.kind === "rebuttal" ? "arrW" : (atk.kind === "undercut" ? "arrP" : "arrO");
        const dx = v.x - u.x, dy = v.y - u.y, len = Math.hypot(dx, dy) || 1;
        const off = atk.kind === "rebuttal" ? -10 : 0;
        const nx = -dy / len * off, ny = dx / len * off;
        const x1 = u.x + dx / len * 62 + nx, y1 = u.y + dy / len * 26 + ny;
        const x2 = v.x - dx / len * 66 + nx, y2 = v.y - dy / len * 28 + ny;
        aspicSvg += `<line x1="${x1.toFixed(1)}" y1="${y1.toFixed(1)}" x2="${x2.toFixed(1)}" y2="${y2.toFixed(1)}" stroke="${col}" stroke-width="2" marker-end="url(#${mk})"/>`;
        const mx = (x1 + x2) / 2 + (atk.kind === "rebuttal" ? 0 : 34), my = (y1 + y2) / 2 + (atk.kind === "rebuttal" ? (u.id < v.id ? -7 : 13) : 4);
        aspicSvg += `<text x="${mx.toFixed(1)}" y="${my.toFixed(1)}" text-anchor="middle" font-size="9.5" font-weight="600" fill="${col}">${atk.kind}</text>`;
      }
      for (const nd of nodes) {
        const st = statusOf(nd.id);
        aspicSvg += `<rect x="${nd.x - 62}" y="${nd.y - 24}" width="124" height="48" rx="8" fill="${surfCol}" stroke="${st.col}" stroke-width="2.2"/>`;
        aspicSvg += `<text x="${nd.x}" y="${nd.y - 4}" text-anchor="middle" font-size="11.5" font-weight="700" fill="${inkCol}">${nd.title}</text>`;
        aspicSvg += `<text x="${nd.x}" y="${nd.y + 13}" text-anchor="middle" font-size="9.5" fill="${st.col}">${st.tag} · ${nd.sub}</text>`;
      }
      aspicSvg += `<text x="260" y="238" text-anchor="middle" font-size="10" fill="${mutCol}">Propositional MUS({p, p->q, ~q, r}) = size ${lg.mus_size} | De Morgan tautology: ${lg.demorgan_tautology ? "TRUE" : "FALSE"}</text></svg>`;

      grid.innerHTML = [
        card("Elastic Chandler Wobble Period vs Tidal Love Number k_2", "geodesy::rotation",
          svgPlot({ xLabel: "Tidal Love Number k_2 (k_s = 0.942)", yLabel: "Free Wobble Period (sidereal days)",
            hlines: [{ v: rt.euler_period_days, color: getCSS("--muted") }],
            vlines: [{ v: rt.love_k2, color: cWarm }],
            series: [{ x: rt.k2_grid, y: rt.chandler_grid, color: cBlue, width: 2.6 }] }),
          leg(cBlue, `T_C = T_Euler / (1 - k2/ks)`) + leg(cWarm, `Active k2=${fmt(rt.love_k2,2)} -> ${fmt(rt.chandler_period_days,1)} d`)),
        card("Oceanic Lithosphere Subsidence: Half-Space vs Cooling Plate", "oceanography::seafloor",
          svgPlot({ xLabel: "Oceanic Crust Age t (Myr)", yLabel: "Seafloor Depth d(t) (m)",
            hlines: [{ v: sf.d_inf_m, color: cTeal }],
            series: [
              { x: sf.age_Myr, y: sf.d_hs_m, color: cWarm, dash: "5,3", width: 2.1 },
              { x: sf.age_Myr, y: sf.d_plate_m, color: cBlue, width: 2.6 },
            ]}),
          leg(cBlue, `Cooling Plate (L=${fmt(sf.plate_thickness_km,0)} km, d_inf=${fmt(sf.d_inf_m,0)} m)`) + leg(cWarm, "Half-Space sqrt(t)")),
        card("Krogh (1919) Tissue Cylinder Exact Radial O2 Profile P(r)", "anatomy::histology",
          svgPlot({ xLabel: "Radial Distance r from Capillary Axis (um)", yLabel: "Tissue pO2 P(r) (mmHg)",
            hlines: [{ v: 0.0, color: cWarm }],
            series: [{ x: hi.r_um, y: hi.po2_mmHg, color: cFor, width: 2.6 }] }),
          leg(cFor, `P(Rt)=${fmt(hi.po2_outer_mmHg,1)} mmHg, dP/dr(Rt)=0`) + `<span>Stereology: Vv=${fmt(hi.stereology_VV,2)}, Lbar=${fmt(hi.stereology_Lbar_um,0)} um</span>`),
        card("ASPIC+ Structured Attack Graph & Grounded Semantics", "philosophy::logic + apodeixis",
          aspicSvg,
          leg(cFor, "Grounded IN") + leg(cWarm, "OUT / Rebuttal") + leg(cPlum, "Undercut") + leg(cOch, "Undermine")),
      ].join("");
    }
  }

  async function refresh() {
    const cfg = ROOMS[activeRoom];
    const status = document.getElementById("status-line");
    status.textContent = "Computing via native C++20 engine…";
    try {
      const res = await fetch(cfg.endpoint, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(state[activeRoom]),
      });
      const json = await res.json();
      if (!json.ok) throw new Error(json.error || "Engine error");
      lastData = { room: activeRoom, params: state[activeRoom], result: json.result };
      renderRoomData(json.result);
      status.textContent = `C++20 engine OK · ${cfg.title}`;
    } catch (err) {
      status.textContent = `Error: ${err.message}`;
    }
  }

  document.querySelectorAll(".tab").forEach((t) => {
    t.addEventListener("click", () => {
      document.querySelectorAll(".tab").forEach((x) => x.classList.remove("active"));
      t.classList.add("active");
      activeRoom = t.dataset.room;
      renderControls();
      refresh();
    });
  });

  document.getElementById("btn-theme").addEventListener("click", (e) => {
    const html = document.documentElement;
    const next = html.getAttribute("data-theme") === "day" ? "night" : "day";
    html.setAttribute("data-theme", next);
    e.target.textContent = next === "day" ? "Night Mode" : "Day Mode";
    if (lastData) renderRoomData(lastData.result);
  });

  document.getElementById("btn-seal").addEventListener("click", async () => {
    if (!lastData) return;
    const res = await fetch("/api/seal", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(lastData),
    });
    const json = await res.json();
    const banner = document.getElementById("seal-banner");
    banner.textContent = `SHA-256 SEALED [${lastData.room}] · ${json.sha256} (${json.bytes} canonical JSON bytes)`;
    banner.classList.remove("hidden");
  });

  renderControls();
  refresh();
})();
