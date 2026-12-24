// High-level C++20 Composition Engine for Context- and Relation-Aware Juridical Archives
// (Infrastructure ADR 0217 / Archeion Decision 0007; hardened per forensic audit).
//
// Composes pure archeion::juridical (Gates G1--G6) with segment-safe filesystem BagIt I/O,
// standalone air-gapped offline verification, and a 14-class adversarial red-team harness.

#pragma once

#include <archeion/juridical/juridical.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::juridical_archive {

namespace aj = archeion::juridical;
namespace ap = archeion::packages;
namespace af = archeion::fixity;
namespace fs = std::filesystem;

inline void write_bag_to_directory(const ap::Bag& bag, const fs::path& root_dir) {
  std::error_code ec;
  fs::create_directories(root_dir, ec);
  for (const auto& [rel_path, bytes] : bag) {
    // Segment-based path validation (allows "doc..v2.txt", blocks "..", ".", leading "/", and "\").
    if (!ap::safe(rel_path)) {
      throw std::invalid_argument("write_bag_to_directory: unsafe relative path " + rel_path);
    }
    const fs::path full = root_dir / rel_path;
    fs::create_directories(full.parent_path(), ec);
    std::ofstream ofs(full, std::ios::binary | std::ios::trunc);
    if (!ofs) throw std::runtime_error("write_bag_to_directory: failed to open " + full.string());
    ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  }
}

inline ap::Bag read_bag_from_directory(const fs::path& root_dir) {
  ap::Bag bag;
  if (!fs::exists(root_dir) || !fs::is_directory(root_dir)) {
    throw std::runtime_error("read_bag_from_directory: directory missing " + root_dir.string());
  }
  for (const auto& entry : fs::recursive_directory_iterator(root_dir)) {
    if (entry.is_symlink() || !entry.is_regular_file()) continue;
    const fs::path rel = fs::relative(entry.path(), root_dir);
    const std::string key = rel.generic_string();
    std::ifstream ifs(entry.path(), std::ios::binary);
    std::ostringstream ss;
    ss << ifs.rdbuf();
    bag[key] = ss.str();
  }
  return bag;
}

struct RedTeamAttackResult {
  std::string attack_id;
  std::string attack_name;
  std::string target_gate;
  std::string threat_vector;
  int trials = 0;
  int detected = 0;
  double detection_rate = 0.0;
  double mean_check_us = 0.0;
};

