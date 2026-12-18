// Parallel deterministic rewriting. The ordered word and the commutative
// incidence representation answer different questions about the same grammar.
#pragma once

#include <morphe/algebra/matrix.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace developmental_biology::botany {
using morphe::arithmetic::Integer;

struct Rule {
  char symbol;
  std::string successor;
};

struct Census {
  Integer total;
  std::map<char, Integer> counts;

  Integer count(char symbol) const {
    auto it = counts.find(symbol);
    return it == counts.end() ? Integer(0) : it->second;
  }
};

// P(z)/Q(z) in ascending powers. Q(0) = 1. No common factors are cancelled.
struct GrowthSeries {
  std::vector<Integer> numerator, denominator;
};

class LSystem {
  using Matrix = morphe::algebra::Matrix;

 public:
  // Symbols outside the rules are fixed. A production may erase its input.
  // The stack symbols are fixed and every rule must balance on its own.
  explicit LSystem(std::string axiom, std::vector<Rule> rules = {}) : axiom_(std::move(axiom)) {
    if (axiom_.empty()) throw std::invalid_argument("LSystem needs a nonempty axiom");
    validate(axiom_);
    std::map<char, std::string> table;
    for (auto& rule : rules) {
      if (!symbol(rule.symbol) || rule.symbol == '[' || rule.symbol == ']')
        throw std::invalid_argument("invalid L-system predecessor");
      validate(rule.successor);
      if (!table.emplace(rule.symbol, std::move(rule.successor)).second)
        throw std::invalid_argument("multiple rules for one predecessor");
    }

    // Include only reachable symbols. Separate the order of first discovery
    // from map ordering so that axiom and rule order determine the basis.
    auto discover = [&](std::string_view word) {
      for (char c : word)
        if (alphabet_.find(c) == std::string::npos) {
          index_[key(c)] = alphabet_.size();
          alphabet_.push_back(c);
        }
    };
    discover(axiom_);
    for (std::size_t i = 0; i < alphabet_.size(); ++i) {
      const char c = alphabet_[i];
      auto it = table.find(c);
      replacements_.push_back(it == table.end() ? std::string(1, c) : std::move(it->second));
      discover(replacements_.back());
    }
    const auto m = alphabet_.size();
    start_ = Matrix(m, 1);
    incidence_ = Matrix(m, m);
    for (char c : axiom_) start_(index_[key(c)], 0) += 1;
    for (std::size_t i = 0; i < m; ++i)
      for (char c : replacements_[i]) incidence_(index_[key(c)], i) += 1;
  }

  const std::string& alphabet() const { return alphabet_; }
  const std::string& axiom() const { return axiom_; }
  const Matrix& incidence() const { return incidence_; }  // (output, input)

  Census census(std::uint64_t generation, std::size_t bit_budget = 65536) const {
    auto check = [&](const Integer& x) {
      if (x.bit_length() > bit_budget) throw std::length_error("L-system census bit budget exceeded");
    };
    auto counts = start_;
    auto power = incidence_;
    for (const auto& x : counts.a) check(x);
    while (generation) {
      for (const auto& x : power.a) check(x);
      if (generation & 1) {
        counts = power * counts;
        for (const auto& x : counts.a) check(x);
      }
      generation >>= 1;
      if (generation) power = power * power;
    }
    Census result;
    for (std::size_t i = 0; i < alphabet_.size(); ++i) {
      result.total += counts(i, 0);
      result.counts.emplace(alphabet_[i], std::move(counts(i, 0)));
    }
    check(result.total);
    return result;
  }

  // Faddeev-LeVerrier gives Q = det(I - zM) and adj(I - zM) = sum B_k z^k.
  // Select a single symbol or the whole word length with the output row.
  GrowthSeries growth_series(std::optional<char> selected = std::nullopt) const {
    const auto m = alphabet_.size();
    GrowthSeries series;
    series.denominator.push_back(1);
    auto b = Matrix::identity(m);
    for (std::size_t k = 1; k <= m; ++k) {
      const auto coefficient = b * start_;
      Integer p;
      for (std::size_t i = 0; i < m; ++i)
        if (!selected || *selected == alphabet_[i]) p += coefficient(i, 0);
      series.numerator.push_back(std::move(p));
      b = incidence_ * b;
      Integer trace;
      for (std::size_t i = 0; i < m; ++i) trace += b(i, i);
      const auto q = morphe::arithmetic::exact_div(-trace, k);
      series.denominator.push_back(q);
      for (std::size_t i = 0; i < m; ++i) b(i, i) += q;
    }
    return series;
  }

