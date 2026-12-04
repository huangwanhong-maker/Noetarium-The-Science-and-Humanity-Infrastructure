// Checks of linguistics/landscape on signs made for them (invented places and signs): counting a bilingual sign once for each of
// its languages and once as a sign; Hill numbers of an even assemblage equal to its number of languages at every order; two
// places compared at a common coverage; a language clustered in one half of a district found by Moran's I and a scattered one
// not; and visibility read against census shares through Wilson's interval.

#include <linguistics/landscape/landscape.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::corpus;
using namespace linguistics::landscape;

namespace {

Corpus district(std::uint64_t seed) {
  Corpus c;
  c.id = "signs";
  c.schema = default_schema();
  for (const char* l : {"en", "zh", "vi", "el", "it", "ar"}) {
    Entity e;
    e.id = l; e.kind = "language"; e.name = l;
    c.entities.push_back(e);
  }
  calx::random::Stream r(seed, 0x5349474eu, 1, 0);
  // a grid of 8 × 8 blocks about 400 m apart; Chinese signs in the western half only, Greek scattered everywhere
  int n = 0;
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 8; j++)
      for (int k = 0; k < 6; k++) {
        Item it;
        it.id = "s" + std::to_string(n++);
        it.kind = "sign";
        it.when = read_when("2026-11");
        it.place = at(-37.80 - 0.0036 * i, 144.95 + 0.0045 * j, 5);
        it.languages = {"en"};
        if (j < 4 && r.uniform() < 0.6) it.languages.push_back("zh");
        if (r.uniform() < 0.2) it.languages.push_back("el");
        c.items.push_back(it);
      }
  return c;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  {
    Corpus c;
    c.schema = default_schema();
    Item a;
    a.id = "a"; a.kind = "sign"; a.languages = {"en", "zh"};
    Item b = a;
    b.id = "b"; b.languages = {"en"};
    c.items = {a, b};
    const auto k = counts(c);
    s.require("a bilingual sign counted once for each language", k.at("en") == 2 && k.at("zh") == 1);
    s.require("and once as a sign", signs(c, {}) == 2);
  }
  {
    const auto d = diversity({{"a", 10}, {"b", 10}, {"c", 10}, {"d", 10}});
    s.require("an even assemblage of four: Hill numbers 4 at orders 0, 1 and 2", std::abs(d.observed[0] - 4) < 1e-12 && std::abs(d.observed[1] - 4) < 1e-9 && std::abs(d.observed[2] - 4) < 1e-9);
    s.require("with no singletons its coverage is complete and nothing is undetected", std::abs(d.coverage - 1) < 1e-12 && std::abs(d.richness.estimate - 4) < 1e-12);
    const auto u = diversity({{"a", 30}, {"b", 5}, {"c", 1}, {"d", 1}, {"e", 1}});
    s.require("an uneven one with singletons: estimated richness above the observed five", u.richness.estimate > 5 && u.coverage < 1);
    s.require("and order 2 below order 1 below order 0", u.observed[2] < u.observed[1] && u.observed[1] < u.observed[0]);
    const auto cmp = at_common_coverage({{"a", 30}, {"b", 5}, {"c", 1}, {"d", 1}, {"e", 1}}, {{"a", 3}, {"b", 3}, {"c", 2}}, 0);
    s.require("two places compared at one coverage, each read at its own size", cmp.coverage > 0 && cmp.coverage <= 1 && cmp.size_a > 0 && cmp.size_b > 0);
  }
  {
    const Corpus c = district(7);
    s.require("the district of signs has no faults", faults(c).empty(), join_faults(faults(c)));
    const auto zh = field(c, "zh", 8);
    const auto el = field(c, "el", 8);
    s.require("signs fall into enough cells to test", zh.tested && zh.cells.size() >= 16, std::to_string(zh.cells.size()));
    s.require("Chinese, in the western half only, is clustered (Moran's I > 0.3, permutation p < 0.01)", zh.moran.I > 0.3 && zh.moran.p_permutation < 0.01,
              "I = " + std::to_string(zh.moran.I) + ", p = " + std::to_string(zh.moran.p_permutation));
    s.require("Greek, scattered at random, is not (permutation p > 0.01)", el.moran.p_permutation > 0.01, "I = " + std::to_string(el.moran.I) + ", p = " + std::to_string(el.moran.p_permutation));
    Selection west;
    west.centre = at(-37.8126, 144.9567, 0);
    west.radius_m = 900;
    s.require("a selection by place counts fewer signs than the whole", signs(c, west) < signs(c, {}) && signs(c, west) > 0);
  }
  {
    const auto v = visibility({{"zh", 30}, {"en", 95}, {"vi", 1}}, 100, {{"zh", 0.10}, {"en", 0.70}, {"vi", 0.012}, {"it", 0.06}});
    const auto pick = [&](const std::string& l) { for (const auto& x : v) if (x.language == l) return x; return Visibility{}; };
    const auto [lo, hi] = tyche::probability::wilson_interval(30, 100);
    s.require("Chinese: 30 of 100 signs, its interval Wilson's", pick("zh").share == 0.3 && pick("zh").lower == lo && pick("zh").upper == hi);
    s.require("more visible than its 10% of speakers", pick("zh").reading == "above");
    s.require("English on 95 signs, above its 70%", pick("en").reading == "above");
    s.require("Vietnamese on 1 sign, within its 1.2%", pick("vi").reading == "within");
    s.require("Italian on no sign, below its 6%", pick("it").reading == "below" && pick("it").signs == 0);
  }
  {
    // 93 signs whose language no record says: no language can be read as under-visible from them
    const auto v = visibility({{"und", 93}}, 93, {{"en", 0.66}, {"zh", 0.07}});
    const auto pick = [&](const std::string& l) { for (const auto& x : v) if (x.language == l) return x; return Visibility{}; };
    s.require("with every sign undetermined, English's 66% is undetermined, not below: its bound runs to 1",
              pick("en").reading == "undetermined" && pick("en").undetermined == 93 && pick("en").upper_bound > 1 - 1e-12 && pick("zh").reading == "undetermined");
    // 50 signs, 10 undetermined: above survives them, below must clear the bound with all ten
    const auto w = visibility({{"en", 35}, {"zh", 0}, {"und", 10}, {"vi", 5}}, 50, {{"en", 0.97}, {"zh", 0.30}, {"vi", 0.01}, {"it", 0.70}});
    const auto at = [&](const std::string& l) { for (const auto& x : w) if (x.language == l) return x; return Visibility{}; };
    const auto [lo45, hi45] = tyche::probability::wilson_interval(45, 50);
    s.require("a bound counts every undetermined sign as bearing the language", std::abs(at("en").upper_bound - hi45) < 1e-15 && lo45 < hi45);
    s.require("English at 97% lies above even the bound with the ten (" + std::to_string(hi45) + "): below", at("en").reading == "below");
    s.require("Chinese at 30% lies within its bound: undetermined", at("zh").reading == "undetermined");
    s.require("Vietnamese on 5 of 50 signs is above its 1% whatever the ten bear", at("vi").reading == "above");
    s.require("Italian at 70%, on no sign, lies above the bound of ten in fifty (33%): below whatever the ten bear", at("it").reading == "below" && at("it").upper_bound < 0.34);
  }
  {
    // signs whose records name no language at all: counted as undetermined, bounding every language and no class of diversity
    Corpus c;
    c.schema = default_schema();
    for (int k = 0; k < 94; k++) {
      Item it;
      it.id = "q" + std::to_string(k);
      it.kind = "sign";
      if (k == 0) it.languages = {"en"};
      c.items.push_back(it);
    }
    const auto n = counts(c);
    s.require("93 signs with no language named are counted under und, one under en", n.at("und") == 93 && n.at("en") == 1 && n.size() == 2);
    const auto v = visibility(n, signs(c, {}), {{"en", 0.66}});
    const auto en = std::find_if(v.begin(), v.end(), [](const Visibility& x) { return x.language == "en"; });
    s.require("so English at 66% is undetermined, never below", en != v.end() && en->reading == "undetermined" && en->undetermined == 93);
    const auto d = diversity(n);
    s.require("and diversity counts one language, English, with 93 items set aside as undetermined", d.languages == std::vector<std::string>{"en"} && d.undetermined == 93 && d.items == 1);
    const auto cmp = at_common_coverage(n, {{"en", 3}, {"zh", 2}, {"und", 40}});
    s.require("places compared at a common coverage leave the undetermined out", cmp.coverage > 0 && cmp.coverage <= 1);
  }
  return s.done();
}
