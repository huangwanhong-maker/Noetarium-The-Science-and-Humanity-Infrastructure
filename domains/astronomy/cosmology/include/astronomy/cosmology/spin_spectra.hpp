// Full-sky spin-2 two-point functions and scalar-mask pseudo-C_ell.
// See spin_spectra.md for normalizations, support and noise conventions.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/qr.hpp>
#include <calx/quadrature/gauss.hpp>

namespace astronomy::cosmology {

struct SpinPower {
  // C_ell, indexed from zero. Empty BB or EB means zero on input.
  std::vector<double> ee, bb{}, eb{};
};
struct SpinCorrelation {
  double plus, minus, cross;  // xi_+, Re xi_-, Im xi_-
};
struct SpinBandpowers {
  std::vector<double> ee, bb, eb;
};

namespace spin_detail {
using Vec=std::vector<double>;
constexpr double pi=std::numbers::pi;
inline double finite(long double x) {
  if (!(std::abs(x)<=std::numeric_limits<double>::max())) throw std::overflow_error("spin spectra: overflow");
  return static_cast<double>(x);
}
inline void validate(const SpinPower& c) {
  if (c.ee.size()<3) throw std::invalid_argument("spin spectra: expected at least a quadrupole");
  for (const auto* row : {&c.ee,&c.bb,&c.eb}) {
    if (row->empty()) continue;
    if (row->size()!=c.ee.size() || (*row)[0]!=0 || (*row)[1]!=0 ||
        !std::all_of(row->begin(),row->end(),[](double x){return std::isfinite(x);}))
      throw std::invalid_argument("spin spectra: expected finite equally sized spectra, zero below ell=2");
  }
}
inline void validate(std::span<const double> mask, std::span<const double> beam,std::size_t last) {
  if (mask.empty() || !std::all_of(mask.begin(),mask.end(),[](double x){return x>=0 && std::isfinite(x);}))
    throw std::invalid_argument("spin spectra: expected scalar mask auto-power");
  if (!beam.empty() && (beam.size()<=last ||
      !std::all_of(beam.begin(),beam.end(),[](double x){return std::isfinite(x*x); })))
    throw std::invalid_argument("spin spectra: missing or invalid map beam");
}
inline double value(std::span<const double> row, std::size_t i) { return row.empty() ? 0 : row[i]; }
inline double beam_power(std::span<const double> b, std::size_t i) { return b.empty() ? 1 : b[i]*b[i]; }

// Wigner d^ell_{2,2} and d^ell_{2,-2}. Both are polynomials of degree ell.
inline void wigner(double x,Vec& p,Vec& m) {
  p[2]=.25*(1+x)*(1+x);
  m[2]=.25*(1-x)*(1-x);
  for (std::size_t i=2; i+1<p.size(); ++i) {
    const double l=i, n=l+1, a=(2*l+1)/(l*(n*n-4)), b=n*(l*l-4)/(l*(n*n-4));
    p[i+1]=a*(l*n*x-4)*p[i]-b*p[i-1];
    m[i+1]=a*(l*n*x+4)*m[i]-b*m[i-1];
  }
}
inline SpinCorrelation correlation(const SpinPower& sky,const Vec& p,const Vec& m,std::span<const double> beam) {
  long double plus=0,minus=0,cross=0;
  for (std::size_t i=2; i<sky.ee.size(); ++i) {
    const long double w=(2.L*i+1)/(4*pi)*beam_power(beam,i);
    const long double e=sky.ee[i], b=value(sky.bb,i);
    plus+=w*(e+b)*p[i];
    minus+=w*(e-b)*m[i];
    cross+=2*w*value(sky.eb,i)*m[i];
  }
  return {finite(plus),finite(minus),finite(cross)};
}
inline double mask_correlation(double x, std::span<const double> mask) {
  long double sum=0, prev=0, current=1;
  for (std::size_t i=0; i<mask.size(); ++i) {
    sum+=(2.L*i+1)*mask[i]*current;
    const long double next=((2.L*i+1)*x*current-i*prev)/(i+1);
    prev=current;
    current=next;
  }
  return finite(sum/(4*pi));
}

// Integrate the band-limited mask correlation times a pair of Wigner
// polynomials. Degree <= l_in + l_out + L_mask, so no angular interpolation.
template<class F>
void integrate(std::size_t in,std::size_t out,std::span<const double> mask,F evaluate) {
  if (std::max(in,out)>(std::numeric_limits<std::size_t>::max()-mask.size()-2)/2)
    throw std::length_error("spin spectra: invalid multipole cutoff");
  const auto rule=calx::quadrature::gauss_legendre((in+out+mask.size()+1)/2);
  Vec p(std::max(in,out)+1),m(p.size());
  for (std::size_t j=0; j<rule.x.size(); ++j) {
    wigner(rule.x[j],p,m);
    evaluate(p,m,rule.w[j]*mask_correlation(rule.x[j],mask));
  }
}
}  // namespace spin_detail

inline SpinCorrelation spin_correlation(const SpinPower& sky,double radians) {
  spin_detail::validate(sky);
  if (!(radians>=0 && radians<=std::numbers::pi)) throw std::invalid_argument("spin spectra: invalid separation");
  spin_detail::Vec p(sky.ee.size()),m(p.size());
  spin_detail::wigner(std::cos(radians),p,m);
  return spin_detail::correlation(sky,p,m,{});
}

// Axisymmetric piecewise constant mask in u = cos(colatitude), zero
// outside its edges. W_L = pi * [integral w(u) P_L(u) du]^2.
inline std::vector<double> ring_mask_power(std::span<const double> edges, std::span<const double> weights,
                                           std::size_t last) {
  if (weights.empty() || edges.size()!=weights.size()+1 || !(edges.front()>=-1 && edges.back()<=1) ||
      last>std::numeric_limits<std::size_t>::max()-2)
    throw std::invalid_argument("ring mask: invalid edge range");
  std::vector<long double> integrals(last+1);
  for (std::size_t j=0; j<weights.size(); ++j) {
    const long double a=edges[j], b=edges[j+1], w=weights[j];
    if (!(b>a && std::isfinite(w))) throw std::invalid_argument("ring mask: invalid weight or edge");
    integrals[0]+=w*(b-a);
    long double pa=1,pb=1,ca=a,cb=b;
    for (std::size_t i=1; i<=last; ++i) {
      const auto na=((2.L*i+1)*a*ca-i*pa)/(i+1), nb=((2.L*i+1)*b*cb-i*pb)/(i+1);
      integrals[i]+=w*((nb-pb)-(na-pa))/(2.L*i+1);
      pa=ca; ca=na; pb=cb; cb=nb;
    }
  }
  std::vector<double> power(last+1);
  for (std::size_t i=0; i<=last; ++i) power[i]=spin_detail::finite(spin_detail::pi*integrals[i]*integrals[i]);
  return power;
}

// Ensemble mean pseudo spectra of the beamed field under a common
// deterministic scalar mask. Supply map-level b_ell, before squaring.
inline SpinPower pseudo_spin_power(const SpinPower& sky,std::span<const double> mask,
                                   std::size_t last,std::span<const double> beam={}) {
  using namespace spin_detail;
  validate(sky);
  validate(mask,beam,sky.ee.size()-1);
  if (last<2 || last>=Vec().max_size()) throw std::invalid_argument("spin spectra: invalid output range");
  std::vector<long double> ee(last+1),bb(last+1),eb(last+1);
  integrate(sky.ee.size()-1,last,mask,[&](const Vec& p,const Vec& m,double w){
    const auto xi=correlation(sky,p,m,beam);
    for (std::size_t i=2; i<=last; ++i) {
      const long double a=pi*w*p[i]*xi.plus,b=pi*w*m[i]*xi.minus;
      ee[i]+=a+b;
      bb[i]+=a-b;
      eb[i]+=pi*w*m[i]*xi.cross;
    }
  });
  SpinPower result{Vec(last+1),Vec(last+1),Vec(last+1)};
  for (std::size_t i=2; i<=last; ++i) {
    result.ee[i]=finite(ee[i]);
    result.bb[i]=finite(bb[i]);
    result.eb[i]=finite(eb[i]);
  }
  return result;
}

// MASTER response for piecewise constant C_ell and (2 ell+1)-weighted
// bins. Both input and measured ell lie in [edges.front(), edges.back()).
// Block order for matrices: EE, BB, EB. See spin_spectra.md for edge leakage.
class SpinBandResponse {
  using Matrix=calx::linalg::Matrix;
  using Vec=std::vector<double>;
  std::vector<std::size_t> edges_;
  Matrix kernel_, inverse_;
  double condition_;

