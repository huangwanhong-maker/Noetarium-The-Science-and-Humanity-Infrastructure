// The regimes of norm formation, run in nomos's model of formation and read by nomos's profile (ADR 0210, nomos's decision 0021).
//
// Each regime of the three-register formalism (Huang 2026, manuscript) is produced by a declared setting of the discrete model:
// agents who read a sample of the record of acts (Young's adaptive play), sanctions, scribes who write carriers and votes that adopt
// them, carriers imposed and enforced, the ground changing. The profile then reads each run's record as it would read any record:
// the regime is named by the marks the record shows, not by the setting that produced it. Writes regimes.json beside this file.
//
// Build and run with run.sh beside this file (it also draws the figures); by hand: g++ -std=c++20 -O2 with every include directory
// of calx, morphe, physis, tyche and nomos, then ./regimes <out.json>.

#include <nomos/norms/formation.hpp>
#include <nomos/norms/levels.hpp>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace nomos::norms;
using namespace nomos::norms::formation;

namespace {

Game stag_hunt() { return Game{{{4, 0}, {3, 3}}}; }   // 0 stag, 1 hare: stag pays, hare is safe (risk-dominant)
Game hare_pays() { return Game{{{1, 0}, {0, 4}}}; }
Game coordination() { return Game{{{4, 0}, {0, 1}}}; }
Game symmetric() { return Game{{{1, 0}, {0, 1}}}; }

std::string q(const std::string& s) {
  std::string o = "\"";
  for (char c : s) o += c == '"' ? std::string("\\\"") : std::string(1, c);
  return o + "\"";
}
std::string num(double x) {
  if (std::isnan(x)) return "null";
  char b[32];
  std::snprintf(b, sizeof b, "%.6g", x);
  return b;
}

struct Regime {
  std::string name, register_name, paper, setting;
  Run run;
  std::vector<std::pair<std::string, Profile>> profiles;
};

std::string json(const Regime& r) {
  std::ostringstream o;
  o << "{" << q("name") << ":" << q(r.name) << "," << q("paper") << ":" << q(r.paper) << "," << q("setting") << ":" << q(r.setting) << ",";
  o << q("refused") << ":" << r.run.refused << "," << q("sanctions") << ":" << r.run.sanctions << "," << q("proposals") << ":" << r.run.proposals << ","
    << q("adopted") << ":" << r.run.adopted << ",";
  o << q("inscriptions") << ":[";
  for (std::size_t i = 0; i < r.run.inscriptions.size(); i++) {
    const auto& x = r.run.inscriptions[i];
    o << (i ? "," : "") << "{" << q("action") << ":" << x.action << "," << q("period") << ":" << x.period << "," << q("how") << ":" << q(x.how) << "}";
  }
  o << "]," << q("trace") << ":[";
  for (std::size_t i = 0; i < r.run.trace.size(); i++) {
    const auto& t = r.run.trace[i];
    o << (i ? "," : "") << "[" << t.period << "," << num(t.shares[0][0]) << "," << t.carrier[0] << "," << (t.enforcing ? 1 : 0) << "]";
  }
  o << "]," << q("profiles") << ":[";
  for (std::size_t i = 0; i < r.profiles.size(); i++) {
    const auto& [label, p] = r.profiles[i];
    o << (i ? "," : "") << "{" << q("constraint") << ":" << q(label) << "," << q("applicable") << ":" << p.applicable << "," << q("compliance") << ":" << num(p.compliance)
      << "," << q("low") << ":" << num(p.low) << "," << q("refused") << ":" << p.refused_violating << "," << q("violations") << ":" << p.violations << ","
      << q("answered") << ":" << p.violations_answered << "," << q("written") << ":" << (p.written ? "true" : "false") << "," << q("trend") << ":" << q(p.trend) << ","
      << q("windows") << ":[";
    for (std::size_t w = 0; w < p.windows.size(); w++)
      o << (w ? "," : "") << "[" << num(p.windows[w].compliance) << "," << num(p.windows[w].refused_share) << "]";
    o << "]," << q("registers") << ":[";
    for (std::size_t w = 0; w < p.windows.size(); w++) o << (w ? "," : "") << q(p.windows[w].registers());
    o << "]," << q("marks") << ":[";
    for (std::size_t m = 0; m < p.marks.size(); m++) o << (m ? "," : "") << q(p.marks[m]);
    o << "]}";
  }
  o << "]}";
  return o.str();
}

Options windows(std::size_t w = 4) {
  Options o;
  o.windows = w;
  return o;
}

}  // namespace

