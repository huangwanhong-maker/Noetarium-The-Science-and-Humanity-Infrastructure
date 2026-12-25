// Multiscale Life & Earth: unified C++20 JSON composition bridging cell-biology, microbiology, physiology
// (coupled directly to anatomy::vessels), air-sea, genomics::regulation::five_prime_expansion (ADR 0279),
// and kategoria::rosetta (ADR 0282 Four Universal Common Languages).
// Pure header-only, zero file/network I/O; nothing is kept between requests. (ADR 0284)

#pragma once

#include "json.hpp"

#include <anatomy/histology/histology.hpp>
#include <air_sea/fluxes/fluxes.hpp>
#include <air_sea/waves/waves.hpp>
#include <climate/coupled/coupled.hpp>
#include <climate/orbital_forcing/orbital_forcing.hpp>
#include <climate/variability/variability.hpp>
#include <demography/decomposition/decomposition.hpp>
#include <demography/migration/migration.hpp>
#include <demography/mortality/mortality.hpp>
#include <developmental_biology/clocks/clocks.hpp>
#include <developmental_biology/fate/fate.hpp>
#include <developmental_biology/patterning/patterning.hpp>
#include <ecology/behaviour/behaviour.hpp>
#include <ecology/fisheries/fisheries.hpp>
#include <geodesy/rotation/rotation.hpp>
#include <geophysics/gravity/gravity.hpp>
#include <meteorology/boundary_layer/boundary_layer.hpp>
#include <meteorology/moist/moist.hpp>
#include <oceanography/biogeochemistry/biogeochemistry.hpp>
#include <oceanography/seafloor/seafloor.hpp>
#include <oceanography/seawater/seawater.hpp>
#include <philosophy/logic/logic.hpp>
#include <planetary_science/atmospheres/atmospheres.hpp>
#include <planetary_science/interiors/interiors.hpp>
#include <cell_biology/cycle/cycle.hpp>
#include <cell_biology/mechanics/mechanics.hpp>
#include <cell_biology/membranes/membranes.hpp>
#include <cell_biology/metabolism/metabolism.hpp>
#include <cell_biology/regulation/regulation.hpp>
#include <cell_biology/signalling/signalling.hpp>
#include <civil_engineering/structures/structures.hpp>
#include <disaster_risk/warning/warning.hpp>
#include <industrial_ecology/circularity/circularity.hpp>
#include <industrial_ecology/energy/energy.hpp>
#include <kategoria/rosetta_compilers/four_language_compilers.hpp>
#include <meteorology/radiation_budget/radiation_budget.hpp>
#include <metrology/astronomical_constants/astronomical_constants.hpp>
#include <navigation/charts/charts.hpp>
#include <microbiology/communities/communities.hpp>
#include <microbiology/growth/growth.hpp>
#include <microbiology/infection/infection.hpp>
#include <microbiology/phages/phages.hpp>
#include <physiology/circulation/circulation.hpp>
#include <physiology/plants/plants.hpp>
#include <physiology/regulation/regulation.hpp>
#include <physiology/respiration/respiration.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::multiscale {

namespace cbr = cell_biology::regulation;
namespace cbs = cell_biology::signalling;
namespace cbm = cell_biology::metabolism;
namespace cbmb = cell_biology::membranes;
namespace cbc = cell_biology::cycle;
namespace mg = microbiology::growth;
namespace mc = microbiology::communities;
namespace mp = microbiology::phages;
namespace mi = microbiology::infection;
namespace pc = physiology::circulation;
namespace pr = physiology::respiration;
namespace preg = physiology::regulation;
namespace pp = physiology::plants;
namespace af = air_sea::fluxes;
namespace aw = air_sea::waves;
namespace mm = meteorology::moist;
namespace mb = meteorology::boundary_layer;
namespace dm = demography::mortality;
namespace dd = demography::decomposition;
namespace dmig = demography::migration;
namespace psi = planetary_science::interiors;
namespace psa = planetary_science::atmospheres;
namespace cbmech = cell_biology::mechanics;
namespace ieen = industrial_ecology::energy;
namespace ieci = industrial_ecology::circularity;
namespace drw = disaster_risk::warning;
namespace ces = civil_engineering::structures;
namespace mrb = meteorology::radiation_budget;
namespace navc = navigation::charts;
namespace metc = metrology::astronomical_constants;
namespace cc = climate::coupled;
namespace cv = climate::variability;
namespace co = climate::orbital_forcing;
namespace dp = developmental_biology::patterning;
namespace dc = developmental_biology::clocks;
namespace df = developmental_biology::fate;
namespace os = oceanography::seawater;
namespace ob = oceanography::biogeochemistry;
namespace gg = geophysics::gravity;
namespace ef = ecology::fisheries;
namespace eb = ecology::behaviour;
namespace kr = kategoria::rosetta;

inline Json vec_d(const std::vector<double>& xs) {
  Json a = Json::array();
  for (double x : xs) a.push(x);
  return a;
}

inline Json vec_d_sub(const std::vector<double>& xs, std::size_t max_pts = 180) {
  if (xs.size() <= max_pts) return vec_d(xs);
  Json a = Json::array();
  const double step = static_cast<double>(xs.size() - 1) / static_cast<double>(max_pts - 1);
  for (std::size_t i = 0; i < max_pts; ++i) {
    a.push(xs[static_cast<std::size_t>(std::round(static_cast<double>(i) * step))]);
  }
  return a;
}

inline Json vec_str(const std::vector<std::string>& xs) {
  Json a = Json::array();
  for (const auto& s : xs) a.push(s);
  return a;
}

inline double num_or(const Json& req, const std::string& key, double def) {
  return (req.is_object() && req.has(key) && req[key].is_number()) ? req[key].as_number() : def;
}

inline int int_or(const Json& req, const std::string& key, int def) {
  return static_cast<int>(std::round(num_or(req, key, static_cast<double>(def))));
}

// ---- 1. Cellular Systems Lab (cell-biology + ADR 0279 5'-expansion coupling) -----------------------------------------------

inline Json handle_cell_lab(const Json& req) {
  // MAPK cascade sweep
  cbs::MapkCascadeParams mp_p;
  mp_p.J_k1 = num_or(req, "mapk_J1", 0.30);
  mp_p.J_k2 = num_or(req, "mapk_J2", 0.12);
  mp_p.J_k3 = num_or(req, "mapk_J3", 0.08);
  const auto mapk = cbs::sweep_mapk_cascade(mp_p, 90, 0.02, 5.0);

  // Hodgkin-Huxley action potential
  const double i_ext = num_or(req, "hh_current_uA_cm2", 10.0);
  const double hh_temp = num_or(req, "hh_temp_C", 6.3);
  cbmb::HodgkinHuxleyParams hhp;
  hhp.temp_C = hh_temp;
  const auto hh = cbmb::simulate_hodgkin_huxley(i_ext, 2.0, 38.0, 40.0, hhp, 0.02);

  // Nernst & GHK potentials
  cbmb::GhkIons ions;
  ions.K_out = num_or(req, "K_out_mM", 4.0);
  ions.Na_out = num_or(req, "Na_out_mM", 145.0);
  const double e_k = cbmb::nernst_potential_mV(ions.K_out, ions.K_in, 1, ions.temp_K);
  const double e_na = cbmb::nernst_potential_mV(ions.Na_out, ions.Na_in, 1, ions.temp_K);
  const double v_ghk = cbmb::ghk_potential_mV(ions);

  // Tyson-Novak eukaryotic cell cycle (healthy vs DNA-damage checkpoint)
  cbc::CellCycleParams ccp;
  ccp.k_checkpoint = num_or(req, "checkpoint_inhibition", 0.0);
  ccp.mu = num_or(req, "growth_rate_mu", 0.005);
  const auto cyc = cbc::simulate_cell_cycle(650.0, ccp, 0.05);

  // Core bioenergetics FBA across O2 cap
  const double o2_cap = num_or(req, "o2_cap", 6.0);
  const auto net = cbm::core_bioenergetics_network(1.0, o2_cap);
  const auto fba = cbm::solve_fba(net);
  const auto cons_laws = cbm::conservation_laws(net);

  // Live metabolic -> ADR 0279 5'-expansion coupling (DHODH inhibition & uridine rescue!)
  const double dhodh = num_or(req, "dhodh_activity", 1.0);
  const double uridine = num_or(req, "uridine_salvage", 0.0);
  const auto coup = cbm::couple_pyrimidine_to_five_prime_expansion(dhodh, uridine);

  // Sweep DHODH activity curve 0.05 -> 1.0 (with and without uridine salvage)
  std::vector<double> dhodh_grid, utp_no_uri, pesc_no_uri, mean_m_no_uri, pesc_with_uri;
  for (int i = 0; i <= 24; ++i) {
    const double d = 0.04 + 0.96 * (static_cast<double>(i) / 24.0);
    const auto c0 = cbm::couple_pyrimidine_to_five_prime_expansion(d, 0.0);
    const auto c1 = cbm::couple_pyrimidine_to_five_prime_expansion(d, 0.35);
    dhodh_grid.push_back(d);
    utp_no_uri.push_back(c0.steady_utp_mM);
    pesc_no_uri.push_back(c0.expansion.p_escape);
    mean_m_no_uri.push_back(c0.expansion.mean_expansion);
    pesc_with_uri.push_back(c1.expansion.p_escape);
  }

  // Exact telegraph transcriptional bursting moments
  cbr::TelegraphParams tp{
      num_or(req, "telegraph_kon", 0.4),
      num_or(req, "telegraph_koff", 1.6),
      num_or(req, "telegraph_ktx", 20.0),
      1.0};
  const auto t_mom = cbr::telegraph_exact_moments(tp);

  // Barkai-Leibler exact adaptation trace
  const auto bl = cbs::simulate_perfect_adaptation(1.0, num_or(req, "ligand_step", 5.0));

  return Json::object({
      {"mapk", Json::object({
          {"stimulus", vec_d(mapk.stimulus)},
          {"tier1", vec_d(mapk.tier1)},
          {"tier2", vec_d(mapk.tier2)},
          {"tier3", vec_d(mapk.tier3)},
          {"hill_tier1", mapk.hill_tier1},
          {"hill_tier2", mapk.hill_tier2},
          {"hill_tier3", mapk.hill_tier3},
      })},
      {"hodgkin_huxley", Json::object({
          {"t_ms", vec_d_sub(hh.t_ms, 220)},
          {"V_mV", vec_d_sub(hh.V_mV, 220)},
          {"peak_V_mV", hh.peak_V_mV},
          {"min_V_mV", hh.min_V_mV},
          {"spike_count", static_cast<double>(hh.spike_count)},
          {"E_K_mV", e_k},
          {"E_Na_mV", e_na},
          {"V_GHK_mV", v_ghk},
      })},
      {"cell_cycle", Json::object({
          {"t_min", vec_d_sub(cyc.t_min, 220)},
          {"cdk1", vec_d_sub(cyc.cdk1, 220)},
          {"apc", vec_d_sub(cyc.apc, 220)},
          {"mass", vec_d_sub(cyc.mass, 220)},
          {"division_count", static_cast<double>(cyc.division_times.size())},
          {"division_masses", vec_d(cyc.division_masses)},
          {"mean_cycle_period_min", cyc.mean_cycle_period_min},
          {"theoretical_period_min", std::log(2.0) / ccp.mu},
          {"arrested", cyc.arrested},
      })},
      {"metabolism_fba", Json::object({
          {"o2_cap", o2_cap},
          {"atp_yield", fba.objective_value},
          {"feasible", fba.feasible},
          {"max_balance_residual", fba.max_balance_residual},
          {"conservation_law_count", static_cast<double>(cons_laws.size())},
          {"reactions", vec_str(net.reactions)},
          {"fluxes", vec_d(fba.fluxes)},
      })},
      {"pyrimidine_5prime_bridge", Json::object({
          {"dhodh_activity", dhodh},
          {"uridine_salvage", uridine},
          {"steady_utp_mM", coup.steady_utp_mM},
          {"p_escape", coup.expansion.p_escape},
          {"mean_expansion", coup.expansion.mean_expansion},
          {"fano_factor", coup.expansion.fano_factor},
          {"tur_product", coup.expansion.tur_product},
          {"dhodh_grid", vec_d(dhodh_grid)},
          {"utp_no_uri", vec_d(utp_no_uri)},
          {"pesc_no_uri", vec_d(pesc_no_uri)},
          {"mean_m_no_uri", vec_d(mean_m_no_uri)},
          {"pesc_with_uri", vec_d(pesc_with_uri)},
      })},
      {"telegraph", Json::object({
          {"p_on", t_mom.p_on},
          {"mean_mrna", t_mom.mean_mrna},
          {"var_mrna", t_mom.var_mrna},
          {"fano_factor", t_mom.fano_factor},
          {"burst_size", t_mom.burst_size},
      })},
      {"adaptation", Json::object({
          {"t", vec_d_sub(bl.t, 160)},
          {"activity", vec_d_sub(bl.activity, 160)},
          {"setpoint", bl.setpoint},
          {"peak_response", bl.peak_response},
          {"adaptation_error", bl.adaptation_error},
      })},
  });
}

