// Artificial detector for injection/recovery tests and the reproducible figure.
// Integrate the optical profile by independent 32-point midpoint sums.
#pragma once
#include <astronomy/astrometry/association.hpp>
#include <random>

namespace field {
using namespace astronomy::astrometry;
struct Star { Pixel location; double flux; };
inline const std::vector<Star> sky{
  {{13.35,19.03},6200},{{37.4,12.67},4500},{{62.45,21.98},4100},{{92.1,13.7},3700},
  {{103.76,39.98},9600},{{70.18,64.81},2700},{{47.33,52.52},2500},{{16.41,67.97},3200},
  {{30.7,85.73},1500},{{94.12,82.55},1560},{{80.08,43.29},880},{{27.63,36.57},2400}};
constexpr auto centre=Direction{6.28315,0.73};
constexpr double plate_scale=0.000011;
inline Direction truth(Pixel p) {
  const double x=plate_scale*(p.x-60), y=plate_scale*(p.y-48);
  return unproject(centre,{-0.8*x+0.601*y,0.6*x+0.8*y});
}
inline std::vector<Reference> catalog() {
  std::vector<Reference> cat{{truth({17,43}),1e-8},{truth({56,81}),1e-8}};
  for (std::size_t i: {6,1,10,8,5,2,4,9,0,7,3}) cat.push_back({truth(sky[i].location),1e-8});
  return cat;  // hold out star 11, add two empty sky positions
}
inline double integrated(double x) {
  if (std::abs(x)>7) return 0;
  double sum=0;
  for (int i=0;i<32;++i) sum+=std::exp(-0.5*std::pow((x-0.5+(i+0.5)/32)/1.13,2));
  return sum/(32*1.13*std::sqrt(2*std::numbers::pi));
}
inline Exposure observe(int w, int h, std::span<const Star> stars, unsigned seed, bool damage=false) {
  std::vector<double> raw(w*h);
  std::vector<Correction> corrections(w*h);
  std::mt19937_64 rng(seed);
  std::normal_distribution<double> read(0,3);
  for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
    auto& c=corrections[w*y+x];
    c={128.+0.5*x,0.15,0.85+0.25*x/w};
    double signal=55+0.08*x-0.1*y;
    for (auto star:stars) signal+=star.flux*integrated(x-star.location.x)*integrated(y-star.location.y);
    const auto charge=std::poisson_distribution<int>(signal*c.flat+10*c.dark)(rng);
    raw[w*y+x]=c.bias+(charge+read(rng))/2;
  }
  if (damage) {
    raw[29*w+44]+=3100;       // sharp radiation hit
    raw[48*w+19]=65000;
    corrections[19*w+13].masked=true;
    corrections[26*w+82].flat=0;
  }
  return Exposure(w,h,raw,{2,3,10,60000},corrections);
}
}  // namespace field
