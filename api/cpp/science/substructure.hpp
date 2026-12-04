// science/substructure.hpp: what one system's structure at t says about another's at t + ℓ, searched by any of heuresis's
// algorithms (kinesis's decision 0010).
//
// kinesis/substructure holds the problem: hypotheses (a structure of the source, a structure of the target, a lag, the target's
// history, an optional condition), their assessment on the discovery part of a record, the space's operators, the agglomerative
// path down the source's alphabet and the confirmation part read once. kinesis may not depend on heuresis (its invariant 1), so
// the search is composed here, above both. The composition fixes no algorithm: the space's operators are handed to whichever of
// heuresis's ask–tell optimisers a request names, and what comes back is the same whatever the algorithm was: every distinct
// hypothesis assessed, the best feasible ones by held-out gain, the front of gain against complexity, the run's progress.
//
// Algorithms:
// - "exhaustive": every hypothesis of the enumerable subspace (cells and ordinal structures at their finest, no condition);
// - "random": heuresis::search::RandomSearch over the space's sampler;
// - "genetic": heuresis::genetic::GeneticAlgorithm (tournaments, the space's crossover and mutation);
// - "nsga2": heuresis::multiobjective::Nsga2 on (−G, complexity);
// - "map_elites": heuresis::diversity::MapElites on a grid of (source family, target family, lag, source blocks);
// - "annealing": heuresis::annealing::SimulatedAnnealing with a geometric schedule, the space's mutation as its proposal.
//
// A single-objective algorithm minimises −G + w·complexity (w = "complexity_weight", 0 by default) subject to the feasibility
// deficit; NSGA-II keeps the two apart. An assessment is deterministic in its hypothesis, so it is kept by the hypothesis's text
// and a search that visits a hypothesis twice pays once. The budget ("evaluations") is therefore counted in distinct
// assessments, each costing 1 and a revisit 0 (heuresis's budget of cost), with at most "calls_per_assessment" times as many
// calls, so that a population that has converged on what it has seen ends; "calls" and "assessments" report both.
//
// The gains a search reports are those of the discovery part and are biased upward by the choosing; only "confirm" (or a
// search's "confirm" option) reads the confirmation part, once, with its null, Holm's adjustment and the test's power against a
// declared influence ("effect", bits a step; "not detected" only where the power reaches "power").
//
// Operations (science::substructure::answer):
//   substructure.algorithms   the algorithms and their options
//   substructure.assess       one hypothesis on a setting
//   substructure.search       a search, its result whatever the algorithm; optionally the best confirmed
//   substructure.agglomerate  the path down the source's alphabet of a hypothesis
//   substructure.confirm      hypotheses read once on the confirmation part
//
// A setting is {"source": [[…], …] (channels), "target": …, "condition"?: …, "discovery_end", "folds"?, "concentration"?,
// "min_visits"?, "bounds"?: {…}}; a hypothesis {"source": structure, "target": structure, "lag", "history", "condition"?:
// structure, "condition_lag"?}; a structure {"family": "cells" | "ordinal" | "regions", "channels", "order", "delay", "centres",
// "transition", "blocks"}.

#pragma once

#include "json.hpp"

#include <kinesis/substructure/substructure.hpp>

#include <heuresis/annealing/schedule.hpp>
#include <heuresis/annealing/simulated_annealing.hpp>
#include <heuresis/diversity/archive.hpp>
#include <heuresis/diversity/map_elites.hpp>
#include <heuresis/genetic/algorithm.hpp>
#include <heuresis/multiobjective/nsga2.hpp>
#include <heuresis/search/draws.hpp>
#include <heuresis/search/random_search.hpp>
#include <heuresis/search/run.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace science::substructure {

namespace ks = kinesis::substructure;
namespace hs = heuresis::search;

// ---------------------------------------------------------------------------------------------------------------------------
// Reading and writing
// ---------------------------------------------------------------------------------------------------------------------------

