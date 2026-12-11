// What every simulator of the physical-computing domain answers to a work (ADR 0223): an experiment.
//
// An experiment is one run of one substrate's simulator (substrates/<family>/), with the parameters a person may set
// (each with its unit, its range and its default), and a result that a page can draw without knowing the substrate:
// values, series, fields on a grid, the claims of the texts it tests with their verdicts, and the workload: what one
// result needed (the substrate's time, the conversions, the bits, the error of a run, the power delivered into the
// medium, the operations a matched digital baseline would need), from which the energy account of
// physical_computing::computer::overheads books every overhead.
//
// A family's adapter (science/physical_computing/<family>.hpp) adds its experiments to a catalogue. It computes nothing
// of its own: every number comes from the domain's simulator, its readout from tyche, its floors from physis; the
// adapter only chooses a run, reads what the run says, and names what the run does not say (an unknown is −1, never
// a guess).
#pragma once

#include "../json.hpp"

#include <physical_computing/computer/overheads.hpp>

#include <cmath>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace oh = ::physical_computing::computer::overheads;

// A parameter a person may set.
struct Param {
  std::string id, label, unit;
  double value = 0, lo = 0, hi = 1;
  bool integer = false;  // a whole number (nodes, samples, seeds)
  bool log = false;      // drawn on a logarithmic slider
  std::string help;
};

// The parameters given, the defaults filled in, a value out of range refused with its name.
class Args {
 public:
  Args(const std::vector<Param>& declared, const Json& given) {
    for (const auto& p : declared) values_[p.id] = p.value;
    if (given.is_object())
      for (const auto& [k, v] : given.as_object()) {
        const Param* p = nullptr;
        for (const auto& d : declared)
          if (d.id == k) p = &d;
        if (!p) throw std::invalid_argument("no parameter named " + k);
        double x = v.as_number();
        if (!std::isfinite(x)) throw std::invalid_argument("the parameter " + k + " is not a number");
        if (p->integer) x = std::round(x);
        if (x < p->lo || x > p->hi)
          throw std::invalid_argument("the parameter " + k + " must lie in [" + Json::number_text(p->lo) + ", " + Json::number_text(p->hi) + "]");
        values_[k] = x;
      }
  }
  double operator()(const std::string& id) const {
    const auto it = values_.find(id);
    if (it == values_.end()) throw std::invalid_argument("the adapter read an undeclared parameter " + id);
    return it->second;
  }
  std::size_t count(const std::string& id) const { return static_cast<std::size_t>(std::llround((*this)(id))); }
  const std::map<std::string, double>& all() const { return values_; }

 private:
  std::map<std::string, double> values_;
};

// A curve or a family of curves over one abscissa.
struct Series {
  std::string id, title, x_label, x_unit, y_label, y_unit;
  std::vector<double> x;
  std::vector<std::string> names;          // one per curve
  std::vector<std::vector<double>> ys;     // one per curve, each as long as x
  std::string kind = "line";               // line, points, steps, bars
  bool log_x = false, log_y = false;
  std::string note;
};

// A field on a grid (a tank's surface, a medium's state, a lattice of spins), row-major.
struct Field {
  std::string id, title, unit;
  std::size_t rows = 0, cols = 0;
  std::vector<double> values;
  std::string palette = "sequential";      // sequential or diverging
  std::string note;
};

struct Value {
  std::string id, label, unit;
  double value = 0;
  std::string note;
};

// A claim of the monograph or a manuscript, tested by the run: holds, fails or undecided, with the numbers.
struct Claim {
  std::string id, text, source;            // the claim in words and where it is made (a chapter and equation)
  std::string verdict = "undecided";       // holds, fails, undecided
  std::string detail;                      // what the run found
};

struct Result {
  std::string summary;
  std::vector<Value> values;
  std::vector<Series> series;
  std::vector<Field> fields;
  std::vector<Claim> claims;
  oh::Workload workload;
  std::vector<std::string> limits;         // what this run leaves out, in words
};

