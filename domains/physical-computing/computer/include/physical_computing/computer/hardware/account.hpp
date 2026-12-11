// The account of one verified result on a system of devices in an environment (theory note §1.8).
//
// THE EVALUATION. At a point of the box of quantities, the repetitions n follow from the operation (as in
// overheads.hpp), the active time n·t and the waiting time n·t·(1 − u)/u; cores are evaluated first, then the ordinary
// devices, then the sources (which read the cores they supply), then the refrigerators in an order in which a stage
// that rejects into a colder stage's zone comes first (a two-stage cryostat). Each device leaves its heat in its zone;
// a refrigerator reads its zone's heat and leaves what it lifted and what it drew in the zone it rejects to. A device
// fed by supplies draws its energy / Π η along the chain to the wall, the losses booked with it; the facility's PUE
// multiplies what is electrical. The eleven stages are the sums of what the devices book to them; the stages' floors
// are those of overheads.hpp.
//
// EXACTNESS (Proposition 2). Call the quantities of the box its variables: every device parameter, every condition,
// every zone held at a temperature, every operating figure. A first pass at the midpoints records every use a model
// makes of a variable with the direction in which it moves the model's energy (obligations M1–M3 of system.hpp), laws
// composing directions (a parameter rising with a condition that rises makes a use of the condition in the parameter's
// direction). Supply efficiencies and the PUE are used by the evaluation itself, efficiencies falling and the PUE
// rising. A variable is mixed when it has uses in both directions.
//
// If no variable is mixed, the total is monotone in each variable in one direction: its least value is at the corner
// that puts every variable at the end its uses ask for, which is the corner at which every device is at its own least
// (heat moving with energy, M1, so that the zones' heats are also least there), and likewise for the greatest. The
// account's interval of the total is then exact, the range of the total over the box, as overheads.hpp's Proposition 1
// for eleven stages, of which this is the generalisation (from_profile below translates a profile into a system whose
// account is the same).
//
// If some variables are mixed (the ambient temperature, which a heater meets falling and a refrigerator rising, is
// the usual one), each device evaluated at its own corners, each use of a mixed variable at the end its direction
// asks for, gives an enclosure of the total over the box (the natural interval extension of a sum of functions each
// monotone in every occurrence of its arguments). Subdividing the mixed variables into cells and taking the extremes
// of the cells' enclosures tightens it, and since each device is continuous and monotone in each occurrence, the cells'
// enclosures converge to the range as the cells shrink. At the same time the corner of the other variables with each
// cell's midpoint is a point of the box: its total is attained. The account reports the enclosure as the total, the
// attained values as its inner interval, and says the result is an enclosure, naming the mixed variables: the true
// least total lies between the two low ends, the true greatest between the two high ends.
//
// Limits: devices are additive and their parameters independent, except as the system ties them (zones, supplies,
// sources); a model's own physics is as good as its declared parameters; the account is per result.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <physical_computing/computer/hardware/models.hpp>
#include <physical_computing/computer/hardware/system.hpp>
#include <physical_computing/computer/overheads.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>

