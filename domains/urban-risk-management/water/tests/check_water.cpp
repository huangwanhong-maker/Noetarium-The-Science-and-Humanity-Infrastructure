#include <urban_risk_management/water/water.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace urban_risk_management::water;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
template <class F> bool overflow(F f) {
  try {
    f();
  } catch (const std::overflow_error&) {
    return true;
  }
  return false;
}

hydraulic::Network branches() {
  hydraulic::Network net;
  net.junctions = {{"A", 0, .002, {}}, {"B", 1, .001, {}}, {"C", 2, .003, {}}};
  net.reservoirs = {{"R", 40, {}}};
  net.pipes = {{"a", "R", "A", 100, .2, 130}, {"b", "R", "B", 200, .2, 130}, {"c", "R", "C", 80, .2, 130}};
  return net;
}
const std::vector<Users> users = {
    {"A", "homes", 100, .75}, {"A", "clinic", 5, .25, 9}, {"B", "homes", 400}, {"C", "hub", 0}};

void episodes(Suite& s) {
  const Model model(branches(), users);
  const auto base = model.evaluate(3600);
  s.require("no pattern gives one interval", base.periods.size() == 1 && base.periods[0].failed.empty());
  s.check("whole-system demand", base.burden.total.required_m3 - 21.6, 1e-13);
  s.check("intact pressure sufficient", base.burden.total.delivered_fraction().value() - 1, 1e-12);
  const std::vector<Outage> outages{{"a", 0, 1800}, {"b", 900, 2700}, {"a", 1200, 2100}, {"c", 3600}};
  const auto day = model.evaluate(3600, outages);
  const auto& x = day.burden.total;
  const auto& g = day.burden.by_group;
  s.require("simultaneous interval partition", day.periods.size() == 6 && day.periods[0].start_s == 0 &&
                                                   day.periods.back().end_s == 3600 && day.periods.back().failed.empty());
  s.require("overlap on same link keeps closure",
            day.periods[3].failed.size() == 2 && day.periods[3].failed.contains("a"));
  s.check("union duration of repeated outages", x.deficit_m3 - 6, 1e-12);
  s.check("volume ledger", x.required_m3 - x.delivered_m3 - x.deficit_m3, 1e-12);
  s.check("all persons counted once", x.active_person_h - 505, 1e-12);
  s.check("isolated person-hours", x.isolated_person_h - 261.25, 1e-11);
  s.check("below threshold hours", x.below_person_h - 261.25, 1e-11);
  s.check("equivalent lost person-hours", x.equivalent_person_h - 261.25, 1e-11);
  s.check("priority only modifies weighted deficit", x.weighted_deficit_m3 - 14.4, 1e-11);
  s.check("home volume across junctions", g.at("homes").deficit_m3 - 4.95, 1e-13);
  s.check("clinic allocation", g.at("clinic").deficit_m3 - 1.05, 1e-12);
  s.check("clinic person-hours", g.at("clinic").isolated_person_h - 5 * 2100. / 3600., 1e-12);
  s.require("facility is independent of population", g.at("hub").delivered_m3 > 10 && g.at("hub").active_person_h == 0);
  s.check("adjacent windows add",
          model.evaluate(1437, outages).burden.total.deficit_m3 +
              model.evaluate(3600, outages, 1437).burden.total.deficit_m3 - x.deficit_m3,
          1e-12);
  s.require("isolation has no pressure reading",
            !day.periods[0].junctions[0].pressure_m && day.periods[0].junctions[1].pressure_m.has_value());

  auto n = branches();
  n.patterns["1"] = {1, 0, 2};
  n.pattern_step = 1800;
  const Model patterned(n, users);
  const auto pattern = patterned.evaluate(7200, {{"a", 900, 4500}});
  s.require("outages split at demand steps", pattern.periods.size() == 6 && pattern.periods[2].start_s == 1800);
  s.check("pattern cycles over window", pattern.burden.total.required_m3 - 43.2, 1e-11);
  s.check("exclude periods without demand", pattern.burden.total.active_person_h - 757.5, 1e-11);
  s.require("no-demand service fraction absent", !pattern.periods[2].burden.total.delivered_fraction());
  s.check("deficit respects changing demand", pattern.burden.total.deficit_m3 - 5.4, 1e-12);
  s.check("absolute pattern phase", patterned.evaluate(4500, {{"a"}}, 3800).burden.total.deficit_m3 - 2.8, 1e-12);

  n.reservoirs[0].pattern = "fall";
  n.patterns["fall"] = {.2, 1., 1.};
  const auto low = Model(n, users).evaluate(1800);
  s.require("connected low pressure loses service", low.burden.total.isolated_person_h == 0 &&
                                                        low.burden.total.below_person_h > 250 &&
                                                        low.burden.total.delivered_fraction().value() < .7);
  s.require("pressure deficit fractional, below threshold binary",
            low.burden.total.equivalent_person_h > 0 &&
                low.burden.total.equivalent_person_h < low.burden.total.below_person_h);

  n = branches();
  n.junctions[1].elevation = 15;
  n.pipes[1].from = "A";
  const auto split = Model(n, users).evaluate(3600, {{"a"}});
  const auto& nodes = split.periods.front().junctions;
  s.require("isolated island cannot supply itself downhill",
            nodes[0].delivered_m3_s == 0 && nodes[1].delivered_m3_s == 0 && !nodes[0].pressure_m && !nodes[1].pressure_m);
  n.pipes[1].check_valve = true;
  std::swap(n.pipes[1].from, n.pipes[1].to);
  s.check("one-way valve is directional", Model(n, users).evaluate(3600).burden.total.isolated_person_h - 400, 1e-10);
  n = branches();
  n.pipes.pop_back();
  n.pumps.push_back({"boost", "R", "C", {{.01, 8}}, 0, true, {}});
  const Model pump(n, users);
  s.require("fixed-speed pump operates", pump.evaluate(3600).periods.front().junctions[2].pressure_m.value() > 40);
  s.check("common pump outage", pump.evaluate(3600, {{"boost"}}).burden.total.deficit_m3 - 10.8, 1e-12);
}

