// Checks of computer_engineering::description: the machine as data, its claims, and a run costed on reference-1.
//
// - reference-1 is admitted: positive sizes and times, aligned formats, XY routing free of deadlock on 8 × 8, a table that prices
//   every action and state the machine counts.
// - Written as noetarium.machine/1 and read back, it is written again the same, byte for byte; its table is the fixture's
//   (tables/reference-1-28nm.json) coefficient for coefficient.
// - Refused, each by name: a table missing an action, a mesh of no width, weights finer than the accumulator, a missing key in
//   the written form, a grade that is not A, B or C.
// - Deployments that do not fit are named: too many neurons, too many synapse words, a program with too many operations, a mesh
//   of another size.
// - A network deployed on a 4 × 4 reference machine, run at L2 and costed under reference-1's table: the energy is the dot product
//   of its counts and coefficients, the parts by component add to it, its bounds hold it, and since every coefficient is of
//   grade C, all of it rests on grade C, which the account says.

#include <computer_engineering/description/machine.hpp>
#include <computer_engineering/neuromorphic/build.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <fstream>
#include <sstream>
#include <string>

namespace ds = computer_engineering::description;
namespace nm = computer_engineering::neuromorphic;
namespace en = computer_engineering::energy;

namespace {

std::string slurp(const std::string& path) {
  std::ifstream f(path);
  std::stringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

template <class F>
std::string refusal(F f) {
  try {
    f();
  } catch (const std::exception& e) {
    return e.what();
  }
  return "";
}

bool has(const std::vector<std::string>& v, const std::string& what) {
  for (const auto& x : v)
    if (x.find(what) != std::string::npos) return true;
  return false;
}

const char* lif_text = R"(
program lif_delta_q {
  state v : s8.12, r : u4;
  param alpha : u0.16, theta : s8.12, v_reset : s8.12, t_ref : u4;
  input a : s15.12;
  v <- r > 0 ? v_reset : v * alpha + a [nearest_even, saturate];
  spike <- v >= theta;
  v <- spike ? v_reset : v;
  r <- spike ? t_ref : max(r - 1, 0);
}
)";

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto ref = ds::reference_1();

  s.require("reference-1 is admitted: no fault", ds::faults(ref).empty(), ds::faults(ref).empty() ? "" : ds::faults(ref)[0]);
  {
    const std::string text = ds::write(ref);
    const auto back = ds::read(text);
    s.require("written as noetarium.machine/1 and read back, it is written again byte for byte", ds::write(back) == text);
    const std::string fixture = std::string(COMPUTER_ENGINEERING_ROOT) + "/tables/reference-1-28nm.json";
    const auto file = slurp(fixture);
    bool same = false;
    std::string why;
    try {
      same = symploke::jsonld::same(symploke::jsonld::parse(file), ds::table_to_json(ref.energy));
    } catch (const std::exception& e) {
      why = e.what();
    }
    s.require("its table is the fixture tables/reference-1-28nm.json, coefficient for coefficient", same, why);
  }
  {
    auto d1 = ref;
    en::Table t;
    t.name = "short";
    for (const auto& [k, c] : ref.energy.actions())
      if (k != "synop") t.set_action(k, c);
    for (const auto& [k, c] : ref.energy.states()) t.set_state(k, c);
    d1.energy = t;
    auto d2 = ref;
    d2.width = 0;
    auto d3 = ref;
    d3.core.weight = computer_engineering::arithmetic::Format(true, 3, 14);
    const auto missing = refusal([&] {
      auto j = ds::to_json(ref);
      j.get("core")->erase("synapse_words");
      (void)ds::from_json(j);
    });
    const auto grade = refusal([&] {
      auto j = ds::to_json(ref);
      j.get("energy")->get("actions")->get("synop")->set("grade", symploke::jsonld::Json::string("D"));
      (void)ds::from_json(j);
    });
    s.require("refused, each by name: a table without synop, a mesh of no width, weights finer than the accumulator, a missing key, a grade D",
              has(ds::faults(d1), "\"synop\"") && has(ds::faults(d2), "at least one core") && has(ds::faults(d3), "more fraction bits") &&
                  missing.find("\"synapse_words\"") != std::string::npos && grade.find("\"D\"") != std::string::npos);
  }