namespace physical_computing::computer::hardware {

// ---- reports ---------------------------------------------------------------------------------------------------------

struct DeviceReport {
  std::string id, kind, title, zone, fed_by, preset;
  Stage stage = Stage::core;
  bool electrical = true, always_on = false, present = false, books_waiting = false;
  Interval energy, waiting, embodied, losses, total, heat;  // J per verified result, with the supply's losses and PUE
  double mid = 0;                                           // its total at the midpoints
  std::optional<Interval> floor;
  std::string floor_law, detail, reason, fault;
  std::vector<std::string> reads;                           // the parameters it declares
  bool declared = false;                                    // it rests on a grade-C parameter
};

struct StageReport {
  Stage stage = Stage::core;
  bool present = false;
  Interval energy;
  std::optional<Interval> floor;
  std::string floor_law;
  bool physical = true;
  std::string detail;
  std::vector<std::string> devices;
  bool below_floor = false;
  std::string reason;
};

struct ZoneReport {
  std::string id, title, cooled_by;
  bool follows_ambient = true;
  Interval temperature, heat;  // K; J per result arriving in it
};

struct VariableReport {
  std::string id, unit, source, reason, law;
  Interval value;
  Grade grade = Grade::C;
  int plus = 0, minus = 0;  // its uses rising and falling
  bool mixed() const { return plus > 0 && minus > 0; }
};

struct Sensitivity {
  std::string variable;
  double low = 0, high = 0, log_swing = 0;
};

struct Account {
  std::vector<StageReport> stages;
  std::vector<DeviceReport> devices;
  std::vector<ZoneReport> zones;
  std::vector<VariableReport> variables;
  Interval total, inner, core, overheads, floor, repetitions, pue{1.0}, core_share, overhead_factor;
  double total_mid = 0;              // at the midpoints of every variable
  std::array<double, 11> stages_mid{};
  bool exact = true;
  std::vector<std::string> mixed;
  std::size_t cells = 1;
  Rule rule = Rule::none;
  Stage dominant = Stage::core;
  bool has_dominant = false, robustly_dominant = false;
  double declared_share = 0;
  std::vector<Stage> missing, faults;
  std::vector<std::string> device_faults;
  std::vector<Sensitivity> tornado;
  const StageReport& at(Stage s) const {
    for (const auto& r : stages)
      if (r.stage == s) return r;
    throw std::out_of_range("hardware::Account: no such stage");
  }
  const DeviceReport* device(std::string_view id) const {
    for (const auto& d : devices)
      if (d.id == id) return &d;
    return nullptr;
  }
};

namespace detail {

constexpr double inf = std::numeric_limits<double>::infinity();

struct Var {
  std::string id;
  Interval box;
  const Quantity* q = nullptr;
  int plus = 0, minus = 0;
};

struct ParamRef {
  std::string key;
  int var = -1, direction = +1;
  int law_cond = -1, law_zone = -1;  // the law's argument: a condition, or a zone's temperature
  std::optional<Law> law;
};

struct CondC {
  std::string name;
  int var = -1, law_cond = -1;
  std::optional<Law> law;
};

struct ZoneC {
  std::string id, title;
  int var = -1;  // its own temperature, or −1 where it follows the ambient
  int cooled_by = -1;
};

struct DeviceC {
  const Device* d = nullptr;
  const Model* m = nullptr;
  Stage stage = Stage::core;
  bool electrical = true, always_on = false, present = false;
  std::vector<ParamRef> params;
  int zone = 0, cools = -1, rejects = -1;
  std::vector<int> chain;     // supplies, from the nearest to the wall
  std::vector<int> supplies;  // a source's cores
  const ParamRef* param(std::string_view k) const {
    for (const auto& p : params)
      if (p.key == k) return &p;
    return nullptr;
  }
};

struct Compiled {
  std::vector<Var> vars;
  std::vector<CondC> conds;
  std::vector<ZoneC> zones;
  std::vector<DeviceC> devices;
  std::vector<int> order;
  int ambient = -1;  // the condition index of the ambient temperature
  int pue = -1, temperature = -1;
  int utilisation = -1, target_error = -1, confidence = -1, success = -1;  // variables
  int cond(std::string_view name) const {
    for (std::size_t i = 0; i < conds.size(); i++)
      if (conds[i].name == name) return static_cast<int>(i);
    return -1;
  }
  int zone(std::string_view id) const {
    for (std::size_t i = 0; i < zones.size(); i++)
      if (zones[i].id == id) return static_cast<int>(i);
    return -1;
  }
  int device(std::string_view id) const {
    for (std::size_t i = 0; i < devices.size(); i++)
      if (devices[i].d->id == id) return static_cast<int>(i);
    return -1;
  }
};

inline int add_var(Compiled& c, std::string id, const Quantity* q, Interval box) {
  c.vars.push_back({std::move(id), box, q, 0, 0});
  return static_cast<int>(c.vars.size()) - 1;
}

inline void check_range(const std::string& where, const Quantity& q, double lo, double hi, const std::string& unit) {
  if (!(q.value.lo >= lo) || !(q.value.hi <= hi))
    throw std::invalid_argument(where + " must lie in [" + std::to_string(lo) + ", " + (std::isfinite(hi) ? std::to_string(hi) : std::string("∞")) + "]");
  if (!q.unit.empty() && !unit.empty() && q.unit != unit) throw std::invalid_argument(where + " is in " + q.unit + ", not " + unit);
}

inline Compiled compile(const System& s, const Registry& reg, const Workload& w) {
  Compiled c;
  // conditions: the ambient temperature is always there
  static const Quantity room{Interval{300.0}, Grade::B, "K", "the room, 300 K where the environment declares no ambient temperature", "", std::nullopt};
  const Quantity* amb = find(s.environment, "ambient_temperature");
  if (amb && amb->law) throw std::invalid_argument("the ambient temperature moves with nothing: it carries no law");
  {
    const Quantity& q = amb ? *amb : room;
    if (!(q.value.lo > 0)) throw std::invalid_argument("the ambient temperature is positive");
    c.conds.push_back({"ambient_temperature", add_var(c, "environment.ambient_temperature", &q, q.value), -1, std::nullopt});
    c.ambient = 0;
  }
  for (const auto& [k, q] : s.environment) {
    if (k == "ambient_temperature") continue;
    if (k == "pue") check_range("the environment's pue", q, 1.0, inf, "1");
    if (k == "temperature" && !(q.value.lo > 0)) throw std::invalid_argument("the environment's temperature is positive");
    c.conds.push_back({k, add_var(c, "environment." + k, &q, q.value), -1, q.law});
  }
  for (auto& cd : c.conds) {
    if (!cd.law) continue;
    cd.law->validate("the condition " + cd.name);
    if (cd.law->of == "zone") throw std::invalid_argument("the condition " + cd.name + "'s law reads a condition, not a zone");
    cd.law_cond = c.cond(cd.law->of);
    if (cd.law_cond < 0) throw std::invalid_argument("the condition " + cd.name + "'s law reads " + cd.law->of + ", which the environment does not declare");
    if (c.conds[cd.law_cond].law) throw std::invalid_argument("the condition " + cd.name + "'s law reads " + cd.law->of + ", which itself moves with a law");
  }
  c.pue = c.cond("pue");
  c.temperature = c.cond("temperature");
  // the operation
  for (const auto& [k, q] : s.operation) {
    int v = -1;
    if (k == "utilisation") check_range("the utilisation", q, std::numeric_limits<double>::min(), 1.0, "1"), v = c.utilisation = add_var(c, "operation.utilisation", &q, q.value);
    else if (k == "target_error") check_range("the target error", q, std::numeric_limits<double>::min(), inf, ""), v = c.target_error = add_var(c, "operation.target_error", &q, q.value);
    else if (k == "confidence") check_range("the confidence", q, 0.0, 1.0 - 1e-15, "1"), v = c.confidence = add_var(c, "operation.confidence", &q, q.value);
    else if (k == "success_probability") check_range("the success probability", q, std::numeric_limits<double>::min(), 1.0, "1"), v = c.success = add_var(c, "operation.success_probability", &q, q.value);
    else throw std::invalid_argument("the operation declares " + k + ": utilisation, target_error, confidence or success_probability");
    if (q.law) throw std::invalid_argument("the operation's " + k + " carries no law");
    (void)v;
  }
  // zones
  for (const auto& z : s.zones) {
    if (c.zone(z.id) >= 0) throw std::invalid_argument("two zones named " + z.id);
    ZoneC zc{z.id, z.title, -1, -1};
    if (!z.follows_ambient) {
      if (!(z.temperature.value.lo > 0)) throw std::invalid_argument("the zone " + z.id + "'s temperature is positive");
      zc.var = add_var(c, "zone." + z.id + ".temperature", &z.temperature, z.temperature.value);
    }
    c.zones.push_back(zc);
  }
  if (c.zone("room") < 0) c.zones.push_back({"room", "the room", -1, -1});
  // devices
  std::set<std::string> ids;
  for (const auto& d : s.devices) {
    if (d.id.empty() || !ids.insert(d.id).second) throw std::invalid_argument("each device has an id of its own: \"" + d.id + "\"");
    DeviceC dc;
    dc.d = &d;
    dc.m = &reg.get(d.kind);
    dc.m->validate(d);
    dc.stage = d.stage.value_or(dc.m->stage(d));
    dc.electrical = dc.m->electrical(d);
    dc.always_on = d.always_on.value_or(dc.m->default_always_on(d));
    dc.present = dc.m->present(d, w);
    dc.zone = c.zone(d.zone.empty() ? "room" : d.zone);
    if (dc.zone < 0) throw std::invalid_argument("the device " + d.id + " sits in the zone " + d.zone + ", which the system does not declare");
    std::vector<Input> allowed = dc.m->inputs();
    for (const auto& i : common_inputs()) allowed.push_back(i);
    for (const auto& [k, q] : d.parameters) {
      const Input* in = nullptr;
      for (const auto& i : allowed)
        if (i.key == k) in = &i;
      if (!in) {
        std::string keys;
        for (const auto& i : allowed) keys += (keys.empty() ? "" : ", ") + i.key;
        throw std::invalid_argument("the device " + d.id + " (" + d.kind + ") declares " + k + ", which its kind does not read (it reads " + keys + ")");
      }
      check_range("the device " + d.id + "'s " + k, q, in->lo, in->hi, in->unit);
      ParamRef p;
      p.key = k, p.direction = in->direction, p.law = q.law;
      p.var = add_var(c, "device." + d.id + "." + k, &q, q.value);
      if (q.law) {
        q.law->validate("the device " + d.id + "'s " + k);
        if (q.law->of == "zone") p.law_zone = dc.zone;
        else if ((p.law_cond = c.cond(q.law->of)) < 0)
          throw std::invalid_argument("the device " + d.id + "'s " + k + " moves with " + q.law->of + ", which the environment does not declare");
      }
      dc.params.push_back(std::move(p));
    }
    c.devices.push_back(std::move(dc));
  }
  // the ties among devices
  for (std::size_t i = 0; i < c.devices.size(); i++) {
    DeviceC& dc = c.devices[i];
    const Device& d = *dc.d;
    std::set<int> seen{static_cast<int>(i)};
    for (std::string up = d.fed_by; !up.empty();) {
      const int j = c.device(up);
      if (j < 0) throw std::invalid_argument("the device " + d.id + " is fed by " + up + ", which the system does not declare");
      if (c.devices[j].m->order() != Order::supply) throw std::invalid_argument("the device " + d.id + " is fed by " + up + ", which is not a supply");
      if (!seen.insert(j).second) throw std::invalid_argument("the supplies feeding " + d.id + " form a cycle");
      dc.chain.push_back(j);
      up = c.devices[j].d->fed_by;
    }
    if (dc.m->order() == Order::refrigerator) {
      dc.cools = c.zone(d.cools);
      if (dc.cools < 0) throw std::invalid_argument("the refrigerator " + d.id + " cools " + d.cools + ", which the system does not declare");
      if (c.zones[dc.cools].cooled_by >= 0) throw std::invalid_argument("the zone " + d.cools + " is cooled by two refrigerators");
      c.zones[dc.cools].cooled_by = static_cast<int>(i);
      if (!d.rejects_to.empty()) {
        dc.rejects = c.zone(d.rejects_to);
        if (dc.rejects < 0) throw std::invalid_argument("the refrigerator " + d.id + " rejects to " + d.rejects_to + ", which the system does not declare");
        if (dc.rejects == dc.cools) throw std::invalid_argument("the refrigerator " + d.id + " rejects into the zone it cools");
      }
    }
    if (dc.m->order() == Order::source) {
      for (std::size_t j = 0; j < c.devices.size(); j++)
        if (c.devices[j].m->order() == Order::core && (d.supplies.empty() || c.devices[j].d->id == d.supplies)) dc.supplies.push_back(static_cast<int>(j));
      if (!d.supplies.empty() && dc.supplies.empty()) throw std::invalid_argument("the source " + d.id + " supplies " + d.supplies + ", which is not a core of the system");
    }
  }
  for (const auto& dc : c.devices)
    if (dc.m->order() == Order::supply && c.zones[dc.zone].cooled_by >= 0)
      throw std::invalid_argument("the supply " + dc.d->id + " stands in a cooled zone: a supply's losses heat a room no refrigerator lifts");
  // the order: cores, the ordinary devices and supplies, sources, refrigerators (a stage rejecting into a zone another
  // refrigerator cools first)
  for (Order o : {Order::core, Order::ordinary, Order::supply, Order::source})
    for (std::size_t i = 0; i < c.devices.size(); i++)
      if (c.devices[i].m->order() == o) c.order.push_back(static_cast<int>(i));
  std::vector<int> fr;
  for (std::size_t i = 0; i < c.devices.size(); i++)
    if (c.devices[i].m->order() == Order::refrigerator) fr.push_back(static_cast<int>(i));
  std::vector<bool> done(c.devices.size(), false);
  for (std::size_t placed = 0; placed < fr.size();) {
    bool progress = false;
    for (int i : fr) {
      if (done[i]) continue;
      // every refrigerator rejecting into the zone i cools must come before i
      bool ready = true;
      for (int j : fr)
        if (!done[j] && j != i && c.devices[j].rejects == c.devices[i].cools) ready = false;
      if (!ready) continue;
      c.order.push_back(i), done[i] = true, placed++, progress = true;
    }
    if (!progress) throw std::invalid_argument("the refrigerators reject into one another's zones in a cycle");
  }
  return c;
}

// How the evaluation picks a variable's value.
struct Pick {
  int mode = 2;  // 0: the low end of each use's effect, 1: the high end, 2: midpoints, 3: given points (NaN: midpoint)
  const std::vector<Interval>* box = nullptr;
  const std::vector<double>* point = nullptr;
  std::vector<std::array<int, 2>>* uses = nullptr;  // recorded, where not null
  double operator()(int var, int dir) const {
    if (uses && dir != 0) (*uses)[var][dir > 0 ? 0 : 1]++;
    const Interval b = (*box)[var];
    if (mode == 2) return b.mid();
    if (mode == 3) {
      const double p = (*point)[var];
      return std::isnan(p) ? b.mid() : p;
    }
    if (dir == 0) return b.mid();
    return ((mode == 1) == (dir > 0)) ? b.hi : b.lo;
  }
};

struct Values {
  struct Dev {
    double energy = 0, waiting = 0, embodied = 0, loss_energy = 0, loss_waiting = 0, heat = 0;
    std::optional<double> floor;
    std::string fault;
    double total() const { return energy + waiting + embodied + loss_energy + loss_waiting; }
  };
  std::vector<Dev> devices;
  std::array<double, 11> stages{};
  std::vector<double> zone_heat;
  double runs = 1, active = 0, waiting = 0, pue = 1;
  double total() const {
    double s = 0;
    for (double x : stages) s += x;
    return s;
  }
};

inline std::size_t stage_index(Stage s) {
  for (std::size_t i = 0; i < oh::all_stages.size(); i++)
    if (oh::all_stages[i] == s) return i;
  return 0;
}

class DeviceReader final : public Reader {
 public:
  DeviceReader(const Compiled& c, const DeviceC& dc, const Pick& pick, const Workload& w, const Values& v)
      : c_(c), dc_(dc), pick_(pick), w_(w), v_(v) {}
  double zone_heat_ = 0, supplied_core_ = 0;
  bool has(std::string_view key) const override { return dc_.param(key) != nullptr; }
  double get(std::string_view key, double fallback) const override {
    const ParamRef* p = dc_.param(key);
    if (!p) return fallback;
    double v = pick_(p->var, p->direction);
    if (p->law) {
      const int ld = p->direction * p->law->direction();
      const double x = p->law_cond >= 0 ? cond(p->law_cond, ld) : zone_t(p->law_zone, ld);
      v *= p->law->factor(x);
    }
    return v;
  }
  double condition(std::string_view name, int direction, double fallback) const override {
    const int i = c_.cond(name);
    return i < 0 ? fallback : cond(i, direction);
  }
  double zone_temperature(int direction) const override { return zone_t(dc_.zone, direction); }
  double zone_temperature_of(std::string_view zone, int direction) const override {
    const int z = c_.zone(zone);
    if (z < 0) throw std::invalid_argument("no zone named " + std::string(zone));
    return zone_t(z, direction);
  }
  const Workload& workload() const override { return w_; }
  double runs() const override { return v_.runs; }
  double active() const override { return v_.active; }
  double waiting() const override { return v_.waiting; }
  double utilisation(int direction) const override { return c_.utilisation >= 0 ? pick_(c_.utilisation, direction) : 1.0; }
  bool always_on() const override { return dc_.always_on; }
  double zone_heat() const override { return zone_heat_; }
  double supplied_core() const override { return supplied_core_; }

