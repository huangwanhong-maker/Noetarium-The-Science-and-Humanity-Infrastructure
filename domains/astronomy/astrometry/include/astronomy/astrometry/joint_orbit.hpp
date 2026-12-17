// One dark companion. See joint_orbit.md for the axis and phase conventions.
#pragma once
#include <astronomy/astrometry/scans.hpp>
#include <astronomy/transits/light.hpp>
#include <calx/solvers/systems.hpp>

#include <algorithm>

namespace astronomy::astrometry {

struct Companion {
  double period, longitude;  // seconds, M + omega at the reference epoch (radians)
  double h, k;               // e cos(omega), e sin(omega) of the companion
  double cos_i, node;        // signed inclination cosine, node east of north
  double mass_ratio, radius_ratio; // companion / star
};

struct Velocity { double t, value, sigma; std::size_t group = 0; };  // m/s, positive receding
struct Photometry { double t, flux, sigma, exposure = 0; std::size_t group = 0; };
struct BinaryData {
  std::span<const Scan> scans;
  std::span<const Velocity> velocities;
  std::span<const Photometry> light;
  transits::Star star;
  transits::QuadraticLimb limb = transits::SUNLIKE;
  int subsamples = 7;
};

struct Reflex {
  Tangent sky;                  // stellar displacement in AU, multiplies parallax
  double velocity;              // stellar reflex in m/s
  double separation;            // projected separation / stellar radius
  double towards;               // companion displacement towards observer / stellar radius
};

class CompanionModel {
 public:
  CompanionModel(Companion orbit, transits::Star star) : p_(orbit) {
    const auto& [P,l,h,k,c,node,q,b]=p_;
    const double e=std::hypot(h,k);
    if (!(P>0 && q>0 && b>0 && b<1 && e<1 && std::abs(c)<=1 && star.gm>0 && star.radius>0 &&
          std::isfinite(P+q+b+e+l+node+star.gm+star.radius)))
      throw std::invalid_argument("joint orbit: invalid stellar or companion parameters");
    n_=2*std::numbers::pi/P;
    const double a=std::cbrt((star.gm*(1+q)/n_)/n_);
    scale_=a/star.radius;
    if (!(scale_*(1-e)>1+b && std::isfinite(scale_)))
      throw std::invalid_argument("joint orbit: orbit intersects star or exceeds numeric range");
    star_axis_=a*(q/(1+q));
    sini_=std::sqrt((1-c)*(1+c));
    co_=std::cos(node); so_=std::sin(node);
    omega_=std::atan2(k,h);
    beta_=std::sqrt((1-e)*(1+e));
    eccentricity_=e;
  }
  Reflex at(double t) const {
    if (!std::isfinite(t)) throw std::invalid_argument("joint orbit: nonfinite epoch");
    const auto& [P,l,h,k,c,node,q,b]=p_;
    const double mean=std::remainder(l,2*std::numbers::pi)+n_*std::remainder(t,P);
    const double F=physis::mechanics::eccentric_anomaly(mean-omega_,eccentricity_)+omega_;
    const double u=std::cos(F), v=std::sin(F), d=(h*v-k*u)/(1+beta_);
    // Nonsingular eccentric longitude formulae valid even when h=k=0.
    const double x=u-h+k*d, y=v-k-h*d;
    const double dy=n_*(u-h*(h*u+k*v)/(1+beta_))/(1-h*u-k*v);
    return {{-star_axis_*(x*so_+y*c*co_)/au_m,-star_axis_*(x*co_-y*c*so_)/au_m},
            star_axis_*sini_*dy,scale_*std::hypot(x,y*c),scale_*sini_*y};
  }
  double flux(double t, transits::QuadraticLimb limb, double exposure=0, int samples=7) const {
    if (!(exposure>=0 && std::isfinite(exposure) && samples>0 && limb.physical()))
      throw std::invalid_argument("joint orbit: invalid exposure or limb law");
    if (exposure==0) samples=1;
    double lost=0;
    for (int i=0;i<samples;++i) {
      auto state=at(t+exposure*((i+0.5)/samples-0.5));
      if (state.towards>0 && state.separation<1+p_.radius_ratio)
        lost+=transits::light_lost(state.separation,p_.radius_ratio,limb);
    }
    return 1-lost/samples;
  }
 private:
  Companion p_;
  double scale_,n_,star_axis_,sini_,co_,so_,omega_,beta_,eccentricity_;
};

struct JointFit {
  Companion orbit;
  Tangent position, proper_motion;
  double parallax;
  std::vector<double> velocity_offsets, flux_scales;
  // Original Companion fields, then east/north position and proper motion,
  // parallax, additive velocities and multiplicative brightness scales.
  calx::linalg::Matrix covariance;
  double scan_chi2, velocity_chi2, light_chi2;
  std::size_t dof;
  int iterations;
  bool converged;
  double chi_squared() const { return scan_chi2+velocity_chi2+light_chi2; }
};

namespace joint_detail {
using Vec=std::vector<double>;
inline Vec pack(Companion p) {
  return {std::log(p.period),p.longitude,p.h,p.k,p.cos_i,p.node,std::log(p.mass_ratio),std::log(p.radius_ratio)};
}
inline Companion unpack(const Vec& a) {
  return {std::exp(a[0]),a[1],a[2],a[3],a[4],a[5],std::exp(a[6]),std::exp(a[7])};
}
template<class T> std::size_t groups(std::span<const T> data) {
  if (data.empty()) throw std::invalid_argument("joint orbit: missing observations");
  std::vector<std::size_t> counts(data.size());
  std::size_t n=0;
  for (const auto& row:data) {
    if (row.group>=counts.size() || !(row.sigma>0 && std::isfinite(row.sigma) && std::isfinite(row.t)))
      throw std::invalid_argument("joint orbit: invalid group, epoch or uncertainty");
    ++counts[row.group];
    n=std::max(n,row.group+1);
  }
  for (std::size_t j=0;j<n;++j) if (!counts[j])
    throw std::invalid_argument("joint orbit: group indices must be contiguous from zero");
  return n;
}

// At fixed physical elements the conditioned design is exactly linear. The
// nuisance parameters are eliminated at every step, including differences.
struct Design {
  calx::linalg::Rectangular A;
  Vec b;
  Vec residual(const Vec& linear) const {
    Vec r(b.size());
    for (std::size_t i=0;i<b.size();++i) {
      r[i]=-b[i];
      for (std::size_t j=0;j<linear.size();++j) r[i]+=A(i,j)*linear[j];
    }
    return r;
  }
};

inline Design design(const BinaryData& data, Companion p, std::size_t nv, std::size_t nf) {
  const CompanionModel model(p,data.star);
  const auto rows=data.scans.size()+data.velocities.size()+data.light.size();
  Design d{calx::linalg::Rectangular(rows,5+nv+nf),Vec(rows)};
  std::size_t row=0;
  for (const auto& s:data.scans) {
    const auto reflex=model.at(s.t).sky;
    const double u=std::sin(s.angle)/s.sigma, v=std::cos(s.angle)/s.sigma;
    d.A(row,0)=u; d.A(row,1)=v; d.A(row,2)=u*s.t; d.A(row,3)=v*s.t;
    d.A(row,4)=u*(s.parallax.east+reflex.east)+v*(s.parallax.north+reflex.north);
    d.b[row++]=s.offset/s.sigma;
  }
  for (const auto& v:data.velocities) {
    d.A(row,5+v.group)=1/v.sigma;
    d.b[row++]=(v.value-model.at(v.t).velocity)/v.sigma;
  }
  for (const auto& f:data.light) {
    d.A(row,5+nv+f.group)=model.flux(f.t,data.limb,f.exposure,data.subsamples)/f.sigma;
    d.b[row++]=f.flux/f.sigma;
  }
  return d;
}
}  // namespace joint_detail

// Local least-squares refinement of a transit and orbit candidate. All eight
// physical parameters vary. A singular local information matrix is reported.
inline JointFit fit_joint(const BinaryData& data, Companion start,
                          calx::solvers::LeastSquaresOptions options={1e-8,1e-12,1e-11,1e-3,100}) {
  using namespace joint_detail;
  const auto nv=groups(data.velocities), nf=groups(data.light);
  const auto n=data.scans.size()+data.velocities.size()+data.light.size(), m=13+nv+nf;
  if (n<=m || data.scans.size()<5 || options.maximum_iterations<1)
    throw std::invalid_argument("joint orbit: insufficient observations or invalid iteration limit");
  double baseline=0;
  for (const auto& s:data.scans) {
    if (!(s.sigma>0 && std::isfinite(s.sigma))) throw std::invalid_argument("joint orbit: invalid scan error");
    baseline=std::max(baseline,std::abs(s.t));
  }
  for (const auto& v:data.velocities) baseline=std::max(baseline,std::abs(v.t));
  for (const auto& f:data.light) baseline=std::max(baseline,std::abs(f.t)+f.exposure/2);
  const auto initial=design(data,start,nv,nf);
  detail::solve(initial.A,initial.b); // invalid first point is a caller error
  const auto residual=[&](const Vec& x) {
    try {
      auto d=design(data,unpack(x),nv,nf);
      return d.residual(detail::solve(d.A,d.b).values);
    } catch (const std::logic_error&) {
      return Vec(n,std::numeric_limits<double>::infinity());
    }
  };
  // Resolve ingress even across many orbits. Adapt the period difference to
  // limit the phase perturbation at the observation furthest from the epoch.
  auto derivative=[&](const auto& fun,const Vec& x) {
    calx::linalg::Rectangular J(n,8);
    for (std::size_t j=0;j<8;++j) {
      auto l=x,r=x;
      double step=j==0 ? 1e-7/std::max(1.,baseline/std::exp(x[0])) : 5e-7;
      // Shrink a central stencil near contact or the inclination bounds.
      for (;;) {
        l[j]=x[j]-step; r[j]=x[j]+step;
        if (l[j]==x[j] || r[j]==x[j])
          throw std::domain_error("joint orbit: parameter on boundary or time origin too distant");
        try {
          (void)CompanionModel(unpack(l),data.star);
          (void)CompanionModel(unpack(r),data.star);
          break;
        } catch (const std::invalid_argument&) { step*=0.5; }
      }
      const auto a=fun(l), b=fun(r);
      for (std::size_t i=0;i<n;++i) {
        J(i,j)=(b[i]-a[i])/(r[j]-l[j]);
        if (!std::isfinite(J(i,j))) throw std::domain_error("joint orbit: derivative crosses parameter boundary");
      }
    }
    return J;
  };
  auto fit=calx::solvers::levenberg_marquardt(residual,[&](const Vec& x){return derivative(residual,x);},
                                              pack(start),options);
  const auto orbit=unpack(fit.x);
  const auto d=design(data,orbit,nv,nf);
  const auto linear=detail::solve(d.A,d.b).values;
  const auto fixed=[&](const Vec& x){return design(data,unpack(x),nv,nf).residual(linear);};
  const auto direct=derivative(fixed,fit.x);
  calx::linalg::Rectangular full(n,m);
  for (std::size_t i=0;i<n;++i) {
    for (std::size_t j=0;j<8;++j) full(i,j)=direct(i,j);
    full(i,0)/=orbit.period; full(i,6)/=orbit.mass_ratio; full(i,7)/=orbit.radius_ratio;
    for (std::size_t j=0;j<linear.size();++j) full(i,j+8)=d.A(i,j);
  }
  auto cov=detail::solve(std::move(full),fit.residual).covariance;
  std::size_t row=0;
  auto chi=[&](std::size_t size) {
    double sum=0;
    for (std::size_t i=0;i<size;++i,++row) sum+=fit.residual[row]*fit.residual[row];
    return sum;
  };
  return {orbit,{linear[0],linear[1]},{linear[2],linear[3]},linear[4],
          Vec(linear.begin()+5,linear.begin()+5+nv),Vec(linear.begin()+5+nv,linear.end()),
          std::move(cov),chi(data.scans.size()),chi(data.velocities.size()),chi(data.light.size()),
          n-m,fit.iterations,fit.converged};
}
}  // namespace astronomy::astrometry
