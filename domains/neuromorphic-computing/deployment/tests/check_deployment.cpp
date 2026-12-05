// Checks of neuromorphic_computing::deployment: Brunel's network lowered, mapped, placed, routed and run on a reference machine.
//
// - Lowering: J = 0.1 mV becomes 410 units of 2⁻¹² mV (0.098% high), −gJ = −0.5 mV exactly −2048, the decay α within half a
//   unit of u0.16, the delay of 1.5 ms exactly 15 steps, the refractory count in 5 bits; nothing clamped.
// - Mapping on a 4 × 4 machine of reference-1's kind: every core within its capacity; the partition's connectivity cost
//   Σ (λ − 1) is exactly Σ over neurons of the cores its spike reaches less one when its own core is among them; the quadratic
//   assignment's cost is exactly the unicast links, no less than its Gilmore–Lawler bound; the XY trees use no more links.
// - The image is admitted and fits; a machine too small is refused, with the reason.
// - The exact square: 2,000 steps of the deployment at L1 and L2 give the same spikes (P5), nothing late.
// - The statistical square: the deployment at L1 against the network's reference in snn (L0) over one second: rates within 3%
//   and coefficients of variation within 0.05, population by population (two realisations of one network; a balanced network
//   is chaotic, so nothing closer is meaningful).
// - The energy of the L2 run pushed forward to cores, routers and the controller adds to the total.
// - The irregular regime (J scaled to 1 mV, partly synchronous): six realisations at each level, the reference's own Poisson
//   streams against the machine's own generator, compared by Welch's t on each population's rate and mean CV (|t| < 3). One pair
//   is not enough there: two realisations of the reference differ by several hertz.

#include <neuromorphic_computing/deployment/deploy.hpp>
#include <neuromorphic_computing/networks/reference.hpp>

#include <computer_engineering/neuromorphic/core.hpp>
#include <computer_engineering/neuromorphic/machine.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <set>
#include <string>

namespace nw = neuromorphic_computing::networks;
namespace dp = neuromorphic_computing::deployment;
namespace ds = computer_engineering::description;
namespace nm = computer_engineering::neuromorphic;
namespace en = computer_engineering::energy;

