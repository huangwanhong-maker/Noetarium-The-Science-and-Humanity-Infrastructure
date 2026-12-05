// GIS-integrated urban generative-relational history material corpus engine (ADR 0214).
//
// Composes archeion::{fixity, holdings, custody, provenance, packages, events, preservation} with
// plurimetric 3D+1D GIS geometry, cellular 2-complex homology & spin boundaries, discrete Helmholtz-Hodge
// relational flow decomposition, U(1) complex-phase holonomy, Wick-rotated complex spacetime evolution
// U(t, beta) = exp(-i H_rel t - beta L_0), order-sensitivity commutators, 3D GIS intensity field
// reconstruction, CIDOC-CRM / RiC-O / GeoSPARQL RDF export (JSON-LD & Turtle), and BagIt RFC 8493 packaging.
//
// Pure header-only C++20; reads no files directly except when explicitly packaging local holdings into BagIt.

#pragma once

#include "json.hpp"

#include <archeion/custody/custody.hpp>
#include <archeion/events/corpus.hpp>
#include <archeion/fixity/journal.hpp>
#include <archeion/fixity/sha256.hpp>
#include <archeion/packages/bagit.hpp>
#include <archeion/preservation/preservation.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace science::urban_history_corpus {

namespace ae = archeion::events;
namespace ap = archeion::preservation;
using apodeixis::kernel::Verdict;

inline double num_or(const Json& j, double fallback = 0.0) {
  return j.is_number() ? j.as_number() : fallback;
}

inline Json finite_json(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
}

inline Json verdict_json(const Verdict& v) {
  Json ev = Json::array();
  for (const auto& e : v.evidence) ev.push(Json::object({{"role", e.role}, {"value", e.value}}));
  return Json::object({{"status", std::string(apodeixis::kernel::word(v.status))},
                       {"claim", v.claim},
                       {"reason", v.reason},
                       {"examined", static_cast<double>(v.examined)},
                       {"evidence", ev}});
}

inline ae::MetricKind parse_metric(const std::string& s) {
  if (s == "wgs84_3d") return ae::MetricKind::wgs84_3d;
  if (s == "cartesian_3d") return ae::MetricKind::cartesian_3d;
  if (s == "manhattan_3d") return ae::MetricKind::manhattan_3d;
  if (s == "chebyshev_3d") return ae::MetricKind::chebyshev_3d;
  if (s == "spherical_s2") return ae::MetricKind::spherical_s2;
  if (s == "hyperbolic_poincare") return ae::MetricKind::hyperbolic_poincare;
  if (s == "weighted_graph") return ae::MetricKind::weighted_graph;
  if (s == "complex_spacetime") return ae::MetricKind::complex_spacetime;
  return ae::MetricKind::wgs84_3d;
}

inline ae::VerticalDatum parse_datum(const std::string& s) {
  if (s == "agl_m") return ae::VerticalDatum::agl_m;
  if (s == "msl_m") return ae::VerticalDatum::msl_m;
  if (s == "floor_level") return ae::VerticalDatum::floor_level;
  if (s == "subsurface_m") return ae::VerticalDatum::subsurface_m;
  if (s == "abstract_z") return ae::VerticalDatum::abstract_z;
  return ae::VerticalDatum::agl_m;
}

inline ae::Grade parse_grade(const std::string& s) {
  if (s == "A" || s == "a") return ae::Grade::A;
  if (s == "B" || s == "b") return ae::Grade::B;
  return ae::Grade::C;
}

inline ae::Standing parse_standing(const std::string& s) {
  if (s == "established") return ae::Standing::established;
  if (s == "attested") return ae::Standing::attested;
  if (s == "disputed") return ae::Standing::disputed;
  return ae::Standing::proposed;
}

inline ap::RestrictionGround parse_ground(const std::string& s) {
  if (s == "rivalry") return ap::RestrictionGround::rivalry;
  if (s == "hazard") return ap::RestrictionGround::hazard;
  if (s == "exploratory_vulnerability") return ap::RestrictionGround::exploratory_vulnerability;
  if (s == "appropriability") return ap::RestrictionGround::appropriability;
  return ap::RestrictionGround::none;
}

// ---- JSON deserialization to archeion::events::Corpus -----------------------------------------------------------------

