// Measures: what is read off a regime of conduct under a reading, each into a declared space whose algebra says what may be done with
// it (ADR 0211; hermeneia's evaluation).
//
// A measure takes a situation (the world, the law as read, its effects and a state of conduct) to a value in its own space. The
// standard measures, each in the space its meaning fixes, not in the reals by default:
//
//   amount   Σ_k Σ_a m_k x_ka q_ka of a named quantity, over all kinds or some      reals, ratio scale, additive, with its unit
//   share    the mass in some conduct over the mass of the kinds that could do it     reals, ratio scale, in [0, 1], not additive
//   reached  the kinds whose receipt of a quantity per unit of mass exceeds a          the subsets of the kinds (a Boolean
//            threshold, those declared intended left out when asked                    algebra): who, not how many
//   alike    the declared partition of like kinds met with the partition by            the partitions of the kinds (a lattice,
//            receipt, L ∧ T: the part of likeness the law's treatment respects          not distributive): L itself when like
//                                                                                     kinds are treated alike
//   breach   the share of all mass acting unlawfully, read on a declared ladder        a chain of declared levels
//   payoffs  each kind's mean payoff                                                   a product of ordinal scales: Pareto's
//                                                                                     order, no comparison across kinds
//
// and a measure of a work's own is any class with a space and a value. Factories build the standard measures from declared data, and a
// registry maps a measure's name to its factory, so that a new measure is a new entry, not a change.
//
// Rationale. A law's effects are of different kinds: money paid, persons reached, classes of persons treated alike, a level of
// compliance, the welfare of each kind. Putting each in its own space keeps what can be said of it to what its algebra licenses: money
// adds; who is reached is compared by inclusion; likeness by refinement; a ladder by its order; the welfare of kinds only by Pareto's
// order, since nothing here makes the welfare of one kind commensurable with another's.
//
// Source: S. S. Stevens, "On the theory of scales of measurement", Science 103 (1946) 677–680; R. A. Musgrave, The Theory of Public
// Finance, McGraw-Hill 1959, ch. 8 (horizontal equity: like treated alike); hermeneia's decision on evaluation spaces.

#pragma once

#include <legislation/scrutiny/semantics.hpp>

#include <hermeneia/evaluation/evaluation.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace legislation::scrutiny {

namespace he = hermeneia::evaluation;

struct Situation {
  const World& world;
  const Law& law;
  const Interpretation& reading;
  const Effects& effects;
  const Profile& state;
};

class Measure {
 public:
  virtual ~Measure() = default;
  virtual he::SpacePtr space() const = 0;
  virtual he::Value value(const Situation& s) const = 0;
  virtual std::string describe() const = 0;
};
using MeasurePtr = std::shared_ptr<const Measure>;

namespace detail {
inline double receipt(const Situation& s, std::size_t k, const std::string& q) {
  double r = 0;
  for (std::size_t a = 0; a < s.state[k].size(); a++) {
    auto it = s.effects[k][a].quantities.find(q);
    if (it != s.effects[k][a].quantities.end()) r += s.state[k][a] * it->second;
  }
  return r;
}
// A value at a declared resolution: the nearest multiple of it (weakly increasing, so nothing the order says is reversed). Conduct is
// found by integrating to a tolerance; differences below the resolution are the integration's, not the law's.
inline double at_resolution(double x, double r) {
  const double v = r > 0 ? std::round(x / r) * r : x;
  return v == 0 ? 0.0 : v;  // never a negative zero, which would print as "-0"
}
inline std::vector<std::string> ids(const World& w) {
  std::vector<std::string> out;
  for (const auto& k : w.kinds) out.push_back(k.id);
  return out;
}
}  // namespace detail

class Amount : public Measure {
 public:
  Amount(std::string id, std::string quantity, std::string unit, std::vector<std::size_t> kinds = {}, double resolution = 1e-4)
      : quantity_(std::move(quantity)), kinds_(std::move(kinds)), resolution_(resolution), space_(std::make_shared<he::RealSpace>(std::move(id), he::Scale::ratio, std::move(unit), true)) {}
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override {
    double t = 0;
    for (std::size_t k = 0; k < s.world.kinds.size(); k++) {
      if (!kinds_.empty() && std::find(kinds_.begin(), kinds_.end(), k) == kinds_.end()) continue;
      t += s.world.kinds[k].mass * detail::receipt(s, k, quantity_);
    }
    return he::Value::real(detail::at_resolution(t, resolution_));
  }
  std::string describe() const override { return "the amount of " + quantity_ + " (" + space_->describe() + ")"; }

 private:
  std::string quantity_;
  std::vector<std::size_t> kinds_;
  double resolution_;
  he::SpacePtr space_;
};