// ---- 2. Microbiology Lab (growth laws, Aitchison microbiome, phages, within-host infection) --------------------------------

inline Json handle_microbe_lab(const Json& req) {
  // Chemostat sweep vs D
  mg::ChemostatParams cp;
  cp.mu_max_per_hr = num_or(req, "mu_max", 1.0);
  cp.Ks_g_L = num_or(req, "Ks", 0.05);
  cp.s_in_g_L = num_or(req, "s_in", 2.0);
  cp.dilution_D_per_hr = num_or(req, "dilution_D", 0.4);
  const auto ceq = mg::chemostat_steady_state(cp);

  std::vector<double> d_grid, x_curve, prod_curve;
  for (int i = 1; i <= 50; ++i) {
    const double d = 1.15 * ceq.D_critical * (static_cast<double>(i) / 50.0);
    auto p2 = cp; p2.dilution_D_per_hr = d;
    const auto e2 = mg::chemostat_steady_state(p2);
    d_grid.push_back(d);
    x_curve.push_back(e2.x_star);
    prod_curve.push_back(e2.productivity);
  }

  // Scott-Hwa dual linear proteome allocation laws
  const double kt = num_or(req, "kappa_t", 4.5);
  const double kn = num_or(req, "kappa_n", 3.0);
  const auto sh_pt = mg::scott_hwa_growth_law({0.066, 0.484, kt, kn});
  std::vector<double> nutr_lam, nutr_phiR, cm_lam, cm_phiR;
  for (int i = 1; i <= 25; ++i) {
    const double k_n = 0.4 + 0.35 * static_cast<double>(i);
    const auto s1 = mg::scott_hwa_growth_law({0.066, 0.484, kt, k_n});
    nutr_lam.push_back(s1.growth_rate_per_hr);
    nutr_phiR.push_back(s1.phi_R);

    const double k_t = 0.5 + 0.20 * static_cast<double>(i);
    const auto s2 = mg::scott_hwa_growth_law({0.066, 0.484, k_t, kn});
    cm_lam.push_back(s2.growth_rate_per_hr);
    cm_phiR.push_back(s2.phi_R);
  }

  // Exact Ma-Sandri-Sarkar Luria-Delbruck vs Poisson comparison
  const double m_mut = num_or(req, "luria_m", 1.5);
  const auto ld = mg::luria_delbruck_distribution(m_mut, 30);
  std::vector<double> pois_p(ld.prob.size(), 0.0);
  pois_p[0] = std::exp(-m_mut);
  for (std::size_t k = 1; k < pois_p.size(); ++k) pois_p[k] = pois_p[k - 1] * m_mut / static_cast<double>(k);

  // Biphasic persistence survival curve
  mg::PersistenceParams pp_pers;
  pp_pers.persister_frac0 = num_or(req, "persister_frac0", 1e-3);
  std::vector<double> pers_t, pers_surv, pers_norm, pers_p;
  for (int i = 0; i <= 48; ++i) {
    const double t = 0.25 * static_cast<double>(i);
    const auto pt = mg::persistence_survival(pp_pers, t);
    pers_t.push_back(t);
    pers_surv.push_back(pt.total_survival);
    pers_norm.push_back(pt.normal_frac);
    pers_p.push_back(pt.persister_frac);
  }

  // Phage lambda MOI switch (1..5) + CRISPR critical fraction
  Json lambda_arr = Json::array();
  for (int moi = 1; moi <= 5; ++moi) {
    const auto out = mp::evaluate_lambda_decision(moi, 1.0);
    lambda_arr.push(Json::object({
        {"moi", static_cast<double>(moi)},
        {"final_cI", out.final_cI},
        {"final_Cro", out.final_Cro},
        {"lysogenic", out.lysogenic},
    }));
  }

  // Within-host viral dynamics (Nowak-May) & Regoes Mutant Selection Window
  mi::ViralParams vp;
  vp.drug_efficacy = std::clamp(num_or(req, "drug_efficacy", 0.0), 0.0, 0.98);
  const auto veq = mi::viral_steady_state(vp);
  const auto vtraj = mi::simulate_within_host(vp, veq.T0, 0.0, 100.0, 100.0, 0.05);

  mi::AntibioticPDParams wt{0.70, -3.0, 1.0, 1.5};
  mi::AntibioticPDParams res{0.62, -3.0, num_or(req, "mpc_mic_res", 8.0), 1.5};
  const auto msw = mi::mutant_selection_window(wt, res);
  std::vector<double> abx_c, psi_wt, psi_res;
  for (int i = 0; i <= 60; ++i) {
    const double c = 0.05 * std::pow(400.0, static_cast<double>(i) / 60.0);
    abx_c.push_back(c);
    psi_wt.push_back(mi::pharmacodynamic_growth_rate(wt, c));
    psi_res.push_back(mi::pharmacodynamic_growth_rate(res, c));
  }

  // Aitchison compositional cross-feeding demo
  const double leak = std::clamp(num_or(req, "cross_feed_leakage", 0.35), 0.0, 0.8);
  mc::CrossFeedingModel cfm;
  cfm.n_species = 2; cfm.n_resources = 2;
  cfm.uptake_c = {{1.2, 0.0}, {0.0, 1.0}};
  cfm.cross_feed_D = {{0.0, 0.0}, {1.0, 1.0}};
  cfm.leakage_l = {leak, 0.0};
  cfm.energy_w = {1.0, 1.0};
  cfm.maintenance_m = {0.25, 0.20};
  cfm.supply_R0 = {5.0, 0.0};
  cfm.dilution_tau = {1.0, 1.0};
  const auto cf_res = mc::simulate_cross_feeding(cfm, {0.5, 0.5}, {5.0, 0.1}, 120.0, 0.05);

  return Json::object({
      {"chemostat", Json::object({
          {"D_critical", ceq.D_critical},
          {"D_optimal", ceq.D_optimal},
          {"s_star", ceq.s_star},
          {"x_star", ceq.x_star},
          {"productivity", ceq.productivity},
          {"washed_out", ceq.washed_out},
          {"D_grid", vec_d(d_grid)},
          {"biomass_curve", vec_d(x_curve)},
          {"productivity_curve", vec_d(prod_curve)},
      })},
      {"scott_hwa", Json::object({
          {"growth_rate_per_hr", sh_pt.growth_rate_per_hr},
          {"doubling_time_min", sh_pt.doubling_time_min},
          {"phi_R", sh_pt.phi_R},
          {"phi_P", sh_pt.phi_P},
          {"phi_Q", sh_pt.phi_Q},
          {"nutr_lambda", vec_d(nutr_lam)},
          {"nutr_phiR", vec_d(nutr_phiR)},
          {"cm_lambda", vec_d(cm_lam)},
          {"cm_phiR", vec_d(cm_phiR)},
      })},
      {"luria_delbruck", Json::object({
          {"m", m_mut},
          {"prob", vec_d(ld.prob)},
          {"poisson_prob", vec_d(pois_p)},
          {"fano_factor", ld.fano_factor},
      })},
      {"persistence", Json::object({
          {"t_hr", vec_d(pers_t)},
          {"total_survival", vec_d(pers_surv)},
          {"normal_frac", vec_d(pers_norm)},
          {"persister_frac", vec_d(pers_p)},
      })},
      {"lambda_switch", std::move(lambda_arr)},
      {"viral_infection", Json::object({
          {"R0_untreated", veq.R0_untreated},
          {"R0_effective", veq.R0_effective},
          {"critical_efficacy", veq.critical_efficacy},
          {"endemic", veq.endemic},
          {"V_star", veq.V_star},
          {"t_day", vec_d_sub(vtraj.t_day, 160)},
          {"V", vec_d_sub(vtraj.V, 160)},
      })},
      {"antibiotic_msw", Json::object({
          {"msc_ug_mL", msw.msc_ug_mL},
          {"mic_wt_ug_mL", msw.mic_wt_ug_mL},
          {"mpc_ug_mL", msw.mpc_ug_mL},
          {"conc", vec_d(abx_c)},
          {"psi_wt", vec_d(psi_wt)},
          {"psi_res", vec_d(psi_res)},
      })},
      {"cross_feeding", Json::object({
          {"leakage", leak},
          {"final_species", vec_d(cf_res.final_species)},
          {"surviving_species", static_cast<double>(cf_res.surviving_species)},
      })},
  });
}

