// Spaces of evaluation: where a criterion's values live, and the only operations that may be performed on them.
//
// A space declares a signature, relations and operations by name with their arities, and answers them on its values. Nothing else is
// assumed: no metric, no number, no total order. The conventional names are those the theories of theories.hpp speak of:
//
//   le       a binary relation, the order (x le y: x is at most y, in the space's own order, whatever "better" is for a criterion)
//   meet     join      binary operations, greatest lower and least upper bounds
//   top      bottom    constants (operations of arity 0)
//   comp     a unary operation, complement
//   plus     zero      an addition and its unit, declared only where values may be added
//
// and a space may declare any other names; a theory that speaks of them can then be checked on it. Equality is identity of values
// (value.hpp) and needs no declaration.
//
// The spaces written here, each a family a person can declare without writing code:
//
//   finite         named elements with tables for any relations and operations (any finite algebra; an order given by its covers
//                  is closed reflexively and transitively; lattice operations derived from the order where they exist)
//   reals          real numbers on a declared scale (ordinal, interval, ratio, absolute); the order, min and max; plus and zero only
//                  when the quantity is declared additive
//   subsets        the subsets of a finite universe under inclusion: a Boolean algebra
//   partitions     the partitions of a finite set under refinement: a lattice that is not distributive once there are three points
//   product        tuples, ordered componentwise (dominance)
//   lexicographic  tuples, ordered by their first component, then their second, …
//   opposite       a space with its order reversed
//
// A space may also claim theories by construction, with the grounds (a theorem and its source); a claim is still checked on the space's
// elements when they are few enough to list, and on a sample otherwise, so that a false claim is found (theories.hpp). New families are
// new subclasses of Space; nothing here needs to change for them.

#pragma once

#include <hermeneia/evaluation/value.hpp>

#include <calx/random/stream.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace hermeneia::evaluation {

struct Operation {
  std::string name;
  std::size_t arity = 2;
  bool relation = false;  // a relation answers true or false; an operation answers a value
};

// A theory the space holds by construction, with the theorem that says so.
struct Claim {
  std::string theory;
  std::string grounds;
};

class Space {
 public:
  virtual ~Space() = default;
  virtual std::string id() const = 0;
  virtual std::string family() const = 0;
  virtual std::string describe() const = 0;
  virtual bool contains(const Value& v) const = 0;
  virtual std::string print(const Value& v) const = 0;
  // A value from its printed form, or nothing when the text is not one.
  virtual std::optional<Value> parse(const std::string& text) const = 0;
  virtual std::vector<Operation> signature() const = 0;
  // A relation's truth, or nothing when the space does not declare it (or the arguments are not its values).
  virtual std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const = 0;
  // An operation's value, or nothing when the space does not declare it.
  virtual std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const = 0;
  // Every element, when there are at most `limit` of them; nothing otherwise.
  virtual std::optional<std::vector<Value>> elements(std::size_t limit) const = 0;
  // Values drawn for checking a space too large to list; the same seed gives the same values.
  virtual std::vector<Value> sample(std::size_t n, std::uint64_t seed) const = 0;
  virtual std::vector<Claim> claims() const { return {}; }

  bool declares(const std::string& name) const {
    for (const auto& o : signature())
      if (o.name == name) return true;
    return false;
  }
};

using SpacePtr = std::shared_ptr<const Space>;

namespace detail {
inline void require(bool ok, const std::string& what) {
  if (!ok) throw std::invalid_argument("hermeneia::evaluation: " + what);
}
inline std::string trim(const std::string& s) {
  std::size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t')) a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) b--;
  return s.substr(a, b - a);
}
// Splits at a separator standing outside every bracket.
inline std::vector<std::string> split_top(const std::string& s, char sep) {
  std::vector<std::string> out;
  int depth = 0;
  std::string cur;
  for (char c : s) {
    if (c == '(' || c == '{' || c == '[') depth++;
    if (c == ')' || c == '}' || c == ']') depth--;
    if (c == sep && depth == 0) {
      out.push_back(trim(cur));
      cur.clear();
    } else {
      cur += c;
    }
  }
  out.push_back(trim(cur));
  return out;
}
inline std::string number_text(double x) {
  std::ostringstream o;
  o.precision(12);
  o << x;
  return o.str();
}
}  // namespace detail

// ---- finite: any finite algebra -------------------------------------------------------------------------------------------------

class FiniteSpace : public Space {
 public:
  using Relation = std::vector<std::vector<char>>;
  using Table = std::vector<std::vector<std::size_t>>;

  FiniteSpace(std::string id, std::vector<std::string> names) : id_(std::move(id)), names_(std::move(names)) {
    detail::require(!names_.empty(), "a finite space needs at least one element");
  }

