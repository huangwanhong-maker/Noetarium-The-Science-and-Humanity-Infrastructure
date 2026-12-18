// Plates 36 and 37. Run in an empty output folder to write the CSV tables.
#include <hydrology/stormwater.hpp>
#include <hydrology/water_security.hpp>

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace {
auto table(const char* name, const char* header) {
  std::ofstream f(name);
  f.exceptions(std::ios::failbit | std::ios::badbit);
  f << std::setprecision(16) << header << '\n';
  return f;
}

void storm() {
  using namespace hydrology::stormwater;
  District direct{
      {{6000, {}, 1, .08, .18, .075}, {3500, {6, 120, .25}, 3, .2, .1, .035}, {500, {6, 120, .25}, 3, .2}}, {}, .12, .075};
  District retrofit = direct;
  retrofit.surfaces.pop_back();
  retrofit.surfaces[0].routed_fraction = .8;
  retrofit.controls.push_back({500, {25, 100, .25}, 230, 35, 1.8, .008, .22});
  const std::vector<Rain> rain{{.5, 5}, {.25, 25}, {.5, 70}, {.5, 30}, {.25, 10}, {.5, 4}, {6, 0}};
  auto hydrograph = table("storm.csv", "design,end_h,outlet_lps,limit_lps");
  auto balance = table("balance.csv", "design,excess_m3,export_g,infiltrated_g,removed_g,storage_g");
  for (int design : {0, 1}) {
    const auto& site = design == 0 ? direct : retrofit;
    const auto event = run(site, rain);
    if (event.area_m2 != 10000 || event.initial_g != 1430 || std::abs(event.water_error_m3) > 1e-8 ||
        std::abs(event.mass_error_g) > 1e-8)
      throw std::runtime_error("stormwater footprint or balance mismatch");
    for (const auto& p : event.series)
      hydrograph << design << ',' << p.end_h << ',' << p.outlet_m3_s * 1000 << ',' << site.capacity_m3_s * 1000 << '\n';
    balance << design << ',' << event.excess_m3 << ',' << event.outlet_g << ',' << event.infiltrated_g << ','
            << event.removed_g << ',' << event.stored_g << '\n';
  }
}

void drought() {
  using namespace hydrology::water_security;
  std::vector<Period> year;
  for (double q : {24., 34., 68., 95., 60., 28., 11., 6., 8., 14., 14., 26.})
    year.push_back({q * 1000, 20000, 5000, 1000});
  const Reservoir plant{80000, 52000, 10000, .15, 28000};
  auto monthly = table("reservoir.csv", "policy,month,initial_m3,reserve_m3,storage_m3,shortage_m3");
  for (int policy : {0, 1}) {
    const auto result = simulate(plant, year, policy == 0 ? Hedge{} : Hedge{60000, .4});
    if (std::abs(result.water_error_m3) > 1e-8 || result.environment.total_shortage_m3 != 0 ||
        result.supply.episodes.empty() || !result.supply.episodes.back().right_censored)
      throw std::runtime_error("unexpected water-security balance or shortage");
    for (std::size_t i = 0; i < year.size(); ++i) {
      const auto& p = result.series[i];
      monthly << policy << ',' << i + 1 << ',' << plant.initial_m3 << ',' << plant.reserve_m3 << ',' << p.end_m3 << ','
              << p.shortage_m3 << '\n';
    }
  }
}
} // namespace

int main() {
  storm();
  drought();
}
