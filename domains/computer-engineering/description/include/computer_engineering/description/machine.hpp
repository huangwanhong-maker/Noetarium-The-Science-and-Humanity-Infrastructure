// The machine description: a neuromorphic machine declared as data (`noetarium.machine/1`), the reference machine reference-1,
// coefficient tables as data (`noetarium.energy-table/1`), and the claims a description and a deployment must satisfy.
//
// A DESCRIPTION declares what the simulator and, later, the hardware generator both read (the design's §5):
//
//   mesh        width × height cores, each with its router; links of a declared length
//   core        neurons per core, words of synapse memory and their width, the accumulator ring (slots, format, overflow rule),
//               the weights' format, the neuron engine's limits (state registers, parameters, operations per update), and its
//               timing in cycles (axon lookup, a synaptic operation, a neuron update, the fixed phase of an update)
//   router      pipeline and flit times in cycles, a wire's latency, the flit's width, dimension-order routing
//   clock       one frequency for every core and router; ticks of simulation are picoseconds, a cycle rounded to the nearest
//   barrier     quiescent (counting) or periodic with its period, the control network's latency each way
//   energy      the technology and its coefficient table, every coefficient with its interval, grade and source
//
// CLAIMS. `faults(description)` decides what a description must be: positive sizes and times, formats that align, a routing
// function free of deadlock on its mesh (its channel dependency graph acyclic, decided by morphe), and a table that prices every
// action and state the machine counts. `misfits(description, image)` decides whether a deployment fits: the mesh, the ring and
// the formats agree, every core's neurons and synapse words are within capacity, and the program is within the engine's limits.
//
// REFERENCE-1 is a generic digital machine of our own, not any vendor's: 8 × 8 cores at 1 GHz, 1,024 neurons and 32,768 words
// of 32 bits of synapse memory per core, a ring of 16 slots of s15.12 that wraps, weights in s3.12, a programmable engine of up
// to 64 operations on 4 state registers, XY routing on 1 mm links, the quiescent barrier. Its table is at 28 nm and 0.9 V,
// carried from published figures (Horowitz 2014; Jouppi et al. 2021; Frenkel et al. 2019; Davies et al. 2018; Ho 2003) by the
// rules of the survey's §3.14, nearly all of grade C: a starting point, to be replaced by figures of grade A when the machine's
// own units are synthesised, and no conclusion should rest on a difference smaller than the intervals.

#pragma once

#include <computer_engineering/arithmetic/fixed.hpp>
#include <computer_engineering/energy/energy.hpp>
#include <computer_engineering/interconnect/mesh.hpp>
#include <computer_engineering/neuromorphic/core.hpp>
#include <computer_engineering/neuromorphic/image.hpp>
#include <computer_engineering/neuromorphic/machine.hpp>
#include <computer_engineering/neuromorphic/program.hpp>

#include <symploke/jsonld/json.hpp>

#include <cmath>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace computer_engineering::description {

namespace nm = computer_engineering::neuromorphic;
namespace en = computer_engineering::energy;
namespace ic = computer_engineering::interconnect;
namespace ar = computer_engineering::arithmetic;
using symploke::jsonld::Json;

struct CoreSpec {
  std::uint32_t neurons = 1024;
  std::uint32_t synapse_words = 32768;
  int word_bits = 32;
  int delays = 16;
  ar::Format accumulator = ar::Format(true, 15, 12), weight = ar::Format(true, 3, 12);
  ar::Overflow accumulate = ar::Overflow::wrap;
  int max_state = 4, max_params = 8, max_operations = 64;
  // timing, in cycles
  int axon_lookup = 2, synop = 1, update = 4, phase = 10;
};

struct RouterSpec {
  int pipeline = 2, flit = 1;  // cycles
  std::int64_t wire_ps = 500;
  int flit_bits = 32;
  double link_mm = 1.0;
  std::string routing = "xy";
};

