// CSV to stdout. Both intensity curves use unit area in wavenumber.
#include "examples/water.hpp"
#include <cstdio>
#include <numeric>

int main() {
  using namespace molecular_science::spectra;
  const auto run = water_example::simulate();
  const auto& trace = run.record;
  const Sampling s{trace.dt_ps()};
  const auto v = velocity_spectrum(trace.velocities(), trace.masses(), s);
  const auto ir = charge_current_spectrum(trace.velocities(), trace.charges(), s);
  const auto dos = v.normalized_density();
  const auto absorption = ir.signal.normalized_density();
  std::puts("wavenumber_cm_inverse,velocity_density,current_density");
  for (std::size_t i = 0; i < dos.size(); ++i)
    std::printf("%.12g,%.12g,%.12g\n", v.wavenumber[i], dos[i], absorption[i]);
}