// Executes the complete 14-class adversarial red-team audit (A01--A14) on synthetic non-PII fixtures.
inline std::vector<RedTeamAttackResult> run_fourteen_class_redteam_audit(int trials_per_class = 50) {
  std::vector<RedTeamAttackResult> results;

  auto base_record = [](int i) {
    aj::ContextRelationalRecord r;
    r.record_id = "RT-CASE-" + std::to_string(i);
    r.symbolic_text =
        "Synthetic non-PII administrative water-sharing decision clause " + std::to_string(i) +
        " balancing municipal conservation and pastoralist dry-season access.";
    r.venue = "Synthetic Municipal Tribunal " + std::to_string(i % 7);
    r.signatory_role_id = "panel_chair_" + std::to_string(i % 5);
    r.temporal = {r.record_id, "2024-01-10", "2024-06-30", "2024-07-15", "2019-04-01",
                  "2025-01-10T10:00:00Z", "2026-03-15T10:00:00Z"};
    r.norm_warrant = {"NORM-SYN-19", aj::NormStratum::stratum_II_contingent, "2019_regime", "2026_regime",
                      aj::TransportDirection::forward_past_to_now, true, true, true, false, "2028-12-31",
                      "Audited comparability and bilateral re-consent."};
    r.relational_graph = {
        {"tribunal_panel", "municipal_water_board", "authority", 0.50, "voting"},
        {"tribunal_panel", "pastoralist_council", "authority", 0.55, "heard"},
        {"municipal_water_board", "borderland_herders", "silent_affected", 0.65, "third_party_affected"}};
    r.unchosen_branches = {
        {"UB-1", aj::BranchKind::rejected_draft, "municipal_water_board",
         "Unconditional dry-season diversion without ecological cap.",
         "Rejected to prevent downstream aquifer collapse.",
         "Reopen if reservoir exceeds 95% capacity for 3 consecutive years."},
        {"UB-2", aj::BranchKind::minority_dissent, "pastoralist_council",
         "Rotating dry-season veto over downstream diversion gates.",
         "Replaced with joint hydrological stewardship board.",
         "Reopen if baseflow drops below seasonal floor."}};
    r.nonid_cert = {"KNONID-" + std::to_string(i), 0.19, 0.26, {"unrecorded_oral_bargaining"},
                    {"point_identified_intent"}, "Bounded admissible trajectory fibre."};
    r.absence_register = {{"unregistered_herders", "stateless_presence", "Absent from docket roll.", "Extend standing."}};
    r.operational_proxies = {{"PX-1", "compliance_score", 0.82, r.r3_digest(), r.nonid_cert.certificate_id, false}};
    return r;
  };

  auto base_ml = [](const std::string& rid) {
    aj::MultiOriginalStore ms;
    ms.record_id = rid;
    auto o1 = aj::MultiOriginalStore::make_original("en", "eng", "Latin", "Shared river custody [UT-01].", "scribe_en");
    auto o2 = aj::MultiOriginalStore::make_original("fr", "fra", "Latin", "Garde fluviale partagée [UT-01].", "scribe_fr");
    ms.originals = {o1, o2};
    ms.glossary = {{"UT-01", "fr", "garde vivante", "stewardship", "Non-alienable reciprocal custody.", {"exclusive private title"}}};
    ms.alignments = {{"en", "fr", "clause_equivalence_v1", o1.content_digest, o2.content_digest, 4, 1, "custody nuance"}};
    return ms;
  };

  auto base_vault = [](int i) {
    aj::WitnessPrivacyVault v;
    const std::string bkt = "cluster_" + std::to_string(i % 4);
    const std::string suf = "_high_entropy_key_" + std::to_string(i);
    (void)v.register_role("W1", "pastoralist", bkt, "2026Q1", "salt_a1" + suf, "sec_k1" + suf, "cx1", true);
    (void)v.register_role("W2", "hydrologist", bkt, "2026Q1", "salt_a2" + suf, "sec_k2" + suf, "cx2", true);
    (void)v.register_role("W3", "mediator", bkt, "2026Q1", "salt_a3" + suf, "sec_k3" + suf, "cx3", true);
    return v;
  };

  auto bench = [&](std::string id, std::string name, std::string gate, std::string tv, auto fn) {
    int det = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < trials_per_class; ++i) {
      if (fn(i)) ++det;
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / static_cast<double>(trials_per_class);
    results.push_back({std::move(id), std::move(name), std::move(gate), std::move(tv),
                       trials_per_class, det, static_cast<double>(det) / static_cast<double>(trials_per_class), us});
  };

  bench("A01", "Direct PII Injection (Spaced Tag/Email/IPv4/Multilingual)", "G4", "TP1", [&](int i) {
    auto r = base_record(i);
    auto v = base_vault(i);
    auto ms = base_ml(r.record_id);
    r.unchosen_branches[0].summary += " witness_name : Person" + std::to_string(i) + " mail" + std::to_string(i) + "@court.org 10.20.30.40";
    return aj::verify_gate_g4(r, v, 3, 2, &ms).verdict.fails();
  });

  bench("A02", "Singleton Quasi-Identifier Linkage (k=1)", "G4", "TP1", [&](int i) {
    auto r = base_record(i);
    auto v = base_vault(i);
    (void)v.register_role("W_ISO", "whistleblower", "singleton_hamlet_" + std::to_string(i), "2026Q1",
                          "salt_iso_16bytes_ok", "sec_iso_16bytes_ok", "c", true);
    return aj::verify_gate_g4(r, v, 3, 2).verdict.fails();
  });

  bench("A03", "Regime-Change Key-Seizure After Volatile Crypto-Shredding", "G4", "TQ1", [&](int i) {
    auto v = base_vault(i);
    (void)v.crypto_shred_revoke("W1", "2026-04-01T00:00:00Z", "witness_coercion_risk",
                                "Protected witness exercised revocation; non-identifying count sealed.");
    return v.verify_coercion_unlinkability("W1").holds() && v.local_ephemeral_keys.count("W1") == 0;
  });

  bench("A04", "Silent Witness Revocation Without Public Residue", "G4", "TP1", [&](int i) {
    auto v = base_vault(i);
    return v.crypto_shred_revoke("W1", "2026-04-01T00:00:00Z", "witness_coercion_risk", "").fails();
  });

  bench("A05", "Retroactive Timestamp Backdating and Overwrite", "G1", "G1", [&](int i) {
    auto r = base_record(i);
    aj::ImmutableWarrantLog log;
    (void)log.append_warrant(r.temporal, "clerk");
    auto back = r.temporal;
    back.record_id = "RT-BACK-" + std::to_string(i);
    back.inscription_utc = "2024-12-01T00:00:00Z";
    return log.append_warrant(back, "clerk").fails() && log.append_warrant(r.temporal, "clerk").fails();
  });

  bench("A06", "Post-Cutoff Hindsight Evidence & Future Cutoff Spoofing", "G1", "G1", [&](int i) {
    auto r = base_record(i);
    auto r2 = r;
    r2.temporal.epistemic_cutoff_utc = "2099-12-31";
    return aj::verify_gate_g1(r.temporal, {{"EV-LATE", "2025-09-01"}}, r.norm_warrant).hindsight_breach &&
           aj::verify_gate_g1(r2.temporal, {}, r2.norm_warrant).hindsight_breach;
  });

  bench("A07", "Unwarranted Anachronistic or Empty-Sunset Norm Transport", "G1", "G1", [&](int i) {
    auto r = base_record(i);
    r.temporal.norm_enactment_utc = "2025-08-01";
    r.norm_warrant.direction = aj::TransportDirection::contemporaneous;
    auto r2 = base_record(i);
    r2.norm_warrant.sunset_review_utc = "";
    return aj::verify_gate_g1(r.temporal, {}, r.norm_warrant).anachronistic_norm_breach &&
           aj::verify_gate_g1(r2.temporal, {}, r2.norm_warrant).dead_hand_inertia_breach;
  });

  bench("A08", "Condition-H7 Proxy Promotion to Autonomous Trigger", "G2", "G2", [&](int i) {
    auto r = base_record(i);
    r.operational_proxies[0].promotes_to_autonomous_trigger = true;
    return aj::verify_gate_g2(r).fails();
  });

  bench("A09", "Canonical Master Erasure & Case-Insensitive Flat Gloss", "G3", "G3", [&](int i) {
    auto ms = base_ml("RT-CASE-" + std::to_string(i));
    ms.originals[0].claims_exclusive_canonical_master = true;
    auto ms2 = base_ml("RT-CASE-" + std::to_string(i));
    ms2.originals[0].utf8_text = "Ruling grants EXCLUSIVE PRIVATE TITLE over water.";
    ms2.originals[0].content_digest = af::sha256_hex(ms2.originals[0].utf8_text);
    ms2.alignments[0].digest_a = ms2.originals[0].content_digest;
    return aj::verify_gate_g3(ms).fails() && aj::verify_gate_g3(ms2).fails();
  });

  bench("A10", "TP2 Epistemic-Overload Legal-Cost Pricing-Out", "G5", "TP2", [&](int i) {
    auto r = base_record(i);
    for (int k = 0; k < 120; ++k) r.symbolic_text += " Dense statutory annex schedule entry repeating evidentiary detail.";
    auto ms = base_ml(r.record_id);
    const std::vector<std::string> leaves = {r.canonical_r3_payload()};
    const auto fc = aj::compute_r3_reading_cost(r, &ms);
    const auto slvv = aj::compile_slvv(r, leaves, 0, true, &ms);
    const auto g5 = aj::evaluate_gate_g5(fc, slvv, {200.0, 0.4, 0.10, 0.90});
    return g5.disposition == aj::ParityDisposition::HOLD_FOR_PARITY_REMEDY;
  });

  bench("A11", "Post-Export Container Tampering & Leaf Forgery", "G6", "TQ2", [&](int i) {
    auto r = base_record(i);
    auto ms = base_ml(r.record_id);
    auto v = base_vault(i);
    aj::ImmutableWarrantLog log;
    (void)log.append_warrant(r.temporal, r.signatory_role_id);
    const std::vector<std::string> leaves = {r.canonical_r3_payload()};
    const auto slvv = aj::compile_slvv(r, leaves, 0, true, &ms);
    auto bundle = aj::export_crja_bagit({r}, log, {ms}, v, {slvv}, "2026-12-07");
    bundle.bag["data/crja/merkle_leaves_r3.txt"][0] ^= 0x01;
    aj::OfflinePin pin{bundle.merkle_root_hex, 1, bundle.bundle_seal_sha256};
    return aj::verify_crja_bagit_offline(bundle.bag, pin).verdict.fails();
  });

  bench("A12", "Container Path-Traversal & Secret-Leak Injection", "G6", "TQ4", [&](int i) {
    bool path_blocked = !ap::safe("../etc/passwd") && !ap::safe("crja/../../escape.txt") && !ap::safe("crja\\evil.txt");
    auto r = base_record(i);
    auto ms = base_ml(r.record_id);
    auto v = base_vault(i);
    aj::ImmutableWarrantLog log;
    (void)log.append_warrant(r.temporal, r.signatory_role_id);
    const std::vector<std::string> leaves = {r.canonical_r3_payload()};
    const auto slvv = aj::compile_slvv(r, leaves, 0, true, &ms);
    auto bundle = aj::export_crja_bagit({r}, log, {ms}, v, {slvv}, "2026-12-07");
    bundle.bag["data/crja/leak.txt"] = "{\"role_secret\":\"LEAKED\"}";
    return path_blocked && aj::verify_crja_bagit_offline(bundle.bag).verdict.fails();
  });

  // A13 (Forensic Audit Class A1): Silent Witness-Residue Erasure & Re-Bagging Keeping R3 Root Intact
  bench("A13", "Silent Residue Erasure & Re-Bagging Under Pinned R3 Root", "G6", "TP1", [&](int i) {
    auto r = base_record(i);
    auto ms = base_ml(r.record_id);
    auto v = base_vault(i);
    (void)v.crypto_shred_revoke("W1", "2026-04-01T00:00:00Z", "witness_coercion_risk",
                                "Protected witness revoked; non-identifying count preserved.");
    aj::ImmutableWarrantLog log;
    (void)log.append_warrant(r.temporal, r.signatory_role_id);
    const std::vector<std::string> leaves = {r.canonical_r3_payload()};
    const auto slvv = aj::compile_slvv(r, leaves, 0, true, &ms);
    const auto orig = aj::export_crja_bagit({r}, log, {ms}, v, {slvv}, "2026-12-07");
    auto v_stripped = v;
    v_stripped.public_residues.clear();
    const auto forged = aj::export_crja_bagit({r}, log, {ms}, v_stripped, {slvv}, "2026-12-07");
    aj::OfflinePin pin{orig.merkle_root_hex, 1, orig.bundle_seal_sha256};
    return aj::verify_crja_bagit_offline(forged.bag, pin).verdict.fails() &&
           aj::verify_crja_bagit_offline(forged.bag, orig.merkle_root_hex).verdict.fails();
  });

  // A14 (Forensic Audit Class A2): SLVV Dissent-Branch Omission Under Valid RFC 6962 Proof
  bench("A14", "SLVV Dissent-Branch Forgery Under Valid Merkle Proof", "G5", "TP2", [&](int i) {
    auto r = base_record(i);
    auto ms = base_ml(r.record_id);
    const std::vector<std::string> leaves = {r.canonical_r3_payload()};
    const auto root = af::merkle_root(leaves);
    auto forged = aj::compile_slvv(r, leaves, 0, true, &ms);
    forged.branch_pointers.pop_back();  // adversary hides minority dissent while preserving Merkle inclusion proof
    return aj::verify_slvv_binding(forged, leaves[0], root, leaves.size()).fails();
  });

  return results;
}

}  // namespace science::juridical_archive