struct Description {
  std::string name = "reference-1";
  std::string summary;
  int width = 8, height = 8;
  double clock_hz = 1e9;
  CoreSpec core;
  RouterSpec router;
  std::int64_t edge_ps = 1000, control_ps = 10000;
  nm::Barrier barrier = nm::Barrier::quiescent;
  std::int64_t period_ps = 1000000;
  en::Table energy;
};

inline std::int64_t cycle_ps(const Description& d) { return std::llround(1e12 / d.clock_hz); }

// The simulator's parameters for a description: ticks are picoseconds.
inline nm::MachineParams params(const Description& d) {
  nm::MachineParams p;
  const std::int64_t c = cycle_ps(d);
  p.router.pipeline = d.router.pipeline * c;
  p.router.flit = d.router.flit * c;
  p.router.wire = d.router.wire_ps;
  p.router.flit_bits = d.router.flit_bits;
  p.router.link_mm = d.router.link_mm;
  p.core.axon_lookup = d.core.axon_lookup * c;
  p.core.synop = d.core.synop * c;
  p.core.update = d.core.update * c;
  p.core.phase = d.core.phase * c;
  p.edge = d.edge_ps;
  p.control = d.control_ps;
  p.barrier = d.barrier;
  p.period = d.period_ps;
  p.seconds_per_tick = 1e-12;
  return p;
}

inline ic::Routing routing(const Description& d) {
  if (d.router.routing == "xy") return ic::xy;
  if (d.router.routing == "yx") return ic::yx;
  throw std::invalid_argument("computer_engineering::description: routing is \"xy\" or \"yx\", not \"" + d.router.routing + "\"");
}

// ---- Tables ---------------------------------------------------------------------------------------------------------------------

namespace detail_description {
inline en::Coefficient pj(double v, double lo, double hi, en::Grade g, std::string source) { return en::Coefficient(v * 1e-12, lo * 1e-12, hi * 1e-12, g, std::move(source)); }
inline en::Coefficient mw(double v, double lo, double hi, en::Grade g, std::string source) { return en::Coefficient(v * 1e-3, lo * 1e-3, hi * 1e-3, g, std::move(source)); }
}  // namespace detail_description