  // The chain names[0] < names[1] < … (ordinal levels): a total order, with min and max, top and bottom.
  static std::shared_ptr<FiniteSpace> chain(std::string id, std::vector<std::string> names) {
    auto s = std::make_shared<FiniteSpace>(std::move(id), std::move(names));
    const std::size_t n = s->size();
    Relation le(n, std::vector<char>(n, 0));
    for (std::size_t a = 0; a < n; a++)
      for (std::size_t b = a; b < n; b++) le[a][b] = 1;
    s->set_relation("le", le);
    s->derive_lattice();
    s->add_claim({"total_order", "declared as a chain: each element is below every later one"});
    s->add_claim({"distributive_lattice", "every chain is a distributive lattice under min and max (Davey and Priestley 2002, 4.6 and 4.7)"});
    return s;
  }
  // Names with no order at all: a nominal space, of which only equality can be said.
  static std::shared_ptr<FiniteSpace> nominal(std::string id, std::vector<std::string> names) {
    return std::make_shared<FiniteSpace>(std::move(id), std::move(names));
  }
  // An order given by its covers (lower, upper), closed reflexively and transitively; lattice operations derived where they exist.
  static std::shared_ptr<FiniteSpace> from_covers(std::string id, std::vector<std::string> names, const std::vector<std::pair<std::string, std::string>>& covers) {
    auto s = std::make_shared<FiniteSpace>(std::move(id), std::move(names));
    const std::size_t n = s->size();
    Relation le(n, std::vector<char>(n, 0));
    for (std::size_t a = 0; a < n; a++) le[a][a] = 1;
    for (const auto& [lo, hi] : covers) le[s->index(lo)][s->index(hi)] = 1;
    for (std::size_t k = 0; k < n; k++)
      for (std::size_t a = 0; a < n; a++)
        for (std::size_t b = 0; b < n; b++)
          if (le[a][k] && le[k][b]) le[a][b] = 1;
    s->set_relation("le", le);
    s->derive_lattice();
    return s;
  }

  std::size_t size() const { return names_.size(); }
  const std::vector<std::string>& names() const { return names_; }
  std::size_t index(const std::string& name) const {
    for (std::size_t i = 0; i < names_.size(); i++)
      if (names_[i] == name) return i;
    throw std::invalid_argument("hermeneia::evaluation: " + id_ + " has no element " + name);
  }

  void set_relation(const std::string& name, Relation r, std::size_t arity = 2) {
    detail::require(arity == 2, "finite relations are binary here");
    detail::require(r.size() == size(), "relation " + name + " needs a row for every element");
    for (const auto& row : r) detail::require(row.size() == size(), "relation " + name + " needs a column for every element");
    relations_[name] = std::move(r);
  }
  void set_operation(const std::string& name, Table t) {
    detail::require(t.size() == size(), "operation " + name + " needs a row for every element");
    for (const auto& row : t) {
      detail::require(row.size() == size(), "operation " + name + " needs a column for every element");
      for (auto v : row) detail::require(v < size(), "operation " + name + " leaves the carrier");
    }
    binary_[name] = std::move(t);
  }
  void set_unary(const std::string& name, std::vector<std::size_t> t) {
    detail::require(t.size() == size(), "operation " + name + " needs a value for every element");
    for (auto v : t) detail::require(v < size(), "operation " + name + " leaves the carrier");
    unary_[name] = std::move(t);
  }
  void set_constant(const std::string& name, std::size_t v) {
    detail::require(v < size(), "constant " + name + " is not an element");
    constants_[name] = v;
  }
  void add_claim(Claim c) { claims_.push_back(std::move(c)); }

  // Meet and join as greatest lower and least upper bounds of the relation le, and top and bottom, wherever they exist. Returns the
  // first pair with no greatest lower or least upper bound, if any; the operations are set only when every pair has both.
  std::optional<std::pair<std::size_t, std::size_t>> derive_lattice() {
    auto it = relations_.find("le");
    if (it == relations_.end()) return std::nullopt;
    const auto& le = it->second;
    const std::size_t n = size();
    auto bound = [&](std::size_t a, std::size_t b, bool lower) -> std::optional<std::size_t> {
      std::optional<std::size_t> best;
      for (std::size_t c = 0; c < n; c++) {
        const bool is_bound = lower ? (le[c][a] && le[c][b]) : (le[a][c] && le[b][c]);
        if (!is_bound) continue;
        bool greatest = true;
        for (std::size_t d = 0; d < n && greatest; d++) {
          const bool d_bound = lower ? (le[d][a] && le[d][b]) : (le[a][d] && le[b][d]);
          if (d_bound) greatest = lower ? le[d][c] : le[c][d];
        }
        if (greatest) {
          best = c;
          break;
        }
      }
      return best;
    };
    Table meet(n, std::vector<std::size_t>(n, 0)), join(n, std::vector<std::size_t>(n, 0));
    for (std::size_t a = 0; a < n; a++)
      for (std::size_t b = 0; b < n; b++) {
        auto m = bound(a, b, true), j = bound(a, b, false);
        if (!m || !j) return std::make_pair(a, b);
        meet[a][b] = *m, join[a][b] = *j;
      }
    binary_["meet"] = meet, binary_["join"] = join;
    std::size_t top = 0, bottom = 0;
    for (std::size_t a = 0; a < n; a++) top = join[top][a], bottom = meet[bottom][a];
    constants_["top"] = top, constants_["bottom"] = bottom;
    return std::nullopt;
  }