// ---- 3. Physiology & Vascular Hemodynamics Lab (anatomy::vessels + physiology) ---------------------------------------------

inline Json handle_physiology_lab(const Json& req) {
  // Vascular tree hemodynamics directly on anatomy::vessels::Tree with live Murray exponent slider!
  const double gamma = std::clamp(num_or(req, "murray_gamma", 3.0), 1.8, 3.8);
  const std::size_t gens = static_cast<std::size_t>(std::clamp(int_or(req, "generations", 4), 2, 5));
  const double p_in = num_or(req, "p_in_mmHg", 100.0);
  const double p_out = num_or(req, "p_out_mmHg", 20.0);
  const bool fahraeus = (num_or(req, "use_fahraeus", 0.0) > 0.5);

  auto tree = pc::make_binary_vascular_tree(gens, 4.0, 20.0, gamma);
  const auto rooted = anatomy::vessels::root_at(tree, 0);
  const auto flow = pc::solve_vascular_tree_flow(tree, rooted, p_in, p_out, 0.45, fahraeus, 0.0035);

  Json segs = Json::array();
  for (std::size_t i = 0; i < flow.segments.size(); ++i) {
    const auto& sh = flow.segments[i];
    const auto& vs = tree.segments[i];
    const auto& p0 = vs.points.front();
    const auto& p1 = vs.points.back();
    segs.push(Json::object({
        {"index", static_cast<double>(sh.segment_index)},
        {"name", sh.name},
        {"x0", p0[0]}, {"y0", p0[1]},
        {"x1", p1[0]}, {"y1", p1[1]},
        {"radius_mm", sh.radius_mm},
        {"flow_mL_min", sh.flow_mL_min},
        {"p_start_mmHg", sh.p_start_mmHg},
        {"p_end_mmHg", sh.p_end_mmHg},
        {"wall_shear_stress_Pa", sh.wall_shear_stress_Pa},
        {"viscosity_Pa_s", sh.viscosity_Pa_s},
    }));
  }

  // Sweep Murray gamma 2.0 -> 3.6 to plot Wall-Shear CV minimum right at gamma = 3.0!
  std::vector<double> g_sweep, cv_sweep, pow_sweep;
  for (int i = 0; i <= 16; ++i) {
    const double g = 2.0 + 0.1 * static_cast<double>(i);
    auto tr = pc::make_binary_vascular_tree(4, 4.0, 20.0, g);
    const auto rt = anatomy::vessels::root_at(tr, 0);
    const auto fl = pc::solve_vascular_tree_flow(tr, rt, 100.0, 20.0, 0.45, false, 0.0035);
    g_sweep.push_back(g);
    cv_sweep.push_back(fl.shear_stress_cv);
    pow_sweep.push_back(fl.hydraulic_power_W * 1e3);  // mW
  }

  // 3-element Windkessel arterial waveform
  pc::WindkesselParams wkp;
  wkp.heart_rate_bpm = num_or(req, "heart_rate_bpm", 72.0);
  wkp.Rp_mmHg_s_mL = num_or(req, "Rp_resistance", 1.00);
  wkp.C_mL_mmHg = num_or(req, "arterial_compliance", 1.50);
  const auto wk = pc::simulate_windkessel(wkp, 10, 0.003);

  // Hb-O2 Bohr dissociation curve (pH 7.2, 7.4, 7.6)
  std::vector<double> po2_grid, sat_74, sat_72, sat_76;
  for (int i = 0; i <= 50; ++i) {
    const double p = 2.0 * static_cast<double>(i);
    po2_grid.push_back(p);
    sat_74.push_back(pr::hemoglobin_saturation_hill(p, 7.40, 37.0));
    sat_72.push_back(pr::hemoglobin_saturation_hill(p, 7.20, 37.0));
    sat_76.push_back(pr::hemoglobin_saturation_hill(p, 7.60, 37.0));
  }
  const auto fick = pr::fick_oxygen_budget(5.0, 95.0, 40.0, 15.0, 7.40);

  // Bergman IVGTT: healthy vs insulin-resistant
  preg::BergmanParams bp_ok;
  preg::BergmanParams bp_ir;
  bp_ir.p3 = bp_ok.p3 * num_or(req, "insulin_sensitivity_scale", 0.25);
  const auto ivgtt_ok = preg::simulate_bergman_ivgtt(bp_ok, 180.0, 0.2);
  const auto ivgtt_ir = preg::simulate_bergman_ivgtt(bp_ir, 180.0, 0.2);

  // Kleiber/WBE scaling across 6 orders of magnitude (mouse -> blue whale)
  const std::vector<double> masses = {0.02, 0.3, 4.0, 70.0, 500.0, 4000.0, 100000.0};
  Json kleiber = Json::array();
  for (double m : masses) {
    const auto kp = preg::kleiber_wbe_scaling(m);
    kleiber.push(Json::object({
        {"mass_kg", m},
        {"bmr_watts", kp.bmr_watts},
        {"heart_rate_bpm", kp.heart_rate_bpm},
        {"lifespan_years", kp.lifespan_years},
        {"lifetime_heartbeats", kp.lifetime_heartbeats},
    }));
  }

  return Json::object({
      {"vascular_tree", Json::object({
          {"gamma", gamma},
          {"fitted_murray_exponent", flow.fitted_murray_exponent},
          {"total_flow_mL_min", flow.total_flow_mL_min},
          {"hydraulic_power_mW", flow.hydraulic_power_W * 1e3},
          {"shear_stress_cv", flow.shear_stress_cv},
          {"max_kirchhoff_residual", flow.max_kirchhoff_residual},
          {"segments", std::move(segs)},
          {"gamma_sweep", vec_d(g_sweep)},
          {"cv_sweep", vec_d(cv_sweep)},
          {"power_mW_sweep", vec_d(pow_sweep)},
      })},
      {"windkessel", Json::object({
          {"t_s", vec_d_sub(wk.t_s, 180)},
          {"pressure_mmHg", vec_d_sub(wk.pressure_mmHg, 180)},
          {"flow_mL_s", vec_d_sub(wk.flow_mL_s, 180)},
          {"systolic_mmHg", wk.systolic_mmHg},
          {"diastolic_mmHg", wk.diastolic_mmHg},
          {"mean_arterial_mmHg", wk.mean_arterial_mmHg},
          {"theoretical_mean_mmHg", wk.theoretical_mean_mmHg},
          {"pulse_pressure_mmHg", wk.pulse_pressure_mmHg},
          {"pwv_aorta_m_s", pc::moens_korteweg_pwv_m_s(4.0e5, 0.0015, 0.012)},
      })},
      {"respiration", Json::object({
          {"po2_mmHg", vec_d(po2_grid)},
          {"sat_pH74", vec_d(sat_74)},
          {"sat_pH72", vec_d(sat_72)},
          {"sat_pH76", vec_d(sat_76)},
          {"p50_pH74", pr::bohr_p50_mmHg(7.40)},
          {"p50_pH72", pr::bohr_p50_mmHg(7.20)},
          {"do2_mL_min", fick.do2_mL_min},
          {"vo2_mL_min", fick.vo2_mL_min},
          {"extraction_ratio", fick.extraction_ratio},
      })},
      {"bergman_ivgtt", Json::object({
          {"t_min", vec_d_sub(ivgtt_ok.t_min, 150)},
          {"glucose_healthy", vec_d_sub(ivgtt_ok.glucose_mg_dL, 150)},
          {"glucose_resistant", vec_d_sub(ivgtt_ir.glucose_mg_dL, 150)},
          {"g120_healthy", ivgtt_ok.glucose_at_120min},
          {"g120_resistant", ivgtt_ir.glucose_at_120min},
      })},
      {"kleiber_allometry", std::move(kleiber)},
  });
}

// ---- 4. Air-Sea Interface & Surface Waves Lab (air-sea::fluxes + air-sea::waves) -------------------------------------------

inline Json handle_air_sea_lab(const Json& req) {
  const double u10 = num_or(req, "u10_m_s", 10.0);
  const double sst = num_or(req, "sst_C", 22.0);
  const double tair = num_or(req, "air_temp_C", 20.0);
  const double rh = std::clamp(num_or(req, "rel_humidity", 0.78), 0.1, 1.0);
  const double fetch_km = num_or(req, "fetch_km", 150.0);
  const double wave_T = num_or(req, "wave_period_s", 10.0);

  const auto cur = af::coare35_bulk_fluxes({u10, sst, tair, rh});
  const auto co2_cur = af::air_sea_co2_flux(u10, sst, num_or(req, "pco2_sea", 360.0), num_or(req, "pco2_air", 420.0));

  // Wind-speed sweep 2 -> 24 m/s
  std::vector<double> u_grid, tau_grid, qe_grid, qh_grid, cd_grid;
  for (int i = 0; i <= 22; ++i) {
    const double u = 2.0 + static_cast<double>(i);
    const auto f = af::coare35_bulk_fluxes({u, sst, tair, rh});
    u_grid.push_back(u);
    tau_grid.push_back(f.wind_stress_N_m2);
    qe_grid.push_back(f.latent_heat_W_m2);
    qh_grid.push_back(f.sensible_heat_W_m2);
    cd_grid.push_back(f.cd10n * 1e3);  // x 10^3
  }

  // JONSWAP spectrum vs Pierson-Moskowitz
  const auto jonswap = aw::jonswap_spectrum(std::max(1.0, u10), fetch_km * 1000.0, 3.3, 140);
  const auto pm = aw::jonswap_spectrum(std::max(1.0, u10), 2000000.0, 1.0, 140);

  // Shoaling & dispersion from h = 200 m -> 1 m
  std::vector<double> depths, cp_v, cg_v, ks_v, ratio_v;
  for (int i = 0; i <= 40; ++i) {
    const double h = std::pow(10.0, 2.3 - 2.3 * (static_cast<double>(i) / 40.0));
    const auto d = aw::solve_dispersion(wave_T, h);
    depths.push_back(h);
    cp_v.push_back(d.phase_speed_m_s);
    cg_v.push_back(d.group_speed_m_s);
    ks_v.push_back(d.shoaling_coeff);
    ratio_v.push_back(d.group_speed_m_s / d.phase_speed_m_s);
  }

  return Json::object({
      {"coare35_point", Json::object({
          {"u10_m_s", u10},
          {"sst_C", sst},
          {"air_temp_C", tair},
          {"wind_stress_N_m2", cur.wind_stress_N_m2},
          {"sensible_heat_W_m2", cur.sensible_heat_W_m2},
          {"latent_heat_W_m2", cur.latent_heat_W_m2},
          {"evaporation_mm_day", cur.evaporation_mm_day},
          {"cd10n_x1e3", cur.cd10n * 1e3},
          {"zeta", cur.zeta},
          {"co2_K0_mol_L_atm", co2_cur.K0_mol_L_atm},
          {"co2_schmidt", co2_cur.schmidt},
          {"co2_kw_cm_hr", co2_cur.kw_cm_hr},
          {"co2_flux_mol_m2_yr", co2_cur.flux_mol_m2_yr},
          {"co2_uptake_umol_m2_s", co2_cur.uptake_umol_m2_s},
      })},
      {"wind_sweep", Json::object({
          {"u10", vec_d(u_grid)},
          {"tau", vec_d(tau_grid)},
          {"latent_heat", vec_d(qe_grid)},
          {"sensible_heat", vec_d(qh_grid)},
          {"cd10n_x1e3", vec_d(cd_grid)},
      })},
      {"waves_spectrum", Json::object({
          {"freq_Hz", vec_d(jonswap.freq_Hz)},
          {"S_jonswap", vec_d(jonswap.S_m2_Hz)},
          {"Hs_jonswap_m", jonswap.Hs_m},
          {"Tp_jonswap_s", jonswap.tp_s},
          {"stokes_drift_m_s", jonswap.stokes_drift_m_s},
          {"langmuir_number", jonswap.langmuir_number},
          {"pm_freq_Hz", vec_d(pm.freq_Hz)},
          {"S_pm", vec_d(pm.S_m2_Hz)},
          {"Hs_pm_m", pm.Hs_m},
      })},
      {"dispersion_shoaling", Json::object({
          {"depth_m", vec_d(depths)},
          {"c_phase", vec_d(cp_v)},
          {"c_group", vec_d(cg_v)},
          {"shoaling_Ks", vec_d(ks_v)},
          {"cg_over_cp", vec_d(ratio_v)},
      })},
  });
}