  Vec bin(const SpinPower& c) const {
    spin_detail::validate(c);
    if (c.ee.size()<edges_.back()) throw std::invalid_argument("spin spectra: incomplete measured range");
    Vec y(kernel_.n);
    for (std::size_t i=0; i<bins(); ++i) {
      const double count=weight(i);
      for (std::size_t l=edges_[i]; l<edges_[i+1]; ++l) {
        const double w=(2.*l+1)/count;
        y[i]+=w*c.ee[l];
        y[i+bins()]+=w*spin_detail::value(c.bb,l);
        y[i+2*bins()]+=w*spin_detail::value(c.eb,l);
      }
    }
    return y;
  }
  double weight(std::size_t i) const {
    const double lo=edges_[i], hi=edges_[i+1];
    return (hi-lo)*(hi+lo);
  }

 public:
  SpinBandResponse(std::vector<std::size_t> edges,std::span<const double> mask,std::span<const double> beam={})
      : edges_(std::move(edges)) {
    if (edges_.size()<2 || edges_.front()<2 || edges_.back()>Vec().max_size())
      throw std::invalid_argument("spin spectra: invalid bins");
    for (std::size_t i=1; i<edges_.size(); ++i) if (edges_[i]<=edges_[i-1])
      throw std::invalid_argument("spin spectra: expected increasing bins");
    const auto last=edges_.back()-1, n=bins();
    spin_detail::validate(mask,beam,last);
    if (n>Vec().max_size()/9/n) throw std::length_error("spin spectra: oversized response");
    kernel_=Matrix(3*n);
    Vec up(n),um(n),vp(n),vm(n);
    spin_detail::integrate(last,last,mask,[&](const Vec& p,const Vec& m,double w){
      // U bins the output Wigner polynomials. V synthesizes the input
      // spectrum with a constant C_ell per band including b_ell^2.
      for (std::size_t i=0; i<n; ++i) {
        up[i]=um[i]=vp[i]=vm[i]=0;
        for (std::size_t l=edges_[i]; l<edges_[i+1]; ++l) {
          const double a=(2.*l+1), b=spin_detail::beam_power(beam,l);
          up[i]+=a*p[l]; um[i]+=a*m[l];
          vp[i]+=a*p[l]*b; vm[i]+=a*m[l]*b;
        }
      }
      for (std::size_t i=0; i<n; ++i) for (std::size_t j=0; j<n; ++j) {
        const double a=w*up[i]*vp[j]/(4*weight(i)), b=w*um[i]*vm[j]/(4*weight(i));
        kernel_(i,j)+=a+b;
        kernel_(i+n,j+n)+=a+b;
        kernel_(i,j+n)+=a-b;
        kernel_(i+n,j)+=a-b;
        kernel_(i+2*n,j+2*n)+=2*b;
      }
    });
    for (double v : kernel_.a) spin_detail::finite(v);
    const auto qr=calx::linalg::qr(calx::linalg::Rectangular::from_square(kernel_));
    if (qr.rank!=3*n) throw std::domain_error("spin spectra: singular response");
    inverse_=Matrix(3*n);
    Vec unit(3*n);
    for (std::size_t j=0; j<3*n; ++j) {
      unit[j]=1;
      const auto column=calx::linalg::least_squares(qr,unit);
      unit[j]=0;
      for (std::size_t i=0; i<3*n; ++i) inverse_(i,j)=spin_detail::finite(column[i]);
    }
    condition_=calx::linalg::norm1(kernel_)*calx::linalg::norm1(inverse_);
    if (!(condition_<1e10)) throw std::domain_error("spin spectra: ill-conditioned response, widen bins");
  }
  std::size_t bins() const { return edges_.size()-1; }
  double condition_number() const { return condition_; }
  const Matrix& response() const { return kernel_; }
  const Matrix& inverse() const { return inverse_; }

