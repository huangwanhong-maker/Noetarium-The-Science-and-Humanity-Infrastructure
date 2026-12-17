// Nonlinear replay on an Earth–Moon L1 Lyapunov orbit with a missed first burn.
#include <navigation/cislunar/constrained.hpp>
#include <iomanip>
#include <iostream>

using namespace navigation::cislunar;

int main() {
  const double length = 384400e3, gm = BODIES[3].gm+BODIES[4].gm;
  const double velocity = std::sqrt(gm/length), seconds = length / velocity;
  const mechanics::RestrictedThreeBody field{BODIES[4].gm / gm};
  const auto orbit = mechanics::lyapunov_family(field.mu,1,1,0.004).at(0);
  constexpr std::size_t n = 24;
  Nodes reference;
  for (std::size_t i = 0; i <= n; ++i) {
    const double t = orbit.period * i / n;
    reference.times.push_back(t);
    reference.states.push_back(i == n ? orbit.start : dynamics::flow<6>(field,0,orbit.start,t,PRECISION).x);
  }
  FlightCase nominal;
  nominal.initial_error = {500/length,0,-100/length,0,0,0};
  auto missed = nominal;
  missed.missed = {0};
  const FlightLimits limits{std::vector<double>(n,0.003/velocity),0.012/velocity,4};
  const auto ensemble = constrained_tracking(field,reference,{1e-6,5e-6,2e-6},limits,{nominal,missed});
  if (ensemble.unconverged) return 1;
  const auto& a = ensemble.runs[0];
  const auto& b = ensemble.runs[1];
  std::cout << "time_days,nominal_m,missed_m,nominal_dv_mps,missed_dv_mps\n" << std::setprecision(14);
  for (std::size_t i = 0; i <= n; ++i)
    std::cout << reference.times[i]*seconds/86400 << ',' << a.error[i]*length << ',' << b.error[i]*length
              << ',' << a.spent[i]*velocity << ',' << b.spent[i]*velocity << '\n';
}
