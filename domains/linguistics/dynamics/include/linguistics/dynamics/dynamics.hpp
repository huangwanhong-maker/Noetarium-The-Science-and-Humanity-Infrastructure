// The relational dynamics of a corpus (ADR 0215): how the relations its items attest come, last and gather in place.
//
// EVENTS. Each admitted attestation that a relation holds or begins is a relational event (s, o, t): at t, an item attests that s
// stands in the relation to o. The events of chosen relations are fitted by a relational event model, Butts's partial likelihood
// over the dyads at risk, by nomos's `relational` (Butts 2008, A relational event framework for social action, Sociological
// Methodology 38, 155–200): the rate at which s is next attested to relate to o rises or falls with how often it was before
// (inertia), how active s and how popular o have been, how recently, and with declared covariates; here also the nearness of s's
// place to o's. Agents relating to things are two-mode (senders and receivers apart); agents relating to agents are one-mode,
// where reciprocity and transitivity apply. *Caveat.* The events are attestations, not the relations themselves: a model of them
// models what was said and recorded, which is the corpus's register.
//
// LIVES. Each span over which a relation holds (corpus::spans) is a life: ended when the corpus attests its end, censored at the
// end of the record otherwise; their survival is read by Kaplan and Meier's estimator (peira's `survival`).
//
// STATE. The relational state read at a series of instants (the relations that hold and are contested, the agents and things they
// join, the mean degree), and the relations that hold at an instant gathered by the H3 cell of the place where what decides them
// was said, with Moran's I of their counts.

#pragma once

#include <linguistics/corpus/corpus.hpp>

#include <nomos/relational/events.hpp>
#include <peira/survival/survival.hpp>
#include <tyche/spatial/autocorrelation.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linguistics::dynamics {

using corpus::Corpus;
using corpus::Key;
using corpus::Layer;

struct EventSet {
  std::vector<std::string> senders, receivers;  // the entities, numbered as the events number them
  std::vector<nomos::relational::Event> events;  // times in days since the first event
  std::vector<std::string> attestations;         // the attestation behind each event
  nomos::relational::RiskSet risk;
  double epoch = 0;                              // the first event's time, seconds since 1970
  bool one_mode = false;
};

// The relational events of chosen relations (all when none is named): each admitted attestation that one holds or begins, at its
// valid time's start, in order of time. One mode when every sender and receiver is an agent and `one_mode` is asked.
inline EventSet events(const Corpus& c, const std::set<std::string>& relations = {}, const Layer& L = {}, bool one_mode = false) {
  EventSet out;
  out.one_mode = one_mode;
  struct Raw { double t; std::string s, o, id; };
  std::vector<Raw> raw;
  for (const auto& a : c.attestations) {
    if (!relations.empty() && !relations.count(a.relation)) continue;
    if (!corpus::positive(a.change) || !corpus::admitted(c, a, L)) continue;
    raw.push_back({corpus::valid_time(c, a).start, a.subject, a.object, a.id});
  }
  std::stable_sort(raw.begin(), raw.end(), [](const Raw& x, const Raw& y) { return x.t < y.t; });
  std::map<std::string, std::size_t> si, ri;
  const auto index = [](std::map<std::string, std::size_t>& m, std::vector<std::string>& v, const std::string& id) {
    auto it = m.find(id);
    if (it != m.end()) return it->second;
    m[id] = v.size();
    v.push_back(id);
    return v.size() - 1;
  };
  if (one_mode) {
    for (const auto& r : raw) { index(si, out.senders, r.s); index(si, out.senders, r.o); }
    out.receivers = out.senders;
  } else {
    for (const auto& r : raw) { index(si, out.senders, r.s); index(ri, out.receivers, r.o); }
  }
  out.epoch = raw.empty() ? 0 : raw.front().t;
  for (const auto& r : raw) {
    const std::size_t s = si.at(r.s), o = one_mode ? si.at(r.o) : ri.at(r.o);
    if (one_mode && s == o) continue;
    out.events.push_back({(r.t - out.epoch) / 86400.0, s, o, 1});
    out.attestations.push_back(r.id);
  }
  out.risk = one_mode ? nomos::relational::RiskSet::one_mode(out.senders.size()) : nomos::relational::RiskSet::two_mode(out.senders.size(), out.receivers.size());
  return out;
}

// The nearness of each sender's place to each receiver's, −log(1 + d/1 km), as a dyadic covariate; 0 where either has no place.
inline nomos::relational::Covariate nearness(const Corpus& c, const EventSet& e) {
  nomos::relational::Covariate cov;
  cov.of = nomos::relational::Covariate::Of::dyad;
  cov.name = "nearness";
  cov.values.assign(e.senders.size() * e.receivers.size(), 0.0);
  for (std::size_t s = 0; s < e.senders.size(); s++)
    for (std::size_t r = 0; r < e.receivers.size(); r++) {
      const auto* a = c.entity(e.senders[s]);
      const auto* b = c.entity(e.receivers[r]);
      if (a && b && a->place.known && b->place.known) cov.values[s * e.receivers.size() + r] = -std::log1p(distance_m(a->place, b->place) / 1000.0);
    }
  return cov;
}

struct Model {
  EventSet events;
  nomos::relational::Specification specification;
  nomos::relational::Fit fit;
  nomos::relational::Ranking ranking;  // of the events held out, when asked
  std::size_t held_out = 0;
};

