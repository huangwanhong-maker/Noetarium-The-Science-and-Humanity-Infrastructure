// How opaque the matter of a star is: the Rosseland mean of its absorption of light, with the electrons' conduction, from tables.
//
// The tables are the data library's (data/products/stellar_opacities.py): OPAL's (Iglesias and Rogers 1996, ApJ 464, 943) above some 10⁴ K and Ferguson
// and his colleagues' (2005, ApJ 623, 585) below, for Grevesse and Sauval's mixture of metals; and the conduction of electrons (Cassisi et al. 2007, ApJ
// 661, 1094). log κ is read in log T and log R, R = ρ/(T/10⁶)³ in g/cm³, by monotone cubics, in X by a parabola through the three nearest tables or a blend of
// two such, and in Z linearly in κ once for all, when the star's Z is set. Conduction, K in W/(m K), counts as an opacity 16σT³/(3ρK), and the two flows add:
//
//   1/κ = 1/κ_light + 1/κ_electrons.                                                                           (1)
//
// Beyond the tables' edges the last row is held: log R below −8 (there κ is scattering), above 1 (there electrons carry the heat) or log T below 3.
//
// Units: SI, κ in m²/kg.
//
// Checks: tests/check_evolution.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/approximation/table.hpp>
#include <physis/radiation/black_body.hpp>
#include <physis/thermodynamics/stellar_matter.hpp>

namespace astronomy::stars {

class Opacity {
 public:
  Opacity(const std::string& path, double metals) : metals_(metals) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Opacity: no file " + path + " (python data/products/stellar_opacities.py makes it)");
    std::string line;
    std::getline(in, line);
    if (line != "noetarium.opacity/1") throw std::runtime_error("Opacity: " + path + " is not of the form noetarium.opacity/1");
    std::map<std::string, std::vector<double>> head;
    while (std::getline(in, line) && line != "end") { std::istringstream s(line); std::string key; s >> key; double v; while (s >> v) head[key].push_back(v); }
    const auto &z = head["z"], &t = head["log_t"], &r = head["log_r"], &q = head["log_charge"], &ct = head["conduction_log_t"], &cr = head["conduction_log_rho"];
    x_ = head["x"];
    if (z.empty() || metals < z.front() || metals > z.back()) throw std::domain_error("Opacity: a share of metals the tables hold");
    const auto read = [&](std::size_t n) { std::vector<float> v(n); in.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(4 * n)); if (!in) throw std::runtime_error("Opacity: the file ends early"); return v; };
    const auto k = read(z.size() * x_.size() * t.size() * r.size()), c = read(q.size() * ct.size() * cr.size());
    const std::size_t i = std::min(z.size() - 2, static_cast<std::size_t>(std::upper_bound(z.begin(), z.end(), metals) - z.begin()) - 1), cells = t.size() * r.size();
    const double w = (metals - z[i]) / (z[i + 1] - z[i]);
    for (std::size_t j = 0; j < x_.size(); j++) {
      std::vector<double> one(cells);
      for (std::size_t n = 0; n < cells; n++) one[n] = std::log10((1 - w) * std::pow(10.0, k[(i * x_.size() + j) * cells + n]) + w * std::pow(10.0, k[((i + 1) * x_.size() + j) * cells + n]));
      light_.emplace_back(t, r, std::move(one));
    }
    charge_ = q;
    for (std::size_t j = 0; j < q.size(); j++) {
      const auto from = c.begin() + static_cast<std::ptrdiff_t>(j * ct.size() * cr.size());
      conduction_.emplace_back(ct, cr, std::vector<double>(from, from + static_cast<std::ptrdiff_t>(ct.size() * cr.size())));
    }
  }
  double metals() const { return metals_; }

  double light(double hydrogen, double rho, double T) const {
    const double lt = std::log10(T), lr = std::log10(1e-3 * rho) - 3 * lt + 18, t = clamp(lt, light_[0].x()), r = clamp(lr, light_[0].y());
    const double x = std::clamp(hydrogen, 0.0, x_.back());
    const std::size_t i = std::min(x_.size() - 2, static_cast<std::size_t>(std::upper_bound(x_.begin(), x_.end(), x) - x_.begin()) - 1);
    const double u = (x - x_[i]) / (x_[i + 1] - x_[i]);
    std::array<double, 4> v{};
    for (std::size_t n = 0; n < 4; n++) if (i + n >= 1 && i + n - 1 < x_.size()) v[n] = light_[i + n - 1].value(t, r).z;
    const auto parabola = [&](std::size_t a) {  // through tables i − 1 + a …, by Lagrange
      const double p = x_[i + a - 1], q = x_[i + a], s = x_[i + a + 1];
      return v[a] * (x - q) * (x - s) / ((p - q) * (p - s)) + v[a + 1] * (x - p) * (x - s) / ((q - p) * (q - s)) + v[a + 2] * (x - p) * (x - q) / ((s - p) * (s - q));
    };
    const bool left = i > 0, right = i + 2 < x_.size();
    const double lk = left && right ? (1 - u) * parabola(0) + u * parabola(1) : right ? parabola(1) : parabola(0);
    return 0.1 * std::pow(10.0, lk);
  }
  double conduction(const physis::thermodynamics::Mixture& m, double rho, double T) const {  // W/(m K), at the charge ΣnZ²/ΣnZ by which the ions scatter
    const double z = std::clamp(std::log10((m.hydrogen + 4 * m.helium + m.heavy_squares) / m.electrons()), 0.0, charge_.back());
    const double t = clamp(std::log10(T), conduction_[0].x()), r = clamp(std::log10(1e-3 * rho), conduction_[0].y());
    const std::size_t i = std::min(charge_.size() - 2, static_cast<std::size_t>(std::upper_bound(charge_.begin(), charge_.end(), z) - charge_.begin()) - 1);
    const double u = (z - charge_[i]) / (charge_[i + 1] - charge_[i]);
    return 1e-5 * std::pow(10.0, (1 - u) * conduction_[i].value(t, r).z + u * conduction_[i + 1].value(t, r).z);
  }
  double operator()(const physis::thermodynamics::Mixture& m, double hydrogen, double rho, double T) const {  // (1)
    return 1 / (1 / light(hydrogen, rho, T) + 3 * rho * conduction(m, rho, T) / (16 * physis::radiation::stefan_boltzmann * T * T * T));
  }

 private:
  static double clamp(double v, const std::vector<double>& g) { return std::clamp(v, g.front(), g.back()); }
  double metals_;
  std::vector<double> x_, charge_;
  std::vector<calx::approximation::Table> light_, conduction_;
};

}  // namespace astronomy::stars
