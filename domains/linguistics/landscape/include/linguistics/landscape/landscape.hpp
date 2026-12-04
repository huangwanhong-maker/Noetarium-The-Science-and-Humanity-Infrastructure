// The languages of a place (ADR 0215): the linguistic landscape and the diversity of what a corpus holds there.
//
// "The language of public road signs, advertising billboards, street names, place names, commercial shop signs, and public signs
// on government buildings combines to form the linguistic landscape of a given territory" (Landry and Bourhis 1997, Linguistic
// landscape and ethnolinguistic vitality, Journal of Language and Social Psychology 16, 23–49, at 25). A sign in two languages
// counts once for each (Backhaus 2007, Linguistic Landscapes, §4). From a corpus, the items of chosen kinds within a region and
// an interval are counted by language, and read:
//
//   diversity    as an assemblage of classes, the languages its classes and the items its individuals: Hill numbers of orders
//                0, 1 and 2 observed and estimated, Chao1 with its interval, and the sample's coverage (tyche's classes; Chao and
//                Jost 2012, Coverage-based rarefaction and extrapolation, Ecology 93, 2533–2547). Two places are compared at a
//                common coverage, never by their raw counts, which grow with effort;
//   space        each language's share of the items in each H3 cell, and Moran's I of that share over the cells with k nearest
//                neighbours (tyche's spatial);
//   visibility   each language's share of the signs, with Wilson's interval, against its share of speakers in a census: above,
//                within or below. The two shares measure different things (who writes on walls, who speaks at home) and their
//                difference is read, not judged. A sign whose record does not say its language (`und`) may bear any language:
//                each language's share is then only bounded, between its own signs and its own with every undetermined one
//                (a partial identification after Manski 2003, Partial Identification of Probability Distributions), and a
//                census share inside those bounds is read "undetermined": the record cannot say whether the language is
//                over- or under-visible.

#pragma once

#include <linguistics/corpus/corpus.hpp>

#include <tyche/classes/asymptotic.hpp>
#include <tyche/classes/rarefaction.hpp>
#include <tyche/classes/richness.hpp>
#include <tyche/probability/proportions.hpp>
#include <tyche/spatial/autocorrelation.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linguistics::landscape {

using corpus::Corpus;

struct Selection {
  Place centre;                                          // unknown: everywhere
  double radius_m = std::numeric_limits<double>::infinity();
  double from = -std::numeric_limits<double>::infinity(), to = std::numeric_limits<double>::infinity();
  std::set<std::string> kinds;                           // empty: every kind of item
  bool made = false;                                     // count generated and invented items too
};

inline bool selected(const Corpus& c, const corpus::Item& i, const Selection& s) {
  if (!s.made && (i.origin == corpus::Origin::generated || i.origin == corpus::Origin::invented)) return false;
  if (!s.kinds.empty()) {
    bool ok = false;
    for (const auto& k : s.kinds) ok |= c.schema.beneath(i.kind, k);
    if (!ok) return false;
  }
  if (s.centre.known && (!i.place.known || distance_m(s.centre, i.place) > s.radius_m)) return false;
  if (std::isfinite(s.from) || std::isfinite(s.to)) {
    // the window [from, to) and the item's time, both read half-open as When reads them
    if (!i.when.known || !meet(When{true, s.from, s.to}, i.when)) return false;
  }
  return true;
}

// Items by language: each selected item counted once for each language it is in, and an item whose record names no language
// counted once under `undetermined_language`, so that every selected item is counted somewhere and visibility() can bound by it.
inline std::map<std::string, double> counts(const Corpus& c, const Selection& s = {}, const std::string& undetermined_language = "und") {
  std::map<std::string, double> out;
  for (const auto& i : c.items)
    if (selected(c, i, s)) {
      if (i.languages.empty()) out[undetermined_language] += 1;
      for (const auto& l : i.languages) out[l] += 1;
    }
  return out;
}

struct Diversity {
  std::vector<std::string> languages;
  std::vector<double> counts;
  double items = 0;
  double undetermined = 0;  // items whose language is not said: left out of the classes, since "not said" is no language
  double observed[3] = {0, 0, 0};
  double estimate[3] = {0, 0, 0};
  double coverage = 0;
  tyche::classes::RichnessEstimate richness;
};

inline Diversity diversity(const std::map<std::string, double>& c, const std::string& undetermined_language = "und") {
  Diversity d;
  for (const auto& [l, n] : c) {
    if (n <= 0) continue;
    if (l == undetermined_language) { d.undetermined += n; continue; }
    d.languages.push_back(l);
    d.counts.push_back(n);
    d.items += n;
  }
  if (d.counts.empty()) return d;
  const auto a = tyche::classes::asymptotic_diversity(std::span<const double>(d.counts));
  for (int q = 0; q < 3; q++) { d.observed[q] = a.observed[q]; d.estimate[q] = a.estimate[q]; }
  d.coverage = a.coverage;
  d.richness = a.richness;
  return d;
}

struct Comparison {
  double coverage = 0;        // the common coverage
  double size_a = 0, size_b = 0;  // the sizes at which each reaches it
  double a = 0, b = 0;        // Hill numbers of the order at that coverage
};