class Share : public Measure {
 public:
  Share(std::string id, std::vector<std::pair<std::size_t, std::size_t>> conduct, double resolution = 1e-4)
      : conduct_(std::move(conduct)), resolution_(resolution), space_(std::make_shared<he::RealSpace>(std::move(id), he::Scale::ratio, "share", false, 0.0, 1.0)) {
    detail::require(!conduct_.empty(), "a share of some conduct");
  }
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override {
    double num = 0, den = 0;
    std::vector<std::size_t> kinds;
    for (const auto& [k, a] : conduct_) {
      num += s.world.kinds[k].mass * s.state[k][a];
      if (std::find(kinds.begin(), kinds.end(), k) == kinds.end()) kinds.push_back(k), den += s.world.kinds[k].mass;
    }
    return he::Value::real(detail::at_resolution(den > 0 ? num / den : 0, resolution_));
  }
  std::string describe() const override { return "the share of mass in the conduct named"; }

 private:
  std::vector<std::pair<std::size_t, std::size_t>> conduct_;
  double resolution_;
  he::SpacePtr space_;
};

class Reached : public Measure {
 public:
  Reached(std::string id, const World& w, std::string quantity, double threshold, std::vector<std::size_t> outside = {})
      : quantity_(std::move(quantity)), threshold_(threshold), outside_(std::move(outside)), space_(std::make_shared<he::SubsetSpace>(std::move(id), detail::ids(w))) {}
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override {
    std::vector<std::size_t> in;
    for (std::size_t k = 0; k < s.world.kinds.size(); k++) {
      if (std::find(outside_.begin(), outside_.end(), k) != outside_.end()) continue;
      if (detail::receipt(s, k, quantity_) > threshold_) in.push_back(k);
    }
    return he::Value::subset(in);
  }
  std::string describe() const override {
    return "the kinds receiving " + quantity_ + " above " + detail::fixed(threshold_, 3) + " per unit" + (outside_.empty() ? "" : ", those intended left out");
  }

 private:
  std::string quantity_;
  double threshold_;
  std::vector<std::size_t> outside_;
  he::SpacePtr space_;
};

class Alike : public Measure {
 public:
  Alike(std::string id, const World& w, std::string quantity, std::vector<std::vector<std::string>> likeness, double tol)
      : quantity_(std::move(quantity)), tol_(tol), space_(std::make_shared<he::PartitionSpace>(std::move(id), detail::ids(w))) {
    likeness_ = static_cast<const he::PartitionSpace&>(*space_).of(likeness);
  }
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override {
    const std::size_t n = s.world.kinds.size();
    std::vector<std::pair<double, std::size_t>> r;
    for (std::size_t k = 0; k < n; k++) r.push_back({detail::receipt(s, k, quantity_), k});
    std::sort(r.begin(), r.end());
    std::vector<std::size_t> label(n, 0);
    std::size_t block = 0;
    for (std::size_t i = 0; i < n; i++) {
      if (i > 0 && r[i].first - r[i - 1].first > tol_) block++;
      label[r[i].second] = block;
    }
    const auto T = he::Value::blocks(label);
    return *space_->apply("meet", {likeness_, T});
  }
  std::string describe() const override { return "the part of the declared likeness that receipt of " + quantity_ + " respects (L ∧ T)"; }
  const he::Value& likeness() const { return likeness_; }

 private:
  std::string quantity_;
  double tol_;
  he::SpacePtr space_;
  he::Value likeness_;
};

class Breach : public Measure {
 public:
  // cuts ascending: a share of unlawful mass at or above cuts[i] falls at level levels[levels.size() − 2 − i] (worst first)
  Breach(std::string id, std::vector<double> cuts, std::vector<std::string> levels) : cuts_(std::move(cuts)) {
    detail::require(levels.size() == cuts_.size() + 1, "one more level than cut");
    for (std::size_t i = 1; i < cuts_.size(); i++) detail::require(cuts_[i] > cuts_[i - 1], "cuts ascending");
    space_ = he::FiniteSpace::chain(std::move(id), std::move(levels));
  }
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override {
    double total = 0;
    for (const auto& k : s.world.kinds) total += k.mass;
    const double sh = unlawful_mass(s.world, s.effects, s.state) / total;
    std::size_t above = 0;
    for (double c : cuts_) above += sh >= c;
    return he::Value::at(cuts_.size() - above);  // the chain runs worst first
  }
  std::string describe() const override { return "the share of all mass acting unlawfully, on the ladder " + space_->describe(); }

 private:
  std::vector<double> cuts_;
  he::SpacePtr space_;
};

