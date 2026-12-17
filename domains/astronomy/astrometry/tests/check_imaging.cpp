#include "field.hpp"
#include <calx/verification/check.hpp>
#include <cstdio>

template<class F> bool refuses(F run) {
  try { run(); } catch (const std::logic_error&) { return true; }
  return false;
}

int main() {
  using namespace field;
  calx::verification::Suite s;
  {
    const std::array<double,5> raw{85,9,900,85,NAN};
    const std::array<Correction,5> calibration{{{10,1,0.8,2,0.04,0.0004},{10,1,1},{},{0,0,1,0,0,0,true},{}}};
    const Exposure a(5,1,raw,{2,4,10,900},calibration);
    s.check("flat corrected electrons",a.at(0,0).signal-175,1e-12);
    s.check("shot, dark, read and calibration variance",a.at(0,0).variance-(150+16+8+4+0.0004*175*175)/0.64,1e-12);
    s.check("negative sky allowed",a.at(1,0).signal+12,1e-12);
    s.check("dark shot noise retained at zero light",a.at(1,0).variance-26,1e-12);
    s.require("saturation, masking and missing data",!a.at(2,0).valid() && !a.at(3,0).valid() && !a.at(4,0).valid());
    s.require("image shape",refuses([&]{ Exposure(3,1,raw,{1,1,1,1000}); }));
    s.require("invalid gain",refuses([&]{ Exposure(5,1,raw,{0,1,1,1000}); }));
    s.require("bounds",refuses([&]{a.at(-1,0);}));
  }
  const auto cat=catalog();
  auto frame=observe(120,96,sky,221,true);
  const auto sources=find_sources(frame,{1.13});
  s.require("all isolated stars found, radiation hit excluded", sources.size()==sky.size());
  s.require("dead flat pixel",!frame.at(82,26).valid());
  s.require("no truncated edge fit",!fit_source(frame,1,1,{1.13}));
  auto plate=identify(centre,sources,cat,{plate_scale*0.45});
  s.require("two extra references and one missing reference handled",plate.pairs.size()==11);
  s.check("field residual in pixels",plate.rms/plate_scale,0.11);
  for (auto [i,j]:plate.pairs) {
    const auto r=project(cat[j].direction,truth(sources[i].centre));
    s.check("correct identity",std::hypot(r.east,r.north)/plate_scale,0.22);
  }
  const auto withheld=sky.back().location, predicted=plate.plate.detector(truth(withheld));
  s.check("withheld star",std::hypot(predicted.x-withheld.x,predicted.y-withheld.y),0.05);
  s.require("repeated sky positions cannot yield a plate",
            refuses([&]{identify(centre,sources,std::vector<Reference>(6,cat[0]),{plate_scale});}));
  std::vector<Detection> square(4,sources.at(0));
  std::vector<Reference> identical;
  for (int i=0;i<4;++i) {
    square[i].centre={20.*(i%2),20.*(i/2)};
    identical.push_back({truth(square[i].centre)});
  }
  s.require("ambiguous square is rejected",refuses([&]{identify(centre,square,identical,{plate_scale,0.03,4});}));
  {
    const Direction origin{1.,0.5};
    const auto position=[&](Pixel p){return Reference{unproject(origin,{1e-5*p.x,1e-5*p.y})};};
    std::vector<Detection> pts;
    std::vector<Reference> refs;
    auto add=[&](Pixel p) {
      calx::linalg::Matrix m(2);
      m(0,0)=m(1,1)=1;
      pts.push_back({p,1,0,0,0,m,0,1});
    };
    for (Pixel p: {Pixel{20,31},{102,90},{16,56},{82,38},{45,94}}) add(p);
    double shift=0;
    for (double eps: {0.300,0.278,0.256}) {
      shift+=1000;
      for (const auto& d:pts) refs.push_back(position({d.centre.x+shift-(d.centre.x==20?eps:0),d.centre.y}));
    }
    s.require("two best of three near ties are ambiguous regardless of order",
              refuses([&]{identify(origin,pts,refs,{1e-5});}));
    pts.clear(); refs.clear();
    for (Pixel p:{Pixel{0,0},{11,0},{22,0},{33,0},{44,0},{55,0},{18,27},{36,14},{34,5}}) {
      add(p); refs.push_back(position(p));
    }
    s.require("singular unrelated subset does not abort a valid plate",identify(origin,pts,refs,{8e-5,.3,4,9}).pairs.size()==9);
    const auto first=identify(origin,pts,refs,{8e-5,.3,4,9});
    std::rotate(pts.begin(),pts.begin()+2,pts.end());
    const auto second=identify(origin,pts,refs,{8e-5,.3,4,9});
    s.check("plate slope variance independent of seed order",
            second.plate.covariance(1,1)/first.plate.covariance(1,1)-1,1e-10);
    pts[0].covariance(0,1)=pts[0].covariance(1,0)=2;
    s.require("indefinite centroid covariance",refuses([&]{identify(origin,pts,refs,{1e-5});}));
  }
  // Independent subpixel positions and noise realizations at four fluxes.
  for (double flux:{350.,700.,1500.,5000.}) {
    int found=0, false_count=0, inside=0;
    double pulls=0, bias=0;
    for (unsigned i=1;i<=100;++i) {
      const Pixel p{10.5+std::fmod(i*0.618,1.),10.5+std::fmod(i*0.239,1.)};
      const std::array<Star,1> target{{{p,flux}}};
      auto image=observe(23,23,target,i+unsigned(flux));
      for (const auto& d:find_sources(image,{1.13})) {
        const double dx=d.centre.x-p.x,dy=d.centre.y-p.y;
        if (std::hypot(dx,dy)>1) { ++false_count;continue; }
        ++found;
        const double x=dx/std::sqrt(d.covariance(0,0)),z=(d.electrons-flux)/std::sqrt(d.covariance(2,2));
        bias+=z;
        pulls+=x*x;
        if (std::abs(x)<1.96) ++inside;
      }
    }
    std::printf("recovery at %.0f electrons: %d/100, false %d, position inside 95%% interval %d\n",flux,found,false_count,inside);
    s.require("completeness by brightness",found>=(flux<500?70:98));
    s.require("false peaks in the injection field",false_count<=1);
    s.check("centroid uncertainty scale",std::sqrt(pulls/std::max(1,found))-1,0.26);
    s.check("flux bias in standard errors",bias/std::max(1,found),0.32);
    s.require("95% position interval coverage",inside>=0.86*found && inside<=found);
  }
  int false_count=0;
  for (unsigned i=0;i<30;++i) false_count+=int(find_sources(observe(55,55,{},999+i),{1.13}).size());
  s.require("blank-sky control",false_count==0);
  return s.done();
}