// A relational event model of the corpus's events: fitted on the first share of them, its ranking judged on the rest.
inline Model model(const Corpus& c, const nomos::relational::Specification& spec, const std::set<std::string>& relations = {}, const Layer& L = {},
                   bool one_mode = false, double train_share = 1.0, std::size_t sample = 0, std::uint64_t seed = 1) {
  Model m;
  m.events = events(c, relations, L, one_mode);
  m.specification = spec;
  const std::size_t n = m.events.events.size();
  const std::size_t cut = std::clamp<std::size_t>(static_cast<std::size_t>(std::floor(train_share * static_cast<double>(n))), 1, n);
  m.fit = nomos::relational::fit(m.events.events, m.events.risk, spec, sample, seed, 0, cut);
  if (cut < n) {
    m.ranking = nomos::relational::assess(m.events.events, m.events.risk, spec, m.fit.choice.beta, cut, n);
    m.held_out = n - cut;
  }
  return m;
}

// ---- lives ---------------------------------------------------------------------------------------------------------------------

struct Life {
  Key key;
  double start = 0, duration = 0;  // seconds
  bool ended = false;              // false: censored at the end of the record
};

struct Lives {
  std::vector<Life> lives;
  peira::survival::KaplanMeier survival;  // in days
};

// The lives of the relations of chosen kinds: every maximal run of spans over which one holds or is contested, with at least one
// span where it holds, ended or censored at `record_end`. A contest within a life does not end it: testimony that disagrees
// about a spell is no evidence that the relation stopped.
inline Lives lives(const Corpus& c, double record_end, const std::set<std::string>& relations = {}, const Layer& L = {}) {
  Lives out;
  std::vector<double> t;
  std::vector<int> ev;
  const auto close = [&](const Key& k, double start, double end, bool held) {
    if (!held || start > record_end) return;
    Life l;
    l.key = k;
    l.start = start;
    l.ended = std::isfinite(end) && end <= record_end;
    l.duration = (l.ended ? end : record_end) - start;
    out.lives.push_back(l);
    t.push_back(l.duration / 86400.0);
    ev.push_back(l.ended ? 1 : 0);
  };
  for (const auto& k : corpus::relations(c)) {
    if (!relations.empty() && !relations.count(k.relation)) continue;
    bool open = false, held = false;
    double start = 0, end = 0;
    for (const auto& s : corpus::spans(c, k, L)) {  // spans of holds and contested, in order of time
      if (open && s.start == end) {
        end = s.end;
        held |= s.state == corpus::State::holds;
        continue;
      }
      if (open) close(k, start, end, held);
      open = true;
      start = s.start;
      end = s.end;
      held = s.state == corpus::State::holds;
    }
    if (open) close(k, start, end, held);
  }
  if (!t.empty()) out.survival = peira::survival::kaplan_meier(t, ev);
  return out;
}

// ---- the state over time --------------------------------------------------------------------------------------------------------

struct Snapshot {
  double t = 0;
  std::size_t holds = 0, contested = 0;
  std::size_t subjects = 0, objects = 0;
  double mean_degree = 0;  // relations holding per subject
};

inline std::vector<Snapshot> trajectory(const Corpus& c, const std::vector<double>& times, const Layer& L = {}, const std::set<std::string>& relations = {}) {
  std::vector<Snapshot> out;
  for (double t : times) {
    Snapshot s;
    s.t = t;
    std::set<std::string> subj, obj;
    for (const auto& e : corpus::graph_at(c, t, L, true)) {
      if (!relations.empty() && !relations.count(e.key.relation)) continue;
      if (e.reading.state == corpus::State::contested) { s.contested++; continue; }
      s.holds++;
      subj.insert(e.key.subject);
      obj.insert(e.key.object);
    }
    s.subjects = subj.size();
    s.objects = obj.size();
    s.mean_degree = subj.empty() ? 0 : static_cast<double>(s.holds) / static_cast<double>(subj.size());
    out.push_back(s);
  }
  return out;
}

struct Field {
  int resolution = 9;
  std::vector<std::uint64_t> cells;
  std::vector<double> relations;  // holding at t, decided by what was said in the cell
  tyche::spatial::Moran moran;
  bool tested = false;
};

// The relations that hold at t, gathered by the H3 cell where the attestation that decides each was said.
inline Field field(const Corpus& c, double t, int resolution = 9, const Layer& L = {}, const std::set<std::string>& relations = {}, std::size_t k = 4,
                   std::size_t permutations = 999) {
  Field f;
  f.resolution = resolution;
  std::map<std::uint64_t, double> by;
  for (const auto& e : corpus::graph_at(c, t, L)) {
    if (!relations.empty() && !relations.count(e.key.relation)) continue;
    const corpus::Item* where = nullptr;
    for (const auto& id : e.reading.for_) {
      const auto* a = c.attestation(id);
      if (const auto* i = a ? c.item(a->item) : nullptr; i && i->place.known) { where = i; break; }
    }
    if (where) by[cell(where->place, resolution)] += 1;
  }
  std::vector<double> x, y;
  const Place origin = by.empty() ? Place{} : centre(by.begin()->first);
  for (const auto& [h, n] : by) {
    f.cells.push_back(h);
    f.relations.push_back(n);
    const auto [mx, my] = local_metres(origin, centre(h));
    x.push_back(mx);
    y.push_back(my);
  }
  double lo = 1e300, hi = -1e300;
  for (double v : f.relations) { lo = std::min(lo, v); hi = std::max(hi, v); }
  if (f.cells.size() >= 4 && hi > lo) {
    f.moran = tyche::spatial::morans_i(f.relations, tyche::spatial::k_nearest_weights(x, y, std::min(k, f.cells.size() - 1)), permutations, 20261205);
    f.tested = true;
  }
  return f;
}

}  // namespace linguistics::dynamics
