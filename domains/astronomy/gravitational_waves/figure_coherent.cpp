#include "tests/event.hpp"
#include <cstdio>

int main() {
  const auto channels=event::Data{}.filter();
  const auto delay=event::profile(channels);
  const double mid=0.5*(event::peak(channels[0])+event::peak(channels[1]));
  std::puts("time,h1,l1,delay,network");
  for (std::size_t i=0;i<delay.size();++i) {
    const double t=mid+(double(i)-50)*0.0004;
    std::printf("%.12g,%.12g,%.12g,%.12g,%.12g\n",t,std::abs(channels[0].at(t)),std::abs(channels[1].at(t)),
                1000*delay[i].lag,delay[i].snr);
  }
}
