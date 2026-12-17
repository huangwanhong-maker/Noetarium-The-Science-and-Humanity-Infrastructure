#include <astronomy/stars/tracks.hpp>
#include <astronomy/stars/pulsations.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>

using namespace astronomy::stars;
using calx::verification::relative;

std::ifstream fixture(const char* name) {
  std::ifstream file(std::filesystem::path(STARS_FIXTURES) / name);
  std::string heading;
  if (!std::getline(file, heading)) throw std::runtime_error(std::string("missing stellar fixture ") + name);
  return file;
}

int main(int argc, char** argv) {
  calx::verification::Suite s;
  double astec_fundamental = 0;
  {
    auto in = fixture("astec-03c.txt"), ref = fixture("astec-03c-modes.txt");
    PulsationPoint p;
    std::vector<PulsationPoint> model;
    while (in >> p.radius >> p.mass >> p.density >> p.pressure >> p.gamma1) model.push_back(p);
    auto modes = radial_modes(model, 10);
    int k, count = 0;
    double frequency, worst = 0;
    while (ref >> k >> frequency) {
      if (k == 1) astec_fundamental = frequency;
      worst = std::max(worst, relative(modes.at(k - 1).frequency_hz().value() * 1e6, frequency));
      ++count;
    }
    s.require("complete ASTEC radial reference", count == 10 && in.eof() && ref.eof());
    s.check("first ten radial frequencies on the same ASTEC 03c profile", worst, 0.005);
  }
  constexpr double Z = 0.0142857, age = 4.57e9;
  TrackGrid mist, held_out;
  {
    std::map<double, std::vector<TrackPoint>> data;
    auto in = fixture("mist-v12-ms.txt");
    TrackPoint p;
    double mass;
    int eep;
    while (in >> mass >> eep >> p.age >> p.radius >> p.luminosity >> p.central_hydrogen)
      data[mass].push_back(p);
    s.require("complete nonrotating MIST grid", data.size() == 5 && in.eof());
    for (const auto& [m, track] : data) {
      mist.insert({m, Z, track});
      if (m != 1) held_out.insert({m, Z, track});
    }
    const auto predicted = held_out.at(1, Z, 1e9), target = mist.at(1, Z, 1e9);
    s.check("recover withheld one-solar-mass MIST radius at 1 Gyr", relative(predicted.radius, target.radius), 0.015);
    s.check("recover withheld luminosity", relative(predicted.luminosity, target.luminosity), 0.01);
    s.check("recover withheld central abundance", predicted.central_hydrogen - target.central_hydrogen, 0.006);
    const auto iso = mist.isochrone(std::array{0.8,0.9,1.,1.1,1.2}, Z, age);
    s.require("at solar age, brighter main sequence stars have depleted more hydrogen",
              std::is_sorted(iso.begin(), iso.end(), [](auto a, auto b) { return a.luminosity < b.luminosity; })
              && std::is_sorted(iso.begin(), iso.end(), [](auto a, auto b) { return a.central_hydrogen > b.central_hydrogen; }));
    bool refused = false;
    try { (void)mist.at(1.2, Z, 6e9); } catch (const std::out_of_range&) { refused = true; }
    s.require("no extrapolation through core hydrogen exhaustion", refused);
    refused = false;
    try { (void)mist.at(1.3, Z, 1e9); } catch (const std::out_of_range&) { refused = true; }
    s.require("no extrapolation in mass", refused);
    TrackGrid analytic;
    for (double m : {0.8, 1.2})
      for (double z : {0.01, 0.02})
        analytic.insert({m,z, {{0, m, std::pow(m, 3), 0.7}, {2, m * std::exp(2*z), std::pow(m, 3), 0.2}}});
    const auto middle = analytic.at(1, 0.015, 1);
    s.check("analytic age, mass and metallicity interpolation", relative(middle.radius, std::exp(0.015)), 1e-14);
  }

  const char* env = std::getenv("SCIENCE_CACHE");
  const auto path = std::filesystem::path(env ? env : SCIENCE_DATA) / "products/stellar-opacities/gs98.opacity";
  if (!std::filesystem::exists(path)) {
    s.skip("solar track needs gs98.opacity (data/products/stellar_opacities.py)");
    return s.done();
  }
  calx::scheduler::ThreadPool pool(2);
  auto options = solar_track_options();
  const auto table = std::make_shared<const Opacity>(path.string(), options.metals);
  Star sun(options, table, pool);
  bool refused = false;
  try { (void)evolve_track(sun, age, 0); } catch (const std::runtime_error&) { refused = true; }
  s.require("step budget cannot silently truncate a track", refused && sun.age() == 0);
  const auto track = evolve_track(sun, age);
  const auto present = track.at(age);
  const auto frequency = radial_modes(pulsation_profile(sun)).front().frequency_hz().value() * 1e6;
  std::printf("  4.57 Gyr R %.7f L %.7f Xc %.7f fundamental %.4f microHz\n", present.radius, present.luminosity, present.central_hydrogen, frequency);
  s.check("fixed-Z calibrated solar radius", present.radius - 1, 0.005);
  s.check("fixed-Z calibrated solar luminosity", present.luminosity - 1, 0.005);
  s.check("effective temperature agrees with evolved surface", relative(present.temperature(), sun.effective_temperature()), 2e-6);
  s.check("held-out fundamental against ASTEC 03c at 4.60 Gyr", relative(frequency, astec_fundamental), 0.02);
  s.check("held-out central hydrogen against ASTEC 03c", present.central_hydrogen - 0.36024, 0.025);
  s.require("contraction and main-sequence brightening", track.at(1e6).radius > 2 * track.at(1e8).radius &&
            track.at(1e9).luminosity < present.luminosity && track.at(1e9).central_hydrogen > present.central_hydrogen);

  // Four additional long integrations for the cross-code and resolution benchmarks.
  if (argc > 1 && std::string_view(argv[1]) == "--extended") {
    options.step = 0.5;
    options.fineness = 0.75;
    Star fine(options, table, pool);
    const auto res = evolve_track(fine, age).at(age);
    s.check("combined mesh and timestep refinement, radius", relative(res.radius, present.radius), 0.01);
    s.check("combined mesh and timestep refinement, luminosity", relative(res.luminosity, present.luminosity), 0.03);
    s.check("combined mesh and timestep refinement, central hydrogen", res.central_hydrogen - present.central_hydrogen, 0.025);
    options = solar_track_options();
    options.metals = Z;
    options.hydrogen = 1 - Z - 0.2703;
    auto matched = std::make_shared<const Opacity>(path.string(), Z);
    TrackGrid grid;
    for (const auto mass : {0.8, 1.0, 1.2}) {
      options.mass = mass;
      Star star(options, matched, pool);
      grid.insert(evolve_track(star, age));
      const auto a = grid.at(mass, Z, age), b = mist.at(mass, Z, age);
      std::printf("  %.1f Msun R %.7f L %.7f Xc %.7f\n", mass, a.radius, a.luminosity, a.central_hydrogen);
      s.check("radius against MIST at 4.57 Gyr", relative(a.radius, b.radius), 0.05);
      s.check("luminosity against MIST at 4.57 Gyr", relative(a.luminosity, b.luminosity), 0.12);
      s.check("central abundance against MIST at 4.57 Gyr", a.central_hydrogen - b.central_hydrogen, 0.08);
    }
  }
  return s.done();
}
