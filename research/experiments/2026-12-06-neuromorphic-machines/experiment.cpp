// The experiment of 2026-12-06 (ADR 0216, proposed): Brunel's network of 2,500 neurons deployed on the reference machine
// reference-1 (8 × 8 cores), run at the level of transactions with its energy, packed into as few cores as hold it and spread
// over all of them, as fast as the barrier allows and in biological real time.
//
//   experiment <results directory>
//
// Writes, for each deployment (packed, spread): the mapping; each step's duration, the core that finished it and its spikes;
// each action's count and energy with its interval; each core's neurons, spikes, energy and busy share; and over both, the
// statistics against the network's meaning (snn) over realisations, the coefficients that make the energy's interval wide, and a
// summary of every number the record quotes (summary.tsv). Deterministic: the network, the machine's generator and snn's streams
// are each seeded.

#include <neuromorphic_computing/deployment/deploy.hpp>
#include <neuromorphic_computing/networks/reference.hpp>

#include <computer_engineering/neuromorphic/core.hpp>
#include <computer_engineering/neuromorphic/machine.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <string>
#include <vector>

namespace nw = neuromorphic_computing::networks;
namespace dp = neuromorphic_computing::deployment;
namespace ds = computer_engineering::description;
namespace nm = computer_engineering::neuromorphic;
namespace en = computer_engineering::energy;
namespace fs = std::filesystem;

namespace {

double seconds_since(std::chrono::steady_clock::time_point t) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }

struct Summary {
  std::ofstream out;
  explicit Summary(const fs::path& p) : out(p) { out << "case\tquantity\tvalue\tunit\n"; }
  void put(const std::string& c, const std::string& q, double v, const std::string& unit = "") {
    out << c << '\t' << q << '\t' << std::setprecision(10) << v << '\t' << unit << '\n';
    std::printf("%-8s %-46s %.6g %s\n", c.c_str(), q.c_str(), v, unit.c_str());
  }
};

bool same_ledger(const en::Ledger& a, const en::Ledger& b) {
  if (a.components() != b.components() || a.actions() != b.actions() || a.states() != b.states()) return false;
  for (std::size_t c = 0; c < a.components(); c++) {
    for (std::size_t k = 0; k < a.actions(); k++)
      if (a.count(c, k) != b.count(c, k)) return false;
    for (std::size_t s = 0; s < a.states(); s++)
      if (a.residence(c, s) != b.residence(c, s)) return false;
  }
  return true;
}

double quantile(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const double i = q * static_cast<double>(v.size() - 1);
  const auto lo = static_cast<std::size_t>(std::floor(i)), hi = static_cast<std::size_t>(std::ceil(i));
  return v[lo] + (v[hi] - v[lo]) * (i - static_cast<double>(lo));
}

std::pair<double, double> welch(const std::vector<double>& x, const std::vector<double>& y) {
  auto mv = [](const std::vector<double>& z) {
    double m = std::accumulate(z.begin(), z.end(), 0.0) / static_cast<double>(z.size()), v = 0;
    for (double a : z) v += (a - m) * (a - m);
    return std::pair{m, v / static_cast<double>(z.size() - 1)};
  };
  const auto [mx, vx] = mv(x);
  const auto [my, vy] = mv(y);
  return {my - mx, (my - mx) / std::sqrt(vx / static_cast<double>(x.size()) + vy / static_cast<double>(y.size()))};
}

// Step durations from the ticks: step t ran from its tick to the next, the last to the end.
std::vector<double> durations(const nm::Run& r) {
  std::vector<double> d;
  for (std::size_t t = 0; t + 1 < r.ticks.size(); t++) d.push_back(static_cast<double>(r.ticks[t + 1] - r.ticks[t]));
  if (!r.ticks.empty()) d.push_back(static_cast<double>(r.end - r.ticks.back()));
  return d;
}

}  // namespace

