#include <astronomy/astrometry/joint_orbit.hpp>
#include <calx/verification/check.hpp>
#include <random>
#include <cstdio>

namespace aa=astronomy::astrometry;
namespace tr=astronomy::transits;
using std::numbers::pi;
constexpr double d=86400, mas=pi/648000000, year=365.25*d;
constexpr double P=6*d,q=0.021,angle=0.64,e=0.14,cosi=0.03,node=1.02;
constexpr double k=0.098, parallax=78*mas;
constexpr tr::Star sun{};
constexpr tr::QuadraticLimb limb{0.3,0.26};
const double E0=2*std::atan(std::sqrt((1-e)/(1+e))*std::tan((pi/2-angle)/2));
const double l0=angle+E0-e*std::sin(E0);
const aa::Companion planet{P,l0,e*std::cos(angle),e*std::sin(angle),cosi,node,q,k};

// Independent true-anomaly representation. Solve by bisection instead of Halley.
aa::Reflex reference(double t) {
  const double M=std::remainder(2*pi*t/P+l0-angle,2*pi);
  double lo=-pi,hi=pi;
  for (int i=0;i<60;++i) {
    const double mid=(lo+hi)/2;
    if (mid-e*std::sin(mid)<M) lo=mid;
    else hi=mid;
  }
  const double f=2*std::atan2(std::sqrt(1+e)*std::sin(lo/2),std::sqrt(1-e)*std::cos(lo/2));
  const double a=std::cbrt(sun.gm*(1+q)*P*P/(4*pi*pi)),r=a*(1-e*e)/(1+e*std::cos(f));
  const double x=r*std::cos(angle+f), y=r*std::sin(angle+f), s=std::sqrt(1-cosi*cosi);
  const double K=2*pi/P*a*q/(1+q)*s/std::sqrt(1-e*e);
  return {{-(x*std::sin(node)+y*cosi*std::cos(node))*q/((1+q)*aa::au_m),
           -(x*std::cos(node)-y*cosi*std::sin(node))*q/((1+q)*aa::au_m)},
           K*(std::cos(angle+f)+e*std::cos(angle)),std::hypot(x,y*cosi)/sun.radius,s*y/sun.radius};
}
double brightness(double t) {
  const auto a=reference(t);
  return a.towards>0 ? 1-tr::light_lost(a.separation,k,limb) : 1;
}
template<class F> bool rejects(F f) { try {f();} catch (const std::logic_error&) {return true;} return false; }

