#include <chemistry/isotopes/observation.hpp>
#include <molecular_science/graphs/smiles.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <map>
#include <string_view>

namespace {
using namespace chemistry::isotopes;
using calx::verification::Suite;
using Vector = std::vector<double>;
constexpr double bad = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  s.require(name, caught);
}

void composition_checks(Suite& s) {
  for (int z : {1, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 19, 20, 35, 36, 54}) {
    const Composition c{{element(z)}, 1};
    const auto atoms = fine(c, {1});
    const auto bins = nominal(c, 20);
    s.require("supported element mass and abundance", atoms.peaks.size() == natural(z).size() &&
                                                          bins.peaks.size() == atoms.peaks.size() &&
                                                          std::abs(bins.retained - 1) < 1.e-15);
  }
  const auto water = molecular_science::graphs::molecule("O");
  const auto isotope = molecular_science::graphs::molecule("[2H]O[2H]");
  const auto ammonium = molecular_science::graphs::molecule("[15NH4+]");
  s.require("graph input with hydrogen labels", water.ok && isotope.ok && ammonium.ok);
  const auto light = moments(composition(water.molecule));
  s.check("implicit hydrogens", light.lightest_mass - 18.01056468403, 1e-14);
  const auto heavy = moments(composition(isotope.molecule));
  s.check("D2O graph preserves isotopes", heavy.lightest_mass - 20.02311817581, 1e-14);
  const auto ion = composition(ammonium.molecule);
  s.require("ammonium charge", ion.charge == 1);
  s.check("ammonium ion mass", moments(ion).lightest_mass - (15.00010889888 + 4 * 1.00782503223 - electron_mass_u), 5e-15);
  const Composition sulfur{{element(16), element(8, 4)}, -2};
  s.check("anion electron sign and charge division",
          mz(moments(sulfur).lightest_mass, -2) - (.5 * (31.9720711744 + 4 * 15.99491461957) + electron_mass_u), 1e-14);
  const auto xenon = moments({{element(54)}, 0});
  s.check("lightest xenon", xenon.lightest_mass - 123.9058920, 1e-14);
  s.check("principal xenon", xenon.principal_mass - 131.9041550856, 1e-14);
  const Composition fixed{{enriched(8, 3, Vector{0, 0, 1})}};
  s.check("fixed isotope variance", moments(fixed).variance, 0);
  s.require("origin follows supported positive isotope", nominal(fixed, 0).peaks.front().nominal == 54);
}

// An independent exponential-size atom-by-atom expansion for small molecules.
struct Reference {
  std::map<std::vector<int>, long double> probabilities;
  std::map<int, std::vector<std::pair<long double, long double>>> nominal;
};
Reference direct(const Composition& c) {
  Reference ref;
  std::size_t width = 0;
  for (const auto& g : c.groups)
    width += g.isotopes.size();
  std::vector<int> active(width);
  auto visit = [&](auto&& self, std::size_t group, int remaining, std::size_t offset, long double p, long double mass,
                   int number) -> void {
    if (!remaining) {
      if (++group == c.groups.size()) {
        ref.probabilities[active] += p;
        ref.nominal[number].emplace_back(mass, p);
        return;
      }
      offset += c.groups[group - 1].isotopes.size();
      remaining = c.groups[group].atoms;
    }
    const auto& g = c.groups[group];
    for (std::size_t j = 0; j < g.isotopes.size(); ++j) {
      const auto& isotope = g.isotopes[j];
      ++active[offset + j];
      self(self, group, remaining - 1, offset, p * isotope.probability, mass + isotope.mass, number + isotope.number);
      --active[offset + j];
    }
  };
  visit(visit, 0, c.groups.front().atoms, 0, 1, -static_cast<long double>(c.charge) * electron_mass_u, 0);
  return ref;
}