class Payoffs : public Measure {
 public:
  Payoffs(std::string id, const World& w, double resolution = 1e-4) : resolution_(resolution) {
    std::vector<he::SpacePtr> parts;
    for (const auto& k : w.kinds) parts.push_back(std::make_shared<he::RealSpace>(k.id, he::Scale::ordinal, "payoff"));
    space_ = std::make_shared<he::ProductSpace>(std::move(id), parts, detail::ids(w));
  }
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override {
    const auto f = payoffs(s.world, s.effects, s.state);
    std::vector<he::Value> parts;
    for (std::size_t k = 0; k < f.size(); k++) {
      double m = 0;
      for (std::size_t a = 0; a < f[k].size(); a++) m += s.state[k][a] * f[k][a];
      parts.push_back(he::Value::real(detail::at_resolution(m, resolution_)));
    }
    return he::Value::tuple(parts);
  }
  std::string describe() const override { return "each kind's mean payoff, compared only by Pareto's order"; }

 private:
  double resolution_;
  he::SpacePtr space_;
};

// A measure of a work's own, by a function and a space.
class Custom : public Measure {
 public:
  Custom(he::SpacePtr space, std::function<he::Value(const Situation&)> f, std::string words) : space_(std::move(space)), f_(std::move(f)), words_(std::move(words)) {}
  he::SpacePtr space() const override { return space_; }
  he::Value value(const Situation& s) const override { return f_(s); }
  std::string describe() const override { return words_; }

 private:
  he::SpacePtr space_;
  std::function<he::Value(const Situation&)> f_;
  std::string words_;
};

// ---- Declared measures and their registry -----------------------------------------------------------------------------------------

struct MeasureDecl {
  std::string kind;      // amount, share, reached, alike, breach, payoffs, or a registered name
  std::string quantity;  // amount, reached, alike
  std::string unit;      // amount
  std::vector<std::string> kinds;                               // amount: restrict to these kinds
  std::vector<std::string> outside;                             // reached: kinds intended, left out
  std::vector<std::pair<std::string, std::string>> conduct;    // share: (kind, conduct)
  double threshold = 1e-9;                                      // reached
  double tol = 1e-6;                                            // alike
  std::vector<std::vector<std::string>> likeness;              // alike
  std::vector<double> cuts;                                     // breach
  std::vector<std::string> levels;                              // breach
  double resolution = 1e-4;                                     // amount, share, payoffs: values to the nearest multiple
};

using MeasureFactory = std::function<MeasurePtr(const std::string& id, const World&, const MeasureDecl&)>;

inline std::map<std::string, MeasureFactory>& measure_registry() {
  static std::map<std::string, MeasureFactory> reg = [] {
    std::map<std::string, MeasureFactory> r;
    r["amount"] = [](const std::string& id, const World& w, const MeasureDecl& d) -> MeasurePtr {
      std::vector<std::size_t> ks;
      for (const auto& k : d.kinds) ks.push_back(w.kind(k));
      return std::make_shared<Amount>(id, d.quantity, d.unit, ks, d.resolution);
    };
    r["share"] = [](const std::string& id, const World& w, const MeasureDecl& d) -> MeasurePtr {
      std::vector<std::pair<std::size_t, std::size_t>> c;
      for (const auto& [k, a] : d.conduct) c.push_back({w.kind(k), w.action(w.kind(k), a)});
      return std::make_shared<Share>(id, c, d.resolution);
    };
    r["reached"] = [](const std::string& id, const World& w, const MeasureDecl& d) -> MeasurePtr {
      std::vector<std::size_t> out;
      for (const auto& k : d.outside) out.push_back(w.kind(k));
      return std::make_shared<Reached>(id, w, d.quantity, d.threshold, out);
    };
    r["alike"] = [](const std::string& id, const World& w, const MeasureDecl& d) -> MeasurePtr { return std::make_shared<Alike>(id, w, d.quantity, d.likeness, d.tol); };
    r["breach"] = [](const std::string& id, const World&, const MeasureDecl& d) -> MeasurePtr { return std::make_shared<Breach>(id, d.cuts, d.levels); };
    r["payoffs"] = [](const std::string& id, const World& w, const MeasureDecl& d) -> MeasurePtr { return std::make_shared<Payoffs>(id, w, d.resolution); };
    return r;
  }();
  return reg;
}

inline MeasurePtr make_measure(const std::string& id, const World& w, const MeasureDecl& d) {
  auto& reg = measure_registry();
  auto it = reg.find(d.kind);
  detail::require(it != reg.end(), "no measure of kind " + d.kind);
  return it->second(id, w, d);
}

}  // namespace legislation::scrutiny