inline ae::Corpus corpus_of(const Json& j) {
  ae::Corpus c;
  c.id = j["id"].text("corpus");
  c.title = j["title"].text("Untitled Corpus");
  c.default_metric = parse_metric(j["default_metric"].text("wgs84_3d"));

  const Json& ents = j["entities"];
  for (std::size_t i = 0; i < ents.size(); ++i) {
    const Json& e = ents[i];
    c.entities.push_back({e["id"].text(), e["kind"].text("entity"), e["label"].text(),
                          e["authority_uri"].text(), e["born"].text(), e["ended"].text()});
  }

  const Json& convs = j["conventions"];
  for (std::size_t i = 0; i < convs.size(); ++i) {
    const Json& cv = convs[i];
    c.conventions.push_back({cv["id"].text(), cv["scheme"].text(), cv["version"].text(),
                             cv["holding_digest"].text(), cv["description"].text()});
  }

  const Json& evs = j["events"];
  for (std::size_t i = 0; i < evs.size(); ++i) {
    const Json& e = evs[i];
    ae::EventItem item;
    item.id = e["id"].text();
    item.title = e["title"].text();
    item.kind = e["kind"].text("encounter");
    item.provenance_activity = e["provenance_activity"].text();
    item.restriction_id = e["restriction_id"].text();

    const Json& st = e["stamp"];
    item.stamp.frame = st["frame"].text("WGS84");
    item.stamp.x = num_or(st["x"], num_or(st["lon"], 0.0));
    item.stamp.y = num_or(st["y"], num_or(st["lat"], 0.0));
    item.stamp.z = num_or(st["z"], num_or(st["height"], 0.0));
    item.stamp.z_datum = parse_datum(st["z_datum"].text("agl_m"));
    item.stamp.horiz_uncertainty = num_or(st["horiz_uncertainty"], 0.0);
    item.stamp.vert_uncertainty = num_or(st["vert_uncertainty"], 0.0);
    item.stamp.node_id = st["node_id"].text();
    item.stamp.t_start = num_or(st["t_start"], 0.0);
    item.stamp.t_end = num_or(st["t_end"], item.stamp.t_start);
    item.stamp.iso_start = st["iso_start"].text();
    item.stamp.iso_end = st["iso_end"].text();
    item.stamp.calendar = st["calendar"].text("proleptic-gregorian");
    item.stamp.time_unit = st["time_unit"].text("year");
    item.stamp.beta_imag = num_or(st["beta_imag"], 0.0);
    item.stamp.imag_x = num_or(st["imag_x"], 0.0);
    item.stamp.imag_y = num_or(st["imag_y"], 0.0);
    item.stamp.imag_z = num_or(st["imag_z"], 0.0);

    for (std::size_t k = 0; k < e["participants"].size(); ++k) {
      const Json& p = e["participants"][k];
      item.participants.push_back({p["entity_id"].text(), p["role"].text("participant")});
    }
    for (std::size_t k = 0; k < e["relations"].size(); ++k) {
      const Json& r = e["relations"][k];
      ae::RelationAssertion ra;
      ra.id = r["id"].text();
      ra.source_entity = r["source_entity"].text();
      ra.target_entity = r["target_entity"].text();
      ra.predicate = r["predicate"].text("relates_to");
      ra.colour = r["colour"].text("general");
      ra.valence = static_cast<int>(std::llround(num_or(r["valence"], 1.0)));
      ra.weight = num_or(r["weight"], 1.0);
      ra.phase_rad = num_or(r["phase_rad"], 0.0);
      ra.grade = parse_grade(r["grade"].text("C"));
      ra.standing = parse_standing(r["standing"].text("proposed"));
      ra.attributed_to = r["attributed_to"].text();
      ra.holding_digest = r["holding_digest"].text();
      ra.convention_id = r["convention_id"].text();
      item.relations.push_back(std::move(ra));
    }
    for (std::size_t k = 0; k < e["states"].size(); ++k) {
      const Json& s = e["states"][k];
      item.states.push_back({s["entity_id"].text(), s["attribute"].text(), s["before_value"].text(),
                             s["after_value"].text(), s["unit"].text(), parse_grade(s["grade"].text("C")),
                             s["attributed_to"].text()});
    }
    for (std::size_t k = 0; k < e["materials"].size(); ++k) {
      const Json& m = e["materials"][k];
      item.materials.push_back({m["holding_digest"].text(), m["name"].text(), m["media_type"].text("application/octet-stream"),
                                m["role"].text("material"), m["locator"].text(), m["convention_id"].text()});
    }
    c.events.push_back(std::move(item));
  }
  return c;
}

inline ae::MetricParams metric_params_of(const Json& req, ae::MetricKind fallback) {
  ae::MetricParams mp;
  mp.kind = req.has("metric") ? parse_metric(req["metric"].text()) : fallback;
  mp.vertical_weight = num_or(req["vertical_weight"], 1.0);
  mp.storey_height_m = num_or(req["storey_height_m"], 3.2);
  mp.imag_space_weight = num_or(req["imag_space_weight"], 1.0);
  mp.imag_time_weight = num_or(req["imag_time_weight"], 1.0);
  if (req["graph_dist"].is_array()) {
    for (std::size_t i = 0; i < req["graph_dist"].size(); ++i) {
      const Json& row = req["graph_dist"][i];
      if (row.size() >= 3) mp.graph_dist[{row[0].text(), row[1].text()}] = num_or(row[2], 0.0);
    }
  }
  return mp;
}

inline std::map<std::string, std::string> observed_of(const Json& req) {
  std::map<std::string, std::string> out;
  if (req["observed_digests"].is_object()) {
    for (const auto& [k, v] : req["observed_digests"].as_object()) out[k] = v.text();
  }
  return out;
}

inline std::map<std::string, archeion::custody::Chain> custody_of(const Json& req) {
  std::map<std::string, archeion::custody::Chain> out;
  const Json& cs = req["custody_chains"];
  for (std::size_t i = 0; i < cs.size(); ++i) {
    const Json& c = cs[i];
    archeion::custody::Chain ch;
    ch.digest = c["digest"].text();
    ch.custodian = c["custodian"].text();
    ch.since = c["since"].text();
    for (std::size_t k = 0; k < c["transfers"].size(); ++k) {
      const Json& t = c["transfers"][k];
      ch.transfers.push_back({t["when"].text(), t["from"].text(), t["to"].text(), t["digest"].text(), t["note"].text()});
    }
    out[ch.digest] = std::move(ch);
  }
  return out;
}

inline Json axis_json(const ap::AxisReading& a) {
  return Json::object({{"name", a.name},
                       {"value", finite_json(a.value)},
                       {"status", std::string(ap::word(a.status))},
                       {"numerator", static_cast<double>(a.numerator)},
                       {"denominator", static_cast<double>(a.denominator)},
                       {"note", a.note}});
}

// ---- Operation 1: Archival Audit & 7-Axis Plural Preservation Profile ------------------------------------------------

