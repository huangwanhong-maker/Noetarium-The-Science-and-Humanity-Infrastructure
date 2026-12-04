// Strategies of emergence: how the meaning a law comes to have is found, first in its readings, then in the conduct it occasions
// (ADR 0211).
//
// A law's meaning is not given with its text. Two stages make it, and each has several strategies, which the scrutiny declares and
// which can be added to without changing anything else:
//
//   interpretive   the readings of the open terms that are taken      declared     every reading of every term
//                                                                    argued       those the interpretive arguments leave, by
//                                                                                 apodeixis's grounded semantics under the
//                                                                                 declared ranking of their kinds
//                                                                    conventional those interpreters settle on when each weighs
//                                                                                 the arguments and conforms to the others: a
//                                                                                 coordination among interpreters, each stable
//                                                                                 convention with the share of starts it draws
//   conduct        the regimes conduct settles into under a reading  dynamics     each kind revising by its protocol (nomos's
//                                                                                 multi-population dynamics), from the declared
//                                                                                 histories and from uniform draws, each regime
//                                                                                 with the histories that reach it and its share
//                                                                                 of the draws
//                                                                    equilibria   every pure equilibrium, each kind's conduct a
//                                                                                 best reply to the others' (no dynamics, no
//                                                                                 shares)
//
// Each stage answers a set, not a point: a law under several readings, conduct that may settle into several regimes. What is
// composed is a Kleisli composite of set-valued stages (the theory note, scrutiny.md §3): law ↦ readings ↦ games ↦ regimes. A strategy
// says how each element came to be (`how`), which a report carries to every value measured from it.
//
// Remark. A strategy is a hypothesis about how meaning emerges, not a fact about it; comparing what different strategies give for one
// law is itself a finding (a conclusion that holds under every strategy declared is more robust than one that holds under one).
//
// Source: apodeixis's interpretation (Γ ⊢_ι φ, ADR 0112); D. Lewis, Convention, Harvard 1969 (conventions as coordination
// equilibria); H. P. Young, "The economics of convention", J. Econ. Perspect. 10 (1996) 105–122; nomos's decisions 0017 and 0022.

#pragma once

#include <legislation/scrutiny/semantics.hpp>

#include <apodeixis/interpretation/interpretation.hpp>
#include <nomos/games/populations.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace legislation::scrutiny {

using Settings = std::map<std::string, double>;

inline double setting(const Settings& s, const std::string& key, double fallback) {
  auto it = s.find(key);
  return it == s.end() ? fallback : it->second;
}

// ---- Interpretive strategies ------------------------------------------------------------------------------------------------------

struct Reading {
  Interpretation choice;
  std::string how;
  double share = std::numeric_limits<double>::quiet_NaN();  // of the starts that settle on it, where the strategy has starts
};

class InterpretiveStrategy {
 public:
  virtual ~InterpretiveStrategy() = default;
  virtual std::string name() const = 0;
  virtual std::string describe() const = 0;
  virtual std::vector<Reading> readings(const Law& law) const = 0;
};

inline constexpr std::size_t reading_limit = 4096;

class Declared : public InterpretiveStrategy {
 public:
  std::string name() const override { return "declared"; }
  std::string describe() const override { return "every reading of every open term, as declared"; }
  std::vector<Reading> readings(const Law& law) const override {
    const std::size_t n = interpretations(law);
    detail::require(n <= reading_limit, "more than " + std::to_string(reading_limit) + " interpretations; declare fewer readings");
    std::vector<Reading> out;
    for (std::size_t x = 0; x < n; x++) {
      Reading r;
      r.choice = decode(law, x);
      r.how = "declared";
      std::string held;
      for (std::size_t t = 0; t < law.terms.size(); t++)
        if (!law.terms[t].holders.empty()) held += (held.empty() ? "" : "; ") + law.terms[t].id + " as " + law.terms[t].holders[r.choice[t]] + " reads it";
      if (!held.empty()) r.how += " (" + held + ")";
      out.push_back(r);
    }
    return out;
  }
};

