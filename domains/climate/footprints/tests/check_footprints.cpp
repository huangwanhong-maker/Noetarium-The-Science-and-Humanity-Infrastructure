#include <climate/footprints/outlook.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iostream>
#include <string_view>

namespace {
using namespace climate::footprints;
using calx::verification::Suite;
template <class F> void rejects(Suite& s, std::string_view message, F f) {
  bool thrown = false;
  try {
    f();
  } catch (const std::exception&) {
    thrown = true;
  }
  s.require(message, thrown);
}

const Signal yes{1, 2}, no{-1, 1}, unknown{missing, 4};

void monthly(Suite& s) {
  std::vector<Observation> values;
  for (int year = 1999; year <= 2008; ++year) {
    for (int month = 1; month <= 12; ++month) {
      values.push_back({(year - 2000.) + month * 2, year - 1998. + month});
      values.push_back({-20. - month, 0});
    }
  }
  Weather input(1999, 2, values);
  Rule r{.75, .25, 3, 1, 5};
  const Reference ref(input, 2000, 2004, r);
  s.check("calendar-month heat percentile type 8", ref.at(5, 0).hot - (10 + 10. / 3), 1e-13);
  s.check("January deficit uses preceding Oct-Dec", ref.at(1, 0).dry - 38, 1e-13);
  s.require("training counts", ref.at(1, 0).temperature_years == 5 && ref.at(1, 0).precipitation_years == 5);
  const auto flags = ref.classify(input);
  s.require("unknown precipitation before available history", std::isnan(flags.month(1999, 3)[0].deficit));
  s.check("April ends the warm-up", flags.month(1999, 4)[0].deficit - (14. - 9.), 1e-13);
  s.check("out-of-reference heat", flags.month(2006, 5)[0].heat - 8. / 3, 1e-13);
  s.check("constant precipitation cut", ref.at(12, 1).dry, 0);
  s.require("ties stay out of the strict tail", flags.month(2003, 7)[1].state() == State::no);
  s.require("unknown plus non-event excludes compound",
            Signal{missing, 0}.state() == State::no && Signal{0, missing}.state() == State::no);
  s.require("unknown plus extreme remains uncertain", unknown.state() == State::unknown);
  for (std::size_t i = 12 * 2 * 6; i < values.size(); ++i)
    values[i] = {800, 1000};
  auto altered = Weather(1999, 2, values);
  const Reference stable(altered, 2000, 2004, r);
  s.check("no look-ahead temperature", stable.at(3, 0).hot - ref.at(3, 0).hot, 0);
  s.check("no look-ahead precipitation", stable.at(8, 0).dry - ref.at(8, 0).dry, 0);
  values[2 * (12 + 3)].pr = missing; // April 2000
  values[2 * (12 + 4)].tx = missing;
  const auto partial = Weather(1999, 2, values);
  const Reference sparse(partial, 2000, 2004, r);
  s.require("a missing observation invalidates all affected sums",
            sparse.at(4, 0).precipitation_years == 5 && sparse.at(5, 0).precipitation_years == 4 &&
                sparse.at(7, 0).precipitation_years == 4 && sparse.at(8, 0).precipitation_years == 5);
  s.require("insufficient coverage yields missing cutoffs",
            std::isnan(sparse.at(5, 0).hot) && std::isnan(sparse.at(6, 0).dry));
  r.minimum_years = 4;
  const Reference less(partial, 2000, 2004, r);
  s.require("reference valid while target month missing",
            std::isfinite(less.at(5, 0).dry) && std::isnan(less.classify(partial).month(2000, 5)[0].deficit));
  r.lag = 0;
  const Reference contemporaneous(partial, 2000, 2004, r);
  s.require("concurrent convention shifts the affected months",
            contemporaneous.at(4, 0).precipitation_years == 4 && contemporaneous.at(7, 0).precipitation_years == 5);
  rejects(s, "no partial year", [] { Weather x(2000, 1, std::vector<Observation>(11)); });
  rejects(s, "zero sites", [] { Weather x(2000, 0, {}); });
  rejects(s, "negative precipitation", [] { Weather x(2000, 1, std::vector<Observation>(12, Observation{0, -.1})); });
  rejects(s, "infinite margin", [] { Signals x(2000, 1, std::vector<Signal>(12, Signal{INFINITY, -1})); });
  rejects(s, "unknown month", [&] { ref.at(0, 1); });
  rejects(s, "wrong site", [&] { ref.at(6, 2); });
  rejects(s, "year outside timeline", [&] { flags.years(1998, 2001); });
  rejects(s, "incompatible locations", [&] { ref.classify(Weather(2000, 1, std::vector<Observation>(12))); });
  rejects(s, "empty precipitation window", [&] { Reference bad(input, 2000, 2004, {.9, .1, 0, 1, 4}); });
  rejects(s, "upper tail on wrong side", [&] { Reference bad(input, 2000, 2004, {.3, .1, 1, 1, 4}); });
  rejects(s, "insufficient nominal reference years", [&] { Reference bad(input, 2000, 2004); });
}

void network(Suite& s) {
  const Network chain({1, 2, 4}, {{0, 1}, {2, 1}});
  const std::vector<Signal> data = {yes, yes, yes, yes, no, yes, yes, yes, yes, no, no, no, unknown, yes, no};
  const auto t = track(chain, data);
  s.require("weak components retain splits and mergers",
            t.events.size() == 2 && t.patches.size() == 5 && t.links.size() == 4);
  const auto& e = t.events[0];
  s.require("temporal span and boundary censoring", e.first == 0 && e.last == 2 && e.left_edge && !e.right_edge &&
                                                        t.events[1].right_edge && !t.events[1].left_edge);
  s.require("split and merger counted once", e.splits == 1 && e.mergers == 1 && e.patches.size() == 4);
  s.check("space-time volume", e.volume - 19, 0);
  s.check("distinct footprint across months", e.union_weight - 7, 0);
  s.check("integrated heat", e.heat - 19, 0);
  s.check("integrated deficit", e.deficit - 38, 0);
  s.check("event maximum", e.peak - 7, 0);
  s.require("earliest peak on a tie", e.peak_time == 0);
  s.require("adjacent unknown flags only the later event", !e.touches_unknown && t.events[1].touches_unknown);
  s.check("observed area", t.extents.back().active - 2, 0);
  s.check("unresolved area", t.extents.back().uncertain - 1, 0);
  s.check("largest known patch", t.extents.back().largest - 2, 0);
  s.check("largest possible patch", t.extents.back().possible_largest - 3, 0);
  s.require("link weight and overlap relative to smaller patch", t.links[1].shared == 4 && t.links[1].fraction == 1);
  const auto separated = track(chain, data, {0, 1.1, 0});
  s.require("small branch disconnects at shared area cutoff", separated.events.size() == 3);
  const auto filtered = track(chain, data, {3, 0, 0});
  s.require("patch filter before linkage",
            filtered.events.size() == 1 && filtered.patches.size() == 3 && filtered.labels[3] == none);
  s.check("filter preserves raw coverage", filtered.extents[1].active - 5, 0);
  s.check("filter reports retained area", filtered.extents[1].kept - 4, 0);
  const std::array moving = {yes, yes, no, no, yes, yes};
  const auto exactly = track(chain, moving, {0, 0, 2. / 3});
  s.require("fraction threshold inclusive",
            exactly.events.size() == 1 && track(chain, moving, {0, 0, .67}).events.size() == 2);
  s.check("intersection over smaller patch", exactly.links[0].fraction - 2. / 3, 1e-14);
  const std::array no_contact = {yes, no, no, no, yes, no};
  s.require("adjacent without a common site stays separate", track(chain, no_contact).events.size() == 2);
  const auto split = track(chain, std::array{yes, no, yes, yes, yes, yes, yes, no, yes});
  s.require("separate first-month patches merge", split.events.size() == 1 && split.events.front().mergers == 1);
  const auto constant = track(chain, std::vector<Signal>(9, unknown));
  s.require("entirely unknown fields produce no definite events",
            constant.events.empty() && constant.extents[0].possible_largest == 7);
  const auto gap = track(chain, std::array{no, yes, no, no, unknown, no, no, yes, no});
  s.require("no temporal bridge across a missing month",
            gap.events.size() == 2 && gap.events[0].touches_unknown && gap.events[1].touches_unknown);
  const auto all = track(chain, std::array{yes, unknown, yes});
  s.require("a missing bridge changes connected extent",
            all.extents[0].largest == 4 && all.extents[0].possible_largest == 7);
  const auto diamond = track(Network({1, 9, 5, 4}, {{0, 1}, {1, 2}, {2, 3}}),
                             std::array{yes, yes, no, no, yes, no, yes, yes, yes, yes, yes, yes});
  s.require("many-to-one patch links", diamond.events.size() == 1 && diamond.links.size() == 3);
  rejects(s, "no sites", [] { Network x({}); });
  rejects(s, "zero area", [] { Network x({1, 0}); });
  rejects(s, "nonfinite area", [] { Network x({1, INFINITY}); });
  rejects(s, "duplicate directed representation", [] { Network x({1, 1}, {{1, 0}, {0, 1}}); });
  rejects(s, "self loop", [] { Network x({1, 1}, {{1, 1}}); });
  rejects(s, "unavailable edge endpoint", [] { Network x({1, 1}, {{1, 2}}); });
  rejects(s, "partial network slice", [&] { track(chain, std::array{yes, yes}); });
  rejects(s, "bad overlap rule", [&] { track(chain, data, {0, 0, 1.1}); });
  rejects(s, "infinite margin in raw time series", [&] { track(chain, std::array{yes, yes, Signal{INFINITY, 0}}); });
}

// For a 3 by 3 time-space lattice construct the full transitive closure
// from same-site temporal edges and within-month line adjacency.
void exhaustive(Suite& s) {
  const Network chain({1, 2, 3}, {{0, 1}, {1, 2}});
  int failures = 0;
  for (int mask = 0; mask < 512; ++mask) {
    std::array<Signal, 9> raw;
    bool connected[9][9]{};
    for (int i = 0; i < 9; ++i) {
      raw[i] = (mask & (1 << i)) ? yes : no;
      for (int j = 0; j < 9; ++j) {
        const auto distance = std::abs(i / 3 - j / 3) + std::abs(i % 3 - j % 3);
        connected[i][j] = (mask & (1 << i)) && (mask & (1 << j)) && distance <= 1;
      }
    }
    for (int k = 0; k < 9; ++k)
      for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 9; ++j)
          connected[i][j] |= connected[i][k] && connected[k][j];
    const auto t = track(chain, raw);
    for (int i = 0; i < 9; ++i)
      for (int j = 0; j < 9; ++j) {
        const bool same =
            t.labels[i] != none && t.labels[j] != none && t.patches[t.labels[i]].event == t.patches[t.labels[j]].event;
        if (connected[i][j] != same) ++failures;
      }
  }
  s.require("all 512 masks agree with the lattice reference", failures == 0);
}

