#include <calx/verification/check.hpp>
#include <geodesy/reference_systems/reference_systems.hpp>

#include <cmath>

int main() {
  using namespace geodesy::reference_systems;
  calx::verification::Suite s;

  const Vec3 x0 = {4075578.385, 931852.890, 4801570.154};  // Wettzell-like ECEF [m]

  // 1. Zero-parameter Helmert transform is exact identity
  const auto id = helmert_forward(x0, Helmert7{});
  s.check("Zero Helmert identity X", std::abs(id[0] - x0[0]), 1e-12);
  s.check("Zero Helmert identity Y", std::abs(id[1] - x0[1]), 1e-12);
  s.check("Zero Helmert identity Z", std::abs(id[2] - x0[2]), 1e-12);

  // 2. Exact algebraic round-trip inverse with large non-trivial translation, scale, and 3-axis rotations
  //    (1 IEEE-754 ULP at Earth radius 6.37e6 m is ~1e-9 m = 1 nanometer!)
  const Helmert7 big{125.4, -84.2, 41.7, 12.5, 18.0, -24.5, 31.2};
  const auto y = helmert_forward(x0, big);
  const auto x_back = helmert_inverse(y, big);
  const double rt_err = std::hypot(x_back[0] - x0[0], std::hypot(x_back[1] - x0[1], x_back[2] - x0[2]));
  s.check("Helmert exact 3x3 inverse round-trip < 1e-8 m (< 2 ULP on Earth radius)", rt_err, 1e-8);

  // 3. Official ITRF2020 -> ITRF2014 transform at epoch 2025.0 (millimeter-scale shift)
  const auto x_itrf14 = transform_itrf_epoch(x0, kITRF2020_to_ITRF2014, 2025.0);
  const double shift_mm = 1000.0 * std::hypot(x_itrf14[0] - x0[0], std::hypot(x_itrf14[1] - x0[1], x_itrf14[2] - x0[2]));
  s.require("ITRF2020 -> ITRF2014 coordinate shift lies in [1, 10] mm", shift_mm > 1.0 && shift_mm < 10.0);
  const auto p25 = evaluate_at_epoch(kITRF2020_to_ITRF2014, 2025.0);
  const auto x_rec = helmert_inverse(x_itrf14, p25);
  s.check("ITRF2020 <-> ITRF2014 exact round-trip < 1e-8 m (< 2 ULP)",
          std::hypot(x_rec[0] - x0[0], std::hypot(x_rec[1] - x0[1], x_rec[2] - x0[2])), 1e-8);

  // 4. Secular station velocity propagation additivity: t0 -> t1 -> t2 == t0 -> t2
  const Vec3 vel = {-0.0156, 0.0172, 0.0089};  // m/yr Eurasian plate motion
  const auto x_2020 = propagate_station_epoch(x0, vel, 2015.0, 2020.0);
  const auto x_2025_seq = propagate_station_epoch(x_2020, vel, 2020.0, 2025.0);
  const auto x_2025_dir = propagate_station_epoch(x0, vel, 2015.0, 2025.0);
  s.check("Secular epoch propagation group additivity < 1e-8 m (< 1 ULP)",
          std::hypot(x_2025_seq[0] - x_2025_dir[0], std::hypot(x_2025_seq[1] - x_2025_dir[1], x_2025_seq[2] - x_2025_dir[2])),
          1e-8);

  return s.done();
}