  std::string id() const override { return id_; }
  std::string family() const override { return "finite"; }
  std::string describe() const override {
    std::string s = "a finite space of " + std::to_string(size()) + " elements (";
    for (std::size_t i = 0; i < size(); i++) s += (i ? ", " : "") + names_[i];
    return s + ")";
  }
  bool contains(const Value& v) const override { return v.kind == Value::Kind::element && v.element < size(); }
  std::string print(const Value& v) const override { return contains(v) ? names_[v.element] : "?"; }
  std::optional<Value> parse(const std::string& text) const override {
    const auto t = detail::trim(text);
    for (std::size_t i = 0; i < size(); i++)
      if (names_[i] == t) return Value::at(i);
    return std::nullopt;
  }
  std::vector<Operation> signature() const override {
    std::vector<Operation> out;
    for (const auto& [k, _] : relations_) out.push_back({k, 2, true});
    for (const auto& [k, _] : binary_) out.push_back({k, 2, false});
    for (const auto& [k, _] : unary_) out.push_back({k, 1, false});
    for (const auto& [k, _] : constants_) out.push_back({k, 0, false});
    return out;
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    auto it = relations_.find(relation);
    if (it == relations_.end() || args.size() != 2 || !contains(args[0]) || !contains(args[1])) return std::nullopt;
    return it->second[args[0].element][args[1].element] != 0;
  }
  std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const override {
    for (const auto& a : args)
      if (!contains(a)) return std::nullopt;
    if (args.empty()) {
      auto it = constants_.find(op);
      if (it != constants_.end()) return Value::at(it->second);
    } else if (args.size() == 1) {
      auto it = unary_.find(op);
      if (it != unary_.end()) return Value::at(it->second[args[0].element]);
    } else if (args.size() == 2) {
      auto it = binary_.find(op);
      if (it != binary_.end()) return Value::at(it->second[args[0].element][args[1].element]);
    }
    return std::nullopt;
  }
  std::optional<std::vector<Value>> elements(std::size_t limit) const override {
    if (size() > limit) return std::nullopt;
    std::vector<Value> out;
    for (std::size_t i = 0; i < size(); i++) out.push_back(Value::at(i));
    return out;
  }
  std::vector<Value> sample(std::size_t, std::uint64_t) const override { return *elements(size()); }
  std::vector<Claim> claims() const override { return claims_; }

 private:
  std::string id_;
  std::vector<std::string> names_;
  std::map<std::string, Relation> relations_;
  std::map<std::string, Table> binary_;
  std::map<std::string, std::vector<std::size_t>> unary_;
  std::map<std::string, std::size_t> constants_;
  std::vector<Claim> claims_;
};

// ---- reals: numbers on a declared scale ----------------------------------------------------------------------------------------

// Stevens's levels of measurement (Stevens 1946), each with its admissible transformations: ordinal, the strictly increasing maps;
// interval, x ↦ ax + b with a > 0; ratio, x ↦ ax with a > 0; absolute, the identity. A statement about values is meaningful when its
// truth survives every admissible transformation (Suppes and Zinnes 1963). The order is meaningful on all four; differences from the
// interval level up; ratios from the ratio level up. A nominal quantity is not a number here: declare it as a finite nominal space.
enum class Scale { ordinal, interval, ratio, absolute };

inline std::string word(Scale s) {
  switch (s) {
    case Scale::ordinal: return "ordinal";
    case Scale::interval: return "interval";
    case Scale::ratio: return "ratio";
    case Scale::absolute: return "absolute";
  }
  return "ordinal";
}

class RealSpace : public Space {
 public:
  RealSpace(std::string id, Scale scale, std::string unit = "", bool additive = false, std::optional<double> lo = std::nullopt, std::optional<double> hi = std::nullopt)
      : id_(std::move(id)), scale_(scale), unit_(std::move(unit)), additive_(additive), lo_(lo), hi_(hi) {
    detail::require(!additive_ || scale_ == Scale::ratio || scale_ == Scale::absolute,
                    "only a quantity on a ratio or absolute scale may be declared additive (sums of ordinal or interval values are not meaningful)");
  }
  Scale scale() const { return scale_; }
  const std::string& unit() const { return unit_; }
  bool additive() const { return additive_; }