struct Experiment {
  std::string id;                          // "photonics.delay-reservoir"
  std::string family, substrate, title;
  std::string header;                      // the simulator's header in the domain
  std::string model;                       // the model and its sources, in one sentence
  std::string about;                       // what the experiment shows, two or three sentences
  std::vector<std::string> sources;
  std::vector<Param> params;
  std::string profile;                     // the energy profile it is booked with (profiles/<family>.json#<id>)
  std::string baseline = "digital.fp32-45nm";  // the matched digital baseline's profile
  std::string rule = "none";               // the repetitions: none, averaging, success
  std::string task;                        // what is computed, in words ("NARMA10", "Ising ground state", "a sort")
  std::function<Result(const Args&)> run;
};

class Catalogue {
 public:
  void add(Experiment e) {
    if (e.id.empty() || !e.run) throw std::logic_error("science::physical_computing::Catalogue: an experiment needs an id and a run");
    for (const auto& x : list_)
      if (x.id == e.id) throw std::logic_error("science::physical_computing::Catalogue: two experiments named " + e.id);
    list_.push_back(std::move(e));
  }
  const std::vector<Experiment>& list() const { return list_; }
  const Experiment& get(const std::string& id) const {
    for (const auto& x : list_)
      if (x.id == id) return x;
    throw std::invalid_argument("no experiment named " + id);
  }

 private:
  std::vector<Experiment> list_;
};

// ---- helpers an adapter may use --------------------------------------------------------------------------------------

inline Value value(std::string id, std::string label, double v, std::string unit = "", std::string note = "") {
  return {std::move(id), std::move(label), std::move(unit), v, std::move(note)};
}

inline Claim claim(std::string id, std::string text, std::string source, bool holds, std::string detail) {
  return {std::move(id), std::move(text), std::move(source), holds ? "holds" : "fails", std::move(detail)};
}

inline Claim undecided(std::string id, std::string text, std::string source, std::string detail) {
  return {std::move(id), std::move(text), std::move(source), "undecided", std::move(detail)};
}

// At most `n` points of a long series, evenly taken (a page need not draw a million).
inline std::vector<double> thin(const std::vector<double>& x, std::size_t n = 600) {
  if (x.size() <= n || n < 2) return x;
  std::vector<double> out;
  out.reserve(n);
  for (std::size_t i = 0; i < n; i++) out.push_back(x[i * (x.size() - 1) / (n - 1)]);
  return out;
}

inline Series series(std::string id, std::string title, std::string x_label, std::string x_unit, std::vector<double> x,
                     std::string y_label, std::string y_unit, std::vector<std::string> names, std::vector<std::vector<double>> ys) {
  Series s;
  s.id = std::move(id), s.title = std::move(title), s.x_label = std::move(x_label), s.x_unit = std::move(x_unit);
  s.y_label = std::move(y_label), s.y_unit = std::move(y_unit), s.names = std::move(names);
  const std::size_t n = 600;
  if (x.size() > n) {
    s.x = thin(x, n);
    for (auto& y : ys) s.ys.push_back(thin(y, n));
  } else {
    s.x = std::move(x);
    s.ys = std::move(ys);
  }
  for (const auto& y : s.ys)
    if (y.size() != s.x.size()) throw std::logic_error("science::physical_computing::series: each curve as long as its abscissa (" + s.id + ")");
  return s;
}

// ---- to JSON ---------------------------------------------------------------------------------------------------------

inline Json to_json(const Param& p) {
  return Json::object({{"id", p.id}, {"label", p.label}, {"unit", p.unit}, {"value", p.value}, {"lo", p.lo}, {"hi", p.hi},
                       {"integer", p.integer}, {"log", p.log}, {"help", p.help}});
}

