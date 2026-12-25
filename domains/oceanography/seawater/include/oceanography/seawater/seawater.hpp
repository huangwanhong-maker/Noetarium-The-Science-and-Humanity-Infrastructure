// Oceanography — Seawater Thermodynamics, Buoyancy Stratification & Acoustics:
// Exact UNESCO EOS-80 seawater density rho(S, T, p_dbar) (Millero & Poisson 1981 + secant bulk modulus),
// Bryden (1973) adiabatic lapse rate & potential temperature theta, Brunt-Vaisala buoyancy frequency N^2,
// Millero (1978) seawater freezing point T_f(S, p), and Mackenzie (1981) sound speed reproducing the SOFAR channel.
//
// Pure header-only C++20, zero I/O, exact SI / oceanographic conventions. (ADR 0059, ADR 0286)

#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace oceanography::seawater {

inline constexpr double GRAVITY_G = 9.80665;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("oceanography::seawater: ") + what);
}
}  // namespace detail

// UNESCO (1983) / Millero & Poisson (1981) 1-atmosphere pure-water & seawater density rho(S, T, 0) (kg / m^3).
inline double density_1atm_kg_m3(double salinity_psu, double temp_C) {
  detail::require(salinity_psu >= 0.0 && salinity_psu <= 45.0 && temp_C >= -3.0 && temp_C <= 42.0,
                  "salinity or temperature out of EOS-80 range");
  const double t = temp_C;
  const double t2 = t * t, t3 = t2 * t, t4 = t3 * t, t5 = t4 * t;
  const double rho_w = 999.842594 + 6.793952e-2 * t - 9.095290e-3 * t2 +
                       1.001685e-4 * t3 - 1.120083e-6 * t4 + 6.536332e-9 * t5;
  const double A = 8.24493e-1 - 4.0899e-3 * t + 7.6438e-5 * t2 - 8.2467e-7 * t3 + 5.3875e-9 * t4;
  const double B = -5.72466e-3 + 1.0227e-4 * t - 1.6546e-6 * t2;
  const double C = 4.8314e-4;
  return rho_w + A * salinity_psu + B * std::pow(salinity_psu, 1.5) + C * salinity_psu * salinity_psu;
}

// UNESCO (1983) full seawater density rho(S, T, p_dbar) including secant bulk modulus K(S, T, p) (p in dbar, 10 dbar = 1 bar).
inline double density_kg_m3(double salinity_psu, double temp_C, double pressure_dbar = 0.0) {
  detail::require(pressure_dbar >= 0.0 && pressure_dbar <= 12000.0, "pressure out of oceanic range");
  const double rho0 = density_1atm_kg_m3(salinity_psu, temp_C);
  if (pressure_dbar == 0.0) return rho0;
  const double p = pressure_dbar * 0.1;  // bar
  const double t = temp_C;
  const double t2 = t * t, t3 = t2 * t, t4 = t3 * t;
  const double s = salinity_psu;
  const double s15 = std::pow(s, 1.5);

  const double Kw = 19652.21 + 148.4206 * t - 2.327105 * t2 + 1.360477e-2 * t3 - 5.155288e-5 * t4;
  const double K0 = Kw + s * (54.6746 - 0.603459 * t + 1.09987e-2 * t2 - 6.1670e-5 * t3) +
                    s15 * (7.944e-2 + 1.6483e-2 * t - 5.3009e-4 * t2);
  const double Aw = 3.239908 + 1.43713e-3 * t + 1.16092e-4 * t2 - 5.77905e-7 * t3;
  const double A = Aw + s * (2.2838e-3 - 1.0981e-5 * t - 1.6078e-6 * t2) + 1.91075e-4 * s15;
  const double Bw = 8.50935e-5 - 6.12293e-6 * t + 5.2787e-8 * t2;
  const double B = Bw + s * (-9.9348e-7 + 2.0816e-8 * t + 9.1697e-10 * t2);
  const double K = K0 + A * p + B * p * p;
  return rho0 / (1.0 - p / K);
}

