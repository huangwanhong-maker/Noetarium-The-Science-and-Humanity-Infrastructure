#include <navigation/cislunar/constrained.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace navigation::cislunar;

static bool invalid(auto operation) {
  try { operation(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  auto coast = []<class T>(double,const std::array<T,6>& x) {
    return std::array<T,6>{x[3],x[4],x[5],T(0),T(0),T(0)};
  };
  Nodes path;
  path.times = {0,1,2};
  path.states = {State{},State{1,0,0,2,0,0},State{4,0,0,3,0,0}};
  const TrackingScales scales{1,1,1};
  // For unit weights the unconstrained normal matrix is [[8,3],[3,3]] and RHS (14,7).
  // With an active second cap of 0.4 the first command is (14-3*0.4)/8 = 1.6.
  const auto free = constrained_tracking(coast,path,scales,{{5,5},10},{FlightCase{}});
  const auto capped = constrained_tracking(coast,path,scales,{{5,0.4},10},{FlightCase{}});
  s.check("inactive constraints recover the two-arc optimum",free.runs[0].applied[0][0]-1.4,1e-10);
  s.check("active future cap changes the present command",capped.runs[0].applied[0][0]-1.6,1e-8);
  s.check("saturated second command",capped.runs[0].applied[1][0]-0.4,1e-12);
  const auto dark = constrained_tracking(coast,path,scales,{{5,0},10},{FlightCase{}});
  s.check("foreseen blackout accounted for in advance",dark.runs[0].command[0][0]-1.75,1e-8);
  s.check("no command during the blackout",mechanics::norm(dark.runs[0].command[1]),0);
  const auto limited = constrained_tracking(coast,path,scales,{{5,5},2},{FlightCase{}});
  s.check("joint budget active",limited.runs[0].spent.back()-2,1e-10);
  s.check("remaining impulse on the second arc",limited.runs[0].applied[1][0]-0.6,1e-8);
  FlightCase failed;
  failed.missed = {0};
  const auto unplanned = constrained_tracking(coast,path,scales,{{5,5},2},{failed});
  s.check("an unforeseen failure cannot influence its command",unplanned.runs[0].command[0][0]-1.4,1e-8);
  s.check("a missed burn costs nothing",unplanned.runs[0].spent[1],0);
  s.check("remaining budget available for recovery",unplanned.runs[0].applied[1][0]-2,1e-9);
  FlightCase noisy;
  noisy.estimate_errors.resize(2);
  noisy.execution_errors.resize(2);
  noisy.estimate_errors[0][0] = 0.1;
  noisy.execution_errors[0][1] = 50;
  const auto execution = constrained_tracking(coast,path,scales,{{2,1},2},{noisy});
  s.check("execution errors respect actuator saturation",mechanics::norm(execution.runs[0].applied[0])-2,1e-10);
  s.check("empty budget suppresses the next command",mechanics::norm(execution.runs[0].applied[1]),1e-12);
  s.require("estimate error affects the planned impulse",std::abs(execution.runs[0].command[0][0]-1.4)>1e-3);
  FlightCase plus, minus;
  plus.initial_error[3] = 0.5;
  minus.initial_error[3] = -0.5;
  const auto population = constrained_tracking(coast,path,scales,{{1,1},0,2,4},{plus,minus});
  s.check("population mean relative to the final reference",population.mean_terminal_error[0]+4,1e-12);
  s.check("empirical position variance",population.terminal_covariance[0][0]-1,1e-12);
  s.check("empirical cross-covariance",population.terminal_covariance[0][3]-0.5,1e-12);
  s.require("one of two runs violates the node corridor",population.violations == 1);
  s.require("no negative impulses allowed as caps",invalid([&] { constrained_tracking(coast,path,scales,{{-1,0},2},{plus}); }));
  failed.missed = {2};
  s.require("unknown burn index rejected",invalid([&] { constrained_tracking(coast,path,scales,{{5,5},2},{failed}); }));
  s.require("empty ensemble rejected",invalid([&] { constrained_tracking(coast,path,scales,{{5,5},2},{}); }));

  // Independently replay the figure's initial conditions, nominal and every single failure.
  const double length = 384400e3, gm = BODIES[3].gm+BODIES[4].gm, speed = std::sqrt(gm/length);
  const mechanics::RestrictedThreeBody field{BODIES[4].gm/gm};
  const auto orbit = mechanics::lyapunov_family(field.mu,1,1,0.004).at(0);
  constexpr std::size_t n = 24;
  Nodes reference;
  for (std::size_t k = 0; k <= n; ++k) {
    const double t = orbit.period * k / n;
    reference.times.push_back(t);
    reference.states.push_back(k == n ? orbit.start : dynamics::flow<6>(field,0,orbit.start,t,PRECISION).x);
  }
  FlightCase nominal;
  nominal.initial_error = {500/length,0,-100/length,0,0,0};
  std::vector<FlightCase> cases(n+1,nominal);
  for (std::size_t k = 0; k < n; ++k) cases[k+1].missed = {k};
  const FlightLimits limits{std::vector<double>(n,.003/speed),.012/speed,4,525/length};
  const auto ensemble = constrained_tracking(field,reference,{1e-6,5e-6,2e-6},limits,cases);
  s.require("nominal plus all 24 single-burn failures solved",ensemble.runs.size() == 25 && !ensemble.unconverged);
  const auto& a = ensemble.runs[0];
  const auto& b = ensemble.runs[1];
  s.check("nominal terminal displacement",a.error.back()*length,0.25,"m");
  s.check("terminal displacement after missing the first impulse",b.error.back()*length,0.4,"m");
  s.check("first recovery saturates",mechanics::norm(b.applied[1])*speed-.003,1e-10,"m/s");
  s.require("missing the first burn incurs extra cost and a node violation",a.inside && !b.inside &&
            b.spent.back() > 1.4*a.spent.back());
  bool valid = true;
  for (std::size_t k = 0; k < ensemble.runs.size(); ++k) {
    const auto& r = ensemble.runs[k];
    if (k && mechanics::norm(r.applied[k-1]) != 0) valid = false;
    if (r.spent.back() > limits.budget+1e-14 || !std::is_sorted(r.spent.begin(),r.spent.end())) valid = false;
    for (const auto& dv : r.applied) if (mechanics::norm(dv) > limits.caps[0]+1e-14) valid = false;
  }
  s.require("all nonlinear cases respect the burn masks and both limits",valid);
  s.require("missed impulses create terminal dispersion",ensemble.terminal_covariance[0][0]>0);
  return s.done();
}