// ---- 5. Coupled Earth-Biosphere Carbon & Cross-Domain Rosetta Structural Atlas ---------------------------------------------

inline std::vector<kr::BenchmarkSystem> life_earth_rosetta_systems() {
  // Fiber ordering: [f_grad, f_hol, f_ord, f_syn, f_pad, f_deg, f_fish, f_dev, f_mem, f_mod]
  return {
      {"BIO-TOGGLE", "Gardner Toggle / Phage Lambda CI-Cro Switch", "Cell/Microbiology", "IR-1/IR-2",
       {0.82, 0.15, 0.72, 0.85, 0.05, 0.70, 0.45, 0.40, 0.85, 0.10}, 201},
      {"BIO-MAPK", "Huang-Ferrell 3-Tier MAPK Ultrasensitive Cascade", "Cell Biology", "IR-1/IR-3",
       {0.92, 0.10, 0.88, 0.35, 0.05, 0.40, 0.86, 0.25, 0.20, 0.15}, 202},
      {"BIO-FBA", "Core Bioenergetics FBA & ker(S^T) Moiety Laws", "Cell Biology", "IR-2/IR-1",
       {0.75, 0.40, 0.90, 0.88, 0.15, 0.35, 0.30, 0.55, 0.20, 0.92}, 203},
      {"BIO-CYCLE", "Tyson-Novak CDK1-APC/C Mitotic Oscillator", "Cell Biology", "IR-1/IR-4",
       {0.68, 0.85, 0.55, 0.40, 0.05, 0.65, 0.48, 0.60, 0.90, 0.25}, 204},
      {"MIC-SCOTTHWA", "Scott-Hwa Proteome Allocation & Luria-Delbruck", "Microbiology", "IR-3/IR-1",
       {0.88, 0.12, 0.82, 0.45, 0.20, 0.50, 0.90, 0.88, 0.55, 0.35}, 205},
      {"MIC-AITCHISON", "Aitchison Simplex Microbiome & Cross-Feeding", "Microbiology", "IR-3/IR-4",
       {0.70, 0.30, 0.65, 0.30, 0.10, 0.75, 0.94, 0.72, 0.35, 0.60}, 206},
      {"PHY-MURRAY", "Murray Cube-Law Vascular Tree on anatomy::vessels", "Physiology", "IR-1/IR-4",
       {0.96, 0.20, 0.86, 0.65, 0.15, 0.85, 0.50, 0.30, 0.25, 0.78}, 207},
      {"PHY-C3LEAF", "Farquhar-Ball-Berry Coupled C3 Photosynthesis", "Physiology", "IR-1/IR-3",
       {0.85, 0.22, 0.78, 0.50, 0.08, 0.58, 0.74, 0.45, 0.40, 0.30}, 208},
      {"SEA-COARE", "COARE 3.5 Monin-Obukhov Turbulent Fluxes & CO2", "Air-Sea", "IR-1/IR-3",
       {0.91, 0.35, 0.62, 0.25, 0.05, 0.68, 0.72, 0.80, 0.30, 0.22}, 209},
      {"SEA-WAVES", "Airy Finite-Depth Dispersion & JONSWAP Spectrum", "Air-Sea", "IR-4/IR-1",
       {0.78, 0.72, 0.50, 0.35, 0.10, 0.88, 0.62, 0.76, 0.42, 0.45}, 210},
  };
}

inline Json handle_biosphere_earth(const Json& req) {
  const double warming_dT = num_or(req, "warming_dT_C", 0.0);
  const double u10 = num_or(req, "u10_m_s", 8.5);
  const double ppfd = num_or(req, "ppfd_umol_m2_s", 1200.0);
  const double rh = std::clamp(num_or(req, "rh", 0.65), 0.2, 0.95);
  const double pco2_sea_base = num_or(req, "pco2_sea_base", 360.0);
  // Takahashi ocean thermal pCO2 sensitivity: ~4.23% per deg C warming!
  const double pco2_sea = pco2_sea_base * std::exp(0.0423 * warming_dT);
  const double sst = 15.0 + warming_dT;
  const double t_leaf = 22.0 + warming_dT;

  std::vector<double> co2_grid, leaf_A, leaf_iwue, ocean_uptake, ocean_mol_yr;
  for (int i = 0; i <= 26; ++i) {
    const double ca = 280.0 + 20.0 * static_cast<double>(i);  // 280 -> 800 ppm
    const auto lf = pp::solve_c3_leaf({ppfd, ca, t_leaf, rh});
    const auto oc = af::air_sea_co2_flux(u10, sst, pco2_sea, ca, 35.0);
    co2_grid.push_back(ca);
    leaf_A.push_back(lf.A_net);
    leaf_iwue.push_back(lf.iWUE);
    ocean_uptake.push_back(oc.uptake_umol_m2_s);
    ocean_mol_yr.push_back(-oc.flux_mol_m2_yr);  // positive = uptake mol m^-2 yr^-1
  }

  // Evaluate 4-Language Rosetta architectures across our 10 Life-Earth systems + 24 canonical systems = 34 systems!
  auto life_sys = life_earth_rosetta_systems();
  auto all_sys = life_sys;
  const auto base24 = kr::build_24_benchmark_systems();
  all_sys.insert(all_sys.end(), base24.begin(), base24.end());

  Json sys_arr = Json::array();
  for (const auto& s : life_sys) {
    Json fib = Json::array();
    for (double x : s.fibers) fib.push(x);
    Json lang_keep = Json::array();
    const double tot = kr::norm_sq(s.fibers);
    for (int L = 0; L < 4; ++L) {
      const auto prj = kr::project_native(static_cast<kr::Lang>(L), s.fibers);
      lang_keep.push(tot > 1e-12 ? kr::norm_sq(prj) / tot : 1.0);
    }
    sys_arr.push(Json::object({
        {"id", s.id}, {"name", s.name}, {"domain", s.domain}, {"primary_lang", s.primary_lang},
        {"fibers", std::move(fib)}, {"lang_retention", std::move(lang_keep)},
    }));
  }

  const std::vector<std::string> archs = {
      "Direct_O_C42", "Hub_IR1_Field", "Hub_IR2_Lang", "Hub_IR3_Info", "Hub_IR4_Spec", "Hybrid_MCF_IR"};
  Json arch_arr = Json::array();
  for (const auto& a : archs) {
    const auto sm = kr::evaluate_architecture(a, all_sys);
    arch_arr.push(Json::object({
        {"arch_name", sm.arch_name},
        {"compiler_count", static_cast<double>(sm.compiler_count)},
        {"mean_pairwise_fidelity", sm.mean_pairwise_fidelity},
        {"mean_non_hub_amplification", sm.mean_non_hub_amplification},
        {"mean_round_trip_fidelity", sm.mean_round_trip_fidelity},
        {"mean_triangle_cocycle", sm.mean_triangle_cocycle},
    }));
  }

  const auto lf_now = pp::solve_c3_leaf({ppfd, 420.0, t_leaf, rh});
  const auto oc_now = af::air_sea_co2_flux(u10, sst, pco2_sea, 420.0, 35.0);

  return Json::object({
      {"warming_dT_C", warming_dT},
      {"sst_C", sst},
      {"leaf_temp_C", t_leaf},
      {"pco2_sea_thermal_uatm", pco2_sea},
      {"at_420ppm", Json::object({
          {"leaf_A_net_umol_m2_s", lf_now.A_net},
          {"leaf_iWUE", lf_now.iWUE},
          {"leaf_regime", lf_now.limiting_regime},
          {"ocean_uptake_umol_m2_s", oc_now.uptake_umol_m2_s},
          {"ocean_uptake_mol_m2_yr", -oc_now.flux_mol_m2_yr},
          {"ocean_K0", oc_now.K0_mol_L_atm},
      })},
      {"co2_sweep", Json::object({
          {"ca_ppm", vec_d(co2_grid)},
          {"leaf_A_net", vec_d(leaf_A)},
          {"leaf_iWUE", vec_d(leaf_iwue)},
          {"ocean_uptake_umol_m2_s", vec_d(ocean_uptake)},
          {"ocean_uptake_mol_m2_yr", vec_d(ocean_mol_yr)},
      })},
      {"rosetta_life_earth", std::move(sys_arr)},
      {"rosetta_architectures_34", std::move(arch_arr)},
      {"fiber_names", vec_str({"f_grad", "f_hol", "f_ord", "f_syn", "f_pad", "f_deg", "f_fish", "f_dev", "f_mem", "f_mod"})},
  });
}

// ---- 6. Planetary Climate & Atmospheric Dynamics Lab (meteorology + climate::coupled/variability/orbital_forcing) ----------

