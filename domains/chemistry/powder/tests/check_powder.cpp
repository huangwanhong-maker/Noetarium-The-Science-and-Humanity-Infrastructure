#include <chemistry/powder/powder.hpp>
#include <calx/verification/check.hpp>

#include <limits>
#include <numeric>

namespace {
using calx::verification::Suite;
using namespace chemistry::powder;
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> void rejects(Suite& suite, std::string_view name, F f) {
  bool caught = false;
  try { f(); } catch (const E&) { caught = true; }
  suite.require(name, caught);
}

void metric(Suite& s) {
  const Lattice hex({3, 3, 5, 90, 90, 120});
  s.check("hexagonal volume", hex.volume() - 45 * std::sqrt(.75), 1e-13);
  s.check("basal spacing", hex.spacing({0, 0, 2}) - 2.5, 2e-15);
  for (int h = -2; h <= 2; ++h)
    for (int k = -2; k <= 2; ++k) {
      const double expected = 4. * (h*h + h*k + k*k) / 27 + 9. / 25;
      s.check("hexagonal reciprocal metric", 1 / std::pow(hex.spacing({h, k, 3}), 2) - expected, 3e-15);
    }
  // Direct lattice vectors (2,0,0), (1,3,0), (-1,1,4).
  auto angle = [](double cosine) { return std::acos(cosine) / degree; };
  const Lattice oblique({2, std::sqrt(10.), std::sqrt(18.), angle(2 / std::sqrt(180.)),
                         angle(-1 / std::sqrt(18.)), angle(1 / std::sqrt(10.))});
  s.check("triclinic volume", oblique.volume() - 24, 1e-13);
  s.check("reciprocal to (1,2,-1)", oblique.spacing({2,7,-3}) - 1/std::sqrt(6.), 1e-15);
  rejects(s, "origin", [&] { hex.spacing({}); });
  rejects(s, "impossible angles", [&] { Lattice x({2,2,3,30,30,120}); });
  rejects(s, "negative length", [&] { Lattice x({2,2,-1}); });
  rejects(s, "nan angle", [&] { Lattice x({2,2,1,nan_value}); });
}

void scattering(Suite& s) {
  const Cell cell{2, 2, 2};
  const std::array beam{Radiation{1}};
  const std::array primitive{Site{{0, 0, 0}, 2}};
  const std::array body{primitive[0], Site{{.5, .5, .5}, 2}};
  const std::array face{primitive[0], Site{{.5, .5, 0}, 2}, Site{{.5, 0, .5}, 2}, Site{{0, .5, .5}, 2}};
  const auto p = lines(cell, primitive, beam, 27, 31);
  s.require("cubic first shell multiplicity", p.size() == 6);
  s.check("first-order Bragg angle", p.front().two_theta - 28.95502437185985, 1e-12);
  const double lp = (1 + .875 * .875) / (2 * .0625 * std::sqrt(1-.0625));
  s.check("unpolarized point source", p.front().area - 4 * lp, 1e-12);
  const auto b = lines(cell, body, beam, 20, 52);
  s.require("all signed families with squared norm one through three", b.size() == 26);
  for (const auto& line : b) {
    const auto [i,j,k] = line.hkl;
    if ((i+j+k) % 2 != 0) s.check("body-centering extinction", line.area, 1e-24);
    else s.require("body-centering allowed reflection", line.area > 1);
  }
  const auto f = lines(cell, face, beam, 20, 52);
  s.require("face-centered first allowed multiplicity", std::count_if(f.begin(), f.end(),
            [](Line line){return line.area > 1e-12;}) == 8);
  const std::array shifted{Site{{.1,.2,.3}, 2}, Site{{.6,.7,.8}, 2}};
  const auto translated = lines(cell, shifted, beam, 20, 52);
  for (std::size_t i = 0; i < b.size(); ++i)
    s.check("origin invariance", translated[i].area - b[i].area, 2e-12);
  const std::array attenuated{Site{{0, 0, 0}, 1, {{2, 8}}, .5, 4}};
  const auto measured = lines(cell, attenuated, beam, 27, 31);
  s.check("form factor, occupancy and Debye-Waller",
          measured.front().area - lp * std::pow(.5 * (1 + 2 * std::exp(-.5)) * std::exp(-.25), 2), 1e-12);
  const auto pair = lines(cell, primitive, std::array{Radiation{1}, Radiation{1, .5}}, 27, 31);
  double total = 0;
  for (const auto& line : pair) total += line.area;
  s.check("incoherent source weights", total - 6 * 1.5 * 4 * lp, 2e-12);
  s.require("no accessible reflections", lines(cell, primitive, std::array{Radiation{7}}, 1, 170).empty());
  rejects(s, "bad occupancy", [&] { lines(cell, std::array{Site{{},1,{},2}}, beam, 5, 60); });
  rejects(s, "bad source", [&] { lines(cell, body, std::array{Radiation{0}}, 5, 60); });
  rejects(s, "degenerate support", [&] { lines(cell, body, beam, 15, 15); });
  rejects<std::length_error>(s, "excessive reciprocal grid", [&] { lines({500,1,1}, body, beam, 5, 60); });
}

void profiles(Suite& s) {
  const std::array peak{Line{40, 3}};
  const Vector edges{30, 39, 40, 41, 50};
  auto lorentz = integrate(edges, peak, {0,0,4,1});
  s.check("quarter area within one half width", lorentz[1] - .75, 1e-14);
  s.check("Lorentzian symmetry", lorentz[0] - lorentz[3], 1e-14);
  s.check("finite tail loss", std::accumulate(lorentz.begin(), lorentz.end(), 0.) - 6 * std::atan(10.)/std::numbers::pi,
          1e-14);
  auto normal = integrate(edges, peak, {0,0,4,0});
  s.check("Gaussian half width", normal[1] * 2 - 3 * std::erf(std::sqrt(std::log(2.))), 1e-14);
  auto combined = integrate(Vector{39,41}, peak, {0,0,4,.25});
  s.check("mixture and exact rebinning", combined[0] - 2*(.75 * normal[1] + .25 * lorentz[1]), 1e-14);
  auto pair = integrate(Vector{40,42}, std::array{peak[0], peak[0]}, {0,0,4,.25,1});
  s.check("zero shift and unresolved double intensity", pair[0] - 2 * combined[0], 1e-14);
  const auto width = integrate(Vector{89,91}, std::array{Line{90, 1}}, {2,-1,3,1});
  s.check("angular width law", width[0] - .5, 1e-14);
  const auto tail = integrate(Vector{110,111}, std::array{Line{40,1}}, {0,0,100,0});
  s.require("small positive Gaussian tail", tail[0] > 0 && tail[0] < 1e-40);
  rejects(s, "duplicate edge", [&] { integrate(Vector{10,10}, peak, {0,0,1,0}); });
  rejects(s, "invalid mixing", [&] { integrate(edges, peak, {0,0,1,-.1}); });
  rejects(s, "invalid area", [&] { integrate(edges, std::array{Line{90,-1}}, {0,0,1,.5}); });
  rejects<std::domain_error>(s, "negative width squared", [&] { integrate(edges, peak, {0,-10,1,0}); });
}
} // namespace
int main() {
  Suite suite;
  metric(suite);
  scattering(suite);
  profiles(suite);
  return suite.done();
}