namespace detail {

inline std::size_t count(const Json& j, const char* key, std::size_t fallback) {
  const Json* v = j.find(key);
  if (!v || v->is_null()) return fallback;
  const double x = v->as_number();
  if (!(x >= 0) || x != std::floor(x)) throw std::invalid_argument(std::string("substructure: ") + key + " is a whole number ≥ 0");
  return static_cast<std::size_t>(x);
}

inline double number(const Json& j, const char* key, double fallback) {
  const Json* v = j.find(key);
  return v && !v->is_null() ? v->as_number() : fallback;
}

inline bool flag(const Json& j, const char* key, bool fallback) {
  const Json* v = j.find(key);
  return v && !v->is_null() ? v->as_bool() : fallback;
}

inline std::vector<std::size_t> counts(const Json& j) {
  std::vector<std::size_t> out;
  if (j.is_null()) return out;
  for (const auto& x : j.as_array()) {
    const double v = x.as_number();
    if (!(v >= 0) || v != std::floor(v)) throw std::invalid_argument("substructure: an index is a whole number ≥ 0");
    out.push_back(static_cast<std::size_t>(v));
  }
  return out;
}

inline Json counts_json(const std::vector<std::size_t>& xs) {
  Json a = Json::array();
  for (auto x : xs) a.push(Json(x));
  return a;
}

}  // namespace detail

inline ks::Family family_from(const std::string& s) {
  if (s == "cells") return ks::Family::cells;
  if (s == "ordinal") return ks::Family::ordinal;
  if (s == "regions") return ks::Family::regions;
  throw std::invalid_argument("substructure: a family is cells, ordinal or regions, not " + s);
}

// A record from an array of channels, or from one array of numbers (a single channel).
inline ks::Record record_from(const Json& j) {
  ks::Record r;
  const auto& a = j.as_array();
  if (!a.empty() && a[0].is_number()) {
    std::vector<double> c;
    for (const auto& x : a) c.push_back(x.as_number());
    r.channels.push_back(std::move(c));
    return r;
  }
  for (const auto& ch : a) {
    std::vector<double> c;
    for (const auto& x : ch.as_array()) c.push_back(x.as_number());
    r.channels.push_back(std::move(c));
  }
  return r;
}

inline ks::Bounds bounds_from(const Json& j) {
  ks::Bounds b;
  if (j.is_null()) return b;
  if (const Json* f = j.find("families")) {
    b.families.clear();
    for (const auto& x : f->as_array()) b.families.push_back(family_from(x.as_string()));
  }
  b.max_bins = detail::count(j, "max_bins", b.max_bins);
  b.max_order = detail::count(j, "max_order", b.max_order);
  b.max_dimension = detail::count(j, "max_dimension", b.max_dimension);
  b.max_channels = detail::count(j, "max_channels", b.max_channels);
  b.max_delay = detail::count(j, "max_delay", b.max_delay);
  b.max_centres = detail::count(j, "max_centres", b.max_centres);
  b.transitions = detail::flag(j, "transitions", b.transitions);
  b.max_fine = detail::count(j, "max_fine", b.max_fine);
  b.max_blocks = detail::count(j, "max_blocks", b.max_blocks);
  b.min_lag = detail::count(j, "min_lag", b.min_lag);
  b.max_lag = detail::count(j, "max_lag", b.max_lag);
  b.min_history = detail::count(j, "min_history", b.min_history);
  b.max_history = detail::count(j, "max_history", b.max_history);
  b.conditions = detail::flag(j, "conditions", b.conditions);
  return b;
}

inline ks::Setting setting_from(const Json& j) {
  ks::Setting s;
  s.source = record_from(j["source"]);
  s.target = record_from(j["target"]);
  if (const Json* c = j.find("condition"); c && !c->is_null()) s.condition = record_from(*c);
  s.discovery_end = detail::count(j, "discovery_end", 0);
  if (s.discovery_end == 0) s.discovery_end = s.source.length() * 2 / 3;
  s.folds = detail::count(j, "folds", s.folds);
  s.concentration = detail::number(j, "concentration", s.concentration);
  s.min_visits = detail::count(j, "min_visits", s.min_visits);
  s.bounds = bounds_from(j["bounds"]);
  ks::check_setting(s, "substructure");
  return s;
}