void compare(Suite& s, const Composition& c) {
  const auto ref = direct(c);
  const auto full = fine(c, {1});
  s.require("all fine configurations accounted for",
            full.stop == Stop::exhausted && full.peaks.size() == ref.probabilities.size());
  s.check("unit probability", full.retained - 1, 1e-14);
  double last = 1, maxerror = 0;
  bool ordered = true;
  std::set<std::vector<int>> unique;
  for (const auto& peak : full.peaks) {
    unique.insert(peak.counts);
    ordered &= peak.probability <= last * (1 + 1e-14);
    maxerror = std::max(maxerror, std::abs(peak.probability / static_cast<double>(ref.probabilities.at(peak.counts)) - 1));
    last = peak.probability;
  }
  s.require("monotone probability order, no duplicates", ordered && unique.size() == full.peaks.size());
  s.check("fine probabilities vs all atom assignments", maxerror, 1e-13);
  const auto binned = nominal(c, 100);
  s.require("nominal support", binned.peaks.size() == ref.nominal.size());
  double prob = 0, mean = 0, var = 0;
  const auto overall = moments(c);
  long double observed = 0, spread = 0;
  for (const auto& group : binned.peaks) {
    auto& lines = ref.nominal.at(group.nominal);
    long double p = 0, m = 0, v = 0;
    for (auto [x, q] : lines) {
      p += q;
      m += x * q;
    }
    m /= p;
    for (auto [x, q] : lines)
      v += q * (x - m) * (x - m) / p;
    prob = std::max(prob, std::abs(static_cast<double>(group.probability / p) - 1));
    mean = std::max(mean, std::abs(group.centroid - static_cast<double>(m)));
    var = std::max(var, std::abs(group.variance - static_cast<double>(v)));
    observed += group.probability * group.centroid;
    spread += group.probability * (group.variance + std::pow(group.centroid - overall.mean_mass, 2));
  }
  s.check("absolute centroid error", mean, 1e-12);
  s.check("relative nominal probability error", prob, 2e-14);
  s.check("intrinsic mass variance error", var, 2e-16);
  s.check("total expectation", static_cast<double>(observed) - overall.mean_mass, 1e-12);
  s.check("total variance", static_cast<double>(spread) - overall.variance, 2e-12);
  const auto prefix = nominal(c, 2);
  double exact = 0;
  for (const auto& group : binned.peaks)
    if (group.nominal <= binned.peaks.front().nominal + 2) exact += group.probability;
  s.check("cutoff preserves earlier bins", prefix.retained - exact, 1e-15);
}

void enumeration(Suite& s) {
  compare(s, {{element(7), element(8, 3)}, -1});
  compare(s, {{element(17, 2), element(6), element(1, 2)}, 1});
  compare(s, {{element(54, 2), element(36)}, 2});
  compare(s, {{element(16, 2), enriched(8, 4, Vector{.105, .842, .053}), element(12)}, -2});
  compare(s, {{enriched(6, 3, Vector{.5, .5}), element(6, 2), element(6, 1, 13), element(1, 2)}});
  const Composition salt{{element(11, 2), element(17, 2)}};
  const auto series = nominal(salt, 4);
  s.require("chloride skips M+1 and M+3",
            series.peaks.size() == 3 && series.peaks[1].nominal - series.peaks[0].nominal == 2);
  s.check("chlorine dimer binomial multiplicity", series.peaks[1].probability - 2 * .2424 * .7576, 4e-16);
  const Composition many{{element(6, 1000)}};
  const auto small = fine(many, {.99});
  s.require("mode need not be all-light", small.peaks.front().counts[1] == 10);
  const auto& tail = small.peaks.back();
  s.require("shortest prefix for coverage",
            small.stop == Stop::coverage && small.retained >= .99 && small.retained - tail.probability < .99);
  const auto limited = fine(many, {1, 2, 20});
  s.require("peak limit visible", limited.stop == Stop::peak_limit && limited.peaks.size() == 2 && limited.retained < .99);
  const auto capped = fine(many, {1, 20, 1});
  s.require("state limit visible", capped.stop == Stop::state_limit && capped.peaks.size() == 1);
  const auto huge = fine({{enriched(6, 1000000, Vector{.5, .5})}}, {.9, 1, 10});
  // Central binomial coefficient / 2^1000000 via the leading Stirling terms.
  const double n = 500000;
  const double expected = (1 - 1 / (8 * n) + 1 / (128 * n * n)) / std::sqrt(std::numbers::pi * n);
  s.check("million atoms without enumeration", huge.peaks.front().probability / expected - 1, 1.e-12);
  const Composition large{{element(6, 1000), element(1, 2000)}};
  s.check("large population M0", nominal(large, 0).retained / (std::pow(.9893, 1000) * std::pow(.999885, 2000)) - 1,
          4e-13);
  const auto complete = fine({{element(6, 200)}}, {1, 201, 201});
  s.require("log probabilities survive double underflow", complete.stop == Stop::exhausted &&
                                                              complete.peaks.back().probability == 0 &&
                                                              std::isfinite(complete.peaks.back().log_probability));
}

