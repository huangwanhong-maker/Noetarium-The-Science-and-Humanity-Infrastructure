// Batch reader for reference.py. One common-head experiment per row.
#include <hydrology/inundation/exchange.hpp>

#include <iomanip>
#include <iostream>

int main() {
  using namespace hydrology::inundation;
  double area, dt, pool_area, start, mass;
  std::cout << std::setprecision(17);
  while (std::cin >> area >> dt >> pool_area >> start >> mass) {
    std::vector<sheet::Bed> bottom(5);
    std::vector<State> road(5);
    std::vector<Inlet> inlets;
    for (std::size_t i = 0; i < 5; ++i) {
      Inlet a{i, 0, 0., 0.};
      auto& w = road[i];
      if (!(std::cin >> bottom[i].elevation >> w.h >> w.tracer >> a.rim_m >> a.effective_area_m2 >> a.capacity_m3_s >>
            a.weir >> a.check_valve))
        return 1;
      inlets.push_back(a);
    }
    sheet::Basin b({1, 5, area, 1.}, bottom);
    Drainage d(b, {{0, pool_area}}, inlets);
    std::vector<Amount> p{{start, mass}};
    auto r = d.route(road, p, dt);
    std::cout << p[0].water << ' ' << p[0].tracer;
    for (std::size_t i = 0; i < 5; ++i)
      std::cout << ' ' << road[i].h << ' ' << road[i].tracer << ' ' << r.at_inlet[i].in.water - r.at_inlet[i].out.water;
    std::cout << '\n';
  }
}