int main() {
  calx::verification::Suite s;
  const aa::CompanionModel system(planet,sun);
  double east=0,north=0,velocity=0,light=0;
  for (int i=-100;i<=100;++i) {
    const double t=i*0.025*P;
    const auto target=reference(t), a=system.at(t);
    east=std::max(east,std::abs(a.sky.east-target.sky.east));
    north=std::max(north,std::abs(a.sky.north-target.sky.north));
    velocity=std::max(velocity,std::abs(a.velocity-target.velocity));
    light=std::max(light,std::abs(system.flux(t,limb)-brightness(t)));
  }
  s.check("east in AU",east,2e-16);s.check("north in AU",north,2e-16);
  s.check("velocity vs velocity semi-amplitude",velocity,8e-10);
  s.check("transit vs true anomaly",light,3e-12);
  const aa::CompanionModel circular({P,pi/2,0,0,cosi,node,q,k},sun);
  const double axis=std::cbrt(sun.gm*(1+q)*P*P/(4*pi*pi))/sun.radius;
  const tr::Transit transit{P/d,0,k,axis*cosi,axis};
  double exposure=0;
  for (int i=-15;i<=15;++i) {
    const double t=i*420.;
    exposure=std::max(exposure,std::abs(circular.flux(t,limb,1800,15)-tr::flux(transit,t/d,limb,1800/d,15)));
  }
  s.check("circular limit vs independent exposure model",exposure,5e-12);
  s.check("no occultation of a dark body",circular.flux(P/2,limb)-1,1e-14);
  s.require("reject collision",rejects([&]{aa::CompanionModel({10,1,0,0,0,1,q,k},sun);}));
  s.require("reject negative exposure",rejects([&]{circular.flux(0,limb,-1);}));
  std::vector<aa::Scan> scans;
  std::vector<aa::Velocity> rv;
  std::vector<aa::Photometry> phot;
  for (int i=0;i<80;++i) {
    const double t=(i-40)*10.237*d,alpha=1.96*i;
    const aa::Tangent factor{std::cos(2*pi*t/year),0.38*std::sin(2*pi*t/year)};
    const auto z=reference(t);
    const double x=mas*(0.7+7.2*t/year)+parallax*(factor.east+z.sky.east);
    const double y=mas*(1.2-12*t/year)+parallax*(factor.north+z.sky.north);
    scans.push_back({t,alpha,factor,x*std::sin(alpha)+y*std::cos(alpha),0.008*mas});
  }
  for (std::size_t i=0;i<48;++i) {
    const double t=(double(i)-24)*5.713*d;
    rv.push_back({t,reference(t).velocity+(i%2 ? 420. : -831.),8,i%2});
  }
  for (int n:{-21,0,19}) for (int j=-27;j<=27;++j) {
    const double t=n*P+j*220.;
    phot.push_back({t,brightness(t)*(n==0 ? 1.004:0.993),0.00025,0,std::size_t(n==0)});
  }
  const aa::BinaryData data{scans,rv,phot,sun,limb};
  auto trial=planet;
  trial.period+=3;trial.longitude+=0.003;trial.h+=0.002;trial.k-=0.001;
  trial.node-=0.17;trial.cos_i*=1.15;trial.mass_ratio*=1.03;trial.radius_ratio*=0.94;
  const auto fit=aa::fit_joint(data,trial);
  s.require("all orbital parameters refined",fit.converged && fit.iterations>0);
  s.check("joint chi squared, noiseless",fit.chi_squared(),1e-10);
  s.check("period",fit.orbit.period-P,2e-6);
  s.check("node angle",fit.orbit.node-node,1e-8);
  s.check("mass ratio",fit.orbit.mass_ratio-q,1e-10);
  s.check("radius ratio",fit.orbit.radius_ratio-k,1e-10);
  s.check("inclination",fit.orbit.cos_i-cosi,1e-10);
  s.check("parallax in mas",fit.parallax/mas-78,1e-9);
  s.check("proper motion in mas / year",fit.proper_motion.north*year/mas+12,1e-8);
  s.check("first velocity zero",fit.velocity_offsets[0]+831,1e-8);
  s.check("second velocity zero",fit.velocity_offsets[1]-420,1e-8);
  s.check("flux scale",fit.flux_scales[1]-1.004,1e-10);
  s.require("full covariance and correct dof",fit.covariance.n==17 && fit.dof==276 && fit.covariance(4,7)!=0);
  s.require("invalid observatory identifier",rejects([&]{auto bad=rv;bad[0].group=4;aa::fit_joint({scans,bad,phot,sun,limb},trial);}));
  s.require("out-of-transit only is rank deficient",rejects([&]{
    auto blank=phot; for (auto& f:blank) f.t+=P/2;
    aa::fit_joint({scans,rv,blank,sun,limb},planet);
  }));
  std::mt19937_64 rng(20261218);
  std::normal_distribution<double> gauss;
  int covered=0, converged=0;
  double test_error=0, chi=0;
  for (int rep=0;rep<32;++rep) {
    auto a=scans; auto b=rv; auto c=phot;
    for (auto& u:a) u.offset+=u.sigma*gauss(rng);
    for (auto& u:b) u.value+=u.sigma*gauss(rng);
    for (auto& u:c) u.flux+=u.sigma*gauss(rng);
    const auto f=aa::fit_joint({a,b,c,sun,limb},trial);
    converged+=f.converged;
    covered+=std::abs(f.orbit.mass_ratio-q)<1.96*std::sqrt(f.covariance(6,6));
    chi+=f.chi_squared()/f.dof;
    const aa::CompanionModel model(f.orbit,sun);
    for (int j=0;j<17;++j) {
      const double t=(72+j*0.151)*P;
      test_error+=std::pow(model.at(t).velocity-reference(t).velocity,2);
    }
  }
  s.require("noisy joint recoveries converge",converged==32);
  s.require("mass uncertainty coverage, 32 repeats",covered>=27);
  s.check("independent data chi squared per dof",chi/32-1,0.06);
  s.check("later velocities in m/s, no refit",std::sqrt(test_error/(32*17)),6.0);
  std::printf("95%% mass interval: %d/32\n",covered);
  return s.done();
}