inline ks::Structure structure_from(const Json& j) {
  ks::Structure st;
  st.family = family_from(j["family"].text("cells"));
  if (const Json* c = j.find("channels"); c && !c->is_null()) st.channels = detail::counts(*c);
  st.order = detail::count(j, "order", st.order);
  st.delay = detail::count(j, "delay", st.delay);
  if (const Json* c = j.find("centres")) st.centres = detail::counts(*c);
  st.transition = detail::flag(j, "transition", false);
  if (const Json* b = j.find("blocks")) st.blocks = detail::counts(*b);
  return st;
}

inline Json structure_json(const ks::Structure& st) {
  Json j = Json::object();
  j.set("family", Json(ks::name(st.family)));
  j.set("channels", detail::counts_json(st.channels));
  j.set("order", Json(st.order));
  j.set("delay", Json(st.delay));
  if (!st.centres.empty()) j.set("centres", detail::counts_json(st.centres));
  j.set("transition", Json(st.transition));
  if (!st.blocks.empty()) j.set("blocks", detail::counts_json(st.blocks));
  j.set("text", Json(ks::describe(st)));
  return j;
}

inline ks::Hypothesis hypothesis_from(const Json& j) {
  ks::Hypothesis h;
  h.source = structure_from(j["source"]);
  h.target = structure_from(j["target"]);
  h.lag = detail::count(j, "lag", h.lag);
  h.history = detail::count(j, "history", h.history);
  if (const Json* c = j.find("condition"); c && !c->is_null()) h.condition = structure_from(*c);
  h.condition_lag = detail::count(j, "condition_lag", h.condition_lag);
  return h;
}

inline Json hypothesis_json(const ks::Hypothesis& h) {
  Json j = Json::object();
  j.set("source", structure_json(h.source));
  j.set("target", structure_json(h.target));
  j.set("lag", Json(h.lag));
  j.set("history", Json(h.history));
  if (h.condition) {
    j.set("condition", structure_json(*h.condition));
    j.set("condition_lag", Json(h.condition_lag));
  }
  j.set("text", Json(ks::describe(h)));
  return j;
}

inline Json assessment_json(const ks::Assessment& a) {
  Json j = Json::object();
  j.set("feasible", Json(a.feasible));
  j.set("violation", Json(a.violation));
  if (!a.reason.empty()) j.set("reason", Json(a.reason));
  j.set("gain", Json(a.gain));
  j.set("gain_se", Json(a.gain_se));
  j.set("uncertainty", Json(a.uncertainty));
  j.set("share", Json(a.share));
  j.set("in_sample", Json(a.in_sample));
  j.set("source_blocks", Json(a.source_blocks));
  j.set("target_blocks", Json(a.target_blocks));
  j.set("samples", Json(a.samples));
  j.set("complexity", Json(a.complexity));
  return j;
}

inline Json contribution_json(const ks::Contribution& c, const ks::Hypothesis& h, std::size_t target_alphabet) {
  Json j = Json::object();
  j.set("source_block", Json(static_cast<std::size_t>(c.a)));
  j.set("outcome", Json(static_cast<std::size_t>(c.b)));
  Json past = Json::array();
  const auto ctx = ks::context_symbols(c.c, target_alphabet, h.history, h.condition.has_value());
  for (std::size_t k = 0; k < h.history && k < ctx.size(); k++) past.push(Json(static_cast<double>(ctx[k])));
  j.set("target_past", past);
  if (h.condition && ctx.size() > h.history) j.set("condition_block", Json(static_cast<double>(ctx[h.history])));
  j.set("count", Json(c.count));
  j.set("bits", Json(c.bits));
  return j;
}

inline Json confirmation_json(const ks::Confirmation& c, const ks::Setting& s) {
  Json j = Json::object();
  j.set("hypothesis", hypothesis_json(c.hypothesis));
  j.set("verdict", Json(ks::name(c.verdict)));
  j.set("sentence", Json(c.sentence));
  j.set("gain", Json(c.gain));
  j.set("uncertainty", Json(c.uncertainty));
  j.set("samples", Json(c.samples));
  j.set("p", Json(c.p));
  j.set("p_adjusted", Json(c.p_adjusted));
  j.set("shifts", Json(c.shifts));
  j.set("power", Json(c.power));
  j.set("critical", Json(c.critical));
  Json cs = Json::array();
  if (!c.contributions.empty()) {
    const std::size_t B = ks::symbolize(s.target, c.hypothesis.target, s.discovery_end).alphabet;
    for (const auto& x : c.contributions) cs.push(contribution_json(x, c.hypothesis, B));
  }
  j.set("contributions", cs);
  return j;
}

