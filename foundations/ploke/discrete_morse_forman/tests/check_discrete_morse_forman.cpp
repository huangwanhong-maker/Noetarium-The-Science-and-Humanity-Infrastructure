#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/discrete_morse_forman.hpp>

int main() {
  using namespace ploke::discrete_morse_forman;
  // Disk twin-basin regime (d=2.5 > b=1.5): c=(2,1,0), chi=1
  const auto d_twin = analyze_forman_morse({0, 2.5, 1.5});
  assert(d_twin.certified);
  assert(d_twin.V == 9 && d_twin.E == 12 && d_twin.F == 4 && d_twin.euler_chi == 1);
  assert(d_twin.c0 == 2 && d_twin.c1 == 1 && d_twin.c2 == 0);
  assert(d_twin.euler_morse_err == 0);
  assert(std::abs(d_twin.cancellation_persistence - 1.0) < 1e-12);

  // Disk single-basin perfect Morse regime (d=1.0 <= b=1.5): c=(1,0,0) == beta
  const auto d_perf = analyze_forman_morse({0, 1.0, 1.5});
  assert(d_perf.certified);
  assert(d_perf.c0 == 1 && d_perf.c1 == 0 && d_perf.c2 == 0);
  assert(std::abs(d_perf.cancellation_persistence) < 1e-12);

  // Torus twin-basin regime (d=2.5 > b=1.5): c=(2,3,1), chi=0
  const auto t_twin = analyze_forman_morse({1, 2.5, 1.5});
  assert(t_twin.certified);
  assert(t_twin.V == 9 && t_twin.E == 18 && t_twin.F == 9 && t_twin.euler_chi == 0);
  assert(t_twin.c0 == 2 && t_twin.c1 == 3 && t_twin.c2 == 1);
  assert(t_twin.euler_morse_err == 0);

  // Torus perfect Morse regime: c=(1,2,1) == beta
  const auto t_perf = analyze_forman_morse({1, 1.0, 1.5});
  assert(t_perf.certified);
  assert(t_perf.c0 == 1 && t_perf.c1 == 2 && t_perf.c2 == 1);
  return 0;
}
