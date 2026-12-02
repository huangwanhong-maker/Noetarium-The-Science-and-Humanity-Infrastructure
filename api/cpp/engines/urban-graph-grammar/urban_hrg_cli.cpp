// Standalone High-Throughput OpenMP Multi-City Experiment CLI for Typed
// Heterogeneous Urban Graph Grammar Induction, Cross-City Prequential Transfer,
// Partial-Order Dominance Evaluation, Exact 5-Family Shapley Attribution, and
// Constructive Procedural Urban Design (ADR 0202).
//
// Compiles standalone cleanly with zero warnings via:
//   g++ -std=c++20 -O3 -march=native -fopenmp -DNDEBUG -Wall -Wextra @includes.rsp
//       api/cpp/engines/urban-graph-grammar/urban_hrg_cli.cpp -o urban_hrg_cli
//
// Usage:
//   urban_hrg_cli --graphs-dir <dir> --ledger <city_resilience_partial_order_ledger.json>
//                 --out <result_json> [--seed <20261202>] [--ablation-samples <20>]
//                 [--permutations <1000>] [--purpose <PreventiveUrbanDesign>]
//                 [--max-leaf <5>] [--mc-trials <12>] [--l2-lambda <1.0>]
//                 [--ablation-max-per-tier <2>] [--ablation-target-nodes <0>]
//
// Guarantees:
//   - 100% bit-identical SHA-256 JSON output between OMP_NUM_THREADS=1 and OMP_NUM_THREADS=N
//   - Neutrality Declaration Section 3.6 Care-Ethics Firewall enforced BEFORE computation
//   - Zero wall-clock timings or thread counts leaked into scientific output JSON

#include "science/urban_graph_grammar.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

using science::Json;
namespace ugg = science::urban_graph_grammar;

struct CliArgs {
  std::string graphs_dir;
  std::string ledger_path;
  std::string out_path;
  std::uint64_t seed = 20261202ULL;
  std::size_t ablation_samples = 20;
  std::size_t permutations = 1000;
  std::string purpose = "PreventiveUrbanDesign";
  std::size_t max_leaf = 5;
  std::size_t mc_trials = 12;
  double l2_lambda = 1.0;
  std::size_t ablation_max_per_tier = 2;
  std::size_t ablation_target_nodes = 0;
};

void print_usage() {
  std::cerr
      << "Usage: urban_hrg_cli --graphs-dir <dir> --ledger <ledger_json> --out <result_json>\n"
      << "  [--seed <20261202>] [--ablation-samples <20>] [--permutations <1000>]\n"
      << "  [--purpose <PreventiveUrbanDesign>] [--max-leaf <5>] [--mc-trials <12>]\n"
      << "  [--l2-lambda <1.0>] [--ablation-max-per-tier <2>] [--ablation-target-nodes <0>]\n";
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
    } else if (arg == "--graphs-dir") {
      a.graphs_dir = next_val(i, "--graphs-dir");
    } else if (arg == "--ledger") {
      a.ledger_path = next_val(i, "--ledger");
    } else if (arg == "--out") {
      a.out_path = next_val(i, "--out");
    } else if (arg == "--seed") {
      a.seed = std::stoull(next_val(i, "--seed"));
    } else if (arg == "--ablation-samples") {
      a.ablation_samples = static_cast<std::size_t>(std::stoull(next_val(i, "--ablation-samples")));
    } else if (arg == "--permutations") {
      a.permutations = static_cast<std::size_t>(std::stoull(next_val(i, "--permutations")));
    } else if (arg == "--purpose") {
      a.purpose = next_val(i, "--purpose");
    } else if (arg == "--max-leaf") {
      a.max_leaf = std::max<std::size_t>(1, static_cast<std::size_t>(std::stoull(next_val(i, "--max-leaf"))));
    } else if (arg == "--mc-trials") {
      a.mc_trials = std::max<std::size_t>(4, static_cast<std::size_t>(std::stoull(next_val(i, "--mc-trials"))));
    } else if (arg == "--l2-lambda") {
      a.l2_lambda = std::stod(next_val(i, "--l2-lambda"));
    } else if (arg == "--ablation-max-per-tier") {
      a.ablation_max_per_tier =
          std::max<std::size_t>(1, static_cast<std::size_t>(std::stoull(next_val(i, "--ablation-max-per-tier"))));
    } else if (arg == "--ablation-target-nodes") {
      a.ablation_target_nodes =
          static_cast<std::size_t>(std::stoull(next_val(i, "--ablation-target-nodes")));
    } else {
      std::cerr << "Error: unknown argument '" << arg << "'\n";
      return false;
    }
  }
  if (a.graphs_dir.empty() || a.ledger_path.empty() || a.out_path.empty()) {
    std::cerr << "Error: --graphs-dir, --ledger, and --out are required.\n";
    print_usage();
    return false;
  }
  return true;
}

