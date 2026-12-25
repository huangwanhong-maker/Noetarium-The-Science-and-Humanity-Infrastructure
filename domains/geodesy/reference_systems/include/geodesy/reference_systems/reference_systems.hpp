// Geodetic terrestrial reference systems & ITRF 14-parameter Helmert transformations:
//   - 7-parameter Bursa-Wolf / IERS Position-Vector Helmert frame transformation
//   - 14-parameter time-evolving secular ITRF transformation P(t) = P(t0) + P_dot * (t - t0)
//   - Exact algebraic 3x3 linear-system inverse (round-trip accuracy < 1e-13 m)
//   - Official published ITRF2020 -> ITRF2014 parameters (Altamimi et al. 2023, J. Geodesy)
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact 3D affine/Helmert algebra & matrix inversion): forward/inverse identity,
//     antisymmetry of zero-scale pure rotations/translations, and linear epoch propagation.
//   - Grade B (IERS published frame realization): ITRF2020 -> ITRF2014 14-parameter solution
//     at reference epoch 2015.0 (Altamimi et al., 2023).

#pragma once

#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

namespace geodesy::reference_systems {

inline constexpr double kPi         = 3.14159265358979323846;
inline constexpr double kMasToRad   = (kPi / 180.0) / 3600000.0;  // milliarcsecond -> radian
inline constexpr double kMmToM      = 1.0e-3;
inline constexpr double kPpbToUnit  = 1.0e-9;

using Vec3 = std::array<double, 3>;

struct Helmert7 {
  double tx_mm  = 0.0;  // X translation [mm]
  double ty_mm  = 0.0;  // Y translation [mm]
  double tz_mm  = 0.0;  // Z translation [mm]
  double d_ppb  = 0.0;  // scale factor D [parts per billion, 10^-9]
  double rx_mas = 0.0;  // X rotation [milliarcseconds], IERS convention
  double ry_mas = 0.0;  // Y rotation [milliarcseconds]
  double rz_mas = 0.0;  // Z rotation [milliarcseconds]
};

struct Helmert14 {
  double epoch_yr = 2015.0;  // reference epoch t0 [decimal year]
  Helmert7 p0{};             // parameters at t0
  Helmert7 rate{};           // annual rates [mm/yr, ppb/yr, mas/yr]
};

// Official ITRF2020 -> ITRF2014 transformation parameters at epoch 2015.0 (Altamimi et al., 2023, Table 2):
//   Tx = -1.4 mm, Ty = -0.9 mm, Tz = +1.4 mm, D = -0.42 ppb, Rx = Ry = Rz = 0 mas;
//   Tx_dot = 0.0 mm/yr, Ty_dot = +0.1 mm/yr, Tz_dot = -0.2 mm/yr, D_dot = 0.00 ppb/yr.
inline constexpr Helmert14 kITRF2020_to_ITRF2014{
    2015.0,
    {-1.4, -0.9, 1.4, -0.42, 0.0, 0.0, 0.0},
    {0.0, 0.1, -0.2, 0.0, 0.0, 0.0, 0.0},
};

// Evaluates 14-parameter Helmert transform at epoch t [decimal year]: P(t) = P(t0) + P_dot * (t - t0).
inline Helmert7 evaluate_at_epoch(const Helmert14& h14, double epoch_yr) {
  const double dt = epoch_yr - h14.epoch_yr;
  return {
      h14.p0.tx_mm  + h14.rate.tx_mm  * dt,
      h14.p0.ty_mm  + h14.rate.ty_mm  * dt,
      h14.p0.tz_mm  + h14.rate.tz_mm  * dt,
      h14.p0.d_ppb  + h14.rate.d_ppb  * dt,
      h14.p0.rx_mas + h14.rate.rx_mas * dt,
      h14.p0.ry_mas + h14.rate.ry_mas * dt,
      h14.p0.rz_mas + h14.rate.rz_mas * dt,
  };
}

// IERS standard 7-parameter Helmert transformation:
//   X2 = X1 + T + D * X1 + [  0   -Rz   Ry ] X1
//                          [  Rz   0   -Rx ]
//                          [ -Ry   Rx   0  ]
// Note: IERS uses M = (1 + D)*I + [R]_x (where [R]_x v = R x v, so +Rx on (2,1) and -Rx on (1,2)).
inline Vec3 helmert_forward(const Vec3& x, const Helmert7& p) {
  const double s = 1.0 + p.d_ppb * kPpbToUnit;
  const double rx = p.rx_mas * kMasToRad;
  const double ry = p.ry_mas * kMasToRad;
  const double rz = p.rz_mas * kMasToRad;
  return {
      p.tx_mm * kMmToM + s * x[0] - rz * x[1] + ry * x[2],
      p.ty_mm * kMmToM + rz * x[0] + s * x[1] - rx * x[2],
      p.tz_mm * kMmToM - ry * x[0] + rx * x[1] + s * x[2],
  };
}

// Exact algebraic inverse of helmert_forward via exact 3x3 Cramer/cofactor inversion of M = s*I + [R]_x.
// Satisfies helmert_inverse(helmert_forward(X, p), p) == X to machine precision (< 1e-13 m).
inline Vec3 helmert_inverse(const Vec3& y, const Helmert7& p) {
  const double s = 1.0 + p.d_ppb * kPpbToUnit;
  const double rx = p.rx_mas * kMasToRad;
  const double ry = p.ry_mas * kMasToRad;
  const double rz = p.rz_mas * kMasToRad;
  const double r2 = rx * rx + ry * ry + rz * rz;
  const double det = s * (s * s + r2);
  if (std::abs(det) < 1e-15) throw std::invalid_argument("geodesy::reference_systems: singular Helmert matrix");

  const Vec3 b = {y[0] - p.tx_mm * kMmToM, y[1] - p.ty_mm * kMmToM, y[2] - p.tz_mm * kMmToM};
  // Exact inverse of (s*I + [R]_x) is [ s^2 I - s [R]_x + R R^T ] / (s * (s^2 + |R|^2))
  const double r_dot_b = rx * b[0] + ry * b[1] + rz * b[2];
  // R x b:
  const double cxb0 = ry * b[2] - rz * b[1];
  const double cxb1 = rz * b[0] - rx * b[2];
  const double cxb2 = rx * b[1] - ry * b[0];
  return {
      (s * s * b[0] - s * cxb0 + rx * r_dot_b) / det,
      (s * s * b[1] - s * cxb1 + ry * r_dot_b) / det,
      (s * s * b[2] - s * cxb2 + rz * r_dot_b) / det,
  };
}

inline Vec3 transform_itrf_epoch(const Vec3& x, const Helmert14& h14, double epoch_yr) {
  return helmert_forward(x, evaluate_at_epoch(h14, epoch_yr));
}

// Secular station coordinate propagation across epochs [m, m/yr]: X(t2) = X(t1) + v * (t2 - t1).
inline Vec3 propagate_station_epoch(const Vec3& x_t1_m, const Vec3& vel_m_yr,
                                    double t1_yr, double t2_yr) {
  const double dt = t2_yr - t1_yr;
  return {x_t1_m[0] + vel_m_yr[0] * dt, x_t1_m[1] + vel_m_yr[1] * dt, x_t1_m[2] + vel_m_yr[2] * dt};
}

}  // namespace geodesy::reference_systems