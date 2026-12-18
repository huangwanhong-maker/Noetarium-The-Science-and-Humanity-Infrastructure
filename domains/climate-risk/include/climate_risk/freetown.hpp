// Input adapter for the World Bank/JBA Freetown PLT (data/registry/freetown-flood-risk.json).
// Both S1 (by occupancy code) and S2 (by area) identify the same event keys.
// Pass one table at a time to avoid counting each event twice.
#pragma once

#include <climate_risk/exposure.hpp>

#include <algorithm>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace climate_risk::exposure {

inline constexpr std::size_t freetown_years = 10000;

inline std::vector<Loss> freetown_plt(std::istream& input) {
  std::string line;
  if (!std::getline(input, line)) throw std::invalid_argument("Freetown: missing table");
  if (line.ends_with('\r')) line.pop_back();
  if (line != "areacode,event_id,period_no,occ_year,occ_month,occ_day,loss" &&
      line != "occupancycode,event_id,period_no,occ_year,occ_month,occ_day,loss")
    throw std::invalid_argument("Freetown: expected S1 or S2 period loss CSV header");
  std::vector<Loss> rows;
  while (std::getline(input, line)) {
    if (line.empty() || line == "\r") continue;
    if (std::count(line.begin(), line.end(), ',') != 6 || line.find(",,") != std::string::npos)
      throw std::invalid_argument("Freetown: expected seven fields");
    std::replace(line.begin(), line.end(), ',', ' ');
    std::istringstream row(line);
    std::string group, extra;
    long long event;
    int period, year, month, day;
    double amount;
    if (!(row >> group >> event >> period >> year >> month >> day >> amount) || row >> extra || event < 0 || period < 1 ||
        period > int(freetown_years) || !(amount >= 0 && std::isfinite(amount)))
      throw std::invalid_argument("Freetown: invalid period loss");
    rows.push_back({std::size_t(period - 1), std::uint64_t(event), amount});
  }
  if (rows.empty() || input.bad()) throw std::runtime_error("Freetown: empty or unreadable record");
  return rows;
}

} // namespace climate_risk::exposure