inline Json describe(const Experiment& e) {
  Json params = Json::array();
  for (const auto& p : e.params) params.push(to_json(p));
  return Json::object({{"id", e.id}, {"family", e.family}, {"substrate", e.substrate}, {"title", e.title}, {"header", e.header},
                       {"model", e.model}, {"about", e.about}, {"sources", Json(e.sources)}, {"params", params},
                       {"profile", e.profile}, {"baseline", e.baseline}, {"rule", e.rule}, {"task", e.task}});
}

inline Json to_json(const oh::Workload& w) {
  auto num = [](double x) { return x < 0 ? Json() : Json(x); };
  return Json::object({{"duration", num(w.duration)}, {"core_energy", num(w.core_energy)}, {"operations", num(w.operations)},
                       {"samples_in", w.samples_in}, {"samples_out", w.samples_out}, {"bits_in", w.bits_in}, {"bits_out", w.bits_out},
                       {"erased_bits", w.erased_bits}, {"run_error", num(w.run_error)}, {"precision", num(w.precision)},
                       {"success", num(w.success)}, {"delivered_power", num(w.delivered_power)},
                       {"memory_bits", num(w.memory_bits)}, {"digital_operations", num(w.digital_operations)},
                       {"digital_memory_bits", num(w.digital_memory_bits)}, {"source", w.source}});
}

inline oh::Workload workload_from(const Json& j) {
  oh::Workload w;
  auto get = [&](const char* k, double fallback) {
    const Json& v = j[k];
    if (v.is_null()) return fallback;
    const double x = v.as_number();
    if (!std::isfinite(x)) throw std::invalid_argument(std::string("the workload's ") + k + " is not a number");
    return x;
  };
  w.duration = get("duration", -1), w.core_energy = get("core_energy", -1), w.operations = get("operations", -1);
  w.samples_in = get("samples_in", 0), w.samples_out = get("samples_out", 0), w.bits_in = get("bits_in", 0), w.bits_out = get("bits_out", 0);
  w.erased_bits = get("erased_bits", 0), w.run_error = get("run_error", -1), w.precision = get("precision", -1), w.success = get("success", -1);
  w.delivered_power = get("delivered_power", -1), w.memory_bits = get("memory_bits", -1);
  w.digital_operations = get("digital_operations", -1), w.digital_memory_bits = get("digital_memory_bits", -1);
  w.source = j["source"].text();
  for (double x : {w.samples_in, w.samples_out, w.bits_in, w.bits_out, w.erased_bits})
    if (x < 0) throw std::invalid_argument("the workload's counts are not negative");
  return w;
}

inline Json to_json(const Result& r) {
  Json values = Json::array(), series = Json::array(), fields = Json::array(), claims = Json::array();
  for (const auto& v : r.values)
    values.push(Json::object({{"id", v.id}, {"label", v.label}, {"unit", v.unit}, {"value", v.value}, {"note", v.note}}));
  for (const auto& s : r.series) {
    Json ys = Json::array();
    for (const auto& y : s.ys) ys.push(Json(y));
    series.push(Json::object({{"id", s.id}, {"title", s.title}, {"x_label", s.x_label}, {"x_unit", s.x_unit}, {"y_label", s.y_label},
                              {"y_unit", s.y_unit}, {"x", Json(s.x)}, {"names", Json(s.names)}, {"ys", ys}, {"kind", s.kind},
                              {"log_x", s.log_x}, {"log_y", s.log_y}, {"note", s.note}}));
  }
  for (const auto& f : r.fields)
    fields.push(Json::object({{"id", f.id}, {"title", f.title}, {"unit", f.unit}, {"rows", f.rows}, {"cols", f.cols},
                              {"values", Json(f.values)}, {"palette", f.palette}, {"note", f.note}}));
  for (const auto& c : r.claims)
    claims.push(Json::object({{"id", c.id}, {"text", c.text}, {"source", c.source}, {"verdict", c.verdict}, {"detail", c.detail}}));
  return Json::object({{"summary", r.summary}, {"values", values}, {"series", series}, {"fields", fields}, {"claims", claims},
                       {"workload", to_json(r.workload)}, {"limits", Json(r.limits)}});
}

}  // namespace science::physical_computing
