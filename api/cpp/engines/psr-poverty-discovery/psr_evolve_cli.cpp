// Standalone High-Throughput OpenMP Experiment CLI for Evolutionary Multivariate PSR
// Poverty-Cascade Marker Discovery (ADR 0198).
//
// Compiles cleanly with zero warnings via:
//   g++ -std=c++20 -O3 -march=native -fopenmp -DNDEBUG -Wall -Wextra @includes.rsp
//       api/cpp/engines/psr-poverty-discovery/psr_evolve_cli.cpp -o psr_evolve_cli
//
// Usage:
//   psr_evolve_cli --panel <tier_json> [--io-ledger <io_turning_points.json>]
//                  --out <result_json> [--ckpt-dir <dir>] [--ckpt-every <K>]
//                  [--seeds <N>] [--seed-base <S>] [--generations <G>] [--pop <M>]
//                  [--b-inner <Bi>] [--b-final <Bf>] [--window <W>]
//                  [--purpose <mode>] [--use-capped] [--resume] [--stop-after <Gstop>]
//
// Guarantees:
//   - Bit-identical output JSON between OMP_NUM_THREADS=1 and OMP_NUM_THREADS=N
//   - Bit-identical output JSON between uninterrupted run and checkpoint + --resume
//   - Strict zero-leakage blind temporal split evaluation (2019-2025 touched ONCE at end)
//   - Neutrality Declaration Section 3.6 Care-Ethics Firewall enforced before any scoring

#include "science/psr_discovery.hpp"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

using science::Json;
namespace pd = science::psr_discovery;

struct CliArgs {
  std::string panel_path;
  std::string io_ledger_path;
  std::string out_path;
  std::string ckpt_dir;
  std::size_t ckpt_every = 25;
  std::size_t seeds = 3;
  std::uint64_t seed_base = 20261202ULL;
  std::size_t generations = 50;
  std::size_t pop_size = 48;
  std::size_t b_inner = 19;
  std::size_t b_final = 199;
  std::size_t window = 7;
  std::string purpose = "PreventiveInfrastructureSupport";
  bool use_capped = false;
  bool resume = false;
  std::size_t stop_after = 0;
};

void print_usage() {
  std::cerr
      << "Usage: psr_evolve_cli --panel <tier_json> --out <result_json>\n"
      << "  [--io-ledger <io_textual_turning_points.json>]\n"
      << "  [--ckpt-dir <dir>] [--ckpt-every <25>] [--resume] [--stop-after <0>]\n"
      << "  [--seeds <3>] [--seed-base <20261202>] [--generations <50>] [--pop <48>]\n"
      << "  [--b-inner <19>] [--b-final <199>] [--window <7>]\n"
      << "  [--purpose <PreventiveInfrastructureSupport>] [--use-capped]\n";
}

