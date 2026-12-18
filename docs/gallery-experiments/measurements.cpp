// Numerical observations for plates 52 and 55. The prepared files are
// produced by Stripe 82 and GTFS comparison scripts, outside the gallery.
#include <astronomy/variability/periodogram.hpp>
#include <urban/journeys/journeys.hpp>

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
auto table(const char* name, const char* header) {
  std::ofstream out(name);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(17) << header << "\n";
  return out;
}

void period(std::istream& input) {
  using namespace astronomy::variability;
  std::vector<Observation> data;
  Observation x{};
  while (input >> x.time >> x.value >> x.error >> x.band)
    data.push_back(x);
  if (!input.eof() || data.size() != 269) throw std::invalid_argument("Expected a complete Stripe 82 example");
  Model model;
  model.deviation_sigma = 0;
  Series coarse(data, model);
  auto broad = coarse.scan(coarse.grid(1, 3.5, 4));
  auto spectrum = table("search.csv", "frequency,power");
  for (auto& v : broad.grid)
    spectrum << v.frequency << ',' << v.power.value() << '\n';
  model.harmonics = 6;
  model.deviation_sigma = .075;
  const Series local(data, model);
  const double width = 1 / coarse.span();
  auto curves = table("waves.csv", "candidate,period,phase,band,mag");
  auto dots = table("phases.csv", "candidate,phase,band,mag,error");
  for (int i : {0, 1}) {
    const double f = broad.peaks.at(i).frequency;
    const auto refined = local.scan({f - width, f + width, 48});
    const auto fit = local.fit(refined.peaks.front().frequency);
    for (auto& obs : data) {
      const auto cycles = (obs.time - fit.epoch) * fit.frequency;
      dots << i << ',' << cycles - std::floor(cycles) << ',' << obs.band << ',' << obs.value << ',' << obs.error << '\n';
    }
    for (std::size_t b = 0; b < fit.bands.size(); ++b)
      for (int j = 0; j <= 300; ++j) {
        const double phase = j / 300.;
        curves << i << ',' << 1 / fit.frequency << ',' << phase << ',' << b << ',' << fit.bands[b].waveform(phase) << '\n';
      }
  }
}

void rail(std::istream& input, std::size_t from) {
  using namespace urban::journeys;
  Index stops = 0, runs = 0, queries = 0;
  Seconds change = 0;
  if (!(input >> stops >> runs >> change >> queries) || stops != 225 || runs != 1858 || from >= stops)
    throw std::invalid_argument("Expected the 2 December 2026 Melbourne rail example");
  std::vector<Trip> trips(runs);
  for (auto& trip : trips) {
    Index size = 0;
    if (!(input >> size) || size > 10000) throw std::invalid_argument("Invalid trip");
    trip.calls.resize(size);
    for (auto& c : trip.calls)
      if (!(input >> c.stop >> c.arrival >> c.departure >> c.pickup >> c.dropoff))
        throw std::invalid_argument("Invalid call");
  }
  Timetable network(stops, std::move(trips), {}, std::vector<Seconds>(stops, change));
  auto out = table("rides.csv", "station,boardings,minutes");
  constexpr Seconds ready = 7 * 3600 + 45 * 60;
  for (Index limit : {1, 2, 3}) {
    const auto arrival = network.arrivals(from, ready, {limit});
    for (Index i = 0; i < arrival.size(); ++i)
      out << i << ',' << limit << ',' << (arrival[i] == never ? -1. : (arrival[i] - ready) / 60.) << '\n';
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc < 3) return 1;
  std::ifstream input(argv[2]);
  if (!input) return 1;
  if (std::string(argv[1]) == "period" && argc == 3)
    period(input);
  else if (std::string(argv[1]) == "rail" && argc == 4)
    rail(input, std::stoull(argv[3]));
  else
    return 1;
}