inline ks::ConfirmOptions confirm_options_from(const Json& j) {
  ks::ConfirmOptions o;
  if (j.is_null()) return o;
  o.shifts = detail::count(j, "shifts", o.shifts);
  o.period = detail::count(j, "period", o.period);
  o.min_shift = detail::count(j, "min_shift", o.min_shift);
  o.alpha = detail::number(j, "alpha", o.alpha);
  o.effect = detail::number(j, "effect", o.effect);
  o.power = detail::number(j, "power", o.power);
  o.min_visits = detail::count(j, "min_visits", o.min_visits);
  o.contributions = detail::count(j, "contributions", o.contributions);
  o.seed = static_cast<std::uint64_t>(detail::count(j, "seed", o.seed));
  return o;
}

// ---------------------------------------------------------------------------------------------------------------------------
// The search
// ---------------------------------------------------------------------------------------------------------------------------

// Assessments kept by the hypothesis's text, in the order first assessed.
class Ledger {
 public:
  explicit Ledger(const ks::Setting& s) : s_(&s) {}

  // The assessment of a hypothesis, and whether this call made it (false: it was kept from an earlier call).
  std::pair<const ks::Assessment*, bool> operator()(const ks::Hypothesis& h) {
    const std::string key = ks::describe(h);
    calls_++;
    if (auto it = index_.find(key); it != index_.end()) return {&entries_[it->second].assessment, false};
    index_.emplace(key, entries_.size());
    entries_.push_back({h, ks::assess(*s_, h)});
    return {&entries_.back().assessment, true};
  }
  const std::vector<ks::Scored>& entries() const { return entries_; }
  std::size_t calls() const { return calls_; }

 private:
  const ks::Setting* s_;
  std::map<std::string, std::size_t> index_;
  std::vector<ks::Scored> entries_;
  std::size_t calls_ = 0;
};

struct Options {
  std::string algorithm = "genetic";
  double evaluations = 400;        // the budget in distinct assessments (a revisit is free)
  double calls_per_assessment = 20; // the most calls, as a multiple of the budget, so that a converged search ends
  std::uint64_t seed = 1;
  std::size_t population = 24;     // μ for genetic and nsga2; initial samples for map_elites
  std::size_t tournament = 2;
  double crossover_rate = 0.7;
  double variation = 0.3;          // map_elites: the share bred by crossover
  double temperature = 0.05;       // annealing: T₀ in bits a sample
  double cooling = 0.98;           // annealing: α
  double complexity_weight = 0;    // w: a single objective is −G + w·complexity
  std::size_t keep = 5;            // the best feasible hypotheses returned
};

inline Options options_from(const Json& j) {
  Options o;
  if (j.is_null()) return o;
  o.algorithm = j["name"].text(o.algorithm);
  o.evaluations = detail::number(j, "evaluations", o.evaluations);
  o.calls_per_assessment = detail::number(j, "calls_per_assessment", o.calls_per_assessment);
  o.seed = static_cast<std::uint64_t>(detail::count(j, "seed", static_cast<std::size_t>(o.seed)));
  o.population = detail::count(j, "population", o.population);
  o.tournament = detail::count(j, "tournament", o.tournament);
  o.crossover_rate = detail::number(j, "crossover_rate", o.crossover_rate);
  o.variation = detail::number(j, "variation", o.variation);
  o.temperature = detail::number(j, "temperature", o.temperature);
  o.cooling = detail::number(j, "cooling", o.cooling);
  o.complexity_weight = detail::number(j, "complexity_weight", o.complexity_weight);
  o.keep = detail::count(j, "keep", o.keep);
  if (!(o.evaluations >= 1)) throw std::invalid_argument("substructure: a search has a budget of at least one assessment");
  if (!(o.calls_per_assessment >= 1)) throw std::invalid_argument("substructure: at least one call per assessment");
  return o;
}