inline Json op_audit(const Json& req) {
  const ae::Corpus c = corpus_of(req["corpus"]);
  const auto obs = observed_of(req);
  const auto chains = custody_of(req);
  const bool req_present = req["require_holdings_present"].is_bool() && req["require_holdings_present"].as_bool();

  std::vector<ap::RestrictionDeclaration> restrictions;
  for (std::size_t i = 0; i < req["restrictions"].size(); ++i) {
    const Json& r = req["restrictions"][i];
    restrictions.push_back({r["id"].text(), parse_ground(r["ground"].text("none")), r["trigger_condition"].text(),
                            r["restricted_object"].text(), r["mandatory_residue"].text(), r["declared_by"].text(),
                            r["when"].text()});
  }
  std::vector<ap::CorrectiveRoute> routes;
  for (std::size_t i = 0; i < req["corrective_routes"].size(); ++i) {
    const Json& cr = req["corrective_routes"][i];
    routes.push_back({cr["id"].text(), cr["recipient_authority"].text(), cr["contestable_scope"].text(),
                      cr["accepts_new_evidence"].is_bool() && cr["accepts_new_evidence"].as_bool(),
                      cr["requires_reasoned_reply"].is_bool() && cr["requires_reasoned_reply"].as_bool(),
                      cr["open"].is_bool() && cr["open"].as_bool()});
  }

  const auto audit = ae::verify_corpus(c, obs, chains, req_present);
  const auto prof = ap::evaluate_profile(c, obs, chains, restrictions, routes);

  Json faults = Json::array();
  for (const auto& f : audit.faults)
    faults.push(Json::object({{"where", f.where}, {"code", f.code}, {"what", f.what}}));

  Json coinc = Json::array();
  for (const auto& co : audit.coincidences) {
    Json sh = Json::array();
    for (const auto& h : co.shared) sh.push(h);
    coinc.push(Json::object({{"first", co.first}, {"second", co.second}, {"shared_holdings", sh}}));
  }

  Json journal_out = Json(nullptr);
  if (req["journal"].is_array()) {
    archeion::fixity::Journal j;
    for (std::size_t k = 0; k < req["journal"].size(); ++k) {
      const Json& e = req["journal"][k];
      j.entries.push_back({e["when"].text(), e["who"].text(), e["what"].text(), e["about"].text(), e["note"].text(), e["seal"].text()});
    }
    journal_out = Json::object({{"entries", static_cast<double>(j.entries.size())},
                                {"verdict", verdict_json(archeion::fixity::verify(j, req["journal_head"].text()))}});
  }

  Json res_audits = Json::array();
  for (const auto& r : restrictions)
    res_audits.push(Json::object({{"id", r.id}, {"ground", std::string(ap::word(r.ground))}, {"verdict", verdict_json(ap::verify_restriction(r))}}));

  return Json::object({
      {"verdict", verdict_json(audit.verdict)},
      {"events_checked", static_cast<double>(audit.events_checked)},
      {"relations_checked", static_cast<double>(audit.relations_checked)},
      {"materials_checked", static_cast<double>(audit.materials_checked)},
      {"intact_materials", static_cast<double>(audit.intact_materials)},
      {"faults", faults},
      {"coincidences", coinc},
      {"journal", journal_out},
      {"restriction_audits", res_audits},
      {"plural_preservation_profile", Json::object({
          {"corpus_id", prof.corpus_id},
          {"overall_audit", verdict_json(prof.overall_audit)},
          {"axes", Json::array({
              axis_json(prof.trace_integrity),
              axis_json(prof.interpretive_continuity),
              axis_json(prof.experiential_warrant),
              axis_json(prof.practical_transmission),
              axis_json(prof.relational_persistence),
              axis_json(prof.successor_forming_capacity),
              axis_json(prof.governance_correctability),
          })},
      })},
  });
}

// ---- Operation 2: Event 2-Complex & Spin-Labeled Spacetime -----------------------------------------------------------

inline Json op_complex(const Json& req) {
  const ae::Corpus c = corpus_of(req["corpus"]);
  const ae::Standing min_st = parse_standing(req["min_standing"].text("proposed"));
  const auto cx = ae::build_event_complex(c, min_st);

  Json ev_order = Json::array();
  for (const auto& id : cx.event_order) ev_order.push(id);
  Json ents = Json::array();
  for (const auto& id : cx.entity_ids) ents.push(id);
  Json segs = Json::array();
  for (const auto& sg : cx.complex.segments) {
    segs.push(Json::object({{"entity", cx.entity_ids[sg.participant]},
                            {"from_event", cx.event_order[sg.from]},
                            {"to_event", cx.event_order[sg.to]}}));
  }
  Json lenses = Json::array();
  for (const auto& L : cx.complex.lenses) {
    lenses.push(Json::object({{"entity_a", cx.pairs[L.pair].first},
                              {"entity_b", cx.pairs[L.pair].second},
                              {"from_event", cx.event_order[L.from]},
                              {"to_event", cx.event_order[L.to]}}));
  }
  Json betti = Json::array();
  for (std::size_t b : cx.betti) betti.push(static_cast<double>(b));

  return Json::object({
      {"vertices", static_cast<double>(cx.vertices)},
      {"edges", static_cast<double>(cx.edges)},
      {"faces", static_cast<double>(cx.faces)},
      {"euler_characteristic", static_cast<double>(cx.euler_characteristic)},
      {"betti", betti},
      {"total_triangles", static_cast<double>(cx.total_triangles)},
      {"frustrated_triangles", static_cast<double>(cx.frustrated_triangles)},
      {"mean_lens_phase_coherence", finite_json(cx.mean_lens_phase_coherence)},
      {"spin_defect_segments", static_cast<double>(cx.spin_defect_segments)},
      {"event_order", ev_order},
      {"entities", ents},
      {"segments", segs},
      {"lenses", lenses},
  });
}

// ---- Operation 3: Plurimetric GIS Distances, Verticality Ablation & Causal Light Cones --------------------------------

