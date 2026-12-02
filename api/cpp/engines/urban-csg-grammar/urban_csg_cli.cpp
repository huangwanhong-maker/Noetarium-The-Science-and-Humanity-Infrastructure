// Standalone High-Throughput OpenMP Batch Experiment CLI for Context-Sensitive
// DPO+NAC Urban Graph Grammars (Paper 5B / ADR 0204).
//
// Compiles standalone cleanly with zero warnings under GCC 11.5 via:
//   g++ -std=c++20 -O3 -fopenmp -DNDEBUG -Wall -Wextra -Werror @includes.rsp
//       api/cpp/engines/urban-csg-grammar/urban_csg_cli.cpp -o urban_csg_cli
//
// Usage:
//   urban_csg_cli --graphs-dir <dir> --poset <city_resilience_partial_order_ledger.json>
//                 --out <result_json> [--checkpoint-dir <dir>]
//                 [--ablation-cities <6>] [--ablation-seeds <12>]
//                 [--target-nodes <0>] [--alpha-ctx <2.0>] [--parity-check]
//                 [--threads <T>] [--seed <20261202>] [--permutations <500>]
//                 [--max-leaf <5>] [--mc-trials <12>] [--l2-lambda <1.0>]
//                 [--laplace-alpha <0.5>] [--level <1>] [--single-level]
//                 [--purpose <PreventiveUrbanDesign>]
//
// Guarantees:
//   - 100% bit-identical SHA-256 JSON output between OMP_NUM_THREADS=1 and
//     OMP_NUM_THREADS=N (slot-indexed static OpenMP + sequential reductions)
//   - 100% bit-identical SHA-256 JSON output across fresh runs and resumable
//     checkpoint restarts (--checkpoint-dir)
//   - Hardened Section 3.6 Care-Ethics Firewall scans EVERY node 0..N-1, EVERY
//     edge 0..M-1, and UNSD 8-region Pacific separation BEFORE computation
//   - Zero wall-clock timestamps or thread counts inside scientific JSON payload

#include "science/urban_csg_grammar.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <sstream>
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
namespace ucsg = science::urban_csg_grammar;
namespace dpo = syntaxis::context_dpo;

struct CliArgs {
  std::string graphs_dir;
  std::string poset_path;
  std::string out_path;
  std::string checkpoint_dir;
  std::size_t ablation_cities = 6;
  std::size_t ablation_seeds = 12;
  std::size_t target_nodes = 0;
  double alpha_ctx = 2.0;
  bool parity_check = false;
  int threads = 0;
  std::uint64_t seed = 20261202ULL;
  std::size_t permutations = 500;
  std::size_t max_leaf = 5;
  std::size_t mc_trials = 12;
  double l2_lambda = 1.0;
  double laplace_alpha = 0.5;
  int level = 1;
  bool multiresolution = true;
  std::string purpose = "PreventiveUrbanDesign";
};

void print_usage() {
  std::cerr
      << "Usage: urban_csg_cli --graphs-dir <dir> --poset <poset_ledger.json> --out <out.json>\n"
      << "  [--checkpoint-dir <dir>] [--ablation-cities <6>] [--ablation-seeds <12>]\n"
      << "  [--target-nodes <0>] [--alpha-ctx <2.0>] [--parity-check] [--threads <T>]\n"
      << "  [--seed <20261202>] [--permutations <500>] [--max-leaf <5>] [--mc-trials <12>]\n"
      << "  [--l2-lambda <1.0>] [--laplace-alpha <0.5>] [--level <1>] [--single-level]\n"
      << "  [--purpose <PreventiveUrbanDesign>]\n";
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
    } else if (arg == "--poset" || arg == "--ledger") {
      a.poset_path = next_val(i, "--poset");
    } else if (arg == "--out") {
      a.out_path = next_val(i, "--out");
    } else if (arg == "--checkpoint-dir") {
      a.checkpoint_dir = next_val(i, "--checkpoint-dir");
    } else if (arg == "--ablation-cities") {
      a.ablation_cities =
          static_cast<std::size_t>(std::stoull(next_val(i, "--ablation-cities")));
    } else if (arg == "--ablation-seeds") {
      a.ablation_seeds =
          static_cast<std::size_t>(std::stoull(next_val(i, "--ablation-seeds")));
    } else if (arg == "--target-nodes") {
      a.target_nodes = static_cast<std::size_t>(std::stoull(next_val(i, "--target-nodes")));
    } else if (arg == "--alpha-ctx") {
      a.alpha_ctx = std::stod(next_val(i, "--alpha-ctx"));
    } else if (arg == "--parity-check") {
      a.parity_check = true;
    } else if (arg == "--threads") {
      a.threads = std::stoi(next_val(i, "--threads"));
    } else if (arg == "--seed") {
      a.seed = std::stoull(next_val(i, "--seed"));
    } else if (arg == "--permutations") {
      a.permutations = static_cast<std::size_t>(std::stoull(next_val(i, "--permutations")));
    } else if (arg == "--max-leaf") {
      a.max_leaf =
          std::max<std::size_t>(1, static_cast<std::size_t>(std::stoull(next_val(i, "--max-leaf"))));
    } else if (arg == "--mc-trials") {
      a.mc_trials =
          std::max<std::size_t>(4, static_cast<std::size_t>(std::stoull(next_val(i, "--mc-trials"))));
    } else if (arg == "--l2-lambda") {
      a.l2_lambda = std::stod(next_val(i, "--l2-lambda"));
    } else if (arg == "--laplace-alpha") {
      a.laplace_alpha = std::stod(next_val(i, "--laplace-alpha"));
    } else if (arg == "--level") {
      a.level = std::clamp(std::stoi(next_val(i, "--level")), 1, 3);
    } else if (arg == "--single-level") {
      a.multiresolution = false;
    } else if (arg == "--purpose") {
      a.purpose = next_val(i, "--purpose");
    } else {
      std::cerr << "Error: unknown argument '" << arg << "'\n";
      return false;
    }
  }
  if (a.graphs_dir.empty() || a.poset_path.empty() || a.out_path.empty()) {
    std::cerr << "Error: --graphs-dir, --poset, and --out are required.\n";
    print_usage();
    return false;
  }
  return true;
}

