// Ventures paid as acts (ADR 0209): value made together realised, divided and paid in whole units, each step an act of a group's record.
//
// ventures.hpp divides a declared value in exact rationals and pays nothing. Here the value is real. It enters a group's fund, it is
// divided by the law in force when it arrives, and it is paid on in the group's own unit. The domain reads those acts back:
//
//   declared   a group's charter declares, in its payoff part, the fund that receives value and pays its division, the method that carries
//              exact shares into whole units, and the ventures it hosts:
//
//                "payoff": {"fund": "the till", "apportion": "hamilton",
//                           "division": {"retain": "1/10", "by": "shares", "shares": {"ana": 1, "the ovens": 2}},
//                           "ventures": {"loaves": {"method": "proportional", "retain": "1/20",
//                                                   "work": {"kinds": ["baking"], "taker": 1, "reviewer": "1/4"}}}}
//
//              fund        a metered holding of the group (thesmos's holdings), in the unit of what is paid;
//              apportion   hamilton (the default), jefferson, webster, adams, dean or hill (nomos's decision 0020); a venture may declare its own;
//              a venture's contributors are read from its posted work (`work`: the accepted takings of items of its kinds or named items,
//              thesmos's decision 0012, and their reviews, each measured by the declared weight of its role), from `contributors`
//              (parties with their measures), or, under shares, from the parties its shares name; its method is equal, proportional,
//              shares or shapley (with `dividends` or `worths`, each [{"coalition": [...], "value": v}]), as in ventures.hpp; `retain` is
//              the share the host keeps in its fund.
//   realised   a deposit into the host's fund naming the venture (`venture`): a tranche. It is divided among the contributions accepted
//              before it, by the venture as declared before it.
//   paid       a withdrawal from a group's fund naming the tranche it pays from (`realised`, the tranche's seal), its payee (`to`) and its
//              amount, for the purpose its norms of access require.
//   received   a deposit into the payee group's own fund naming the payer (`from`) and the payment's seal (`paid`). What a group receives
//              is divided again by its own division as it stands when it arrives; a group that declares none keeps it.
//
// Each arrival (a tranche at its host, a receipt at a group) is apportioned in whole units among the payees its law names and the
// group's fund. The weights are the exact shares of ventures.hpp; nomos's apportionment carries them into whole units. A payee that is
// an operative is paid through the party that answers for it, since an operative holds no account. Ties are decided by the payees'
// names, the fund last, and named.
//
// Proposition W1 (conservation in whole units). For every tranche of n units,
//     n + excess + discrepancy = kept + paid to parties + in transit + owed.
// Here `kept` is what the funds keep of every arrival of the tranche. `Paid to parties` is what was paid to payees whose records are not
// given: persons, organisations, groups whose records are not read. `In transit` is what was paid to groups whose records are given and
// that have recorded no receipt. `Owed` is what is due and not yet paid. `Excess` is what was paid beyond what was due. `Discrepancy` is
// what receipts recorded beyond the payments they name. When no departure is made, excess and discrepancy vanish and the n units stand
// exactly in funds, with parties, in transit and owed. The identity follows by telescoping: each arrival's m units are its kept part
// and its dues, each due is paid or owed, and each payment to a group whose record is given is received or in transit.
//
// Proposition W2 (quota). Under hamilton every part of every arrival lies within one unit of its exact share (nomos's guarantee). A party
// reached through h divisions, each group paid by one payer for the tranche, receives within h units of what ventures.hpp's exact
// division gives it, the error of each hop at most its fraction of the error above it plus less than one.
//
// Proposition W3 (every departure named). Each of the following is a fault, with its kind, its group and the seal of the act:
//   - a payment that names no tranche;
//   - a payment to a payee owed nothing from that payer for that tranche;
//   - a payment beyond what is due;
//   - a receipt that names no payment to its group;
//   - a receipt of an amount other than its payment's;
//   - a payment received twice;
//   - a deposit or a withdrawal naming a venture outside its group's fund;
//   - a payment received in another unit;
//   - a tranche of a venture its host does not declare;
//   - an arrival that cannot be apportioned.
// Nothing else is a fault.
//
// The replay. As in the record of events (ADR 0207), a book that gives the parties its record was opened with and its founding
// constitution is put again to a fresh state act by act, each seal compared, so that each arrival is read under the law in force just
// before it. A book without them is read under the law at its end, and the ledger says so.