// What a run gives, whatever its algorithm.
struct Result {
  std::string algorithm;
  std::size_t calls = 0;                 // evaluations asked
  std::vector<ks::Scored> assessed;      // distinct hypotheses, in the order first assessed
  std::vector<std::size_t> best;         // indices into assessed: feasible, by held-out gain
  std::vector<std::size_t> front;        // indices into assessed: gain against complexity
  std::vector<std::pair<std::size_t, double>> progress;  // (calls, best feasible gain) at each improvement
  std::string ending;
  std::size_t space_cells = 0, cells_filled = 0;  // map_elites
};

namespace detail {

inline const char* ending_name(hs::Ending e) {
  switch (e) {
    case hs::Ending::budget: return "budget";
    case hs::Ending::target: return "target";
    case hs::Ending::stopped: return "stopped";
    case hs::Ending::stalled: return "stalled";
    case hs::Ending::error: return "error";
  }
  return "?";
}

// The evaluation of a hypothesis for heuresis: one objective or two, the deficit as a constraint, the descriptors.
// It costs 1 when the hypothesis was assessed for it and 0 when the assessment was kept from an earlier call.
inline hs::Evaluation evaluation_of(const ks::Assessment& a, bool fresh, bool two, double w) {
  hs::Evaluation e;
  e.cost = fresh ? 1 : 0;
  e.objectives = two ? ks::minimised(a) : std::vector<double>{-a.gain + w * a.complexity};
  e.constraints = {a.violation};
  e.descriptors = a.descriptors;
  return e;
}

template <class A>
std::string drive(A& algorithm, Ledger& ledger, const Options& o, bool two) {
  auto f = [&](const ks::Hypothesis& h) {
    const auto [a, fresh] = ledger(h);
    return evaluation_of(*a, fresh, two, o.complexity_weight);
  };
  hs::Budget budget;
  budget.cost = o.evaluations;
  budget.evaluations = std::ceil(o.evaluations * o.calls_per_assessment);
  const auto out = hs::run(algorithm, f, budget);
  if (out.ending == hs::Ending::error) throw std::runtime_error("substructure: the search failed: " + out.error);
  return ending_name(out.ending);
}

}  // namespace detail