inline Json handle_planetary_climate(const Json& req) {
  // 1. Coupled 3-box ocean-atmosphere carbon & energy (standing on air_sea::fluxes)
  const double emiss_rate = std::clamp(num_or(req, "emission_PgC_yr", 10.0), 0.0, 25.0);
  const double pulse_yr = std::clamp(num_or(req, "pulse_years", 100.0), 10.0, 180.0);
  auto pulse_fn = [emiss_rate, pulse_yr](double y) { return (y < pulse_yr) ? emiss_rate : 0.0; };

  cc::CoupledParams cp_on;
  cp_on.enable_thermal_carbon_feedback = true;
  const auto run_on = cc::simulate_coupled_carbon_climate(cp_on, pulse_fn, 200.0, 0.2);

  cc::CoupledParams cp_off = cp_on;
  cp_off.enable_thermal_carbon_feedback = false;
  const auto run_off = cc::simulate_coupled_carbon_climate(cp_off, pulse_fn, 200.0, 0.2);

  // 2. Jin (1997) ENSO Recharge-Discharge Oscillator
  cv::EnsoRechargeParams ep;
  ep.mu_bjerknes = std::clamp(num_or(req, "mu_bjerknes", 0.72), 0.35, 0.90);
  const auto est = cv::analyze_enso_stability(ep);
  const auto etraj = cv::simulate_enso(ep, 0.6, 0.0, 40.0, 0.1);

  // 3. Berger (1978) / Berger-Loutre (1991) 800-kyr Milankovitch 65N summer insolation
  const auto mil = co::milankovitch_series(-400.0, 0.0, 2.0);
  const double q65_now = co::daily_insolation_W_m2(65.0, 90.0, co::milankovitch_elements(0.0));
  const double q65_hol = co::daily_insolation_W_m2(65.0, 90.0, co::milankovitch_elements(-10.5));
  const double q65_lgm = co::daily_insolation_W_m2(65.0, 90.0, co::milankovitch_elements(-21.0));
  const double q65_eem = co::daily_insolation_W_m2(65.0, 90.0, co::milankovitch_elements(-127.0));

  // 4. Moist Atmospheric Sounding CAPE/CIN & Ekman Boundary Layer Spiral
  const double sfc_T_C = std::clamp(num_or(req, "sfc_temp_C", 27.0), 10.0, 36.0);
  const double sfc_dep_C = std::clamp(num_or(req, "dewpoint_dep_C", 6.5), 0.5, 18.0);
  const double T0_K = sfc_T_C + 273.15;
  const double Td0_K = T0_K - sfc_dep_C;
  const std::vector<mm::SoundingLevel> sounding = {
      {100000.0, T0_K, Td0_K},
      { 90000.0, 293.0, 287.0},
      { 80000.0, 286.0, 279.0},
      { 70000.0, 278.5, 270.0},
      { 50000.0, 261.0, 246.0},
      { 30000.0, 236.0, 220.0},
      { 20000.0, 220.0, 200.0},
      { 15000.0, 217.0, 195.0},
  };
  const auto parcel = mm::compute_parcel_profile(sounding);

  const double lat_deg = num_or(req, "ekman_lat_deg", 45.0);
  const double safe_lat = (std::fabs(lat_deg) < 5.0) ? (lat_deg >= 0.0 ? 5.0 : -5.0) : std::clamp(lat_deg, -85.0, 85.0);
  const auto ek = mb::solve_ekman_spiral({12.0, 5.0, safe_lat, 1.225}, 2500.0, 61);
  std::vector<double> ek_z, ek_u, ek_v;
  for (const auto& lv : ek.levels) { ek_z.push_back(lv.z_m); ek_u.push_back(lv.u_m_s); ek_v.push_back(lv.v_m_s); }

  std::vector<double> p_hpa;
  for (double p : parcel.pressure_Pa) p_hpa.push_back(p * 1e-2);

  return Json::object({
      {"coupled_carbon", Json::object({
          {"year", vec_d_sub(run_on.year, 160)},
          {"pco2_coupled", vec_d_sub(run_on.pco2_air_ppm, 160)},
          {"pco2_fixedT", vec_d_sub(run_off.pco2_air_ppm, 160)},
          {"dT_coupled", vec_d_sub(run_on.dT_sfc_K, 160)},
          {"dT_fixedT", vec_d_sub(run_off.dT_sfc_K, 160)},
          {"final_pco2_coupled", run_on.final_pco2_ppm},
          {"final_pco2_fixedT", run_off.final_pco2_ppm},
          {"final_dT_K", run_on.final_dT_K},
          {"airborne_fraction", run_on.final_airborne_fraction},
          {"max_carbon_mass_error_PgC", run_on.max_carbon_mass_error_PgC},
      })},
      {"enso", Json::object({
          {"mu_bjerknes", ep.mu_bjerknes},
          {"critical_mu_c", est.critical_mu_c},
          {"supercritical", est.supercritical},
          {"linear_period_yr", est.linear_period_yr},
          {"estimated_period_yr", etraj.estimated_period_yr},
          {"peak_el_nino_K", etraj.peak_el_nino_K},
          {"hw_lead_months", etraj.hw_lead_months},
          {"quadrature_corr", etraj.quadrature_corr},
          {"t_yr", vec_d_sub(etraj.t_yr, 200)},
          {"T_E_K", vec_d_sub(etraj.T_E_K, 200)},
          {"h_W_m", vec_d_sub(etraj.h_W_m, 200)},
      })},
      {"milankovitch", Json::object({
          {"t_kyr", vec_d(mil.t_kyr)},
          {"insolation_65N", vec_d(mil.insolation_65N_W_m2)},
          {"obliquity_deg", vec_d(mil.obliquity_deg)},
          {"eccentricity", vec_d(mil.eccentricity)},
          {"q65_now", q65_now},
          {"q65_holocene", q65_hol},
          {"q65_lgm", q65_lgm},
          {"q65_eemian", q65_eem},
          {"global_mean_modern", co::global_annual_mean_exact_W_m2(0.0167086)},
      })},
      {"moist_sounding", Json::object({
          {"cape_J_kg", parcel.cape_J_kg},
          {"cin_J_kg", parcel.cin_J_kg},
          {"lcl_hPa", parcel.lcl_pressure_Pa * 1e-2},
          {"lfc_hPa", parcel.lfc_pressure_Pa * 1e-2},
          {"el_hPa", parcel.el_pressure_Pa * 1e-2},
          {"theta_e_K", parcel.theta_e_K},
          {"pressure_hPa", vec_d_sub(p_hpa, 120)},
          {"env_Tv_K", vec_d_sub(parcel.env_Tv_K, 120)},
          {"parcel_Tv_K", vec_d_sub(parcel.parcel_Tv_K, 120)},
      })},
      {"ekman_spiral", Json::object({
          {"latitude_deg", safe_lat},
          {"ekman_depth_m", ek.ekman_depth_m},
          {"surface_turning_deg", ek.surface_turning_deg},
          {"cross_isobar_transport", ek.cross_isobar_transport_kg_ms},
          {"z_m", vec_d(ek_z)},
          {"u_m_s", vec_d(ek_u)},
          {"v_m_s", vec_d(ek_v)},
      })},
  });
}

// ---- 7. Emergence, Ocean Biogeochemistry, Isostasy & Ecological Dynamics Lab (ADR 0286) -----------------------------------

inline Json handle_emergence_earth(const Json& req) {
  // 1. Turing Gierer-Meinhardt 1D stripe emergence vs equal-diffusivity flat control
  dp::GiererMeinhardtParams gm_t;
  gm_t.D_v = std::clamp(num_or(req, "turing_Dv", 0.50), 0.05, 1.20);
  const auto t_ana = dp::analyze_turing_instability(gm_t);
  const auto t_pat = dp::simulate_turing_1d(gm_t, 64, 12.0, 25.0, 0.002);
  dp::GiererMeinhardtParams gm_eq = gm_t; gm_eq.D_u = 0.05; gm_eq.D_v = 0.05;
  const auto t_flat = dp::simulate_turing_1d(gm_eq, 64, 12.0, 15.0, 0.002);

  // Lewis segmentation clock & Waddington fate sweep
  const auto seg_clk = dc::simulate_segmentation_clock({}, 300.0, 0.1);
  const auto fate_pos = df::simulate_waddington_fates({{4.0, 4.0, 3.0, 3.0}, 0.25, 0.25}, 150, 18.0, 0.04, 12345ULL);

  // 2. Marine Carbonate System Ocean Acidification sweep (DIC 1900 -> 2220 umol/kg at constant TA)
  const double ta_umol_kg = std::clamp(num_or(req, "ta_umol_kg", 2300.0), 2000.0, 2600.0);
  const double ocean_temp_C = std::clamp(num_or(req, "ocean_temp_C", 20.0), 2.0, 32.0);
  std::vector<double> dic_grid, ph_grid, omega_grid, rev_grid, pco2_grid;
  for (int i = 0; i <= 32; ++i) {
    const double dic = 1900.0 + 10.0 * static_cast<double>(i);
    const auto st = ob::solve_carbonate_from_dic_alk(dic, ta_umol_kg, ocean_temp_C, 35.0);
    dic_grid.push_back(dic);
    ph_grid.push_back(st.pH_total);
    omega_grid.push_back(st.omega_aragonite);
    rev_grid.push_back(st.revelle_factor);
    pco2_grid.push_back(st.pco2_uatm);
  }
  const auto oa_now = ob::solve_carbonate_from_dic_alk(2050.0, ta_umol_kg, ocean_temp_C, 35.0);

  // 3. SOFAR Deep Sound Channel profile (0 -> 4500 m) & Airy Crustal Isostasy across topography
  std::vector<double> depth_m, c_sound;
  double sofar_min_c = 1e9, sofar_axis_m = 0.0;
  for (int i = 0; i <= 45; ++i) {
    const double z = 100.0 * static_cast<double>(i);
    // Canonical mid-latitude thermocline T(z) = 2.0 + (T_sfc - 2.0) * exp(-z / 400)
    const double T_z = 2.0 + std::max(0.0, ocean_temp_C - 2.0) * std::exp(-z / 400.0);
    const double S_z = 34.8 + 0.4 * std::exp(-z / 500.0);
    const double cz = os::sound_speed_m_s(T_z, S_z, z);
    depth_m.push_back(z);
    c_sound.push_back(cz);
    if (cz < sofar_min_c) { sofar_min_c = cz; sofar_axis_m = z; }
  }
  const double mtn_elev_m = std::clamp(num_or(req, "mountain_elev_m", 5000.0), 500.0, 9000.0);
  const auto himalaya = gg::airy_mountain_root(mtn_elev_m, 35000.0, 2800.0, 3300.0);
  const auto abyss = gg::airy_ocean_antiroot(4000.0, 35000.0, 1030.0, 2800.0, 3300.0);
  const double g_eq = gg::somigliana_normal_gravity_m_s2(0.0);
  const double g_pole = gg::somigliana_normal_gravity_m_s2(90.0);

  // 4. Ricker bifurcation diagram (r = 1.2 -> 3.4) + Schaefer MSY + Charnov MVT + Hawk-Dove ESS
  const double hawk_V = std::clamp(num_or(req, "hawk_value_V", 4.0), 1.0, 12.0);
  const double hawk_C = std::clamp(num_or(req, "hawk_cost_C", 10.0), 2.0, 20.0);
  std::vector<double> ricker_r, ricker_s, ricker_lyap_r, ricker_lyap;
  for (int i = 0; i <= 55; ++i) {
    const double r = 1.2 + 0.04 * static_cast<double>(i);
    const auto att = ef::simulate_ricker_attractor(r, 1.0, 0.4, 300, 36);
    ricker_lyap_r.push_back(r);
    ricker_lyap.push_back(att.lyapunov_exponent);
    for (double sv : att.tail_values) {
      ricker_r.push_back(r);
      ricker_s.push_back(sv);
    }
  }
  const auto sch_ref = ef::schaefer_reference_points({0.6, 1000.0, 0.01});
  const auto mvt_opt = eb::marginal_value_optimum(4.0, 100.0, 0.5);
  const auto hd_ess = eb::hawk_dove_ess({hawk_V, hawk_C});

  return Json::object({
      {"turing", Json::object({
          {"turing_Dv", gm_t.D_v},
          {"turing_unstable", t_ana.turing_unstable},
          {"wavelength_L", t_ana.wavelength_L},
          {"peak_count", static_cast<double>(t_pat.peak_count)},
          {"spatial_amplitude_u", t_pat.spatial_amplitude_u},
          {"x", vec_d(t_pat.x)},
          {"u_turing", vec_d(t_pat.u)},
          {"u_equal_diff", vec_d(t_flat.u)},
          {"seg_clock_period_min", seg_clk.period_min},
          {"waddington_fate_A_frac", fate_pos.fate_A_fraction},
      })},
      {"ocean_acidification", Json::object({
          {"ta_umol_kg", ta_umol_kg},
          {"ocean_temp_C", ocean_temp_C},
          {"pH_at_2050", oa_now.pH_total},
          {"omega_at_2050", oa_now.omega_aragonite},
          {"revelle_at_2050", oa_now.revelle_factor},
          {"dic_umol_kg", vec_d(dic_grid)},
          {"pH_total", vec_d(ph_grid)},
          {"omega_aragonite", vec_d(omega_grid)},
          {"revelle_factor", vec_d(rev_grid)},
          {"pco2_uatm", vec_d(pco2_grid)},
          {"eos80_rho_35_25_0", os::density_kg_m3(35.0, 25.0, 0.0)},
      })},
      {"sofar_and_isostasy", Json::object({
          {"mountain_elev_m", mtn_elev_m},
          {"sofar_min_c_m_s", sofar_min_c},
          {"sofar_axis_m", sofar_axis_m},
          {"depth_m", vec_d(depth_m)},
          {"sound_speed_m_s", vec_d(c_sound)},
          {"himalaya_root_m", himalaya.root_depth_m},
          {"abyss_antiroot_m", abyss.root_depth_m},
          {"wgs84_g_eq", g_eq},
          {"wgs84_g_pole", g_pole},
      })},
      {"ecology_emergence", Json::object({
          {"ricker_r", vec_d(ricker_r)},
          {"ricker_s", vec_d(ricker_s)},
          {"ricker_lyap_r", vec_d(ricker_lyap_r)},
          {"ricker_lyap", vec_d(ricker_lyap)},
          {"schaefer_B_msy", sch_ref.B_msy},
          {"schaefer_msy", sch_ref.msy},
          {"mvt_t_star", mvt_opt.optimal_residence_t},
          {"mvt_tangent_residual", mvt_opt.tangent_residual},
          {"hawk_dove_ess_p", hd_ess.ess_hawk_fraction},
          {"hawk_value_V", hawk_V},
          {"hawk_cost_C", hawk_C},
      })},
  });
}