bool write_refusal_json(const std::string& out_path,
                        const ucsg::HardenedFirewallReport& fw,
                        const std::string& offending_city_id = "") {
  const std::filesystem::path out_p(out_path);
  if (out_p.has_parent_path()) std::filesystem::create_directories(out_p.parent_path());

  Json ref = ucsg::hardened_firewall_to_json(fw);
  ref.set("schema_version", Json("paper5b.urban_csg_experiment.v1"));
  ref.set("ok", Json(false));
  if (!offending_city_id.empty()) ref.set("offending_city_id", Json(offending_city_id));
  ref.set("firewall", ucsg::hardened_firewall_to_json(fw));
  ref.set("cities", Json::array());
  ref.set("prequential_csg_vs_cfg", Json::object());
  ref.set("nested_poset_evaluation", Json::object());
  ref.set("four_way_constructive_ablation", Json::array());
  return ugg::detail::write_file_atomic(out_path, ref.dump());
}

std::filesystem::path find_city_graph_file(const std::filesystem::path& dir,
                                           const std::string& city_id) {
  const std::array<std::string, 4> candidates = {
      city_id + ".json",
      city_id + "_hetero_graph.json",
      city_id + "_graph.json",
      city_id + "_full_1200m.json"
  };
  for (const auto& name : candidates) {
    const auto p = dir / name;
    if (std::filesystem::exists(p) && std::filesystem::is_regular_file(p)) {
      return p;
    }
  }
  return {};
}

Json preq_comp_to_json(const dpo::PrequentialComparison& c) {
  Json j = Json::object();
  j.set("cfg", ugg::detail::finite_or_null(c.cfg_bits_per_node));
  j.set("csg", ugg::detail::finite_or_null(c.csg_bits_per_node));
  j.set("delta", ugg::detail::finite_or_null(c.delta_bits_per_node));
  j.set("rel", ugg::detail::finite_or_null(c.relative_bit_reduction));
  j.set("steps", Json(static_cast<double>(c.target_steps)));
  j.set("exact_nt", Json(static_cast<double>(c.exact_nt_rule_hits)));
  j.set("exact_ctx", Json(static_cast<double>(c.exact_ctx_hits)));
  j.set("cls_bo", Json(static_cast<double>(c.class_backoff_hits)));
  j.set("rk_bo", Json(static_cast<double>(c.rank_backoff_hits)));
  j.set("unseen", Json(static_cast<double>(c.unseen_hits)));
  return j;
}

dpo::PrequentialComparison preq_comp_from_json(const Json& j) {
  dpo::PrequentialComparison c{};
  c.cfg_bits_per_node = j["cfg"].as_number();
  c.csg_bits_per_node = j["csg"].as_number();
  c.delta_bits_per_node = j["delta"].as_number();
  c.relative_bit_reduction = j["rel"].as_number();
  c.target_steps = static_cast<std::size_t>(std::llround(j["steps"].as_number()));
  c.exact_nt_rule_hits = static_cast<std::size_t>(std::llround(j["exact_nt"].as_number()));
  c.exact_ctx_hits = static_cast<std::size_t>(std::llround(j["exact_ctx"].as_number()));
  c.class_backoff_hits = static_cast<std::size_t>(std::llround(j["cls_bo"].as_number()));
  c.rank_backoff_hits = static_cast<std::size_t>(std::llround(j["rk_bo"].as_number()));
  c.unseen_hits = static_cast<std::size_t>(std::llround(j["unseen"].as_number()));
  return c;
}