bool parse_args(int argc, char** argv, CliArgs& a) {
  auto next_val = [&](int& i, const char* flag) -> std::string {
    if (i + 1 >= argc) {
      std::cerr << "Error: missing value after " << flag << "\n";
      return "";
    }
    return std::string(argv[++i]);
  };
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      print_usage();
      return false;
    } else if (arg == "--panel") {
      a.panel_path = next_val(i, "--panel");
    } else if (arg == "--io-ledger") {
      a.io_ledger_path = next_val(i, "--io-ledger");
    } else if (arg == "--out") {
      a.out_path = next_val(i, "--out");
    } else if (arg == "--ckpt-dir") {
      a.ckpt_dir = next_val(i, "--ckpt-dir");
    } else if (arg == "--ckpt-every") {
      a.ckpt_every = static_cast<std::size_t>(std::stoull(next_val(i, "--ckpt-every")));
    } else if (arg == "--seeds") {
      a.seeds = static_cast<std::size_t>(std::stoull(next_val(i, "--seeds")));
    } else if (arg == "--seed-base") {
      a.seed_base = std::stoull(next_val(i, "--seed-base"));
    } else if (arg == "--generations") {
      a.generations = static_cast<std::size_t>(std::stoull(next_val(i, "--generations")));
    } else if (arg == "--pop") {
      a.pop_size = static_cast<std::size_t>(std::stoull(next_val(i, "--pop")));
    } else if (arg == "--b-inner") {
      a.b_inner = static_cast<std::size_t>(std::stoull(next_val(i, "--b-inner")));
    } else if (arg == "--b-final") {
      a.b_final = static_cast<std::size_t>(std::stoull(next_val(i, "--b-final")));
    } else if (arg == "--window") {
      a.window = static_cast<std::size_t>(std::stoull(next_val(i, "--window")));
    } else if (arg == "--purpose") {
      a.purpose = next_val(i, "--purpose");
    } else if (arg == "--use-capped") {
      a.use_capped = true;
    } else if (arg == "--resume") {
      a.resume = true;
    } else if (arg == "--stop-after") {
      a.stop_after = static_cast<std::size_t>(std::stoull(next_val(i, "--stop-after")));
    } else {
      std::cerr << "Error: unknown argument '" << arg << "'\n";
      return false;
    }
  }
  if (a.panel_path.empty() || a.out_path.empty()) {
    std::cerr << "Error: --panel and --out are required.\n";
    print_usage();
    return false;
  }
  return true;
}

Json summarize_vec(const std::vector<double>& v) {
  Json j = Json::object();
  if (v.empty()) {
    j.set("mean", Json(0.0));
    j.set("std", Json(0.0));
    j.set("min", Json(0.0));
    j.set("max", Json(0.0));
    return j;
  }
  double sum = 0.0;
  double lo = v[0], hi = v[0];
  for (double x : v) {
    sum += x;
    if (x < lo) lo = x;
    if (x > hi) hi = x;
  }
  const double mean = sum / static_cast<double>(v.size());
  double var = 0.0;
  for (double x : v) {
    const double d = x - mean;
    var += d * d;
  }
  const double sd = std::sqrt(var / static_cast<double>(v.size()));
  j.set("mean", pd::detail::finite_or_null(mean));
  j.set("std", pd::detail::finite_or_null(sd));
  j.set("min", pd::detail::finite_or_null(lo));
  j.set("max", pd::detail::finite_or_null(hi));
  return j;
}

