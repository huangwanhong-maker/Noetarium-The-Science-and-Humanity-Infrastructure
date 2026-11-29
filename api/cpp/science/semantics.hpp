// Semantic verification and space-agnostic reasoning for the Noetarium API (ADR 0185).
//
// Composes kategoria (factorization, sheaves, procedural, spaces, lean), apodeixis (lean, interpretation),
// and hermeneia (kernel, spaces, meta, reasoner, lean_bridge) behind one JSON request/response interface:
//
//   factorization     verify recoverability/sufficiency q = d ∘ e and emit a visualization view + optional Lean source
//   update_square     verify update commutation q ∘ T = T̄ ∘ q, relational soundness, trajectory realisability + Lean source
//   stable_refinement compute universal coarsest stable refinement quotient H/~ and shortest separating paths
//   joint_archive     build realisable common-witness joint archive eliminating spurious cross-combinations
//   cech_h1           verify abelian Čech H¹ coboundary vs holonomy obstruction + visualization view
//   procedural_order  verify procedural path commutativity/noncommutativity + visualization view
//   export_package    export a 7-component InterpretationPackage + sequent goal to Lean 4 (with #print axioms)
//   audit_lean        parse Lean 4 kernel output into an audited Verdict + FeedbackReport

#pragma once

#include "json.hpp"

#include <apodeixis/lean/certificate.hpp>
#include <apodeixis/lean/export.hpp>
#include <hermeneia/lean_bridge/bridge.hpp>
#include <hermeneia/meta/tree.hpp>
#include <hermeneia/reasoner/framework.hpp>
#include <kategoria/factorization/factorization.hpp>
#include <kategoria/lean/export.hpp>
#include <kategoria/procedural/paths.hpp>
#include <kategoria/sheaves/sheaf.hpp>
#include <kategoria/spaces/semantic_space.hpp>

#include <stdexcept>
#include <string>
#include <vector>

