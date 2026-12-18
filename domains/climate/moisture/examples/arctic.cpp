// Receive Level-3 soundings on stdin from check_arctic.py. Print a
// machine-readable audit of coverage, pressure integrals and regressions.
#include <climate/moisture/sensitivity.hpp>
#include <climate/moisture/boundary.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace climate::moisture;
using Flights = std::vector<Sounding>;

void terms(const Terms& result) {
  for (auto x : values(result))
    std::cout << ' ' << x;
}
void design(Design d) {
  std::cout << ' ' << d.max_leverage << ' ' << d.center_leverage << ' ' << d.max_inflation << ' ' << d.radius;
}
void estimate(int day, int run, const Flights& profiles, const Plan& plan) {
  auto state = analyze(profiles, plan);
  const auto& scores = state.validation.value();
  std::cout << "budget " << day << ' ' << run << ' ' << profiles.size();
  terms(state.integrated);
  design(state.worst);
  std::cout << ' ' << scores.water_rms << ' ' << scores.vector_rms << '\n';
  if (run != 0) return;
  for (const auto& level : state.levels) {
    std::cout << "level " << day << ' ' << level.pressure;
    terms(level.terms);
    design(level.design);
    std::cout << '\n';
  }
  auto trial = jackknife(profiles, plan);
  std::cout << "cov " << day;
  for (auto x : trial.covariance.value().a)
    std::cout << ' ' << x;
  std::cout << '\n';
  for (std::size_t i = 0; i < profiles.size(); ++i) {
    auto error = scores.errors[i];
    std::cout << "delete " << day << ' ' << i << ' ' << error.water << ' ' << error.transport.east << ' '
              << error.transport.north;
    terms(trial.deletions[i].retained.value());
    std::cout << '\n';
  }
}

void flight(int day) {
  const Location center{74., day == 15 ? -2. : 14.};
  const Layer layer{95000., 30000., 1000.};
  Flights complete, fixed, strict;
  std::vector<Station> stations;
  const Layer tight{layer.bottom, layer.top, 400.};
  std::size_t count;
  std::cin >> count;
  for (std::size_t i = 0; i < count; ++i) {
    std::size_t id, n;
    Location launch;
    double t;
    std::cin >> id >> launch.latitude >> launch.longitude >> t >> n;
    Sounding profile(n);
    for (auto& point : profile) {
      std::cin >> point.pressure >> point.humidity >> point.wind.east >> point.wind.north >> point.location.latitude >>
          point.location.longitude >> point.seconds;
    }
    auto support = inspect(profile, layer);
    std::cout << "support " << day << ' ' << id << ' ' << support.missing_bottom << ' ' << support.missing_top << ' '
              << support.skipped << ' ' << support.widest << ' ' << support.fraction << '\n';
    if (!support.complete()) continue;
    auto column = integrate(profile, layer, center);
    stations.push_back({launch, integrate(profile, layer, launch).transport, t});
    auto wind = column.effective_wind.value();
    std::cout << "column " << day << ' ' << id << ' ' << column.water << ' ' << column.transport.east << ' '
              << column.transport.north << ' ' << wind.east << ' ' << wind.north << ' ' << column.wind_spread.value()
              << '\n';
    if (inspect(profile, tight).complete()) strict.push_back(profile);
    complete.push_back(profile);
    for (auto& r : profile) {
      r.location = launch;
      r.seconds = t;
    }
    fixed.push_back(std::move(profile));
  }
  // Enclose the complete launch hull, then remove each sonde and
  // redraw the hull. The reference code supplies only vertex indices.
  for (std::size_t trial = 0; trial <= complete.size(); ++trial) {
    std::size_t vertices;
    std::cin >> vertices;
    std::vector<Station> polygon;
    for (std::size_t j = 0; j < vertices; ++j) {
      std::size_t k;
      std::cin >> k;
      polygon.push_back(stations.at(k));
    }
    auto b = enclose(polygon, {1600000, 8 * 3600});
    std::cout << "area " << day << ' ' << trial << ' ' << vertices << ' ' << b.area << ' ' << b.gate.length << ' '
              << b.gate.longest << ' ' << b.gate.span << ' ' << b.inflow() << ' ' << b.outflow() << ' ' << b.convergence()
              << '\n';
  }
  auto setup = uniform(layer, center, 13.5 * 3600, 130);
  std::vector<std::size_t> order(complete.size()), labels(complete.size());
  std::iota(order.begin(), order.end(), std::size_t{});
  std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return stations[i].seconds < stations[j].seconds; });
  for (std::size_t i = 0; i < order.size(); ++i)
    labels[order[i]] = i * 4 / order.size();
  auto blocked = analyze(complete, setup, labels).validation.value();
  std::cout << "blocks " << day << ' ' << blocked.groups << ' ' << blocked.water_rms << ' ' << blocked.vector_rms << ' '
            << blocked.baseline_water_rms << ' ' << blocked.baseline_vector_rms << '\n';
  for (std::size_t i = 0; i < blocked.errors.size(); ++i) {
    const auto& error = blocked.errors[i];
    std::cout << "prediction " << day << ' ' << i << ' ' << error.water << ' ' << error.transport.east << ' '
              << error.transport.north << '\n';
  }
  estimate(day, 0, complete, setup);
  estimate(day, 1, complete, uniform(layer, center, setup.seconds, 130, false));
  estimate(day, 2, fixed, setup);
  estimate(day, 3, complete, uniform(layer, center, setup.seconds, 13));
  estimate(day, 4, strict, uniform(tight, center, setup.seconds, 130));
}
} // namespace
int main() {
  std::cin.exceptions(std::ios::failbit | std::ios::badbit);
  std::cout << std::setprecision(17);
  for (int day : {15, 16})
    flight(day);
}
