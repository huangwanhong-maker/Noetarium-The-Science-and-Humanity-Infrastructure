// The trial's program: the astronomy domain's search for transits, its tests and its injections, asked in JSON
// (the API's science/program.hpp): one request, one answer. run.py builds it and asks it.
//
//   search     {path, last, nulls, seed, threads, folds}   → the star, the threshold and where it comes from, every signal with its tests
//   complete   {path, last, nulls, cells, each, seed, threads, blind}  → planets put in, found and kept, cell by cell; `blind` of them
//                                                          also looked for over every period
//   flat       {path, last}                                → the flattened light, for a figure
//
// Periods in days, depths as fractions, radii in Earth radii.

#include <science/json.hpp>
#include <science/program.hpp>

#include <astronomy/transits/injection.hpp>

#include <cmath>
#include <string>
#include <vector>

namespace {

namespace at = astronomy::transits;
using science::Json;

std::string words(at::Disposition d) { return d == at::Disposition::candidate ? "candidate" : d == at::Disposition::false_positive ? "false positive" : "undecided"; }
std::string words(at::Outcome o) { return o == at::Outcome::pass ? "pass" : o == at::Outcome::fail ? "fail" : "undecided"; }
double given(const Json& r, const char* key, double otherwise) { return r.has(key) ? r[key].as_number() : otherwise; }

at::SearchOptions options(const Json& r) {
  at::SearchOptions o;
  o.last = given(r, "last", 60);
  o.nulls = static_cast<int>(given(r, "nulls", 10));
  o.seed = static_cast<std::uint64_t>(given(r, "seed", 1));
  o.threads = static_cast<std::size_t>(given(r, "threads", 4));
  return o;
}

Json told(const at::Search& s) {
  Json j = Json::object();
  j.set("star", Json::object({{"radius_sun", s.star.radius / at::SUN_RADIUS}, {"density", s.star.density()}, {"presumed", s.star.presumed}}));
  j.set("observations", static_cast<double>(s.observations));
  j.set("flagged", static_cast<double>(s.light.flagged));
  j.set("clipped", static_cast<double>(s.light.clipped));
  j.set("stranded", static_cast<double>(s.light.stranded));
  j.set("periods", static_cast<double>(s.grid.size()));
  j.set("span_days", s.light.time.back() - s.light.time.front());
  j.set("threshold", s.threshold);
  j.set("risen", s.risen);
  j.set("exhausted", s.exhausted);
  j.set("next", Json::object({{"strength", s.next.strength}, {"period", s.next.box.period}, {"snr", s.next.box.snr}}));
  if (s.null) j.set("null", Json::object({{"location", s.null->location}, {"scale", s.null->scale}, {"largest", s.null->largest}}));
  return j;
}

// The light about a signal's middle, in eighths of a duration out to three durations, the other signals left out.
Json folded(const at::Search& s, std::size_t index) {
  const auto& b = s.signals[index].box;
  const auto series = s.light.without(s.masks(index));
  const int half = 24;
  const double step = b.duration / 8;
  std::vector<double> w(2 * half + 1, 0), y(2 * half + 1, 0);
  for (std::size_t i = 0; i < series.size(); i++) {
    const double d = at::BoxSeries::offset(series.times()[i], b.period, b.epoch) / step;
    const auto k = std::lround(d);
    if (std::labs(k) > half) continue;
    w[static_cast<std::size_t>(k + half)] += series.weights()[i];
    y[static_cast<std::size_t>(k + half)] += series.weights()[i] * (series.value(i) - b.level);
  }
  Json hours = Json::array(), value = Json::array(), error = Json::array();
  for (int k = -half; k <= half; k++) {
    const auto i = static_cast<std::size_t>(k + half);
    if (!(w[i] > 0)) continue;
    hours.push(24 * k * step);
    value.push(y[i] / w[i]);
    error.push(1 / std::sqrt(w[i]));
  }
  return Json::object({{"hours", hours}, {"value", value}, {"error", error}});
}

Json search(const Json& r) {
  const auto c = at::load_light_curve(r["path"].as_string());
  const auto s = at::search(c, c.star(), options(r));
  const auto vetted = at::vet(s);
  Json j = told(s), signals = Json::array();
  for (std::size_t i = 0; i < vetted.size(); i++) {
    const auto& v = vetted[i];
    const auto& b = v.signal.box;
    Json tests = Json::array();
    for (const auto& t : v.tests) tests.push(Json::object({{"name", t.name}, {"outcome", words(t.outcome)}, {"value", t.value}, {"limit", t.limit}, {"reason", t.reason}}));
    Json k = Json::object({{"period", b.period}, {"epoch", b.epoch}, {"duration", b.duration}, {"depth", b.depth}, {"error", b.error}, {"snr", b.snr}, {"strength", v.signal.strength}, {"half", v.signal.half},
                           {"events", static_cast<double>(v.events.size())}, {"inflation", v.statistics.inflation}, {"radius", v.radius}, {"ratio", v.ratio}, {"noise", v.noise}, {"disposition", words(v.disposition)}, {"reason", v.reason}, {"tests", tests}});
    if (r.has("folds") && r["folds"].as_bool()) k.set("folded", folded(s, i));
    signals.push(k);
  }
  j.set("signals", signals);
  return j;
}

Json complete(const Json& r) {
  const auto c = at::load_light_curve(r["path"].as_string());
  const auto o = options(r);
  const auto before = at::search(c, c.star(), o);
  std::vector<at::Cell> cells;
  for (const auto& q : r["cells"].as_array()) cells.push_back({q[0].as_number(), q[1].as_number(), q[2].as_number(), q[3].as_number()});
  std::vector<at::Injected> all;
  const auto got = at::completeness(c, before, cells, static_cast<int>(given(r, "each", 40)), at::SUNLIKE, o.seed, o.threads, &all);
  Json j = told(before), out = Json::array(), planets = Json::array(), blind = Json::array();
  for (const auto& m : got)
    out.push(Json::object({{"period", Json::array({m.cell.period_low, m.cell.period_high})}, {"radius", Json::array({m.cell.radius_low, m.cell.radius_high})}, {"tried", m.tried}, {"found", m.found}, {"kept", m.kept},
                                {"found_interval", Json::array({m.found_interval.first, m.found_interval.second})}, {"kept_interval", Json::array({m.kept_interval.first, m.kept_interval.second})}}));
  for (const auto& p : all) planets.push(Json::object({{"period", p.planet.period}, {"radius", p.radius}, {"impact", p.planet.impact}, {"strength", p.strength}, {"found", p.found}, {"kept", p.kept}, {"reason", p.reason}}));
  // The search near a planet's own period held to the search over every period, on planets drawn evenly from the list.
  const auto n = static_cast<std::size_t>(given(r, "blind", 0));
  for (std::size_t i = 0; i < n; i++) {
    const std::size_t at = (2 * i + 1) * all.size() / (2 * n);
    at::SearchOptions q = o;
    q.nulls = 0;
    const auto s = at::search(at::inject(c, all[at].planet, at::SUNLIKE), before.star, q);
    bool found = false;
    for (const auto& g : s.signals) found |= g.strength >= before.threshold && at::matches(g.box, all[at].planet, c.time.back() - c.time.front());
    blind.push(Json::object({{"planet", static_cast<double>(at)}, {"near", all[at].found}, {"blind", found}}));
  }
  j.set("cells", out);
  j.set("planets", planets);
  j.set("blind", blind);
  return j;
}

Json flat(const Json& r) {
  const auto c = at::load_light_curve(r["path"].as_string());
  auto o = options(r);
  o.nulls = 0;
  const auto s = at::search(c, c.star(), o);
  Json t = Json::array(), y = Json::array();
  for (std::size_t i = 0; i < s.light.time.size(); i++) { t.push(s.light.time[i]); y.push(s.light.value[i]); }
  return Json::object({{"time", t}, {"value", y}});
}

Json answer(const Json& r) {
  const auto op = r["op"].text();
  if (op == "search") return search(r);
  if (op == "complete") return complete(r);
  if (op == "flat") return flat(r);
  throw std::invalid_argument("transits: search, complete or flat");
}

}  // namespace

int main(int argc, char** argv) { return science::program::run(argc, argv, answer); }