  std::string id() const override { return id_; }
  std::string family() const override { return "reals"; }
  std::string describe() const override {
    std::string s = "real numbers on an " + word(scale_) + " scale";
    if (scale_ == Scale::ratio || scale_ == Scale::absolute) s = "real numbers on a " + word(scale_) + " scale";
    if (!unit_.empty()) s += ", in " + unit_;
    if (lo_ || hi_) s += ", within [" + (lo_ ? detail::number_text(*lo_) : std::string("−∞")) + ", " + (hi_ ? detail::number_text(*hi_) : std::string("∞")) + "]";
    if (additive_) s += ", additive";
    return s;
  }
  bool contains(const Value& v) const override {
    if (v.kind != Value::Kind::number || !std::isfinite(v.number)) return false;
    return (!lo_ || v.number >= *lo_) && (!hi_ || v.number <= *hi_);
  }
  std::string print(const Value& v) const override { return detail::number_text(v.number); }
  std::optional<Value> parse(const std::string& text) const override {
    try {
      std::size_t used = 0;
      const auto t = detail::trim(text);
      const double x = std::stod(t, &used);
      if (used != t.size()) return std::nullopt;
      Value v = Value::real(x);
      if (!contains(v)) return std::nullopt;
      return v;
    } catch (...) {
      return std::nullopt;
    }
  }
  std::vector<Operation> signature() const override {
    std::vector<Operation> out = {{"le", 2, true}, {"meet", 2, false}, {"join", 2, false}};
    if (additive_) out.push_back({"plus", 2, false}), out.push_back({"zero", 0, false});
    return out;
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    if (relation != "le" || args.size() != 2 || args[0].kind != Value::Kind::number || args[1].kind != Value::Kind::number) return std::nullopt;
    return args[0].number <= args[1].number;
  }
  std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const override {
    for (const auto& a : args)
      if (a.kind != Value::Kind::number) return std::nullopt;
    if (op == "meet" && args.size() == 2) return Value::real(std::min(args[0].number, args[1].number));
    if (op == "join" && args.size() == 2) return Value::real(std::max(args[0].number, args[1].number));
    if (additive_ && op == "plus" && args.size() == 2) return Value::real(args[0].number + args[1].number);
    if (additive_ && op == "zero" && args.empty()) return Value::real(0);
    return std::nullopt;
  }
  std::optional<std::vector<Value>> elements(std::size_t) const override { return std::nullopt; }
  std::vector<Value> sample(std::size_t n, std::uint64_t seed) const override {
    calx::random::Stream rng(seed, 0x4845524Du, 0x52454C53u, 1);
    const double a = lo_.value_or(-1000.0), b = hi_.value_or(1000.0);
    std::vector<Value> out;
    for (double x : {a, b, (a + b) / 2})
      if (contains(Value::real(x))) out.push_back(Value::real(x));
    while (out.size() < n) {
      double x = rng.uniform(a, b);
      if (rng.uniform() < 0.25) x = std::round(x);  // ties and integers, where laws are most often broken
      out.push_back(Value::real(x));
    }
    return out;
  }
  std::vector<Claim> claims() const override {
    std::vector<Claim> out = {
        {"total_order", "the real numbers are totally ordered (any ordered field; Davey and Priestley 2002, 1.3)"},
        {"distributive_lattice", "every chain is a distributive lattice under min and max (Davey and Priestley 2002, 4.6 and 4.7)"}};
    if (additive_)
      out.push_back({"ordered_commutative_monoid", "(ℝ, +, 0) is an abelian group whose order is translation invariant (an ordered field)"});
    return out;
  }

 private:
  std::string id_;
  Scale scale_;
  std::string unit_;
  bool additive_;
  std::optional<double> lo_, hi_;
};

// ---- subsets of a finite universe ------------------------------------------------------------------------------------------------

class SubsetSpace : public Space {
 public:
  SubsetSpace(std::string id, std::vector<std::string> universe) : id_(std::move(id)), universe_(std::move(universe)) {
    detail::require(universe_.size() <= 62, "a universe of at most 62 points");
  }
  const std::vector<std::string>& universe() const { return universe_; }
  std::size_t point(const std::string& name) const {
    for (std::size_t i = 0; i < universe_.size(); i++)
      if (universe_[i] == name) return i;
    throw std::invalid_argument("hermeneia::evaluation: " + id_ + " has no point " + name);
  }
  Value of(const std::vector<std::string>& names) const {
    std::vector<std::size_t> m;
    for (const auto& n : names) m.push_back(point(n));
    return Value::subset(std::move(m));
  }