void scheduling(Suite& s) {
  const Model model(branches(), users);
  const std::vector<Repair> tasks{{"a", 900}, {"b", 900}, {"c", 450}};
  const auto series = restore(model, 3600, tasks);
  s.require("single crew timeline", series.work.size() == 3 && series.work[0].start_s == 0 &&
                                        series.work[1].completed_s == 1800 && series.finished_s == 2250 &&
                                        !series.unfinished);
  s.check("single crew volume", series.service.burden.total.deficit_m3 - (1.8 + 1.8 + 6.75), 1e-12);
  const auto pair = restore(model, 3600, tasks, 2);
  s.require("parallel start and tie handling", pair.work[1].crew == 1 && pair.work[1].start_s == 0 &&
                                                   pair.work[2].crew == 0 && pair.work[2].start_s == 900 &&
                                                   pair.finished_s == 1350);
  s.check("parallel deficit volume", pair.service.burden.total.deficit_m3 - (1.8 + .9 + 4.05), 1e-12);
  const auto censor = restore(model, 900, tasks, 2);
  s.require("repair at horizon completed but no subsequent service observed",
            censor.unfinished == 1 && censor.finished_s == 1350 && censor.service.periods.size() == 1 &&
                censor.service.burden.total.delivered_m3 == 0);
  const auto gated = restore(model, 3600, {{"b", 250, {"a"}}, {"a", 600, {}, 300}, {"c", 900}}, 2);
  s.require("availability, precedence, waiting", gated.work[0].link == "c" && gated.work[1].start_s == 300 &&
                                                     gated.work[2].link == "b" && gated.work[2].start_s == 900 &&
                                                     gated.finished_s == 1150);
  const auto intact = restore(model, 3600, {}, 2);
  s.require("no tasks keeps baseline",
            intact.work.empty() && intact.finished_s == 0 && intact.service.burden.total.deficit_m3 == 0);
  const auto volume = optimal_order(model, 3600, tasks);
  const auto people = optimal_order(model, 3600, tasks, Goal::equivalent_hours);
  const auto below = optimal_order(model, 3600, tasks, Goal::below_hours);
  const auto priority = optimal_order(model, 3600, {{"a", 900}, {"b", 900}, {"c", 900}}, Goal::weighted_volume);
  s.require("volume ordering follows flow per work time", volume.work[0].link == "c" && volume.work[1].link == "a");
  s.require("person-hours objective changes repair order", people.work[0].link == "b" && people.work[1].link == "a");
  s.require("threshold objective", below.work[0].link == "b");
  s.require("weighted priority can advance clinic", priority.work[0].link == "a");
  s.require("different objectives trade off",
            people.service.burden.total.equivalent_person_h < volume.service.burden.total.equivalent_person_h &&
                people.service.burden.total.deficit_m3 > volume.service.burden.total.deficit_m3);
  const auto dependency = optimal_order(model, 3600, {{"a", 100, {"b"}}, {"b", 300}, {"c", 200, {"a"}}});
  s.require("optimal order respects prerequisites",
            dependency.work.front().link == "b" && dependency.work.back().link == "c");
  const auto truncated = optimal_order(model, 100, tasks);
  s.require("horizon before first restoration", truncated.unfinished == 3 && truncated.work.front().link == "a");
  auto n = branches();
  n.junctions[1].pattern = "am";
  n.patterns["am"] = {4, .1, .1};
  n.pattern_step = 900;
  const Model peak(n, users);
  const auto best = optimal_order(peak, 2500, {{"a", 450}, {"b", 450}});
  s.require("subset optimization tracks demand phase", best.work.front().link == "b");
}