// Reference-1's table at 28 nm and 0.9 V (the survey's §3.14; rows cited by number).
inline en::Table reference_table() {
  using detail_description::mw;
  using detail_description::pj;
  using en::Grade;
  en::Table t;
  t.name = "reference-1 at 28 nm, 0.9 V";
  t.technology = "28 nm, 0.9 V, typical, data of average activity";
  const std::string s = "survey §3.14";
  t.set_action("synapse word read", pj(13.7, 4.3, 30, Grade::C, s + " rows 25–26: a 64-bit read of 32 KB and 1 MB SRAM at 28 nm, interpolated in the logarithm of size to 128 KB and halved for 32 bits"));
  t.set_action("synop", pj(18, 8, 40, Grade::C, s + " rows 17, 25: a 16-bit addition and the read and write of a 32-bit accumulator word in 64 KB SRAM; cf. row 35, 17.6 pJ for a whole synaptic operation"));
  t.set_action("axon lookup", pj(4.7, 2.5, 10, Grade::C, s + " row 24: a 32-bit read of an 8 KB table, half a 64-bit read"));
  t.set_action("neuron update", pj(1, 0.5, 4, Grade::C, "the sequencing of one neuron's update, declared; its memory and arithmetic are counted apart"));
  t.set_action("state word read", pj(4.7, 2.5, 10, Grade::C, s + " row 24: a 32-bit read of an 8 KB state memory"));
  t.set_action("state word write", pj(4.7, 2.5, 10, Grade::C, s + " row 24: a 32-bit write of an 8 KB state memory, taken as a read"));
  t.set_action("accumulator read", pj(8, 4, 16, Grade::C, s + " rows 24–25: a 32-bit read and clear of a 64 KB accumulator memory"));
  t.set_action("drive draw", pj(16, 6, 25, Grade::C, s + " row 19: SplitMix64's finaliser, two 64-bit multiplications, each about four 32-bit ones"));
  t.set_action("spike sent", pj(4.7, 2.5, 10, Grade::C, s + " row 24: the read of a neuron's key and its deliveries"));
  t.set_action("router flit", pj(6, 3, 15, Grade::C, s + " rows 38–39: Loihi's hop carried to 28 nm (11–15 pJ) less its link"));
  t.set_action("link bit-mm", pj(0.1, 0.04, 0.2, Grade::C, s + " row 47: a full-swing repeated wire, per bit per mm (Ho 2003; Chiang 2011)"));
  t.set_action("barrier message", pj(55, 20, 150, Grade::C, "a control packet over about six hops of router and link, declared"));
  t.set_action("np add", pj(0.065, 0.030, 0.10, Grade::C, s + " row 17: a 32-bit integer addition at 28 nm"));
  t.set_action("np mul", pj(0.5, 0.13, 2.0, Grade::C, s + " rows 18–19: a 16 × 16-bit multiplication, between the 8- and 32-bit rows"));
  t.set_action("np shift", pj(0.02, 0.01, 0.065, Grade::C, "a barrel shift, declared below an addition"));
  t.set_action("np compare", pj(0.065, 0.030, 0.10, Grade::C, s + " row 17: a comparison, as an addition"));
  t.set_action("np select", pj(0.03, 0.01, 0.065, Grade::C, "a multiplexer, declared below an addition"));
  t.set_action("np logic", pj(0.01, 0.005, 0.03, Grade::C, "a gate, declared"));
  t.set_action("np round", pj(0.065, 0.030, 0.10, Grade::C, s + " row 17: an increment and a clamp, as an addition"));
  t.set_action("np draw", pj(16, 6, 25, Grade::C, "as a drive draw"));
  t.set_state("core on", mw(0.3, 0.08, 1.0, Grade::C, s + " rows 31–32: 317 µW/mm² at 0.55 V carried to 0.9 V (×1 to ×5) over about 0.5 mm²"));
  t.set_state("core busy", mw(4.8, 1.8, 10, Grade::C, s + " row 33: ODIN's 1.78 pJ per idle cycle at 0.55 V, ×(0.9/0.55)², at 1 GHz: the clock while the engine runs"));
  t.set_state("router on", mw(0.05, 0.02, 0.2, Grade::C, "a router's leakage, declared"));
  return t;
}

inline Description reference_1() {
  Description d;
  d.name = "reference-1";
  d.summary = "A generic digital neuromorphic machine of our own: 8 × 8 cores at 1 GHz, 1,024 neurons and 32,768 synapse words per core, XY routing, a quiescent barrier.";
  d.energy = reference_table();
  return d;
}

// ---- JSON -----------------------------------------------------------------------------------------------------------------------

namespace detail_description {

inline Json num(double x) { return Json::num(x); }
inline Json str(std::string s) { return Json::string(std::move(s)); }

inline const Json& need(const Json& o, const char* key, std::string_view where) {
  const Json* v = o.get(key);
  if (!v) throw std::invalid_argument("computer_engineering::description: " + std::string(where) + " has no \"" + key + "\"");
  return *v;
}
inline double number(const Json& o, const char* key, const std::string& where) {
  const Json& v = need(o, key, where);
  if (!v.is_number()) throw std::invalid_argument("computer_engineering::description: " + where + "." + key + " is not a number (line " + std::to_string(v.line) + ")");
  return v.number;
}
inline long long integer(const Json& o, const char* key, const std::string& where) {
  const double v = number(o, key, where);
  if (std::floor(v) != v) throw std::invalid_argument("computer_engineering::description: " + where + "." + key + " is not a whole number");
  return static_cast<long long>(v);
}
inline std::string text(const Json& o, const char* key, const std::string& where) {
  const Json& v = need(o, key, where);
  if (!v.is_string()) throw std::invalid_argument("computer_engineering::description: " + where + "." + key + " is not a string");
  return v.text;
}

inline Json coefficient(const en::Coefficient& c) {
  Json j = Json::object();
  j.set("value", num(c.value));
  j.set("low", num(c.low));
  j.set("high", num(c.high));
  j.set("grade", str(std::string(en::grade_name(c.grade))));
  j.set("source", str(c.source));
  return j;
}
inline en::Coefficient coefficient(const Json& j, const std::string& where) {
  return en::Coefficient(number(j, "value", where), number(j, "low", where), number(j, "high", where), en::parse_grade(text(j, "grade", where)), text(j, "source", where));
}

}  // namespace detail_description