  std::string id() const override { return id_; }
  std::string family() const override { return "subsets"; }
  std::string describe() const override {
    std::string s = "the subsets of {";
    for (std::size_t i = 0; i < universe_.size(); i++) s += (i ? ", " : "") + universe_[i];
    return s + "} under inclusion";
  }
  bool contains(const Value& v) const override {
    if (v.kind != Value::Kind::set) return false;
    for (std::size_t i = 0; i < v.items.size(); i++)
      if (v.items[i] >= universe_.size() || (i && v.items[i] <= v.items[i - 1])) return false;
    return true;
  }
  std::string print(const Value& v) const override {
    std::string s = "{";
    for (std::size_t i = 0; i < v.items.size(); i++) s += (i ? ", " : "") + (v.items[i] < universe_.size() ? universe_[v.items[i]] : "?");
    return s + "}";
  }
  std::optional<Value> parse(const std::string& text) const override {
    auto t = detail::trim(text);
    if (t.size() < 2 || t.front() != '{' || t.back() != '}') return std::nullopt;
    t = detail::trim(t.substr(1, t.size() - 2));
    std::vector<std::size_t> m;
    if (!t.empty())
      for (const auto& part : detail::split_top(t, ',')) {
        bool found = false;
        for (std::size_t i = 0; i < universe_.size(); i++)
          if (universe_[i] == part) m.push_back(i), found = true;
        if (!found) return std::nullopt;
      }
    return Value::subset(std::move(m));
  }
  std::vector<Operation> signature() const override {
    return {{"le", 2, true}, {"meet", 2, false}, {"join", 2, false}, {"comp", 1, false}, {"top", 0, false}, {"bottom", 0, false}};
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    if (relation != "le" || args.size() != 2 || !contains(args[0]) || !contains(args[1])) return std::nullopt;
    return std::includes(args[1].items.begin(), args[1].items.end(), args[0].items.begin(), args[0].items.end());
  }
  std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const override {
    for (const auto& a : args)
      if (!contains(a)) return std::nullopt;
    std::vector<std::size_t> out;
    if (op == "meet" && args.size() == 2) {
      std::set_intersection(args[0].items.begin(), args[0].items.end(), args[1].items.begin(), args[1].items.end(), std::back_inserter(out));
      return Value::subset(out);
    }
    if (op == "join" && args.size() == 2) {
      std::set_union(args[0].items.begin(), args[0].items.end(), args[1].items.begin(), args[1].items.end(), std::back_inserter(out));
      return Value::subset(out);
    }
    if (op == "comp" && args.size() == 1) {
      for (std::size_t i = 0; i < universe_.size(); i++)
        if (!std::binary_search(args[0].items.begin(), args[0].items.end(), i)) out.push_back(i);
      return Value::subset(out);
    }
    if (op == "top" && args.empty()) {
      for (std::size_t i = 0; i < universe_.size(); i++) out.push_back(i);
      return Value::subset(out);
    }
    if (op == "bottom" && args.empty()) return Value::subset({});
    return std::nullopt;
  }
  std::optional<std::vector<Value>> elements(std::size_t limit) const override {
    const std::size_t n = universe_.size();
    if (n >= 62 || (std::size_t{1} << n) > limit) return std::nullopt;
    std::vector<Value> out;
    for (std::uint64_t mask = 0; mask < (std::uint64_t{1} << n); mask++) {
      std::vector<std::size_t> m;
      for (std::size_t i = 0; i < n; i++)
        if (mask >> i & 1) m.push_back(i);
      out.push_back(Value::subset(m));
    }
    return out;
  }
  std::vector<Value> sample(std::size_t count, std::uint64_t seed) const override {
    calx::random::Stream rng(seed, 0x48455253u, 0x55425345u, 2);
    std::vector<Value> out;
    for (std::size_t k = 0; k < count; k++) {
      std::vector<std::size_t> m;
      for (std::size_t i = 0; i < universe_.size(); i++)
        if (rng.uniform() < 0.5) m.push_back(i);
      out.push_back(Value::subset(m));
    }
    return out;
  }
  std::vector<Claim> claims() const override {
    return {{"boolean_algebra", "the subsets of a set under inclusion, intersection, union and complement form a Boolean algebra (Davey and Priestley 2002, 1.6 and 4.16)"}};
  }

 private:
  std::string id_;
  std::vector<std::string> universe_;
};

// ---- partitions of a finite set under refinement -------------------------------------------------------------------------------

class PartitionSpace : public Space {
 public:
  PartitionSpace(std::string id, std::vector<std::string> points) : id_(std::move(id)), points_(std::move(points)) {
    detail::require(!points_.empty(), "a partition space needs at least one point");
  }
  const std::vector<std::string>& points() const { return points_; }
  // A partition from its blocks, each a list of point names; points not named stand alone.
  Value of(const std::vector<std::vector<std::string>>& blocks) const {
    std::vector<std::size_t> label(points_.size());
    for (std::size_t i = 0; i < label.size(); i++) label[i] = blocks.size() + i;
    for (std::size_t b = 0; b < blocks.size(); b++)
      for (const auto& name : blocks[b]) {
        bool found = false;
        for (std::size_t i = 0; i < points_.size(); i++)
          if (points_[i] == name) label[i] = b, found = true;
        detail::require(found, id_ + " has no point " + name);
      }
    return Value::blocks(label);
  }

