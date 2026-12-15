// What a periodic dip must pass to be a candidate planet, and why it is not one when it fails.
//
// A light curve cannot prove a planet: a dip of the right size and shape may be a pair of stars eclipsing each
// other behind or beside the star looked at. What it can do is refuse: each test below looks for what a planet
// would not do. They follow the Kepler mission's own, as its last catalogue states them (Thompson et al. 2018,
// ApJS 235, 38, appendix A; the section is given with each), restated on the box's measurements. A signal that
// fails one is a false positive, with the reason. One that fails none is undecided, with what is wanting, where a
// test that tells a dip from the star's own swings could not be asked: it shows fewer than three events; or no
// phase is left to compare it with; or so much of the light went with the star's other signals that its own noise
// was never measured, and the threshold is the mission's alone. The rest are candidates, which is all that is
// claimed for them.
//
// A star that swings comes apart in pieces: the search finds its trough, sets it aside, and finds the next part of
// it at the same period or, where spots drift and change, at one a thousandth off. With the first piece set aside
// the rest no longer looks like a swing. So a signal refused for swinging, and its echoes, are put back into the
// light when the noise and the second dip of a later one are asked after, and its own dip is measured there too. A
// planet before such a star pays for it: the swing, folded on the planet's period, is counted as noise.
// (Both rules came from trials: what is undecided from the first's error, this from the second's; each was then tried
// on stars not seen before. research/experiments/2026-12-15-planets-crossing-their-stars.)
//
// Let S be the dip's depth over its error, S* its strength (search.hpp), F the ratio of red to white noise (below),
// D the duration, P the period, and z₃(P) = Φ⁻¹(1 − 10⁻³ D/P): the height that Gaussian noise, looked at in P/D
// independent phases, reaches once in a thousand times.
//   echo        not an earlier signal again: its period is m/n of that one's, m and n up to 6, so nearly that over the
//               whole record the two drift apart by no more than is set aside about either (§A.3.6; exact resonances of
//               real planets are not known, and 23 ratios that narrow are met by chance about once in 300 pairs).
//               Asked first, and an echo is asked nothing else. At the same period it is the other eclipse, or what the
//               mask left; at a fraction of it, a star's light swinging between its eclipses.
//   threshold   S* reaches the search's threshold.
//   events      three events or more (§A.3.7).
//   one event   no single event holds the signal: the strongest event's S is at most 0.8 of the whole, or the
//               others reach 7.1 without it (§A.3.5, where it is asked at P > 90 d only).
//   noise       S/F ≥ z₃: the dip stands above what boxes of its own duration do at every other phase of its own
//               period (§A.3.4, M S1). F is their root mean square, 1 for white noise. A star that swings with
//               the period, a pulsator or a pair in contact, fails here.
//   odd, even   the odd events are as deep as the even ones within 4 of the errors their own scatter gives them:
//               otherwise the two eclipses of a pair of stars have been read as one transit at half the period
//               (§A.4.1.4). Not asked with fewer than three of each.
//   secondary   no second dip in the phase, unless it is small enough to be a planet passing behind its star: one
//               is seen when its S/F reaches z₃ and stands above both the next dip and the highest rise by
//               z₁ = Φ⁻¹(1 − D/2P) (§A.4.1.2), and is allowed when it needs less light than a planet that reflects
//               everything that falls on it can give, δ₂ ≤ (k/α)², and is less than a tenth of the first dip
//               (§A.4.1.3).
//   size        k R★ ≤ 30 Earth radii (§A.4.1.3). k = √δ, right to some 10%: limb darkening deepens a central
//               transit by up to a fifth, smearing and grazing make it shallower.
//   duration    no longer than one and a half passages across the middle of the star as catalogued. Never a
//               failure, since catalogues err by as much: what is longer is said to be so.
//
// Not asked here, for want of what it needs: whether the star's image moves during the dip, which shows a fainter
// star beside it to be the one eclipsed (§A.5; it needs the pixels or the centroids); and the dip's shape, flat or
// pointed (§A.4.3; it needs a fit of the transit's model).