  // Emit at most count symbols starting at an exact, zero-based offset.
  // Saturating lengths at first + count preserves every skip decision.
  template<class Visitor>
  std::size_t visit(std::size_t generation, Integer first, std::size_t count, Visitor&& emit) const {
    if (first < 0) throw std::invalid_argument("negative L-system offset");
    if (!count) return 0;
    const Integer cap = first + count;
    const auto m = alphabet_.size();
    if (m == 0 || axiom_.empty()) throw std::logic_error("empty L-system");
    if (generation >= 1'000'000 / m || cap.bit_length() > 536'870'912 / ((generation + 1) * m))
      throw std::length_error("L-system traversal table too large");
    std::vector<Integer> lengths((generation + 1) * m);
    for (std::size_t i = 0; i < m; ++i) lengths[i] = 1;
    for (std::size_t d = 1; d <= generation; ++d)
      for (std::size_t i = 0; i < m; ++i) {
        auto& len = lengths[d * m + i];
        for (char c : replacements_[i]) {
          len += lengths[(d - 1) * m + index_[key(c)]];
          if (len >= cap) {
            len = cap;
            break;
          }
        }
      }
    struct Frame { std::string_view rest; std::size_t depth; };
    std::vector<Frame> stack{{axiom_, generation}};
    std::size_t emitted = 0;
    while (!stack.empty() && emitted < count) {
      auto& frame = stack.back();
      const char c = frame.rest.front();
      const auto d = frame.depth;
      frame.rest.remove_prefix(1);
      if (frame.rest.empty()) stack.pop_back();
      const auto i = index_[key(c)];
      const auto& len = lengths[d * m + i];
      if (first >= len) {
        first -= len;
      } else if (d == 0 || (replacements_[i].size() == 1 && replacements_[i][0] == c)) {
        emit(c);
        ++emitted;
      } else {
        stack.push_back({replacements_[i], d - 1});
      }
    }
    return emitted;
  }

  std::string slice(std::size_t generation, Integer first, std::size_t count) const {
    std::string word;
    visit(generation, std::move(first), count, [&](char c) { word.push_back(c); });
    return word;
  }

  template<class Visitor>
  void stream(std::size_t generation, std::size_t limit, Visitor&& emit) const {
    std::size_t n = 0;
    if (limit == static_cast<std::size_t>(-1))
      throw std::invalid_argument("stream limit must leave room for an end check");
    visit(generation, 0, limit + 1, [&](char c) {
      if (n == limit) throw std::length_error("L-system word exceeds symbol limit");
      ++n;
      emit(c);
    });
  }

  std::string word(std::size_t generation, std::size_t limit = 1'000'000) const {
    std::string word;
    stream(generation, limit, [&](char c) { word.push_back(c); });
    return word;
  }

 private:
  static bool symbol(char c) { return c >= '!' && c <= '~'; }
  static std::size_t key(char c) { return static_cast<unsigned char>(c); }
  static void validate(std::string_view word) {
    std::size_t depth = 0;
    for (char c : word) {
      if (!symbol(c)) throw std::invalid_argument("L-system symbols must be visible ASCII");
      if (c == '[') ++depth;
      if (c == ']') {
        if (!depth) throw std::invalid_argument("unmatched L-system pop");
        --depth;
      }
    }
    if (depth) throw std::invalid_argument("unmatched L-system push");
  }

  std::string axiom_, alphabet_;
  std::vector<std::string> replacements_;
  std::array<std::size_t, 128> index_{};
  Matrix incidence_, start_;
};
} // namespace developmental_biology::botany