inline Json table_to_json(const en::Table& t) {
  using namespace detail_description;
  Json j = Json::object();
  j.set("format", str("noetarium.energy-table/1"));
  j.set("name", str(t.name));
  j.set("technology", str(t.technology));
  j.set("units", str("joules per action; watts in a state"));
  std::map<std::string, en::Coefficient> a(t.actions().begin(), t.actions().end()), s(t.states().begin(), t.states().end());
  Json actions = Json::object(), states = Json::object();
  for (const auto& [k, c] : a) actions.set(k, coefficient(c));
  for (const auto& [k, c] : s) states.set(k, coefficient(c));
  j.set("actions", actions);
  j.set("states", states);
  return j;
}

inline en::Table table_from_json(const Json& j) {
  using namespace detail_description;
  if (text(j, "format", "the table") != "noetarium.energy-table/1") throw std::invalid_argument("computer_engineering::description: not a noetarium.energy-table/1");
  en::Table t;
  t.name = text(j, "name", "the table");
  t.technology = text(j, "technology", "the table");
  for (const auto& [k, v] : need(j, "actions", "the table").members) t.set_action(k, coefficient(v, "the action \"" + k + "\""));
  for (const auto& [k, v] : need(j, "states", "the table").members) t.set_state(k, coefficient(v, "the state \"" + k + "\""));
  return t;
}

inline Json to_json(const Description& d) {
  using namespace detail_description;
  Json j = Json::object();
  j.set("format", str("noetarium.machine/1"));
  j.set("name", str(d.name));
  j.set("summary", str(d.summary));
  Json mesh = Json::object();
  mesh.set("width", num(d.width));
  mesh.set("height", num(d.height));
  j.set("mesh", mesh);
  j.set("clock_hz", num(d.clock_hz));
  Json core = Json::object();
  core.set("neurons", num(d.core.neurons));
  core.set("synapse_words", num(d.core.synapse_words));
  core.set("word_bits", num(d.core.word_bits));
  core.set("delays", num(d.core.delays));
  core.set("accumulator", str(d.core.accumulator.str()));
  core.set("weight", str(d.core.weight.str()));
  core.set("accumulate", str(d.core.accumulate == ar::Overflow::wrap ? "wrap" : "saturate"));
  Json engine = Json::object();
  engine.set("max_state", num(d.core.max_state));
  engine.set("max_params", num(d.core.max_params));
  engine.set("max_operations", num(d.core.max_operations));
  core.set("engine", engine);
  Json timing = Json::object();
  timing.set("axon_lookup", num(d.core.axon_lookup));
  timing.set("synop", num(d.core.synop));
  timing.set("update", num(d.core.update));
  timing.set("phase", num(d.core.phase));
  core.set("cycles", timing);
  j.set("core", core);
  Json router = Json::object();
  router.set("pipeline", num(d.router.pipeline));
  router.set("flit", num(d.router.flit));
  router.set("wire_ps", num(static_cast<double>(d.router.wire_ps)));
  router.set("flit_bits", num(d.router.flit_bits));
  router.set("link_mm", num(d.router.link_mm));
  router.set("routing", str(d.router.routing));
  j.set("router", router);
  Json barrier = Json::object();
  barrier.set("mode", str(d.barrier == nm::Barrier::quiescent ? "quiescent" : "periodic"));
  barrier.set("period_ps", num(static_cast<double>(d.period_ps)));
  barrier.set("control_ps", num(static_cast<double>(d.control_ps)));
  barrier.set("edge_ps", num(static_cast<double>(d.edge_ps)));
  j.set("barrier", barrier);
  j.set("energy", table_to_json(d.energy));
  return j;
}

