#include <chemistry/electrochemistry/voltammetry.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <string>

using namespace chemistry::electrochemistry;
using calx::verification::Suite;

RedoxCouple asymmetric() {
  return {.formal_potential=-0.015,.diffusion_oxidized=7e-10,.diffusion_reduced=1.3e-9,
          .bulk_oxidized=0.8,.bulk_reduced=1.1,.rate=2e-5,.alpha=0.6};
}

// Exact potential-step response on a half-line from the Laplace transform.
// At the surface, c_O(s) - c_O_bulk/s = q(s)/sqrt(D_O s), with opposite sign for R.
void potential_steps(Suite& s) {
  const auto c = asymmetric();
  for (double v : {-0.045,0.005}) {
    const auto label = std::string(v > c.formal_potential ? "oxidation" : "reduction");
    const double z = (v-c.formal_potential)/thermal_voltage(c.temperature,c.electrons);
    const double ka = c.rate*std::exp(c.alpha*z), kc = c.rate*std::exp((c.alpha-1)*z);
    const double start = ka*c.bulk_reduced-kc*c.bulk_oxidized;
    const double lambda = ka/std::sqrt(c.diffusion_reduced)+kc/std::sqrt(c.diffusion_oxidized);
    const double tail = std::exp(lambda*lambda)*std::erfc(lambda); // t = 1 s
    const double ox = c.bulk_oxidized+start*(1-tail)/(lambda*std::sqrt(c.diffusion_oxidized));
    const double red = c.bulk_reduced-start*(1-tail)/(lambda*std::sqrt(c.diffusion_reduced));
    const auto simulate = [&](int n) {
      KineticScan scan(c,4e-4,n,0);
      CurrentSample p{};
      for (int i = 0; i < n; ++i) p = scan.step(v,1./n);
      return p;
    };
    const auto coarse = simulate(500), fine = simulate(1000);
    const auto error = [&](const auto& p) { return std::abs(p.current/(faraday*start*tail)-1); };
    s.check(label+" unequal D step current",error(fine),3e-4);
    s.check(label+" backward Euler order",calx::verification::order(error(coarse),error(fine))-1,0.04);
    s.check(label+" surface O vs Laplace solution",fine.surface_oxidized-ox,6e-5,"mol/m^3");
    s.check(label+" surface R vs Laplace solution",fine.surface_reduced-red,6e-5,"mol/m^3");
  }
  KineticScan extreme({},4e-4,600,0);
  CurrentSample p{};
  for (int i = 0; i < 1000; ++i) p = extreme.step(-100,0.001);
  s.check("Cottrell current at diffusion limit",p.current/(-faraday*std::sqrt(1e-9/std::numbers::pi))-1,0.0005);
  s.require("large negative drive depletes O",p.surface_oxidized == 0 && p.surface_reduced > 0);
  p = extreme.step(100,0.001);
  s.require("large positive drive depletes R",p.surface_reduced == 0 && p.surface_oxidized > 0 && p.current > 0);
}