ucsg::PrequentialCohortSummary summarize_preq_grid(
    const std::vector<std::vector<dpo::PrequentialComparison>>& grid,
    const std::vector<std::string>& city_ids,
    double laplace_alpha,
    double alpha_ctx,
    bool use_fine_context,
    std::uint64_t seed) {
  const std::size_t M = grid.size();
  ucsg::PrequentialCohortSummary out{};
  out.use_fine_context = use_fine_context;
  out.laplace_alpha = laplace_alpha;
  out.alpha_ctx = alpha_ctx;
  out.city_ids = city_ids;
  out.cfg_matrix.assign(M, std::vector<double>(M, 0.0));
  out.csg_matrix.assign(M, std::vector<double>(M, 0.0));
  out.delta_matrix.assign(M, std::vector<double>(M, 0.0));
  if (M == 0) return out;

  out.pairs.reserve(M * M);
  std::vector<double> off_cfg;
  std::vector<double> off_csg;
  std::vector<double> off_delta;
  off_cfg.reserve(M > 1 ? M * (M - 1) : 0);
  off_csg.reserve(M > 1 ? M * (M - 1) : 0);
  off_delta.reserve(M > 1 ? M * (M - 1) : 0);

  for (std::size_t i = 0; i < M; ++i) {
    for (std::size_t j = 0; j < M; ++j) {
      const auto& c = grid[i][j];
      out.cfg_matrix[i][j] = c.cfg_bits_per_node;
      out.csg_matrix[i][j] = c.csg_bits_per_node;
      out.delta_matrix[i][j] = c.delta_bits_per_node;
      out.max_abs_diff =
          std::max(out.max_abs_diff, std::fabs(c.cfg_bits_per_node - c.csg_bits_per_node));
      out.pairs.push_back(ucsg::PrequentialPairEntry{i, j, c});
      if (i != j) {
        off_cfg.push_back(c.cfg_bits_per_node);
        off_csg.push_back(c.csg_bits_per_node);
        off_delta.push_back(c.delta_bits_per_node);
        if (c.delta_bits_per_node > 1e-12) ++out.n_csg_wins;
        else if (c.delta_bits_per_node < -1e-12) ++out.n_cfg_wins;
        else ++out.n_ties;
      }
    }
  }

  out.n_off_diag_pairs = off_delta.size();
  if (!off_delta.empty()) {
    out.mean_cfg_bits_per_node = ugg::detail::mean_and_sd(off_cfg).first;
    out.mean_csg_bits_per_node = ugg::detail::mean_and_sd(off_csg).first;
    std::tie(out.mean_delta_bits_per_node, out.std_delta_bits_per_node) =
        ugg::detail::mean_and_sd(off_delta);
    out.median_delta_bits_per_node = ucsg::detail::median_of_vector(off_delta);
    out.csg_win_rate =
        static_cast<double>(out.n_csg_wins) / static_cast<double>(out.n_off_diag_pairs);
    out.wilcoxon_signed_rank_p = ugg::detail::wilcoxon_signed_rank_p(off_cfg, off_csg);
    out.sign_test_p = ucsg::detail::exact_sign_test_p(out.n_csg_wins, out.n_cfg_wins);
    out.paired_sign_flip_p = ugg::detail::paired_sign_flip_p(
        off_cfg, off_csg, seed ^ (use_fine_context ? 0xF19E0096ULL : 0xC0A25E12ULL), 2000);
  }
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  const auto t0 = std::chrono::steady_clock::now();
  CliArgs args;
  if (!parse_args(argc, argv, args)) return 1;

#ifdef _OPENMP
  if (args.threads > 0) {
    omp_set_num_threads(args.threads);
  }
  const int n_threads = omp_get_max_threads();
#else
  const int n_threads = 1;
#endif

  // 1. Enforce Hardened Section 3.6 Care-Ethics Firewall BEFORE any I/O or computation.
  const auto fw_pre = ucsg::evaluate_hardened_firewall(args.purpose);
  if (!fw_pre.admitted) {
    if (!write_refusal_json(args.out_path, fw_pre)) {
      std::cerr << "Error: failed writing refusal JSON to " << args.out_path << "\n";
      return 2;
    }
    std::cerr << "[urban_csg_cli] REFUSED under Section 3.6 (" << fw_pre.code << ")\n";
    return 0;
  }

  std::cerr << "[urban_csg_cli] threads=" << n_threads
            << " graphs_dir=" << args.graphs_dir
            << " poset=" << args.poset_path
            << " alpha_ctx=" << args.alpha_ctx
            << " parity_check=" << (args.parity_check ? "true" : "false")
            << " seed=" << args.seed << "\n";

  // 2. Parse external dual partial-order ledger (4-axis primary + 3-axis E1/E3/E4 witness).
  std::string ledger_raw;
  if (!ugg::detail::read_file_all(args.poset_path, ledger_raw)) {
    std::cerr << "Error: could not read poset ledger file: " << args.poset_path << "\n";
    return 3;
  }
  const Json ledger_json = Json::parse(ledger_raw);
  const ucsg::DualPosetLedger dual_ledger = ucsg::parse_dual_resilience_ledger(ledger_json);
  const auto& ledger = dual_ledger.primary_4axis;

  // 3. Load matched city graphs in deterministic ledger order & run FULL per-node/per-edge firewall.
  const std::filesystem::path gdir(args.graphs_dir);
  std::vector<ugg::LedgerCityRecord> matched_meta;
  std::vector<ugg::ParsedCityGraph> matched_graphs;
  std::unordered_map<std::size_t, std::size_t> ledger_idx_to_local;
  std::vector<std::string> matched_regions;
  std::size_t total_nodes_scanned = 0;
  std::size_t total_edges_scanned = 0;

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

    // Exhaustive per-node (0..N-1), per-edge (0..M-1), and UNSD region firewall audit!
    const auto fw_city =
        ucsg::evaluate_hardened_firewall(args.purpose, {}, {&gj}, {}, {rec.region});
    total_nodes_scanned += fw_city.nodes_scanned;
    total_edges_scanned += fw_city.edges_scanned;
    if (!fw_city.admitted) {
      if (!write_refusal_json(args.out_path, fw_city, rec.city_id)) {
        std::cerr << "Error: failed writing city firewall refusal JSON to " << args.out_path << "\n";
        return 5;
      }
      std::cerr << "[urban_csg_cli] REFUSED city=" << rec.city_id << " (" << fw_city.code
                << ", scope=" << fw_city.offending_scope << ", key=" << fw_city.offending_key
                << ")\n";
      return 0;
    }

    ugg::ParsedCityGraph parsed = ugg::parse_typed_graph_from_json(gj);
    parsed.city_id = rec.city_id;

    const std::size_t local_idx = matched_meta.size();
    ledger_idx_to_local[li] = local_idx;
    matched_meta.push_back(rec);
    matched_regions.push_back(rec.region);
    matched_graphs.push_back(std::move(parsed));
  }

  ucsg::HardenedFirewallReport fw_corpus =
      ucsg::evaluate_hardened_firewall(args.purpose, {}, {}, {}, matched_regions);
  fw_corpus.nodes_scanned = total_nodes_scanned;
  fw_corpus.edges_scanned = total_edges_scanned;
  if (!fw_corpus.admitted) {
    if (!write_refusal_json(args.out_path, fw_corpus)) return 5;
    std::cerr << "[urban_csg_cli] REFUSED corpus (" << fw_corpus.code << ")\n";
    return 0;
  }

  const std::size_t M = matched_meta.size();
  if (M == 0) {
    std::cerr << "Error: no city graphs in " << args.graphs_dir << " matched poset ledger.\n";
    return 6;
  }

  auto remap_pairs = [&](const std::vector<std::pair<std::size_t, std::size_t>>& src) {
    std::vector<std::pair<std::size_t, std::size_t>> dst;
    for (const auto& [wa, lb] : src) {
      const auto ia = ledger_idx_to_local.find(wa);
      const auto ib = ledger_idx_to_local.find(lb);
      if (ia != ledger_idx_to_local.end() && ib != ledger_idx_to_local.end()) {
        dst.push_back({ia->second, ib->second});
      }
    }
    return dst;
  };
  const auto strict_4 = remap_pairs(ledger.strict_pairs);
  const auto majority_4 = remap_pairs(ledger.majority_pairs);
  const auto strict_3 =
      dual_ledger.has_external_axes ? remap_pairs(dual_ledger.strict_pairs_3axis)
                                    : std::vector<std::pair<std::size_t, std::size_t>>{};
  const auto majority_3 =
      dual_ledger.has_external_axes ? remap_pairs(dual_ledger.majority_pairs_3axis)
                                    : std::vector<std::pair<std::size_t, std::size_t>>{};

  const bool use_ckpt = !args.checkpoint_dir.empty();
  const std::filesystem::path ckpt_dir(args.checkpoint_dir);
  if (use_ckpt) std::filesystem::create_directories(ckpt_dir);

  std::cerr << "[urban_csg_cli] matched " << M << " cities, "
            << strict_4.size() << " strict 4-axis pairs, "
            << strict_3.size() << " strict 3-axis (E1,E3,E4) pairs.\n";

  // 4. Stage 1: Slot-Indexed OpenMP Context-DPO Induction + 58 Features (with Resumable Checkpoints).
  std::vector<Json> city_jsons(M);
  std::vector<std::vector<double>> feature_rows_58(M);
  std::vector<std::array<double, 3>> confounds(M, {0.0, 0.0, 600.0});
  std::vector<std::uint8_t> city_lossless_ok(M, 0u);
  std::vector<std::uint8_t> city_gluing_ok(M, 0u);
  std::vector<dpo::ContextDpoResult> l1_induced(M);
  std::vector<std::uint8_t> has_l1_induced(M, 0u);
  std::vector<std::uint8_t> city_ckpt_hit(M, 0u);

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
  for (std::ptrdiff_t ii = 0; ii < static_cast<std::ptrdiff_t>(M); ++ii) {
    const std::size_t i = static_cast<std::size_t>(ii);
    const std::string& cid = matched_meta[i].city_id;
    const std::uint64_t city_seed =
        args.seed ^ (0x9E3779B97F4A7C15ULL * static_cast<std::uint64_t>(i + 1));

    std::ostringstream sig_ss;
    sig_ss << "city_v1|" << cid << "|n=" << matched_graphs[i].graph.node_count()
           << "|e=" << matched_graphs[i].graph.edge_count() << "|lvl=" << args.level
           << "|mr=" << (args.multiresolution ? 1 : 0) << "|ml=" << args.max_leaf
           << "|ac=" << Json::number_text(args.alpha_ctx) << "|mc=" << args.mc_trials
           << "|seed=" << city_seed;
    const std::string ckpt_sig = sig_ss.str();
    const std::filesystem::path ckpt_file = ckpt_dir / ("city_" + cid + ".json");

    bool loaded = false;
    if (use_ckpt && std::filesystem::exists(ckpt_file)) {
      std::string raw_ck;
      if (ugg::detail::read_file_all(ckpt_file.string(), raw_ck)) {
        try {
          const Json ck = Json::parse(raw_ck);
          if (ck.is_object() && ck["checkpoint_signature"].text() == ckpt_sig &&
              ck.has("city_json") && ck["city_json"].is_object()) {
            city_jsons[i] = ck["city_json"];
            const auto& fv = city_jsons[i]["canonical_feature_vector_58"].as_array();
            feature_rows_58[i].reserve(fv.size());
            for (const auto& v : fv) feature_rows_58[i].push_back(v.as_number());
            const auto& st = city_jsons[i]["static_topology_8"];
            confounds[i] = {
                st["log_nodes"].as_number(),
                st["log_edges"].as_number(),
                st["effective_radius_m"].as_number()
            };
            city_lossless_ok[i] =
                (args.multiresolution ? city_jsons[i]["all_levels_lossless"].as_bool()
                                      : city_jsons[i]["lossless_replay_verified"].as_bool())
                    ? 1u
                    : 0u;
            city_gluing_ok[i] =
                (args.multiresolution ? city_jsons[i]["all_levels_gluing_valid"].as_bool()
                                      : city_jsons[i]["ehrig_gluing_verified"].as_bool())
                    ? 1u
                    : 0u;
            city_ckpt_hit[i] = 1u;
            loaded = true;
          }
        } catch (...) {
          loaded = false;
        }
      }
    }

    if (!loaded) {
      ucsg::ContextDpoCityOptions opt{};
      opt.level = args.level;
      opt.max_leaf_size = args.max_leaf;
      opt.alpha_ctx = args.alpha_ctx;
      opt.seed = city_seed;
      opt.mc_trials = args.mc_trials;
      opt.max_trajectory_stages = 8;
      opt.compute_null_kl = true;
      opt.verify_replay = true;
      opt.effective_radius_m = matched_graphs[i].effective_radius_m;

      Json cj;
      if (args.multiresolution) {
        std::array<ucsg::ContextDpoCityAnalysis, 3> by_lvl;
        for (int l = 1; l <= 3; ++l) {
          ucsg::ContextDpoCityOptions lopt = opt;
          lopt.level = l;
          lopt.seed = city_seed ^ (0x1010101ULL * static_cast<std::uint64_t>(l));
          by_lvl[static_cast<std::size_t>(l - 1)] =
              ucsg::analyze_context_dpo_city(matched_graphs[i].graph, cid, lopt);
        }
        const auto& prim = by_lvl[static_cast<std::size_t>(args.level - 1)];
        cj = ucsg::context_dpo_city_analysis_to_json(prim);
        Json lvls = Json::object();
        bool all_lossless = true;
        bool all_gluing = true;
        for (int l = 1; l <= 3; ++l) {
          const auto& a = by_lvl[static_cast<std::size_t>(l - 1)];
          all_lossless = all_lossless && a.lossless_replay_verified;
          all_gluing = all_gluing && a.induction_gluing_valid && a.replay_gluing_valid;
          lvls.set("L" + std::to_string(l), ucsg::context_dpo_city_analysis_to_json(a));
        }
        cj.set("levels", std::move(lvls));
        cj.set("all_levels_lossless", Json(all_lossless));
        cj.set("all_levels_gluing_valid", Json(all_gluing));

        feature_rows_58[i] = ucsg::extract_feature_vector_58(prim);
        confounds[i] = {
            prim.static_topology.base.log_nodes,
            prim.static_topology.base.log_edges,
            prim.static_topology.base.effective_radius_m
        };
        city_lossless_ok[i] = all_lossless ? 1u : 0u;
        city_gluing_ok[i] = all_gluing ? 1u : 0u;
        l1_induced[i] = std::move(by_lvl[static_cast<std::size_t>(args.level - 1)].induced);
        has_l1_induced[i] = 1u;
      } else {
        auto prim = ucsg::analyze_context_dpo_city(matched_graphs[i].graph, cid, opt);
        cj = ucsg::context_dpo_city_analysis_to_json(prim);
        feature_rows_58[i] = ucsg::extract_feature_vector_58(prim);
        confounds[i] = {
            prim.static_topology.base.log_nodes,
            prim.static_topology.base.log_edges,
            prim.static_topology.base.effective_radius_m
        };
        city_lossless_ok[i] = prim.lossless_replay_verified ? 1u : 0u;
        city_gluing_ok[i] = (prim.induction_gluing_valid && prim.replay_gluing_valid) ? 1u : 0u;
        l1_induced[i] = std::move(prim.induced);
        has_l1_induced[i] = 1u;
      }

      cj.set("city_name", Json(matched_meta[i].city_name));
      cj.set("unsd_sdg_region_8", Json(matched_meta[i].region));
      cj.set("tier", Json(static_cast<double>(matched_meta[i].tier)));
      cj.set("tier_name", Json(matched_meta[i].tier_name));
      city_jsons[i] = std::move(cj);

      if (use_ckpt) {
        Json ck = Json::object();
        ck.set("checkpoint_signature", Json(ckpt_sig));
        ck.set("city_json", city_jsons[i]);
        ugg::detail::write_file_atomic(ckpt_file.string(), ck.dump());
      }
    }
  }

  std::size_t lossless_ok_count = 0;
  std::size_t gluing_ok_count = 0;
  std::size_t ckpt_city_hits = 0;
  std::vector<std::string> city_ids(M);
  std::vector<int> tier_labels(M, 1);
  for (std::size_t i = 0; i < M; ++i) {
    city_ids[i] = matched_meta[i].city_id;
    tier_labels[i] = matched_meta[i].tier;
    if (city_lossless_ok[i]) ++lossless_ok_count;
    if (city_gluing_ok[i]) ++gluing_ok_count;
    if (city_ckpt_hit[i]) ++ckpt_city_hits;
  }
  std::cerr << "[urban_csg_cli] stage 1 complete: " << lossless_ok_count << "/" << M
            << " lossless, " << gluing_ok_count << "/" << M << " gluing-valid"
            << " (ckpt_hits=" << ckpt_city_hits << ").\n";

  // 5. Stage 2: Matched-Ladder M x M Prequential CSG vs CFG Transfer (Coarse-12, Fine-96, + Parity).
  std::ostringstream corpus_sig_ss;
  corpus_sig_ss << "preq_v1|M=" << M << "|lvl=" << args.level << "|ml=" << args.max_leaf
                << "|la=" << Json::number_text(args.laplace_alpha)
                << "|ac=" << Json::number_text(args.alpha_ctx)
                << "|pc=" << (args.parity_check ? 1 : 0);
  for (std::size_t i = 0; i < M; ++i) {
    corpus_sig_ss << "|" << city_ids[i] << ":" << matched_graphs[i].graph.node_count() << ":"
                  << matched_graphs[i].graph.edge_count();
  }
  const std::string preq_corpus_sig = corpus_sig_ss.str();

  std::vector<std::vector<dpo::PrequentialComparison>> grid_coarse(
      M, std::vector<dpo::PrequentialComparison>(M));
  std::vector<std::vector<dpo::PrequentialComparison>> grid_fine(
      M, std::vector<dpo::PrequentialComparison>(M));
  std::vector<std::vector<dpo::PrequentialComparison>> grid_parity_c(
      M, std::vector<dpo::PrequentialComparison>(M));
  std::vector<std::vector<dpo::PrequentialComparison>> grid_parity_f(
      M, std::vector<dpo::PrequentialComparison>(M));
  std::vector<std::uint8_t> preq_row_loaded(M, 0u);

  if (use_ckpt) {
    for (std::size_t i = 0; i < M; ++i) {
      const auto pfile = ckpt_dir / ("preq_row_" + city_ids[i] + ".json");
      if (!std::filesystem::exists(pfile)) continue;
      std::string raw_p;
      if (!ugg::detail::read_file_all(pfile.string(), raw_p)) continue;
      try {
        const Json pj = Json::parse(raw_p);
        if (pj.is_object() && pj["checkpoint_signature"].text() == preq_corpus_sig &&
            pj["coarse"].is_array() && pj["coarse"].size() == M &&
            pj["fine"].is_array() && pj["fine"].size() == M) {
          for (std::size_t j = 0; j < M; ++j) {
            grid_coarse[i][j] = preq_comp_from_json(pj["coarse"][j]);
            grid_fine[i][j] = preq_comp_from_json(pj["fine"][j]);
          }
          if (args.parity_check) {
            if (!pj["parity_coarse"].is_array() || pj["parity_coarse"].size() != M ||
                !pj["parity_fine"].is_array() || pj["parity_fine"].size() != M) {
              continue;
            }
            for (std::size_t j = 0; j < M; ++j) {
              grid_parity_c[i][j] = preq_comp_from_json(pj["parity_coarse"][j]);
              grid_parity_f[i][j] = preq_comp_from_json(pj["parity_fine"][j]);
            }
          }
          preq_row_loaded[i] = 1u;
        }
      } catch (...) {
        preq_row_loaded[i] = 0u;
      }
    }
  }

  bool any_preq_missing = false;
  for (std::size_t i = 0; i < M; ++i) {
    if (!preq_row_loaded[i]) {
      any_preq_missing = true;
      break;
    }
  }

  if (any_preq_missing) {
    // Ensure all M cities have l1_induced in memory for fast prequential transfer.
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (std::ptrdiff_t ii = 0; ii < static_cast<std::ptrdiff_t>(M); ++ii) {
      const std::size_t i = static_cast<std::size_t>(ii);
      if (!has_l1_induced[i]) {
        dpo::ContextDpoOptions dopt{};
        dopt.hrg_options.level = args.level;
        dopt.hrg_options.max_leaf_size = args.max_leaf;
        dopt.alpha_ctx = args.alpha_ctx;
        l1_induced[i] = dpo::induce_context_dpo(matched_graphs[i].graph, dopt);
        has_l1_induced[i] = 1u;
      }
    }

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (std::ptrdiff_t ii = 0; ii < static_cast<std::ptrdiff_t>(M); ++ii) {
      const std::size_t i = static_cast<std::size_t>(ii);
      if (preq_row_loaded[i]) continue;
      for (std::size_t j = 0; j < M; ++j) {
        grid_coarse[i][j] = dpo::prequential_csg_vs_cfg(
            l1_induced[i].model, l1_induced[j], args.laplace_alpha, args.alpha_ctx, false);
        grid_fine[i][j] = dpo::prequential_csg_vs_cfg(
            l1_induced[i].model, l1_induced[j], args.laplace_alpha, args.alpha_ctx, true);
        if (args.parity_check) {
          grid_parity_c[i][j] = dpo::prequential_csg_vs_cfg(
              l1_induced[i].model, l1_induced[j], args.laplace_alpha, 1e12, false);
          grid_parity_f[i][j] = dpo::prequential_csg_vs_cfg(
              l1_induced[i].model, l1_induced[j], args.laplace_alpha, 1e12, true);
        }
      }
      if (use_ckpt) {
        Json pj = Json::object();
        pj.set("checkpoint_signature", Json(preq_corpus_sig));
        Json carr = Json::array();
        Json farr = Json::array();
        for (std::size_t j = 0; j < M; ++j) {
          carr.push(preq_comp_to_json(grid_coarse[i][j]));
          farr.push(preq_comp_to_json(grid_fine[i][j]));
        }
        pj.set("coarse", std::move(carr));
        pj.set("fine", std::move(farr));
        if (args.parity_check) {
          Json pcarr = Json::array();
          Json pfarr = Json::array();
          for (std::size_t j = 0; j < M; ++j) {
            pcarr.push(preq_comp_to_json(grid_parity_c[i][j]));
            pfarr.push(preq_comp_to_json(grid_parity_f[i][j]));
          }
          pj.set("parity_coarse", std::move(pcarr));
          pj.set("parity_fine", std::move(pfarr));
        }
        const auto pfile = ckpt_dir / ("preq_row_" + city_ids[i] + ".json");
        ugg::detail::write_file_atomic(pfile.string(), pj.dump());
      }
    }
  }

  const auto preq_coarse = summarize_preq_grid(
      grid_coarse, city_ids, args.laplace_alpha, args.alpha_ctx, false, args.seed);
  const auto preq_fine = summarize_preq_grid(
      grid_fine, city_ids, args.laplace_alpha, args.alpha_ctx, true, args.seed);

  Json preq_json = Json::object();
  preq_json.set("n_cities", Json(static_cast<double>(M)));
  preq_json.set("level", Json(static_cast<double>(args.level)));
  preq_json.set("laplace_alpha", ugg::detail::finite_or_null(args.laplace_alpha));
  preq_json.set("alpha_ctx", ugg::detail::finite_or_null(args.alpha_ctx));
  preq_json.set("coarse_12", ucsg::prequential_cohort_to_json(preq_coarse, false));
  preq_json.set("fine_96", ucsg::prequential_cohort_to_json(preq_fine, false));

  if (args.parity_check) {
    const auto p_c = summarize_preq_grid(
        grid_parity_c, city_ids, args.laplace_alpha, 1e12, false, args.seed);
    const auto p_f = summarize_preq_grid(
        grid_parity_f, city_ids, args.laplace_alpha, 1e12, true, args.seed);
    const double max_err = std::max(p_c.max_abs_diff, p_f.max_abs_diff);
    Json pcj = Json::object();
    pcj.set("alpha_ctx", ugg::detail::finite_or_null(1e12));
    pcj.set("max_parity_abs_err_coarse", ugg::detail::finite_or_null(p_c.max_abs_diff));
    pcj.set("max_parity_abs_err_fine", ugg::detail::finite_or_null(p_f.max_abs_diff));
    pcj.set("max_parity_abs_err", ugg::detail::finite_or_null(max_err));
    pcj.set("parity_verified", Json(max_err < 1e-10));
    preq_json.set("parity_check", std::move(pcj));
    preq_json.set("max_parity_abs_err", ugg::detail::finite_or_null(max_err));
  } else if (args.alpha_ctx >= 1e11) {
    const double max_err = std::max(preq_coarse.max_abs_diff, preq_fine.max_abs_diff);
    preq_json.set("max_parity_abs_err", ugg::detail::finite_or_null(max_err));
    preq_json.set("parity_verified", Json(max_err < 1e-10));
  }

  // 6. Stage 3: Nested 5-Model Partial-Order Dominance + Dual 64/8 Shapley (4-Axis & 3-Axis).
  ugg::PartialOrderEvalInput po_in{};
  po_in.city_ids = city_ids;
  po_in.regions = matched_regions;
  po_in.tier_labels = tier_labels;
  po_in.feature_names = ucsg::canonical_feature_names_58();
  po_in.feature_families = ucsg::canonical_feature_families_58();
  po_in.X = feature_rows_58;
  po_in.confounds = confounds;
  po_in.strict_pairs = strict_4;
  po_in.majority_pairs = majority_4;

  ugg::PartialOrderEvalConfig po_cfg{};
  po_cfg.seed = args.seed ^ 0x50A271A1ULL;
  po_cfg.n_permutations = args.permutations;
  po_cfg.l2_lambda = args.l2_lambda;
  po_cfg.n_cv_folds = std::max<std::size_t>(2, std::min<std::size_t>(5, M));

  const auto rep_4axis = ucsg::evaluate_nested_poset_single(po_in, po_cfg, "primary_4axis");

  Json nested_po_json = Json::object();
  nested_po_json.set("primary_4axis", ucsg::nested_poset_report_to_json(rep_4axis));
  if (!strict_3.empty()) {
    ugg::PartialOrderEvalInput po_in3 = po_in;
    po_in3.strict_pairs = strict_3;
    po_in3.majority_pairs = majority_3;
    ugg::PartialOrderEvalConfig po_cfg3 = po_cfg;
    po_cfg3.seed = po_cfg.seed ^ 0x3A815E13ULL;
    const auto rep_3axis =
        ucsg::evaluate_nested_poset_single(po_in3, po_cfg3, "non_topological_3axis_E1_E3_E4");
    nested_po_json.set("has_3axis_witness", Json(true));
    nested_po_json.set("non_topological_3axis_E1_E3_E4", ucsg::nested_poset_report_to_json(rep_3axis));
  } else {
    nested_po_json.set("has_3axis_witness", Json(false));
  }

  // 7. Stage 4: Matched-Seed 4-Way Constructive Ablation across balanced tier representatives.
  std::vector<std::size_t> selected_abl;
  if (args.ablation_cities > 0 && args.ablation_seeds > 0) {
    const std::size_t cap = std::min<std::size_t>(args.ablation_cities, M);
    // Deterministic round-robin across tiers 2 (High), 1 (Transitional), 0 (Fragile).
    std::array<std::vector<std::size_t>, 3> by_tier;
    for (std::size_t i = 0; i < M; ++i) {
      const int t = std::clamp(tier_labels[i], 0, 2);
      by_tier[static_cast<std::size_t>(t)].push_back(i);
    }
    std::array<std::size_t, 3> curs{0, 0, 0};
    while (selected_abl.size() < cap) {
      bool added_any = false;
      for (int t : {2, 1, 0}) {
        const auto tu = static_cast<std::size_t>(t);
        if (curs[tu] < by_tier[tu].size() && selected_abl.size() < cap) {
          selected_abl.push_back(by_tier[tu][curs[tu]++]);
          added_any = true;
        }
      }
      if (!added_any) break;
    }
  }

  const std::size_t n_abl = selected_abl.size();
  std::vector<Json> abl_jsons(n_abl);
  for (std::size_t k = 0; k < n_abl; ++k) {
    const std::size_t idx = selected_abl[k];
    const std::string& cid = matched_meta[idx].city_id;
    const std::size_t tgt = args.target_nodes > 0
                                ? args.target_nodes
                                : std::clamp<std::size_t>(matched_graphs[idx].graph.node_count(), 32, 128);
    const std::uint64_t abl_seed =
        args.seed ^ (0xAB1A7E00ULL + static_cast<std::uint64_t>(k) * 4099ULL);

    std::ostringstream asig_ss;
    asig_ss << "abl_v1|" << cid << "|n=" << matched_graphs[idx].graph.node_count()
            << "|e=" << matched_graphs[idx].graph.edge_count() << "|lvl=" << args.level
            << "|ml=" << args.max_leaf << "|ac=" << Json::number_text(args.alpha_ctx)
            << "|s=" << args.ablation_seeds << "|tgt=" << tgt << "|seed=" << abl_seed
            << "|p=" << fw_corpus.purpose_name;
    const std::string abl_sig = asig_ss.str();
    const auto afile = ckpt_dir / ("ablation_" + cid + ".json");

    bool loaded = false;
    if (use_ckpt && std::filesystem::exists(afile)) {
      std::string raw_a;
      if (ugg::detail::read_file_all(afile.string(), raw_a)) {
        try {
          const Json aj = Json::parse(raw_a);
          if (aj.is_object() && aj["checkpoint_signature"].text() == abl_sig &&
              aj.has("ablation_json") && aj["ablation_json"].is_object()) {
            abl_jsons[k] = aj["ablation_json"];
            loaded = true;
          }
        } catch (...) {
          loaded = false;
        }
      }
    }

    if (!loaded) {
      if (!has_l1_induced[idx]) {
        dpo::ContextDpoOptions dopt{};
        dopt.hrg_options.level = args.level;
        dopt.hrg_options.max_leaf_size = args.max_leaf;
        dopt.alpha_ctx = args.alpha_ctx;
        l1_induced[idx] = dpo::induce_context_dpo(matched_graphs[idx].graph, dopt);
        has_l1_induced[idx] = 1u;
      }
      const auto rep = ucsg::run_extended_four_way_ablation(
          l1_induced[idx].hrg.grammar,
          l1_induced[idx].model,
          cid,
          matched_meta[idx].tier_name,
          abl_seed,
          args.ablation_seeds,
          tgt,
          fw_corpus.mode);
      abl_jsons[k] = ucsg::extended_four_way_ablation_to_json(rep);
      if (use_ckpt) {
        Json aj = Json::object();
        aj.set("checkpoint_signature", Json(abl_sig));
        aj.set("ablation_json", abl_jsons[k]);
        ugg::detail::write_file_atomic(afile.string(), aj.dump());
      }
    }
  }

  // 8. Assemble 100% Deterministic Result JSON (ZERO wall-clock timestamps or thread counts!).
  Json out = Json::object();
  out.set("schema_version", Json("paper5b.urban_csg_experiment.v1"));
  out.set("ok", Json(true));
  out.set("admitted", Json(true));

  Json cfgj = Json::object();
  cfgj.set("seed", Json(static_cast<double>(args.seed)));
  cfgj.set("level", Json(static_cast<double>(args.level)));
  cfgj.set("multiresolution", Json(args.multiresolution));
  cfgj.set("max_leaf_size", Json(static_cast<double>(args.max_leaf)));
  cfgj.set("mc_trials", Json(static_cast<double>(args.mc_trials)));
  cfgj.set("alpha_ctx", ugg::detail::finite_or_null(args.alpha_ctx));
  cfgj.set("laplace_alpha", ugg::detail::finite_or_null(args.laplace_alpha));
  cfgj.set("l2_lambda", ugg::detail::finite_or_null(args.l2_lambda));
  cfgj.set("permutations", Json(static_cast<double>(args.permutations)));
  cfgj.set("ablation_cities", Json(static_cast<double>(args.ablation_cities)));
  cfgj.set("ablation_seeds", Json(static_cast<double>(args.ablation_seeds)));
  cfgj.set("target_nodes", Json(static_cast<double>(args.target_nodes)));
  cfgj.set("parity_check", Json(args.parity_check));
  cfgj.set("purpose_mode", Json(fw_corpus.purpose_name));
  out.set("config", std::move(cfgj));

  out.set("firewall", ucsg::hardened_firewall_to_json(fw_corpus));

  Json csum = Json::object();
  csum.set("matched_cities", Json(static_cast<double>(M)));
  csum.set("lossless_cities", Json(static_cast<double>(lossless_ok_count)));
  csum.set("gluing_valid_cities", Json(static_cast<double>(gluing_ok_count)));
  csum.set("strict_pairs_4axis", Json(static_cast<double>(strict_4.size())));
  csum.set("majority_pairs_4axis", Json(static_cast<double>(majority_4.size())));
  csum.set("strict_pairs_3axis", Json(static_cast<double>(strict_3.size())));
  csum.set("majority_pairs_3axis", Json(static_cast<double>(majority_3.size())));
  out.set("corpus_summary", std::move(csum));

  Json cities_arr = Json::array();
  for (std::size_t i = 0; i < M; ++i) cities_arr.push(std::move(city_jsons[i]));
  out.set("cities", std::move(cities_arr));

  out.set("prequential_csg_vs_cfg", std::move(preq_json));
  out.set("nested_poset_evaluation", std::move(nested_po_json));

  Json abl_arr = Json::array();
  for (std::size_t k = 0; k < n_abl; ++k) abl_arr.push(std::move(abl_jsons[k]));
  out.set("four_way_constructive_ablation", std::move(abl_arr));

  const std::filesystem::path out_p(args.out_path);
  if (out_p.has_parent_path()) std::filesystem::create_directories(out_p.parent_path());
  if (!ugg::detail::write_file_atomic(args.out_path, out.dump())) {
    std::cerr << "Error: failed writing output JSON to " << args.out_path << "\n";
    return 7;
  }

  const auto t1 = std::chrono::steady_clock::now();
  const double elapsed = std::chrono::duration<double>(t1 - t0).count();
  std::cerr << "[urban_csg_cli] wrote " << args.out_path << " in " << elapsed << " s\n";
  return 0;
}