inline Json op_metrics(const Json& req) {
  const ae::Corpus c = corpus_of(req["corpus"]);
  const ae::MetricParams mp = metric_params_of(req, c.default_metric);
  const double c_eff = num_or(req["c_eff"], 1000.0); // propagation speed in metres / time_unit
  const std::size_t n = c.events.size();

  std::vector<ae::SpaceTimeStamp> stamps;
  stamps.reserve(n);
  for (const auto& e : c.events) stamps.push_back(e.stamp);

  // Pairwise distance summary under chosen metric vs. 2D flattened baseline (vertical_weight = 0).
  ae::MetricParams mp_2d = mp;
  mp_2d.vertical_weight = 0.0;
  if (mp_2d.kind == ae::MetricKind::complex_spacetime) mp_2d.kind = ae::MetricKind::wgs84_3d;

  double sum_dist = 0.0, max_dist = 0.0, sum_rel_z_shift = 0.0;
  std::size_t finite_pairs = 0, nn_flips = 0;
  Json causal_edges = Json::array();

  std::vector<std::vector<double>> D(n, std::vector<double>(n, 0.0));
  std::vector<std::vector<double>> D2(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      D[i][j] = ae::spatial_distance(stamps[i], stamps[j], mp);
      D2[i][j] = ae::spatial_distance(stamps[i], stamps[j], mp_2d);
      if (i < j && std::isfinite(D[i][j])) {
        sum_dist += D[i][j];
        max_dist = std::max(max_dist, D[i][j]);
        if (std::isfinite(D2[i][j]) && D2[i][j] > 1e-6) {
          sum_rel_z_shift += std::abs(D[i][j] - D2[i][j]) / D2[i][j];
        }
        ++finite_pairs;
      }
      if (ae::causal_precedes(stamps[i], stamps[j], c_eff, mp)) {
        const auto ci = ae::complex_interval(stamps[i], stamps[j], c_eff, mp);
        causal_edges.push(Json::object({{"from", c.events[i].id},
                                        {"to", c.events[j].id},
                                        {"dt", finite_json(ci.dt)},
                                        {"dbeta", finite_json(ci.dbeta)},
                                        {"dist", finite_json(D[i][j])},
                                        {"ds2_re", finite_json(ci.ds2.real())},
                                        {"ds2_im", finite_json(ci.ds2.imag())}}));
      }
    }
  }

  // Nearest-neighbour flip count caused by flattening vertical height z -> 0.
  for (std::size_t i = 0; i < n; ++i) {
    if (n < 2) break;
    std::size_t best3 = (i == 0 ? 1 : 0), best2 = (i == 0 ? 1 : 0);
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      if (D[i][j] < D[i][best3]) best3 = j;
      if (D2[i][j] < D2[i][best2]) best2 = j;
    }
    if (best3 != best2) ++nn_flips;
  }

  // Spatial Moran's I of event relational degree under inverse-distance weights.
  std::vector<double> deg(n, 0.0);
  double mean_deg = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    deg[i] = static_cast<double>(c.events[i].relations.size());
    mean_deg += deg[i];
  }
  if (n > 0) mean_deg /= static_cast<double>(n);
  double num_I = 0.0, den_I = 0.0, sum_W = 0.0;
  for (std::size_t i = 0; i < n; ++i) den_I += (deg[i] - mean_deg) * (deg[i] - mean_deg);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j || !std::isfinite(D[i][j])) continue;
      const double w = 1.0 / (1.0 + D[i][j] / 250.0);
      sum_W += w;
      num_I += w * (deg[i] - mean_deg) * (deg[j] - mean_deg);
    }
  }
  const double moran_I = (den_I > 1e-12 && sum_W > 1e-12) ? (static_cast<double>(n) / sum_W) * (num_I / den_I) : 0.0;

  const double mm_frac = ae::myrheim_meyer_ordering_fraction(stamps, c_eff, mp);
  const double mm_dim = ae::estimate_myrheim_meyer_dimension(mm_frac);

  return Json::object({
      {"metric", std::string(ae::word(mp.kind))},
      {"events", static_cast<double>(n)},
      {"mean_distance", finite_json(finite_pairs ? sum_dist / static_cast<double>(finite_pairs) : 0.0)},
      {"max_distance", finite_json(max_dist)},
      {"mean_vertical_relative_shift", finite_json(finite_pairs ? sum_rel_z_shift / static_cast<double>(finite_pairs) : 0.0)},
      {"vertical_nn_flip_count", static_cast<double>(nn_flips)},
      {"vertical_nn_flip_rate", finite_json(n ? static_cast<double>(nn_flips) / static_cast<double>(n) : 0.0)},
      {"causal_edges_count", static_cast<double>(causal_edges.size())},
      {"myrheim_meyer_ordering_fraction", finite_json(mm_frac)},
      {"myrheim_meyer_dimension", finite_json(mm_dim)},
      {"moran_I_relational_density", finite_json(moran_I)},
      {"causal_edges", causal_edges},
  });
}

// ---- Linear Algebra Helpers for Discrete Helmholtz-Hodge & Complex Spacetime Propagator ------------------------------