  // Subtract a supplied additive bias in *pseudo* power before unmixing.
  SpinBandpowers decouple(const SpinPower& measured,const SpinPower& bias={}) const {
    auto y=bin(measured);
    if (!bias.ee.empty() || !bias.bb.empty() || !bias.eb.empty()) {
      const auto noise=bin(bias);
      for (std::size_t i=0; i<y.size(); ++i) y[i]-=noise[i];
    }
    Vec x(y.size());
    for (std::size_t i=0; i<x.size(); ++i) {
      long double sum=0;
      for (std::size_t j=0; j<y.size(); ++j) sum+=static_cast<long double>(inverse_(i,j))*y[j];
      x[i]=spin_detail::finite(sum);
    }
    const auto a=x.begin()+bins(), b=a+bins();
    return {Vec(x.begin(),a),Vec(a,b),Vec(b,x.end())};
  }

  // Propagate a caller's covariance of the binned, bias-subtracted
  // pseudo powers. Includes cross-bin and cross-parity correlations.
  Matrix decouple_covariance(const Matrix& covariance) const {
    if (covariance.n!=kernel_.n || covariance.a.size()!=kernel_.a.size())
      throw std::invalid_argument("spin spectra: wrong covariance size");
    for (std::size_t i=0; i<kernel_.n; ++i) {
      if (!(covariance(i,i)>=0 && std::isfinite(covariance(i,i))))
        throw std::invalid_argument("spin spectra: invalid variance");
      for (std::size_t j=0; j<i; ++j) {
        const double scale=std::max(covariance(i,i),covariance(j,j));
        if (!(std::abs(covariance(i,j)-covariance(j,i))<=1e-12*scale))
          throw std::invalid_argument("spin spectra: asymmetric covariance");
      }
    }
    auto transpose=inverse_;
    for (std::size_t i=0; i<kernel_.n; ++i) for (std::size_t j=0; j<i; ++j)
      std::swap(transpose(i,j),transpose(j,i));
    auto result=inverse_*covariance*transpose;
    for (double v : result.a) spin_detail::finite(v);
    return result;
  }
};
}  // namespace astronomy::cosmology