// Bryden (1973, Deep-Sea Res. 20:401) adiabatic temperature gradient Gamma(S, T, p_dbar) (deg C / dbar).
inline double adiabatic_lapse_rate_C_dbar(double salinity_psu, double temp_C, double pressure_dbar) {
  const double ds = salinity_psu - 35.0;
  const double t = temp_C, p = pressure_dbar;
  return (3.5803e-5 + 8.5258e-6 * t - 6.8360e-8 * t * t + 6.6228e-10 * t * t * t) +
         ds * (1.8932e-6 - 4.2393e-8 * t) +
         p * (1.8741e-8 - 6.7795e-10 * t + 8.7330e-12 * t * t - 5.4481e-14 * t * t * t +
              ds * (-1.1351e-10 + 2.7759e-12 * t)) +
         p * p * (-4.6206e-13 + 1.8676e-14 * t - 2.1687e-16 * t * t);
}

// Fofonoff (1977) RK4 potential temperature theta(S, T, p -> p_ref) (deg C).
inline double potential_temperature_C(double salinity_psu, double temp_C, double pressure_dbar, double p_ref_dbar = 0.0) {
  const double h = p_ref_dbar - pressure_dbar;
  const double k1 = h * adiabatic_lapse_rate_C_dbar(salinity_psu, temp_C, pressure_dbar);
  const double t1 = temp_C + 0.5 * k1;
  const double k2 = h * adiabatic_lapse_rate_C_dbar(salinity_psu, t1, pressure_dbar + 0.5 * h);
  const double t2 = temp_C + 0.5 * k2;
  const double k3 = h * adiabatic_lapse_rate_C_dbar(salinity_psu, t2, pressure_dbar + 0.5 * h);
  const double t3 = temp_C + k3;
  const double k4 = h * adiabatic_lapse_rate_C_dbar(salinity_psu, t3, p_ref_dbar);
  return temp_C + (k1 + 2.0 * k2 + 2.0 * k3 + k4) / 6.0;
}

// Brunt-Vaisala squared buoyancy frequency N^2 (s^-2) between an upper and deeper water parcel (z_deep > z_shallow > 0).
inline double brunt_vaisala_N2(double rho_shallow, double rho_deep, double dz_m) {
  detail::require(rho_shallow > 900.0 && rho_deep > 900.0 && dz_m > 0.0, "invalid stratification inputs");
  const double rho_mean = 0.5 * (rho_shallow + rho_deep);
  return (GRAVITY_G / rho_mean) * ((rho_deep - rho_shallow) / dz_m);
}

// Millero (1978) / UNESCO freezing point of seawater T_f(S, p_dbar) (deg C).
inline double freezing_point_C(double salinity_psu, double pressure_dbar = 0.0) {
  detail::require(salinity_psu >= 0.0 && pressure_dbar >= 0.0, "invalid freezing point inputs");
  return -0.0575 * salinity_psu + 1.710523e-3 * std::pow(salinity_psu, 1.5) -
         2.154996e-4 * salinity_psu * salinity_psu - 7.53e-4 * pressure_dbar;
}

// Mackenzie (1981, J. Acoust. Soc. Am. 70:807) 9-term seawater sound speed c(T, S, depth_m) (m / s).
inline double sound_speed_m_s(double temp_C, double salinity_psu, double depth_m = 0.0) {
  detail::require(temp_C >= -2.0 && temp_C <= 35.0 && salinity_psu >= 0.0 && salinity_psu <= 45.0 && depth_m >= 0.0,
                  "sound speed arguments out of range");
  const double t = temp_C, s = salinity_psu, d = depth_m;
  return 1448.96 + 4.591 * t - 5.304e-2 * t * t + 2.374e-4 * t * t * t +
         1.340 * (s - 35.0) + 1.630e-2 * d + 1.675e-7 * d * d -
         1.025e-2 * t * (s - 35.0) - 7.139e-13 * t * d * d * d;
}

}  // namespace oceanography::seawater