namespace linalg {

inline std::vector<double> solve_spd(std::vector<std::vector<double>> A, std::vector<double> b) {
  const std::size_t n = b.size();
  if (n == 0) return {};
  for (std::size_t i = 0; i < n; ++i) A[i][i] += 1e-9; // tiny Tikhonov pin for kernel mode
  for (std::size_t k = 0; k < n; ++k) {
    std::size_t piv = k;
    for (std::size_t i = k + 1; i < n; ++i)
      if (std::abs(A[i][k]) > std::abs(A[piv][k])) piv = i;
    if (std::abs(A[piv][k]) < 1e-15) continue;
    std::swap(A[k], A[piv]);
    std::swap(b[k], b[piv]);
    const double d = A[k][k];
    for (std::size_t i = k + 1; i < n; ++i) {
      const double f = A[i][k] / d;
      for (std::size_t j = k; j < n; ++j) A[i][j] -= f * A[k][j];
      b[i] -= f * b[k];
    }
  }
  std::vector<double> x(n, 0.0);
  for (std::size_t ii = n; ii-- > 0;) {
    double s = b[ii];
    for (std::size_t j = ii + 1; j < n; ++j) s -= A[ii][j] * x[j];
    x[ii] = (std::abs(A[ii][ii]) > 1e-15) ? (s / A[ii][ii]) : 0.0;
  }
  return x;
}

using CMat = std::vector<std::vector<std::complex<double>>>;

inline CMat mat_mul(const CMat& A, const CMat& B) {
  const std::size_t n = A.size();
  CMat C(n, std::vector<std::complex<double>>(n, {0.0, 0.0}));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t k = 0; k < n; ++k)
      if (std::norm(A[i][k]) > 0.0)
        for (std::size_t j = 0; j < n; ++j) C[i][j] += A[i][k] * B[k][j];
  return C;
}

inline double frob_norm(const CMat& A) {
  double s = 0.0;
  for (const auto& row : A)
    for (const auto& v : row) s += std::norm(v);
  return std::sqrt(s);
}

// Scaling-and-squaring matrix exponential exp(M) via order-12 Taylor series (accurate to ~1e-12 for urban/historical graphs).
inline CMat mat_exp(const CMat& M) {
  const std::size_t n = M.size();
  CMat I(n, std::vector<std::complex<double>>(n, {0.0, 0.0}));
  for (std::size_t i = 0; i < n; ++i) I[i][i] = {1.0, 0.0};
  if (n == 0) return I;
  const double nrm = frob_norm(M);
  int s = 0;
  double scale = 1.0;
  while (nrm / scale > 0.5 && s < 20) {
    scale *= 2.0;
    ++s;
  }
  CMat Ms(n, std::vector<std::complex<double>>(n, {0.0, 0.0}));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) Ms[i][j] = M[i][j] / scale;

  CMat res = I;
  CMat term = I;
  for (int k = 1; k <= 14; ++k) {
    term = mat_mul(term, Ms);
    const double invk = 1.0 / static_cast<double>(k);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        term[i][j] *= invk;
        res[i][j] += term[i][j];
      }
  }
  for (int i = 0; i < s; ++i) res = mat_mul(res, res);
  return res;
}

}  // namespace linalg

// ---- Operation 4: Relational Dynamics, Helmholtz-Hodge Decomposition, Complex Spacetime Evolution & GIS Field --------