#pragma once

#include <communities/ventures/ventures.hpp>

#include <nomos/allocation/apportionment.hpp>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace communities::ventures {

using nomos::allocation::Apportioner;

struct Book {
  const State* state = nullptr;                                     // a group's record, as folded
  const thesmos::kernel::Parties* parties = nullptr;                // the parties its record was opened with, for the replay
  const thesmos::constitutions::Constitution* founding = nullptr;   // its founding constitution, for the replay
};

// What a group's charter declares of value: its fund and the method that carries shares into whole units.
struct Payoff {
  std::string fund;
  Apportioner apportion = Apportioner::hamilton;
  std::string fault;
};

// A venture as its host's charter declares it.
struct Declared {
  std::string id, method = "proportional";
  Rational retain{0};
  std::vector<Contribution> contributors;  // declared contributors with their measures
  bool from_work = false;
  Reading work;                            // contributions read from posted work
  std::map<std::string, Rational> shares;
  std::vector<std::pair<Coalition, Rational>> dividends, worths;
  std::optional<Apportioner> apportion;
  std::string fault;
};

struct Fault {
  std::string kind;   // no tranche, not due, overpaid, no payment, amount differs, received twice, not its fund, unit differs, undeclared venture,
                      // not apportioned
  std::string group, seal, text;
};

// A tranche at its host or a receipt at a group, and its division in whole units.
struct Arrival {
  std::string group, venture, tranche;  // tranche: the seal of the deposit that realised the value
  std::string seal, from;               // the seal of the act that brought it; from: the payer, empty for a tranche
  std::size_t place = 0;                // the act's place in its chronicle, from 1
  long long turn = 0, amount = 0, kept = 0;
  std::string unit, method, rule;       // the fund's unit, the apportionment, and the division it carried out
  std::vector<std::pair<std::string, long long>> parts;     // payee -> whole units due
  std::vector<std::pair<std::string, Rational>> quota;      // payee -> exact share of the arrival
  Rational kept_quota{0};
  std::vector<std::string> tied;
  std::string fault;
};

struct Due {
  std::string venture, tranche, payer, payee;
  long long due = 0, paid = 0;
  std::string status;         // owed, part paid, paid, overpaid, not due
  bool payee_record = false;  // whether the payee's record is among the books
};

struct Payment {
  std::string group, seal, venture, tranche, to, unit;
  std::size_t place = 0;
  long long turn = 0, amount = 0;
  std::string receipt;  // the seal of the deposit that received it
  std::string status;   // received, received with another amount, in transit, paid (the payee keeps no record here), unattributed
};

struct Receipt {
  std::string group, seal, from, paid, tranche, venture;
  std::size_t place = 0;
  long long turn = 0, amount = 0;
};

// Where the units of one tranche stand (Proposition W1).
struct Standing {
  std::string venture, tranche, host, unit;
  long long amount = 0, kept = 0, with_parties = 0, in_transit = 0, owed = 0, excess = 0, discrepancy = 0;
  std::map<std::string, long long> kept_by, parties;  // group -> units kept; payee -> units paid to it, record not given
  bool balanced() const { return amount + excess + discrepancy == kept + with_parties + in_transit + owed; }
  bool settled() const { return owed == 0 && in_transit == 0 && excess == 0 && discrepancy == 0; }
};

struct Ledger {
  std::vector<Arrival> arrivals;
  std::vector<Due> dues;
  std::vector<Payment> payments;
  std::vector<Receipt> receipts;
  std::vector<Standing> standing;
  std::vector<Fault> faults;
  std::vector<std::string> notes;
  bool replayed = true;
  bool clean() const { return faults.empty(); }
  std::size_t count(const std::string& kind) const {
    std::size_t n = 0;
    for (const auto& f : faults) n += f.kind == kind;
    return n;
  }
};