  // A small machine of the reference's kind, and a network on it.
  auto small = ref;
  small.name = "reference-1, 4 × 4";
  small.width = small.height = 4;
  calx::random::Stream g(20261206, 15, 0, 0);
  nm::Image base;
  base.name = "a random network";
  base.width = base.height = 4;
  base.program = lif_text;
  base.accumulator = small.core.accumulator;
  base.weight = small.core.weight;
  base.accumulate = small.core.accumulate;
  base.delays = small.core.delays;
  base.profiles = {{62334, 4096, 0, 2}};
  nm::Drive drive;
  drive.rate = 0.5;
  drive.thresholds = nm::poisson_thresholds(0.5);
  drive.weight = 800;
  base.drives = {drive};
  std::vector<nm::Placed> neurons;
  for (int i = 0; i < 400; i++) neurons.push_back(nm::Placed{i % 16, 0, {static_cast<std::int64_t>(g.below(4096)), 0}, 0});
  std::vector<nm::Connection> cs;
  for (std::uint32_t a = 0; a < 400; a++)
    for (std::uint32_t b = 0; b < 400; b++)
      if (g.uniform() < 0.04) cs.push_back(nm::Connection{a, b, static_cast<std::uint8_t>(1 + g.below(15)), a % 5 == 0 ? -1800 : 450});
  const auto im = nm::build_image(base, neurons, cs);
  {
    s.require("the network fits the 4 × 4 machine", ds::misfits(small, im).empty(), ds::misfits(small, im).empty() ? "" : ds::misfits(small, im)[0]);
    auto tight = small;
    tight.core.neurons = 20;
    tight.core.synapse_words = 100;
    tight.core.max_operations = 8;
    const auto m = ds::misfits(tight, im);
    s.require("on a machine with 20 neurons and 100 words a core and an engine of 8 operations: each is named, and so is a mesh of another size",
              has(m, "neurons, more than 20") && has(m, "synapse words, more than 100") && has(m, "operations, more than the engine's 8") && has(ds::misfits(ref, im), "mesh"));
  }
  {
    const auto run = nm::run_transactions(im, 200, ds::params(small));
    const auto a = en::account(run.ledger, run.vocabulary, small.energy);
    double dot = 0, lo = 0, hi = 0;
    for (std::size_t k = 0; k < run.vocabulary.actions().size(); k++) {
      const auto& c = small.energy.action(run.vocabulary.actions()[k]);
      dot += run.ledger.total(k) * c.value;
    }
    for (std::size_t k = 0; k < run.vocabulary.states().size(); k++) {
      const auto& c = small.energy.state(run.vocabulary.states()[k]);
      for (std::size_t comp = 0; comp < run.ledger.components(); comp++) dot += run.ledger.residence(comp, k) * c.value;
    }
    double parts = 0;
    for (const auto& e : a.by_component) parts += e.value;
    lo = a.total.low, hi = a.total.high;
    std::ostringstream what;
    what << a.total.value * 1e6 << " µJ in [" << lo * 1e6 << ", " << hi * 1e6 << "] over " << run.end * 1e-6 << " µs; " << run.spikes.size() << " spikes";
    s.require("200 steps on the 4 × 4 machine costed by reference-1's table: " + what.str(), run.complete && run.late == 0 && a.total.value > 0);
    s.check("the energy against the dot product of counts and coefficients, relative", std::fabs(a.total.value / dot - 1), 1e-12);
    s.check("the parts by component against the total, relative", std::fabs(parts / a.total.value - 1), 1e-12);
    s.require("its bounds hold it, and all of it rests on grade C, as the account says", lo <= a.total.value && a.total.value <= hi && std::fabs(a.by_grade[2] / a.total.value - 1) < 1e-12);
  }
  return s.done();
}
