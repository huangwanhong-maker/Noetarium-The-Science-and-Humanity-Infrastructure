#include <navigation/interplanetary/encounter.hpp>
#include <calx/verification/check.hpp>
#include <fstream>
#include <numbers>

using namespace navigation::interplanetary;
using mechanics::norm;

int main() {
  calx::verification::Suite s;
  const Body first{"inner","inner",1,1,1e-3,0,0}, second{"outer","outer",2,2,8e-4,0,0};
  const Planets planets([](const Body& b, double t) {
    const double a = b.naif == 1 ? 1 : 1.55, n = std::sqrt((1+b.gm)/(a*a*a)), u = n*t + (b.naif == 1 ? 0 : 0.51);
    return Motion{{a*std::cos(u),a*std::sin(u),0},{-n*a*std::sin(u),n*a*std::cos(u),0}};
  },1);
  const Motion x{{.91,-.24,.014},{.24,1.42,-.003}};
  const std::vector<Perturber> bodies{{first,0.075},{second,0.08}};
  std::ifstream data(NAVIGATION_ROOT "/interplanetary/tests/fixtures/encounter_reference.txt");
  Motion expected;
  double epoch, separation;
  for (double& v : expected.position) data >> v;
  for (double& v : expected.velocity) data >> v;
  if (!s.require("independent Radau integration fixture",bool(data >> epoch >> separation))) return s.done();
  auto error = [&](const EncounterFlight& r) { return norm(r.end.position - expected.position); };
  const auto a = encounter_flight(planets,bodies,x,0,1,{0.025});
  const auto b = encounter_flight(planets,bodies,x,0,1,{0.0125});
  const auto c = encounter_flight(planets,bodies,x,0,1,{0.00625});
  const auto fine = encounter_flight(planets,bodies,x,0,1,{0.0015625});
  s.require("enter and leave the adaptive regime",a.switches == 2 && a.adaptive > 0 && a.regular > 0);
  s.require("halving the step reduces errors in two stages",error(a) > 3*error(b) && error(b) > 2.5*error(c));
  s.check("hybrid trajectory against separate Radau code",error(fine),2e-7);
  s.check("hybrid velocity",norm(fine.end.velocity - expected.velocity),5e-7);
  s.require("dense root locates closest point",fine.closest[0].refined);
  s.check("closest epoch",fine.closest[0].epoch - epoch,2e-7);
  s.check("closest distance",fine.closest[0].distance - separation,2e-8);
  const auto missed = encounter_flight(planets,{{first,0.001},{second,0.001}},x,0,1,{0.025});
  s.require("switching beats the unswitched coarse trajectory at this encounter",missed.adaptive == 0 && error(missed) > 20*error(a));
  const auto back = encounter_flight(planets,bodies,fine.end,1,0,{0.0015625});
  s.check("backward recovery",norm(back.end.position - x.position),3e-7);
  s.check("backward closest point",back.closest[0].epoch - epoch,2e-7);
  const auto only = encounter_flight(planets,{{first,2}},x,0,1,{0.1});
  const auto full = encounter_flight(planets,{{first,2},{second,2}},x,0,1,{0.1});
  s.require("omission of the second force is detectable",error(only)>1e-4);
  s.check("both perturbers, fully adaptive",error(full),1e-10);
  s.check("fully adaptive minimum",full.closest[0].distance - separation,1e-11);
  s.require("distances indexed by input order",full.closest[1].distance > full.closest[0].distance);
  // Almost unperturbed crossing, both endpoints outside the switch sphere.
  auto weak = first;
  weak.gm = 1e-10;
  const auto pass = encounter_flight(planets,{{weak,.025}},{{1,-.05,.01},{0,2,0}},0,0.1,{0.1});
  s.require("swept interval detects encounter between samples",pass.adaptive == 1 && pass.closest.front().distance < 0.012);
  const auto reduced = encounter_flight(planets,{},x,0,1,{.1,.2});
  const auto analytic = mechanics::propagate(x.position,x.velocity,1,.8);
  s.check("constant lightness fraction reduces the Kepler parameter",norm(reduced.end.position - analytic[0]),1e-12);
  // Schwarzschild advance of a slightly eccentric orbit, to first order in 1/c².
  constexpr double e = 0.2, speed = 1000;
  const Motion ellipse{{1-e,0,0},{0,std::sqrt((1+e)/(1-e)),0}};
  const auto precess = encounter_flight(planets,{},ellipse,0,2*std::numbers::pi,{.005,0,speed});
  const auto el = mechanics::elements(precess.end.position,precess.end.velocity,1);
  s.check("Schwarzschild advance",el.argp / physis::gravitation::periapsis_advance(1,e,1,speed) - 1,0.002);
  bool threw = false;
  try { encounter_flight(planets,bodies,x,0,1,{0}); } catch (const std::invalid_argument&) { threw = true; }
  s.require("nonpositive step refused",threw);
  return s.done();
}