  std::string id() const override { return id_; }
  std::string family() const override { return "partitions"; }
  std::string describe() const override {
    std::string s = "the partitions of {";
    for (std::size_t i = 0; i < points_.size(); i++) s += (i ? ", " : "") + points_[i];
    return s + "} under refinement (finer below coarser)";
  }
  bool contains(const Value& v) const override {
    if (v.kind != Value::Kind::partition || v.items.size() != points_.size()) return false;
    return Value::blocks(v.items).items == v.items;  // canonical
  }
  std::string print(const Value& v) const override {
    std::string s = "{";
    std::size_t blocks = 0;
    for (auto l : v.items) blocks = std::max(blocks, l + 1);
    for (std::size_t b = 0; b < blocks; b++) {
      if (b) s += " | ";
      bool first = true;
      for (std::size_t i = 0; i < v.items.size(); i++)
        if (v.items[i] == b) s += (first ? "" : " ") + points_[i], first = false;
    }
    return s + "}";
  }
  std::optional<Value> parse(const std::string& text) const override {
    auto t = detail::trim(text);
    if (t.size() < 2 || t.front() != '{' || t.back() != '}') return std::nullopt;
    t = t.substr(1, t.size() - 2);
    std::vector<std::vector<std::string>> blocks;
    for (const auto& part : detail::split_top(t, '|')) {
      std::vector<std::string> names;
      std::istringstream in(part);
      for (std::string w; in >> w;) names.push_back(w);
      blocks.push_back(names);
    }
    try {
      return of(blocks);
    } catch (...) {
      return std::nullopt;
    }
  }
  std::vector<Operation> signature() const override {
    return {{"le", 2, true}, {"meet", 2, false}, {"join", 2, false}, {"top", 0, false}, {"bottom", 0, false}};
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    if (relation != "le" || args.size() != 2 || !contains(args[0]) || !contains(args[1])) return std::nullopt;
    // p refines q: points together in p are together in q.
    const auto& p = args[0].items;
    const auto& q = args[1].items;
    for (std::size_t i = 0; i < p.size(); i++)
      for (std::size_t j = i + 1; j < p.size(); j++)
        if (p[i] == p[j] && q[i] != q[j]) return false;
    return true;
  }
  std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const override {
    for (const auto& a : args)
      if (!contains(a)) return std::nullopt;
    const std::size_t n = points_.size();
    if (op == "meet" && args.size() == 2) {
      std::vector<std::size_t> label(n);
      for (std::size_t i = 0; i < n; i++) label[i] = args[0].items[i] * n + args[1].items[i];
      return Value::blocks(label);
    }
    if (op == "join" && args.size() == 2) {
      std::vector<std::size_t> parent(n);
      for (std::size_t i = 0; i < n; i++) parent[i] = i;
      auto find = [&](std::size_t x) {
        while (parent[x] != x) x = parent[x] = parent[parent[x]];
        return x;
      };
      for (const auto* p : {&args[0].items, &args[1].items})
        for (std::size_t i = 0; i < n; i++)
          for (std::size_t j = i + 1; j < n; j++)
            if ((*p)[i] == (*p)[j]) parent[find(i)] = find(j);
      std::vector<std::size_t> label(n);
      for (std::size_t i = 0; i < n; i++) label[i] = find(i);
      return Value::blocks(label);
    }
    if (op == "top" && args.empty()) return Value::blocks(std::vector<std::size_t>(n, 0));
    if (op == "bottom" && args.empty()) {
      std::vector<std::size_t> label(n);
      for (std::size_t i = 0; i < n; i++) label[i] = i;
      return Value::blocks(label);
    }
    return std::nullopt;
  }
  std::optional<std::vector<Value>> elements(std::size_t limit) const override {
    // Restricted growth strings: a[0] = 0, a[i] ≤ 1 + max(a[0..i−1]).
    const std::size_t n = points_.size();
    std::vector<Value> out;
    std::vector<std::size_t> a(n, 0), m(n, 0);
    while (true) {
      out.push_back(Value::blocks(a));
      if (out.size() > limit) return std::nullopt;
      std::size_t i = n - 1;
      while (i > 0 && a[i] == m[i - 1] + 1) i--;
      if (i == 0) break;
      a[i]++;
      m[i] = std::max(m[i - 1], a[i]);
      for (std::size_t j = i + 1; j < n; j++) a[j] = 0, m[j] = m[i];
    }
    return out;
  }
  std::vector<Value> sample(std::size_t count, std::uint64_t seed) const override {
    calx::random::Stream rng(seed, 0x48455250u, 0x41525449u, 3);
    std::vector<Value> out;
    for (std::size_t k = 0; k < count; k++) {
      std::vector<std::size_t> label(points_.size());
      const std::uint64_t blocks = 1 + rng.below(points_.size());
      for (auto& l : label) l = rng.below(blocks);
      out.push_back(Value::blocks(label));
    }
    return out;
  }
  std::vector<Claim> claims() const override {
    return {{"bounded_lattice", "the partitions of a set under refinement form a complete lattice (Ore 1942; Birkhoff 1967, ch. I §9); it is not distributive once there are three points"}};
  }

 private:
  std::string id_;
  std::vector<std::string> points_;
};

// ---- products, lexicographic products and opposites -----------------------------------------------------------------------------

