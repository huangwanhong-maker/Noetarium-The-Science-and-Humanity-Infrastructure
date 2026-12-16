// The motion of a satellite of the Earth under what acts on it (decision 0254 of the infrastructure).
//
// In the GCRS, seconds of TDB from an epoch: the Earth's field in spherical harmonics in the turning ITRS, the Sun and the Moon by the ephemeris, drag in an atmosphere that turns with the Earth, the Sun's radiation
// with the Earth's shadow, and the first order of general relativity (Montenbruck and Gill 2000, Satellite Orbits, ch. 3; Vallado 2013, ch. 8). Generic in the number type, so that jets give the transition matrix. Left
// out: the solid Earth's and the oceans' tides (a metre a day at low heights), the Earth's own radiation, thrust.
//
// The atmosphere is an exponential one in 28 shells (Vallado 2013, Table 8-4, after the U.S. Standard Atmosphere 1976 and CIRA-72): the mean. The air above 300 km is several times denser or thinner as the Sun is
// active or quiet, so that a decay computed with it is of the right order and no more.
//
// EarthRotation holds the ITRS against the GCRS (metrology's, with the Earth's measured orientation) at nodes ten minutes apart and turns between them evenly about one axis, to some 10⁻¹¹ rad.
//
// Checks: tests/check_satellites.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <astronomy/ephemerides/bodies.hpp>
#include <astronomy/ephemerides/spk.hpp>
#include <calx/differentiation/jet.hpp>
#include <navigation/frames/catalogue.hpp>
#include <navigation/satellites/design.hpp>
#include <physis/dynamics/transition.hpp>
#include <physis/geometry/rotation.hpp>
#include <physis/gravitation/extended_body.hpp>
#include <physis/gravitation/post_newtonian.hpp>
#include <physis/mechanics/perturbations.hpp>

namespace navigation::satellites {

using Vec3 = std::array<double, 3>;
using State = std::array<double, 6>;  // r (m), v (m/s)
using physis::geometry::Mat3;
using physis::geometry::Rotation;
using physis::gravitation::GravityField;

// ---- the Earth's field ---------------------------------------------------------------------------------------------

// EGM96 to degree and order 4 (Lemoine et al. 1998), tide-free.
inline GravityField egm96_4() {
  auto f = GravityField::point(3.986004415e14, 6378136.3, 4);
  f.set(2, 0, -0.484165371736e-3), f.set(2, 1, -0.186987635955e-9, 0.119528012031e-8), f.set(2, 2, 0.243914352398e-5, -0.140016683654e-5);
  f.set(3, 0, 0.957254173792e-6), f.set(3, 1, 0.202998882184e-5, 0.248513158716e-6), f.set(3, 2, 0.904627768605e-6, -0.619025944205e-6), f.set(3, 3, 0.721072657057e-6, 0.141435626958e-5);
  f.set(4, 0, 0.539873863789e-6), f.set(4, 1, -0.536321616971e-6, -0.473440265853e-6), f.set(4, 2, 0.350694105785e-6, 0.662671572540e-6);
  f.set(4, 3, 0.990771803829e-6, -0.200928369177e-6), f.set(4, 4, -0.188560802735e-6, 0.308853169333e-6);
  return f;
}
// A field in ICGEM's format, to a degree.
inline GravityField read_gfc(const std::string& path, int to_degree) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("navigation::satellites::read_gfc: cannot read " + path);
  auto number = [](std::string s) { for (char& c : s) if (c == 'D' || c == 'd') c = 'e'; return std::stod(s); };
  double gm = 0, radius = 0;
  int degree = -1;
  std::string line, key;
  std::optional<GravityField> f;
  while (std::getline(in, line)) {
    std::istringstream w(line);
    if (!(w >> key)) continue;
    if (!f) {
      std::string v;
      if (key == "earth_gravity_constant" || key == "gravity_constant") w >> v, gm = number(v);
      else if (key == "radius") w >> v, radius = number(v);
      else if (key == "max_degree") w >> degree;
      else if (key.rfind("end_of_head", 0) == 0) {
        if (!(gm > 0 && radius > 0 && degree >= 0)) throw std::runtime_error("navigation::satellites::read_gfc: the header lacks a constant, a radius or a degree");
        f = GravityField::point(gm, radius, std::min(to_degree, degree));
      }
    } else if (key == "gfc" || key == "gfct") {
      int n, m;
      std::string c, s;
      if (!(w >> n >> m >> c >> s)) throw std::runtime_error("navigation::satellites::read_gfc: a row cut short");
      if (n <= f->degree) f->set(n, m, number(c), number(s));
    }
  }
  if (!f) throw std::runtime_error("navigation::satellites::read_gfc: no end_of_head");
  return *f;
}

