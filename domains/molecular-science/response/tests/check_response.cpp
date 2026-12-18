#include <molecular_science/response/linear.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>

using namespace molecular_science::response;
namespace el = molecular_science::electronic;
using calx::verification::Suite;

namespace {
template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

const auto& systems() {
  static const std::array<el::Integrals,3> cases{
    el::sto3g({{1,{}},{1,{1.4,0,0}}}),el::sto3g({{2,{}},{1,{1.5,0,0}}},1),
    el::sto3g({{8,{}},{1,{.26,1.38,1.1}},{1,{.27,-1.25,1.4}}})};
  return cases;
}

void one_transition(Suite& s) {
  const auto& mol = systems()[0];
  const auto hf = el::rhf(mol);
  const Kernel k(mol,hf);
  const auto cis = k.solve(Method::cis), tdhf = k.solve();
  const auto& c = hf.coefficients;
  auto integral = [&](int p,int q,int r,int t) {
    double v = 0;
    for (int i=0;i<2;++i) for (int j=0;j<2;++j) for (int l=0;l<2;++l) for (int m=0;m<2;++m)
      v += c(i,p)*c(j,q)*c(l,r)*c(m,t)*mol.eri(i,j,l,m);
    return v;
  };
  const auto exchange = integral(0,1,1,0);
  const auto independent = hf.orbital_energies[1]-hf.orbital_energies[0]-integral(0,0,1,1);
  const double a = independent+2*exchange;
  const double w = std::sqrt((a-exchange)*(a+exchange));
  const auto& root = tdhf.roots.front();
  s.check("H2 independent singlet CIS",cis.roots[0].energy-a,1e-11);
  s.check("H2 singlet B",k.b()(0,0)-exchange,1e-12);
  s.check("H2 analytic RPA eigenfrequency",root.energy-w,1e-11);
  s.check("H2 excitation and de-excitation amplitudes",std::pow(root.x[0]+root.y[0],2)-(a-exchange)/w,1e-11);
  const Kernel triplet(mol,hf,Spin::triplet);
  s.check("H2 triplet A",triplet.a()(0,0)-independent,1e-11);
  s.check("H2 triplet B",triplet.b()(0,0)+exchange,1e-12);
  s.check("spin-forbidden intensity",triplet.solve().roots[0].oscillator_strength,0);
  s.check("static alpha from line strength",tdhf.isotropic().real()-root.oscillator_strength/(w*w),1e-11);
  s.check("single oscillator London C6",dispersion_c6(tdhf,tdhf)-.75*w*std::pow(tdhf.isotropic().real(),2),1e-11);
  s.require("resonant absorption positive",tdhf.isotropic({root.energy,.01}).imag() > 0);
  s.require("reject real-axis pole",rejects([&]{ (void)tdhf.isotropic(root.energy); }));
  s.require("reject negative damping",rejects([&]{ (void)tdhf.isotropic({0,-.1}); }));
  s.require("reject triplet dispersion",rejects([&]{ (void)dispersion_c6(tdhf,triplet.solve()); }));
  const auto stretched = el::sto3g({{1,{}},{1,{5.,0,0}}});
  const Kernel unstable(stretched,el::rhf(stretched),Spin::triplet);
  const auto curvature = unstable.stability();
  s.require("stretched H2 triplet instability diagnosed",
            curvature.minimum_plus < 0 && rejects([&]{ (void)unstable.solve(); }));
}

void water(Suite& s) {
  const auto& mol = systems()[2];
  const auto hf = el::rhf(mol);
  const Kernel k(mol,hf);
  const auto response = k.solve();
  s.require("all 5 x 2 singlets",response.roots.size() == 10);
  double norm = 0, error = 0, residual = 0;
  for (std::size_t j = 0; j < response.roots.size(); ++j) {
    const auto& r = response.roots[j];
    residual = std::max(residual,r.relative_residual);
    for (std::size_t i = 0; i <= j; ++i) {
      double dot = 0;
      for (std::size_t a = 0; a < r.x.size(); ++a)
        dot += response.roots[i].x[a]*r.x[a]-response.roots[i].y[a]*r.y[a];
      norm = std::max(norm,std::abs(dot-(i == j)));
    }
    auto pairs = response.natural_pairs(j);
    double scale = 0;
    for (auto x : r.x) scale += x*x;
    for (std::size_t i = 0; i < response.occupied; ++i) for (std::size_t a = 0; a < response.virtuals; ++a) {
      double restored = 0;
      for (const auto& t : pairs) restored += std::sqrt(scale*t.weight)*t.hole[i]*t.particle[a];
      error = std::max(error,std::abs(restored-r.x[i*response.virtuals+a]));
    }
  }
  s.check("full indefinite metric orthonormality",norm,1e-10);
  s.check("all response equations",residual,1e-10);
  s.check("natural transition pairs reconstruct X",error,1e-6);
  const auto static_alpha = response.polarizability();
  // The oscillator-strength moment in a finite basis follows from the
  // spectral decomposition of (A-B)^1/2 (A+B) (A-B)^1/2.
  const auto minus = k.a()-k.b();
  const auto ct = el::detail::transpose(hf.coefficients);
  double strength = 0, moment = 0;
  for (const auto& root : response.roots) strength += root.oscillator_strength;
  for (const auto& axis : mol.position) {
    const auto r = ct*axis*hf.coefficients;
    for (std::size_t i = 0; i < minus.n; ++i) for (std::size_t j = 0; j < minus.n; ++j)
      moment += (4./3.)*r(i/2,5+i%2)*minus(i,j)*r(j/2,5+j%2);
  }
  s.check("finite-basis oscillator-strength sum",strength-moment,1e-11);
  s.check("imaginary high-frequency moment",
          1e14*response.isotropic({0,1e7}).real()-strength,1e-9);
  auto field = [&](std::size_t k, double strength) {
    auto m = mol;
    m.attraction = m.attraction+strength*mol.position[k];
    return el::rhf(m,{.energy_tolerance=1e-13,.density_tolerance=1e-12},hf.density).dipole;
  };
  double finite = 0;
  const double h = .0001;
  for (std::size_t k = 0; k < 3; ++k) {
    const auto a = field(k,h), b = field(k,-h), c = field(k,2*h), d = field(k,-2*h);
    for (std::size_t i = 0; i < 3; ++i) {
      const auto diff = (8*(a[i]-b[i])-c[i]+d[i])/(12*h);
      finite = std::max(finite,std::abs(diff-static_alpha[i][k].real()));
    }
  }
  s.check("coupled static response vs reoptimized RHF in external fields",finite,2e-7);
  const auto other = Kernel(systems()[1],el::rhf(systems()[1])).solve();
  double c6 = 0;
  constexpr int samples = 2048;
  for (int i = 0; i < samples; ++i) {
    const double u = std::tan((i+.5)*std::numbers::pi/(2*samples));
    c6 += (1+u*u)*(response.isotropic({0,u})*other.isotropic({0,u})).real()*1.5/samples;
  }
  s.check("C6 vs direct imaginary-axis integration",dispersion_c6(response,other)-c6,1e-10);
  s.check("reciprocal C6",dispersion_c6(response,other)-dispersion_c6(other,response),1e-12);
  s.require("imaginary-frequency monotonicity",response.isotropic({0,1}).real() < response.isotropic().real());
  const Complex z{.5,.01};
  s.check("negative-frequency conjugation",std::abs(response.isotropic(-std::conj(z))-std::conj(response.isotropic(z))),1e-11);
  auto moved = mol.atoms;
  for (auto& v : moved) {
    const auto [x,y,z0] = v.position;
    v.position = {2-y,x-3,z0+1};
  }
  const auto shifted = el::sto3g(moved);
  const auto rotated = Kernel(shifted,el::rhf(shifted)).solve();
  s.check("shifted and rotated isotropic response",std::abs(response.isotropic(z)-rotated.isotropic(z)),1e-8);
  s.check("rotated tensor component",rotated.polarizability()[0][1].real()+static_alpha[1][0].real(),1e-8);
  s.require("freeze core reduces space",Kernel(mol,hf,Spin::singlet,1).solve().roots.size() == 8);
  s.require("freeze all rejected",rejects([&]{ (void)Kernel(mol,hf,Spin::singlet,5); }));
  s.require("reject negative curvature threshold",rejects([&]{ (void)k.solve(Method::cis,-1); }));
  auto bad = hf;
  bad.coefficients(0,0) += .01;
  s.require("nonorthonormal reference",rejects([&]{ (void)Kernel(mol,bad); }));
  bad = hf;
  for (std::size_t i = 0; i < bad.coefficients.n; ++i) std::swap(bad.coefficients(i,1),bad.coefficients(i,6));
  s.require("nonstationary reference",rejects([&]{ (void)Kernel(mol,bad); }));
  auto missing = mol;
  missing.packed.clear();
  s.require("invalid AO integral extent",rejects([&]{ (void)Kernel(missing,hf); }));
}

void external(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const auto fallback = std::filesystem::path(MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0;i<5;++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"response/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional PySCF comparison, run response/tests/fixtures/reference.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# PySCF ")) {
    s.require("readable response reference",false);
    return;
  }
  int rows = 0;
  while (std::getline(in,line)) {
    std::istringstream row(line);
    int id, spin, coupled;
    std::size_t n;
    if (!(row >> id >> spin >> coupled >> n) || rows >= 16 || id != rows/4 ||
        spin != (rows/2)%2 || coupled != rows%2) {
      s.require("well-formed spectrum reference",false);
      return;
    }
    const auto& m = systems()[std::min(2,id)];
    const Kernel k(m,el::rhf(m),spin ? Spin::triplet : Spin::singlet,id == 3);
    const auto modes = k.solve(coupled ? Method::tdhf : Method::cis).roots;
    if (n != modes.size()) {
      s.require("correct root count",false);
      return;
    }
    double worst = 0, strengths = 0;
    for (const auto& mode : modes) {
      double energy, f;
      if (!(row >> energy >> f)) {
        s.require("complete spectrum row",false);
        return;
      }
      worst = std::max(worst,std::abs(energy-mode.energy));
      strengths = std::max(strengths,std::abs(f-mode.oscillator_strength));
    }
    if (!(row >> std::ws).eof()) {
      s.require("unexpected response columns",false);
      return;
    }
    auto tag = "PySCF spectrum "+std::to_string(++rows);
    s.check(tag+" excitation energies",worst,1e-8,"hartree");
    s.check(tag+" oscillator strengths",strengths,1e-8);
  }
  s.require("sixteen response calculations",rows == 16 && in.eof() && !in.bad());
}
} // namespace

int main() {
  Suite s;
  one_transition(s);
  water(s);
  external(s);
  return s.done();
}