// ---- 8. Demography Laws & Comparative Planetary Worlds (ADR 0287) --------------------------------------------------------

inline Json handle_demography_worlds(const Json& req) {
  // 1. Gompertz-Makeham survival & death density + Keyfitz entropy + Lee-Carter SVD
  const double gamma = std::clamp(num_or(req, "gompertz_gamma", 0.090), 0.055, 0.130);
  const dm::GompertzMakehamParams gmp{0.0005, 0.00004, gamma};
  const dm::GompertzMakehamParams gp_pure{0.0, 0.00004, gamma};
  std::vector<double> mort_age, mort_S, mort_f;
  for (int x = 0; x <= 105; x += 2) {
    const double ax = static_cast<double>(x);
    mort_age.push_back(ax);
    mort_S.push_back(dm::survival(ax, gmp));
    mort_f.push_back(dm::density(ax, gmp));
  }
  const auto ent_gm = dd::keyfitz_entropy_continuous([&](double x) { return dm::survival(x, gmp); }, 140.0, 2800);
  const auto ent_uni = dd::keyfitz_entropy_continuous(
      [](double x) { return x < 100.0 ? (1.0 - x / 100.0) : 0.0; }, 100.0, 2000);

  // Synthetic Lee-Carter 6-age x 7-period log-mortality matrix
  const std::vector<double> a_true = {-6.5, -5.8, -4.9, -3.8, -2.5, -1.4};
  const std::vector<double> b_true = {0.25, 0.22, 0.18, 0.15, 0.12, 0.08};
  const std::vector<double> k_true = {4.5, 3.0, 1.5, 0.0, -1.5, -3.0, -4.5};
  std::vector<std::vector<double>> lc_mat(a_true.size(), std::vector<double>(k_true.size()));
  for (std::size_t i = 0; i < a_true.size(); ++i)
    for (std::size_t j = 0; j < k_true.size(); ++j)
      lc_mat[i][j] = std::exp(a_true[i] + b_true[i] * k_true[j]);
  const auto lc = dm::fit_lee_carter(lc_mat);

  // 2. Kitagawa Simpson's-paradox decomposition + Rogers-Castro 9-parameter migration schedule
  const auto kit = dd::kitagawa_decompose(
      {0.60, 0.30, 0.10}, {0.002, 0.010, 0.080},
      {0.25, 0.40, 0.35}, {0.001, 0.007, 0.060});
  dmig::RogersCastroParams rcp;
  rcp.a3 = std::clamp(num_or(req, "retire_peak_a3", 0.015), 0.0, 0.035);
  std::vector<double> mig_ages;
  for (int x = 0; x <= 85; ++x) mig_ages.push_back(static_cast<double>(x));
  const auto mig_sch = dmig::evaluate_schedule(mig_ages, rcp);

  // 3. Comparative Planetary Interiors (two-layer MoIF, inversion, hydrostatics, Kelvin-Love k2, Io tidal flux)
  const double f_core = std::clamp(num_or(req, "core_fraction_f", 3.480 / 6.371), 0.10, 0.88);
  const double rho_c = std::clamp(num_or(req, "core_density", 10900.0), 5000.0, 15000.0);
  const double rho_m = 4460.0;
  const psi::TwoLayerBody active_body{6.371e6, f_core * 6.371e6, rho_c, rho_m};
  const auto body_res = psi::solve_two_layer(active_body);
  const auto body_inv = psi::invert_core_from_moif(body_res.mean_density_kg_m3, body_res.moif, rho_m);
  std::vector<double> f_grid, moif_grid, pc_gpa_grid;
  for (int i = 1; i <= 38; ++i) {
    const double fv = 0.025 * static_cast<double>(i);
    const auto sr = psi::solve_two_layer({6.371e6, fv * 6.371e6, rho_c, rho_m});
    f_grid.push_back(fv);
    moif_grid.push_back(sr.moif);
    pc_gpa_grid.push_back(sr.central_pressure_Pa * 1e-9);
  }
  const double k2_fluid = psi::kelvin_love_k2(0.0, 3528.0, 1.796, 1.8216e6);
  const double k2_rock = psi::kelvin_love_k2(6.0e10, 3528.0, 1.796, 1.8216e6);
  const auto io_tide = psi::eccentricity_tidal_heating(1.89813e27, 4.217e8, 0.0041, 1.8216e6, 0.54, 36.0);

  // 4. Comparative Planetary Atmospheres (Eddington gray greenhouse + Jeans thermal escape)
  const double tau_ir = std::clamp(num_or(req, "ir_optical_depth", 0.85), 0.0, 12.0);
  const double T_exo = std::clamp(num_or(req, "exobase_temp_K", 1000.0), 150.0, 2200.0);
  const auto gh_active = psa::eddington_greenhouse(1.0, 0.30, tau_ir);
  const auto gh_mars = psa::eddington_greenhouse(1.524, 0.25, 0.14);
  const auto gh_earth = psa::eddington_greenhouse(1.0, 0.30, 0.85);
  const auto gh_venus = psa::eddington_greenhouse(0.723, 0.76, 145.0);
  const auto gh_titan = psa::eddington_greenhouse(9.58, 0.22, 0.70);
  std::vector<double> tau_grid, tsfc_grid;
  for (int i = 0; i <= 40; ++i) {
    const double tv = 0.3 * static_cast<double>(i);
    tau_grid.push_back(tv);
    tsfc_grid.push_back(psa::eddington_greenhouse(1.0, 0.30, tv).surface_temp_K);
  }
  const auto j_h2 = psa::jeans_escape(5.9722e24, 6.871e6, T_exo, 0.002016);
  const auto j_he = psa::jeans_escape(5.9722e24, 6.871e6, T_exo, 0.004003);
  const auto j_n2 = psa::jeans_escape(5.9722e24, 6.871e6, T_exo, 0.028014);
  const auto j_co2 = psa::jeans_escape(5.9722e24, 6.871e6, T_exo, 0.044010);
  const auto j_titan_n2 = psa::jeans_escape(1.3452e23, 4.0e6, 150.0, 0.028014);

  return Json::object({
      {"mortality", Json::object({
          {"gamma", gamma},
          {"ages", vec_d(mort_age)},
          {"survival", vec_d(mort_S)},
          {"density", vec_d(mort_f)},
          {"pure_gompertz_modal_age", dm::gompertz_modal_age(gp_pure.beta, gp_pure.gamma)},
          {"doubling_time_yr", dm::doubling_time(gamma)},
          {"e0_yr", ent_gm.e0},
          {"keyfitz_H", ent_gm.keyfitz_H},
          {"keyfitz_uniform_H", ent_uni.keyfitz_H},
          {"lee_carter_explained_var", lc.explained_variance},
          {"lee_carter_drift", lc.drift_theta},
      })},
      {"kitagawa_migration", Json::object({
          {"crude_rate_1", kit.crude_rate_1},
          {"crude_rate_2", kit.crude_rate_2},
          {"total_difference", kit.total_difference},
          {"rate_effect", kit.rate_effect},
          {"composition_effect", kit.composition_effect},
          {"identity_residual", kit.identity_residual},
          {"simpsons_paradox", kit.simpsons_paradox},
          {"mig_ages", vec_d(mig_sch.ages)},
          {"mig_rates", vec_d(mig_sch.rates)},
          {"labor_peak_exact", mig_sch.labor_peak_age_exact},
          {"gmr", mig_sch.gross_migraproduction_rate},
          {"retire_peak_a3", rcp.a3},
      })},
      {"planetary_interiors", Json::object({
          {"core_fraction_f", f_core},
          {"core_density", rho_c},
          {"moif", body_res.moif},
          {"mean_density", body_res.mean_density_kg_m3},
          {"central_pressure_GPa", body_res.central_pressure_Pa * 1e-9},
          {"inverted_f", body_inv.core_radius_fraction},
          {"inverted_rho_c", body_inv.core_density_kg_m3},
          {"f_grid", vec_d(f_grid)},
          {"moif_grid", vec_d(moif_grid)},
          {"pc_gpa_grid", vec_d(pc_gpa_grid)},
          {"kelvin_k2_fluid", k2_fluid},
          {"kelvin_k2_rock", k2_rock},
          {"io_tidal_flux_W_m2", io_tide.surface_flux_W_m2},
      })},
      {"planetary_atmospheres", Json::object({
          {"ir_optical_depth", tau_ir},
          {"exobase_temp_K", T_exo},
          {"T_eq_K", gh_active.equilibrium_temp_K},
          {"T_skin_K", gh_active.skin_temp_K},
          {"T_sfc_K", gh_active.surface_temp_K},
          {"greenhouse_dT_K", gh_active.greenhouse_warming_K},
          {"scale_height_km", psa::scale_height_m(gh_active.surface_temp_K, 0.02897, 9.80665) * 1e-3},
          {"tau_grid", vec_d(tau_grid)},
          {"tsfc_grid", vec_d(tsfc_grid)},
          {"worlds_Teq", vec_d({gh_mars.equilibrium_temp_K, gh_earth.equilibrium_temp_K, gh_venus.equilibrium_temp_K, gh_titan.equilibrium_temp_K})},
          {"worlds_Tsfc", vec_d({gh_mars.surface_temp_K, gh_earth.surface_temp_K, gh_venus.surface_temp_K, gh_titan.surface_temp_K})},
          {"jeans_lambda_H2", j_h2.lambda_jeans},
          {"jeans_lambda_He", j_he.lambda_jeans},
          {"jeans_lambda_N2", j_n2.lambda_jeans},
          {"jeans_lambda_CO2", j_co2.lambda_jeans},
          {"titan_jeans_lambda_N2", j_titan_n2.lambda_jeans},
      })},
  });
}