int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : "regimes.json";
  std::vector<Regime> regimes;
  std::string contest_spans = "[]";
  Kind k;
  k.sample = 3, k.error = 0.05;

  // 1. A custom: a convention kept by what agents expect of each other, unanswered and unwritten.
  {
    Setting set;
    set.situations = {stag_hunt()};
    set.population = {{k, 20}};
    set.initial = {std::vector<std::size_t>(10, 1)};
    set.periods = 4000;
    Regime r{"custom", "relational", "pre-symbolic tacit equilibrium (no answers)", "stag hunt; 20 agents, k = 3, ε = 0.05; no scribe, no sanction", run(set), {}};
    Options o = windows();
    o.response = Response{Pattern{{"kind", "sanction"}}, true, 6};
    r.profiles.push_back({"in situation 0, the act is hare", profile(r.run.record, convention(0, 1), {}, o)});
    regimes.push_back(std::move(r));
  }
  // 2. A tacit norm: the same with five vengeful elders.
  {
    Kind elder = k;
    elder.name = "elder", elder.vengefulness = 1;
    Setting set;
    set.situations = {stag_hunt()};
    set.population = {{k, 15}, {elder, 5}};
    set.sanction = 2, set.observe = 0.5;
    set.initial = {std::vector<std::size_t>(10, 1)};
    set.periods = 4000;
    Regime r{"tacit norm", "relational", "pre-symbolic tacit equilibrium (answered)", "as the custom, with 5 elders who sanction a departure seen (chance 0.5) at a cost of 2", run(set), {}};
    Options o = windows();
    o.response = Response{Pattern{{"kind", "sanction"}}, true, 6};
    r.profiles.push_back({"in situation 0, the act is hare", profile(r.run.record, convention(0, 1), {}, o)});
    regimes.push_back(std::move(r));
  }
  // 3. Bottom-up crystallisation: an attuned scribe writes what is done; the assembly adopts it.
  {
    Kind kk = k;
    kk.error = 0.03;
    Setting set;
    set.situations = {coordination()};
    set.population = {{kk, 20}};
    Scribe attuned;
    attuned.every = 100, attuned.reads = 30, attuned.threshold = 0.8;
    set.scribes = {attuned};
    set.periods = 3000;
    Regime r{"written and followed", "manifest", "bottom-up crystallisation", "coordination game (4, 1); ε = 0.03; an attuned scribe every 100 periods, reading 30, threshold 0.8", run(set), {}};
    const std::size_t a = r.run.inscriptions.empty() ? 0 : r.run.inscriptions.back().action;
    r.profiles.push_back({"in situation 0, the act is the one written", profile(r.run.record, convention(0, a), carriers(r.run), windows())});
    regimes.push_back(std::move(r));
  }
  // 4. A dead letter: a carrier of stag imposed against a memory of hare, unenforced, valued by no one.
  Setting imposed;
  imposed.situations = {stag_hunt()};
  imposed.population = {{k, 20}};
  imposed.initial = {std::vector<std::size_t>(10, 1)};
  imposed.imposed = {{0, 0}};
  imposed.periods = 4000;
  {
    Regime r{"dead letter", "manifest", "dead-letter directive", "stag hunt; a carrier of stag imposed against a memory of hare; not enforced; no one values it", run(imposed), {}};
    r.profiles.push_back({"in situation 0, the act is stag", profile(r.run.record, convention(0, 0), carriers(r.run), windows())});
    regimes.push_back(std::move(r));
  }
  // 5. Directive capture: the same carrier enforced (what is refused leaves no trace in what others read).
  Setting enforced = imposed;
  enforced.enforce = true;
  {
    Regime r{"captured", "manifest → ontological", "top-down directive capture", "as the dead letter, enforced: an act against the carrier is refused", run(enforced), {}};
    r.profiles.push_back({"in situation 0, the act is stag", profile(r.run.record, convention(0, 0), carriers(r.run), windows())});
    regimes.push_back(std::move(r));
  }
  // 6. A zombie: enforcement ended at period 4001, conduct returns to hare, the carrier stays.
  {
    Setting lifted = enforced;
    lifted.periods = 8000;
    lifted.switches = {{4001, false}};
    Regime r{"zombie", "manifest", "decoupled retentive (zombie) norm", "as the capture; enforcement ends at period 4001", run(lifted), {}};
    r.profiles.push_back({"in situation 0, the act is stag", profile(r.run.record, convention(0, 0), carriers(r.run), windows())});
    regimes.push_back(std::move(r));
    Setting valued = lifted;
    valued.population[0].first.carrier_motive = 2;
    Regime v{"internalised", "relational", "back-action: the carrier held as one's own (γ_{M→R} > 0)", "as the zombie, the agents valuing compliance with the carrier at 2", run(valued), {}};
    v.profiles.push_back({"in situation 0, the act is stag", profile(v.run.record, convention(0, 0), carriers(v.run), windows())});
    regimes.push_back(std::move(v));
  }
  // 7. Interpretive capture: the ground changes so that hare pays; an anchored scribe keeps stag, an attuned one writes hare.
  {
    Kind kk = k;
    kk.error = 0.03;
    Setting shift;
    shift.situations = {coordination()};
    shift.population = {{kk, 20}};
    shift.initial = {std::vector<std::size_t>(10, 0)};
    shift.changes = {{3001, {hare_pays()}}};
    shift.periods = 9000;
    Scribe anchored;
    anchored.every = 100, anchored.reads = 30, anchored.threshold = 0.8, anchored.anchoring = 2, anchored.name = "archivist";
    shift.scribes = {anchored};
    Regime a{"interpretive capture", "manifest", "interpretive capture (a corpus-anchored interpreter)", "coordination game, changing at 3001 so that the other act pays; a scribe anchored on its archive (anchoring 2)", run(shift), {}};
    a.profiles.push_back({"in situation 0, the act is the first", profile(a.run.record, convention(0, 0), carriers(a.run), windows(6))});
    regimes.push_back(std::move(a));
    Scribe attuned = anchored;
    attuned.anchoring = 0, attuned.name = "scribe";
    shift.scribes = {attuned};
    Regime t{"attuned rewriting", "manifest", "an interpreter attuned to conduct", "as the interpretive capture, the scribe attuned (anchoring 0)", run(shift), {}};
    // read where the second carrier was in force: the record cut to its span
    Record span;
    const long long from = t.run.inscriptions.empty() ? 0 : t.run.inscriptions.back().from;
    for (const auto& e : t.run.record.events)
      if (static_cast<long long>(e.index) >= from) span.events.push_back(e);
    t.profiles.push_back({"in situation 0, the act is the second (where it was written)", profile(span, convention(0, 1), carriers(t.run), windows(6))});
    regimes.push_back(std::move(t));
  }
  // 8. Contestation: the carrier follows conduct (an attuned scribe) and conduct flees the carrier (agents who value defying it).
  {
    Kind contrarian = k;
    contrarian.name = "contrarian", contrarian.carrier_motive = -2;
    Setting set;
    set.situations = {symmetric()};
    set.population = {{contrarian, 20}};
    Scribe attuned;
    attuned.every = 200, attuned.reads = 20, attuned.threshold = 0.8;
    set.scribes = {attuned};
    set.periods = 6000;
    Regime r{"contested", "relational ⇄ manifest", "antagonistic coupling (γ_{R→M} > 0, γ_{M→R} < 0): contestation",
             "symmetric coordination (1, 1); 20 agents valuing defiance of the carrier at −2; an attuned scribe every 200 periods", run(set, 25), {}};
    r.profiles.push_back({"in situation 0, the act is the first", profile(r.run.record, convention(0, 0), carriers(r.run), windows(30))});
    // Compliance with the carrier in force, in the first and the last fifth of each carrier's span.
    std::ostringstream o;
    o << "[";
    const auto& ins = r.run.inscriptions;
    for (std::size_t i = 0; i < ins.size(); i++) {
      const long long from = ins[i].from, until = i + 1 < ins.size() ? ins[i + 1].from : static_cast<long long>(r.run.record.events.size());
      std::vector<int> c;
      for (const auto& e : r.run.record.events)
        if (static_cast<long long>(e.index) >= from && static_cast<long long>(e.index) < until && e.value("kind") == "act" && e.done())
          c.push_back(e.value("action") == std::to_string(ins[i].action));
      if (c.size() < 10) continue;
      const std::size_t n = c.size() / 5;
      double head = 0, tail = 0;
      for (std::size_t j = 0; j < n; j++) head += c[j], tail += c[c.size() - 1 - j];
      o << (o.tellp() > 1 ? "," : "") << "[" << num(head / n) << "," << num(tail / n) << "]";
    }
    o << "]";
    contest_spans = o.str();
    regimes.push_back(std::move(r));
  }
  // 9. Manifestation at constant relational state: agents coupled to no carrier; two scribes differing only in their threshold.
  std::string horizon;
  {
    Kind kk = k;
    kk.error = 0.3;
    Setting set;
    set.situations = {coordination()};
    set.population = {{kk, 20}};
    set.periods = 3000;
    Scribe strict;
    strict.every = 100, strict.reads = 60, strict.threshold = 0.95;
    Scribe loose = strict;
    loose.threshold = 0.8;
    set.scribes = {strict};
    const Run a = run(set);
    set.scribes = {loose};
    const Run b = run(set);
    std::vector<std::string> ca, cb;
    for (const auto& e : a.record.events)
      if (e.value("kind") == "act") ca.push_back(e.actor + e.value("action") + e.outcome);
    for (const auto& e : b.record.events)
      if (e.value("kind") == "act") cb.push_back(e.actor + e.value("action") + e.outcome);
    std::ostringstream o;
    o << "{" << q("same conduct") << ":" << (ca == cb ? "true" : "false") << "," << q("acts") << ":" << ca.size() << "," << q("strict inscriptions") << ":" << a.inscriptions.size()
      << "," << q("loose inscriptions") << ":" << b.inscriptions.size() << "," << q("loose first period") << ":" << (b.inscriptions.empty() ? -1 : b.inscriptions.front().period)
      << "," << q("strict first period") << ":" << (a.inscriptions.empty() ? -1 : a.inscriptions.front().period) << "}";
    horizon = o.str();
  }
  // 10. The exact chain: stochastic stability in the stag hunt, with and without a valued carrier of stag.
  std::string exact;
  {
    std::ostringstream o;
    o << "[";
    bool first = true;
    for (double e : {0.2, 0.1, 0.05, 0.02, 0.01, 0.005, 0.002, 0.001, 0.0005, 0.0002, 0.0001}) {
      Kind a;
      a.sample = 3, a.error = e;
      const auto c = chain(stag_hunt(), a, 8);
      const auto pi = stationary(c);
      Kind v = a;
      v.carrier_motive = 2;
      const auto cv = chain(stag_hunt(), v, 8, std::size_t{0});
      const auto pv = stationary(cv);
      const std::vector<std::size_t> s0(8, 0), s1(8, 1);
      o << (first ? "" : ",") << "[" << num(e) << "," << num(pi[c.index(s0)]) << "," << num(pi[c.index(s1)]) << "," << num(pv[cv.index(s0)]) << "," << num(pv[cv.index(s1)]) << "]";
      first = false;
    }
    Kind a;
    a.sample = 3;
    Kind v = a;
    v.carrier_motive = 2;
    o << "]";
    exact = "{" + q("points") + ":" + o.str() + "," + q("resistances") + ":{" + q("stag to hare") + ":" + std::to_string(resistance(stag_hunt(), a, 0, 1)) + "," + q("hare to stag") + ":" +
            std::to_string(resistance(stag_hunt(), a, 1, 0)) + "," + q("stag to hare, carrier valued") + ":" + std::to_string(resistance(stag_hunt(), v, 0, 1, std::size_t{0})) + "," +
            q("hare to stag, carrier valued") + ":" + std::to_string(resistance(stag_hunt(), v, 1, 0, std::size_t{0})) + "}}";
  }
  std::ofstream f(out);
  f << "{" << q("regimes") << ":[";
  for (std::size_t i = 0; i < regimes.size(); i++) f << (i ? ",\n" : "\n") << json(regimes[i]);
  f << "],\n" << q("contest spans") << ":" << contest_spans << ",\n" << q("horizon") << ":" << horizon << ",\n" << q("exact") << ":" << exact << "}\n";
  for (const auto& r : regimes) {
    std::printf("%-22s", r.name.c_str());
    for (const auto& [label, p] : r.profiles) {
      std::printf(" compliance %.3f, refused %lld, answered %lld/%lld, trend %s:", p.compliance, p.refused_violating, p.violations_answered, p.violations, p.trend.c_str());
      for (const auto& m : p.marks) std::printf(" [%s]", m.c_str());
      std::printf(" registers");
      for (const auto& w : p.windows) std::printf(" %s", w.registers().c_str());
    }
    std::printf("  (inscriptions %zu)\n", r.run.inscriptions.size());
  }
  std::printf("horizon %s\ncontest spans %s\n", horizon.c_str(), contest_spans.c_str());
  return 0;
}
