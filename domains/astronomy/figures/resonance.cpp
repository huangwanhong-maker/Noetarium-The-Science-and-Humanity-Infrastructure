// Trajectories in axes rotating with the two primaries. Distances in units
// of their separation, time in orbital periods. Compare check_celestial_dynamics.
#include <astronomy/celestial_dynamics/coorbital.hpp>
#include <cstdio>

int main() {
  namespace pm = physis::mechanics;
  constexpr double mu = 1e-4, tau = 2*std::numbers::pi;
  std::vector<double> times(12289);
  for (std::size_t j = 0; j < times.size(); ++j) times[j] = tau*j/128;
  std::puts("family,period,x,y,lambda");
  int family = 0;
  for (const auto [a, theta, e] : {std::array<double,3>{1.006,tau/6,0},
                                   {1.02,tau/6,0}, {1.001,0,0.2}}) {
    const double r = a*(1-e), u = std::sqrt((1-mu)*(1+e)/r)-r;
    const pm::RotatingState initial{r*std::cos(theta)-mu,r*std::sin(theta),0,-u*std::sin(theta),u*std::cos(theta),0};
    const auto history = astronomy::celestial_dynamics::follow_coorbital(mu, initial, tau/128, times.size());
    if (history.max_jacobi_error > 1e-8) return 1;
    physis::dynamics::flow_through<6>(pm::RestrictedThreeBody{mu},0,initial,times,
      [&](std::size_t j, double, const pm::RotatingState& x) {
        std::printf("%d,%.9g,%.12g,%.12g,%.12g\n",family,times[j]/tau,x[0]+mu,x[1],history.sigma[j]*360/tau);
      });
    ++family;
  }
}
