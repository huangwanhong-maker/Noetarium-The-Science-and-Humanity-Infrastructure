// The meaning of a network (L0): its run in neuroscience's snn, in double precision, with exact propagators, on the same graph,
// and the statistics by which a deployment is compared with it.
//
// A balanced network is chaotic (Monteforte and Wolf 2010; London et al. 2010): two runs whose arithmetic differs in the last
// bit part after a few spikes, so a machine of fixed-point arithmetic is compared with the reference through statistics, never
// spike for spike (the survey's §4.7). The statistics here are each population's mean rate, the mean coefficient of variation of
// its neurons' intervals (neurons with at least three spikes), and the Fano factor of its spike counts in windows; the verdict is
// agreement within declared tolerances. A two-sample test with stated power (the survey's recommendation) is not yet written.
//
// The reference draws its own Poisson drive (calx's streams in snn), not the machine's: the comparison is of two realisations of
// one network, as it must be when the machine's generator is its own.

#pragma once

#include <neuromorphic_computing/networks/network.hpp>

#include <neuroscience/snn/snn.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace neuromorphic_computing::networks {

namespace snn = neuroscience::snn;

// The network run in snn for `steps` steps of its dt.
inline Spikes run_reference(const Network& net, std::uint32_t steps, std::uint64_t seed = 1, std::size_t threads = 1) {
  snn::Network sim({net.dt, seed, threads});
  std::vector<snn::Population*> pops;
  for (const auto& p : net.populations) {
    snn::models::LifPscDelta::Params q;
    q.tau_m = p.tau_m, q.t_ref = p.t_ref, q.E_L = p.e_l, q.V_reset = p.v_reset, q.V_th = p.theta;
    pops.push_back(&sim.add<snn::models::LifPscDelta>(p.name, p.size, q));
  }
  // One projection per pair of populations, its pairs with their own weights and delays.
  std::map<std::pair<std::size_t, std::size_t>, snn::Connectivity> by;
  for (const auto& s : net.synapses) {
    const std::size_t a = net.population_of(s.source), b = net.population_of(s.target);
    auto& c = by[{a, b}];
    c.kind = snn::Connectivity::Kind::pairs;
    c.pairs.emplace_back(static_cast<std::uint32_t>(s.source - net.first(a)), static_cast<std::uint32_t>(s.target - net.first(b)));
    c.pair_weights.push_back(s.weight);
    c.pair_delays.push_back(s.delay);
  }
  for (auto& [ab, c] : by) sim.connect(*pops[ab.first], *pops[ab.second], "delta", std::move(c), snn::Distribution::constant(0), snn::Distribution::constant(net.dt));
  for (std::size_t q = 0; q < net.populations.size(); q++) {
    if (net.populations[q].drive_rate <= 0) continue;
    auto x = std::make_unique<snn::PoissonInput>();
    x->target = pops[q];
    x->rate = net.populations[q].drive_rate;
    x->weight = net.populations[q].drive_weight;
    sim.add_device(std::move(x));
  }
  for (std::size_t q = 0; q < net.populations.size(); q++)
    for (std::size_t i = 0; i < net.populations[q].size; i++) pops[q]->set(0, i, net.v0[net.first(q) + i]);
  std::vector<snn::SpikeRecorder*> rec;
  for (auto* p : pops) rec.push_back(&sim.record_spikes(*p));
  sim.run(static_cast<double>(steps) * net.dt);
  Spikes out;
  for (std::size_t q = 0; q < pops.size(); q++)
    for (const auto& sp : rec[q]->spikes)
      out.emplace_back(static_cast<std::uint32_t>(sp.time), static_cast<std::uint32_t>(net.first(q) + (sp.gid - pops[q]->first)));
  std::sort(out.begin(), out.end());
  return out;
}

struct PopulationStatistics {
  std::string name;
  double rate = 0;  // Hz, the mean over the population
  double cv = 0;    // the mean coefficient of variation of intervals
  double fano = 0;  // of the population's spike counts in windows
  std::size_t spikes = 0;
};

// Statistics of a record over steps [from, to), by population; windows of `window` steps for the Fano factor.
inline std::vector<PopulationStatistics> summarise(const Network& net, const Spikes& spikes, std::uint32_t from, std::uint32_t to, std::uint32_t window = 100) {
  const auto pop = net.populations_of();
  const std::size_t N = net.neurons();
  std::vector<std::vector<std::uint32_t>> times(N);
  for (const auto& [t, n] : spikes)
    if (t >= from && t < to) times[n].push_back(t);
  std::vector<PopulationStatistics> out(net.populations.size());
  const double duration = static_cast<double>(to - from) * net.dt;
  const std::size_t windows = (to - from) / window;
  for (std::size_t q = 0; q < net.populations.size(); q++) {
    auto& s = out[q];
    s.name = net.populations[q].name;
    double cv_sum = 0;
    std::size_t cv_n = 0;
    std::vector<double> counts(windows, 0.0);
    for (std::size_t i = net.first(q); i < net.first(q) + net.populations[q].size; i++) {
      const auto& ts = times[i];
      s.spikes += ts.size();
      for (auto t : ts) {
        const std::size_t w = (t - from) / window;
        if (w < windows) counts[w] += 1;
      }
      if (ts.size() >= 3) {
        double m = 0, m2 = 0;
        for (std::size_t k = 1; k < ts.size(); k++) m += ts[k] - ts[k - 1];
        m /= static_cast<double>(ts.size() - 1);
        for (std::size_t k = 1; k < ts.size(); k++) m2 += std::pow(ts[k] - ts[k - 1] - m, 2);
        m2 /= static_cast<double>(ts.size() - 1);
        cv_sum += std::sqrt(m2) / m;
        cv_n++;
      }
    }
    s.rate = static_cast<double>(s.spikes) / static_cast<double>(net.populations[q].size) / duration;
    s.cv = cv_n ? cv_sum / static_cast<double>(cv_n) : 0;
    double mean = 0, var = 0;
    for (double c : counts) mean += c;
    mean /= std::max<std::size_t>(1, windows);
    for (double c : counts) var += (c - mean) * (c - mean);
    var /= std::max<std::size_t>(1, windows > 1 ? windows - 1 : 1);
    s.fano = mean > 0 ? var / mean : 0;
    (void)pop;
  }
  return out;
}

}  // namespace neuromorphic_computing::networks