namespace record_detail {

inline std::optional<Apportioner> method_of(const Json* j, std::string& fault) {
  if (!j) return std::nullopt;
  if (!j->is_string()) return fault = "apportion is not a word", std::nullopt;
  const auto m = nomos::allocation::apportioner_named(j->text);
  if (!m) fault = "apportion is " + j->text + ", not hamilton, jefferson, webster, adams, dean or hill";
  return m;
}

inline const Json* payoff_part(const State& g) {
  const Json& doc = g.rules.source;
  const Json* p = doc.is_object() ? doc.get("payoff") : nullptr;
  return p && p->is_object() ? p : nullptr;
}

inline std::vector<std::pair<Coalition, Rational>> game_of(const Json* j, const std::string& what) {
  std::vector<std::pair<Coalition, Rational>> out;
  if (!j) return out;
  if (!j->is_array()) throw std::invalid_argument(what + " is not a list");
  for (const Json& e : j->items) {
    const Json* c = e.is_object() ? e.get("coalition") : nullptr;
    const Json* v = e.is_object() ? e.get("value") : nullptr;
    if (!c || !c->is_array() || !v) throw std::invalid_argument("each of the " + what + " names its coalition and its value");
    Coalition members;
    for (const Json& m : c->items) {
      if (!m.is_string()) throw std::invalid_argument("a coalition names its members by their identifiers");
      members.push_back(m.text);
    }
    out.emplace_back(std::move(members), detail::number(*v, "a coalition's value"));
  }
  return out;
}

inline std::set<std::string> words_of(const Json* j) {
  std::set<std::string> out;
  if (j && j->is_array())
    for (const Json& e : j->items)
      if (e.is_string()) out.insert(e.text);
  if (j && j->is_string()) out.insert(j->text);
  return out;
}

inline bool whole(const std::string& v, long long& out) {
  if (v.empty() || v.size() > 18) return false;
  for (char c : v)
    if (c < '0' || c > '9') return false;
  out = std::stoll(v);
  return true;
}

// What a book knows at one act: the law before it, read once.
struct Snapshot {
  Payoff payoff;
  std::string unit;                      // the fund's unit, where the fund is a metered holding
  std::optional<Declared> venture;       // for a tranche: the venture as declared
  std::vector<Contribution> work;        // for a tranche: contributions read from posted work
  Rule rule;                             // for a receipt: the group's division
  std::vector<std::pair<std::string, Rational>> fractions;
  std::string why;
};

}  // namespace record_detail

inline Payoff payoff_of(const State& g) {
  Payoff out;
  const Json* p = record_detail::payoff_part(g);
  if (!p) return out;
  if (const Json* f = p->get("fund")) {
    if (f->is_string()) out.fund = f->text;
    else out.fault = "the fund is not named by a word";
  }
  if (const auto m = record_detail::method_of(p->get("apportion"), out.fault)) out.apportion = *m;
  return out;
}

