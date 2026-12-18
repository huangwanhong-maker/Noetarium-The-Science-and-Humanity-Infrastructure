#include "common.hpp"

int main() {
  Suite s;
  std::vector<Range> t(85, {3099, 3099});
  t.front() = {3100, 3200};
  auto d = stress(t, {3000, 3000});
  s.require("full calendar positions", d.size() == 2 && d[0].end == 84 && d[1].end == 85);
  s.require("include full anomaly at equality", d[0].accumulated.low == 100 && d[0].published.low == 14);
  s.require("exclude expired heat", d[1].accumulated.high == 0);
  t[84] = {3101, 3101};
  d = stress(t, {2999, 3001});
  s.require("shared reference corner", d[0].accumulated.high == 201 + 83 * 100 && d[0].accumulated.low == 0);
  s.require("short series has no completed window", stress(t, {3000, 3000}, {86}).empty());
  for (int j = 0; j < 80; ++j) {
    std::vector<int> values;
    for (int k = 0; k < 15; ++k)
      values.push_back((k * k + 31 * j + 13 * k * j) % 65 - 8);
    Rule r{1 + static_cast<std::size_t>(j % 7), j % 20 + 1};
    std::vector<Report> data;
    for (std::size_t i = r.days; i <= values.size(); ++i) {
      auto value = direct(std::span(values).subspan(i - r.days, r.days), j % 24 - 7, r.trigger);
      data.push_back({i, {std::max(0, value - j % 2), value + j % 3}});
    }
    if (j % 3 == 2) data[0].published = {2, 3};
    auto answer = identify(values, data, {-15, 55}, r);
    bool ok = true;
    for (int b = -15; b <= 55; ++b) {
      bool feasible = true;
      for (auto row : data)
        feasible &= row.published.contains(direct(std::span(values).subspan(row.end - r.days, r.days), b, r.trigger));
      ok &= feasible == bool(answer && answer->contains(b));
    }
    s.require("entire identified set versus exhaustive lattice", ok);
  }
  std::vector<int> values(90, 3000);
  auto any = identify(values, {}, {2900, 3100});
  s.require("no reports leave the prior", any && any->low == 2900 && any->high == 3100);
  std::array rows{Report{84, {0, 0}}, Report{84, {1, 2}}};
  s.require("inconsistent duplicate", !identify(values, rows, {2850, 3100}));
  rejects(s, "empty horizon", [&] { stress(t, {3000, 3000}, {0}); });
  rejects(s, "invalid threshold", [&] { stress(t, {3000, 3000}, {7, 0}); });
  rejects(s, "out of range", [&] { stress(t, {-10001, 2000}); });
  rejects(s, "reversed band", [&] { stress(std::array{Range{1, 0}}, {0, 0}); });
  rejects(s, "not a completed report", [&] { identify(values, std::array{Report{83, {0, 0}}}, {0, 1}); });
  rejects(s, "wrong day", [&] { identify(values, std::array{Report{91, {0, 0}}}, {0, 1}); });
  rejects(s, "negative heat", [&] { identify(values, std::array{Report{84, {-1, 0}}}, {0, 1}); });
  return s.done();
}