class Argued : public InterpretiveStrategy {
 public:
  std::string name() const override { return "argued"; }
  std::string describe() const override {
    return "the readings the interpretive arguments leave, by the grounded semantics of their attacks under the declared ranking of "
           "their kinds (apodeixis)";
  }
  std::vector<Reading> readings(const Law& law) const override {
    namespace ai = apodeixis::interpretation;
    std::vector<ai::OpenPoint> points;
    for (const auto& t : law.terms) points.push_back({t.id, t.readings, 0});
    std::vector<ai::InterpretiveArgument> args;
    std::vector<std::string> ids;
    for (const auto& a : law.arguments) {
      const std::size_t t = law.term(a.term);
      long r = -1;
      for (std::size_t i = 0; i < law.terms[t].readings.size(); i++)
        if (law.terms[t].readings[i] == a.reading) r = static_cast<long>(i);
      if (r < 0) continue;  // an argument for a reading the text no longer admits bears on nothing
      args.push_back({a.id, static_cast<long>(t), r, a.canon, a.text, 0});
      ids.push_back(a.id);
    }
    std::vector<std::pair<std::size_t, std::size_t>> undercuts;
    auto index = [&](const std::string& id) -> long {
      for (std::size_t i = 0; i < ids.size(); i++)
        if (ids[i] == id) return static_cast<long>(i);
      return -1;
    };
    for (const auto& [a, b] : law.undercuts)
      if (index(a) >= 0 && index(b) >= 0) undercuts.push_back({static_cast<std::size_t>(index(a)), static_cast<std::size_t>(index(b))});
    const auto adm = ai::admissible(points, args, law.canon_order, undercuts);
    std::string why;
    for (const auto& f : adm.fixed) why += (why.empty() ? "" : ", ") + f + " fixed";
    for (const auto& f : adm.set_aside) why += (why.empty() ? "" : ", ") + f + " set aside";
    std::vector<Reading> out;
    for (std::size_t x = 0; x < adm.admissible.size(); x++) {
      if (!adm.admissible[x]) continue;
      Reading r;
      r.choice = ai::decode(points, x);
      r.how = "admissible under the interpretive arguments" + (why.empty() ? std::string(" (none decisive)") : " (" + why + ")");
      out.push_back(r);
    }
    return out;
  }
};

// Interpreters of each term as a population choosing among its readings: a reading's worth to an interpreter is its fit (the sum of
// the declared weights of the kinds of argument for it; one each where undeclared) plus `conformity` times the share of interpreters
// taking it. The stable conventions (rest points that return after perturbation) of each term, from a grid of starts, and their
// shares; terms are taken to settle independently, so an interpretation's share is the product of its terms'.
class Conventional : public InterpretiveStrategy {
 public:
  double conformity = 1.0, eta = 0.05;
  std::size_t grid = 20;
  std::map<std::string, double> canon_weight;