inline std::optional<Declared> declared_venture(const State& g, const std::string& id) {
  const Json* p = record_detail::payoff_part(g);
  const Json* vs = p ? p->get("ventures") : nullptr;
  const Json* v = vs && vs->is_object() ? vs->get(id) : nullptr;
  if (!v) return std::nullopt;
  Declared d;
  d.id = id;
  try {
    if (!v->is_object()) throw std::invalid_argument("the venture " + id + " is not an object");
    if (const Json* x = v->get("method")) {
      if (!x->is_string()) throw std::invalid_argument("its method is not a word");
      d.method = x->text;
    }
    if (const Json* x = v->get("retain")) d.retain = detail::number(*x, "retain");
    if (d.retain < Rational(0) || d.retain > Rational(1)) throw std::invalid_argument("retain lies outside [0, 1]");
    if (const Json* x = v->get("contributors")) {
      if (x->is_array())
        for (const Json& e : x->items) {
          if (!e.is_string()) throw std::invalid_argument("contributors are named by their identifiers");
          d.contributors.push_back({e.text, "declared", Rational(1)});
        }
      else if (x->is_object())
        for (const auto& [name, m] : x->members) d.contributors.push_back({name, "declared", detail::number(m, "the measure of " + name)});
      else
        throw std::invalid_argument("contributors are a list or an object");
    }
    if (const Json* x = v->get("shares")) {
      if (!x->is_object()) throw std::invalid_argument("shares are an object");
      for (const auto& [name, w] : x->members) d.shares[name] = detail::number(w, "the share of " + name);
    }
    if (const Json* w = v->get("work")) {
      if (!w->is_object()) throw std::invalid_argument("work is an object");
      d.from_work = true;
      d.work.kinds = record_detail::words_of(w->get("kinds"));
      d.work.items = record_detail::words_of(w->get("items"));
      if (const Json* x = w->get("taker")) d.work.taker = detail::number(*x, "the taker's weight");
      if (const Json* x = w->get("reviewer")) d.work.reviewer = detail::number(*x, "the reviewer's weight");
    }
    d.dividends = record_detail::game_of(v->get("dividends"), "dividends");
    d.worths = record_detail::game_of(v->get("worths"), "worths");
    std::string fault;
    d.apportion = record_detail::method_of(v->get("apportion"), fault);
    if (!fault.empty()) throw std::invalid_argument(fault);
    if (d.contributors.empty() && !d.from_work && d.method == "shares")
      for (const auto& [name, w] : d.shares) d.contributors.push_back({name, "a share", Rational(1)});
    if (d.contributors.empty() && !d.from_work) throw std::invalid_argument("the venture " + id + " names no contributor and reads no posted work");
  } catch (const std::exception& e) {
    d.fault = e.what();
  }
  return d;
}