void risk(Suite& s) {
  hydraulic::Network n;
  n.junctions = {{"A", 1, .002, {}}};
  n.reservoirs = {{"R", 35, {}}};
  n.pipes = {{"left", "R", "A", 100, .3, 120}, {"right", "R", "A", 100, .3, 120}};
  const Model twin(n, {{"A", "district", 1000}});
  const std::vector<Repair> links{{"left", 600}, {"right", 1200}};
  const std::vector<Event> common{{"fine", .6, {}}, {"joint", .4, {"left", "right"}}};
  const auto r = assess(twin, 3600, links, common);
  s.check("joint outage risk", r.importance.expected - 2.88, 1e-12);
  s.check("counterfactual hardening prevents entire deficit", r.importance.components[0].risk - 2.88, 1e-12);
  s.check("forcing a single additional outage here changes nothing", r.importance.components[0].criticality, 1e-12);
  s.check("scenario-specific group burden", r.scenarios[1].by_group.at("district").isolated_person_h - 1000, 1e-12);
  s.check("expectation over groups", r.expected.by_group.at("district").equivalent_person_h - 400, 1e-12);
  s.require("memoized hydraulic trajectories", r.unique_states == 4 && r.unique_states < r.importance.evaluations);
  const std::vector<Event> separate{{"a", .4, {"left"}}, {"b", .4, {"right"}}, {"fine", .2, {}}};
  const auto d = assess(twin, 3600, links, separate);
  s.check("same marginal probabilities with exclusive outages", d.importance.expected, 1e-12);
  s.check("forcing outage reveals redundancy", d.importance.components[0].criticality - 2.88, 1e-12);
  s.check("scenario-specific failure penalty", d.importance.components[0].by_scenario[1] - 7.2, 1e-12);
  const auto crew = assess(twin, 3600, links, common, 1);
  s.check("restoration changes expected burden", crew.expected.total.deficit_m3 - .48, 1e-12);
  s.check("restoration-aware hardening", crew.importance.components[0].risk - .48, 1e-12);
  const auto hours = assess(twin, 3600, links, common, 1, Goal::equivalent_hours);
  s.check("risk in person-hours", hours.importance.expected - 400. / 6, 1e-11);
  const auto ready = assess(twin, 3600, {{"left", 600, {"right"}}, {"right", 1200}}, common, 1);
  s.check("prerequisite removes delay when already intact", ready.importance.components[1].hardened, 1e-12);
  s.check("dependent link restoration", ready.importance.expected - .96, 1e-12);
  const auto branches_risk =
      assess(Model(branches(), users), 3600, {{"a", 100}, {"b", 100}}, {{"event", 1, {"b", "a"}}}, 1);
  s.check("hardening releases a crew earlier", branches_risk.importance.components[0].risk - .3, 1e-12);
  s.require("ranking in component order",
            branches_risk.links.at(branches_risk.importance.ranked(&rc::Importance::risk).front()) == "a");
}