  std::string name() const override { return "conventional"; }
  std::string describe() const override {
    return "the conventions interpreters settle on, each weighing the arguments for a reading and conforming to the others (conformity " +
           detail::fixed(conformity) + "), each term apart";
  }
  std::vector<Reading> readings(const Law& law) const override {
    namespace pp = nomos::games::populations;
    std::vector<std::vector<std::pair<std::size_t, double>>> conventions(law.terms.size());
    for (std::size_t t = 0; t < law.terms.size(); t++) {
      const std::size_t n = law.terms[t].readings.size();
      if (n == 1) {
        conventions[t] = {{0, 1.0}};
        continue;
      }
      std::vector<double> fit(n, 0.0);
      for (const auto& a : law.arguments) {
        if (a.term != law.terms[t].id) continue;
        for (std::size_t r = 0; r < n; r++)
          if (law.terms[t].readings[r] == a.reading) {
            auto it = canon_weight.find(a.canon);
            fit[r] += it == canon_weight.end() ? 1.0 : it->second;
          }
      }
      const double c = conformity;
      const pp::Game F = [fit, c](const pp::Profile& x) {
        pp::Payoffs f(1, fit);
        for (std::size_t r = 0; r < fit.size(); r++) f[0][r] += c * x[0][r];
        return f;
      };
      pp::Options o;
      o.horizon = 400;
      const auto R = pp::regimes(pp::Revision{{Protocol::logit}, {}, eta}, F, pp::product_grid({n}, grid, true), o);
      std::map<std::size_t, double> share;
      for (const auto& g : R.regimes) {
        if (g.kind != "rest point" || !g.stable) continue;
        const auto& s = g.state[0];
        share[static_cast<std::size_t>(std::max_element(s.begin(), s.end()) - s.begin())] += g.share;
      }
      for (const auto& [r, sh] : share) conventions[t].push_back({r, sh});
      detail::require(!conventions[t].empty(), "no stable convention for " + law.terms[t].id);
    }
    std::vector<Reading> out{Reading{{}, "", 1.0}};
    for (std::size_t t = 0; t < law.terms.size(); t++) {
      std::vector<Reading> next;
      for (const auto& r : out)
        for (const auto& [x, sh] : conventions[t]) {
          Reading y = r;
          y.choice.push_back(x);
          y.share *= sh;
          next.push_back(y);
        }
      out = std::move(next);
    }
    for (auto& r : out) r.how = "a convention among interpreters, drawn by " + detail::fixed(r.share) + " of their starts";
    return out;
  }
};

// ---- Conduct strategies -----------------------------------------------------------------------------------------------------------

struct Regime {
  Profile state;
  std::string kind;  // "rest point", "recurrent" or "pure equilibrium"
  double share = std::numeric_limits<double>::quiet_NaN();  // of the uniform starts it draws
  std::vector<std::string> histories;                        // the declared histories that reach it
  bool stable = false, nash = false;
  std::string how;
};

class ConductStrategy {
 public:
  virtual ~ConductStrategy() = default;
  virtual std::string name() const = 0;
  virtual std::string describe() const = 0;
  virtual std::vector<Regime> regimes(const World& w, const Effects& e, const std::vector<History>& histories) const = 0;
};

class Dynamics : public ConductStrategy {
 public:
  std::size_t draws = 64;
  double min_share = 0;  // a regime drawn by fewer uniform starts than this share, and reached from no history, is left out
  nomos::games::populations::Options options;

  std::string name() const override { return "dynamics"; }
  std::string describe() const override {
    return "each kind revising by its protocol, from the declared histories and from " + std::to_string(draws) + " uniform starts (nomos)";
  }
  std::vector<Regime> regimes(const World& w, const Effects& e, const std::vector<History>& histories) const override {
    namespace pp = nomos::games::populations;
    std::vector<std::size_t> sizes;
    for (const auto& k : w.kinds) sizes.push_back(k.actions.size());
    std::vector<pp::Profile> starts;
    for (const auto& h : histories) {
      detail::require(h.state.size() == w.kinds.size(), "the history " + h.id + " gives the conduct of every kind");
      starts.push_back(h.state);
    }
    const auto drawn = pp::uniform_profiles(sizes, draws, options.seed);
    starts.insert(starts.end(), drawn.begin(), drawn.end());
    detail::require(!starts.empty(), "a history or some uniform starts");
    const auto R = pp::regimes(revision(w), game(w, e), starts, options);
    std::vector<Regime> out;
    for (std::size_t g = 0; g < R.regimes.size(); g++) {
      const auto& r = R.regimes[g];
      Regime x;
      x.state = r.state, x.kind = r.kind, x.stable = r.stable, x.nash = r.nash;
      std::size_t from_draws = 0;
      for (auto s : r.starts) {
        if (s < histories.size()) x.histories.push_back(histories[s].id);
        else from_draws++;
      }
      x.share = draws ? static_cast<double>(from_draws) / static_cast<double>(draws) : std::numeric_limits<double>::quiet_NaN();
      if (x.histories.empty() && draws && x.share < min_share) continue;
      std::string from;
      for (const auto& h : x.histories) from += (from.empty() ? "" : ", ") + h;
      x.how = x.kind + (x.kind == "rest point" ? (x.stable ? ", stable" : ", unstable") : "") + "; reached from " +
              (from.empty() ? std::string("no declared history") : from) + (draws ? " and by " + detail::fixed(x.share) + " of the uniform starts" : "");
      out.push_back(x);
    }
    return out;
  }
};