inline Description from_json(const Json& j) {
  using namespace detail_description;
  if (text(j, "format", "the description") != "noetarium.machine/1") throw std::invalid_argument("computer_engineering::description: not a noetarium.machine/1");
  Description d;
  d.name = text(j, "name", "the description");
  if (const Json* s = j.get("summary")) d.summary = s->text;
  const Json& mesh = need(j, "mesh", "the description");
  d.width = static_cast<int>(integer(mesh, "width", "mesh"));
  d.height = static_cast<int>(integer(mesh, "height", "mesh"));
  d.clock_hz = number(j, "clock_hz", "the description");
  const Json& core = need(j, "core", "the description");
  d.core.neurons = static_cast<std::uint32_t>(integer(core, "neurons", "core"));
  d.core.synapse_words = static_cast<std::uint32_t>(integer(core, "synapse_words", "core"));
  d.core.word_bits = static_cast<int>(integer(core, "word_bits", "core"));
  d.core.delays = static_cast<int>(integer(core, "delays", "core"));
  d.core.accumulator = ar::Format::parse(text(core, "accumulator", "core"));
  d.core.weight = ar::Format::parse(text(core, "weight", "core"));
  const std::string acc = text(core, "accumulate", "core");
  if (acc != "wrap" && acc != "saturate") throw std::invalid_argument("computer_engineering::description: core.accumulate is \"wrap\" or \"saturate\"");
  d.core.accumulate = acc == "wrap" ? ar::Overflow::wrap : ar::Overflow::saturate;
  const Json& engine = need(core, "engine", "core");
  d.core.max_state = static_cast<int>(integer(engine, "max_state", "core.engine"));
  d.core.max_params = static_cast<int>(integer(engine, "max_params", "core.engine"));
  d.core.max_operations = static_cast<int>(integer(engine, "max_operations", "core.engine"));
  const Json& cycles = need(core, "cycles", "core");
  d.core.axon_lookup = static_cast<int>(integer(cycles, "axon_lookup", "core.cycles"));
  d.core.synop = static_cast<int>(integer(cycles, "synop", "core.cycles"));
  d.core.update = static_cast<int>(integer(cycles, "update", "core.cycles"));
  d.core.phase = static_cast<int>(integer(cycles, "phase", "core.cycles"));
  const Json& router = need(j, "router", "the description");
  d.router.pipeline = static_cast<int>(integer(router, "pipeline", "router"));
  d.router.flit = static_cast<int>(integer(router, "flit", "router"));
  d.router.wire_ps = integer(router, "wire_ps", "router");
  d.router.flit_bits = static_cast<int>(integer(router, "flit_bits", "router"));
  d.router.link_mm = number(router, "link_mm", "router");
  d.router.routing = text(router, "routing", "router");
  const Json& barrier = need(j, "barrier", "the description");
  const std::string mode = text(barrier, "mode", "barrier");
  if (mode != "quiescent" && mode != "periodic") throw std::invalid_argument("computer_engineering::description: barrier.mode is \"quiescent\" or \"periodic\"");
  d.barrier = mode == "quiescent" ? nm::Barrier::quiescent : nm::Barrier::periodic;
  d.period_ps = integer(barrier, "period_ps", "barrier");
  d.control_ps = integer(barrier, "control_ps", "barrier");
  d.edge_ps = integer(barrier, "edge_ps", "barrier");
  d.energy = table_from_json(need(j, "energy", "the description"));
  return d;
}

inline std::string write(const Description& d) { return symploke::jsonld::dump(to_json(d), 2) + "\n"; }
inline Description read(std::string_view text) { return from_json(symploke::jsonld::parse(text)); }

// ---- Claims ---------------------------------------------------------------------------------------------------------------------