int main(int argc, char** argv) {
  const fs::path dir = argc > 1 ? fs::path(argv[1]) : fs::path("results");
  fs::create_directories(dir);
  Summary sum(dir / "summary.tsv");

  const auto machine = ds::reference_1();
  const auto params = ds::params(machine);
  nw::BrunelParams b;
  b.scale = 0.2;
  b.scale_weights = true;  // J = 0.5 mV, C_E J as in Brunel's network of 12,500: the irregular regime
  const auto net = nw::brunel(b);
  const std::size_t N = net.neurons();
  const std::uint32_t steps = 2000;  // 200 ms at dt = 0.1 ms
  const double dt = net.dt;
  const std::size_t cores = static_cast<std::size_t>(machine.width * machine.height);
  sum.put("network", "neurons", static_cast<double>(N));
  sum.put("network", "synapses", static_cast<double>(net.synapses.size()));
  sum.put("network", "J", net.populations[0].drive_weight * 1e3, "mV");
  sum.put("network", "steps", steps);
  sum.put("network", "dt", dt * 1e3, "ms");

  struct Case {
    std::string name;
    dp::MapOptions options;
  };
  const double share = std::ceil(static_cast<double>(N) / static_cast<double>(cores)) + 2;  // 42 neurons a core
  std::vector<Case> cases{{"packed", {}}, {"spread", {}}};
  cases[1].options.capacity = {share, share * 250};  // every neuron has 250 synapses in

  std::vector<std::pair<std::string, en::Account>> realtime_accounts;
  for (auto& cs : cases) {
    const std::string& c = cs.name;
    auto t0 = std::chrono::steady_clock::now();
    const auto dep = dp::deploy(net, machine, cs.options);
    sum.put(c, "mapping seconds", seconds_since(t0), "s");
    const auto& m = dep.mapping;
    std::vector<std::size_t> neurons(cores, 0);
    for (std::size_t i = 0; i < N; i++) neurons[static_cast<std::size_t>(m.location[m.part[i]])]++;
    const auto used = static_cast<double>(std::count_if(neurons.begin(), neurons.end(), [](std::size_t n) { return n > 0; }));
    sum.put(c, "cores holding neurons", used);
    sum.put(c, "most neurons on a core", static_cast<double>(*std::max_element(neurons.begin(), neurons.end())));
    sum.put(c, "connectivity sum (lambda - 1)", m.connectivity);
    sum.put(c, "unicast links per spike of every neuron", m.unicast_links);
    sum.put(c, "XY tree links per spike of every neuron", m.tree_links);
    sum.put(c, "QAP cost", m.qap_cost);
    sum.put(c, "QAP Gilmore-Lawler bound", m.qap_bound);

    t0 = std::chrono::steady_clock::now();
    const auto l1 = nm::run_functional(dep.image, steps);
    sum.put(c, "L1 seconds", seconds_since(t0), "s");
    t0 = std::chrono::steady_clock::now();
    const auto l2 = nm::run_transactions(dep.image, steps, params);
    sum.put(c, "L2 seconds, one thread", seconds_since(t0), "s");
    t0 = std::chrono::steady_clock::now();
    const auto l2p = nm::run_transactions(dep.image, steps, params, nm::partition_by_rows(dep.image, 4), 4);
    sum.put(c, "L2 seconds, four processes on four threads", seconds_since(t0), "s");
    sum.put(c, "L1 = L2 spike for spike", l1.spikes == l2.spikes ? 1 : 0);
    sum.put(c, "every core's count of every action, L1 = L2", [&] {
      for (std::size_t comp = 0; comp < l1.ledger.components(); comp++)
        for (std::size_t k = 0; k < l1.ledger.actions(); k++) {
          // every core's count of every action of a core (L1 has no routers and no barrier)
          if (comp >= l2.routers_from) continue;
          const auto& name = l1.vocabulary.actions()[k];
          if (name == "barrier message" || name == "router flit" || name == "link bit-mm") continue;
          if (l1.ledger.count(comp, k) != l2.ledger.count(comp, k)) return 0;
        }
      return 1;
    }());
    sum.put(c, "L2 partitioned = L2 (spikes, ticks, end, ledger)", l2.spikes == l2p.spikes && l2.ticks == l2p.ticks && l2.end == l2p.end && same_ledger(l2.ledger, l2p.ledger) ? 1 : 0);
    sum.put(c, "L2 events", static_cast<double>(l2.events));
    sum.put(c, "L2 windows, partitioned", static_cast<double>(l2p.windows));
    sum.put(c, "late deliveries", static_cast<double>(l2.late));
    sum.put(c, "saturations", static_cast<double>(l2.program_overflows + l2.accumulator_overflows));
    sum.put(c, "spikes", static_cast<double>(l2.spikes.size()));
    sum.put(c, "mean rate", static_cast<double>(l2.spikes.size()) / static_cast<double>(N) / (steps * dt), "Hz");
    const double synops = l2.ledger.total(l2.actions.synop);
    sum.put(c, "synaptic events", synops);

    // Steps.
    const auto d = durations(l2);
    std::vector<std::size_t> spikes_in(steps, 0);
    for (const auto& [t, k] : l2.spikes) spikes_in[t]++;
    {
      std::ofstream f(dir / ("steps-" + c + ".tsv"));
      f << "step\tduration_ns\tcritical_core\tspikes\n";
      for (std::uint32_t t = 0; t < steps; t++) f << t << '\t' << d[t] * params.seconds_per_tick * 1e9 << '\t' << l2.critical[t] << '\t' << spikes_in[t] << '\n';
    }
    const double tick_ns = params.seconds_per_tick * 1e9;
    sum.put(c, "step time, mean", std::accumulate(d.begin(), d.end(), 0.0) / static_cast<double>(d.size()) * tick_ns, "ns");
    sum.put(c, "step time, median", quantile(d, 0.5) * tick_ns, "ns");
    sum.put(c, "step time, 99th percentile", quantile(d, 0.99) * tick_ns, "ns");
    sum.put(c, "step time, longest", *std::max_element(d.begin(), d.end()) * tick_ns, "ns");
    const double run_s = static_cast<double>(l2.end) * params.seconds_per_tick;
    sum.put(c, "machine time for 200 ms of network", run_s * 1e3, "ms");
    sum.put(c, "speed against biological real time", steps * dt / run_s);
    {
      std::map<int, std::size_t> crit;
      for (int k : l2.critical) crit[k]++;
      std::size_t top = 0;
      for (const auto& [k, n] : crit) top = std::max(top, n);
      sum.put(c, "distinct cores that finished a step last", static_cast<double>(crit.size()));
      sum.put(c, "share of steps finished last by the most frequent core", static_cast<double>(top) / steps);
    }

    // Energy, as fast as the barrier allows.
    const auto a = en::account(l2.ledger, l2.vocabulary, machine.energy);
    auto put_energy = [&](const std::string& c2, const en::Account& acc, double ops) {
      sum.put(c2, "energy", acc.total.value * 1e6, "uJ");
      sum.put(c2, "energy, low", acc.total.low * 1e6, "uJ");
      sum.put(c2, "energy, high", acc.total.high * 1e6, "uJ");
      sum.put(c2, "energy of actions", acc.dynamic.value * 1e6, "uJ");
      sum.put(c2, "energy of residence in power states", acc.leakage.value * 1e6, "uJ");
      sum.put(c2, "share resting on grade C", acc.by_grade[2] / acc.total.value);
      sum.put(c2, "energy per synaptic event, all of it", acc.total.value / ops * 1e12, "pJ");
      sum.put(c2, "energy per synaptic event, actions only", acc.dynamic.value / ops * 1e12, "pJ");
      sum.put(c2, "mean power", acc.total.value / (steps * dt) * 1e3, "mW over 200 ms of network");
    };
    put_energy(c, a, synops);
    {
      std::vector<std::size_t> kind(l2.ledger.components());
      for (std::size_t comp = 0; comp < kind.size(); comp++) kind[comp] = comp < l2.routers_from ? 0 : comp < l2.controller ? 1 : 2;
      const auto k3 = en::pushforward(a.by_component, kind, 3);
      sum.put(c, "energy of cores", k3[0].value * 1e6, "uJ");
      sum.put(c, "energy of routers and links", k3[1].value * 1e6, "uJ");
      sum.put(c, "energy of the controller", k3[2].value * 1e6, "uJ");
    }
    {
      std::ofstream f(dir / ("actions-" + c + ".tsv"));
      f << "action\tcount\tjoules\tlow\thigh\tgrade\n";
      const auto& names = l2.vocabulary.actions();
      for (std::size_t k = 0; k < names.size(); k++) {
        const auto& co = machine.energy.action(names[k]);
        f << names[k] << '\t' << l2.ledger.total(k) << '\t' << a.by_action[k].value << '\t' << a.by_action[k].low << '\t' << a.by_action[k].high << '\t' << en::grade_name(co.grade) << '\n';
      }
      const auto& states = l2.vocabulary.states();
      for (std::size_t s = 0; s < states.size(); s++) {
        double tau = 0;
        for (std::size_t comp = 0; comp < l2.ledger.components(); comp++) tau += l2.ledger.residence(comp, s);
        f << states[s] << " (residence, s)\t" << tau << '\t' << a.by_state[s].value << '\t' << a.by_state[s].low << '\t' << a.by_state[s].high << '\t'
          << en::grade_name(machine.energy.state(states[s]).grade) << '\n';
      }
    }
    {
      std::vector<std::size_t> spikes_of(cores, 0);
      for (const auto& [t, k] : l2.spikes) spikes_of[static_cast<std::size_t>(m.location[m.part[k]])]++;
      const auto mesh = dep.image.mesh();
      const auto busy = l2.vocabulary.find_state("core busy"), on = l2.vocabulary.find_state("core on");
      std::ofstream f(dir / ("cores-" + c + ".tsv"));
      f << "core\tx\ty\tneurons\tspikes\tcore_joules\trouter_joules\tbusy_share\n";
      for (std::size_t q = 0; q < cores; q++)
        f << q << '\t' << mesh.x(static_cast<int>(q)) << '\t' << mesh.y(static_cast<int>(q)) << '\t' << neurons[q] << '\t' << spikes_of[q] << '\t' << a.by_component[q].value << '\t'
          << a.by_component[l2.routers_from + q].value << '\t' << l2.ledger.residence(q, busy) / l2.ledger.residence(q, on) << '\n';
    }

    // Biological real time: a tick every 0.1 ms. The work is the same; the machine idles between steps, powered.
    auto rt = params;
    rt.barrier = nm::Barrier::periodic;
    rt.period = static_cast<std::int64_t>(std::llround(dt / params.seconds_per_tick));
    const auto l2r = nm::run_transactions(dep.image, steps, rt);
    sum.put(c + "-rt", "spikes as at L1", l2r.spikes == l1.spikes ? 1 : 0);
    sum.put(c + "-rt", "late deliveries", static_cast<double>(l2r.late));
    const auto ar = en::account(l2r.ledger, l2r.vocabulary, machine.energy);
    put_energy(c + "-rt", ar, l2r.ledger.total(l2r.actions.synop));
    {
      // Linearity: the static energy of cores that hold no neuron, if they were gated off.
      const auto on = l2r.vocabulary.find_state("core on");
      const auto& p = machine.energy.state("core on");
      double gated = 0;
      for (std::size_t q = 0; q < cores; q++)
        if (neurons[q] == 0) gated += l2r.ledger.residence(q, on) * p.value;
      sum.put(c + "-rt", "energy with cores holding no neuron gated off", (ar.total.value - gated) * 1e6, "uJ");
    }
    realtime_accounts.emplace_back(c, ar);

    // Periodic ticks faster than the slowest step: what is lost.
    auto fast = params;
    fast.barrier = nm::Barrier::periodic;
    fast.period = static_cast<std::int64_t>(std::llround(quantile(d, 0.5)));
    const auto l2f = nm::run_transactions(dep.image, steps, fast);
    sum.put(c + "-fast", "period (the median step)", static_cast<double>(fast.period) * tick_ns, "ns");
    sum.put(c + "-fast", "late deliveries, weights lost", static_cast<double>(l2f.late));
    sum.put(c + "-fast", "updates begun before the last step's deliveries were in", static_cast<double>(l2f.lagging));
    sum.put(c + "-fast", "spikes", static_cast<double>(l2f.spikes.size()));
    sum.put(c + "-fast", "mean rate", static_cast<double>(l2f.spikes.size()) / static_cast<double>(N) / (steps * dt), "Hz");

    if (c == "packed") {
      // Which coefficients make the real-time energy's interval wide: each one's Σ n (high − low).
      const auto& acc = ar;
      std::vector<std::pair<double, std::string>> w;
      const auto& names = l2r.vocabulary.actions();
      for (std::size_t k = 0; k < names.size(); k++) w.emplace_back(acc.by_action[k].high - acc.by_action[k].low, names[k]);
      const auto& states = l2r.vocabulary.states();
      for (std::size_t s = 0; s < states.size(); s++) w.emplace_back(acc.by_state[s].high - acc.by_state[s].low, states[s] + " (power)");
      std::sort(w.rbegin(), w.rend());
      std::ofstream f(dir / "width.tsv");
      f << "coefficient\twidth_joules\tshare\n";
      const double total = acc.total.high - acc.total.low;
      for (const auto& [v, n] : w) f << n << '\t' << v << '\t' << v / total << '\n';
      sum.put(c + "-rt", "share of the interval's width from its widest coefficient", w[0].second.empty() ? 0 : w[0].first / total);
    }
  }

  // The statistical square at this scale: six realisations of the network's meaning (snn) against six of the machine (L1), one
  // second each.
  {
    const auto dep = dp::deploy(net, machine);
    const std::uint32_t long_steps = 10000;
    std::vector<std::vector<double>> r0(2), r1(2), c0(2), c1(2), f0(2), f1(2);
    std::ofstream f(dir / "statistics.tsv");
    f << "level\trealisation\tpopulation\trate_hz\tcv\tfano\n";
    for (std::uint64_t k = 0; k < 6; k++) {
      const auto l0 = nw::run_reference(net, long_steps, 21 + k, 4);
      auto im = dep.image;
      im.seed = 201 + k;
      const auto l1 = nm::run_functional(im, long_steps);
      const auto s0 = nw::summarise(net, l0, 1000, long_steps), s1 = nw::summarise(net, dp::as_network(l1.spikes), 1000, long_steps);
      for (std::size_t q = 0; q < 2; q++) {
        r0[q].push_back(s0[q].rate), r1[q].push_back(s1[q].rate), c0[q].push_back(s0[q].cv), c1[q].push_back(s1[q].cv), f0[q].push_back(s0[q].fano), f1[q].push_back(s1[q].fano);
        f << "snn\t" << k << '\t' << s0[q].name << '\t' << s0[q].rate << '\t' << s0[q].cv << '\t' << s0[q].fano << '\n';
        f << "machine\t" << k << '\t' << s1[q].name << '\t' << s1[q].rate << '\t' << s1[q].cv << '\t' << s1[q].fano << '\n';
      }
    }
    for (std::size_t q = 0; q < 2; q++) {
      const std::string pn = net.populations[q].name;
      const auto [dr, tr] = welch(r0[q], r1[q]);
      const auto [dc, tc] = welch(c0[q], c1[q]);
      const auto [df, tf] = welch(f0[q], f1[q]);
      sum.put("square", pn + ": mean rate in snn", std::accumulate(r0[q].begin(), r0[q].end(), 0.0) / 6, "Hz");
      sum.put("square", pn + ": rate, machine less snn", dr, "Hz");
      sum.put("square", pn + ": Welch t of the rate", tr);
      sum.put("square", pn + ": CV, machine less snn", dc);
      sum.put("square", pn + ": Welch t of the CV", tc);
      sum.put("square", pn + ": Fano factor, machine less snn", df);
      sum.put("square", pn + ": Welch t of the Fano factor", tf);
    }
  }
  return 0;
}