namespace science::semantics {

inline Json verdict_json(const apodeixis::kernel::Verdict& v) {
  Json ev = Json::array();
  for (const auto& e : v.evidence) ev.push(Json::object({{"role", e.role}, {"value", e.value}}));
  return Json::object({
      {"status", std::string(apodeixis::kernel::word(v.status))},
      {"claim", v.claim},
      {"reason", v.reason},
      {"examined", static_cast<double>(v.examined)},
      {"evidence", std::move(ev)},
  });
}

inline Json verdict_json(const kategoria::kernel::Verdict& v) {
  return verdict_json(hermeneia::kernel::lift_verdict(v));
}

inline kategoria::factorization::FiniteSet parse_fset(const Json& j, std::string fallback_name) {
  kategoria::factorization::FiniteSet fs;
  fs.name = j["name"].text(fallback_name);
  if (j["elements"].is_array()) {
    for (const auto& el : j["elements"].as_array()) fs.elements.push_back(el.text());
  }
  return fs;
}

inline kategoria::factorization::FiniteMap parse_fmap(const Json& j, const kategoria::factorization::FiniteSet& dom,
                                                      const kategoria::factorization::FiniteSet& cod, std::string fallback_name) {
  kategoria::factorization::FiniteMap fm{j["name"].text(fallback_name), dom, cod, {}};
  if (j["image"].is_array()) {
    for (const auto& idx : j["image"].as_array()) fm.image.push_back(static_cast<kategoria::finite::Index>(idx.as_number()));
  }
  return fm;
}

inline Json answer(const Json& req) {
  const std::string op = req["op"].text("");

  if (op == "factorization") {
    const auto H = parse_fset(req["H"], "H");
    const auto S = parse_fset(req["S"], "S");
    const auto R = parse_fset(req["R"], "R");
    const auto e = parse_fmap(req["e"], H, S, "e");
    const auto q = parse_fmap(req["q"], H, R, "q");
    const auto res = kategoria::factorization::verify_recoverability(e, q);
    Json view = Json::object({
        {"type", "factorization"},
        {"title", req["title"].text("Feature Recoverability")},
        {"status", std::string(kategoria::kernel::word(res.verdict.status))},
        {"topLeft", H.name},
        {"bottomLeft", S.name},
        {"bottomRight", R.name},
        {"leftArrow", e.name},
        {"diagonalArrow", q.name},
        {"bottomArrow", "d"},
        {"reason", res.verdict.reason},
    });
    if (res.counterexample.has_value()) {
      const auto [h1, h2] = *res.counterexample;
      view.set("counterexample", Json::object({
          {"h1", H.label(h1)},
          {"h2", H.label(h2)},
          {"mergedAt", S.label(e.image[h1])},
          {"left", R.label(q.image[h1])},
          {"right", R.label(q.image[h2])},
      }));
    }
    Json out = Json::object({
        {"verdict", verdict_json(res.verdict)},
        {"view", std::move(view)},
    });
    if (req.has("lean_namespace")) {
      out.set("lean_source", kategoria::lean::export_factorization_obligation(req["lean_namespace"].text("Noetarium.API.Fact"), e, q));
    }
    return out;
  }

  if (op == "update_square") {
    const auto H = parse_fset(req["H"], "H");
    const auto R = parse_fset(req["R"], "R");
    const auto q = parse_fmap(req["q"], H, R, "q");
    const auto T = parse_fmap(req["T"], H, H, "T");
    const std::size_t max_steps = req.has("max_steps") ? static_cast<std::size_t>(req["max_steps"].as_number()) : 2;
    const auto upd = kategoria::factorization::verify_update_commutation(q, T, "T̄");
    const auto tmin = kategoria::factorization::minimal_relational_update(q, T, "T̄_min");
    const auto sound = kategoria::factorization::verify_relational_soundness(q, T, tmin);
    const auto traj = kategoria::factorization::check_trajectory_realizability(q, T, tmin, max_steps);

    Json view = Json::object({
        {"type", "update_square"},
        {"title", req["title"].text("Update Commutation")},
        {"status", std::string(kategoria::kernel::word(upd.verdict.status))},
        {"topLeft", H.name},
        {"topRight", H.name},
        {"bottomLeft", R.name},
        {"bottomRight", R.name},
        {"topArrow", T.name},
        {"leftArrow", q.name},
        {"rightArrow", q.name},
        {"bottomArrow", "T̄"},
        {"reason", upd.verdict.reason},
    });
    if (upd.counterexample.has_value()) {
      const auto [h1, h2] = *upd.counterexample;
      view.set("counterexample", Json::object({
          {"h1", H.label(h1)},
          {"h2", H.label(h2)},
          {"mergedAt", R.label(q.image[h1])},
          {"left", R.label(q.image[T.image[h1]])},
          {"right", R.label(q.image[T.image[h2]])},
      }));
    }
    if (!traj.spurious_trajectory.empty()) {
      Json sp = Json::array();
      for (auto idx : traj.spurious_trajectory) sp.push(R.label(idx));
      view.set("spurious", std::move(sp));
    }
    Json out = Json::object({
        {"update_verdict", verdict_json(upd.verdict)},
        {"relational_soundness", verdict_json(sound)},
        {"trajectory_verdict", verdict_json(traj.verdict)},
        {"view", std::move(view)},
    });
    if (req.has("lean_namespace")) {
      out.set("lean_source", kategoria::lean::export_update_square_obligation(req["lean_namespace"].text("Noetarium.API.Update"), q, T));
    }
    return out;
  }

  if (op == "stable_refinement") {
    const auto H = parse_fset(req["H"], "H");
    const auto B = parse_fset(req["B"], "B");
    const auto readout = parse_fmap(req["readout"], H, B, "b");
    std::vector<kategoria::factorization::FiniteMap> gens;
    if (req["generators"].is_array()) {
      for (const auto& gj : req["generators"].as_array()) {
        gens.push_back(parse_fmap(gj, H, H, "T"));
      }
    }
    const auto res = kategoria::factorization::coarsest_stable_refinement(H, gens, readout, req["quotient_name"].text("S_stable"));
    Json q_elems = Json::array();
    for (const auto& el : res.quotient_set.elements) q_elems.push(el);
    Json q_map = Json::array();
    for (auto idx : res.quotient_map.image) q_map.push(static_cast<double>(idx));
    Json out = Json::object({
        {"verdict", verdict_json(res.verdict)},
        {"classes", static_cast<double>(res.quotient_set.size())},
        {"initial_classes", static_cast<double>(res.initial_classes)},
        {"rounds", static_cast<double>(res.rounds)},
        {"quotient_elements", std::move(q_elems)},
        {"quotient_map", std::move(q_map)},
    });
    if (req.has("pair_a") && req.has("pair_b")) {
      const auto a = static_cast<kategoria::finite::Index>(req["pair_a"].as_number());
      const auto b = static_cast<kategoria::finite::Index>(req["pair_b"].as_number());
      const auto sep = res.separating_path(a, b, gens);
      if (sep.has_value()) {
        Json sp = Json::array();
        for (auto g : *sep) sp.push(gens[g].name);
        out.set("separating_path", std::move(sp));
      } else {
        out.set("separating_path", Json(nullptr));
      }
    }
    return out;
  }

  if (op == "joint_archive") {
    const auto S = parse_fset(req["S"], "S");
    const auto A = parse_fset(req["A"], "A");
    const auto B = parse_fset(req["B"], "B");
    const auto a = parse_fmap(req["a"], S, A, "a");
    const auto b = parse_fmap(req["b"], S, B, "b");
    const auto res = kategoria::factorization::build_joint_archive(a, b, req["archive_name"].text("Joint"));
    Json pairs = Json::array();
    for (std::size_t i = 0; i < res.pairs.size(); i++) {
      pairs.push(Json::object({
          {"left", A.label(res.pairs[i].first)},
          {"right", B.label(res.pairs[i].second)},
          {"witness", S.label(res.witnesses[i])},
      }));
    }
    return Json::object({
        {"verdict", verdict_json(res.verdict)},
        {"realisable", static_cast<double>(res.pairs.size())},
        {"cartesian", static_cast<double>(A.size() * B.size())},
        {"pairs", std::move(pairs)},
    });
  }

  if (op == "cech_h1") {
    kategoria::sheaves::CechCover cov;
    cov.name = req["name"].text("Cover");
    if (req["patches"].is_array()) {
      for (const auto& p : req["patches"].as_array()) cov.patches.push_back(p.text());
    }
    if (req["overlaps"].is_array()) {
      for (const auto& ov : req["overlaps"].as_array()) {
        cov.overlaps.push_back({static_cast<kategoria::finite::Index>(ov["from"].as_number()),
                                static_cast<kategoria::finite::Index>(ov["to"].as_number())});
      }
    }
    kategoria::sheaves::CechCocycle1 coc;
    coc.modulus = req.has("modulus") ? static_cast<std::int64_t>(req["modulus"].as_number()) : 0;
    if (req["values"].is_array()) {
      for (const auto& v : req["values"].as_array()) coc.values.push_back(static_cast<std::int64_t>(v.as_number()));
    }

    const auto res = kategoria::sheaves::check_cech_h1(cov, coc);
    Json patches_v = Json::array();
    for (const auto& p : cov.patches) patches_v.push(Json::object({{"name", p}}));
    Json overlaps_v = Json::array();
    for (std::size_t i = 0; i < cov.overlaps.size(); i++) {
      overlaps_v.push(Json::object({
          {"from", static_cast<double>(cov.overlaps[i].first)},
          {"to", static_cast<double>(cov.overlaps[i].second)},
          {"label", "c=" + std::to_string(coc.values[i])},
          {"obstructed", !res.is_coboundary && coc.values[i] != 0},
      }));
    }
    Json view = Json::object({
        {"type", "sheaf_gluing"},
        {"title", req["title"].text("Čech H¹ Obstruction")},
        {"status", std::string(kategoria::kernel::word(res.verdict.status))},
        {"obstructionKind", res.is_coboundary ? "glued" : "cech_h1"},
        {"holonomy", static_cast<double>(res.holonomy)},
        {"patches", std::move(patches_v)},
        {"overlaps", std::move(overlaps_v)},
        {"reason", res.verdict.reason},
    });
    return Json::object({
        {"verdict", verdict_json(res.verdict)},
        {"is_cocycle", res.is_cocycle},
        {"is_coboundary", res.is_coboundary},
        {"holonomy", static_cast<double>(res.holonomy)},
        {"view", std::move(view)},
    });
  }

  if (op == "procedural_order") {
    kategoria::procedural::EventQuiver Q;
    Q.name = req["name"].text("Procedure");
    if (req["states"].is_array()) {
      for (const auto& st : req["states"].as_array()) Q.states.push_back(st.text());
    }
    if (req["events"].is_array()) {
      for (const auto& ev : req["events"].as_array()) {
        Q.events.push_back({ev["name"].text("e"),
                            static_cast<kategoria::finite::Index>(ev["src"].as_number()),
                            static_cast<kategoria::finite::Index>(ev["tgt"].as_number())});
      }
    }
    kategoria::procedural::DeterministicSemantics I;
    I.name = req["interpreter"].text("I");
    if (req["carriers"].is_array()) {
      for (const auto& c : req["carriers"].as_array()) I.carriers.push_back(parse_fset(c, "X"));
    }
    if (req["transitions"].is_array()) {
      for (std::size_t i = 0; i < req["transitions"].as_array().size(); i++) {
        const auto& tr = req["transitions"][i];
        const auto src = Q.events[i].src, tgt = Q.events[i].tgt;
        I.transitions.push_back(parse_fmap(tr, I.carriers[src], I.carriers[tgt], Q.events[i].name));
      }
    }
    auto parse_path = [](const Json& pj, std::string fallback) {
      kategoria::procedural::Path p;
      p.name = pj["name"].text(fallback);
      p.src = static_cast<kategoria::finite::Index>(pj["src"].as_number());
      p.tgt = static_cast<kategoria::finite::Index>(pj["tgt"].as_number());
      if (pj["events"].is_array()) {
        for (const auto& e : pj["events"].as_array()) p.events.push_back(static_cast<kategoria::finite::Index>(e.as_number()));
      }
      return p;
    };
    const auto p1 = parse_path(req["pathA"], "p₁");
    const auto p2 = parse_path(req["pathB"], "p₂");
    const auto res = kategoria::procedural::check_paths_commute(Q, I, p1, p2);
    Json view = Json::object({
        {"type", "procedural_paths"},
        {"title", req["title"].text("Procedural Order")},
        {"status", std::string(kategoria::kernel::word(res.verdict.status))},
        {"startState", Q.state_label(p1.src)},
        {"endState", Q.state_label(p1.tgt)},
        {"pathA", p1.name},
        {"pathB", p2.name},
        {"reason", res.verdict.reason},
    });
    if (res.witness_input.has_value() && res.left_output.has_value() && res.right_output.has_value()) {
      view.set("witness", Json::object({
          {"input", I.carriers[p1.src].label(*res.witness_input)},
          {"outA", I.carriers[p1.tgt].label(*res.left_output)},
          {"outB", I.carriers[p2.tgt].label(*res.right_output)},
      }));
    }
    return Json::object({
        {"verdict", verdict_json(res.verdict)},
        {"view", std::move(view)},
    });
  }

  if (op == "export_package") {
    hermeneia::kernel::InterpretationPackage pkg;
    pkg.package_id = req["package_id"].text("pkg");
    pkg.space_id = req["space_id"].text("nonmetric_space");
    pkg.candidate_reading = req["candidate_reading"].text("reading");
    pkg.provenance.interpreter_id = req["interpreter_id"].text("interpreter");
    const std::string grade_s = req["grade"].text("B");
    pkg.provenance.grade = grade_s == "A" ? hermeneia::kernel::Grade::A : grade_s == "B" ? hermeneia::kernel::Grade::B : hermeneia::kernel::Grade::C;
    if (req["assumptions"].is_array()) {
      for (const auto& a : req["assumptions"].as_array()) {
        pkg.assumptions.push_back({a["id"].text("a"), a["statement"].text("s"), a["formula"].text(""), hermeneia::kernel::AssumptionKind::stipulated, a["source_id"].text("")});
      }
    }
    const auto goal = apodeixis::syntax::sequent(req["goal"].text("⊢ p"));
    const auto mode = req["mode"].text("hypotheses") == "axioms" ? apodeixis::lean::ExportMode::tagged_axioms : apodeixis::lean::ExportMode::explicit_hypotheses;
    const auto exp = hermeneia::lean_bridge::export_package_obligation(pkg, goal, req["theorem_name"].text("conclusion"), mode, req["proof_script"].text("by tauto"));
    Json decl = Json::array();
    for (const auto& ax : exp.declared_axioms) decl.push(ax);
    return Json::object({
        {"theorem_name", exp.theorem_name},
        {"package_digest", exp.package_digest},
        {"declared_axioms", std::move(decl)},
        {"lean_source", exp.lean_source},
    });
  }

  if (op == "audit_lean") {
    hermeneia::lean_bridge::ExportedPackageObligation exp;
    exp.theorem_name = req["theorem_name"].text("obligation");
    exp.package_digest = req["package_digest"].text("");
    if (req["declared_axioms"].is_array()) {
      for (const auto& ax : req["declared_axioms"].as_array()) exp.declared_axioms.insert(ax.text());
    }
    const int exit_code = req.has("exit_code") ? static_cast<int>(req["exit_code"].as_number()) : 0;
    const auto audited = hermeneia::lean_bridge::audit_lean_result(exp, exit_code, req["stdout"].text(""), req["stderr"].text(""));
    Json fb = Json::array();
    for (const auto& item : audited.feedback.items) {
      fb.push(Json::object({
          {"kind", std::string(hermeneia::kernel::word(item.kind))},
          {"where", item.where},
          {"summary", item.summary},
          {"counterexample", item.counterexample},
          {"action", item.suggested_action},
      }));
    }
    return Json::object({
        {"ok", audited.certificate.ok},
        {"verdict", verdict_json(audited.verdict)},
        {"feedback", std::move(fb)},
    });
  }

  throw std::invalid_argument("science::semantics: unknown operation " + op);
}

}  // namespace science::semantics