void external(Suite& s) {
  // EPANET 2.2 via WNTR 1.5.0. Regenerate with water_reference.py.
  hydraulic::Network net;
  net.junctions = {{"A", 3, .012, {}}, {"B", 4, .018, {}}, {"C", 2, .008, {}}};
  net.reservoirs = {{"R", 27, {}}};
  net.pipes = {{"trunk", "R", "A", 720, .18, 125},
               {"east", "A", "B", 450, .14, 125},
               {"north", "A", "C", 520, .14, 125},
               {"tie", "C", "B", 350, .125, 125},
               {"backup", "R", "C", 980, .16, 125}};
  const Model model(net, {{"A", "a", 700}, {"B", "b", 1200}, {"C", "c", 400}}, {2, 26, .9});
  const std::vector<Repair> tasks{{"east", 900}, {"backup", 2100}, {"north", 1450}};
  struct Row {
    double flow[3], pressure[3];
  };
  const Row expected[]{
      {{0.010647138580679893, 0.014994973316788673, 0.007273686584085226},
       {20.89358901977539, 18.65549659729004, 21.839942932128906}},
      {{0.010824098251760006, 0.013392196968197823, 0.00719992583617568},
       {21.52684783935547, 15.285253524780273, 21.439594268798828}},
      {{0.009748132899403572, 0.01319174375385046, 0.006347440183162689},
       {17.83768081665039, 14.890524864196777, 17.108745574951172}},
      {{0.01007431373000145, 0.010486424900591373, 0.005839315243065357},
       {18.91529655456543, 10.145563125610352, 14.786600112915039}},
      {{0.010695083066821098, 0.014975474216043949, 0.007223028689622879},
       {21.064130783081055, 18.612205505371094, 21.564552307128906}},
      {{0.011213910765945911, 0.012171074748039246, 0.006623825058341026},
       {22.958629608154297, 12.972965240478516, 18.453144073486328}},
      {{0.009960805997252464, 0.011904248967766762, 0.005579995922744274},
       {18.53627586364746, 12.497119903564453, 13.676133155822754}},
      {{0.011213909834623337, -1.858070919347199e-09, 6.402667196425682e-08},
       {22.958627700805664, 3.051757957450718e-08, 2.0}},

  };
  double max_pressure = 0, max_flow = 0;
  for (int mask = 0; mask < 8; ++mask) {
    std::vector<Outage> outages;
    for (int i = 0; i < 3; ++i)
      if (mask & (1 << i)) outages.push_back({tasks[i].link});
    const auto t = model.evaluate(3600, outages);
    const auto& result = t.periods[0].junctions;
    for (int j = 0; j < 3; ++j) {
      max_flow = std::max(max_flow, std::abs(result[j].delivered_m3_s - expected[mask].flow[j]));
      if (result[j].pressure_m)
        max_pressure = std::max(max_pressure, std::abs(result[j].pressure_m.value() - expected[mask].pressure[j]));
    }
  }
  s.check("EPANET pressure in supplied junctions, m", max_pressure, 2e-4);
  s.check("EPANET maximum delivery discrepancy, m3/s", max_flow, 1e-7);
  const auto best = optimal_order(model, 4450, tasks);
  s.require("EPANET exhaustive optimum", best.work[0].link == "east" && best.work[1].link == "backup");
  s.check("EPANET integrated deficit", best.service.burden.total.deficit_m3 - 53.67711867268721, .001);
  s.check("EPANET equivalent person-hours", best.service.burden.total.equivalent_person_h - 916.0136865676418, .02);
  s.require("undisturbed service can still have a deficit",
            assess(model, 4450, tasks, {{"baseline", 1, {}}}).baseline.total.deficit_m3 > 20);
  const double deficits[]{53.67711867268721, 57.70873605336586, 70.84702961802773,
                          73.76328451283567, 67.57632675255716, 69.1250285101223};
  std::array<int, 3> permutation{0, 1, 2};
  double max_error = 0;
  std::size_t k = 0;
  do {
    std::vector<Repair> order;
    for (int i : permutation)
      order.push_back(tasks[i]);
    const auto r = restore(model, 4450, order);
    max_error = std::max(max_error, std::abs(r.service.burden.total.deficit_m3 - deficits[k++]));
  } while (std::next_permutation(permutation.begin(), permutation.end()));
  s.check("all six EPANET restoration orders", max_error, .001);
}
void interruption_checks(Suite& s) {
  auto n = branches();
  const Model model(n, users);
  const auto day =
      model.evaluate(3600, {{"a", 0, 500}, {"a", 500, 1200}, {"b", 400, 900}, {"a", 1400, 1600}, {"a", 3400, 3600}});
  const auto spans = day.interruptions("A", .95);
  s.require("continuous episode spans other events",
            spans.size() == 3 && spans.front().start_s == 0 && spans.front().end_s == 1200);
  s.require("censor initial observed interval", spans.front().left_censored && !spans.front().right_censored);
  s.require("fully observed short interruption",
            !spans[1].left_censored && !spans[1].right_censored && spans[1].end_s - spans[1].start_s == 200);
  s.require("closure ending at horizon is right-censored", !spans.back().left_censored && spans.back().right_censored);
  s.require("unaffected demand junction", day.interruptions("C", .7).empty());
  n.patterns["1"] = {1, 0, 1};
  n.pattern_step = 1200;
  const auto missing = Model(n, users).evaluate(3600, {{"a", 100, 3000}}).interruptions("A", .9);
  s.require("no-demand gap censors on both sides",
            missing.size() == 2 && missing[0].right_censored && missing[1].left_censored && !missing[1].right_censored);
  s.require("unknown episode location", rejects([&] { day.interruptions("absent", .8); }));
  s.require("invalid episode threshold", rejects([&] { day.interruptions("B", 0); }));
}