inline std::vector<std::string> faults(const Description& d) {
  std::vector<std::string> out;
  if (d.width < 1 || d.height < 1) out.push_back("the mesh needs at least one core a side");
  if (!(d.clock_hz > 0)) out.push_back("the clock's frequency is positive");
  else if (std::fabs(1e12 / d.clock_hz - static_cast<double>(cycle_ps(d))) > 1e-6 * static_cast<double>(cycle_ps(d))) out.push_back("a cycle is not a whole number of picoseconds");
  const auto& c = d.core;
  if (c.neurons < 1 || c.synapse_words < 1 || c.word_bits < 1) out.push_back("a core holds at least one neuron and one word of at least one bit");
  if (c.delays < 2) out.push_back("a ring of at least two slots");
  if (c.weight.fraction > c.accumulator.fraction) out.push_back("the weights have more fraction bits than the accumulator");
  if (c.axon_lookup < 1 || c.synop < 0 || c.update < 0 || c.phase < 1) out.push_back("an axon lookup and an update's phase take at least a cycle");
  if (d.router.pipeline < 0 || d.router.flit < 1 || d.router.wire_ps < 1 || d.edge_ps < 1 || d.control_ps < 1) out.push_back("a flit, a wire, an edge and the control network take at least a tick");
  if (d.barrier == nm::Barrier::periodic && d.period_ps < 1) out.push_back("a periodic barrier has a period");
  try {
    if (d.width >= 1 && d.height >= 1) {
      const auto dl = ic::deadlock_free(ic::Mesh(d.width, d.height), {routing(d)});
      if (!dl.free) out.push_back("the routing function is not free of deadlock on its mesh: its channel dependency graph has a cycle");
    }
  } catch (const std::exception& e) {
    out.push_back(e.what());
  }
  en::Vocabulary v;
  (void)nm::name_actions(v);
  for (const auto& a : v.actions())
    if (!d.energy.has_action(a)) out.push_back("the table \"" + d.energy.name + "\" gives no energy for the action \"" + a + "\"");
  for (const auto& s : v.states())
    if (!d.energy.has_state(s)) out.push_back("the table \"" + d.energy.name + "\" gives no power for the state \"" + s + "\"");
  return out;
}

// Whether a deployment fits a machine: every reason it does not.
inline std::vector<std::string> misfits(const Description& d, const nm::Image& im) {
  std::vector<std::string> out;
  if (im.width != d.width || im.height != d.height) out.push_back("the image is for a " + std::to_string(im.width) + " × " + std::to_string(im.height) + " mesh, the machine " + std::to_string(d.width) + " × " + std::to_string(d.height));
  if (im.delays != d.core.delays) out.push_back("the image's ring has " + std::to_string(im.delays) + " slots, the machine's " + std::to_string(d.core.delays));
  if (!(im.accumulator == d.core.accumulator) || !(im.weight == d.core.weight) || im.accumulate != d.core.accumulate) out.push_back("the image's formats of accumulation are not the machine's");
  for (std::size_t c = 0; c < im.cores.size(); c++) {
    if (im.cores[c].neurons > d.core.neurons) out.push_back("core " + std::to_string(c) + " holds " + std::to_string(im.cores[c].neurons) + " neurons, more than " + std::to_string(d.core.neurons));
    if (im.cores[c].synapses.size() > d.core.synapse_words) out.push_back("core " + std::to_string(c) + " holds " + std::to_string(im.cores[c].synapses.size()) + " synapse words, more than " + std::to_string(d.core.synapse_words));
  }
  try {
    const auto p = nm::Program::read(im.program);
    if (static_cast<int>(p.of(nm::Role::state).size()) > d.core.max_state) out.push_back("the program keeps more state registers than the engine's " + std::to_string(d.core.max_state));
    if (static_cast<int>(p.of(nm::Role::param).size()) > d.core.max_params) out.push_back("the program reads more params than the engine's " + std::to_string(d.core.max_params));
    if (static_cast<int>(p.cost().total()) > d.core.max_operations) out.push_back("the program performs " + std::to_string(p.cost().total()) + " operations, more than the engine's " + std::to_string(d.core.max_operations));
  } catch (const std::exception& e) {
    out.push_back(e.what());
  }
  return out;
}

}  // namespace computer_engineering::description