// Two places compared at a common coverage: the lesser of the coverages each reaches at twice its size (Chao et al. 2014,
// Rarefaction and extrapolation with Hill numbers, Ecological Monographs 84, 45–67, the base coverage), each place's diversity of
// order q read at the size where it reaches it, by interpolation or extrapolation.
// The base coverage follows iNEXT's convention. Items whose language is not said are left out, as in diversity().
inline Comparison at_common_coverage(const std::map<std::string, double>& ca, const std::map<std::string, double>& cb, int q = 0,
                                     const std::string& undetermined_language = "und") {
  Comparison out;
  std::vector<double> xa, xb;
  for (const auto& [l, n] : ca) if (n > 0 && l != undetermined_language) xa.push_back(n);
  for (const auto& [l, n] : cb) if (n > 0 && l != undetermined_language) xb.push_back(n);
  if (xa.empty() || xb.empty()) return out;
  const auto A = tyche::classes::abundances(std::span<const double>(xa)), B = tyche::classes::abundances(std::span<const double>(xb));
  out.coverage = std::min(tyche::classes::coverage_at(A, 2.0 * static_cast<double>(A.n)), tyche::classes::coverage_at(B, 2.0 * static_cast<double>(B.n)));
  out.size_a = tyche::classes::size_at_coverage(A, out.coverage);
  out.size_b = tyche::classes::size_at_coverage(B, out.coverage);
  out.a = tyche::classes::estimate_at(A, q, out.size_a);
  out.b = tyche::classes::estimate_at(B, q, out.size_b);
  return out;
}

struct Field {
  int resolution = 9;
  std::string language;
  std::vector<std::uint64_t> cells;
  std::vector<double> items, share;  // the items in each cell, and the language's share of them
  tyche::spatial::Moran moran;
  bool tested = false;               // Moran's I needs at least four cells and some variation
};

// A language's share of the selected items in each H3 cell, and its spatial autocorrelation over the cells.
inline Field field(const Corpus& c, const std::string& language, int resolution = 9, const Selection& s = {}, std::size_t k = 4, std::size_t permutations = 999) {
  Field f;
  f.resolution = resolution;
  f.language = language;
  std::map<std::uint64_t, std::pair<double, double>> by;
  for (const auto& i : c.items) {
    if (!selected(c, i, s) || !i.place.known) continue;
    auto& [all, mine] = by[cell(i.place, resolution)];
    all += 1;
    mine += std::find(i.languages.begin(), i.languages.end(), language) != i.languages.end();
  }
  std::vector<double> x, y;
  const Place origin = by.empty() ? Place{} : centre(by.begin()->first);
  for (const auto& [h, v] : by) {
    f.cells.push_back(h);
    f.items.push_back(v.first);
    f.share.push_back(v.second / v.first);
    const auto [mx, my] = local_metres(origin, centre(h));
    x.push_back(mx);
    y.push_back(my);
  }
  double lo = 1, hi = 0;
  for (double v : f.share) { lo = std::min(lo, v); hi = std::max(hi, v); }
  if (f.cells.size() >= 4 && hi > lo) {
    const auto W = tyche::spatial::k_nearest_weights(x, y, std::min(k, f.cells.size() - 1));
    f.moran = tyche::spatial::morans_i(f.share, W, permutations, 20261205);
    f.tested = true;
  }
  return f;
}

struct Visibility {
  std::string language;
  std::int64_t signs = 0, total = 0;
  double share = 0, lower = 0, upper = 0;  // with Wilson's interval
  std::int64_t undetermined = 0;           // signs whose language is not said, any of which may bear this language
  double upper_bound = 0;                  // Wilson's upper bound with every undetermined sign counted as bearing it
  double census = std::numeric_limits<double>::quiet_NaN();
  std::string reading;  // above, within, below, undetermined; "no census" where none is given
};

// Each language's share of the signs against its share in a census. Signs counted under `undetermined_language` may bear any
// language: above is read only when the census share lies below the language's own interval, below only when it lies above
// the bound with every undetermined sign, within only when no sign is undetermined; otherwise the reading is undetermined.
inline std::vector<Visibility> visibility(const std::map<std::string, double>& signs, double total_signs, const std::map<std::string, double>& census_share,
                                          double confidence = 0.95, const std::string& undetermined_language = "und") {
  std::vector<Visibility> out;
  std::set<std::string> langs;
  for (const auto& [l, _] : signs) langs.insert(l);
  for (const auto& [l, _] : census_share) langs.insert(l);
  const std::int64_t und = signs.count(undetermined_language) ? static_cast<std::int64_t>(std::llround(signs.at(undetermined_language))) : 0;
  for (const auto& l : langs) {
    Visibility v;
    v.language = l;
    v.signs = signs.count(l) ? static_cast<std::int64_t>(std::llround(signs.at(l))) : 0;
    v.total = static_cast<std::int64_t>(std::llround(total_signs));
    v.undetermined = l == undetermined_language ? 0 : und;
    if (v.total > 0) {
      v.share = static_cast<double>(v.signs) / static_cast<double>(v.total);
      const auto [a, b] = tyche::probability::wilson_interval(v.signs, v.total, confidence);
      v.lower = a;
      v.upper = b;
      v.upper_bound = v.undetermined > 0 ? tyche::probability::wilson_interval(std::min(v.signs + v.undetermined, v.total), v.total, confidence).second : b;
    }
    if (census_share.count(l)) {
      v.census = census_share.at(l);
      v.reading = v.census < v.lower ? "above" : v.census > v.upper_bound ? "below" : v.undetermined == 0 ? "within" : "undetermined";
    } else {
      v.reading = "no census";
    }
    out.push_back(v);
  }
  return out;
}

// The number of signs among the selected items (each sign once, however many languages it bears).
inline double signs(const Corpus& c, const Selection& s) {
  double n = 0;
  for (const auto& i : c.items) n += selected(c, i, s);
  return n;
}

}  // namespace linguistics::landscape