// Evaluate frozen Stage A champion separately on each spatial block on the sealed blind split.
Json evaluate_per_block_blind(const pd::PanelDataset& panel,
                              const pd::PrecomputedSlabs& slabs,
                              const pd::PsrSignatureBundle& bundle,
                              const heuresis::programs::Tree& tree) {
  const std::size_t U = panel.units.size();
  // Fit calibration strictly on global training split
  std::vector<double> tr_s;
  std::vector<int> tr_y;
  for (std::size_t u = 0; u < U; ++u) {
    const auto& unit = panel.units[u];
    const auto& rs = slabs.real_slabs[u];
    for (std::size_t t = 0; t < unit.years.size(); ++t) {
      if (t >= rs.valid.size() || !rs.valid[t]) continue;
      if (t < unit.split.size() && unit.split[t] != 0) continue;
      if (t >= unit.y_d3_strict.size() || (unit.y_d3_strict[t] != 0 && unit.y_d3_strict[t] != 1)) continue;
      const double sc = pd::detail::clamp_finite(
          heuresis::programs::interpret(bundle.sig, tree, rs.prim[t]), -1e6, 1e6, 0.0);
      tr_s.push_back(sc);
      tr_y.push_back(unit.y_d3_strict[t]);
    }
  }
  const auto cal = pd::metrics::fit_calibration_on_train(tr_s, tr_y);

  Json blocks = Json::object();
  for (std::size_t b = 0; b < panel.block_names.size(); ++b) {
    std::vector<double> bs, bs_cap;
    std::vector<int> by, by_cap;
    for (std::size_t u = 0; u < U; ++u) {
      if (panel.units[u].block_id != b) continue;
      const auto& unit = panel.units[u];
      const auto& rs = slabs.real_slabs[u];
      for (std::size_t t = 0; t < unit.years.size(); ++t) {
        if (t >= rs.valid.size() || !rs.valid[t]) continue;
        if (t < unit.split.size() && unit.split[t] != 2) continue;
        const double sc = pd::detail::clamp_finite(
            heuresis::programs::interpret(bundle.sig, tree, rs.prim[t]), -1e6, 1e6, 0.0);
        if (t < unit.y_d3_strict.size() && (unit.y_d3_strict[t] == 0 || unit.y_d3_strict[t] == 1)) {
          bs.push_back(sc);
          by.push_back(unit.y_d3_strict[t]);
        }
        if (t < unit.y_d3_capped.size() && (unit.y_d3_capped[t] == 0 || unit.y_d3_capped[t] == 1)) {
          bs_cap.push_back(sc);
          by_cap.push_back(unit.y_d3_capped[t]);
        }
      }
    }
    Json bj = Json::object();
    bj.set("blind_strict", pd::split_metrics_to_json(pd::metrics::evaluate_split_metrics(bs, by, cal)));
    bj.set("blind_capped", pd::split_metrics_to_json(pd::metrics::evaluate_split_metrics(bs_cap, by_cap, cal)));
    blocks.set(panel.block_names[b], std::move(bj));
  }
  return blocks;
}

}  // namespace