void conservation(Suite& s) {
  constexpr double depth = 1.e-5;
  auto c = asymmetric();
  c.resistance = 0.005;
  c.capacitance = 0.2;
  c.electrons = 2;
  const double vt = thermal_voltage(c.temperature,c.electrons);
  const double eq = c.formal_potential+vt*std::log(c.bulk_oxidized/c.bulk_reduced);
  for (auto boundary : {FarBoundary::blocking,FarBoundary::reservoir}) {
    KineticScan scan(c,depth,50,eq,boundary);
    const auto label = std::string(boundary == FarBoundary::blocking ? "blocking" : "reservoir");
    s.check(label+" Nernst equilibrium",scan.step(eq,0.001).current,2e-12);
    double balance = 0, ohmic = 0, kinetic = 0, charge = 0, integrated = 0;
    CurrentSample p{};
    bool positive = true;
    for (int i = 0; i < 2600; ++i) {
      const double dt = i%2 ? 0.007 : 0.003;
      const double applied = i < 20 ? 0.04 : -0.04;
      const double previous = scan.local_voltage();
      p = scan.step(applied,dt);
      const double n = p.faradaic_charge/(c.electrons*faraday);
      const double delta_o = p.amount_oxidized-depth*c.bulk_oxidized-p.supplied_oxidized;
      const double delta_r = p.amount_reduced-depth*c.bulk_reduced-p.supplied_reduced;
      balance = std::max({balance,std::abs(delta_o-n),std::abs(delta_r+n)});
      ohmic = std::max(ohmic,std::abs(p.local+p.current*c.resistance-p.applied));
      const double z = (p.local-c.formal_potential)/vt;
      const double bv = c.electrons*faraday*c.rate*(p.surface_reduced*std::exp(c.alpha*z)-
                                                   p.surface_oxidized*std::exp((c.alpha-1)*z));
      kinetic = std::max(kinetic,std::abs(p.faradaic-bv));
      integrated += p.current*dt;
      charge = std::max({charge,std::abs(p.charge-integrated),std::abs(p.capacitive_charge-c.capacitance*(p.local-eq)),
                         std::abs(p.capacitive*dt-c.capacitance*(p.local-previous))});
      positive &= p.surface_oxidized >= 0 && p.surface_reduced >= 0 &&
                  *std::min_element(scan.oxidized().begin(),scan.oxidized().end()) >= 0 &&
                  *std::min_element(scan.reduced().begin(),scan.reduced().end()) >= 0;
    }
    s.check(label+" both species vs Faraday's law",balance,2e-15,"mol/m^2");
    s.check(label+" local potential and total current",ohmic,1e-11,"V");
    s.check(label+" explicit Butler-Volmer residual",kinetic,1e-10,"A/m^2");
    s.check(label+" integrated external and stored charge",charge,1e-11,"C/m^2");
    s.require(label+" concentrations stay nonnegative",positive);
    if (boundary == FarBoundary::blocking) {
      const double ox = (c.bulk_oxidized+c.bulk_reduced)/(1+std::exp((c.formal_potential-p.applied)/vt));
      s.check("isolated film final current",p.current,2e-8);
      s.check("isolated film uniform Nernst endpoint",p.surface_oxidized-ox,1e-8);
      s.check("finite inventory limits charge",p.faradaic_charge-c.electrons*faraday*depth*(ox-c.bulk_oxidized),1e-8);
      s.require("blocking boundary supply vanishes",p.supplied_oxidized == 0 && p.supplied_reduced == 0);
    } else {
      // Steady Fick profiles retain a nonzero through-flux.
      const double q = p.faradaic/(c.electrons*faraday);
      s.require("reservoir transfers charge indefinitely",q < -1e-6 && p.supplied_oxidized > depth*c.bulk_oxidized);
      double profile = 0;
      for (std::size_t i = 0; i < scan.oxidized().size(); ++i) {
        const double d = depth-(i+0.5)*scan.cell_width();
        profile = std::max({profile,std::abs(scan.oxidized()[i]-c.bulk_oxidized-q*d/c.diffusion_oxidized),
                           std::abs(scan.reduced()[i]-c.bulk_reduced+q*d/c.diffusion_reduced)});
      }
      s.check("steady reservoir profiles",profile,1e-9);
    }
  }
}

void cyclic(Suite& s) {
  constexpr double speed = 0.1;
  const double vt = thermal_voltage(298.15,1);
  struct Peaks { double current, reduction, oxidation; };
  const auto peaks = [&](double k) {
    RedoxCouple c{.rate=k};
    const int n = 2500;
    KineticScan scan(c,1e-3,750,0.3);
    CurrentSample lo{}, hi{};
    for (int i = 1; i <= 2*n; ++i) {
      const auto v = 0.3-1.1*std::min(i,2*n-i)/n;
      auto p = scan.step(v,1.1/(n*speed));
      if (p.current < lo.current) lo = p;
      if (p.current > hi.current) hi = p;
    }
    return Peaks{-lo.current/(faraday*std::sqrt(c.diffusion_oxidized*speed/vt)),lo.applied,hi.applied};
  };
  const auto fast = peaks(0.1), intermediate = peaks(1e-4), slow = peaks(1e-7);
  s.check("reversible Randles-Sevcik coefficient",fast.current-0.4463,0.0005);
  s.check("reversible peak separation",fast.oxidation-fast.reduction-2.218*vt,0.001);
  s.require("finite kinetics broaden and lower peaks",
            intermediate.oxidation-intermediate.reduction > 0.08 && slow.current < intermediate.current &&
            intermediate.current < fast.current && slow.reduction < intermediate.reduction);
  const double expected = -vt/0.5*(0.780+std::log(std::sqrt(1e-9*0.5*speed/vt)/1e-7));
  s.check("irreversible peak current coefficient",slow.current-0.4958*std::sqrt(0.5),0.0005);
  s.check("irreversible peak potential",slow.reduction-expected,0.0006,"V");
}

void circuit(Suite& s) {
  RedoxCouple c{.rate=0,.resistance=0.01,.capacitance=0.8};
  const double tau = c.resistance*c.capacitance;
  const auto transient = [&](int n) {
    KineticScan scan(c,1e-4,20,0);
    CurrentSample p{};
    for (int i = 0; i < n; ++i) p = scan.step(0.1,tau/n);
    s.check("blocking electrode faradaic current",p.faradaic,0);
    s.check("discrete RC transient",p.local-0.1*(1-std::pow(1+1./n,-n)),1e-13);
    s.check("integrated double layer charge",p.charge-c.capacitance*p.local,1e-13);
    return std::abs(p.local-0.1*(1-std::exp(-1.)));
  };
  s.check("first-order convergence to exponential RC law",calx::verification::order(transient(100),transient(200))-1,0.01);
  const auto z = impedance(c,100);
  s.check("RC real part",z.real()-c.resistance,1e-14);
  s.check("RC imaginary part",z.imag()+1/(100*c.capacitance),1e-14);
}

