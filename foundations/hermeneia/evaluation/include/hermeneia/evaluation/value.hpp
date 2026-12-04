// Values of evaluation: what an evaluation answers, before anything says how values compare.
//
// A value is an element of a finite carrier, a real number, a subset of a finite universe, a partition of a finite set, or a tuple of
// values. Which of these a criterion answers in, and what may be said of two of them (that one is below the other, that they have a
// meet, that they may be added), is the business of the space it belongs to (spaces.hpp), never of the value itself: a number in a
// space declared ordinal may be compared and never added. Sets are kept sorted and without repetition, partitions as the canonical
// labelling of their blocks (each point labelled by the order in which its block is first met), so that equal values are equal as data.

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hermeneia::evaluation {

struct Value {
  enum class Kind : std::uint8_t { element, number, set, partition, tuple };
  Kind kind = Kind::element;
  std::size_t element = 0;         // element: its index in a finite carrier
  double number = 0;               // number
  std::vector<std::size_t> items;  // set: its members, sorted and distinct; partition: each point's block, canonically labelled
  std::vector<Value> parts;        // tuple: its components

  static Value at(std::size_t i) {
    Value v;
    v.kind = Kind::element, v.element = i;
    return v;
  }
  static Value real(double x) {
    Value v;
    v.kind = Kind::number, v.number = x;
    return v;
  }
  static Value subset(std::vector<std::size_t> members) {
    std::sort(members.begin(), members.end());
    members.erase(std::unique(members.begin(), members.end()), members.end());
    Value v;
    v.kind = Kind::set, v.items = std::move(members);
    return v;
  }
  // A partition from any labelling of its points: points with equal labels share a block.
  static Value blocks(const std::vector<std::size_t>& labels) {
    Value v;
    v.kind = Kind::partition;
    std::vector<std::size_t> seen;
    v.items.reserve(labels.size());
    for (std::size_t l : labels) {
      auto it = std::find(seen.begin(), seen.end(), l);
      if (it == seen.end()) {
        v.items.push_back(seen.size());
        seen.push_back(l);
      } else {
        v.items.push_back(static_cast<std::size_t>(it - seen.begin()));
      }
    }
    return v;
  }
  static Value tuple(std::vector<Value> parts) {
    Value v;
    v.kind = Kind::tuple, v.parts = std::move(parts);
    return v;
  }
};

inline bool operator==(const Value& a, const Value& b) {
  if (a.kind != b.kind) return false;
  switch (a.kind) {
    case Value::Kind::element: return a.element == b.element;
    case Value::Kind::number: return a.number == b.number;
    case Value::Kind::set:
    case Value::Kind::partition: return a.items == b.items;
    case Value::Kind::tuple: return a.parts == b.parts;
  }
  return false;
}
inline bool operator!=(const Value& a, const Value& b) { return !(a == b); }

// A total order on values as data, for keeping them in sets and maps; it says nothing of their worth.
inline bool operator<(const Value& a, const Value& b) {
  if (a.kind != b.kind) return a.kind < b.kind;
  switch (a.kind) {
    case Value::Kind::element: return a.element < b.element;
    case Value::Kind::number: return a.number < b.number;
    case Value::Kind::set:
    case Value::Kind::partition: return a.items < b.items;
    case Value::Kind::tuple: return a.parts < b.parts;
  }
  return false;
}

// The distinct values of a list, in the order first met.
inline std::vector<Value> distinct(const std::vector<Value>& vs) {
  std::vector<Value> out;
  for (const auto& v : vs)
    if (std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v);
  return out;
}

}  // namespace hermeneia::evaluation