// ---- 9. Mechanics, Exergy, Failure Warning & Precision Spine (ADRs 0288-0289) --------------------------------------------

inline Json handle_mechanics_precision(const Json& req) {
  // 1. Cytoskeletal WLC & Kinesin-1 Brownian-Ratchet Load-Velocity & Power curve
  cbmech::MotorParams mp_kin;
  mp_kin.k_forward_s = std::clamp(num_or(req, "motor_k_plus", 100.0), 10.0, 300.0);
  const double f_stall = cbmech::motor_stall_force_N(mp_kin);
  const double f_thermo = cbmech::motor_thermodynamic_stall_N(mp_kin);
  const auto p_peak = cbmech::motor_peak_power(mp_kin);
  std::vector<double> f_pN, v_nm_s, pow_aW;
  for (int i = 0; i <= 36; ++i) {
    const double fn = (1.15 * f_stall) * (static_cast<double>(i) / 36.0);
    const auto pt = cbmech::evaluate_motor(fn, mp_kin);
    f_pN.push_back(fn * 1e12);
    v_nm_s.push_back(pt.velocity_m_s * 1e9);
    pow_aW.push_back(pt.mechanical_power_W * 1e18);  // attoWatts (pN * um/s)
  }
  const double wlc_k_dna = cbmech::wlc_entropic_stiffness_N_m(1.0e-6, 50.0e-9);
  const double f_buck_mt = cbmech::filament_buckling_force_N(2.0e-6, 5.0e-3);

  // 2. Second-Law Exergy Accounting (95% gas furnace vs COP heat pump) + Geometric Circularity Retention
  const double T_out_C = std::clamp(num_or(req, "outdoor_temp_C", 0.0), -25.0, 15.0);
  const double hp_cop = std::clamp(num_or(req, "heat_pump_cop", 4.0), 1.5, 6.5);
  const double T0 = T_out_C + 273.15;
  const double T_room = 295.15;
  const double cop_carnot = ieen::carnot_heat_pump_cop(T_room, T0);
  const auto aud_furn = ieen::audit_combustion_heating(1000.0, T_room, T0, 0.95, 1.04);
  const auto aud_hp = ieen::audit_heat_pump_heating(1000.0, T_room, T0, std::min(hp_cop, cop_carnot));

  const double rec_r = std::clamp(num_or(req, "recycling_yield_r", 0.80), 0.05, 0.95);
  std::vector<double> r_grid, mult_grid;
  for (int i = 0; i <= 30; ++i) {
    const double rv = 0.03 * static_cast<double>(i);  // 0.00 -> 0.90
    r_grid.push_back(rv);
    mult_grid.push_back(ieci::infinite_cycle_multiplier(rv));
  }
  const auto mci_lin = ieci::compute_mci({10.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0});
  const auto mci_cir = ieci::compute_mci({10.0, 0.0, 1.0, 0.0, 1.0, 1.0, 1.0, 1.0});

  // 3. Fukuzono-Voight Accelerating Slope-Failure Early Warning
  const double v_alpha = std::clamp(num_or(req, "voight_alpha", 2.0), 1.4, 2.4);
  const drw::VoightParams vp{0.05, v_alpha, 0.0, 0.20};
  const double tf_exact = drw::voight_failure_time(vp);
  std::vector<double> w_t, w_v, w_inv;
  for (int i = 0; i <= 20; ++i) {
    const double t = 0.85 * tf_exact * (static_cast<double>(i) / 20.0);
    const double vel = drw::voight_velocity(t, vp);
    w_t.push_back(t);
    w_v.push_back(vel);
    w_inv.push_back(std::pow(vel, 1.0 - v_alpha));
  }
  const auto w_est = drw::fit_inverse_velocity(w_t, w_v, v_alpha);

  // 4. 2D Truss Direct Stiffness Method + Radiation Budget + Navigation Charts + WGS84 Ellipsoid
  const double truss_load_kN = std::clamp(num_or(req, "truss_load_kN", 10.0), 2.0, 40.0);
  const double h_truss = 2.0 * std::sqrt(3.0);
  const auto truss_sol = ces::solve_truss_2d(
      {{0.0, 0.0, true, true, 0.0, 0.0},
       {4.0, 0.0, false, true, 0.0, 0.0},
       {2.0, h_truss, false, false, 0.0, -1000.0 * truss_load_kN}},
      {{0, 1, 200e9, 1e-3}, {0, 2, 200e9, 1e-3}, {1, 2, 200e9, 1e-3}});
  const double p_buck_pin = ces::euler_buckling_load_N(200e9, 1e-4, 4.0, 1.0);

  const int n_rad_layers = std::clamp(static_cast<int>(num_or(req, "rad_layers", 1.0)), 0, 8);
  std::vector<double> rad_N, rad_Tsfc;
  for (int n = 0; n <= 8; ++n) {
    rad_N.push_back(static_cast<double>(n));
    rad_Tsfc.push_back(mrb::n_layer_surface_temp_K(255.0, n));
  }
  const double df_2xco2 = mrb::myhre_co2_forcing_W_m2(560.0, 280.0);
  const double wien_sun_nm = mrb::wien_peak_wavelength_m(5772.0) * 1e9;

  const auto gc_tyo_sf = navc::great_circle({35.6762, 139.6503}, {37.7749, -122.4194});
  const auto rh_tyo_sf = navc::rhumb_line({35.6762, 139.6503}, {37.7749, -122.4194});
  const double wgs_b = metc::kWGS84.semi_minor_m();
  const double wgs_e2 = metc::kWGS84.eccentricity_sq();
  const double wgs_ra = metc::authalic_radius_m(metc::kWGS84);

  return Json::object({
      {"biomechanics", Json::object({
          {"motor_k_plus", mp_kin.k_forward_s},
          {"stall_force_pN", f_stall * 1e12},
          {"thermo_stall_pN", f_thermo * 1e12},
          {"peak_power_aW", p_peak.mechanical_power_W * 1e18},
          {"peak_power_force_pN", p_peak.force_N * 1e12},
          {"wlc_dna_stiffness_N_m", wlc_k_dna},
          {"mt_buckling_pN", f_buck_mt * 1e12},
          {"force_pN", vec_d(f_pN)},
          {"velocity_nm_s", vec_d(v_nm_s)},
          {"power_aW", vec_d(pow_aW)},
      })},
      {"exergy_circularity", Json::object({
          {"outdoor_temp_C", T_out_C},
          {"heat_pump_cop", hp_cop},
          {"carnot_cop", cop_carnot},
          {"furnace_psi", aud_furn.second_law_eff},
          {"heat_pump_psi", aud_hp.second_law_eff},
          {"furnace_destroyed_J", aud_furn.exergy_destroyed_J},
          {"recycling_yield_r", rec_r},
          {"cycle_multiplier", ieci::infinite_cycle_multiplier(rec_r)},
          {"finite_10_cycles", ieci::finite_cycle_service(rec_r, 10)},
          {"mci_linear", mci_lin.mci},
          {"mci_circular", mci_cir.mci},
          {"r_grid", vec_d(r_grid)},
          {"mult_grid", vec_d(mult_grid)},
      })},
      {"warning", Json::object({
          {"alpha", v_alpha},
          {"exact_tf", tf_exact},
          {"predicted_tf", w_est.predicted_tf},
          {"remaining_lead", w_est.remaining_lead},
          {"r_squared", w_est.r_squared},
          {"t", vec_d(w_t)},
          {"v", vec_d(w_v)},
          {"inv_v", vec_d(w_inv)},
      })},
      {"structures_and_precision", Json::object({
          {"truss_load_kN", truss_load_kN},
          {"bottom_tension_N", truss_sol.axial_force_N[0]},
          {"diag_compression_N", truss_sol.axial_force_N[1]},
          {"external_work_J", truss_sol.external_work_J},
          {"clapeyron_residual_J", truss_sol.clapeyron_residual_J},
          {"global_eq_residual_N", truss_sol.global_fx_residual_N + truss_sol.global_fy_residual_N},
          {"euler_buckling_pin_N", p_buck_pin},
          {"rad_layers", static_cast<double>(n_rad_layers)},
          {"rad_Tsfc_K", mrb::n_layer_surface_temp_K(255.0, n_rad_layers)},
          {"rad_N", vec_d(rad_N)},
          {"rad_Tsfc_grid", vec_d(rad_Tsfc)},
          {"myhre_2xco2_W_m2", df_2xco2},
          {"wien_sun_nm", wien_sun_nm},
          {"gc_tokyo_sf_km", gc_tyo_sf.distance_m * 1e-3},
          {"rhumb_tokyo_sf_km", rh_tyo_sf.distance_m * 1e-3},
          {"gc_savings_km", (rh_tyo_sf.distance_m - gc_tyo_sf.distance_m) * 1e-3},
          {"wgs84_b_m", wgs_b},
          {"wgs84_e2", wgs_e2},
          {"wgs84_authalic_R_m", wgs_ra},
      })},
  });
}