class Equilibria : public ConductStrategy {
 public:
  double tol = 1e-9;
  std::string name() const override { return "equilibria"; }
  std::string describe() const override { return "every pure equilibrium: each kind's conduct a best reply to the others'"; }
  std::vector<Regime> regimes(const World& w, const Effects& e, const std::vector<History>&) const override {
    std::size_t total = 1;
    for (const auto& k : w.kinds) total *= k.actions.size();
    detail::require(total <= 65536, "more than 65,536 pure profiles");
    std::vector<Regime> out;
    for (std::size_t x = 0; x < total; x++) {
      Profile p(w.kinds.size());
      std::vector<std::size_t> pick(w.kinds.size());
      std::size_t rest = x;
      for (std::size_t k = w.kinds.size(); k-- > 0;) {
        const std::size_t n = w.kinds[k].actions.size();
        pick[k] = rest % n, rest /= n;
        p[k].assign(n, 0.0), p[k][pick[k]] = 1;
      }
      const auto f = payoffs(w, e, p);
      bool eq = true;
      for (std::size_t k = 0; k < w.kinds.size() && eq; k++)
        eq = f[k][pick[k]] >= *std::max_element(f[k].begin(), f[k].end()) - tol;
      if (!eq) continue;
      Regime r;
      r.state = p, r.kind = "pure equilibrium", r.nash = true, r.stable = false;
      r.how = "a pure equilibrium";
      out.push_back(r);
    }
    return out;
  }
};

// ---- The registry of strategies ---------------------------------------------------------------------------------------------------

struct Strategies {
  std::map<std::string, std::function<std::shared_ptr<const InterpretiveStrategy>(const Settings&)>> interpretive;
  std::map<std::string, std::function<std::shared_ptr<const ConductStrategy>(const Settings&)>> conduct;

  std::shared_ptr<const InterpretiveStrategy> make_interpretive(const std::string& name, const Settings& s = {}) const {
    auto it = interpretive.find(name);
    detail::require(it != interpretive.end(), "no interpretive strategy " + name);
    return it->second(s);
  }
  std::shared_ptr<const ConductStrategy> make_conduct(const std::string& name, const Settings& s = {}) const {
    auto it = conduct.find(name);
    detail::require(it != conduct.end(), "no conduct strategy " + name);
    return it->second(s);
  }

  // The standard strategies; a work adds its own to a copy.
  static Strategies standard() {
    Strategies S;
    S.interpretive["declared"] = [](const Settings&) { return std::make_shared<Declared>(); };
    S.interpretive["argued"] = [](const Settings&) { return std::make_shared<Argued>(); };
    S.interpretive["conventional"] = [](const Settings& s) {
      auto c = std::make_shared<Conventional>();
      c->conformity = setting(s, "conformity", 1.0), c->eta = setting(s, "eta", 0.05);
      c->grid = static_cast<std::size_t>(setting(s, "grid", 20));
      return c;
    };
    S.conduct["dynamics"] = [](const Settings& s) {
      auto d = std::make_shared<Dynamics>();
      d->draws = static_cast<std::size_t>(setting(s, "draws", 64));
      d->min_share = setting(s, "min_share", 0);
      d->options.horizon = setting(s, "horizon", 200);
      d->options.step = setting(s, "step", 0.05);
      d->options.perturbations = static_cast<std::size_t>(setting(s, "perturbations", 4));
      d->options.seed = static_cast<std::uint64_t>(setting(s, "seed", 20261205));
      return d;
    };
    S.conduct["equilibria"] = [](const Settings&) { return std::make_shared<Equilibria>(); };
    return S;
  }
};

}  // namespace legislation::scrutiny
