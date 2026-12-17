#include <navigation/satellites/short_arc.hpp>
#include <astronomy/ephemerides/spk.hpp>
#include <calx/verification/check.hpp>
#include <cstdlib>
#include <filesystem>
#include <string>

using namespace navigation::satellites;
namespace pm = physis::mechanics;
using namespace physis::geometry::operators;
using pm::Vec3;

static bool invalid(auto function) {
  try { function(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  // An independent circular orbit, with the observer at the pole of a rotating sphere. The first line of
  // sight is almost parallel to z. No angular coordinate or Kepler propagation generates the data.
  constexpr double gm = 3.986004418e14, radius = 9e6, earth = 6.37e6;
  const double n = std::sqrt(gm / radius) / radius;
  auto observe = [&](double t) {
    const Vec3 observer{0,0,earth}, r{radius*std::sin(n*t),0,radius*std::cos(n*t)};
    return OpticalSample{t,observer,r-observer,1e-5};
  };
  const Vec3 v0{};
  std::vector<OpticalSample> track, later;
  for (int j = 0; j <= 8; ++j) track.push_back(observe(2*j));
  for (int j = 0; j < 5; ++j) later.push_back(observe(150+10*j));
  std::vector<RangeCell> grid;
  for (double offset : {-2e5,0.,2e5})
    for (double speed : {-500.,0.,500.}) grid.push_back({radius-earth+offset,speed});
  const auto fit = systematic_ranging(track,v0,gm,grid);
  s.require("short arc retains multiple plausible cells", std::count_if(fit.hypotheses.begin(),fit.hypotheses.end(),
            [](const auto& h) { return h.weight > 0.02; }) >= 2);
  double total = 0, range_error = 0, rate_error = 0;
  for (const auto& h : fit.hypotheses) {
    const auto r = h.position - track.front().observer;
    total += h.weight;
    range_error = std::max(range_error,std::abs(pm::norm(r) - h.cell.range));
    rate_error = std::max(rate_error,std::abs(pm::dot(r,h.velocity-v0) / pm::norm(r) - h.cell.rate));
  }
  s.check("profile weights normalised", total-1, 1e-14);
  s.check("range constraints",range_error,1e-8,"m");
  s.check("range-rate constraints",rate_error,1e-10,"m/s");
  s.check("highest weight range", fit.best().cell.range - (radius-earth),1e-8,"m");
  s.check("highest weight transverse velocity",pm::norm(fit.best().velocity - Vec3{radius*n,0,0}),1e-5,"m/s");
  const auto validation = score_followup(fit,later);
  s.check("withheld directions over ten times beyond the fit interval",validation.angular_rms,1e-9,"rad");
  s.require("competing ranges diverge on the withheld arc",
            *std::max_element(validation.hypothesis_rms.begin(),validation.hypothesis_rms.end()) > 1e-3);
  auto wrong = later;
  for (auto& sample : wrong) sample.sight[1] += 3000;
  s.require("independent follow-up penalises wrong directions", score_followup(fit,wrong).log_score < validation.log_score - 100);
  const std::array<RangeCell,2> same{{{radius-earth,0,1},{radius-earth,0,3}}};
  const auto duplicate = systematic_ranging(track,v0,gm,same);
  s.check("identical cells preserve input mass ratio",duplicate.best().weight-0.75,1e-14);
  const auto hold = score_followup(duplicate,later);
  s.check("coincident predictions give the single-orbit Gaussian density",
          hold.log_score + later.size() * std::log(2*std::numbers::pi*1e-10),1e-8);
  auto contaminated = track;
  contaminated[2].sight[1] += 1400;
  const auto gaussian = systematic_ranging(contaminated,v0,gm,same);
  const auto robust = systematic_ranging(contaminated,v0,gm,same,4);
  s.require("two-dimensional Student fit resists a gross optical outlier",
            score_followup(robust,later).angular_rms < 0.05 * score_followup(gaussian,later).angular_rms);
  s.require("training epochs cannot score the fit",invalid([&] { score_followup(fit,track); }));
  s.require("negative range refused",invalid([&] { systematic_ranging(track,v0,gm,std::array{RangeCell{-1,0}}); }));
  track.back().sigma = 0;
  s.require("zero angular uncertainty refused",invalid([&] { systematic_ranging(track,v0,gm,grid); }));

  const char* env = std::getenv("SCIENCE_CACHE");
  const std::string path = (env ? std::string(env) : std::string(NAVIGATION_ROOT "/../../data/cache")) + "/jpl-de440s/de440s.bsp";
  if (!std::filesystem::exists(path)) {
    s.skip("held-out Mercury directions need DE440s");
    return s.done();
  }
  const auto spk = astronomy::ephemerides::Spk::read(path);
  track.clear();
  later.clear();
  auto sample = [&](double t) {
    return OpticalSample{t,spk.state(399,10,t).position,spk.state(1,399,t).position,2e-6};
  };
  for (int j = 0; j <= 8; ++j) track.push_back(sample(j*1800));
  for (int j = 1; j <= 6; ++j) later.push_back(sample(14400+j*7200));
  // A fixed broad support in topocentric range and rate, independent of the target state.
  grid.clear();
  for (double range = 8e10; range <= 2.4e11; range += 5e9)
    for (double rate = -60000; rate <= 60000; rate += 2500) grid.push_back({range,rate});
  const auto mercury = systematic_ranging(track,spk.state(399,10,0).velocity,1.3271244004127942e20,grid);
  const auto withheld = score_followup(mercury,later);
  s.require("Mercury, independent DE440s track retained",mercury.hypotheses.size() > 1400);
  s.check("Mercury, geocentric geometric directions over next twelve hours",withheld.angular_rms,1e-5,"rad");
  return s.done();
}