namespace gr = geodesy::rotation;
namespace osf = oceanography::seafloor;
namespace ah = anatomy::histology;
namespace pl = philosophy::logic;

// ---- 10. Earth Rotation, Seafloor Subsidence, Tissue Histology & ASPIC+ Logic (ADR 0290) ---------------------------------

inline Json handle_earth_tissue_logic(const Json& req) {
  // 1. Geodesy: Euler free precession, elastic Chandler wobble, exact LOD conservation, lunisolar precession
  const double love_k2 = std::clamp(num_or(req, "love_k2", gr::kEarthLoveK2), 0.0, 0.70);
  const double dH_1e25 = std::clamp(num_or(req, "delta_H_atm_1e25", 5.0), -20.0, 20.0);
  const double obliq_deg = std::clamp(num_or(req, "obliquity_deg", 23.4392911), 10.0, 40.0);
  const double t_euler = gr::euler_period_from_H_days();
  const double t_chandler = gr::chandler_wobble_period_days(gr::kDynEllipticityH, love_k2, gr::kEarthSecularKs);
  const double dH_si = dH_1e25 * 1.0e25;
  const auto lod = gr::angular_momentum_lod_change(0.0, dH_si);
  const double L0 = gr::kEarthPolarC * gr::kEarthOmegaRadS;
  const double L1 = gr::kEarthPolarC * lod.new_omega_rad_s + dH_si;
  const double L_rel_err = std::abs(L1 - L0) / L0;
  const auto prec = gr::earth_lunisolar_precession(obliq_deg);

  std::vector<double> k2_grid, chandler_grid;
  for (int i = 0; i <= 35; ++i) {
    const double kv = 0.02 * static_cast<double>(i);  // 0.00 -> 0.70
    k2_grid.push_back(kv);
    chandler_grid.push_back(gr::chandler_wobble_period_days(gr::kDynEllipticityH, kv, gr::kEarthSecularKs));
  }

  // 2. Oceanography Seafloor: Half-space sqrt(t) vs Cooling Plate Fourier series
  osf::LithosphereThermalParams lp;
  lp.plate_thickness_m = std::clamp(num_or(req, "plate_thickness_km", 125.0), 70.0, 160.0) * 1000.0;
  const double c_sub = osf::halfspace_subsidence_coeff_m_sqrtMyr(lp);
  const double d_inf = osf::plate_asymptotic_depth_m(lp);
  const double tau0 = osf::plate_time_constant_Myr(lp);
  const double q_10 = osf::halfspace_heat_flow_mW_m2(10.0, lp);
  std::vector<double> age_Myr, d_hs_m, d_plate_m;
  for (int i = 0; i <= 40; ++i) {
    const double t = 4.0 * static_cast<double>(i);  // 0 -> 160 Myr
    age_Myr.push_back(t);
    d_hs_m.push_back(osf::halfspace_depth_m(t, lp));
    d_plate_m.push_back(osf::plate_model_depth_m(t, lp));
  }

  // 3. Anatomy Histology: Delesse-Weibel stereology, Krogh (1919) radial O2 PDE, Weibel lung barrier
  ah::KroghCylinderParams kp;
  kp.tissue_radius_um = std::clamp(num_or(req, "krogh_Rt_um", 30.0), 18.0, 50.0);
  kp.metabolic_rate_M0 = 5.0e-4 * std::clamp(num_or(req, "krogh_M0_scale", 1.0), 0.3, 4.0);
  std::vector<double> r_um, po2_mmHg;
  for (int i = 0; i <= 32; ++i) {
    const double r = kp.capillary_radius_um + (kp.tissue_radius_um - kp.capillary_radius_um) * (static_cast<double>(i) / 32.0);
    r_um.push_back(r);
    po2_mmHg.push_back(ah::krogh_po2_mmHg(r, kp));
  }
  const double po2_outer = ah::krogh_po2_mmHg(kp.tissue_radius_um, kp);
  const double grad_outer = ah::krogh_radial_gradient_mmHg_um(kp.tissue_radius_um, kp);
  const auto stereo = ah::delesse_weibel_stereology(36.0, 100.0, 18.0, 2.0e-3);
  const double weibel_Dt = ah::weibel_barrier_diffusing_capacity(130.0, 0.6);

  // 4. Philosophy Logic: Propositional entailment, MUS extraction & ASPIC+ attack induction
  const bool undercut_on = num_or(req, "undercut_active", 1.0) >= 0.5;
  const bool undermine_on = num_or(req, "undermine_active", 0.0) >= 0.5;
  const auto P = pl::var("p"), Q = pl::var("q"), R = pl::var("r");
  const bool mp_entails = pl::entails({P, pl::implies(P, Q)}, Q);
  const bool demorgan_taut = pl::is_tautology(pl::iff(pl::lnot(pl::land(P, Q)), pl::lor(pl::lnot(P), pl::lnot(Q))));
  const auto mus = pl::minimal_inconsistent_subsets({P, pl::implies(P, Q), pl::lnot(Q), R});

  std::vector<pl::StructuredArgument> aspic_args;
  aspic_args.push_back({"A0", {P}, "r1_modus_ponens", Q, ""});
  aspic_args.push_back({"A1", {}, "r2_counter_claim", pl::lnot(Q), ""});
  aspic_args.push_back({"A2", {}, "", R, undercut_on ? "r2_counter_claim" : ""});
  aspic_args.push_back({"A3", {}, "", undermine_on ? pl::lnot(P) : R, ""});
  const auto aspic = pl::induce_aspic_framework(aspic_args);

  int n_rebut = 0, n_undercut = 0, n_undermine = 0;
  Json::Array atk_arr;
  for (const auto& atk : aspic.attacks) {
    std::string kname = "rebuttal";
    if (atk.kind == pl::AttackKind::Rebuttal) { ++n_rebut; kname = "rebuttal"; }
    else if (atk.kind == pl::AttackKind::Undercut) { ++n_undercut; kname = "undercut"; }
    else { ++n_undermine; kname = "undermine"; }
    atk_arr.push_back(Json::object({
        {"from", static_cast<double>(atk.attacker)},
        {"to", static_cast<double>(atk.target)},
        {"kind", kname},
    }));
  }
  Json::Array gin_arr;
  for (std::size_t idx : aspic.grounded_in) gin_arr.push_back(static_cast<double>(idx));

  return Json::object({
      {"rotation", Json::object({
          {"love_k2", love_k2},
          {"delta_H_atm_1e25", dH_1e25},
          {"obliquity_deg", obliq_deg},
          {"euler_period_days", t_euler},
          {"chandler_period_days", t_chandler},
          {"delta_lod_ms", lod.delta_lod_ms},
          {"new_omega_rad_s", lod.new_omega_rad_s},
          {"angular_momentum_rel_err", L_rel_err},
          {"precession_solar_arcsec_yr", prec.solar_arcsec_yr},
          {"precession_lunar_arcsec_yr", prec.lunar_arcsec_yr},
          {"precession_total_arcsec_yr", prec.total_arcsec_yr},
          {"precession_period_yr", prec.precession_period_yr},
          {"k2_grid", vec_d(k2_grid)},
          {"chandler_grid", vec_d(chandler_grid)},
      })},
      {"seafloor", Json::object({
          {"plate_thickness_km", lp.plate_thickness_m * 1e-3},
          {"c_sub_m_sqrtMyr", c_sub},
          {"d_inf_m", d_inf},
          {"tau0_Myr", tau0},
          {"heat_flow_10Myr_mW_m2", q_10},
          {"depth_plate_160Myr_m", d_plate_m.back()},
          {"depth_hs_160Myr_m", d_hs_m.back()},
          {"age_Myr", vec_d(age_Myr)},
          {"d_hs_m", vec_d(d_hs_m)},
          {"d_plate_m", vec_d(d_plate_m)},
      })},
      {"histology", Json::object({
          {"krogh_Rt_um", kp.tissue_radius_um},
          {"krogh_M0_scale", kp.metabolic_rate_M0 / 5.0e-4},
          {"po2_outer_mmHg", po2_outer},
          {"grad_outer_mmHg_um", grad_outer},
          {"hypoxic", po2_outer <= 0.0},
          {"stereology_VV", stereo.volume_fraction_VV},
          {"stereology_SV_m", stereo.surface_density_SV},
          {"stereology_Lbar_um", stereo.mean_chord_length_m * 1e6},
          {"weibel_Dt_mL_min_mmHg", weibel_Dt},
          {"r_um", vec_d(r_um)},
          {"po2_mmHg", vec_d(po2_mmHg)},
      })},
      {"logic", Json::object({
          {"undercut_active", undercut_on},
          {"undermine_active", undermine_on},
          {"mp_entails", mp_entails},
          {"demorgan_tautology", demorgan_taut},
          {"mus_count", static_cast<double>(mus.size())},
          {"mus_size", mus.empty() ? 0.0 : static_cast<double>(mus[0].size())},
          {"rebuttal_count", static_cast<double>(n_rebut)},
          {"undercut_count", static_cast<double>(n_undercut)},
          {"undermine_count", static_cast<double>(n_undermine)},
          {"attacks", Json(std::move(atk_arr))},
          {"grounded_in", Json(std::move(gin_arr))},
      })},
  });
}

inline Json answer(const Json& request) {
  const std::string op = request["op"].as_string();
  if (op == "cell-lab") return handle_cell_lab(request);
  if (op == "microbe-lab") return handle_microbe_lab(request);
  if (op == "physiology-lab") return handle_physiology_lab(request);
  if (op == "air-sea-lab") return handle_air_sea_lab(request);
  if (op == "biosphere-earth") return handle_biosphere_earth(request);
  if (op == "planetary-climate") return handle_planetary_climate(request);
  if (op == "emergence-earth") return handle_emergence_earth(request);
  if (op == "demography-worlds") return handle_demography_worlds(request);
  if (op == "mechanics-precision") return handle_mechanics_precision(request);
  if (op == "earth-tissue-logic") return handle_earth_tissue_logic(request);
  throw std::invalid_argument("science::multiscale: unknown operation '" + op + "'");
}

}  // namespace science::multiscale
