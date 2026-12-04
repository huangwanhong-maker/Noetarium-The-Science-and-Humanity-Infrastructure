// Checks of linguistics/dynamics:
//   events     relational events made by nomos's simulator from known coefficients, written into a corpus as items and their
//              attestations, read back as events in the same order, and the coefficients recovered by the model within three
//              standard errors, with held-out events ranked far better than at random;
//   lives      three lives of a relation (ended at 10 and 20 days, the third censored at 30) giving Kaplan and Meier's
//              survival 2/3 then 1/3 and a median of 20 days;
//   state      the relations holding and contested at instants, and their gathering by cell with Moran's I.

#include <linguistics/dynamics/dynamics.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::corpus;
using namespace linguistics::dynamics;

namespace {

double T(const std::string& s) { return read_when(s).start; }

Corpus base() {
  Corpus c;
  c.id = "dyn";
  c.schema = default_schema();
  Entity en;
  en.id = "en"; en.kind = "language"; en.name = "English";
  c.entities.push_back(en);
  return c;
}

void add_person(Corpus& c, const std::string& id, Place p = {}) {
  Entity e;
  e.id = id; e.kind = "person"; e.name = id; e.place = p;
  c.entities.push_back(e);
}
void add_work(Corpus& c, const std::string& id, Place p = {}) {
  Entity e;
  e.id = id; e.kind = "artwork"; e.name = id; e.place = p;
  c.entities.push_back(e);
}
void say(Corpus& c, const std::string& id, const std::string& who, const std::string& rel, const std::string& what, double t, Change ch = Change::holds, Place p = {}) {
  Item i;
  i.id = "i." + id; i.kind = "utterance"; i.languages = {"en"}; i.text = "(invented)";
  i.producers = {{who, "speaker"}};
  i.when.known = true; i.when.start = i.when.end = t; i.when.precision = Precision::second;
  i.place = p;
  c.items.push_back(i);
  Attestation a;
  a.id = "a." + id; a.relation = rel; a.subject = who; a.object = what; a.change = ch; a.holder = who; a.basis = Basis::self_report; a.item = i.id;
  c.attestations.push_back(a);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  {
    const std::size_t P = 10, W = 12;
    const auto rs = nomos::relational::RiskSet::two_mode(P, W);
    nomos::relational::Specification spec;
    spec.statistics = {"inertia", "popularity"};
    const std::vector<double> beta = {1.0, 0.5};
    const auto sim = nomos::relational::simulate(rs, spec, beta, 1200, 20261205);
    Corpus c = base();
    for (std::size_t i = 0; i < P; i++) add_person(c, "p" + std::to_string(i));
    for (std::size_t j = 0; j < W; j++) add_work(c, "w" + std::to_string(j));
    const double t0 = T("2026-01-01T00:00:00Z");
    for (std::size_t k = 0; k < sim.size(); k++)
      say(c, std::to_string(k), "p" + std::to_string(sim[k].sender), "likes", "w" + std::to_string(sim[k].receiver), t0 + sim[k].time * 86400.0);
    s.require("a corpus of 1,200 attested likings, made by the simulator, has no faults", faults(c).empty(), join_faults(faults(c)));
    const auto e = events(c, {"likes"});
    bool same = e.events.size() == sim.size();
    for (std::size_t k = 0; same && k < sim.size(); k++)
      same = e.senders[e.events[k].sender] == "p" + std::to_string(sim[k].sender) && e.receivers[e.events[k].receiver] == "w" + std::to_string(sim[k].receiver) &&
             std::abs(e.events[k].time - (sim[k].time - sim[0].time)) < 1e-6;
    s.require("read back as the same events, in the same order and times", same);
    const auto m = model(c, spec, {"likes"}, {}, false, 0.8);
    const auto& f = m.fit.choice;
    // the senders and receivers are numbered by first appearance; inertia and popularity do not depend on the numbering
    s.require("inertia recovered within three standard errors", std::abs(f.beta[0] - 1.0) < 3 * f.se[0], std::to_string(f.beta[0]) + " ± " + std::to_string(f.se[0]));
    s.require("popularity recovered within three standard errors", std::abs(f.beta[1] - 0.5) < 3 * f.se[1], std::to_string(f.beta[1]) + " ± " + std::to_string(f.se[1]));
    s.require("240 events held out, ranked far better than at random", m.held_out == 240 && m.ranking.mean_reciprocal_rank > 2 * m.ranking.uniform_reciprocal_rank,
              std::to_string(m.ranking.mean_reciprocal_rank) + " against " + std::to_string(m.ranking.uniform_reciprocal_rank));
    Layer none;
    none.lowest = Grade::A;
    s.require("a layer admitting only grade A reads no event from grade B attestations", events(c, {"likes"}, none).events.empty());
  }
  {
    Corpus c = base();
    add_person(c, "ana");
    for (const char* w : {"w1", "w2", "w3"}) add_work(c, w);
    const double t0 = T("2026-01-01T00:00:00Z"), d = 86400;
    say(c, "1b", "ana", "loves", "w1", t0, Change::begins);
    say(c, "1e", "ana", "loves", "w1", t0 + 10 * d, Change::ends);
    say(c, "2b", "ana", "loves", "w2", t0, Change::begins);
    say(c, "2e", "ana", "loves", "w2", t0 + 20 * d, Change::ends);
    say(c, "3b", "ana", "loves", "w3", t0, Change::begins);
    const auto L = lives(c, t0 + 30 * d, {"loves"});
    s.require("three lives: two ended, one censored at 30 days", L.lives.size() == 3 && std::count_if(L.lives.begin(), L.lives.end(), [](const Life& l) { return l.ended; }) == 2);
    s.require("Kaplan–Meier: 2/3 after 10 days, 1/3 after 20", L.survival.survival.size() == 2 && std::abs(L.survival.survival[0] - 2.0 / 3) < 1e-12 && std::abs(L.survival.survival[1] - 1.0 / 3) < 1e-12);
    s.require("its median 20 days", L.survival.median == 20, std::to_string(L.survival.median));
    const auto tr = trajectory(c, {t0 - d, t0 + 5 * d, t0 + 15 * d, t0 + 25 * d});
    s.require("relations holding over time: 0, 3, 2, 1", tr[0].holds == 0 && tr[1].holds == 3 && tr[2].holds == 2 && tr[3].holds == 1);
    s.require("one subject, its mean degree 3 when all three hold", tr[1].subjects == 1 && tr[1].mean_degree == 3);
  }
  {
    // a contest within a life does not end it: holding, contested for a spell, holding again is one life
    Corpus c = base();
    add_work(c, "w9");
    const double t0 = T("2026-01-01T00:00:00Z"), d = 86400;
    const auto over = [&](double a, double b) { When w; w.known = true; w.start = a; w.end = b; w.precision = Precision::second; return w; };
    say(c, "9h", "ana", "loves", "w9", t0, Change::holds);
    c.attestations.back().valid = over(t0, t0 + 40 * d);
    say(c, "9n", "ben", "loves", "w9", t0 + 10 * d, Change::denies);
    c.attestations.back().subject = "ana";
    c.attestations.back().valid = over(t0 + 10 * d, t0 + 20 * d);
    say(c, "9e", "ana", "loves", "w9", t0 + 40 * d, Change::ends);
    const Key k9{"loves", "ana", "w9"};
    s.require("an ending at the instant a period of holding closes decides after it: ended, not contested",
              corpus::read(c, k9, t0 + 50 * d).state == State::ended && corpus::read(c, k9, t0 + 50 * d).by_inertia);
    const auto L = lives(c, t0 + 60 * d, {"loves"});
    s.require("holding, contested at day 10, holding to day 40: one life of 40 days, ended", L.lives.size() == 1 && L.lives[0].ended && std::abs(L.lives[0].duration - 40 * d) < 1e-6,
              std::to_string(L.lives.size()) + " lives");
  }
  {
    Corpus c = base();
    for (int i = 0; i < 8; i++)
      for (int j = 0; j < 8; j++) {
        const std::string id = std::to_string(i) + "_" + std::to_string(j);
        const Place p = at(-37.80 - 0.0036 * i, 144.95 + 0.0045 * j, 5);
        add_person(c, "p" + id);
        add_work(c, "w" + id, p);
        const int n = j < 4 ? 4 : 1;  // more said in the western half
        for (int k = 0; k < n; k++) {
          add_work(c, "x" + id + "_" + std::to_string(k), p);
          say(c, id + "_" + std::to_string(k), "p" + id, "likes", "x" + id + "_" + std::to_string(k), T("2026-03-01T00:00:00Z"), Change::holds, p);
        }
      }
    const auto f = field(c, T("2026-03-02T00:00:00Z"), 9);
    s.require("relations holding, gathered by cell: clustered where more is said (Moran's I > 0.3, p < 0.01)", f.tested && f.moran.I > 0.3 && f.moran.p_permutation < 0.01,
              "I = " + std::to_string(f.moran.I) + ", p = " + std::to_string(f.moran.p_permutation));
  }
  return s.done();
}
