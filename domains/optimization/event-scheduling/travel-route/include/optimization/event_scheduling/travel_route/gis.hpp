// Pure GIS interoperability bridge for `optimization::event_scheduling::travel_route`.
//
// Associates scheduled travel-route solutions (`EventSchedule<TravelStaticContext, TravelState>`) with:
//   1. Noetarium's `geodesy::figure` & `geodesy::geodesic` (Karney 2013 WGS 84 geodesic arcs & ECEF/ENU frames).
//   2. Noetarium's ADR 0079 SpaceTime GIS record contract (`visualization/js/gis/spacetime.js`,
//      `api/python/science/spacetime.py`): emits canonical `events`, `tracks`, and `flows` JSON records
//      (WGS 84 degrees, UTC epoch milliseconds).
//   3. Standard RFC 7946 GeoJSON `FeatureCollection` (`Point` stops/activities/stays + geodesic `LineString`
//      movements) ingestible by `visualization/js/gis/spacetime.js::recordFromGeoJSON`, `visualization/js/map/`,
//      QGIS, and Leaflet/Folium notebooks.
//
// Pure serialization only — zero filesystem I/O, zero network I/O, zero UI coupling.

#pragma once

#include <optimization/event_scheduling/event.hpp>
#include <optimization/event_scheduling/travel_route/context.hpp>
#include <optimization/event_scheduling/travel_route/events.hpp>
#include <optimization/event_scheduling/travel_route/transport.hpp>

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optimization::event_scheduling::travel_route::gis {

namespace detail {

inline std::string json_escape(const std::string& s) {
  std::ostringstream os;
  os << '"';
  for (unsigned char c : s) {
    switch (c) {
      case '"': os << "\\\""; break;
      case '\\': os << "\\\\"; break;
      case '\b': os << "\\b"; break;
      case '\f': os << "\\f"; break;
      case '\n': os << "\\n"; break;
      case '\r': os << "\\r"; break;
      case '\t': os << "\\t"; break;
      default:
        if (c < 0x20) {
          os << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec;
        } else {
          os << static_cast<char>(c);
        }
    }
  }
  os << '"';
  return os.str();
}

inline std::int64_t schedule_time_to_ms_utc(const TravelStaticContext& st,
                                            const optimization::event_scheduling::ScheduleTime& t,
                                            double tz_offset_hours) {
  const DateTime dt = st.to_datetime(t.period, t.clock);
  const std::int64_t utc_sec = dt.epoch_seconds - static_cast<std::int64_t>(std::llround(tz_offset_hours * 3600.0));
  return utc_sec * 1000;
}

inline std::string schedule_time_to_iso(const TravelStaticContext& st,
                                        const optimization::event_scheduling::ScheduleTime& t,
                                        double tz_offset_hours) {
  const std::string ymd = st.date_at(t.period);
  const int total_min = static_cast<int>(std::llround(t.clock * 60.0));
  const int hh = std::clamp(total_min / 60, 0, 23);
  const int mm = std::clamp(total_min % 60, 0, 59);
  const int tz_min = static_cast<int>(std::llround(tz_offset_hours * 60.0));
  const char sign = tz_min >= 0 ? '+' : '-';
  const int atz = std::abs(tz_min);
  char buf[40];
  std::snprintf(buf, sizeof buf, "%sT%02d:%02d:00%c%02d:%02d", ymd.c_str(), hh, mm, sign, atz / 60, atz % 60);
  return std::string(buf);
}

inline double schedule_duration_hours(const optimization::event_scheduling::ScheduleTime& t0,
                                      const optimization::event_scheduling::ScheduleTime& t1) {
  return std::max(0.0, static_cast<double>(t1.period - t0.period) * 24.0 + (t1.clock - t0.clock));
}

}  // namespace detail

struct GisScheduleSummary {
  double total_geodesic_km = 0.0;
  double south = 0.0;
  double west = 0.0;
  double north = 0.0;
  double east = 0.0;
  int peak_elev_m = 0;
  std::size_t stop_count = 0;
  std::size_t move_count = 0;
};

inline GisScheduleSummary summarize_schedule_gis(
    const optimization::event_scheduling::EventSchedule<TravelStaticContext, TravelState>& schedule,
    const TravelStaticContext& st) {
  GisScheduleSummary out;
  bool has_pt = false;
  auto touch = [&](const GeoPoint& p) {
    if (!has_pt) {
      out.south = out.north = p.lat;
      out.west = out.east = p.lon;
      out.peak_elev_m = p.elev_m;
      has_pt = true;
    } else {
      out.south = std::min(out.south, p.lat);
      out.north = std::max(out.north, p.lat);
      out.west = std::min(out.west, p.lon);
      out.east = std::max(out.east, p.lon);
      out.peak_elev_m = std::max(out.peak_elev_m, p.elev_m);
    }
  };

  for (const auto& entry : schedule.entries) {
    const auto* spatial = dynamic_cast<const SpatialTravelEvent*>(entry.event.get());
    if (!spatial) continue;
    if (const auto* mv = dynamic_cast<const MoveEvent*>(entry.event.get())) {
      const auto p0 = mv->start_geo_position(st);
      const auto p1 = mv->end_geo_position(st);
      if (p0.has_value()) touch(*p0);
      if (p1.has_value()) touch(*p1);
      if (p0.has_value() && p1.has_value()) {
        out.total_geodesic_km += geodesic_km(*p0, *p1);
      }
      ++out.move_count;
    } else if (entry.kind() != "skip_activity") {
      if (const auto pt = spatial->geo_position(st); pt.has_value()) {
        touch(*pt);
        ++out.stop_count;
      }
    }
  }
  return out;
}

// Export an EventSchedule as an ADR 0079 SpaceTime JSON bundle {"events": ..., "tracks": ..., "flows": ...}
// matching `visualization/js/gis/spacetime.js` and `api/python/science/spacetime.py`.
inline std::string schedule_to_spacetime_json(
    const optimization::event_scheduling::EventSchedule<TravelStaticContext, TravelState>& schedule,
    const TravelStaticContext& st,
    const std::string& title = "Travel Schedule",
    double tz_offset_hours = 9.0) {
  std::vector<std::int64_t> ev_time;
  std::vector<double> ev_lat, ev_lon, ev_elev, ev_dur, ev_step;
  std::vector<std::string> ev_labels;

  std::vector<std::int64_t> tr_time;
  std::vector<double> tr_lat, tr_lon, tr_elev;

  std::unordered_map<std::string, GeoLocation> used_places;
  struct FlowRow {
    std::string from;
    std::string to;
    std::int64_t t0;
    std::int64_t t1;
    int fare;
    double geo_km;
    std::string mode;
    std::string provider;
  };
  std::vector<FlowRow> flow_rows;

  std::size_t step_idx = 0;
  for (const auto& entry : schedule.entries) {
    ++step_idx;
    if (entry.kind() == "skip_activity") continue;
    const auto* spatial = dynamic_cast<const SpatialTravelEvent*>(entry.event.get());
    if (!spatial) continue;
    const std::int64_t ms0 = detail::schedule_time_to_ms_utc(st, entry.start_time, tz_offset_hours);
    const std::int64_t ms1 = detail::schedule_time_to_ms_utc(st, entry.end_time, tz_offset_hours);
    const double dur_h = detail::schedule_duration_hours(entry.start_time, entry.end_time);

    if (const auto* mv = dynamic_cast<const MoveEvent*>(entry.event.get())) {
      const auto p0 = mv->start_geo_position(st);
      const auto p1 = mv->end_geo_position(st);
      if (p0.has_value() && p1.has_value()) {
        if (tr_time.empty() || tr_time.back() != ms0) {
          tr_time.push_back(ms0);
          tr_lat.push_back(p0->lat);
          tr_lon.push_back(p0->lon);
          tr_elev.push_back(static_cast<double>(p0->elev_m));
        }
        tr_time.push_back(ms1);
        tr_lat.push_back(p1->lat);
        tr_lon.push_back(p1->lon);
        tr_elev.push_back(static_cast<double>(p1->elev_m));
        if (st.locations.contains(mv->strategy.origin_key)) {
          used_places[mv->strategy.origin_key] = st.location(mv->strategy.origin_key);
        }
        if (st.locations.contains(mv->strategy.destination_key)) {
          used_places[mv->strategy.destination_key] = st.location(mv->strategy.destination_key);
        }
        flow_rows.push_back(FlowRow{mv->strategy.origin_key, mv->strategy.destination_key, ms0, ms1,
                                    mv->strategy.fare, geodesic_km(*p0, *p1), mv->strategy.mode,
                                    mv->strategy.provider_label});
      }
    } else if (const auto pt = spatial->geo_position(st); pt.has_value()) {
      ev_time.push_back(ms0);
      ev_lat.push_back(pt->lat);
      ev_lon.push_back(pt->lon);
      ev_elev.push_back(static_cast<double>(pt->elev_m));
      ev_dur.push_back(dur_h);
      ev_step.push_back(static_cast<double>(step_idx));
      ev_labels.push_back(entry.description);

      tr_time.push_back(ms0);
      tr_lat.push_back(pt->lat);
      tr_lon.push_back(pt->lon);
      tr_elev.push_back(static_cast<double>(pt->elev_m));
    }
  }

  auto write_num_arr = [](std::ostringstream& os, const auto& vec) {
    os << '[';
    for (std::size_t i = 0; i < vec.size(); ++i) {
      if (i > 0) os << ',';
      os << vec[i];
    }
    os << ']';
  };

  std::ostringstream os;
  os << std::fixed << std::setprecision(6);
  os << "{\"events\":{\"kind\":\"events\",\"title\":" << detail::json_escape(title + " — Events")
     << ",\"time\":";
  write_num_arr(os, ev_time);
  os << ",\"lat\":";
  write_num_arr(os, ev_lat);
  os << ",\"lon\":";
  write_num_arr(os, ev_lon);
  os << ",\"values\":{\"elev_m\":";
  write_num_arr(os, ev_elev);
  os << ",\"duration_h\":";
  write_num_arr(os, ev_dur);
  os << ",\"step\":";
  write_num_arr(os, ev_step);
  os << "},\"units\":{\"elev_m\":\"m\",\"duration_h\":\"h\",\"step\":\"#\"},\"labels\":[";
  for (std::size_t i = 0; i < ev_labels.size(); ++i) {
    if (i > 0) os << ',';
    os << detail::json_escape(ev_labels[i]);
  }
  os << "]},\"tracks\":{\"kind\":\"tracks\",\"title\":" << detail::json_escape(title + " — Track")
     << ",\"tracks\":[{\"id\":\"itinerary\",\"name\":" << detail::json_escape(title) << ",\"time\":";
  write_num_arr(os, tr_time);
  os << ",\"lat\":";
  write_num_arr(os, tr_lat);
  os << ",\"lon\":";
  write_num_arr(os, tr_lon);
  os << ",\"values\":{\"elev_m\":";
  write_num_arr(os, tr_elev);
  os << "}}],\"units\":{\"elev_m\":\"m\"}},\"flows\":{\"kind\":\"flows\",\"title\":"
     << detail::json_escape(title + " — Flows") << ",\"places\":[";
  bool first = true;
  for (const auto& [k, loc] : used_places) {
    if (!first) os << ',';
    first = false;
    os << "{\"id\":" << detail::json_escape(k) << ",\"lat\":" << loc.lat << ",\"lon\":" << loc.lon
       << ",\"name\":" << detail::json_escape(loc.name) << '}';
  }
  os << "],\"flows\":[";
  for (std::size_t i = 0; i < flow_rows.size(); ++i) {
    if (i > 0) os << ',';
    const auto& f = flow_rows[i];
    os << "{\"from\":" << detail::json_escape(f.from) << ",\"to\":" << detail::json_escape(f.to)
       << ",\"time\":" << f.t0 << ",\"until\":" << f.t1 << ",\"value\":" << f.fare
       << ",\"geodesic_km\":" << f.geo_km << ",\"mode\":" << detail::json_escape(f.mode)
       << ",\"provider\":" << detail::json_escape(f.provider) << '}';
  }
  os << "],\"units\":{\"value\":\"JPY\",\"geodesic_km\":\"km\"}}}";
  return os.str();
}

// Export an EventSchedule as an RFC 7946 GeoJSON FeatureCollection with Karney WGS 84 geodesic arcs.
inline std::string schedule_to_geojson(
    const optimization::event_scheduling::EventSchedule<TravelStaticContext, TravelState>& schedule,
    const TravelStaticContext& st,
    const std::string& title = "Travel Schedule",
    double tz_offset_hours = 9.0,
    int geodesic_samples = 10) {
  std::ostringstream os;
  os << std::fixed << std::setprecision(6);
  os << "{\"type\":\"FeatureCollection\",\"name\":" << detail::json_escape(title) << ",\"features\":[";
  bool first = true;
  std::size_t step_idx = 0;
  for (const auto& entry : schedule.entries) {
    ++step_idx;
    if (entry.kind() == "skip_activity") continue;
    const auto* spatial = dynamic_cast<const SpatialTravelEvent*>(entry.event.get());
    if (!spatial) continue;

    const std::int64_t ms0 = detail::schedule_time_to_ms_utc(st, entry.start_time, tz_offset_hours);
    const std::int64_t ms1 = detail::schedule_time_to_ms_utc(st, entry.end_time, tz_offset_hours);
    const std::string iso0 = detail::schedule_time_to_iso(st, entry.start_time, tz_offset_hours);
    const std::string iso1 = detail::schedule_time_to_iso(st, entry.end_time, tz_offset_hours);

    if (const auto* mv = dynamic_cast<const MoveEvent*>(entry.event.get())) {
      const auto p0 = mv->start_geo_position(st);
      const auto p1 = mv->end_geo_position(st);
      if (!p0.has_value() || !p1.has_value()) continue;
      if (!first) os << ',';
      first = false;
      const auto arc = sample_geodesic_polyline(*p0, *p1, geodesic_samples);
      os << "{\"type\":\"Feature\",\"geometry\":{\"type\":\"LineString\",\"coordinates\":[";
      for (std::size_t i = 0; i < arc.size(); ++i) {
        if (i > 0) os << ',';
        os << '[' << arc[i].second << ',' << arc[i].first << ']';
      }
      os << "]},\"properties\":{\"step\":" << step_idx << ",\"kind\":\"move\""
         << ",\"origin\":" << detail::json_escape(mv->strategy.origin_key)
         << ",\"destination\":" << detail::json_escape(mv->strategy.destination_key)
         << ",\"mode\":" << detail::json_escape(mv->strategy.mode)
         << ",\"provider\":" << detail::json_escape(mv->strategy.provider_label)
         << ",\"fare\":" << mv->strategy.fare
         << ",\"geodesic_km\":" << geodesic_km(*p0, *p1)
         << ",\"overnight\":" << (mv->strategy.covers_overnight_lodging ? "true" : "false")
         << ",\"start_iso\":" << detail::json_escape(iso0)
         << ",\"end_iso\":" << detail::json_escape(iso1)
         << ",\"start_ms_utc\":" << ms0 << ",\"end_ms_utc\":" << ms1
         << ",\"description\":" << detail::json_escape(entry.description) << "}}";
    } else if (const auto pt = spatial->geo_position(st); pt.has_value()) {
      if (!first) os << ',';
      first = false;
      os << "{\"type\":\"Feature\",\"geometry\":{\"type\":\"Point\",\"coordinates\":[" << pt->lon << ',' << pt->lat
         << ',' << pt->elev_m << "]},\"properties\":{\"step\":" << step_idx
         << ",\"kind\":" << detail::json_escape(entry.kind())
         << ",\"elev_m\":" << pt->elev_m
         << ",\"start_iso\":" << detail::json_escape(iso0)
         << ",\"end_iso\":" << detail::json_escape(iso1)
         << ",\"start_ms_utc\":" << ms0 << ",\"end_ms_utc\":" << ms1
         << ",\"description\":" << detail::json_escape(entry.description) << "}}";
    }
  }
  os << "]}";
  return os.str();
}

}  // namespace optimization::event_scheduling::travel_route::gis