namespace detail {
// Theories kept by componentwise products when every component holds them (Davey and Priestley 2002, 1.25, 2.15, 4.x; products of
// Boolean algebras are Boolean). A total order is not kept.
inline const std::vector<std::string>& product_kept() {
  static const std::vector<std::string> kept = {"preorder", "partial_order", "meet_semilattice", "join_semilattice", "lattice",
                                                "bounded_lattice", "distributive_lattice", "boolean_algebra"};
  return kept;
}
inline bool claims_theory(const Space& s, const std::string& t) {
  for (const auto& c : s.claims())
    if (c.theory == t) return true;
  return false;
}
}  // namespace detail

class ProductSpace : public Space {
 public:
  ProductSpace(std::string id, std::vector<SpacePtr> parts, std::vector<std::string> labels = {})
      : id_(std::move(id)), parts_(std::move(parts)), labels_(std::move(labels)) {
    detail::require(!parts_.empty(), "a product of at least one space");
    if (labels_.empty())
      for (const auto& p : parts_) labels_.push_back(p->id());
    detail::require(labels_.size() == parts_.size(), "a label for every component");
  }
  const std::vector<SpacePtr>& parts() const { return parts_; }
  const std::vector<std::string>& labels() const { return labels_; }

  std::string id() const override { return id_; }
  std::string family() const override { return "product"; }
  std::string describe() const override {
    std::string s = "the product of ";
    for (std::size_t i = 0; i < parts_.size(); i++) s += (i ? " × " : "") + labels_[i];
    return s + ", ordered componentwise";
  }
  bool contains(const Value& v) const override {
    if (v.kind != Value::Kind::tuple || v.parts.size() != parts_.size()) return false;
    for (std::size_t i = 0; i < parts_.size(); i++)
      if (!parts_[i]->contains(v.parts[i])) return false;
    return true;
  }
  std::string print(const Value& v) const override {
    std::string s = "(";
    for (std::size_t i = 0; i < v.parts.size() && i < parts_.size(); i++) s += (i ? "; " : "") + parts_[i]->print(v.parts[i]);
    return s + ")";
  }
  std::optional<Value> parse(const std::string& text) const override {
    auto t = detail::trim(text);
    if (t.size() < 2 || t.front() != '(' || t.back() != ')') return std::nullopt;
    const auto items = detail::split_top(t.substr(1, t.size() - 2), ';');
    if (items.size() != parts_.size()) return std::nullopt;
    std::vector<Value> vs;
    for (std::size_t i = 0; i < items.size(); i++) {
      auto v = parts_[i]->parse(items[i]);
      if (!v) return std::nullopt;
      vs.push_back(*v);
    }
    return Value::tuple(std::move(vs));
  }
  std::vector<Operation> signature() const override {
    std::vector<Operation> out;
    for (const auto& op : parts_[0]->signature()) {
      bool all = true;
      for (const auto& p : parts_) all = all && p->declares(op.name);
      if (all) out.push_back(op);
    }
    return out;
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    for (const auto& a : args)
      if (!contains(a)) return std::nullopt;
    for (std::size_t i = 0; i < parts_.size(); i++) {
      std::vector<Value> comp;
      for (const auto& a : args) comp.push_back(a.parts[i]);
      auto h = parts_[i]->holds(relation, comp);
      if (!h) return std::nullopt;
      if (!*h) return false;
    }
    return true;
  }
  std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const override {
    for (const auto& a : args)
      if (!contains(a)) return std::nullopt;
    std::vector<Value> out;
    for (std::size_t i = 0; i < parts_.size(); i++) {
      std::vector<Value> comp;
      for (const auto& a : args) comp.push_back(a.parts[i]);
      auto v = parts_[i]->apply(op, comp);
      if (!v) return std::nullopt;
      out.push_back(*v);
    }
    return Value::tuple(std::move(out));
  }
  std::optional<std::vector<Value>> elements(std::size_t limit) const override {
    std::vector<Value> acc = {Value::tuple({})};
    for (const auto& p : parts_) {
      auto es = p->elements(limit);
      if (!es) return std::nullopt;
      std::vector<Value> next;
      for (const auto& a : acc)
        for (const auto& e : *es) {
          if (next.size() >= limit) return std::nullopt;
          Value t = a;
          t.parts.push_back(e);
          next.push_back(std::move(t));
        }
      acc = std::move(next);
    }
    return acc;
  }
  std::vector<Value> sample(std::size_t n, std::uint64_t seed) const override {
    std::vector<std::vector<Value>> cols;
    for (std::size_t i = 0; i < parts_.size(); i++) cols.push_back(parts_[i]->sample(n, seed + 7919 * (i + 1)));
    std::vector<Value> out;
    for (std::size_t k = 0; k < n; k++) {
      std::vector<Value> t;
      for (const auto& c : cols) t.push_back(c[k % c.size()]);
      out.push_back(Value::tuple(std::move(t)));
    }
    return out;
  }
  std::vector<Claim> claims() const override {
    std::vector<Claim> out;
    for (const auto& t : detail::product_kept()) {
      bool all = true;
      for (const auto& p : parts_) all = all && detail::claims_theory(*p, t);
      if (all) out.push_back({t, "a product of spaces that hold " + t + " by construction holds it componentwise (Davey and Priestley 2002, 1.25 and 2.15)"});
    }
    return out;
  }

