// Detector pixels and the result of blind catalogue association, in the
// same units as tests/check_imaging.cpp. The simulated sky is withheld.
#include "tests/field.hpp"
#include <cstdio>

int main() {
  using namespace field;
  const auto frame=observe(120,96,sky,221,true);
  const auto catalogue=catalog();
  const auto sources=find_sources(frame,{1.13});
  const auto answer=identify(centre,sources,catalogue,{plate_scale*0.45});
  std::puts("kind,x,y,electrons,dx,dy");
  for (int y=0;y<frame.height();++y) for (int x=0;x<frame.width();++x) {
    const auto p=frame.at(x,y);
    std::printf("0,%d,%d,%.12g,0,0\n",x,y,p.valid()?p.signal:NAN);
  }
  for (std::size_t i=0;i<sources.size();++i) {
    const auto& star=sources[i];
    auto it=std::find_if(answer.pairs.begin(),answer.pairs.end(),[=](auto pair){return pair.first==i;});
    const bool matched=it!=answer.pairs.end();
    const auto reference=matched ? catalogue[it->second].direction : truth(sky.back().location);
    const auto p=answer.plate.detector(reference);
    std::printf("%d,%.12g,%.12g,%.12g,%.12g,%.12g\n",matched?1:2,star.centre.x,star.centre.y,
                star.electrons,star.centre.x-p.x,star.centre.y-p.y);
  }
}
