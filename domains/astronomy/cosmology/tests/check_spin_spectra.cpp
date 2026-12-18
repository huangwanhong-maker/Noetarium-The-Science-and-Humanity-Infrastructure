#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

#include <astronomy/cosmology/spin_spectra.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace astronomy::cosmology;
using calx::linalg::Matrix;
using calx::verification::Suite;
using Vec=std::vector<double>;
constexpr double pi=std::numbers::pi;

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void harmonics(Suite& s) {
  const SpinPower quadrupole{{0,0,2},{0,0,.5},{0,0,-.25}};
  const auto v=spin_correlation(quadrupole,pi/2);
  s.check("spin plus quadrupole",v.plus-5/(4*pi)*2.5/4,1e-14);
  s.check("spin minus quadrupole",v.minus-5/(4*pi)*1.5/4,1e-14);
  s.check("parity-odd cross quadrupole",v.cross+5/(4*pi)*.5/4,1e-14);
  s.check("coincident minus vanishes",spin_correlation(quadrupole,0).minus,1e-15);
  s.check("antipodal plus vanishes",spin_correlation(quadrupole,pi).plus,1e-15);
  const auto full=ring_mask_power(std::array{-1.,1.},std::array{1.},8);
  s.check("full-sky mask monopole",full[0]-4*pi,1e-14);
  s.check("full-sky higher mask power",*std::max_element(full.begin()+1,full.end()),1e-20);
  const auto hemi=ring_mask_power(std::array{0.,1.},std::array{1.},8);
  s.check("hemisphere dipole",hemi[1]-pi/4,1e-15);
  s.check("hemisphere octupole",hemi[3]-pi/64,1e-15);

  SpinPower bands{Vec(257),Vec(257),Vec(257)};
  for (int i=2; i<=256; ++i) {
    bands.ee[i]=1./(1+i);
    bands.bb[i]=.01/i;
    bands.eb[i]=.03*std::sin(double(i))/i;
  }
  const auto identity=pseudo_spin_power(bands,full,256);
  double defect=0;
  for (int i=2; i<=256; ++i)
    defect=std::max({defect,std::abs(identity.ee[i]-bands.ee[i]),std::abs(identity.bb[i]-bands.bb[i]),
                     std::abs(identity.eb[i]-bands.eb[i])});
  s.check("full-sky identity at ell 2 through 256",defect,2e-12);
}

void wigner_reference(Suite& s) {
  // Independent SymPy wigner_3j contractions. The mask has coefficients
  // .5,.2,.18,-.06 in the Legendre basis. See spin_spectra.md.
  const Vec w{pi,4*pi*.04/9,4*pi*.18*.18/25,4*pi*.06*.06/49};
  SpinPower input{Vec(9),Vec(9),Vec(9)};
  for (int i=2; i<=8; ++i) {
    input.ee[i]=1./i;
    input.bb[i]=1./((i+1)*(i+1));
    input.eb[i]=(i%2 ? -1. : 1.)/(4*i);
  }
  const auto measured=pseudo_spin_power(input,w,14);
  constexpr double reference[][3]{
    {.1290316766187956,.033927821768707477,.030319794028722594},
    {.08745642295196869,.019533765746221534,-.02019749619322476},
    {.06634651762538295,.012250083961083007,.015167873358916215},
    {.053389223131839185,.008330907774862003,-.012134059796061837},
    {.04462381129976965,.006022315251806052,.010115737396582563},
    {.03805832579695608,.004525068952936456,-.008604200363417358},
    {.03258389560098065,.0034194697522535564,.007700433960374844},
    {.001056873533916491,.0001681057304696789,.00011265692271060477},
    {.0002672311778512574,3.103744655757039e-05,5.7228407152334615e-05},
    {1.5299117358613926e-05,1.5110239366532272e-06,3.824779339653482e-06}
  };
  double defect=0;
  for (int i=2; i<=11; ++i)
    defect=std::max({defect,std::abs(measured.ee[i]-reference[i-2][0]),std::abs(measured.bb[i]-reference[i-2][1]),
                     std::abs(measured.eb[i]-reference[i-2][2])});
  s.check("all three parity channels vs SymPy Wigner 3j",defect,1e-13);
  s.check("no power beyond the triangle limit",measured.ee[12],1e-13);
  const double variance=spin_correlation(input,0).plus;
  s.check("masked total variance",spin_correlation(measured,0).plus/variance-(.25+.04/3+.18*.18/5+.06*.06/7),1e-13);
  const auto only_e=pseudo_spin_power(SpinPower{input.ee},w,9);
  s.require("scalar weighting leaks E into B",only_e.bb[2]>.001 && only_e.eb[2]==0);
}