// The value made together, realised and paid as acts, read back from the groups' books.
inline Ledger ledger(const std::vector<Book>& books) {
  namespace ch = thesmos::chronicle;
  using record_detail::Snapshot;
  Ledger out;
  std::map<std::string, const Book*> by_group;
  thesmos::kernel::Parties parties;
  for (const Book& b : books) {
    if (!b.state) continue;
    if (by_group.count(b.state->community)) {
      out.faults.push_back({"two books", b.state->community, "", "two books are given for the group " + b.state->community});
      continue;
    }
    by_group[b.state->community] = &b;
    for (const auto& [id, p] : b.state->parties.all())
      if (!parties.has(id)) parties.add(p);
  }
  auto is_group = [&](const std::string& id) { return parties.has(id) && parties.at(id).kind == thesmos::kernel::Kind::community; };
  // A payee: an operative is paid through the party that answers for it.
  auto payee_of = [&](const std::string& id) {
    if (parties.has(id) && parties.at(id).kind == thesmos::kernel::Kind::operative) return thesmos::kernel::origin(parties, id);
    return id;
  };
  auto candidate = [](const thesmos::acts::Act& a) {
    return (a.kind == "deposit" && (a.has("venture") || a.has("paid"))) || (a.kind == "withdraw" && (a.has("realised") || a.has("venture")));
  };

  // 1. What each book knew before each act that may bear on a venture.
  std::map<std::string, std::map<std::size_t, Snapshot>> known;
  for (const auto& [g, b] : by_group) {
    const State& s = *b->state;
    auto take = [&](const State& t, std::size_t k) {
      const auto& a = s.acts[k];
      Snapshot n;
      n.payoff = payoff_of(t);
      if (const auto h = t.holdings.find(n.payoff.fund); h != t.holdings.end() && h->second.metered()) n.unit = h->second.unit;
      if (a.kind == "deposit" && a.has("venture") && !a.has("paid")) {
        n.venture = declared_venture(t, a.field("venture"));
        if (n.venture && n.venture->from_work && n.venture->fault.empty()) n.work = from_work(t, n.venture->work);
      }
      if (a.kind == "deposit" && a.has("paid")) {
        n.rule = rule_of(t);
        n.fractions = fractions(t, n.rule, &n.why);
      }
      known[g][k + 1] = std::move(n);
    };
    bool replay = b->parties && b->founding;
    if (replay) {
      ch::State t(*b->parties, *b->founding);
      for (std::size_t k = 0; k < s.acts.size() && replay; k++) {
        if (candidate(s.acts[k])) take(t, k);
        const auto o = ch::step(t, s.acts[k]);
        if (!o.admitted || t.journal.entries.size() != k + 1 || t.journal.entries.back().seal != s.journal.entries[k].seal) {
          out.notes.push_back("the replay of " + g + " does not seal as recorded at act " + std::to_string(k + 1) + "; it is read under the law at its end");
          replay = false;
        }
      }
    }
    if (!replay) {
      out.replayed = false;
      if (!b->parties || !b->founding) out.notes.push_back(g + " is read under the law at the end of its record, not replayed");
      known[g].clear();
      for (std::size_t k = 0; k < s.acts.size(); k++)
        if (candidate(s.acts[k])) take(s, k);
    }
  }

  // 2. The acts: tranches, payments and receipts.
  std::vector<Arrival> tranches;
  std::map<std::string, std::size_t> payment_at;  // payment's seal -> index
  std::vector<Receipt> receipts;
  for (const auto& [g, b] : by_group) {
    const State& s = *b->state;
    for (const auto& [place, n] : known[g]) {
      const auto& a = s.acts[place - 1];
      const std::string seal = s.journal.entries[place - 1].seal;
      long long amount = 0;
      record_detail::whole(a.field("amount"), amount);
      if (a.field("holding") != n.payoff.fund || n.payoff.fund.empty()) {
        out.faults.push_back({"not its fund", g, seal,
                              "act " + std::to_string(place) + " of " + g + " names a venture but bears on " + a.field("holding") +
                                  (n.payoff.fund.empty() ? ", and the group declares no fund" : ", not its fund " + n.payoff.fund)});
        continue;
      }
      if (a.kind == "deposit" && !a.has("paid")) {
        Arrival t;
        t.group = g, t.venture = a.field("venture"), t.tranche = seal, t.seal = seal, t.place = place, t.turn = a.turn, t.amount = amount, t.unit = n.unit;
        tranches.push_back(std::move(t));
      } else if (a.kind == "deposit") {
        receipts.push_back({g, seal, a.field("from"), a.field("paid"), a.field("realised"), a.field("venture"), place, a.turn, amount});
      } else {
        payment_at[seal] = out.payments.size();
        out.payments.push_back({g, seal, a.field("venture"), a.field("realised"), a.field("to"), n.unit, place, a.turn, amount, {}, {}});
      }
    }
  }
  std::map<std::string, std::size_t> tranche_at;
  for (std::size_t k = 0; k < tranches.size(); k++) tranche_at[tranches[k].seal] = k;

  // 3. Each arrival apportioned in whole units.
  auto apportion_into = [&](Arrival& x, std::map<std::string, Rational> weight, const Rational& kept, Apportioner m) {
    x.method = std::string(nomos::allocation::word(m));
    std::vector<Rational> w;
    std::vector<std::string> who;
    for (const auto& [p, v] : weight)
      if (!v.is_zero()) who.push_back(p), w.push_back(v);
    w.push_back(kept);
    const auto a = nomos::allocation::apportion(w, x.amount, m);
    if (!a.ok()) {
      x.fault = a.refused;
      x.kept = x.amount;
      out.faults.push_back({"not apportioned", x.group, x.seal, "the arrival at act " + std::to_string(x.place) + " of " + x.group + " (" + std::to_string(x.amount) + " in " + x.unit + ") cannot be apportioned: " + a.refused + "; it is kept in the fund"});
      return;
    }
    for (std::size_t i = 0; i < who.size(); i++) {
      x.quota.emplace_back(who[i], a.quota[i]);
      if (a.parts[i] > 0) x.parts.emplace_back(who[i], a.parts[i]);
    }
    x.kept = a.parts.back(), x.kept_quota = a.quota.back();
    for (const std::size_t i : a.tied) x.tied.push_back(i < who.size() ? who[i] : x.group + "'s fund");
  };
  for (Arrival& t : tranches) {
    const Snapshot& n = known[t.group].at(t.place);
    const auto& d = n.venture;
    if (!d || !d->fault.empty()) {
      t.kept = t.amount;
      t.fault = d ? d->fault : "the host declares no venture " + t.venture;
      out.faults.push_back({"undeclared venture", t.group, t.seal, "the tranche at act " + std::to_string(t.place) + " of " + t.group + ": " + t.fault + "; its " +
                                                                        std::to_string(t.amount) + " units are kept in the fund"});
      out.arrivals.push_back(t);
      continue;
    }
    Venture v;
    v.id = t.venture, v.value = Rational(1), v.method = d->method, v.shares = d->shares, v.dividends = d->dividends, v.worths = d->worths;
    v.contributions = d->contributors;
    v.contributions.insert(v.contributions.end(), n.work.begin(), n.work.end());
    std::map<std::string, Rational> weight;
    try {
      for (const auto& [party, share] : at_venture(v)) detail::add(weight, payee_of(party), (Rational(1) - d->retain) * share);
      t.rule = "by " + d->method + (d->retain.is_zero() ? "" : ", retaining " + d->retain.str());
    } catch (const std::exception& e) {
      t.kept = t.amount;
      t.fault = e.what();
      out.faults.push_back({"not apportioned", t.group, t.seal, "the tranche at act " + std::to_string(t.place) + " of " + t.group + " cannot be divided: " + t.fault});
      out.arrivals.push_back(t);
      continue;
    }
    apportion_into(t, weight, d->retain, d->apportion ? *d->apportion : n.payoff.apportion);
    out.arrivals.push_back(t);
  }

  // 4. Payments attributed to their tranches.
  for (Payment& p : out.payments) {
    const auto it = tranche_at.find(p.tranche);
    if (it == tranche_at.end()) {
      p.status = "unattributed";
      out.faults.push_back({"no tranche", p.group, p.seal, "act " + std::to_string(p.place) + " of " + p.group + " pays from " + (p.tranche.empty() ? "no tranche" : "a tranche that no host records")});
      continue;
    }
    if (p.venture.empty()) p.venture = tranches[it->second].venture;
  }

  // 5. Receipts matched to payments; each valid receipt an arrival divided by its group's law.
  std::set<std::string> taken;
  for (Receipt& r : receipts) {
    const auto it = payment_at.find(r.paid);
    if (it == payment_at.end() || out.payments[it->second].to != r.group || out.payments[it->second].status == "unattributed") {
      out.faults.push_back({"no payment", r.group, r.seal, "act " + std::to_string(r.place) + " of " + r.group + " receives a payment that no payer records to " + r.group});
      continue;
    }
    Payment& p = out.payments[it->second];
    if (!r.from.empty() && r.from != p.group) {
      out.faults.push_back({"no payment", r.group, r.seal, "act " + std::to_string(r.place) + " of " + r.group + " names " + r.from + " as payer of a payment " + p.group + " made"});
      continue;
    }
    if (!r.tranche.empty() && r.tranche != p.tranche) {
      out.faults.push_back({"no payment", r.group, r.seal, "act " + std::to_string(r.place) + " of " + r.group + " names another tranche than the payment it receives"});
      continue;
    }
    if (!taken.insert(r.paid).second) {
      out.faults.push_back({"received twice", r.group, r.seal, "act " + std::to_string(r.place) + " of " + r.group + " receives again a payment already received"});
      continue;
    }
    const Snapshot& n = known[r.group].at(r.place);
    if (n.unit != p.unit) out.faults.push_back({"unit differs", r.group, r.seal, r.group + " receives in " + n.unit + " what " + p.group + " paid in " + p.unit});
    if (r.amount != p.amount)
      out.faults.push_back({"amount differs", r.group, r.seal, r.group + " records " + std::to_string(r.amount) + " for a payment of " + std::to_string(p.amount)});
    p.receipt = r.seal;
    p.status = r.amount == p.amount ? "received" : "received with another amount";
    r.tranche = p.tranche, r.venture = p.venture, r.from = p.group;
    out.receipts.push_back(r);
    Arrival x;
    x.group = r.group, x.venture = p.venture, x.tranche = p.tranche, x.seal = r.seal, x.from = p.group, x.place = r.place, x.turn = r.turn, x.amount = r.amount, x.unit = n.unit;
    if (!n.rule.declared || !n.rule.fault.empty() || n.fractions.empty()) {
      x.kept = x.amount, x.kept_quota = Rational(x.amount);
      x.rule = !n.rule.declared ? "declares no division; kept" : !n.rule.fault.empty() ? "its division does not read (" + n.rule.fault + "); kept" : n.why + "; kept";
      out.arrivals.push_back(x);
      continue;
    }
    std::map<std::string, Rational> weight;
    Rational passed(0);
    for (const auto& [party, f] : n.fractions) detail::add(weight, payee_of(party), f), passed = passed + f;
    x.rule = n.why + (n.rule.retain.is_zero() ? "" : ", retaining " + n.rule.retain.str());
    apportion_into(x, weight, Rational(1) - passed, n.payoff.apportion);
    out.arrivals.push_back(x);
  }
  for (Payment& p : out.payments)
    if (p.status.empty()) p.status = by_group.count(p.to) ? "in transit" : is_group(p.to) ? "paid; the payee's record is not read" : "paid";

  // 6. Dues against payments, and where each tranche's units stand.
  std::map<std::tuple<std::string, std::string, std::string>, Due> dues;  // (tranche, payer, payee)
  for (const Arrival& x : out.arrivals)
    for (const auto& [payee, units] : x.parts) {
      Due& d = dues[{x.tranche, x.group, payee}];
      d.venture = x.venture, d.tranche = x.tranche, d.payer = x.group, d.payee = payee, d.due += units;
    }
  for (const Payment& p : out.payments) {
    if (p.status == "unattributed") continue;
    Due& d = dues[{p.tranche, p.group, p.to}];
    d.venture = p.venture, d.tranche = p.tranche, d.payer = p.group, d.payee = p.to, d.paid += p.amount;
  }
  std::map<std::string, Standing> stand;
  for (const Arrival& t : tranches) {
    Standing& w = stand[t.seal];
    w.venture = t.venture, w.tranche = t.seal, w.host = t.group, w.unit = t.unit, w.amount = t.amount;
  }
  for (auto& [key, d] : dues) {
    d.payee_record = by_group.count(d.payee) > 0;
    d.status = d.due == 0 ? "not due" : d.paid == 0 ? "owed" : d.paid < d.due ? "part paid" : d.paid == d.due ? "paid" : "overpaid";
    if (d.due == 0)
      out.faults.push_back({"not due", d.payer, "", d.payer + " paid " + d.payee + " " + std::to_string(d.paid) + " from a tranche from which it owes " + d.payee + " nothing"});
    else if (d.paid > d.due)
      out.faults.push_back({"overpaid", d.payer, "", d.payer + " paid " + d.payee + " " + std::to_string(d.paid) + " where " + std::to_string(d.due) + " were due"});
    Standing& w = stand[d.tranche];
    w.owed += std::max(0LL, d.due - d.paid);
    w.excess += std::max(0LL, d.paid - d.due);
    out.dues.push_back(d);
  }
  for (const Arrival& x : out.arrivals) {
    Standing& w = stand[x.tranche];
    w.kept += x.kept;
    if (x.kept) w.kept_by[x.group] += x.kept;
  }
  for (const Payment& p : out.payments) {
    if (p.status == "unattributed") continue;
    Standing& w = stand[p.tranche];
    if (!by_group.count(p.to)) w.with_parties += p.amount, w.parties[p.to] += p.amount;
    else if (p.receipt.empty()) w.in_transit += p.amount;
  }
  for (const Receipt& r : out.receipts) stand[r.tranche].discrepancy += r.amount - out.payments[payment_at.at(r.paid)].amount;
  for (const Arrival& t : tranches) out.standing.push_back(stand.at(t.seal));
  for (const Arrival& x : out.arrivals)
    if (!x.tied.empty()) {
      std::string names;
      for (const auto& p : x.tied) names += (names.empty() ? "" : ", ") + p;
      out.notes.push_back("the last units of the arrival at act " + std::to_string(x.place) + " of " + x.group + " tie among " + names + ", decided by name, the fund last");
    }
  return out;
}

}  // namespace communities::ventures
