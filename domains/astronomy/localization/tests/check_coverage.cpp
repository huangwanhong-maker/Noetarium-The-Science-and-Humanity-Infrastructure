#include "common.hpp"
namespace {
void coding(Suite& s) {
  s.require("lowest UNIQ", Cell(4) == Cell::nested(0, 0));
  s.require("highest UNIQ", Cell((Index{1} << 62) - 1).range().hi == sky_size);
  for (unsigned k = 0; k <= depth; ++k) {
    auto m = Index{12} << (2 * k);
    for (auto n : {Index{0}, m / 3, m - 1}) {
      auto c = Cell::nested(k, n);
      s.require("cell roundtrip", Cell(c.uniq()) == c && c.pixel() == n && c.order() == k);
      s.check("equal area", c.area() * double(m) - 4 * std::numbers::pi, 1e-14);
      if (k != depth) s.require("ancestry", c.child(3).ancestor(k) == c && c.child(3).range().hi == c.range().hi);
    }
  }
  auto sky = Coverage::sky();
  s.require("twelve faces", sky.cells().size() == 12 && Coverage(sky.cells()) == sky);
  auto tiny = Coverage(std::array{Cell::nested(29, 0), Cell::nested(29, sky_size - 1)});
  s.require("two leaf holes", (sky - tiny).count() == sky_size - 2 && Coverage((sky - tiny).cells()) == sky - tiny);
  s.require("underflow", rejects([] { Cell(3); }));
  s.require("overflow", rejects([] { Cell(Index{1} << 62); }));
  s.require("bad order", rejects([] { Cell::nested(30, 0); }));
  s.require("pixel bound", rejects([] { Cell::nested(1, 48); }));
  s.require("ancestor bound", rejects([] { Cell(4).ancestor(1); }));
  s.require("child bound", rejects([] { Cell(4).child(4); }));
  s.require("finest", rejects([] { Cell::nested(29, 0).child(0); }));
}
void coverage(Suite& s) {
  std::mt19937 gen(2718);
  constexpr int n = 12 * 256;
  for (int trial = 0; trial < 72; trial++) {
    std::array<unsigned, n> labels{};
    std::array<Coverage, 2> sets;
    for (unsigned j = 0; j < 2; ++j) {
      std::vector<Cell> input;
      for (unsigned k = 0; k < 1 + unsigned(trial); ++k) {
        unsigned order = gen() % 5;
        auto count = 12u << (2 * order);
        const unsigned id = static_cast<unsigned>(gen() % count), length = n / count;
        input.push_back(Cell::nested(order, id));
        for (auto i = id * length; i < (id + 1) * length; ++i)
          labels.at(i) |= 1u << j;
      }
      sets[j] = Coverage(input);
    }
    auto& [a, b] = sets;
    auto verify = [&](Coverage z, auto test) {
      std::size_t total = 0;
      bool matches = true;
      for (unsigned i = 0; i < n; ++i) {
        bool hit = test(labels[i]);
        total += hit;
        if (hit != (z.covered(Cell::nested(4, i)) > 0)) matches = false;
      }
      s.require("raster agrees", matches);
      s.check("total matched area", z.area() - 4 * std::numbers::pi * total / n, 3e-15);
      s.require("canonical cells", Coverage(z.cells()) == z);
    };
    verify(a & b, [](auto v) { return v == 3; });
    verify(a | b, [](auto v) { return v > 0; });
    verify(a - b, [](auto v) { return v == 1; });
    verify(b - a, [](auto v) { return v == 2; });
  }
}
} // namespace
int main() {
  Suite s;
  coding(s);
  coverage(s);
  return s.done();
}