int main(int argc, char** argv) {
  const auto t_start = std::chrono::steady_clock::now();
  CliArgs args;
  if (!parse_args(argc, argv, args)) {
    return 1;
  }

  const auto pm_opt = pd::parse_purpose_mode(args.purpose);
  if (!pm_opt) {
    std::cerr << "Error: unrecognized --purpose '" << args.purpose << "'\n";
    return 2;
  }

#ifdef _OPENMP
  const int n_threads = omp_get_max_threads();
#else
  const int n_threads = 1;
#endif
  std::cerr << "[psr_evolve_cli] threads=" << n_threads
            << " panel=" << args.panel_path
            << " seeds=" << args.seeds
            << " gens=" << args.generations
            << " pop=" << args.pop_size
            << " b_inner=" << args.b_inner
            << " b_final=" << args.b_final
            << " window=" << args.window
            << " resume=" << (args.resume ? "true" : "false") << "\n";

  // 1. Parse curated panel JSON and optional C3 multilateral textual ledger
  std::string panel_raw;
  if (!pd::detail::read_file_all(args.panel_path, panel_raw)) {
    std::cerr << "Error: could not read panel file: " << args.panel_path << "\n";
    return 3;
  }
  const Json panel_json = Json::parse(panel_raw);
  pd::PanelDataset ds = pd::parse_panel_from_json(panel_json);

  std::size_t c3_matched = 0;
  if (!args.io_ledger_path.empty()) {
    std::string io_raw;
    if (!pd::detail::read_file_all(args.io_ledger_path, io_raw)) {
      std::cerr << "Error: could not read io ledger file: " << args.io_ledger_path << "\n";
      return 4;
    }
    const Json io_json = Json::parse(io_raw);
    c3_matched = pd::attach_c3_io_events(ds, io_json);
    std::cerr << "[psr_evolve_cli] attached C3 turning-point ledger to " << c3_matched
              << "/" << ds.units.size() << " units\n";
  }

  // Ensure output & checkpoint directories exist
  {
    const std::filesystem::path out_p(args.out_path);
    if (out_p.has_parent_path()) {
      std::filesystem::create_directories(out_p.parent_path());
    }
    if (!args.ckpt_dir.empty()) {
      std::filesystem::create_directories(args.ckpt_dir);
    }
  }

  // 2. Enforce Neutrality Declaration Section 3.6 Firewall BEFORE any computation
  const auto fw = pd::evaluate_full_firewall(*pm_opt, ds.channel_names);
  if (!fw.admitted) {
    Json refusal = pd::firewall_audit_to_json(fw);
    refusal.set("schema_version", Json("paper4.evolution_result.v1"));
    refusal.set("ok", Json(false));
    refusal.set("tier", Json(ds.tier));
    refusal.set("seed_runs", Json::array());
    refusal.set("blind_benchmark", Json::object());
    if (!pd::detail::write_file_atomic(args.out_path, refusal.dump())) {
      std::cerr << "Error: failed writing refusal output to " << args.out_path << "\n";
      return 5;
    }
    std::cerr << "[psr_evolve_cli] REFUSED under Section 3.6 (" << fw.code << ")\n";
    return 0;
  }

  // 3. Precompute real + C1 + C2 + Stage B + B_final IAAFT + B_final Rev slabs once in parallel
  const std::size_t n_surr = std::max(args.b_inner, args.b_final);
  const auto t_slab0 = std::chrono::steady_clock::now();
  const auto slabs = pd::build_panel_slabs(ds, args.window, n_surr, n_surr, args.seed_base, true);
  const auto t_slab1 = std::chrono::steady_clock::now();
  const double slab_sec = std::chrono::duration<double>(t_slab1 - t_slab0).count();
  std::cerr << "[psr_evolve_cli] precomputed slabs (" << ds.units.size() << " units, "
            << n_surr << " IAAFT + " << n_surr << " Rev surrogates) in " << slab_sec << " s\n";

  // 4. Execute multi-seed ST-NSGA-II + MAP-Elites with atomic checkpointing
  std::vector<pd::EvolutionResult> seed_results;
  seed_results.reserve(args.seeds);

  std::vector<double> hvs, covs, qds, champ_qs;
  std::map<std::string, pd::ArchiveEntry> pooled_front;
  std::array<std::optional<pd::ArchiveEntry>, pd::kNumFamilies> best_by_family;

  for (std::size_t s_idx = 0; s_idx < args.seeds; ++s_idx) {
    pd::EvolutionConfig ecfg;
    ecfg.pop_size = args.pop_size;
    ecfg.generations = args.generations;
    ecfg.b_inner = args.b_inner;
    ecfg.b_final = args.b_final;
    ecfg.migrate_interval = 10;
    ecfg.migrate_count = 4;
    ecfg.seed = args.seed_base + static_cast<std::uint64_t>(s_idx) * 1009ULL;
    ecfg.island = static_cast<std::uint32_t>(s_idx);
    ecfg.purpose_mode = *pm_opt;
    ecfg.checkpoint_every = args.ckpt_every;
    ecfg.resume = args.resume;
    ecfg.stop_after_generation = args.stop_after;
    if (!args.ckpt_dir.empty()) {
      const std::filesystem::path ck =
          std::filesystem::path(args.ckpt_dir) / ("ckpt_seed_" + std::to_string(s_idx) + ".json");
      ecfg.checkpoint_path = ck.string();
    }

    auto eres = pd::evolve_stgp_nsga2_map_elites(ds, slabs, ecfg, args.use_capped);
    std::cerr << "[psr_evolve_cli] seed " << s_idx << " (seed=" << ecfg.seed
              << ", resumed=" << (eres.resumed_from_checkpoint ? "yes" : "no")
              << ", gens=" << eres.completed_generations
              << ") HV=" << eres.final_hypervolume_5d
              << " ME_cov=" << eres.final_map_elites_coverage
              << " champ_Q=" << eres.champion.report.q_composite
              << " formula=" << eres.champion.formula << "\n";

    hvs.push_back(eres.final_hypervolume_5d);
    covs.push_back(eres.final_map_elites_coverage);
    qds.push_back(eres.final_map_elites_qd_score);
    champ_qs.push_back(eres.champion.report.q_composite);

    for (const auto& ae : eres.pareto_front) {
      auto it = pooled_front.find(ae.formula);
      if (it == pooled_front.end() || ae.report.q_composite > it->second.report.q_composite) {
        pooled_front[ae.formula] = ae;
      }
    }
    for (const auto& ae : eres.map_elites_archive) {
      const std::size_t fam = ae.report.dominant_family;
      if (fam < pd::kNumFamilies) {
        if (!best_by_family[fam].has_value() ||
            ae.report.q_composite > best_by_family[fam]->report.q_composite ||
            (std::fabs(ae.report.q_composite - best_by_family[fam]->report.q_composite) <= 1e-12 &&
             ae.formula < best_by_family[fam]->formula)) {
          best_by_family[fam] = ae;
        }
      }
    }
    seed_results.push_back(std::move(eres));
  }

  // Select overall frozen multi-seed Stage A champion + family niche champions
  std::vector<pd::ArchiveEntry> pooled_sorted;
  pooled_sorted.reserve(pooled_front.size());
  for (auto& [k, v] : pooled_front) {
    (void)k;
    pooled_sorted.push_back(v);
  }
  std::sort(pooled_sorted.begin(), pooled_sorted.end(),
            [](const pd::ArchiveEntry& a, const pd::ArchiveEntry& b) {
              if (std::fabs(a.report.q_composite - b.report.q_composite) > 1e-12) {
                return a.report.q_composite > b.report.q_composite;
              }
              return a.formula < b.formula;
            });

  std::vector<std::pair<std::string, heuresis::programs::Tree>> stage_a_eval;
  if (!pooled_sorted.empty()) {
    stage_a_eval.emplace_back("stage_a_champion", pooled_sorted[0].tree);
  }
  for (std::size_t k = 1; k < std::min<std::size_t>(3, pooled_sorted.size()); ++k) {
    stage_a_eval.emplace_back("stage_a_pareto_rank_" + std::to_string(k + 1), pooled_sorted[k].tree);
  }
  for (std::size_t f = 0; f < pd::kNumFamilies; ++f) {
    if (best_by_family[f].has_value()) {
      stage_a_eval.emplace_back(
          std::string("stage_a_family_") + pd::kFamilyNames[f],
          best_by_family[f]->tree);
    }
  }

  // 5. Evaluate ONCE on the sealed blind 2019-2025 window + spatial blocks
  const auto bench = pd::run_stage_a_vs_stage_b_benchmark(ds, slabs, stage_a_eval, *pm_opt);
  const pd::PsrSignatureBundle bundle = pd::build_psr_signature();

  // Assemble deterministic JSON result ledger (zero timing/thread noise inside JSON!)
  Json out = Json::object();
  out.set("schema_version", Json("paper4.evolution_result.v1"));
  out.set("ok", Json(true));
  out.set("tier", Json(ds.tier));

  Json psum = Json::object();
  psum.set("unit_count", Json(static_cast<double>(ds.units.size())));
  psum.set("channel_count", Json(static_cast<double>(ds.channel_names.size())));
  psum.set("channel_names", Json(ds.channel_names));
  psum.set("block_names", Json(ds.block_names));
  psum.set("c3_matched_units", Json(static_cast<double>(c3_matched)));
  Json tsplits = Json::object();
  tsplits.set("train_end", Json(static_cast<double>(ds.train_end)));
  tsplits.set("val_start", Json(static_cast<double>(ds.val_start)));
  tsplits.set("val_end", Json(static_cast<double>(ds.val_end)));
  tsplits.set("blind_test_start", Json(static_cast<double>(ds.blind_test_start)));
  psum.set("temporal_splits", std::move(tsplits));
  out.set("panel_summary", std::move(psum));

  Json cfgj = Json::object();
  cfgj.set("seeds", Json(static_cast<double>(args.seeds)));
  cfgj.set("seed_base", Json(static_cast<double>(args.seed_base)));
  cfgj.set("generations", Json(static_cast<double>(args.generations)));
  cfgj.set("pop_size", Json(static_cast<double>(args.pop_size)));
  cfgj.set("b_inner", Json(static_cast<double>(args.b_inner)));
  cfgj.set("b_final", Json(static_cast<double>(args.b_final)));
  cfgj.set("window", Json(static_cast<double>(args.window)));
  cfgj.set("purpose_mode", Json(pd::purpose_mode_name(*pm_opt)));
  cfgj.set("use_capped_labels", Json(args.use_capped));
  out.set("config", std::move(cfgj));

  out.set("firewall", pd::firewall_audit_to_json(fw));

  Json runs_arr = Json::array();
  for (const auto& er : seed_results) {
    Json rj = Json::object();
    rj.set("seed", Json(static_cast<double>(er.seed)));
    rj.set("completed_generations", Json(static_cast<double>(er.completed_generations)));
    rj.set("final_hypervolume_5d", pd::detail::finite_or_null(er.final_hypervolume_5d));
    rj.set("final_map_elites_coverage", pd::detail::finite_or_null(er.final_map_elites_coverage));
    rj.set("final_map_elites_qd_score", pd::detail::finite_or_null(er.final_map_elites_qd_score));
    rj.set("operator_stats", pd::operator_stats_to_json(er.op_stats));
    Json tr_arr = Json::array();
    for (const auto& tr : er.traces) tr_arr.push(pd::detail::trace_to_json(tr));
    rj.set("generation_traces", std::move(tr_arr));
    if (!er.champion.tree.empty()) rj.set("champion", pd::archive_entry_to_json(er.champion));
    Json pf_arr = Json::array();
    for (const auto& ae : er.pareto_front) pf_arr.push(pd::archive_entry_to_json(ae));
    rj.set("pareto_front", std::move(pf_arr));
    Json me_arr = Json::array();
    for (const auto& ae : er.map_elites_archive) me_arr.push(pd::archive_entry_to_json(ae));
    rj.set("map_elites_archive", std::move(me_arr));
    runs_arr.push(std::move(rj));
  }
  out.set("seed_runs", std::move(runs_arr));

  Json ms = Json::object();
  ms.set("hypervolume_5d", summarize_vec(hvs));
  ms.set("map_elites_coverage", summarize_vec(covs));
  ms.set("map_elites_qd_score", summarize_vec(qds));
  ms.set("champion_q_composite", summarize_vec(champ_qs));
  Json top_pool = Json::array();
  for (std::size_t k = 0; k < std::min<std::size_t>(12, pooled_sorted.size()); ++k) {
    top_pool.push(pd::archive_entry_to_json(pooled_sorted[k]));
  }
  ms.set("top_pooled_pareto", std::move(top_pool));
  out.set("multi_seed_summary", std::move(ms));

  Json bm = Json::object();
  Json marr = Json::array();
  for (const auto& m : bench.methods) marr.push(pd::method_audit_to_json(m));
  bm.set("methods", std::move(marr));
  if (!pooled_sorted.empty()) {
    bm.set("champion_per_block_blind",
           evaluate_per_block_blind(ds, slabs, bundle, pooled_sorted[0].tree));
  }
  out.set("blind_benchmark", std::move(bm));

  if (!pd::detail::write_file_atomic(args.out_path, out.dump())) {
    std::cerr << "Error: failed to write output JSON to " << args.out_path << "\n";
    return 6;
  }

  const auto t_end = std::chrono::steady_clock::now();
  const double total_sec = std::chrono::duration<double>(t_end - t_start).count();
  std::cerr << "[psr_evolve_cli] wrote " << args.out_path << " in " << total_sec << " s\n";
  return 0;
}
