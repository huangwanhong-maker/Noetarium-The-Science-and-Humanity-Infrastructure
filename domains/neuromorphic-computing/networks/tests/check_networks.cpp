// Checks of neuromorphic_computing::networks: Brunel's network written out, its reference run in snn, and the statistics.
//
// - Brunel's network at scale 0.05: every neuron receives exactly C_E excitatory synapses of weight J and C_I inhibitory ones of
//   weight −gJ, none from itself, all with the delay D; the drive is η ν_thr C_E per neuron, ν_thr = θ/(J C_E τ).
// - Statistics by hand: rates, coefficients of variation and the Fano factor of a record written to have them.
// - The reference run (snn) is the same for the same seed, and on two threads as on one.
// - At scale 0.1 (1,250 neurons) for one second, against the stationary rate of Brunel's mean-field theory (snn's theory::Brunel
//   at C_E = 100, the Siegert rate with ν_ext = η ν_thr):
//     with Brunel's J the mean input is above threshold, and the reference fires regularly at the theory's rate (within 5%,
//     CV below 0.5);
//     with J scaled to keep C_E J (J = 1 mV, a twentieth of θ), the reference fires irregularly near the theory's rate (within
//     a quarter, CV above 0.5), and, with jumps that large at an in-degree of 100, in partial synchrony: the population's count
//     in 10 ms windows has a Fano factor far above 1, which the stationary theory does not describe (Brunel's synchronous
//     irregular states). Reported, not asserted.

#include <neuromorphic_computing/networks/network.hpp>
#include <neuromorphic_computing/networks/reference.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <map>
#include <string>

namespace nw = neuromorphic_computing::networks;

int main() {
  calx::verification::Suite s;

  {
    nw::BrunelParams b;
    b.scale = 0.05;
    const auto net = nw::brunel(b);
    const std::size_t NE = 500, NI = 125, CE = 50, CI = 12;
    std::vector<std::size_t> e_in(NE + NI, 0), i_in(NE + NI, 0);
    bool ok = net.neurons() == NE + NI && net.synapses.size() == (NE + NI) * (CE + CI);
    for (const auto& y : net.synapses) {
      ok = ok && y.source != y.target && y.delay == b.delay;
      if (y.source < NE) e_in[y.target]++, ok = ok && y.weight == b.J;
      else i_in[y.target]++, ok = ok && y.weight == -b.g * b.J;
    }
    for (std::size_t t = 0; t < NE + NI; t++) ok = ok && e_in[t] == CE && i_in[t] == CI;
    const double nu_thr = b.theta / (b.J * CE * b.tau_m);
    s.require("Brunel at scale 0.05: 625 neurons, each with exactly 50 synapses of J and 12 of −gJ, no autapses, the delay D", ok);
    s.check("its drive against η ν_thr C_E per neuron, relative", std::fabs(net.populations[0].drive_rate / (b.eta * nu_thr * CE) - 1), 1e-15);
  }

  {
    nw::Network net;
    net.dt = 1e-3;
    nw::Population p;
    p.name = "P";
    p.size = 2;
    net.populations = {p};
    // neuron 0 every 10 steps (CV 0); neuron 1 at 0, 10, 30, 60 (intervals 10, 20, 30: CV = sqrt(200/3)/20)
    nw::Spikes sp;
    for (std::uint32_t t = 0; t < 100; t += 10) sp.emplace_back(t, 0);
    for (std::uint32_t t : {0u, 10u, 30u, 60u}) sp.emplace_back(t, 1);
    std::sort(sp.begin(), sp.end());
    const auto st = nw::summarise(net, sp, 0, 100, 20);
    // 14 spikes over 2 neurons and 0.1 s: 70 Hz; counts in windows of 20 steps: 4, 3, 2, 2, 3
    const double cv1 = std::sqrt(200.0 / 3.0) / 20.0;
    const double mean = 14.0 / 5, var = ((4 - mean) * (4 - mean) + 2 * (3 - mean) * (3 - mean) + 2 * (2 - mean) * (2 - mean)) / 4;
    s.require("statistics by hand: 70 Hz, a CV of (0 + √(200/3)/20)/2, and the Fano factor of counts 4, 3, 2, 2, 3",
              std::fabs(st[0].rate - 70) < 1e-12 && std::fabs(st[0].cv - cv1 / 2) < 1e-12 && std::fabs(st[0].fano - var / mean) < 1e-12);
  }

  {
    nw::BrunelParams b;
    b.scale = 0.05;
    const auto net = nw::brunel(b);
    const auto a = nw::run_reference(net, 1000, 7, 1), c = nw::run_reference(net, 1000, 7, 1), d = nw::run_reference(net, 1000, 7, 2);
    s.require("the reference run is the same for the same seed, and on two threads as on one (" + std::to_string(a.size()) + " spikes)", a == c && a == d && !a.empty());
  }

  for (bool scaled : {false, true}) {
    nw::BrunelParams b;
    b.scale = 0.1;
    b.scale_weights = scaled;
    const auto net = nw::brunel(b);
    const std::uint32_t steps = 10000;
    const auto sp = nw::run_reference(net, steps, 3, 4);
    const auto st = nw::summarise(net, sp, 1000, steps, 100);
    const double J = net.populations[0].drive_weight;
    neuroscience::snn::theory::Brunel th;
    th.C_E = 100;
    th.J = J;
    th.nu_ext = b.eta * b.theta / (J * 100 * b.tau_m);
    const double nu = th.rate();
    const std::string what = std::string(scaled ? "with J scaled to " : "with Brunel's J = ") + std::to_string(J * 1e3) + " mV: excitatory rate " + std::to_string(st[0].rate) +
                             " Hz against the mean-field " + std::to_string(nu) + " Hz, CV " + std::to_string(st[0].cv) + ", Fano " + std::to_string(st[0].fano);
    if (!scaled)
      s.require("Brunel at scale 0.1 for one second, " + what + ": mean-driven, regular, at the theory's rate", std::fabs(st[0].rate / nu - 1) < 0.05 && st[0].cv < 0.5);
    else
      s.require("Brunel at scale 0.1 for one second, " + what + ": irregular, near the theory's rate", std::fabs(st[0].rate / nu - 1) < 0.25 && st[0].cv > 0.5);
  }
  return s.done();
}
