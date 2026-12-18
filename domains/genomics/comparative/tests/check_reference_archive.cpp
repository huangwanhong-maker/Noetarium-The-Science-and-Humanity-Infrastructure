#include <genomics/comparative/reference_archive.hpp>
#include <calx/verification/check.hpp>
#include <filesystem>
#include <cstdlib>
#include <fstream>
using namespace genomics::comparative;
int main() {
  calx::verification::Suite s;
  auto read = [](std::string x) {
    std::istringstream f(x);
    return ReferenceLayout::read("r1", f);
  };
  auto layout = read(" # names\r\nx 5\ny 3\nz 2");
  s.require("span and release", layout.release() == "r1" && layout.span() == 10);
  s.require("inclusive threshold", layout.continuity() == Continuity{5, 1} && layout.continuity(51) == Continuity{3, 2});
  s.require("NG50 and LG50 use external denominator",
            layout.continuity(50, 19) == Continuity{2, 3} && !layout.continuity(50, 21));
  s.require("area and effective count",
            std::abs(layout.au_n() - 3.8L) < 1e-14L && std::abs(layout.effective_count() - 100.L / 38) < 1e-14L);
  s.require("selection recomputes", layout.select({"z", "y"}).span() == 5);
  auto d = layout.compare(read("z 2\nx 8\nw 5"));
  s.require("layout differences", d.added == std::vector<std::string>{"w"} && d.removed == std::vector<std::string>{"y"} &&
                                      d.resized == std::vector<std::string>{"x"} &&
                                      d.unchanged == std::vector<std::string>{"z"});
  auto huge = read("a 18446744073709551614\nb 1");
  s.require("avoid overflow in Nx", huge.continuity(100) == Continuity{1, 2});
  auto rejects = [&](auto f) {
    try {
      f();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  for (auto invalid :
       {"a -10", "a 0", "a 3kb", "a 1 x", "a 1\na 2", "a 18446744073709551616", "a 18446744073709551615\nb 1", ""})
    s.require("bad or overflowing archive table", rejects([&] { read(invalid); }));
  s.require("invalid percent and selection", rejects([&] { layout.continuity(0); }) &&
                                                 rejects([&] { layout.select({"x", "x"}); }) &&
                                                 rejects([&] { layout.select({"w"}); }));
  const auto* cache = std::getenv("SCIENCE_CACHE");
  const auto dir = std::filesystem::path(cache ? cache : GENOMICS_CACHE) / "ucsc-reference-sizes";
  struct Expected {
    std::string id;
    size_t count;
    Length span;
    Continuity half;
  };
  std::map<std::string, ReferenceLayout> builds;
  for (const Expected& e : std::vector<Expected>{{"dm6", 1870, 143726002, {25286936, 3}},
                                                 {"hg19", 93, 3137161264, {146364022, 9}},
                                                 {"hg38", 455, 3209286105, {145138636, 9}},
                                                 {"hs1", 25, 3117292070, {150617247, 9}},
                                                 {"mm39", 61, 2728222451, {130530862, 9}},
                                                 {"sacCer3", 17, 12157105, {924431, 6}}}) {
    auto path = dir / (e.id + ".chrom.sizes");
    if (!std::filesystem::exists(path)) {
      s.skip(e.id + " chrom.sizes absent");
      continue;
    }
    std::ifstream f(path);
    auto a = ReferenceLayout::read(e.id, f);
    s.require(e.id + " span, count, N50 and L50",
              a.span() == e.span && a.records().size() == e.count && a.continuity() == e.half);
    builds.emplace(e.id, std::move(a));
  }
  if (builds.contains("hg38") && builds.contains("hs1")) {
    auto& a = builds.at("hg38");
    auto& b = builds.at("hs1");
    std::vector<std::string> common;
    for (auto& [name, n] : b.records())
      common.push_back(name);
    auto restricted = a.select(common);
    s.require("separate matched from full coordinate totals",
              restricted.span() < b.span() && a.span() > b.span() && a.compare(b).removed.size() == 430);
  }
  return s.done();
}