int main() {
  calx::verification::Suite s;
  auto machine = ds::reference_1();
  machine.name = "reference-1, 4 × 4";
  machine.width = machine.height = 4;

  nw::BrunelParams b;
  b.scale = 0.1;
  const auto net = nw::brunel(b);

  {
    const auto L = dp::lower(net, machine);
    const bool weights = L.weight[0] == 410 || L.weight[0] == -2048;
    bool all = true;
    for (std::size_t k = 0; k < net.synapses.size(); k++) all = all && L.weight[k] == (net.synapses[k].weight > 0 ? 410 : -2048) && L.delay[k] == 15;
    s.require("lowered: J → 410 and −gJ → −2048 units of 2⁻¹² mV, every delay 15 steps, a refractory count of 5 bits, nothing clamped",
              weights && all && L.refractory_bits == 5 && L.clamped == 0);
    s.check("the weights' worst relative error against 0.4/409.6", std::fabs(L.weight_error - 0.4 / 409.6), 1e-12);
    s.check("the decay's relative error within half a unit of u0.16 (2⁻¹⁷/α)", L.alpha_error, std::ldexp(1.0, -17) / std::exp(-b.dt / b.tau_m));
  }

  const auto dep = dp::deploy(net, machine);
  const auto& m = dep.mapping;
  {
    bool within = m.feasible;
    for (const auto& l : m.load) within = within && l[0] <= machine.core.neurons && l[1] <= machine.core.synapse_words;
    double expected = 0;
    std::vector<std::set<int>> reach(net.neurons());
    for (const auto& y : net.synapses) reach[y.source].insert(static_cast<int>(m.part[y.target]));
    for (std::size_t i = 0; i < net.neurons(); i++) {
      if (reach[i].empty()) continue;
      expected += static_cast<double>(reach[i].size()) - (reach[i].count(static_cast<int>(m.part[i])) ? 1 : 0);
    }
    s.require("partitioned among 16 cores within capacity; Σ (λ − 1) = " + std::to_string(m.connectivity) + " is the count of cores reached beyond each neuron's own",
              within && m.connectivity == expected);
    s.require("placed: the quadratic assignment's cost " + std::to_string(m.qap_cost) + " is the unicast links, above its bound " + std::to_string(m.qap_bound) + "; the XY trees use " +
                  std::to_string(m.tree_links),
              m.qap_cost == m.unicast_links && m.qap_bound <= m.qap_cost && m.tree_links <= m.unicast_links);
    s.require("the image is admitted and fits the machine", nm::faults(dep.image).empty() && ds::misfits(machine, dep.image).empty());
    auto tiny = machine;
    tiny.core.synapse_words = 5000;
    std::string why;
    try {
      (void)dp::deploy(net, tiny);
    } catch (const std::exception& e) {
      why = e.what();
    }
    s.require("on cores of 5,000 synapse words (80,000 in all for 156,250 synapses) the deployment is refused", why.find("does not fit") != std::string::npos, why);
  }

  {
    const auto l1 = nm::run_functional(dep.image, 2000);
    const auto l2 = nm::run_transactions(dep.image, 2000, ds::params(machine));
    s.require("the exact square: 2,000 steps at L1 and at L2 give the same spikes (" + std::to_string(l1.spikes.size()) + "), nothing late, every step complete",
              l1.spikes == l2.spikes && l2.late == 0 && l2.complete && !l1.spikes.empty());
    const auto a = en::account(l2.ledger, l2.vocabulary, machine.energy);
    std::vector<std::size_t> kind(l2.ledger.components());
    for (std::size_t c = 0; c < kind.size(); c++) kind[c] = c < l2.routers_from ? 0 : c < l2.controller ? 1 : 2;
    const auto kinds = en::pushforward(a.by_component, kind, 3);
    s.check("the L2 run's energy pushed forward to cores, routers and the controller, against the total, relative",
            std::fabs((kinds[0].value + kinds[1].value + kinds[2].value) / a.total.value - 1), 1e-12);
  }

  {
    const std::uint32_t steps = 10000;
    const auto l0 = nw::run_reference(net, steps, 3, 4);
    const auto l1 = nm::run_functional(dep.image, steps);
    const auto s0 = nw::summarise(net, l0, 1000, steps), s1 = nw::summarise(net, dp::as_network(l1.spikes), 1000, steps);
    bool close = true;
    std::string what;
    for (std::size_t q = 0; q < s0.size(); q++) {
      close = close && std::fabs(s1[q].rate / s0[q].rate - 1) < 0.03 && std::fabs(s1[q].cv - s0[q].cv) < 0.05;
      what += s0[q].name + ": " + std::to_string(s0[q].rate) + " Hz and CV " + std::to_string(s0[q].cv) + " in snn, " + std::to_string(s1[q].rate) + " Hz and CV " + std::to_string(s1[q].cv) +
              " on the machine; ";
    }
    s.require("the statistical square over one second: " + what + "rates within 3%, CVs within 0.05", close);
  }

  {
    // The irregular regime (J scaled to 1 mV): partly synchronous, so two realisations differ as much as the levels may; the levels
    // are compared over seeds, the reference's own streams against the machine's own generator, by Welch's t on each population's
    // rate and mean CV.
    nw::BrunelParams bs = b;
    bs.scale_weights = true;
    const auto net_s = nw::brunel(bs);
    const auto dep_s = dp::deploy(net_s, machine);
    const std::uint32_t steps = 10000;
    const std::size_t seeds = 6;
    std::vector<std::vector<double>> r0(2), r1(2), c0(2), c1(2);
    std::uint64_t saturated = 0;
    for (std::uint64_t k = 0; k < seeds; k++) {
      const auto l0 = nw::run_reference(net_s, steps, 11 + k, 4);
      auto im = dep_s.image;
      im.seed = 101 + k;
      const auto l1 = nm::run_functional(im, steps);
      saturated += l1.program_overflows + l1.accumulator_overflows;
      const auto s0 = nw::summarise(net_s, l0, 1000, steps), s1 = nw::summarise(net_s, dp::as_network(l1.spikes), 1000, steps);
      for (std::size_t q = 0; q < 2; q++) r0[q].push_back(s0[q].rate), r1[q].push_back(s1[q].rate), c0[q].push_back(s0[q].cv), c1[q].push_back(s1[q].cv);
    }
    auto welch = [](const std::vector<double>& x, const std::vector<double>& y) {
      auto mv = [](const std::vector<double>& z) {
        double m = 0, v = 0;
        for (double a : z) m += a;
        m /= static_cast<double>(z.size());
        for (double a : z) v += (a - m) * (a - m);
        return std::pair{m, v / static_cast<double>(z.size() - 1)};
      };
      const auto [mx, vx] = mv(x);
      const auto [my, vy] = mv(y);
      return std::pair{my - mx, (my - mx) / std::sqrt(vx / static_cast<double>(x.size()) + vy / static_cast<double>(y.size()))};
    };
    bool same = true;
    std::string what;
    for (std::size_t q = 0; q < 2; q++) {
      const auto [dr, tr] = welch(r0[q], r1[q]);
      const auto [dc, tc] = welch(c0[q], c1[q]);
      same = same && std::fabs(tr) < 3 && std::fabs(tc) < 3;
      what += net_s.populations[q].name + ": rate " + std::to_string(dr) + " Hz (t " + std::to_string(tr) + "), CV " + std::to_string(dc) + " (t " + std::to_string(tc) + "); ";
    }
    s.require("the irregular regime (J = 1 mV) over " + std::to_string(seeds) + " realisations at each level, machine less snn: " + what + "every |t| below 3, nothing saturated",
              same && saturated == 0);
  }
  return s.done();
}