// ---- the air ----------------------------------------------------------------------------------------------------------

struct Shell { double base, density, scale; };  // km, kg/m³, km
inline constexpr std::array<Shell, 28> SHELLS{{{0, 1.225, 7.249}, {25, 3.899e-2, 6.349}, {30, 1.774e-2, 6.682}, {40, 3.972e-3, 7.554}, {50, 1.057e-3, 8.382}, {60, 3.206e-4, 7.714}, {70, 8.770e-5, 6.549},
                                               {80, 1.905e-5, 5.799}, {90, 3.396e-6, 5.382}, {100, 5.297e-7, 5.877}, {110, 9.661e-8, 7.263}, {120, 2.438e-8, 9.473}, {130, 8.484e-9, 12.636}, {140, 3.845e-9, 16.149},
                                               {150, 2.070e-9, 22.523}, {180, 5.464e-10, 29.740}, {200, 2.789e-10, 37.105}, {250, 7.248e-11, 45.546}, {300, 2.418e-11, 53.628}, {350, 9.518e-12, 53.298},
                                               {400, 3.725e-12, 58.515}, {450, 1.585e-12, 60.828}, {500, 6.967e-13, 63.822}, {600, 1.454e-13, 71.835}, {700, 3.614e-14, 88.667}, {800, 1.170e-14, 124.64},
                                               {900, 5.245e-15, 181.05}, {1000, 3.019e-15, 268.00}}};
template <class T>
inline T air_density(const T& height) {  // m
  using std::exp;
  const double km = calx::differentiation::value(height) / 1e3;
  std::size_t k = SHELLS.size() - 1;
  while (k > 0 && SHELLS[k].base > km) k--;
  return SHELLS[k].density * exp(-1.0 * (height / 1e3 - SHELLS[k].base) / SHELLS[k].scale);
}

// ---- the Earth's turning ------------------------------------------------------------------------------------------------

class EarthRotation {
 public:
  // itrs_from_gcrs(t): the rotation at t seconds from the epoch; nodes every `step` seconds over [from, to].
  template <class F>
  EarthRotation(F&& itrs_from_gcrs, double from, double to, double step = 600) : start_(from), step_(step) {
    for (double t = from; t < to + 2 * step; t += step) nodes_.push_back(itrs_from_gcrs(t));
  }
  // Even turning about the pole of the GCRS, from an angle at the epoch.
  static EarthRotation uniform(double angle, double from, double to, double rate = EARTH.rotation) {
    return EarthRotation([=](double t) { return Rotation::about(Vec3{0, 0, 1}, -(angle + rate * t)); }, from, to);
  }
  Rotation at(double t) const {
    const double u = (t - start_) / step_;
    const std::size_t k = static_cast<std::size_t>(std::max(0.0, std::floor(u)));
    if (u < -1e-9 || k + 1 >= nodes_.size()) throw std::out_of_range("navigation::satellites::EarthRotation: outside the span it was made for");
    return slerp(nodes_[k], nodes_[k + 1], u - static_cast<double>(k));
  }

 private:
  double start_, step_;
  std::vector<Rotation> nodes_;
};

// ---- the field of forces ---------------------------------------------------------------------------------------------------