void response(Suite& s) {
  const auto sodium = fine({{element(11)}, 1}, {1});
  const double center = sodium.peaks.front().mass;
  const Instrument im{4e4};
  const double width = fwhm(im, center);
  const auto p = observe(sodium, Vector{0, center - .5 * width, center, center + .5 * width, 100}, im);
  s.check("integrated normalization", p.captured - 1, 1e-14);
  s.check("central Gaussian interval", p.probabilities[1] + p.probabilities[2] - std::erf(std::sqrt(std::log(2.))), 5e-12);
  s.check("symmetric Gaussian", p.probabilities[0] - p.probabilities[3], 1e-13);
  const double sigma = width / std::sqrt(8 * std::log(2.));
  const auto far = observe(sodium, Vector{center + 10 * sigma, center + 11 * sigma}, im);
  s.check("tiny ten sigma tail", far.captured / 7.619661958203076e-24 - 1, 4e-10);
  const auto partial = fine({{element(54)}, 1}, {.5});
  const auto narrow = observe(partial, Vector{131.5, 132.5}, im);
  s.check("omitted configurations separate from finite window", narrow.omitted + narrow.outside + narrow.captured - 1,
          1e-15);
  s.require("tails and missing peaks both visible", narrow.omitted > 0 && narrow.outside > 0);
  const auto drift = observe(sodium, Vector{0, center, 100}, {4e4, 200, Resolution::constant, 100});
  s.require("positive ppm calibration", drift.probabilities[0] < 1e-12);
  const Instrument orbitrap{8e4, 100, Resolution::orbitrap};
  s.check("Orbitrap linewidth scaling", fwhm(orbitrap, 400) / fwhm(orbitrap, 100) - 8, 1e-14);
  const auto doubly = fine({{element(12, 1, 24)}, 2});
  const auto pos = observe(doubly, Vector{0, 12.5, 25}, im);
  s.check("detector axis uses charge", pos.probabilities.front() - 1, 1e-15);
}

void invalid(Suite& s) {
  rejects(s, "unsupported element", [] { element(120); });
  rejects(s, "unknown fixed isotope", [] { element(8, 1, 20); });
  rejects(s, "negative atom count", [] { element(6, -1); });
  rejects(s, "inconsistent enrichment", [] { enriched(6, 2, Vector{.1, .5}); });
  rejects(s, "non-finite enrichment", [] { enriched(6, 2, Vector{bad, 1}); });
  rejects(s, "isotope label order", [] { fine({{{1, {{2, 2., .5}, {1, 1., .5}}}}}); });
  rejects(s, "neutral has no m/z", [] { mz(1., 0); });
  rejects(s, "empty composition", [] { nominal({}, 2); });
  rejects(s, "negative cutoff", [] { nominal({{element(1)}}, -1); });
  rejects(s, "zero requested coverage", [] { fine({{element(6)}}, {0}); });
  rejects(s, "zero frontier", [] { fine({{element(6)}}, {1, 1, 0}); });
  rejects<std::length_error>(s, "nominal integer overflow", [] { fine({{element(6, std::numeric_limits<int>::max())}}); });
  rejects(s, "negative ion mass", [] { moments({{element(1)}, 5000}); });
  const auto sodium = fine({{element(11)}, 1});
  rejects(s, "nonmonotone detector", [&] { observe(sodium, Vector{1, 1}, {1}); });
  rejects(s, "infinite resolution", [&] { observe(sodium, Vector{1, 2}, {INFINITY}); });
  rejects(s, "invalid ppm drift", [&] { observe(sodium, Vector{1, 2}, {2, 200, Resolution::constant, -1e6}); });
  rejects(s, "inconsistent peak mass total", [&] {
    auto p = sodium;
    p.retained = .1;
    observe(p, Vector{1, 2}, {2});
  });
}
} // namespace

int main() {
  Suite s;
  composition_checks(s);
  enumeration(s);
  response(s);
  invalid(s);
  return s.done();
}