void binned(Suite& s) {
  const std::vector<std::size_t> edges{2,6,13,24,36};
  // An idealized pair of separated caps. Truncating at 2*lmax
  // includes every mask mode that couples one retained ell to another.
  const auto mask=ring_mask_power(std::array{-1.,-.45,.25,1.},std::array{.75,0.,1.},70);
  Vec beam(36);
  SpinPower sky{Vec(36),Vec(36),Vec(36)}, noise{Vec(36),Vec(36),Vec(36)};
  for (int i=0; i<4; ++i) for (std::size_t l=edges[i]; l<edges[i+1]; ++l) {
    beam[l]=std::exp(-.0005*l*(l+1));
    sky.ee[l]=1./(i+1);
    sky.bb[l]=.002*(i+2);
    sky.eb[l]=.003*(i-1);
    noise.ee[l]=.001*l;
    noise.bb[l]=.002*l;
    noise.eb[l]=-.0001*l;
  }
  auto pseudo=pseudo_spin_power(sky,mask,35,beam);
  for (int i=2; i<=35; ++i) {
    pseudo.ee[i]+=noise.ee[i];
    pseudo.bb[i]+=noise.bb[i];
    pseudo.eb[i]+=noise.eb[i];
  }
  const SpinBandResponse response(edges,mask,beam);
  const auto recovered=response.decouple(pseudo,noise);
  double defect=0;
  for (int i=0; i<4; ++i)
    defect=std::max({defect,std::abs(recovered.ee[i]-sky.ee[edges[i]]),std::abs(recovered.bb[i]-sky.bb[edges[i]]),
                     std::abs(recovered.eb[i]-sky.eb[edges[i]])});
  s.check("cut-sky bandpowers after beam and noise correction",defect,1e-12);
  s.require("moderate response conditioning",response.condition_number()>1 && response.condition_number()<30);

  // Push a correlated rank-one uncertainty through the forward matrix.
  // The inverse must recover every element including off-diagonal blocks.
  Matrix expected(12),observed(12);
  Vec a(12),b(12);
  for (int i=0; i<12; ++i) a[i]=std::cos(double(i));
  for (int i=0; i<12; ++i) for (int j=0; j<12; ++j) b[i]+=response.response()(i,j)*a[j];
  for (int i=0; i<12; ++i) for (int j=0; j<12; ++j) {
    expected(i,j)=a[i]*a[j];
    observed(i,j)=b[i]*b[j];
  }
  s.check("full block covariance propagation",calx::linalg::norm1(response.decouple_covariance(observed)-expected),1e-11);
  observed(1,2)+=.2;
  s.require("reject asymmetric covariance",rejects([&]{response.decouple_covariance(observed);}));
  SpinPower pure{Vec(36,1.)};
  pure.ee[0]=pure.ee[1]=0.;
  const auto leaked=pseudo_spin_power(pure,mask,35,beam);
  s.require("cut sky leaks pure E to B",leaked.bb[2]>.09);
  s.check("binned correction of induced B",response.decouple(leaked).bb[0],1e-12);
  Vec ill(36,1.);
  std::fill(ill.begin()+24,ill.end(),1e-6);
  s.require("reject unstable beam inversion",rejects([&]{SpinBandResponse(edges,mask,ill);}));
  s.require("singular zero beam",rejects([&]{SpinBandResponse(edges,mask,Vec(36));}));
  s.require("zero mask",rejects([&]{SpinBandResponse(edges,Vec(3));}));
  s.require("mask auto-power must be nonnegative",rejects([&]{pseudo_spin_power(sky,Vec{-1.},4);}));
  s.require("reject incomplete beam",rejects([&]{pseudo_spin_power(sky,mask,4,Vec(30));}));
  s.require("invalid spin modes",rejects([&]{spin_correlation(SpinPower{{1,0,0}},0);}));
  s.require("invalid angular argument",rejects([&]{spin_correlation(sky,-.02);}));
  s.require("repeated mask edge",rejects([&]{ring_mask_power(std::array{0.,0.},std::array{1.},5);}));
  s.require("repeated bin edge",rejects([&]{SpinBandResponse({2,2},mask);}));
}

// A band-limited interpolation of the measured EE bins. This deliberately
// tests the angular transform alone, without a Planck likelihood model.
void planck(Suite& s) {
#ifdef SCIENCE_DATA
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto path=std::filesystem::path(override_cache ? override_cache : SCIENCE_DATA)/"planck-2018-spectra"/"ee-binned.txt";
#else
  const std::filesystem::path path;
#endif
  if (path.empty() || !std::filesystem::exists(path)) {
    std::puts("skipped optional Planck EE transform, fetch planck-2018-spectra");
    return;
  }
  std::ifstream f(path);
  std::string header;
  std::getline(f,header);
  Vec ell, dl;
  double x, y, lo, hi, model;
  while (f>>x>>y>>lo>>hi>>model) {
    if (!ell.empty() && x<=ell.back()) throw std::runtime_error("unordered Planck EE grid");
    ell.push_back(x);
    dl.push_back(y);
  }
  if (!f.eof() || ell.empty() || ell.front()>48 || ell.back()<1988) throw std::runtime_error("invalid Planck EE table");
  SpinPower sky{Vec(1989)};
  for (int i=48; i<=1988; ++i) {
    const auto j=static_cast<std::size_t>(std::upper_bound(ell.begin(),ell.end(),i)-ell.begin());
    if (!j || j>=ell.size()) throw std::runtime_error("unexpected Planck EE coverage");
    sky.ee[i]=2*pi*std::lerp(dl[j-1],dl[j],(i-ell[j-1])/(ell[j]-ell[j-1]))/(i*(i+1));
  }
  double worst=0;
  constexpr double samples[][3]{
    {0,40.33813567845026,0.},
    {.1,19.747789267983336,1.1009532380137745},
    {1.,.5611571717439723,1.8607078371417174},
    {10.,-.006132463032815451,-.004803804741772659},
    {90.,.00015458849595382552,.0001307298907282147}
  };
  for (auto& row : samples) {
    const auto xi=spin_correlation(sky,row[0]*pi/180);
    worst=std::max({worst,std::abs(xi.plus-row[1]),std::abs(xi.minus-row[2])});
  }
  s.check("Planck EE angular transform vs SciPy Jacobi",worst,5e-8,"uK^2");
}
}  // namespace

int main() {
  Suite s;
  harmonics(s);
  wigner_reference(s);
  binned(s);
  planck(s);
  return s.done();
}