inline Result search(const ks::Setting& s, const Options& o) {
  const ks::Space space(s);
  Ledger ledger(s);
  Result r;
  r.algorithm = o.algorithm;
  const hs::Draws draws(o.seed);
  auto sample = [&space](calx::random::Stream& st) { return space.sample(st); };
  auto mutate = [&space](const ks::Hypothesis& h, calx::random::Stream& st) { return space.mutate(h, st); };
  auto cross = [&space](const ks::Hypothesis& x, const ks::Hypothesis& y, calx::random::Stream& st) { return space.crossover(x, y, st); };

  if (o.algorithm == "exhaustive") {
    for (const auto& h : space.enumerate(static_cast<std::size_t>(o.evaluations))) ledger(h);
    r.ending = "exhausted";
  } else if (o.algorithm == "random") {
    hs::RandomSearch<ks::Hypothesis> a(sample, draws);
    r.ending = detail::drive(a, ledger, o, false);
  } else if (o.algorithm == "genetic") {
    heuresis::genetic::GaOptions g;
    g.mu = std::max<std::size_t>(2, o.population);
    g.tournament = std::max<std::size_t>(1, o.tournament);
    g.crossover_rate = o.crossover_rate;
    heuresis::genetic::GeneticAlgorithm<ks::Hypothesis> a({sample, mutate, cross}, g, draws);
    r.ending = detail::drive(a, ledger, o, false);
  } else if (o.algorithm == "nsga2") {
    heuresis::multiobjective::Kernels<ks::Hypothesis> k;
    k.initialise = sample;
    k.crossover = [cross, rate = o.crossover_rate](const ks::Hypothesis& x, const ks::Hypothesis& y, calx::random::Stream& st) {
      if (st.uniform() >= rate) return std::make_pair(x, y);
      return cross(x, y, st);
    };
    k.mutate = mutate;
    heuresis::multiobjective::Nsga2<ks::Hypothesis> a(std::move(k), std::max<std::size_t>(2, o.population), draws);
    r.ending = detail::drive(a, ledger, o, true);
  } else if (o.algorithm == "map_elites") {
    const auto& b = space.bounds();
    const double lags = static_cast<double>(b.max_lag - b.min_lag + 1);
    const std::size_t blocks = std::max<std::size_t>(1, b.max_blocks - 1);
    heuresis::diversity::Grid grid({-0.5, -0.5, static_cast<double>(b.min_lag) - 0.5, 1.5},
                                   {2.5, 2.5, static_cast<double>(b.max_lag) + 0.5, static_cast<double>(b.max_blocks) + 0.5},
                                   {3, 3, static_cast<std::size_t>(lags), blocks});
    heuresis::diversity::Kernels<ks::Hypothesis> k;
    k.initialise = sample;
    k.mutate = mutate;
    k.vary = [cross](const ks::Hypothesis& x, const ks::Hypothesis& y, calx::random::Stream& st) { return cross(x, y, st).first; };
    using ME = heuresis::diversity::MapElites<ks::Hypothesis, heuresis::diversity::Grid>;
    typename ME::Options mo;
    mo.initial = std::max<std::size_t>(1, o.population);
    mo.variation_probability = o.variation;
    ME a(std::move(k), grid, mo, draws);
    r.ending = detail::drive(a, ledger, o, false);
    r.space_cells = a.archive().cells();
    r.cells_filled = a.archive().size();
  } else if (o.algorithm == "annealing") {
    heuresis::annealing::SimulatedAnnealing<ks::Hypothesis> a(sample, mutate, heuresis::annealing::Schedule::geometric(o.temperature, o.cooling), draws);
    r.ending = detail::drive(a, ledger, o, false);
  } else {
    throw std::invalid_argument("substructure: no algorithm " + o.algorithm +
                                " (exhaustive, random, genetic, nsga2, map_elites, annealing)");
  }

  r.calls = ledger.calls();
  r.assessed = ledger.entries();
  // progress in the order first assessed: the best feasible gain as each distinct hypothesis came
  double best = -std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < r.assessed.size(); i++) {
    const auto& a = r.assessed[i].assessment;
    if (a.feasible && a.gain > best) {
      best = a.gain;
      r.progress.push_back({i + 1, best});
    }
  }
  std::vector<std::size_t> order;
  for (std::size_t i = 0; i < r.assessed.size(); i++)
    if (r.assessed[i].assessment.feasible) order.push_back(i);
  std::stable_sort(order.begin(), order.end(),
                   [&](std::size_t x, std::size_t y) { return r.assessed[x].assessment.gain > r.assessed[y].assessment.gain; });
  if (order.size() > o.keep) order.resize(o.keep);
  r.best = std::move(order);
  r.front = ks::front(r.assessed);
  return r;
}

// ---------------------------------------------------------------------------------------------------------------------------
// The operations
// ---------------------------------------------------------------------------------------------------------------------------

inline Json scored_json(const ks::Scored& x) {
  Json j = Json::object();
  j.set("hypothesis", hypothesis_json(x.hypothesis));
  j.set("assessment", assessment_json(x.assessment));
  return j;
}

inline Json algorithms() {
  auto entry = [](const char* name, const char* heuresis, const char* objective, const char* options) {
    return Json::object({{"name", Json(name)}, {"heuresis", Json(heuresis)}, {"objective", Json(objective)}, {"options", Json(options)}});
  };
  Json a = Json::array();
  a.push(entry("exhaustive", "—", "every enumerable hypothesis", "evaluations (the limit)"));
  a.push(entry("random", "search::RandomSearch", "−G + w·complexity", "evaluations, seed, complexity_weight"));
  a.push(entry("genetic", "genetic::GeneticAlgorithm", "−G + w·complexity", "evaluations, seed, population, tournament, crossover_rate, complexity_weight"));
  a.push(entry("nsga2", "multiobjective::Nsga2", "(−G, complexity)", "evaluations, seed, population, crossover_rate"));
  a.push(entry("map_elites", "diversity::MapElites", "−G + w·complexity over (source family, target family, lag, source blocks)",
               "evaluations, seed, population (initial samples), variation, complexity_weight"));
  a.push(entry("annealing", "annealing::SimulatedAnnealing", "−G + w·complexity", "evaluations, seed, temperature, cooling, complexity_weight"));
  return Json::object({{"algorithms", a},
                       {"note", Json("Every algorithm drives the same space's operators and the same assessment; the result is the "
                                     "same kind of thing whatever the algorithm. Gains are of the discovery part, biased upward by "
                                     "the choosing; only confirmation reads the rest of the record.")}});
}