 private:
  std::string id_;
  std::vector<SpacePtr> parts_;
  std::vector<std::string> labels_;
};

class LexicographicSpace : public Space {
 public:
  LexicographicSpace(std::string id, std::vector<SpacePtr> parts) : id_(std::move(id)), parts_(std::move(parts)), product_("lex-carrier", parts_) {}

  std::string id() const override { return id_; }
  std::string family() const override { return "lexicographic"; }
  std::string describe() const override {
    std::string s = "the lexicographic product of ";
    for (std::size_t i = 0; i < parts_.size(); i++) s += (i ? ", then " : "") + parts_[i]->id();
    return s;
  }
  bool contains(const Value& v) const override { return product_.contains(v); }
  std::string print(const Value& v) const override { return product_.print(v); }
  std::optional<Value> parse(const std::string& text) const override { return product_.parse(text); }
  std::vector<Operation> signature() const override {
    for (const auto& p : parts_)
      if (!p->declares("le")) return {};
    return {{"le", 2, true}};
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    if (relation != "le" || args.size() != 2 || !contains(args[0]) || !contains(args[1])) return std::nullopt;
    for (std::size_t i = 0; i < parts_.size(); i++) {
      const auto& a = args[0].parts[i];
      const auto& b = args[1].parts[i];
      if (a == b) continue;
      auto ab = parts_[i]->holds("le", {a, b});
      auto ba = parts_[i]->holds("le", {b, a});
      if (!ab || !ba) return std::nullopt;
      if (*ab && *ba) continue;  // equivalent in a preorder: look further
      return *ab;                // strictly below, or not below (strictly above or incomparable)
    }
    return true;
  }
  std::optional<Value> apply(const std::string&, const std::vector<Value>&) const override { return std::nullopt; }
  std::optional<std::vector<Value>> elements(std::size_t limit) const override { return product_.elements(limit); }
  std::vector<Value> sample(std::size_t n, std::uint64_t seed) const override { return product_.sample(n, seed); }
  std::vector<Claim> claims() const override {
    std::vector<Claim> out;
    for (const std::string t : {"partial_order", "total_order"}) {
      bool all = true;
      for (const auto& p : parts_) all = all && detail::claims_theory(*p, t);
      if (all) out.push_back({t, "a lexicographic product of " + t + "s is a " + t + " (Davey and Priestley 2002, 1.26)"});
    }
    return out;
  }

 private:
  std::string id_;
  std::vector<SpacePtr> parts_;
  ProductSpace product_;
};

class OppositeSpace : public Space {
 public:
  OppositeSpace(std::string id, SpacePtr base) : id_(std::move(id)), base_(std::move(base)) {}
  const SpacePtr& base() const { return base_; }

  std::string id() const override { return id_; }
  std::string family() const override { return "opposite"; }
  std::string describe() const override { return base_->describe() + ", its order reversed"; }
  bool contains(const Value& v) const override { return base_->contains(v); }
  std::string print(const Value& v) const override { return base_->print(v); }
  std::optional<Value> parse(const std::string& text) const override { return base_->parse(text); }
  std::vector<Operation> signature() const override {
    std::vector<Operation> out;
    for (const auto& o : base_->signature())
      if (o.name == "le" || o.name == "meet" || o.name == "join" || o.name == "top" || o.name == "bottom" || o.name == "comp") out.push_back(o);
    return out;
  }
  std::optional<bool> holds(const std::string& relation, const std::vector<Value>& args) const override {
    if (relation != "le" || args.size() != 2) return std::nullopt;
    return base_->holds("le", {args[1], args[0]});
  }
  std::optional<Value> apply(const std::string& op, const std::vector<Value>& args) const override {
    static const std::map<std::string, std::string> dual = {{"meet", "join"}, {"join", "meet"}, {"top", "bottom"}, {"bottom", "top"}, {"comp", "comp"}};
    auto it = dual.find(op);
    if (it == dual.end()) return std::nullopt;
    return base_->apply(it->second, args);
  }
  std::optional<std::vector<Value>> elements(std::size_t limit) const override { return base_->elements(limit); }
  std::vector<Value> sample(std::size_t n, std::uint64_t seed) const override { return base_->sample(n, seed); }
  std::vector<Claim> claims() const override {
    std::vector<Claim> out;
    for (const auto& c : base_->claims())
      if (c.theory != "ordered_commutative_monoid") out.push_back({c.theory, "the dual of a " + c.theory + " is one (the duality principle; Davey and Priestley 2002, 1.19 and 2.20)"});
    return out;
  }

 private:
  std::string id_;
  SpacePtr base_;
};

}  // namespace hermeneia::evaluation