inline Json op_dynamics(const Json& req) {
  const ae::Corpus c = corpus_of(req["corpus"]);
  const ae::Standing min_st = parse_standing(req["min_standing"].text("proposed"));
  const double t_evol = num_or(req["t_evol"], 1.0);
  const double beta_evol = num_or(req["beta_evol"], 0.5);
  const std::size_t max_nodes = static_cast<std::size_t>(std::max(4.0, num_or(req["max_nodes"], 64.0)));

  // Build entity spatial anchors (mean x, y, z over events attended) & directed weighted complex adjacency.
  std::map<std::string, std::size_t> eid_to_idx;
  std::vector<std::string> eids;
  for (const auto& e : c.entities) {
    if (eids.size() >= max_nodes) break;
    if (!eid_to_idx.count(e.id)) {
      eid_to_idx[e.id] = eids.size();
      eids.push_back(e.id);
    }
  }
  const std::size_t N = eids.size();
  std::vector<double> ax(N, 0.0), ay(N, 0.0), az(N, 0.0);
  std::vector<std::size_t> acnt(N, 0);

  // Aggregate directed real flow F_uv and complex phase coupling A_uv across active relations.
  std::vector<std::vector<double>> Fmat(N, std::vector<double>(N, 0.0));
  std::vector<std::vector<double>> Wsym(N, std::vector<double>(N, 0.0));
  std::vector<std::vector<std::complex<double>>> Cmat(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));

  for (const auto& ev : c.events) {
    for (const auto& p : ev.participants) {
      auto it = eid_to_idx.find(p.entity_id);
      if (it != eid_to_idx.end()) {
        ax[it->second] += ev.stamp.x;
        ay[it->second] += ev.stamp.y;
        az[it->second] += ev.stamp.z;
        ++acnt[it->second];
      }
    }
    for (const auto& r : ev.relations) {
      if (ae::standing_rank(r.standing) < ae::standing_rank(min_st)) continue;
      auto iu = eid_to_idx.find(r.source_entity);
      auto iv = eid_to_idx.find(r.target_entity);
      if (iu == eid_to_idx.end() || iv == eid_to_idx.end() || iu->second == iv->second) continue;
      const std::size_t u = iu->second, v = iv->second;
      const double signed_w = r.weight * static_cast<double>(r.valence == 0 ? 1 : r.valence);
      Fmat[u][v] += signed_w;
      Fmat[v][u] -= signed_w; // skew-symmetric net directed flow
      Wsym[u][v] += std::abs(r.weight);
      Wsym[v][u] += std::abs(r.weight);
      const std::complex<double> amp = r.complex_amplitude();
      Cmat[u][v] += amp;
      Cmat[v][u] += std::conj(amp);
    }
  }
  for (std::size_t i = 0; i < N; ++i) {
    if (acnt[i] > 0) {
      ax[i] /= static_cast<double>(acnt[i]);
      ay[i] /= static_cast<double>(acnt[i]);
      az[i] /= static_cast<double>(acnt[i]);
    }
  }

  // 1. Discrete Helmholtz-Hodge decomposition on undirected edge list E:
  //    F_e = (phi_v - phi_u) + F_circ_e, where L_0 phi = div(F).
  std::vector<std::pair<std::size_t, std::size_t>> edges;
  std::vector<double> edge_flow, edge_w;
  std::vector<std::vector<double>> L0(N, std::vector<double>(N, 0.0));
  std::vector<double> divF(N, 0.0);
  double total_flow_energy = 0.0;
  for (std::size_t u = 0; u < N; ++u) {
    for (std::size_t v = u + 1; v < N; ++v) {
      if (Wsym[u][v] > 0.0) {
        edges.emplace_back(u, v);
        const double f = Fmat[u][v];
        edge_flow.push_back(f);
        edge_w.push_back(Wsym[u][v]);
        L0[u][u] += 1.0;
        L0[v][v] += 1.0;
        L0[u][v] -= 1.0;
        L0[v][u] -= 1.0;
        divF[u] -= f;
        divF[v] += f;
        total_flow_energy += f * f;
      }
    }
  }
  const auto phi = linalg::solve_spd(L0, divF);
  double grad_energy = 0.0, circ_energy = 0.0;
  Json hodge_edges = Json::array();
  for (std::size_t e = 0; e < edges.size(); ++e) {
    const auto [u, v] = edges[e];
    const double fg = phi[v] - phi[u];
    const double fc = edge_flow[e] - fg;
    grad_energy += fg * fg;
    circ_energy += fc * fc;
    hodge_edges.push(Json::object({{"u", eids[u]},
                                   {"v", eids[v]},
                                   {"flow", finite_json(edge_flow[e])},
                                   {"grad", finite_json(fg)},
                                   {"circ", finite_json(fc)},
                                   {"weight", finite_json(edge_w[e])},
                                   {"phase_rad", finite_json(std::arg(Cmat[u][v]))}}));
  }
  const double eta_grad = (total_flow_energy > 1e-12) ? (grad_energy / total_flow_energy) : 0.0;
  const double eta_circ = (total_flow_energy > 1e-12) ? (circ_energy / total_flow_energy) : 0.0;

  // 2. U(1) complex-phase triangle Wilson loops W_tri = exp(i * (arg C_uv + arg C_vw + arg C_wu)).
  std::size_t tri_cnt = 0;
  double mean_cos_holonomy = 1.0, mean_abs_phase = 0.0;
  if (N >= 3) {
    double sum_cos = 0.0, sum_abs = 0.0;
    for (std::size_t u = 0; u < N; ++u)
      for (std::size_t v = u + 1; v < N; ++v) {
        if (Wsym[u][v] <= 0.0) continue;
        for (std::size_t w = v + 1; w < N; ++w) {
          if (Wsym[v][w] <= 0.0 || Wsym[w][u] <= 0.0) continue;
          const double th = std::arg(Cmat[u][v]) + std::arg(Cmat[v][w]) + std::arg(Cmat[w][u]);
          const double wrapped = std::atan2(std::sin(th), std::cos(th));
          sum_cos += std::cos(wrapped);
          sum_abs += std::abs(wrapped);
          ++tri_cnt;
        }
      }
    if (tri_cnt > 0) {
      mean_cos_holonomy = sum_cos / static_cast<double>(tri_cnt);
      mean_abs_phase = sum_abs / static_cast<double>(tri_cnt);
    }
  }

  // 3. Wick-rotated Complex Spacetime Propagator: U(t, beta) = exp(-i * H_rel * t - beta * L_norm)
  //    H_rel is Hermitian (constructed from Cmat), L_norm is normalized graph Laplacian (diffusive memory damping).
  linalg::CMat Hrel(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));
  linalg::CMat Lnorm(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));
  double max_deg_w = 1.0;
  std::vector<double> deg_w(N, 0.0);
  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = 0; j < N; ++j) deg_w[i] += Wsym[i][j];
    max_deg_w = std::max(max_deg_w, deg_w[i]);
  }
  for (std::size_t i = 0; i < N; ++i) {
    Lnorm[i][i] = {deg_w[i] / max_deg_w, 0.0};
    for (std::size_t j = 0; j < N; ++j) {
      if (i != j) {
        Hrel[i][j] = Cmat[i][j] / max_deg_w;
        Lnorm[i][j] = {-Wsym[i][j] / max_deg_w, 0.0};
      }
    }
  }
  linalg::CMat Gen(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));
  for (std::size_t i = 0; i < N; ++i)
    for (std::size_t j = 0; j < N; ++j)
      Gen[i][j] = std::complex<double>(0.0, -t_evol) * Hrel[i][j] - beta_evol * Lnorm[i][j];
  const auto U_tau = linalg::mat_exp(Gen);

  // Order-sensitivity commutator norm ||[exp(-i H t), exp(-beta L)]||_F
  linalg::CMat Gen_t(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));
  linalg::CMat Gen_b(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));
  for (std::size_t i = 0; i < N; ++i)
    for (std::size_t j = 0; j < N; ++j) {
      Gen_t[i][j] = std::complex<double>(0.0, -t_evol) * Hrel[i][j];
      Gen_b[i][j] = -beta_evol * Lnorm[i][j];
    }
  const auto Ut = linalg::mat_exp(Gen_t);
  const auto Ub = linalg::mat_exp(Gen_b);
  const auto UtUb = linalg::mat_mul(Ut, Ub);
  const auto UbUt = linalg::mat_mul(Ub, Ut);
  linalg::CMat Comm(N, std::vector<std::complex<double>>(N, {0.0, 0.0}));
  for (std::size_t i = 0; i < N; ++i)
    for (std::size_t j = 0; j < N; ++j) Comm[i][j] = UtUb[i][j] - UbUt[i][j];
  const double commutator_norm = linalg::frob_norm(Comm);

  // Evolve localized relational wavepacket from highest-degree hub and measure survival, phase coherence & GIS currents.
  std::size_t hub = 0;
  for (std::size_t i = 1; i < N; ++i)
    if (deg_w[i] > deg_w[hub]) hub = i;
  std::vector<std::complex<double>> psi(N, {0.0, 0.0});
  double norm2_final = 0.0;
  for (std::size_t i = 0; i < N; ++i) {
    if (N > 0) psi[i] = U_tau[i][hub];
    norm2_final += std::norm(psi[i]);
  }
  const double survival_norm = std::sqrt(norm2_final);

  // GIS node flow vectors (x, y, z, vx, vy, vz, potential phi, complex amplitude |psi|, phase arg(psi)).
  Json gis_nodes = Json::array();
  for (std::size_t i = 0; i < N; ++i) {
    double vx = 0.0, vy = 0.0, vz = 0.0;
    for (std::size_t j = 0; j < N; ++j) {
      if (i == j || Wsym[i][j] <= 0.0) continue;
      // Probability/relational current J_ij = 2 Im(psi_i^* H_ij psi_j) + F_ij
      const double Jij = 2.0 * std::imag(std::conj(psi[i]) * Hrel[i][j] * psi[j]) + 0.1 * Fmat[i][j];
      vx += Jij * (ax[j] - ax[i]);
      vy += Jij * (ay[j] - ay[i]);
      vz += Jij * (az[j] - az[i]);
    }
    gis_nodes.push(Json::object({{"entity", eids[i]},
                                 {"x", finite_json(ax[i])},
                                 {"y", finite_json(ay[i])},
                                 {"z", finite_json(az[i])},
                                 {"potential", finite_json(i < phi.size() ? phi[i] : 0.0)},
                                 {"amp", finite_json(std::abs(psi[i]))},
                                 {"phase_rad", finite_json(std::arg(psi[i]))},
                                 {"vx", finite_json(vx)},
                                 {"vy", finite_json(vy)},
                                 {"vz", finite_json(vz)}}));
  }

  return Json::object({
      {"nodes_modeled", static_cast<double>(N)},
      {"edges_modeled", static_cast<double>(edges.size())},
      {"hodge_total_energy", finite_json(total_flow_energy)},
      {"hodge_grad_energy", finite_json(grad_energy)},
      {"hodge_circ_energy", finite_json(circ_energy)},
      {"eta_grad", finite_json(eta_grad)},
      {"eta_circ", finite_json(eta_circ)},
      {"u1_triangles", static_cast<double>(tri_cnt)},
      {"u1_mean_cos_holonomy", finite_json(mean_cos_holonomy)},
      {"u1_mean_abs_phase_rad", finite_json(mean_abs_phase)},
      {"complex_spacetime", Json::object({
          {"t_evol", finite_json(t_evol)},
          {"beta_evol", finite_json(beta_evol)},
          {"hub_entity", N ? Json(eids[hub]) : Json(nullptr)},
          {"survival_norm", finite_json(survival_norm)},
          {"commutator_norm", finite_json(commutator_norm)},
      })},
      {"hodge_edges", hodge_edges},
      {"gis_nodes", gis_nodes},
  });
}