void misuse(Suite& s) {
  const auto net = branches();
  const Model model(net, users);
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto bad_net = [&](auto edit) {
    auto n = net;
    edit(n);
    return rejects([&] { Model m(n, users); });
  };
  const auto bad_users = [&](auto edit) {
    auto v = users;
    edit(v);
    return rejects([&] { Model m(net, v); });
  };
  s.require("tank inventory needs a stateful model", bad_net([](auto& n) { n.tanks.resize(1); }));
  s.require("controls require explicit operation model", bad_net([](auto& n) { n.controls.resize(1); }));
  s.require("unknown pump curve", bad_net([](auto& n) { n.pumps.push_back({"q", "R", "A", {}, 1, true, {}}); }));
  s.require("duplicate node name", bad_net([](auto& n) { n.reservoirs.front().id = "A"; }));
  s.require("duplicate link name", bad_net([](auto& n) { n.pipes[1].id = "a"; }));
  s.require("unknown endpoint", bad_net([](auto& n) { n.pipes[0].from = "?"; }));
  s.require("missing source", bad_net([](auto& n) { n.reservoirs.clear(); }));
  s.require("impossible diameter", bad_net([](auto& n) { n.pipes[0].diameter = 0; }));
  s.require("nonfinite elevation", bad_net([&](auto& n) { n.junctions[0].elevation = nan; }));
  s.require("negative consumption", bad_net([](auto& n) { n.junctions[0].demand = -1; }));
  s.require("missing demand pattern", bad_net([](auto& n) { n.junctions[0].pattern = "absent"; }));
  s.require("empty pattern", bad_net([](auto& n) { n.patterns["p"] = {}; }));
  s.require("fractional pattern step", bad_net([](auto& n) {
              n.patterns["p"] = {1};
              n.pattern_step = .5;
            }));
  s.require("negative people", bad_users([](auto& v) { v[0].people = -1; }));
  s.require("invalid priority", bad_users([&](auto& v) { v[0].priority = nan; }));
  s.require("duplicate assignment", bad_users([](auto& v) { v[1].group = v[0].group; }));
  s.require("missing demand allocation", bad_users([](auto& v) { v.pop_back(); }));
  s.require("excess allocation", bad_users([](auto& v) { v[1].demand_share = .75; }));
  s.require("invalid threshold", rejects([&] { Model m(net, users, {0, 20, nan}); }));
  s.require("zero pressure range", rejects([&] { Model m(net, users, {5, 5, .9}); }));
  s.require("nonpositive horizon", rejects([&] { model.evaluate(0); }));
  s.require("invalid outage", rejects([&] { model.evaluate(100, {{"a", 40, 10}}); }));
  s.require("unknown outage", rejects([&] { model.evaluate(100, {{"d"}}); }));
  auto closed = net;
  closed.pipes[0].open = false;
  s.require("normally closed link", rejects([&] { Model(closed, users).evaluate(100, {{"a"}}); }));
  s.require("empty workforce", rejects([&] { restore(model, 100, {{"a", 1}}, 0); }));
  s.require("duplicate task", rejects([&] { restore(model, 100, {{"a", 1}, {"a", 2}}); }));
  s.require("nonpositive duration", rejects([&] { restore(model, 100, {{"a", 0}}); }));
  s.require("unknown predecessor", rejects([&] { restore(model, 100, {{"a", 1, {"b"}}}); }));
  s.require("cyclic tasks", rejects([&] { restore(model, 100, {{"a", 1, {"b"}}, {"b", 2, {"a"}}}); }));
  s.require("duration overflow",
            overflow([&] { restore(model, 100, {{"a", 1, {}, std::numeric_limits<Seconds>::max()}}); }));
  s.require("exact algorithm requires zero release", rejects([&] { optimal_order(model, 100, {{"a", 1, {}, 1}}); }));
  s.require("subset budget", rejects([&] { optimal_order(model, 100, {{"a", 1}, {"b", 1}}, Goal::volume, 3); }));
  const std::vector<Repair> jobs{{"a", 1}};
  s.require("event probabilities sum to one", rejects([&] { assess(model, 100, jobs, {{"one", .9, {"a"}}}); }));
  s.require("probability finite", rejects([&] { assess(model, 100, jobs, {{"one", nan, {"a"}}}); }));
  s.require("failure outside component list", rejects([&] { assess(model, 100, jobs, {{"one", 1, {"c"}}}); }));
  s.require("duplicate failure", rejects([&] { assess(model, 100, jobs, {{"one", 1, {"a", "a"}}}); }));
}
} // namespace
int main() {
  Suite s;
  episodes(s);
  scheduling(s);
  risk(s);
  external(s);
  interruption_checks(s);
  misuse(s);
  return s.done();
}