bool write_refusal_json(const std::string& out_path, const ugg::FullFirewallReport& fw) {
  const std::filesystem::path out_p(out_path);
  if (out_p.has_parent_path()) std::filesystem::create_directories(out_p.parent_path());

  Json ref = ugg::firewall_report_to_json(fw);
  ref.set("schema_version", Json("paper5a.urban_hrg_experiment.v1"));
  ref.set("ok", Json(false));
  ref.set("firewall", ugg::firewall_report_to_json(fw));
  ref.set("cities", Json::array());
  ref.set("prequential_transfer", Json::object());
  ref.set("partial_order_evaluation", Json::object());
  ref.set("cohort_causal_ablation", Json::array());
  return ugg::detail::write_file_atomic(out_path, ref.dump());
}

std::filesystem::path find_city_graph_file(const std::filesystem::path& dir,
                                           const std::string& city_id) {
  const std::array<std::string, 3> candidates = {
      city_id + "_hetero_graph.json",
      city_id + ".json",
      city_id + "_graph.json"
  };
  for (const auto& name : candidates) {
    const auto p = dir / name;
    if (std::filesystem::exists(p) && std::filesystem::is_regular_file(p)) {
      return p;
    }
  }
  return {};
}

}  // namespace

int main(int argc, char** argv) {
  const auto t0 = std::chrono::steady_clock::now();
  CliArgs args;
  if (!parse_args(argc, argv, args)) return 1;

#ifdef _OPENMP
  const int n_threads = omp_get_max_threads();
#else
  const int n_threads = 1;
#endif

  // 1. Enforce Section 3.6 Care-Ethics Firewall BEFORE any I/O or computation.
  const auto fw_pre = ugg::evaluate_full_firewall(args.purpose);
  if (!fw_pre.admitted) {
    if (!write_refusal_json(args.out_path, fw_pre)) {
      std::cerr << "Error: failed writing refusal JSON to " << args.out_path << "\n";
      return 2;
    }
    std::cerr << "[urban_hrg_cli] REFUSED under Section 3.6 (" << fw_pre.code << ")\n";
    return 0;
  }

  std::cerr << "[urban_hrg_cli] threads=" << n_threads
            << " graphs_dir=" << args.graphs_dir
            << " ledger=" << args.ledger_path
            << " seed=" << args.seed
            << " permutations=" << args.permutations
            << " ablation_samples=" << args.ablation_samples << "\n";

  // 2. Parse external city resilience partial-order ledger.
  std::string ledger_raw;
  if (!ugg::detail::read_file_all(args.ledger_path, ledger_raw)) {
    std::cerr << "Error: could not read ledger file: " << args.ledger_path << "\n";
    return 3;
  }
  const Json ledger_json = Json::parse(ledger_raw);
  const ugg::CityResilienceLedger ledger = ugg::parse_city_resilience_ledger(ledger_json);

  // 3. Load matched city graphs in deterministic ledger order.
  const std::filesystem::path gdir(args.graphs_dir);
  std::vector<ugg::LedgerCityRecord> matched_meta;
  std::vector<ugg::ParsedCityGraph> matched_graphs;
  std::unordered_map<std::size_t, std::size_t> ledger_idx_to_local;
  std::vector<std::string> all_schema_attrs;

  for (std::size_t li = 0; li < ledger.cities.size(); ++li) {
    const auto& rec = ledger.cities[li];
    const auto fpath = find_city_graph_file(gdir, rec.city_id);
    if (fpath.empty()) continue;

    std::string raw_g;
    if (!ugg::detail::read_file_all(fpath.string(), raw_g)) {
      std::cerr << "Error: failed reading graph file " << fpath.string() << "\n";
      return 4;
    }
    const Json gj = Json::parse(raw_g);
    ugg::ParsedCityGraph parsed = ugg::parse_typed_graph_from_json(gj);
    parsed.city_id = rec.city_id;
    all_schema_attrs.insert(all_schema_attrs.end(),
                            parsed.schema_attributes.begin(),
                            parsed.schema_attributes.end());

    const std::size_t local_idx = matched_meta.size();
    ledger_idx_to_local[li] = local_idx;
    matched_meta.push_back(rec);
    matched_graphs.push_back(std::move(parsed));
  }

  // Re-check Section 3.6 Firewall with loaded graph schema attributes.
  const auto fw_full = ugg::evaluate_full_firewall(args.purpose, all_schema_attrs);
  if (!fw_full.admitted) {
    if (!write_refusal_json(args.out_path, fw_full)) {
      std::cerr << "Error: failed writing attribute refusal JSON to " << args.out_path << "\n";
      return 5;
    }
    std::cerr << "[urban_hrg_cli] REFUSED on graph schema attribute (" << fw_full.code << ")\n";
    return 0;
  }

  const std::size_t M = matched_meta.size();
  if (M == 0) {
    std::cerr << "Error: no city graphs in " << args.graphs_dir << " matched ledger cities.\n";
    return 6;
  }

  // Remap strict and majority consensus pairs to matched subset indices [0..M-1].
  std::vector<std::pair<std::size_t, std::size_t>> strict_pairs;
  for (const auto& [wa, lb] : ledger.strict_pairs) {
    const auto ia = ledger_idx_to_local.find(wa);
    const auto ib = ledger_idx_to_local.find(lb);
    if (ia != ledger_idx_to_local.end() && ib != ledger_idx_to_local.end()) {
      strict_pairs.push_back({ia->second, ib->second});
    }
  }
  std::vector<std::pair<std::size_t, std::size_t>> majority_pairs;
  for (const auto& [wa, lb] : ledger.majority_pairs) {
    const auto ia = ledger_idx_to_local.find(wa);
    const auto ib = ledger_idx_to_local.find(lb);
    if (ia != ledger_idx_to_local.end() && ib != ledger_idx_to_local.end()) {
      majority_pairs.push_back({ia->second, ib->second});
    }
  }

  std::cerr << "[urban_hrg_cli] matched " << M << " cities, "
            << strict_pairs.size() << " strict pairs, "
            << majority_pairs.size() << " majority pairs.\n";

  // 4. Parallel Stage 1: Multi-resolution TP-HRG induction (M cities x 3 levels) + holonomy.
  std::vector<ugg::CityMultiResolutionAnalysis> analyses(M);
#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic)
#endif
  for (std::ptrdiff_t ii = 0; ii < static_cast<std::ptrdiff_t>(M); ++ii) {
    const std::size_t i = static_cast<std::size_t>(ii);
    ugg::MultiResolutionOptions mopt{};
    mopt.max_leaf_size = args.max_leaf;
    mopt.seed = args.seed ^ (0x9E3779B97F4A7C15ULL * static_cast<std::uint64_t>(i + 1));
    mopt.mc_trials = args.mc_trials;
    mopt.max_trajectory_stages = 8;
    mopt.compute_null_kl = true;
    mopt.verify_replay = true;
    mopt.effective_radius_m = matched_graphs[i].effective_radius_m;
    analyses[i] = ugg::analyze_city_multiresolution(
        matched_graphs[i].graph, matched_meta[i].city_id, mopt);
  }

  std::size_t lossless_ok_count = 0;
  std::vector<std::string> city_ids(M);
  std::vector<std::string> regions(M);
  std::vector<int> tier_labels(M, 1);
  std::vector<ugg::hrg::TypedHRGResult> l1_results(M);
  for (std::size_t i = 0; i < M; ++i) {
    city_ids[i] = matched_meta[i].city_id;
    regions[i] = matched_meta[i].region;
    tier_labels[i] = matched_meta[i].tier;
    l1_results[i] = analyses[i].levels[0];
    if (analyses[i].lossless_replay_ok[0] &&
        analyses[i].lossless_replay_ok[1] &&
        analyses[i].lossless_replay_ok[2]) {
      ++lossless_ok_count;
    }
  }
  std::cerr << "[urban_hrg_cli] multi-resolution induction complete: "
            << lossless_ok_count << "/" << M << " cities 100% lossless across L1/L2/L3.\n";

  // 5. Parallel Stage 2: M x M Cross-City Prequential Transfer Matrix (Level 1).
  const auto preq_report =
      ugg::compute_cohort_prequential_matrix(l1_results, city_ids, tier_labels, 0.5);

  // 6. Parallel Stage 3: Partial-Order Dominance Evaluation + Exact 5-Family Shapley.
  ugg::PartialOrderEvalInput po_in{};
  po_in.city_ids = city_ids;
  po_in.regions = regions;
  po_in.tier_labels = tier_labels;
  po_in.feature_names = ugg::canonical_city_feature_names();
  po_in.feature_families = ugg::canonical_city_feature_families();
  po_in.X.resize(M);
  po_in.confounds.resize(M);
  for (std::size_t i = 0; i < M; ++i) {
    po_in.X[i] = ugg::extract_canonical_feature_row(analyses[i], 1);
    po_in.confounds[i] = {
        analyses[i].baselines.log_nodes,
        analyses[i].baselines.log_edges,
        analyses[i].baselines.effective_radius_m
    };
  }
  po_in.strict_pairs = strict_pairs;
  po_in.majority_pairs = majority_pairs;
  po_in.preq_matrix = preq_report.matrix;

  ugg::PartialOrderEvalConfig po_cfg{};
  po_cfg.seed = args.seed ^ 0x50A271A1ULL;
  po_cfg.n_permutations = args.permutations;
  po_cfg.l2_lambda = args.l2_lambda;
  po_cfg.mrmr_max_k = 8;
  po_cfg.n_cv_folds = std::min<std::size_t>(5, M);

  const auto po_report = ugg::evaluate_partial_order_features(po_in, po_cfg);

  // 7. Parallel Stage 4: Representative Cohort Causal Rule Ablation & Constructive Design.
  const auto cohort_ablation = ugg::run_cohort_causal_ablation_and_design(
      analyses,
      tier_labels,
      args.seed ^ 0xAB1A7E00ULL,
      args.ablation_samples,
      args.ablation_target_nodes,
      args.ablation_max_per_tier,
      fw_full.mode,
      all_schema_attrs);

  // 8. Assemble 100% Deterministic Result JSON (zero timings or thread counts!).
  Json out = Json::object();
  out.set("schema_version", Json("paper5a.urban_hrg_experiment.v1"));
  out.set("ok", Json(true));
  out.set("admitted", Json(true));

  Json cfgj = Json::object();
  cfgj.set("seed", Json(static_cast<double>(args.seed)));
  cfgj.set("ablation_samples", Json(static_cast<double>(args.ablation_samples)));
  cfgj.set("permutations", Json(static_cast<double>(args.permutations)));
  cfgj.set("max_leaf_size", Json(static_cast<double>(args.max_leaf)));
  cfgj.set("mc_trials", Json(static_cast<double>(args.mc_trials)));
  cfgj.set("l2_lambda", ugg::detail::finite_or_null(args.l2_lambda));
  cfgj.set("purpose_mode", Json(fw_full.purpose_name));
  out.set("config", std::move(cfgj));

  out.set("firewall", ugg::firewall_report_to_json(fw_full));

  Json csum = Json::object();
  csum.set("matched_cities", Json(static_cast<double>(M)));
  csum.set("all_levels_lossless_cities", Json(static_cast<double>(lossless_ok_count)));
  csum.set("strict_pairs", Json(static_cast<double>(strict_pairs.size())));
  csum.set("majority_pairs", Json(static_cast<double>(majority_pairs.size())));
  out.set("corpus_summary", std::move(csum));

  Json cities_arr = Json::array();
  for (std::size_t i = 0; i < M; ++i) {
    Json cj = Json::object();
    cj.set("city_id", Json(matched_meta[i].city_id));
    cj.set("city_name", Json(matched_meta[i].city_name));
    cj.set("unsd_sdg_region_8", Json(matched_meta[i].region));
    cj.set("tier", Json(static_cast<double>(matched_meta[i].tier)));
    cj.set("tier_name", Json(matched_meta[i].tier_name));
    cj.set("baselines", ugg::static_baselines_to_json(analyses[i].baselines));
    cj.set("holonomy", ugg::holonomy_to_json(analyses[i].holonomy));
    Json lvls = Json::object();
    for (int l = 1; l <= 3; ++l) {
      const std::size_t li = static_cast<std::size_t>(l - 1);
      Json lj = ugg::hrg_summary_to_json(
          analyses[i].levels[li], analyses[i].lossless_replay_ok[li], false);
      lj.set("features", ugg::derivation_features_to_json(analyses[i].features[li]));
      lvls.set("L" + std::to_string(l), std::move(lj));
    }
    cj.set("levels", std::move(lvls));
    cities_arr.push(std::move(cj));
  }
  out.set("cities", std::move(cities_arr));
  out.set("prequential_transfer", ugg::prequential_report_to_json(preq_report));
  out.set("partial_order_evaluation", ugg::partial_order_report_to_json(po_report));

  Json abl_arr = Json::array();
  for (const auto& cr : cohort_ablation.city_reports) {
    abl_arr.push(ugg::extended_ablation_to_json(cr));
  }
  out.set("cohort_causal_ablation", std::move(abl_arr));

  const std::filesystem::path out_p(args.out_path);
  if (out_p.has_parent_path()) std::filesystem::create_directories(out_p.parent_path());
  if (!ugg::detail::write_file_atomic(args.out_path, out.dump())) {
    std::cerr << "Error: failed writing output JSON to " << args.out_path << "\n";
    return 7;
  }

  const auto t1 = std::chrono::steady_clock::now();
  const double elapsed = std::chrono::duration<double>(t1 - t0).count();
  std::cerr << "[urban_hrg_cli] wrote " << args.out_path << " in " << elapsed << " s\n";
  return 0;
}