#pragma once

#include <astronomy/transits/search.hpp>

#include <tyche/probability/distributions.hpp>

#include <cstdio>
#include <numeric>
#include <string>
#include <vector>

namespace astronomy::transits {

enum class Outcome { pass, fail, undecided };
enum class Disposition { candidate, false_positive, undecided };

struct Test {
  std::string name;
  Outcome outcome = Outcome::undecided;
  double value = 0, limit = 0;
  std::string reason;       // in words; empty when passed
};

struct Vetted {
  Signal signal;
  std::vector<tyche::time_series::BoxEvent> events;
  tyche::time_series::EventStatistics statistics;
  double noise = 1;                  // F
  Box secondary;                     // the deepest dip at another phase
  double radius = 0;                 // √δ R★, Earth radii
  double axis = 0;                   // a/R★ from the star's density
  double ratio = 0;                  // D over the central duration
  std::vector<Test> tests;
  Disposition disposition = Disposition::undecided;
  std::string reason;                // the failures, or what is wanting
  bool swing = false;                // refused for swinging, or the echo of one that was
  const Test* test(const std::string& name) const {
    for (const auto& t : tests) if (t.name == name) return &t;
    return nullptr;
  }
};

namespace detail {
inline std::string words(const char* format, double a, double b = 0, double c = 0) {
  char buffer[256];
  std::snprintf(buffer, sizeof buffer, format, a, b, c);
  return buffer;
}
// The root mean square of S over the phases that have one, its highest and its lowest.
struct Phases { double rms = 1, highest = 0, lowest = 0; std::size_t at = 0, n = 0; };
inline Phases phases(const std::vector<double>& S) {
  Phases p;
  double sum = 0;
  for (std::size_t i = 0; i < S.size(); i++) {
    if (!std::isfinite(S[i])) continue;
    p.n++;
    sum += S[i] * S[i];
    if (S[i] > p.highest || p.n == 1) { p.highest = S[i]; p.at = i; }
    if (S[i] < p.lowest || p.n == 1) p.lowest = S[i];
  }
  p.rms = p.n ? std::sqrt(sum / static_cast<double>(p.n)) : std::nan("");
  return p;
}
}  // namespace detail

// Whether two signals share a period, up to small whole numbers: {m, n} when b's is m/n of a's (m and n up to 6) so
// nearly that over the span the two drift apart by no more than is set aside about either; {0, 0} otherwise.
inline std::pair<int, int> resonance(const Signal& a, const Signal& b, double span) {
  for (int m = 1; m <= 6; m++)
    for (int n = 1; n <= 6; n++)
      if (std::gcd(m, n) == 1 && std::fabs(b.box.period - a.box.period * m / n) / b.box.period * span <= std::max(a.half, b.half)) return {m, n};
  return {0, 0};
}

namespace detail {
// One signal, those before it judged already.
inline Vetted vet(const Search& found, std::size_t index, const std::vector<Vetted>& before) {
  namespace ts = tyche::time_series;
  const Signal& signal = found.signals.at(index);
  const Box& b = signal.box;
  Vetted v;
  v.signal = signal;
  const auto add = [&](const char* name, Outcome o, double value, double limit, std::string reason = {}) { v.tests.push_back({name, o, value, limit, o == Outcome::pass ? std::string{} : std::move(reason)}); };
  const auto judge = [&](const char* name, bool ok, double value, double limit, std::string reason) { add(name, ok ? Outcome::pass : Outcome::fail, value, limit, std::move(reason)); };
  const tyche::probability::Normal normal;
  const double duty = b.duration / b.period, z3 = normal.quantile(1 - 1e-3 * duty), z1 = normal.quantile(1 - 0.5 * duty);

  v.axis = axis_ratio(found.star, b.period);
  v.ratio = b.duration / central_duration(found.star, b.period);
  const double k = std::sqrt(std::max(0.0, b.depth));
  v.radius = k * found.star.radius / EARTH_RADIUS;

  // An echo is nothing more, and is asked nothing more.
  const double span = found.light.time.back() - found.light.time.front();
  for (std::size_t i = 0; i < index; i++) {
    const auto [m, q] = resonance(found.signals[i], signal, span);
    if (m == 0) continue;
    const std::string earlier = "the period of signal " + std::to_string(i + 1);
    v.reason = m == 1 && q == 1 ? earlier + " again: its other eclipse, or what its mask left" : std::to_string(m) + "/" + std::to_string(q) + " of " + earlier;
    add("echo", Outcome::fail, static_cast<double>(m) / q, static_cast<double>(i + 1), v.reason);
    v.disposition = Disposition::false_positive;
    v.swing = before[i].swing;
    return v;
  }
  add("echo", Outcome::pass, 0, 0);

  // The other signals are left out, but for this one's own echoes, which are part of what is judged.
  // `beside` leaves in the swings as well.
  std::vector<Mask> others, beside;
  for (std::size_t i = 0; i < found.signals.size(); i++) {
    if (i == index || resonance(signal, found.signals[i], span).first != 0) continue;
    others.push_back(found.signals[i].mask());
    if (i > index || !before[i].swing) beside.push_back(others.back());
  }
  const BoxSeries series = found.light.without(others);
  const auto least = static_cast<std::size_t>(std::clamp(b.duration / found.light.exposure, 1.0, 3.0));
  v.events = ts::box_events(series, b, 1.5, least);
  v.statistics = ts::event_statistics(v.events);

  const bool strong = signal.strength >= found.threshold;
  add("threshold", !strong ? Outcome::fail : found.exhausted ? Outcome::undecided : Outcome::pass, signal.strength, found.threshold,
      strong ? "the star's own noise was not measured, its signals covering two thirds of its light" : detail::words("no stronger than the search's noise, its events scattering %.1f times as much as their errors say", v.statistics.inflation));
  const auto n = v.events.size();
  add("events", n >= 3 ? Outcome::pass : Outcome::undecided, static_cast<double>(n), 3, "fewer than three events with light on both sides");

  if (n >= 2) {
    double top = 0, all = 0;
    for (const auto& e : v.events) {
      const double s = std::max(0.0, e.depth / e.error);
      top = std::max(top, s);
      all += s * s;
    }
    const double share = all > 0 ? top / std::sqrt(all) : 1, rest = b.snr * std::sqrt(std::max(0.0, 1 - share * share));
    judge("one event", share <= 0.8 || rest >= 7.1, share, 0.8, detail::words("one event holds %.0f%% of the signal's strength, and the others alone do not reach 7.1", 100 * share));
  }

  // The rest of the phase: the primary aside, then the deepest other dip aside too. Nothing is left to compare with
  // when the dip itself fills two fifths of the period: that is a swing.
  if (duty >= 0.4) {
    judge("noise", false, duty, 0.4, detail::words("the dip lasts %.0f%% of its period: the light swings, nothing crosses it", 100 * duty));
    add("secondary", Outcome::undecided, 0, z3, "no phase left to compare with");
  } else {
    std::vector<Mask> masks = beside, own{signal.mask()};
    const double snr = beside.size() == others.size() ? b.snr : ts::box_at(found.light.without(beside), b.period, b.epoch, b.duration).snr;
    masks.push_back(own[0]);
    const double step = b.period / std::ceil(b.period / b.duration * 8);
    // Boxes that reach into what is set aside hold only its edge, and are not asked.
    const auto scan = [&] {
      try {
        auto S = ts::box_phases(found.light.without(masks), b.period, b.epoch, b.duration);
        for (std::size_t i = 0; i < S.size(); i++)
          for (const auto& m : own) if (std::fabs(BoxSeries::offset(b.epoch + static_cast<double>(i) * step, m.period, m.epoch)) < m.half + 0.5 * b.duration) S[i] = std::nan("");
        return detail::phases(S);
      } catch (const std::invalid_argument&) {
        return detail::Phases{};
      }
    };
    const auto unasked = [&] {
      add("noise", Outcome::undecided, 0, z3, "no phase left to compare the dip with");
      add("secondary", Outcome::undecided, 0, z3, "nor to look for a second one in");
    };
    const auto S = scan();
    if (S.n >= 8) {
      v.secondary = ts::box_at(found.light.without(masks), b.period, b.epoch + static_cast<double>(S.at) * step, b.duration);
      own.push_back({b.period, v.secondary.epoch, b.duration});
      masks.push_back(own[1]);
      const auto R = scan();
      if (R.n >= 8) {
        v.noise = std::max(1.0, R.rms);
        judge("noise", snr / v.noise >= z3, snr / v.noise, z3, detail::words("boxes as long reach %.1f times white noise at every phase: the light swings with the period", v.noise));
        const double second = v.secondary.snr / v.noise, margin = second - std::max(R.highest, -R.lowest) / v.noise;
        const bool seen = second >= z3 && margin >= z1;
        const double most = std::min(b.depth / (v.axis * v.axis), 0.1 * b.depth);
        const bool planets = v.secondary.depth - 2 * v.secondary.error * v.noise <= most;
        const double phase = BoxSeries::offset(v.secondary.epoch, b.period, b.epoch) / b.period;
        judge("secondary", !seen || planets, second, z3, detail::words("a second dip of %.0f ppm at phase %.2f, more than the %.0f ppm a planet could reflect", 1e6 * v.secondary.depth, phase < 0 ? phase + 1 : phase, 1e6 * most));
      } else {
        unasked();
      }
    } else {
      unasked();
    }
  }

  std::vector<ts::BoxEvent> odd, even;
  for (const auto& e : v.events) (e.number % 2 ? odd : even).push_back(e);
  if (odd.size() >= 3 && even.size() >= 3) {
    const auto a = ts::event_statistics(odd), c = ts::event_statistics(even);
    const double difference = std::fabs(a.depth - c.depth) / std::hypot(a.error * a.inflation, c.error * c.inflation);
    judge("odd, even", difference <= 4, difference, 4, detail::words("odd events are %.0f ppm deep and even ones %.0f: two eclipses in turn", 1e6 * a.depth, 1e6 * c.depth));
  } else {
    add("odd, even", Outcome::undecided, 0, 4, "fewer than three odd and three even events");
  }
  judge("size", v.radius <= 30, v.radius, 30, detail::words("%.0f Earth radii or more: a star", v.radius));
  add("duration", v.ratio <= 1.5 ? Outcome::pass : Outcome::undecided, v.ratio, 1.5, "longer than a passage across the star as catalogued: a larger star, an eccentric orbit, or another star's eclipse");

  bool failed = false, wanting = false;
  v.swing = v.test("noise")->outcome == Outcome::fail;
  for (const auto& t : v.tests) {
    const bool bad = t.outcome == Outcome::fail, want = t.outcome == Outcome::undecided && (t.name == "events" || t.name == "threshold" || t.name == "noise" || t.name == "secondary");
    if (!bad && !want) continue;
    if (bad && !failed) v.reason.clear();
    if (bad || !failed) v.reason += (v.reason.empty() ? "" : "; ") + t.reason;
    failed |= bad;
    wanting |= want;
  }
  v.disposition = failed ? Disposition::false_positive : wanting ? Disposition::undecided : Disposition::candidate;
  return v;
}

}  // namespace detail

// Every signal, in the order found.
inline std::vector<Vetted> vet(const Search& found) {
  std::vector<Vetted> out;
  for (std::size_t i = 0; i < found.signals.size(); i++) out.push_back(detail::vet(found, i, out));
  return out;
}

// One of them; those before it are judged on the way.
inline Vetted vet(const Search& found, std::size_t index) {
  std::vector<Vetted> before;
  for (std::size_t i = 0; i < index; i++) before.push_back(detail::vet(found, i, before));
  return detail::vet(found, index, before);
}

}  // namespace astronomy::transits