void probability(Suite& s) {
  Network g({1, 2, 3, 4, 5, 6, 7});
  const std::array probabilities = {0., .05, .3, .45, .61, .9, 1.};
  const auto ref = independent(g, probabilities, 28);
  const auto approx = independent(g, probabilities, 11);
  std::vector<Atom> truth;
  for (int mask = 0; mask < 128; ++mask) {
    double area = 0, p = 1;
    for (int j = 0; j < 7; ++j) {
      if (mask & (1 << j)) {
        area += g.weight(j);
        p *= probabilities[j];
      } else
        p *= 1 - probabilities[j];
    }
    if (p > 0) truth.push_back({area / 28, p});
  }
  double max_tail = 0, max_crps = 0;
  int outside = 0;
  for (int i = 0; i <= 56; ++i) {
    const double y = i / 56.;
    double probability = 0, crps = 0;
    for (auto [a, p] : truth) {
      if (a >= y) probability += p;
      crps += p * std::abs(a - y);
      for (auto [b, q] : truth)
        crps -= .5 * p * q * std::abs(a - b);
    }
    const auto tail = ref.law.at_least(y), loss = ref.law.crps(y);
    max_tail = std::max(max_tail, std::abs(probability - tail.value));
    max_crps = std::max(max_crps, std::abs(crps - loss.value));
    const auto band = approx.law.at_least(y), bound = approx.law.crps(y);
    if (band.lower > probability + 1.e-14 || band.upper < probability - 1.e-14 || bound.lower > crps + 1.e-14 ||
        bound.upper < crps - 1.e-14)
      ++outside;
    for (double obs : {0., 1.}) {
      const auto brier = score(approx.law, obs, y).brier;
      const auto err = probability - (obs >= y);
      if (brier.lower > err * err + 1.e-14 || brier.upper < err * err - 1.e-14) ++outside;
    }
  }
  s.check("weighted exact Bernoulli tails by exhaustive enumeration", max_tail, 1.e-13);
  s.check("CDF-integrated CRPS against direct double sum", max_crps, 1.e-13);
  s.require("coarse-bin bounds cover all tails and scores", outside == 0);
  s.check("exact analytic variance", ref.variance - ref.law.variance(), 1e-13);
  s.check("analytic mean independent of discretization", approx.mean - ref.law.mean(), 1e-13);
  s.require("coarse rounding incurs measurable error", approx.law.error() > 0 && approx.law.error() < .2);
  auto tiny = independent(g, probabilities, 1);
  s.require("unresolved small cells contribute to uncertainty", tiny.law.error() > .5);
  auto dirac = Distribution({{.3, 1}});
  s.check("deterministic forecast", dirac.crps(.7).value - .4, 1e-14);
  s.check("inclusive share threshold", dirac.at_least(.3).value - 1, 0);
  s.check("certain event below zero-area threshold", tiny.law.at_least(0).lower - 1, 0);
  s.check("Brier loss includes misses", score(dirac, .4, .35).brier.value - 1, 0);
  rejects(s, "negative frequency", [] { Distribution x({{.2, -1}}); });
  rejects(s, "invalid share", [] { Distribution x({{1.2, 1}}); });
  rejects(s, "invalid probability", [&] { independent(Network({1}), std::array{1.1}, 10); });
  rejects(s, "missing site probabilities", [&] { independent(g, std::array{.1}, 10); });
  rejects(s, "zero bins", [&] { independent(g, probabilities, 0); });
  rejects(s, "invalid score threshold", [&] { score(dirac, .3, NAN); });
  rejects(s, "invalid observed area", [&] { dirac.crps(-1); });
}

