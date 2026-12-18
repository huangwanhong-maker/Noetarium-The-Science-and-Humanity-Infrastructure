// HEALPix NESTED cells and sky coverage in IVOA NUNIQ notation.
#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::localization {
using Index = std::uint64_t;
inline constexpr unsigned depth = 29;
inline constexpr Index sky_size = Index{12} << (2 * depth);
inline constexpr double pixel_area = 4 * std::numbers::pi / static_cast<double>(sky_size);

struct Interval {
  Index lo, hi; // half-open descendants at order 29
  bool operator==(const Interval&) const = default;
  double area() const { return static_cast<double>(hi - lo) * pixel_area; }
};

class Cell {
  Index code;

public:
  explicit Cell(Index uniq) : code(uniq) {
    if (uniq < 4 || uniq >= (Index{1} << 62)) throw std::invalid_argument("NUNIQ outside orders 0 through 29");
  }
  static Cell nested(unsigned order, Index pixel) {
    if (order > depth || pixel >= (Index{12} << (2 * order))) throw std::invalid_argument("invalid NESTED cell");
    return Cell((Index{4} << (2 * order)) + pixel);
  }
  Index uniq() const { return code; }
  unsigned order() const { return static_cast<unsigned>(std::bit_width(code) - 3) / 2; }
  Index pixel() const { return code - (Index{4} << (2 * order())); }
  Interval range() const {
    auto shift = 2 * (depth - order());
    return {pixel() << shift, (pixel() + 1) << shift};
  }
  Cell ancestor(unsigned level) const {
    if (level > order()) throw std::invalid_argument("not an ancestor order");
    return Cell(code >> (2 * (order() - level)));
  }
  Cell child(unsigned i) const {
    if (i >= 4 || order() == depth) throw std::invalid_argument("invalid child");
    return Cell(4 * code + i);
  }
  double area() const { return range().area(); }
  bool operator==(const Cell&) const = default;
};

class Coverage {
  std::vector<Interval> spans;
  void append(Interval v) {
    if (v.lo >= v.hi) return;
    if (!spans.empty() && spans.back().hi >= v.lo)
      spans.back().hi = std::max(spans.back().hi, v.hi);
    else
      spans.push_back(v);
  }

public:
  Coverage() = default;
  explicit Coverage(std::span<const Cell> cells) {
    std::vector<Interval> raw;
    for (auto c : cells)
      raw.push_back(c.range());
    std::sort(raw.begin(), raw.end(), [](auto a, auto b) { return a.lo < b.lo; });
    for (auto r : raw)
      append(r);
  }
  static Coverage sky() {
    Coverage c;
    c.append({0, sky_size});
    return c;
  }
  bool operator==(const Coverage&) const = default;
  const std::vector<Interval>& ranges() const { return spans; }
  bool empty() const { return spans.empty(); }
  Index count() const {
    Index n = 0;
    for (auto [lo, hi] : spans)
      n += hi - lo;
    return n;
  }
  double area() const { return static_cast<double>(count()) * pixel_area; }
  Index covered(Cell c) const {
    auto [a, b] = c.range();
    auto it = std::lower_bound(spans.begin(), spans.end(), a, [](auto r, Index p) { return r.hi <= p; });
    Index n = 0;
    for (; it != spans.end() && it->lo < b; ++it)
      n += std::min(it->hi, b) - std::max(it->lo, a);
    return n;
  }
  std::vector<Cell> cells() const {
    std::vector<Cell> out;
    for (auto [a, b] : spans)
      while (a < b) {
        // Maximal aligned base-four block starting here. Never cross a base face.
        unsigned k = std::min(
            {depth, static_cast<unsigned>(std::countr_zero(a)) / 2, static_cast<unsigned>(std::bit_width(b - a) - 1) / 2});
        out.push_back(Cell::nested(depth - k, a >> (2 * k)));
        a += Index{1} << (2 * k);
      }
    return out;
  }
  friend Coverage operator|(const Coverage& a, const Coverage& b) {
    Coverage out;
    auto j = b.spans.begin();
    for (auto r : a.spans) {
      while (j != b.spans.end() && j->lo < r.lo)
        out.append(*j++);
      out.append(r);
    }
    while (j != b.spans.end())
      out.append(*j++);
    return out;
  }
  friend Coverage operator&(const Coverage& a, const Coverage& b) {
    Coverage out;
    auto i = a.spans.begin(), j = b.spans.begin();
    while (i != a.spans.end() && j != b.spans.end()) {
      out.append({std::max(i->lo, j->lo), std::min(i->hi, j->hi)});
      if (i->hi < j->hi)
        ++i;
      else
        ++j;
    }
    return out;
  }
  friend Coverage operator-(const Coverage& a, const Coverage& b) {
    Coverage out;
    auto j = b.spans.begin();
    for (auto [lo, hi] : a.spans) {
      while (j != b.spans.end() && j->hi <= lo)
        ++j;
      for (; j != b.spans.end() && j->lo < hi; ++j) {
        out.append({lo, j->lo});
        lo = j->hi;
        if (lo >= hi) break;
      }
      out.append({lo, hi});
    }
    return out;
  }
};
} // namespace astronomy::localization