// ---- Operation 5: CIDOC-CRM / RiC-O / PROV-O / GeoSPARQL RDF Serialization (JSON-LD & Turtle) ------------------------

inline std::string ttl_escape(const std::string& s) {
  std::string out;
  for (char ch : s) {
    if (ch == '\\' || ch == '"') { out += '\\'; out += ch; }
    else if (ch == '\n') out += "\\n";
    else if (ch == '\r') out += "\\r";
    else out += ch;
  }
  return out;
}

inline Json op_rdf(const Json& req) {
  const ae::Corpus c = corpus_of(req["corpus"]);
  const std::string base = req["base_iri"].text("https://noetarium.org/chronotope/" + c.id + "/");

  std::ostringstream ttl;
  ttl << "@prefix crm: <http://www.cidoc-crm.org/cidoc-crm/> .\n"
      << "@prefix rico: <https://www.ica.org/standards/RiC/ontology#> .\n"
      << "@prefix prov: <http://www.w3.org/ns/prov#> .\n"
      << "@prefix geo: <http://www.opengis.net/ont/geosparql#> .\n"
      << "@prefix arch: <https://noetarium.org/archeion/ns#> .\n"
      << "@prefix xsd: <http://www.w3.org/2001/XMLSchema#> .\n\n";

  Json graph = Json::array();

  for (const auto& e : c.entities) {
    const std::string iri = base + "entity/" + e.id;
    const std::string crm_type = (e.kind == "artwork") ? "crm:E22_Human-Made_Object"
                                 : (e.kind == "building" || e.kind == "place") ? "crm:E53_Place"
                                 : (e.kind == "collective" || e.kind == "institution") ? "crm:E74_Group"
                                 : "crm:E39_Actor";
    ttl << "<" << iri << "> a " << crm_type << " ;\n"
        << "  arch:entityKind \"" << ttl_escape(e.kind) << "\" ;\n"
        << "  crm:P1_is_identified_by \"" << ttl_escape(e.label.empty() ? e.id : e.label) << "\" .\n\n";
    graph.push(Json::object({{"@id", iri}, {"@type", crm_type}, {"arch:entityKind", e.kind}, {"label", e.label}}));
  }

  for (const auto& ev : c.events) {
    const std::string eiri = base + "event/" + ev.id;
    std::ostringstream wkt;
    wkt << std::fixed << std::setprecision(6) << "POINT Z(" << ev.stamp.x << " " << ev.stamp.y << " " << ev.stamp.z << ")";
    ttl << "<" << eiri << "> a crm:E5_Event, geo:Feature ;\n"
        << "  crm:P1_is_identified_by \"" << ttl_escape(ev.title.empty() ? ev.id : ev.title) << "\" ;\n"
        << "  arch:eventKind \"" << ttl_escape(ev.kind) << "\" ;\n"
        << "  geo:asWKT \"" << wkt.str() << "\"^^geo:wktLiteral ;\n"
        << "  arch:verticalDatum \"" << ae::word(ev.stamp.z_datum) << "\" ;\n"
        << "  arch:tStart \"" << ev.stamp.t_start << "\"^^xsd:double ;\n"
        << "  arch:tEnd \"" << ev.stamp.t_end << "\"^^xsd:double ;\n"
        << "  arch:complexBeta \"" << ev.stamp.beta_imag << "\"^^xsd:double";
    for (const auto& p : ev.participants)
      ttl << " ;\n  crm:P11_had_participant <" << base << "entity/" << p.entity_id << ">";
    for (const auto& m : ev.materials)
      ttl << " ;\n  arch:manifestedBy <" << base << "holding/" << m.holding_digest << ">";
    ttl << " .\n\n";

    for (const auto& m : ev.materials) {
      ttl << "<" << base << "holding/" << m.holding_digest << "> a rico:Instantiation, prov:Entity ;\n"
          << "  arch:sha256 \"" << ttl_escape(m.holding_digest) << "\" ;\n"
          << "  arch:mediaType \"" << ttl_escape(m.media_type) << "\" ;\n"
          << "  arch:fileName \"" << ttl_escape(m.name) << "\" .\n\n";
    }
    for (const auto& r : ev.relations) {
      ttl << "<" << base << "relation/" << r.id << "> a arch:RelationalAssertion ;\n"
          << "  arch:atEvent <" << eiri << "> ;\n"
          << "  arch:source <" << base << "entity/" << r.source_entity << "> ;\n"
          << "  arch:target <" << base << "entity/" << r.target_entity << "> ;\n"
          << "  arch:predicate \"" << ttl_escape(r.predicate) << "\" ;\n"
          << "  arch:valence " << r.valence << " ;\n"
          << "  arch:weight " << r.weight << " ;\n"
          << "  arch:phaseRad " << r.phase_rad << " ;\n"
          << "  arch:grade \"" << ae::word(r.grade) << "\" ;\n"
          << "  arch:standing \"" << ae::word(r.standing) << "\" ;\n"
          << "  prov:wasAttributedTo \"" << ttl_escape(r.attributed_to) << "\" .\n\n";
    }

    graph.push(Json::object({
        {"@id", eiri},
        {"@type", "crm:E5_Event"},
        {"title", ev.title},
        {"kind", ev.kind},
        {"geo:asWKT", wkt.str()},
        {"arch:tStart", ev.stamp.t_start},
        {"arch:tEnd", ev.stamp.t_end},
        {"arch:complexBeta", ev.stamp.beta_imag},
    }));
  }

  Json jsonld = Json::object({
      {"@context", Json::object({
          {"crm", "http://www.cidoc-crm.org/cidoc-crm/"},
          {"rico", "https://www.ica.org/standards/RiC/ontology#"},
          {"prov", "http://www.w3.org/ns/prov#"},
          {"geo", "http://www.opengis.net/ont/geosparql#"},
          {"arch", "https://noetarium.org/archeion/ns#"},
      })},
      {"@graph", graph},
  });

  return Json::object({{"turtle", ttl.str()}, {"jsonld", jsonld}, {"triples_entities", static_cast<double>(c.entities.size())}, {"triples_events", static_cast<double>(c.events.size())}});
}