 private:
  double cond(int i, int direction) const {
    const CondC& cd = c_.conds[i];
    double v = pick_(cd.var, direction);
    if (cd.law) v *= cd.law->factor(pick_(c_.conds[cd.law_cond].var, direction * cd.law->direction()));
    return v;
  }
  double zone_t(int z, int direction) const { return c_.zones[z].var >= 0 ? pick_(c_.zones[z].var, direction) : cond(c_.ambient, direction); }
  const Compiled& c_;
  const DeviceC& dc_;
  const Pick& pick_;
  const Workload& w_;
  const Values& v_;
};

inline Values evaluate(const Compiled& c, const Workload& w, Rule rule, const Pick& pick, bool floors = false) {
  Values v;
  v.devices.assign(c.devices.size(), {});
  v.zone_heat.assign(c.zones.size(), 0.0);
  // repetitions
  double n = 1;
  if (rule == Rule::averaging) n = oh::repetitions_averaging(w.run_error, c.target_error >= 0 ? pick(c.target_error, -1) : 1.0);
  if (rule == Rule::success) {
    const double p = w.success >= 0 ? w.success : (c.success >= 0 ? pick(c.success, -1) : 1.0);
    n = oh::repetitions_success(p, c.confidence >= 0 ? pick(c.confidence, +1) : 0.95);
  }
  v.runs = n;
  v.active = n * std::max(0.0, w.duration);
  const double u = c.utilisation >= 0 ? pick(c.utilisation, -1) : 1.0;
  v.waiting = v.active * (1 - u) / u;
  const Pick quiet{pick.mode, pick.box, pick.point, nullptr};  // the floors are not part of the total: their reads are not recorded
  for (int i : c.order) {
    const DeviceC& dc = c.devices[i];
    DeviceReader x(c, dc, pick, w, v);
    if (dc.m->order() == Order::refrigerator) x.zone_heat_ = v.zone_heat[dc.cools];
    if (dc.m->order() == Order::source)
      for (int j : dc.supplies) x.supplied_core_ += v.devices[j].energy;
    Output o = dc.m->evaluate(x, *dc.d);
    o.waiting += x.get("standby_power", 0) * v.waiting;
    if (x.has("embodied")) o.embodied += models::spread(x.get("embodied", 0), x.get("lifetime", inf), x.utilisation(-1), v.active);
    const double count = x.get("count", 1);
    Values::Dev& r = v.devices[i];
    r.energy = count * o.energy, r.waiting = count * o.waiting, r.embodied = count * o.embodied, r.heat = count * o.heat, r.fault = o.fault;
    if (dc.m->order() == Order::refrigerator) {
      if (dc.rejects >= 0) v.zone_heat[dc.rejects] += r.heat;
    } else {
      v.zone_heat[dc.zone] += r.heat;
    }
    if (floors) {
      DeviceReader q(c, dc, quiet, w, v);
      q.zone_heat_ = x.zone_heat_, q.supplied_core_ = x.supplied_core_;
      if (auto f = dc.m->floor(q, *dc.d)) r.floor = count * *f;
    }
  }
  // supplies, then the facility
  v.pue = c.pue >= 0 ? pick(c.conds[c.pue].var, +1) : 1.0;
  if (c.pue >= 0 && c.conds[c.pue].law) v.pue *= c.conds[c.pue].law->factor(pick(c.conds[c.conds[c.pue].law_cond].var, c.conds[c.pue].law->direction()));
  for (std::size_t i = 0; i < c.devices.size(); i++) {
    const DeviceC& dc = c.devices[i];
    Values::Dev& r = v.devices[i];
    if (!dc.electrical) continue;
    double factor = 1;
    for (int j : dc.chain) {
      const ParamRef* e = c.devices[j].param("efficiency");
      factor /= e ? pick(e->var, -1) : 1.0;
    }
    r.loss_energy = r.energy * (factor - 1), r.loss_waiting = r.waiting * (factor - 1);
    r.energy *= v.pue, r.waiting *= v.pue, r.loss_energy *= v.pue, r.loss_waiting *= v.pue;
  }
  for (std::size_t i = 0; i < c.devices.size(); i++) {
    const Values::Dev& r = v.devices[i];
    v.stages[stage_index(c.devices[i].stage)] += r.energy + r.loss_energy;
    v.stages[stage_index(Stage::idle)] += r.waiting + r.loss_waiting;
    v.stages[stage_index(Stage::embodied)] += r.embodied;
  }
  return v;
}

// The cells of the mixed variables: each one's interval cut into k pieces (geometric where it spans a decade).
inline std::vector<Interval> cut(Interval b, std::size_t k) {
  std::vector<Interval> out;
  if (k <= 1 || b.point()) return {b};
  const bool geometric = b.lo > 0 && b.hi / b.lo > 10;
  for (std::size_t i = 0; i < k; i++) {
    const double a = static_cast<double>(i) / k, z = static_cast<double>(i + 1) / k;
    if (geometric) out.push_back({b.lo * std::pow(b.hi / b.lo, a), i + 1 == k ? b.hi : b.lo * std::pow(b.hi / b.lo, z)});
    else out.push_back({b.lo + (b.hi - b.lo) * a, i + 1 == k ? b.hi : b.lo + (b.hi - b.lo) * z});
  }
  return out;
}

inline std::string law_text(const Law& l) {
  switch (l.kind) {
    case Law::Kind::exponential: return "× 2^((" + l.of + " − " + std::to_string(l.at) + ") / " + std::to_string(l.doubling) + ")";
    case Law::Kind::linear: return "× (1 + " + std::to_string(l.coefficient) + " (" + l.of + " − " + std::to_string(l.at) + "))";
    case Law::Kind::arrhenius: return "× exp(−" + std::to_string(l.activation) + " eV / k_B (1/" + l.of + " − 1/" + std::to_string(l.at) + "))";
  }
  return "";
}

}  // namespace detail

// The account of one verified result of `w` on the system `s`, by `rule` for the repetitions. `cells` bounds the
// number of cells into which the mixed variables are cut.
inline Account account(const System& s, const Workload& w, Rule rule = Rule::none, const Registry& reg = Registry::builtin(), std::size_t cells = 4096) {
  using namespace detail;
  if (rule == Rule::averaging && !(w.run_error >= 0)) throw std::invalid_argument("hardware::account: averaging needs the run's error");
  const Compiled c = compile(s, reg, w);
  if (rule == Rule::averaging && c.target_error < 0) throw std::invalid_argument("hardware::account: averaging needs a target error");
  if (rule == Rule::success && !(w.success >= 0) && c.success < 0) throw std::invalid_argument("hardware::account: repetitions to success need a run's probability of success");
  std::vector<Interval> box;
  for (const auto& x : c.vars) box.push_back(x.box);
  // the uses
  std::vector<std::array<int, 2>> uses(c.vars.size(), {0, 0});
  {
    const Pick rec{2, &box, nullptr, &uses};
    (void)evaluate(c, w, rule, rec);
  }
  std::vector<int> mixed;
  for (std::size_t i = 0; i < c.vars.size(); i++)
    if (uses[i][0] > 0 && uses[i][1] > 0 && !box[i].point()) mixed.push_back(static_cast<int>(i));

  Account a;
  a.rule = rule;
  const std::size_t D = c.devices.size();
  // enclosures, low and high, of every part
  std::vector<Values::Dev> dlo(D), dhi(D);
  std::vector<std::optional<double>> flo(D), fhi(D);
  std::array<double, 11> slo{}, shi{};
  std::vector<double> zlo(c.zones.size(), inf), zhi(c.zones.size(), -inf);
  double tlo = inf, thi = -inf, ilo = inf, ihi = -inf;
  for (std::size_t i = 0; i < D; i++) {
    dlo[i] = {inf, inf, inf, inf, inf, inf, std::nullopt, ""};
    dhi[i] = {-inf, -inf, -inf, -inf, -inf, -inf, std::nullopt, ""};
  }
  slo.fill(inf), shi.fill(-inf);
  auto absorb = [&](const Values& lo, const Values& hi) {
    for (std::size_t i = 0; i < D; i++) {
      auto mn = [](double& a, double b) { a = std::min(a, b); };
      auto mx = [](double& a, double b) { a = std::max(a, b); };
      mn(dlo[i].energy, lo.devices[i].energy), mn(dlo[i].waiting, lo.devices[i].waiting), mn(dlo[i].embodied, lo.devices[i].embodied);
      mn(dlo[i].loss_energy, lo.devices[i].loss_energy), mn(dlo[i].loss_waiting, lo.devices[i].loss_waiting), mn(dlo[i].heat, lo.devices[i].heat);
      mx(dhi[i].energy, hi.devices[i].energy), mx(dhi[i].waiting, hi.devices[i].waiting), mx(dhi[i].embodied, hi.devices[i].embodied);
      mx(dhi[i].loss_energy, hi.devices[i].loss_energy), mx(dhi[i].loss_waiting, hi.devices[i].loss_waiting), mx(dhi[i].heat, hi.devices[i].heat);
      if (lo.devices[i].floor) flo[i] = flo[i] ? std::min(*flo[i], *lo.devices[i].floor) : *lo.devices[i].floor;
      if (hi.devices[i].floor) fhi[i] = fhi[i] ? std::max(*fhi[i], *hi.devices[i].floor) : *hi.devices[i].floor;
      if (!hi.devices[i].fault.empty() && dhi[i].fault.empty()) dhi[i].fault = hi.devices[i].fault;
      if (!lo.devices[i].fault.empty() && dhi[i].fault.empty()) dhi[i].fault = lo.devices[i].fault;
    }
    for (std::size_t k = 0; k < 11; k++) slo[k] = std::min(slo[k], lo.stages[k]), shi[k] = std::max(shi[k], hi.stages[k]);
    for (std::size_t z = 0; z < c.zones.size(); z++) zlo[z] = std::min(zlo[z], lo.zone_heat[z]), zhi[z] = std::max(zhi[z], hi.zone_heat[z]);
    tlo = std::min(tlo, lo.total()), thi = std::max(thi, hi.total());
  };
  Values vlo, vhi;  // at the corners of the whole box (the repetitions; exact when nothing is mixed)
  {
    const Pick plo{0, &box, nullptr, nullptr}, phi{1, &box, nullptr, nullptr};
    vlo = evaluate(c, w, rule, plo, true), vhi = evaluate(c, w, rule, phi, true);
  }
  if (mixed.empty()) {
    absorb(vlo, vhi);
    ilo = tlo, ihi = thi;
  } else {
    a.exact = false;
    const std::size_t m = mixed.size();
    const std::size_t k = m > 12 ? 1 : std::max<std::size_t>(2, static_cast<std::size_t>(std::floor(std::pow(static_cast<double>(std::max<std::size_t>(cells, 2)), 1.0 / m) + 1e-9)));
    std::vector<std::vector<Interval>> pieces;
    for (int v : mixed) pieces.push_back(cut(box[v], k));
    std::vector<std::size_t> idx(m, 0);
    std::size_t count = 0;
    for (;;) {
      std::vector<Interval> cell = box, mid = box;
      for (std::size_t j = 0; j < m; j++) {
        cell[mixed[j]] = pieces[j][idx[j]];
        const Interval p = pieces[j][idx[j]];
        mid[mixed[j]] = Interval{0.5 * (p.lo + p.hi)};
      }
      const Pick plo{0, &cell, nullptr, nullptr}, phi{1, &cell, nullptr, nullptr};
      absorb(evaluate(c, w, rule, plo, true), evaluate(c, w, rule, phi, true));
      const Pick qlo{0, &mid, nullptr, nullptr}, qhi{1, &mid, nullptr, nullptr};
      ilo = std::min(ilo, evaluate(c, w, rule, qlo).total()), ihi = std::max(ihi, evaluate(c, w, rule, qhi).total());
      count++;
      std::size_t j = 0;
      while (j < m && ++idx[j] == pieces[j].size()) idx[j++] = 0;
      if (j == m) break;
    }
    a.cells = count;
    for (int v : mixed) a.mixed.push_back(c.vars[v].id);
  }
  const Pick pmid{2, &box, nullptr, nullptr};
  const Values vmid = evaluate(c, w, rule, pmid, true);
  a.total = {tlo, thi};
  a.inner = {ilo, ihi};
  a.total_mid = vmid.total();
  a.stages_mid = vmid.stages;
  a.repetitions = {vlo.runs, vhi.runs};
  a.pue = c.pue >= 0 ? Interval{vlo.pue, vhi.pue} : Interval{1.0};

  // devices
  for (std::size_t i = 0; i < D; i++) {
    const DeviceC& dc = c.devices[i];
    DeviceReport r;
    r.id = dc.d->id, r.kind = dc.d->kind, r.title = dc.d->title, r.zone = c.zones[dc.zone].id, r.fed_by = dc.d->fed_by, r.preset = dc.d->preset;
    r.stage = dc.stage, r.electrical = dc.electrical, r.always_on = dc.always_on, r.present = dc.present;
    r.books_waiting = dc.d->has("standby_power") || (dc.always_on && dc.present);
    r.energy = {dlo[i].energy, dhi[i].energy}, r.waiting = {dlo[i].waiting, dhi[i].waiting}, r.embodied = {dlo[i].embodied, dhi[i].embodied};
    r.losses = {dlo[i].loss_energy + dlo[i].loss_waiting, dhi[i].loss_energy + dhi[i].loss_waiting};
    r.total = {dlo[i].total(), dhi[i].total()};
    r.heat = {dlo[i].heat, dhi[i].heat};
    r.mid = vmid.devices[i].total();
    if (flo[i] && fhi[i]) r.floor = Interval{*flo[i], std::max(*flo[i], *fhi[i])};
    r.floor_law = dc.m->floor_law(*dc.d), r.detail = dc.m->detail(*dc.d), r.reason = dc.d->reason, r.fault = dhi[i].fault;
    for (const auto& [k, q] : dc.d->parameters) {
      r.reads.push_back(k);
      if (q.grade == Grade::C && q.value.hi > 0) r.declared = true;
      if (r.reason.empty() && !q.reason.empty()) r.reason = q.reason;
    }
    if (!r.fault.empty()) a.device_faults.push_back(r.id + ": " + r.fault);
    a.devices.push_back(std::move(r));
  }
  // zones
  for (std::size_t z = 0; z < c.zones.size(); z++) {
    ZoneReport zr;
    zr.id = c.zones[z].id, zr.title = c.zones[z].title, zr.follows_ambient = c.zones[z].var < 0;
    zr.temperature = c.zones[z].var >= 0 ? box[c.zones[z].var] : box[c.conds[c.ambient].var];
    zr.heat = {zlo[z], zhi[z]};
    if (c.zones[z].cooled_by >= 0) zr.cooled_by = c.devices[c.zones[z].cooled_by].d->id;
    // A zone held below the ambient into which heat arrives, and which no refrigerator cools: its cooling would be dropped
    // in silence, so it is named.
    const Interval amb = box[c.conds[c.ambient].var];
    if (!zr.follows_ambient && zr.cooled_by.empty() && zr.temperature.hi < amb.lo && zr.heat.hi > 0)
      a.device_faults.push_back("zone " + zr.id + ": held below the ambient, and no refrigerator lifts the heat arriving in it, so its cooling is not booked");
    a.zones.push_back(zr);
  }
  // variables
  for (std::size_t i = 0; i < c.vars.size(); i++) {
    VariableReport vr;
    vr.id = c.vars[i].id, vr.value = c.vars[i].box, vr.plus = uses[i][0], vr.minus = uses[i][1];
    if (const Quantity* q = c.vars[i].q) {
      vr.unit = q->unit, vr.grade = q->grade, vr.source = q->source, vr.reason = q->reason;
      if (q->law) vr.law = detail::law_text(*q->law);
    }
    a.variables.push_back(std::move(vr));
  }
  // stages, with the floors of overheads.hpp
  const Workload& wl = w;
  const Interval temp = c.temperature >= 0 ? box[c.conds[c.temperature].var]
                        : [&] {
                            for (const auto& dc : c.devices)
                              if (dc.m->order() == Order::core) return c.zones[dc.zone].var >= 0 ? box[c.zones[dc.zone].var] : box[c.conds[c.ambient].var];
                            return box[c.conds[c.ambient].var];
                          }();
  auto present_at = [&](Stage st) {
    for (std::size_t i = 0; i < D; i++) {
      const DeviceReport& r = a.devices[i];
      // a supply books nothing at its own stage: its losses go with what it feeds, its no-load loss is a waiting draw
      if (r.stage == st && r.present && c.devices[i].m->order() != Order::supply) return true;
      if (st == Stage::idle && r.books_waiting) return true;
      if (st == Stage::embodied && (std::find(r.reads.begin(), r.reads.end(), "embodied") != r.reads.end())) return true;
    }
    return false;
  };
  auto device_floors = [&](Stage st, double scale_lo, double scale_hi) -> std::optional<Interval> {
    bool any = false;
    double l = 0, h = 0;
    for (std::size_t i = 0; i < D; i++)
      if (c.devices[i].stage == st && flo[i] && fhi[i]) any = true, l += *flo[i], h += std::max(*flo[i], *fhi[i]);
    if (!any) return std::nullopt;
    return Interval{l * scale_lo, h * scale_hi};
  };
  for (std::size_t k = 0; k < oh::all_stages.size(); k++) {
    StageReport r;
    r.stage = oh::all_stages[k];
    r.energy = {slo[k], shi[k]};
    r.present = present_at(r.stage);
    for (const auto& d : a.devices)
      if (d.stage == r.stage || (r.stage == Stage::idle && d.books_waiting)) {
        r.devices.push_back(d.id);
        // a stage's reason says why it is nought: taken only from a device of the stage that books nothing
        if (r.reason.empty() && !d.reason.empty() && d.stage == r.stage && d.total.hi == 0) r.reason = d.reason;
      }
    switch (r.stage) {
      case Stage::encoding:
        r.detail = "the converters and transducers that put the inputs into the medium";
        r.floor = Interval{oh::shannon_floor(temp.lo, wl.bits_in), oh::shannon_floor(temp.hi, wl.bits_in)} * a.repetitions;
        r.floor_law = "k_B T ln 2 per bit carried through thermal noise (Shannon)";
        break;
      case Stage::core: {
        r.detail = "the primitive itself";
        const double l_lo = oh::shannon_floor(temp.lo, wl.erased_bits), l_hi = oh::shannon_floor(temp.hi, wl.erased_bits);
        double t_lo = 0, t_hi = 0;
        if (wl.precision > 0) t_lo = physis::statistical_mechanics::precision_cost_bound(temp.lo, wl.precision), t_hi = physis::statistical_mechanics::precision_cost_bound(temp.hi, wl.precision);
        r.floor = Interval{std::max(l_lo, t_lo), std::max(l_hi, t_hi)} * a.repetitions;
        r.floor_law = wl.precision > 0 ? "the larger of Landauer's k_B T ln 2 per bit erased and the TUR's 2 k_B T / ε²" : "Landauer's k_B T ln 2 per bit erased";
        break;
      }
      case Stage::readout: {
        r.detail = "the detectors and converters that take the outputs from the medium";
        std::optional<Interval> bits, photon;
        for (const auto& dc : c.devices) {
          if (dc.stage != Stage::readout) continue;
          if (!bits && dc.m->kind() == "converter")
            if (const auto* p = dc.param("bits")) bits = box[p->var];
          if (!photon)
            if (const auto* p = dc.param("photon_energy")) photon = box[p->var];
        }
        if (!bits && wl.samples_out > 0 && wl.bits_out > 0) bits = Interval{wl.bits_out / wl.samples_out};
        if (!bits || !(wl.samples_out > 0)) {
          r.floor_law = wl.samples_out > 0 ? "the bits each reading resolves are not declared" : "nothing is read";
          if (!(wl.samples_out > 0)) r.floor = Interval{0.0};
        } else if (photon) {
          r.floor = Interval{wl.samples_out * oh::shot_noise_floor(photon->lo, bits->lo), wl.samples_out * oh::shot_noise_floor(photon->hi, bits->hi)} * a.repetitions;
          r.floor_law = "the shot-noise floor: SNR(b) = 1.5 · 4^b photons of h ν per reading";
        } else {
          r.floor = Interval{wl.samples_out * oh::adc_floor(temp.lo, bits->lo), wl.samples_out * oh::adc_floor(temp.hi, bits->hi)} * a.repetitions;
          r.floor_law = "8 k_B T · SNR per conversion, SNR(b) = 1.5 · 4^b (a sampling capacitor's k_B T / C)";
        }
        break;
      }
      case Stage::memory_io: {
        r.detail = "the memories and links that move the bits";
        Interval bits{0.0};
        if (wl.memory_bits >= 0) bits = Interval{wl.memory_bits};
        else
          for (const auto& dc : c.devices)
            if (dc.stage == Stage::memory_io)
              if (const auto* p = dc.param("bits_per_run")) {
                bits = box[p->var];
                break;
              }
        r.floor = Interval{oh::shannon_floor(temp.lo, bits.lo), oh::shannon_floor(temp.hi, bits.hi)} * a.repetitions;
        r.floor_law = "k_B T ln 2 per bit communicated (Shannon)";
        break;
      }
      case Stage::drive:
        r.detail = "what holds the medium in its working state, and the losses of the sources that feed the core";
        r.floor = device_floors(Stage::drive, 1, 1).value_or(Interval{0.0});
        r.floor_law = "the power delivered into the medium at efficiency one: a reference for the sources' losses, not a law of physics";
        r.physical = false;
        break;
      case Stage::control:
        r.detail = "the controllers and calibration";
        r.floor_law = "no floor known";
        break;
      case Stage::cooling: {
        r.detail = "the refrigerators that lift the cold zones' heat";
        bool any = false;
        for (const auto& dc : c.devices) any = any || (dc.stage == Stage::cooling && dc.m->order() == Order::refrigerator && dc.present);
        if (any) {
          r.floor = device_floors(Stage::cooling, a.pue.lo, a.pue.hi);
          r.floor_law = "Carnot's work for the heat booked (fraction one), at the facility's PUE";
        } else {
          r.floor_law = "no cold stage";
        }
        break;
      }
      case Stage::consumables:
        r.detail = "what the runs use up";
        r.floor = device_floors(Stage::consumables, 1, 1);
        r.floor_law = r.floor ? "the Gibbs energy the run's reaction consumes" : "no Gibbs energy declared";
        break;
      case Stage::idle:
        r.detail = "what is drawn while the system waits between results";
        r.floor = Interval{0.0};
        r.floor_law = "zero: a waiting substrate can in principle be switched off";
        break;
      case Stage::verification:
        r.detail = "the digital check of a result";
        r.floor_law = "no floor known";
        break;
      case Stage::embodied:
        r.detail = "making the devices, spread over the results of their lifetimes";
        r.floor_law = "no floor known";
        break;
    }
    if (r.floor && r.present && r.energy.hi < r.floor->lo * (1 - 1e-12) && r.energy.hi > 0) {
      r.below_floor = true;
      a.faults.push_back(r.stage);
    }
    if (!r.present) a.missing.push_back(r.stage);
    a.stages.push_back(std::move(r));
  }
  a.core = a.at(Stage::core).energy;
  Interval rest{0.0}, fl{0.0};
  for (const auto& r : a.stages) {
    if (r.stage != Stage::core) rest += r.energy;
    if (r.floor && r.physical) fl += *r.floor;
  }
  a.overheads = rest;
  a.floor = fl;
  if (a.total.hi > 0) {
    a.core_share = {a.core.lo + rest.hi > 0 ? a.core.lo / (a.core.lo + rest.hi) : 0.0, a.core.hi + rest.lo > 0 ? a.core.hi / (a.core.hi + rest.lo) : 0.0};
    if (a.core.lo > 0) a.overhead_factor = {1 + rest.lo / a.core.hi, 1 + rest.hi / a.core.lo};
    else a.overhead_factor = {inf, inf};
  }
  std::size_t best = 0;
  for (std::size_t k = 0; k < 11; k++)
    if (vmid.stages[k] > vmid.stages[best]) best = k;
  a.dominant = oh::all_stages[best];
  a.has_dominant = vmid.stages[best] > 0;
  a.robustly_dominant = a.has_dominant;
  for (std::size_t k = 0; a.has_dominant && k < 11; k++)
    if (k != best && a.stages[k].energy.hi >= a.stages[best].energy.lo) a.robustly_dominant = false;
  double declared = 0;
  for (const auto& d : a.devices)
    if (d.declared) declared += d.mid;
  a.declared_share = vmid.total() > 0 ? declared / vmid.total() : 0.0;
  // the tornado: each variable from its low to its high end, the others at their midpoints
  std::vector<double> pt(c.vars.size(), std::numeric_limits<double>::quiet_NaN());
  for (std::size_t i = 0; i < c.vars.size(); i++) {
    if (box[i].point() || (uses[i][0] == 0 && uses[i][1] == 0)) continue;
    pt[i] = box[i].lo;
    const Pick pl{3, &box, &pt, nullptr};
    const double low = evaluate(c, w, rule, pl).total();
    pt[i] = box[i].hi;
    const Pick ph{3, &box, &pt, nullptr};
    const double high = evaluate(c, w, rule, ph).total();
    pt[i] = std::numeric_limits<double>::quiet_NaN();
    Sensitivity sv{c.vars[i].id, low, high, 0};
    sv.log_swing = (low > 0 && high > 0) ? std::abs(std::log(high) - std::log(low)) : (low == high ? 0.0 : inf);
    a.tornado.push_back(sv);
  }
  std::stable_sort(a.tornado.begin(), a.tornado.end(), [](const Sensitivity& x, const Sensitivity& y) { return x.log_swing > y.log_swing; });
  return a;
}

// ---- an eleven-stage profile as a system ------------------------------------------------------------------------------

// The system whose account is the profile's (overheads.hpp): each stage's parameters become a device of the kind that
// computes it; the core and the drive sit in the cold zone a refrigerator cools where the profile declares a cold stage.
namespace detail {
inline Device named(std::string id, std::string kind, std::string title) {
  Device d;
  d.id = std::move(id), d.kind = std::move(kind), d.title = std::move(title);
  return d;
}
}  // namespace detail

inline System from_profile(const oh::Profile& p) {
  using detail::named;
  System s;
  s.id = p.id, s.title = p.title, s.substrate = p.id;
  auto q = [&](oh::Key k) -> std::optional<Quantity> {
    const auto* x = p.find(k);
    if (!x) return std::nullopt;
    return Quantity{x->value, x->grade, x->unit, x->source, x->reason, std::nullopt};
  };
  // each parameter in the unit its device's kind reads it in (the profile's memory_bits, in bit/result, is a run's bits)
  auto put = [&](Device& d, const char* key, oh::Key k) {
    auto x = q(k);
    if (!x) return;
    for (const auto& in : Registry::builtin().get(d.kind).inputs())
      if (in.key == key) x->unit = in.unit;
    for (const auto& in : common_inputs())
      if (in.key == key) x->unit = in.unit;
    d.set(key, *x);
  };
  auto any = [&](std::initializer_list<oh::Key> ks) {
    for (auto k : ks)
      if (p.has(k)) return true;
    return false;
  };
  set(s.environment, "ambient_temperature", Quantity{Interval{300.0}, Grade::B, "K", "the room, 300 K", "", std::nullopt});
  if (auto x = q(oh::Key::pue)) set(s.environment, "pue", *x);
  set(s.environment, "temperature", q(oh::Key::temperature).value_or(Quantity{Interval{300.0}, Grade::B, "K", "300 K, where the profile declares no temperature", "", std::nullopt}));
  const std::initializer_list<std::pair<const char*, oh::Key>> operation{
      {"utilisation", oh::Key::utilisation}, {"target_error", oh::Key::target_error}, {"confidence", oh::Key::confidence}, {"success_probability", oh::Key::success_probability}};
  for (const auto& [key, k] : operation)
    if (auto x = q(k)) set(s.operation, key, *x);
  s.zones.push_back({"room", "the room", true, {}});
  const bool cold = p.has(oh::Key::cold_temperature);
  if (cold) s.zones.push_back({"cold", "the cold stage", false, *q(oh::Key::cold_temperature)});
  const std::string medium = cold ? "cold" : "room";
  if (any({oh::Key::dac_fom, oh::Key::dac_bits})) {
    Device d = named("dac", "converter", "the input converter");
    d.role = "input";
    put(d, "bits", oh::Key::dac_bits), put(d, "fom", oh::Key::dac_fom);
    s.devices.push_back(d);
  }
  if (any({oh::Key::input_energy, oh::Key::input_efficiency})) {
    Device d = named("transducer", "transducer", "the input transducer");
    d.role = "input";
    put(d, "energy_per_sample", oh::Key::input_energy), put(d, "efficiency", oh::Key::input_efficiency);
    s.devices.push_back(d);
  }
  {
    Device d = named("core", "core", "the primitive");
    d.zone = medium;
    put(d, "energy_per_operation", oh::Key::core_energy_per_operation), put(d, "power", oh::Key::core_power);
    s.devices.push_back(d);
  }
  if (any({oh::Key::adc_fom, oh::Key::adc_bits})) {
    Device d = named("adc", "converter", "the output converter");
    d.role = "output";
    put(d, "bits", oh::Key::adc_bits), put(d, "fom", oh::Key::adc_fom);
    s.devices.push_back(d);
  }
  if (any({oh::Key::detector_energy, oh::Key::detector_efficiency, oh::Key::photon_energy})) {
    Device d = named("detector", "detector", "the detector");
    d.role = "output";
    put(d, "energy_per_sample", oh::Key::detector_energy), put(d, "efficiency", oh::Key::detector_efficiency), put(d, "photon_energy", oh::Key::photon_energy);
    s.devices.push_back(d);
  }
  if (any({oh::Key::memory_energy_per_bit, oh::Key::memory_bits})) {
    Device d = named("memory", "memory", "the memory");
    d.carries = "memory";
    put(d, "energy_per_bit", oh::Key::memory_energy_per_bit), put(d, "bits_per_run", oh::Key::memory_bits);
    s.devices.push_back(d);
  }
  {
    Device d = named("drive", "drive", "the drive");
    d.zone = medium, d.role = "run";
    put(d, "power", oh::Key::drive_power), put(d, "efficiency", oh::Key::drive_efficiency);
    s.devices.push_back(d);
  }
  if (p.has(oh::Key::core_efficiency)) {
    Device d = named("source", "source", "the source that feeds the core");
    put(d, "efficiency", oh::Key::core_efficiency);
    s.devices.push_back(d);
  }
  if (any({oh::Key::control_power, oh::Key::calibration_energy, oh::Key::results_per_calibration})) {
    Device d = named("controller", "controller", "the controller");
    put(d, "power", oh::Key::control_power), put(d, "calibration_energy", oh::Key::calibration_energy), put(d, "results_per_calibration", oh::Key::results_per_calibration);
    s.devices.push_back(d);
  }
  if (cold) {
    Device d = named("refrigerator", "refrigerator", "the refrigerator");
    d.cools = "cold", d.always_on = false;
    put(d, "carnot_fraction", oh::Key::carnot_fraction), put(d, "cold_temperature", oh::Key::cold_temperature), put(d, "reject_temperature", oh::Key::hot_temperature);
    put(d, "heat_fraction", oh::Key::heat_at_cold_fraction), put(d, "heat_leak", oh::Key::heat_leak);
    s.devices.push_back(d);
  }
  if (any({oh::Key::consumable_energy, oh::Key::reuse_runs, oh::Key::consumable_gibbs})) {
    Device d = named("consumable", "consumable", "what a run uses up");
    put(d, "energy", oh::Key::consumable_energy), put(d, "reuse_runs", oh::Key::reuse_runs), put(d, "gibbs", oh::Key::consumable_gibbs);
    s.devices.push_back(d);
  }
  if (p.has(oh::Key::idle_power)) {
    Device d = named("standby", "standby", "the standby draw");
    put(d, "power", oh::Key::idle_power);
    s.devices.push_back(d);
  }
  if (p.has(oh::Key::verification_energy)) {
    Device d = named("verifier", "verifier", "the digital check");
    put(d, "energy", oh::Key::verification_energy);
    s.devices.push_back(d);
  }
  if (any({oh::Key::fabrication_energy, oh::Key::materials_energy, oh::Key::lifetime})) {
    Device d = named("fabrication", "fabrication", "making the substrate");
    put(d, "energy", oh::Key::fabrication_energy), put(d, "materials", oh::Key::materials_energy), put(d, "lifetime", oh::Key::lifetime);
    s.devices.push_back(d);
  }
  return s;
}

// ---- the total as one variable moves -----------------------------------------------------------------------------------

struct SweepPoint {
  double value = 0;
  Interval total, inner;
  double mid = 0;
  bool exact = true;
  std::array<double, 11> stages{};  // at the midpoints
};

// The account with the variable `id` (as Account::variables names it: environment.<name>, zone.<id>.temperature,
// operation.<name>, device.<id>.<key>) held at each value in turn.
inline std::vector<SweepPoint> sweep(const System& s, const Workload& w, Rule rule, const std::string& id, const std::vector<double>& values,
                                     const Registry& reg = Registry::builtin(), std::size_t cells = 256) {
  auto locate = [&](System& t) -> Quantity* {
    auto in = [&](Quantities& qs, const std::string& key) -> Quantity* {
      for (auto& [k, q] : qs)
        if (k == key) return &q;
      return nullptr;
    };
    if (id.rfind("environment.", 0) == 0) {
      const std::string key = id.substr(12);
      Quantity* q = in(t.environment, key);
      if (!q && key == "ambient_temperature") {
        set(t.environment, key, Quantity{Interval{300.0}, Grade::B, "K", "swept", "", std::nullopt});
        q = in(t.environment, key);
      }
      return q;
    }
    if (id.rfind("operation.", 0) == 0) return in(t.operation, id.substr(10));
    if (id.rfind("zone.", 0) == 0) {
      const auto dot = id.rfind(".temperature");
      const std::string z = id.substr(5, dot == std::string::npos ? std::string::npos : dot - 5);
      for (auto& zz : t.zones)
        if (zz.id == z && !zz.follows_ambient) return &zz.temperature;
      return nullptr;
    }
    if (id.rfind("device.", 0) == 0) {
      const std::string rest = id.substr(7);
      for (auto& d : t.devices)
        if (rest.rfind(d.id + ".", 0) == 0) return in(d.parameters, rest.substr(d.id.size() + 1));
    }
    return nullptr;
  };
  std::vector<SweepPoint> out;
  for (double x : values) {
    System t = s;
    Quantity* q = locate(t);
    if (!q) throw std::invalid_argument("hardware::sweep: the system has no variable " + id);
    q->value = Interval{x};
    const Account a = account(t, w, rule, reg, cells);
    SweepPoint p;
    p.value = x, p.total = a.total, p.inner = a.inner, p.exact = a.exact;
    p.stages = a.stages_mid;
    p.mid = a.total_mid;
    out.push_back(p);
  }
  return out;
}

}  // namespace physical_computing::computer::hardware