inline Json answer(const Json& r) {
  const std::string op = r["op"].text();
  if (op == "substructure.algorithms") return algorithms();
  if (op == "substructure.assess") {
    const auto s = setting_from(r["setting"]);
    const auto h = hypothesis_from(r["hypothesis"]);
    return Json::object({{"hypothesis", hypothesis_json(h)}, {"assessment", assessment_json(ks::assess(s, h))}});
  }
  if (op == "substructure.agglomerate") {
    const auto s = setting_from(r["setting"]);
    const auto h = hypothesis_from(r["hypothesis"]);
    const auto path = ks::agglomerate(s, h);
    Json steps = Json::array();
    for (const auto& m : path) {
      Json j = Json::object();
      j.set("blocks", detail::counts_json(m.blocks));
      j.set("count", Json(m.count));
      j.set("in_sample", Json(m.in_sample));
      j.set("hypothesis", hypothesis_json(m.hypothesis));
      j.set("assessment", assessment_json(m.assessment));
      steps.push(j);
    }
    const std::size_t b = ks::best_held_out(path);
    Json out = Json::object({{"path", steps}});
    out.set("best", b < path.size() ? Json(b) : Json(nullptr));
    return out;
  }
  if (op == "substructure.confirm") {
    const auto s = setting_from(r["setting"]);
    std::vector<ks::Hypothesis> hs;
    for (const auto& h : r["hypotheses"].as_array()) hs.push_back(hypothesis_from(h));
    const auto cs = ks::confirm(s, hs, confirm_options_from(r["options"]));
    Json a = Json::array();
    for (const auto& c : cs) a.push(confirmation_json(c, s));
    return Json::object({{"confirmations", a}});
  }
  if (op == "substructure.search") {
    const auto s = setting_from(r["setting"]);
    const auto o = options_from(r["algorithm"]);
    const Result res = search(s, o);
    Json out = Json::object();
    out.set("algorithm", Json(res.algorithm));
    out.set("ending", Json(res.ending));
    out.set("calls", Json(res.calls));
    out.set("assessments", Json(res.assessed.size()));
    Json best = Json::array();
    for (auto i : res.best) best.push(scored_json(res.assessed[i]));
    out.set("best", best);
    Json front = Json::array();
    for (auto i : res.front) front.push(scored_json(res.assessed[i]));
    out.set("front", front);
    Json progress = Json::array();
    for (const auto& [n, g] : res.progress) progress.push(Json::array({Json(n), Json(g)}));
    out.set("progress", progress);
    if (o.algorithm == "map_elites") {
      out.set("cells", Json(res.space_cells));
      out.set("cells_filled", Json(res.cells_filled));
    }
    if (detail::flag(r, "everything", false)) {
      Json all = Json::array();
      for (const auto& x : res.assessed) all.push(scored_json(x));
      out.set("assessed", all);
    }
    if (const Json* c = r.find("confirm"); c && !c->is_null()) {
      std::vector<ks::Hypothesis> kept;
      for (auto i : res.best) kept.push_back(res.assessed[i].hypothesis);
      Json a = Json::array();
      if (!kept.empty()) {
        for (const auto& x : ks::confirm(s, kept, confirm_options_from(*c))) a.push(confirmation_json(x, s));
      }
      out.set("confirmations", a);
    }
    return out;
  }
  throw std::invalid_argument("substructure: no operation " + op);
}

}  // namespace science::substructure