void validation(Suite& s) {
  Network pair({1, 1});
  std::vector<Signal> fields(8 * 24, Signal{-1, -1});
  for (int y = 0; y < 8; ++y) {
    if (!(y % 2)) fields[y * 24 + 10] = fields[y * 24 + 11] = yes;
    fields[y * 24 + 12] = y % 2 ? Signal{1, -1} : Signal{-1, 2};
  }
  Signals data(2000, 2, fields);
  auto law = scenarios(pair, data, 2000, 2003, 6);
  s.check("paired preserves simultaneous activity", law.paired.at_least(1).value - .5, 0);
  s.check("crossed years include all combinations", law.crossed.at_least(1).value - .25, 0);
  s.check("independent sites halve the variance", law.separate.variance / law.paired.variance() - .5, 1e-13);
  s.check("independent sites preserve average area", law.paired.mean() - law.separate.mean, 1e-13);
  s.check("independent sites can produce partial footprints", law.separate.law.at_least(.5).value - .75, 1e-13);
  const auto other = scenarios(pair, data, 2000, 2003, 7);
  s.check("no concurrent event", other.paired.at_least(.5).value, 0);
  s.check("crossing breaks negative association", other.crossed.at_least(.5).value - .25, 0);
  auto validation = validate(pair, data, std::array{6u, 7u}, 2000, 2003, 2004, 2007, .5);
  s.require("all later cases and matching monthly fits", validation.cases.size() == 8 && validation.months.size() == 2 &&
                                                             validation.cases.front().month == 6 &&
                                                             validation.cases.back().year == 2007);
  const auto loss = differences(validation, Alternative::crossed, Loss::brier);
  s.check("paired annual Brier difference, wet case", loss[1] - .0625, 1.e-13);
  s.check("paired annual Brier difference, dry case", loss[0] + .1875, 1.e-13);
  const auto other_loss = differences(validation, Alternative::separate, Loss::crps);
  s.check("spatially independent CRPS", other_loss[0] + .03125, 1.e-13);
  calx::random::Stream rng(84, 1, 0, 0), independent_draw(84, 1, 0, 0);
  const auto limited = circular_interval(loss, 2, 100, rng);
  s.check("complete cycles give fixed circular interval", limited.upper - limited.lower, 0);
  s.check("mean Brier difference", limited.mean + .0625, 0);
  const std::array sample = {.1, .2, .4, .3, .7};
  const auto interval = circular_interval(sample, 3, 101, independent_draw, .9);
  calx::random::Stream replay(84, 1, 0, 0);
  std::vector<double> reference;
  for (int i = 0; i < 101; ++i) {
    const auto a = replay.below(5), b = replay.below(5);
    reference.push_back((sample[a] + sample[(a + 1) % 5] + sample[(a + 2) % 5] + sample[b] + sample[(b + 1) % 5]) / 5);
  }
  std::sort(reference.begin(), reference.end());
  s.check("circular wrap and partial final block", interval.lower - reference[5], 1e-13);
  s.check("paired upper percentile", interval.upper - reference[95], 1e-13);
  s.check("unresampled average", interval.mean - .34, 1e-13);
  fields[10] = unknown;
  Signals incomplete(2000, 2, fields);
  rejects(s, "missing training exposure", [&] { scenarios(pair, incomplete, 2000, 2003, 6); });
  rejects(s, "missing evaluation exposure", [&] { observed(pair, std::array{unknown, no}); });
  s.check("known negative with incomplete inputs", observed(pair, std::array{Signal{missing, 0}, yes}) - .5, 0);
  rejects(s, "shared train-test year", [&] { validate(pair, data, std::array{6u}, 2000, 2003, 2003, 2007, .5); });
  rejects(s, "repeated month", [&] { validate(pair, data, std::array{6u, 6u}, 2000, 2003, 2004, 2007, .5); });
  rejects(s, "unordered calendar", [&] {
    validation.cases.front().year = 2002;
    differences(validation, Alternative::crossed, Loss::crps);
  });
  rejects(s, "bootstrap needs distinct blocks", [&] { circular_interval(loss, 4, 20, rng); });
  rejects(s, "bootstrap level finite", [&] { circular_interval(loss, 2, 30, rng, NAN); });
}
void outlook(Suite& s) {
  const Network g({1, 3});
  std::vector<Observation> v(8 * 24, Observation{0, 50});
  // 2000-07. Each January's high temperature follows the preceding
  // December's deficit in the training rows.
  for (int k = 0; k < 4; ++k) {
    const int i = 24 * (k + 4);
    const bool dry0 = k == 0 || k == 3, dry1 = k == 1 || k == 3;
    v[i - 2].pr = dry0 ? 20 : 60;
    v[i - 1].pr = dry1 ? 20 : 60;
    v[i].tx = dry0 ? 1 : 0;
    v[i + 1].tx = dry1 ? 1 : 0;
  }
  v[v.size() - 2].pr = 10;
  v.back().pr = 100;
  const Weather observed(2000, 2, v);
  const Reference ref(observed, 2001, 2003, {.8, .2, 1, 1, 3});
  const Archive trained(g, ref, observed, 2004, 2007);
  auto mask = trained.predict(observed, 2008, 1, {0, 1});
  s.check("antecedent only, January beyond observed record", mask.dry_share - .25, 0);
  s.check("masked climatology", mask.law.mean() - .125, 1e-14);
  s.check("partial overlap Dice similarity", mask.members.back().similarity - .4, 1e-14);
  s.check("exact overlap", mask.members[0].similarity - 1, 0);
  s.check("no overlap", mask.members[1].similarity, 0);
  const auto adaptive = trained.predict(observed, 2008, 1, {50, 3});
  s.check("adaptive effective size", adaptive.effective - 3, 1e-12);
  s.require("adjusted kernel sharpens forecast", adaptive.concentration > 0 && adaptive.concentration < 50 &&
                                                     adaptive.law.mean() > mask.law.mean() &&
                                                     adaptive.law.mean() <= adaptive.dry_share);
  s.check("minimum effective size can force uniform weights", trained.predict(observed, 2008, 1, {5, 4}).law.mean() - .125,
          1e-14);
  s.check("very wide bracket", trained.predict(observed, 2008, 1, {1e100, 3}).concentration - adaptive.concentration,
          1e-12);
  v.resize(9 * 24, Observation{200, 0});
  Weather future(2000, 2, v);
  s.check("no use of target or subsequent weather",
          Archive(g, ref, future, 2004, 2007).predict(future, 2008, 1, {50, 3}).law.mean() - adaptive.law.mean(), 0);
  std::fill(v.begin() + 8 * 24, v.end(), Observation{0, 100});
  s.check("dryness absent rules out concurrence", trained.predict(Weather(2000, 2, v), 2008, 2, {1, 2}).law.mean(), 0);
  v[8 * 24 - 1].pr = missing;
  rejects(s, "no guess for missing antecedent map", [&] { trained.predict(Weather(2000, 2, v), 2008, 1, {1, 2}); });
  rejects(s, "no simultaneous conditional forecast", [&] {
    const Reference r(observed, 2001, 2003, {.8, .2, 1, 0, 3});
    Archive bad(g, r, observed, 2004, 2007);
  });
  rejects(s, "no overlap with reference", [&] { Archive bad(g, ref, observed, 2003, 2007); });
  rejects(s, "unknown future rainfall window", [&] { trained.predict(observed, 2008, 2, {1, 2}); });
  rejects(s, "training leaks through long lag", [&] {
    const Reference r(observed, 2001, 2003, {.8, .2, 1, 2, 3});
    Archive(g, r, observed, 2004, 2007).predict(observed, 2008, 1, {1, 2});
  });
  rejects(s, "insufficient analogue years", [&] { trained.predict(observed, 2008, 1, {1, 5}); });
  rejects(s, "negative concentration", [&] { trained.predict(observed, 2008, 1, {-1, 2}); });
}
} // namespace

int main() {
  calx::verification::Suite s;
  monthly(s);
  network(s);
  exhaustive(s);
  probability(s);
  validation(s);
  outlook(s);
  return s.done();
}