void small_signal(Suite& s) {
  RedoxCouple c{.formal_potential=0.06,.diffusion_oxidized=7e-10,.diffusion_reduced=1.3e-9,
                .bulk_oxidized=0.8,.bulk_reduced=1.1,.rate=5e-4,.alpha=0.4,.resistance=0.0005};
  const double vt = thermal_voltage(c.temperature,c.electrons);
  const double equilibrium = c.formal_potential+vt*std::log(c.bulk_oxidized/c.bulk_reduced);
  const double depth = 1e-5;
  const auto unbounded = impedance(c,10);
  const auto rct = vt/(faraday*c.rate*std::pow(c.bulk_oxidized,c.alpha)*std::pow(c.bulk_reduced,1-c.alpha));
  s.check("semi-infinite Warburg phase",unbounded.real()-c.resistance-rct+unbounded.imag(),1e-14);
  const auto dc = impedance(c,1e-6,depth);
  const auto film = vt*depth/faraday*(1/(c.diffusion_oxidized*c.bulk_oxidized)+1/(c.diffusion_reduced*c.bulk_reduced));
  s.check("transmissive dc resistance",dc.real()-c.resistance-rct-film,1e-12);
  const auto closed = impedance(c,1e-6,depth,FarBoundary::blocking);
  const auto inverse_capacity = vt/(faraday*depth)*(1/c.bulk_oxidized+1/c.bulk_reduced);
  s.check("reflecting low frequency capacity",-closed.imag()*1e-6-inverse_capacity,1e-12);
  c.capacitance = 0.8;
  s.check("high frequency intercept",impedance(c,1e12).real()-c.resistance,1e-12);

  // Compare the nonlinear time stepper with the independent linearized,
  // continuum-frequency solution using a 10 microvolt perturbation.
  for (auto boundary : {FarBoundary::reservoir,FarBoundary::blocking}) for (double omega : {10.,1000.}) {
    const auto exact = impedance(c,omega,depth,boundary);
    const auto error = [&](int n) {
      KineticScan scan(c,depth,100,equilibrium,boundary);
      std::complex<double> v{}, j{};
      for (int i = 1; i <= 6*n; ++i) {
        const double phase = 2*std::numbers::pi*i/n;
        const double voltage = equilibrium+1e-5*std::cos(phase);
        const auto p = scan.step(voltage,2*std::numbers::pi/(omega*n));
        if (i > 5*n) {
          const auto weight = std::polar(1.,-phase);
          v += (p.applied-equilibrium)*weight;
          j += p.current*weight;
        }
      }
      return std::abs((v/j)/exact-1.);
    };
    const auto coarse = error(250), fine = error(1000);
    s.check("first harmonic vs analytic impedance",fine,0.003);
    s.require("harmonic refinement improves impedance",fine < 0.35*coarse);
  }
}

template<class F> bool rejects(F operation) {
  try { operation(); } catch (const std::exception&) { return true; }
  return false;
}

void errors(Suite& s) {
  s.require("invalid cells",rejects([] { KineticScan({},1,1,0); }));
  s.require("invalid alpha",rejects([] { KineticScan({.alpha=0},1,5,0); }));
  s.require("negative bulk",rejects([] { KineticScan({.bulk_reduced=-1},1,5,0); }));
  s.require("negative resistance",rejects([] { KineticScan({.resistance=-1},1,5,0); }));
  s.require("invalid temperature",rejects([] { KineticScan({.temperature=0},1,5,0); }));
  s.require("finite equilibrium needs both species",rejects([] { impedance({},5); }));
  s.require("zero frequency",rejects([] { impedance(asymmetric(),0); }));
  auto c = asymmetric();
  c.resistance = 1.e-4;
  c.capacitance = 0.1;
  KineticScan scan(c,0.001,100,0);
  scan.step(-0.02,0.01);
  auto ref = scan;
  s.require("invalid applied potential",rejects([&] { scan.step(std::numeric_limits<double>::infinity(),0.01); }));
  s.require("invalid timestep",rejects([&] { scan.step(0,-0.01); }));
  s.require("unresolved layer",rejects([&] { scan.step(0,1e308); }));
  const auto actual = scan.step(0.05,0.02), expected = ref.step(0.05,0.02);
  s.require("failure leaves previous state usable",actual.time == expected.time && actual.charge == expected.charge &&
            actual.current == expected.current && actual.amount_reduced == expected.amount_reduced);
}

int main() {
  Suite s;
  potential_steps(s);
  conservation(s);
  cyclic(s);
  circuit(s);
  small_signal(s);
  errors(s);
  return s.done();
}