// ---- Operation 6: BagIt RFC 8493 Packaging via archeion::packages -----------------------------------------------------

inline Json op_package(const Json& req) {
  archeion::packages::Bag payload;
  if (req["payload_text"].is_object()) {
    for (const auto& [path, content] : req["payload_text"].as_object()) {
      if (!archeion::packages::safe(path)) throw std::invalid_argument("unsafe BagIt payload path: " + path);
      payload[path] = content.text();
    }
  }
  if (req["payload_files"].is_object()) {
    for (const auto& [path, fpath] : req["payload_files"].as_object()) {
      if (!archeion::packages::safe(path)) throw std::invalid_argument("unsafe BagIt payload path: " + path);
      std::ifstream in(fpath.text(), std::ios::binary);
      if (!in) throw std::invalid_argument("cannot read payload file: " + fpath.text());
      payload[path] = std::string(std::istreambuf_iterator<char>(in), {});
    }
  }
  std::vector<std::pair<std::string, std::string>> info;
  for (std::size_t i = 0; i < req["info"].size(); ++i)
    if (req["info"][i].size() >= 2) info.emplace_back(req["info"][i][0].text(), req["info"][i][1].text());
  const auto bag = archeion::packages::make(payload, info, req["date"].text("2026-12-05"));
  const auto val = archeion::packages::validate(bag);
  Json tags = Json::object();
  for (const auto& [p, bytes] : bag)
    if (p.rfind("data/", 0) != 0) tags.set(p, bytes);
  return Json::object({{"valid", val.valid}, {"complete", val.complete}, {"tags", tags}, {"verdict", verdict_json(val.verdict)}});
}

inline Json answer(const Json& req) {
  const std::string op = req["op"].text();
  if (op == "audit") return op_audit(req);
  if (op == "complex") return op_complex(req);
  if (op == "metrics") return op_metrics(req);
  if (op == "dynamics") return op_dynamics(req);
  if (op == "rdf") return op_rdf(req);
  if (op == "package") return op_package(req);
  if (op == "all") {
    return Json::object({
        {"audit", op_audit(req)},
        {"complex", op_complex(req)},
        {"metrics", op_metrics(req)},
        {"dynamics", op_dynamics(req)},
        {"rdf", op_rdf(req)},
    });
  }
  throw std::invalid_argument("science::urban_history_corpus: unknown op '" + op + "' (audit, complex, metrics, dynamics, rdf, package, all)");
}

}  // namespace science::urban_history_corpus