struct Forces {
  GravityField gravity = egm96_4();
  std::shared_ptr<const EarthRotation> rotation;       // needed by tesseral harmonics and drag
  std::shared_ptr<const astronomy::ephemerides::Spk> ephemeris;  // for the Sun and the Moon
  double epoch = 0;                                    // TDB seconds past J2000 of t = 0
  bool sun = true, moon = true, relativity = true;     // the first two with an ephemeris
  double drag = 0;                                     // C_D A/m, m²/kg
  double radiation = 0;                                // C_R A/m, m²/kg

  template <class T>
  std::array<T, 6> operator()(double t, const std::array<T, 6>& s) const {
    using std::sqrt;
    namespace me = physis::mechanics;
    const std::array<T, 3> r{s[0], s[1], s[2]}, v{s[3], s[4], s[5]};
    Mat3 R{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    if (rotation) R = rotation->at(t).matrix();
    else if (drag > 0) throw std::logic_error("navigation::satellites::Forces: drag needs the Earth's rotation");
    auto into = [&](const std::array<T, 3>& a) { std::array<T, 3> b; for (std::size_t i = 0; i < 3; i++) b[i] = R[i][0] * a[0] + R[i][1] * a[1] + R[i][2] * a[2]; return b; };
    auto back = [&](const std::array<T, 3>& a) { std::array<T, 3> b; for (std::size_t i = 0; i < 3; i++) b[i] = R[0][i] * a[0] + R[1][i] * a[1] + R[2][i] * a[2]; return b; };
    const auto e = into(r);
    auto a = back(physis::gravitation::attraction<T>(gravity, e).acceleration);
    auto add = [&](const std::array<T, 3>& b) { for (std::size_t i = 0; i < 3; i++) a[i] = a[i] + b[i]; };
    if (ephemeris && (sun || moon || radiation > 0)) {
      const Vec3 to_sun = ephemeris->state(10, 399, epoch + t).position;
      if (sun) add(me::third_body_acceleration<T>(r, to_sun, astronomy::ephemerides::BODIES[0].gm));
      if (moon) add(me::third_body_acceleration<T>(r, ephemeris->state(301, 399, epoch + t).position, astronomy::ephemerides::BODIES[4].gm));
      if (radiation > 0) {
        using calx::differentiation::value;
        const double lit = me::sunlight({value(r[0]), value(r[1]), value(r[2])}, to_sun, 6378136.3, 6.957e8);
        if (lit > 0) {
          const std::array<T, 3> d{r[0] - to_sun[0], r[1] - to_sun[1], r[2] - to_sun[2]};
          const T n2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2], k = lit * 4.56e-6 * 149597870700.0 * 149597870700.0 * radiation / (n2 * sqrt(n2));
          add({k * d[0], k * d[1], k * d[2]});
        }
      }
    }
    if (relativity) add(physis::gravitation::relativistic_acceleration<T>(r, v, gravity.gm));
    if (drag > 0) {
      // Over the ellipsoid, the height along the radius: to some metres.
      const T n = sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]), c = e[2] / n;
      const T height = n - 6378137.0 * (1.0 - 0.0033528107 * c * c);
      const Vec3 pole{R[2][0], R[2][1], R[2][2]};
      const double w = EARTH.rotation;
      const std::array<T, 3> u{v[0] - w * (pole[1] * r[2] - pole[2] * r[1]), v[1] - w * (pole[2] * r[0] - pole[0] * r[2]), v[2] - w * (pole[0] * r[1] - pole[1] * r[0])};
      add(me::drag_acceleration<T>(u, air_density<T>(height), drag));
    }
    return {v[0], v[1], v[2], a[0], a[1], a[2]};
  }
};
inline const physis::dynamics::FlowOptions ORBIT_PRECISION{1e-6, 1e-12};

// The Earth's rotation over a span from metrology's frames.
inline EarthRotation earth_rotation(const frames::Catalogue& c, const metrology::time::TimeScales& ts, double epoch, double from, double to, double step = 600) {
  return EarthRotation([&](double t) {
    const auto i = ts.instant({metrology::time::J2000, (epoch + t) / metrology::time::DAY}, metrology::time::Scale::TDB);
    return Rotation::from_matrix(c.graph().transform("GCRS", "ITRS", i).r);
  }, from, to, step);
}

}  // namespace navigation::satellites
