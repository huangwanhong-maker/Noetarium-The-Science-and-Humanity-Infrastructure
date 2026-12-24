"""Pure GIS & WGS84 geodesy bridge for `optimization.event_scheduling.travel_route`.

Associates finalized `EventSchedule` trajectories with:
  1. WGS 84 ellipsoidal geodesy (exact `a = 6,378,137.0 m`, `1/f = 298.257223563`, Vincenty ellipsoidal
     geodesic distance, ECEF Cartesian conversion, and local East-North-Up tangent frames matching
     Noetarium's `domains/geodesy/figure` and `visualization/js/gis/frame.js`).
  2. Noetarium's ADR 0079 SpaceTime GIS record contract (`api/python/science/spacetime.py` and
     `visualization/js/gis/spacetime.js`): emits canonical `events`, `tracks`, and `flows` dicts
     with WGS 84 degrees and UTC epoch milliseconds.
  3. RFC 7946 GeoJSON `FeatureCollection` (`Point` stops/activities/summits + curved `LineString`
     movement arcs) ingestible directly by `visualization/js/gis/spacetime.js::recordFromGeoJSON`,
     `visualization/js/map/`, QGIS, and Leaflet/Folium in Google Colab.

Pure stdlib Python — zero external dependencies, zero filesystem/network I/O.
"""

from __future__ import annotations

import datetime
import math
from typing import Any, Dict, List, Optional, Tuple, Union

from ..context import ScheduleTime
from ..event import EventSchedule
from .context import TravelStaticContext
from .events import MoveEvent, TravelEvent
from .transport import GeoLocation, GeoPoint

WGS84_A = 6378137.0
WGS84_INV_F = 298.257223563
WGS84_F = 1.0 / WGS84_INV_F
WGS84_B = WGS84_A * (1.0 - WGS84_F)
WGS84_E2 = WGS84_F * (2.0 - WGS84_F)


def _as_point(x: Union[GeoPoint, GeoLocation]) -> GeoPoint:
    return x.geo_point if isinstance(x, GeoLocation) else x


def wgs84_geodesic_km(u: Union[GeoPoint, GeoLocation], v: Union[GeoPoint, GeoLocation]) -> float:
    """WGS 84 ellipsoidal geodesic surface distance in kilometres (Vincenty inverse with antipodal fallback)."""
    p1, p2 = _as_point(u), _as_point(v)
    if abs(p1.lat - p2.lat) <= 1e-12 and abs(p1.lon - p2.lon) <= 1e-12:
        return 0.0
    phi1, phi2 = math.radians(p1.lat), math.radians(p2.lat)
    L = math.radians(p2.lon - p1.lon)
    U1 = math.atan((1.0 - WGS84_F) * math.tan(phi1))
    U2 = math.atan((1.0 - WGS84_F) * math.tan(phi2))
    sinU1, cosU1 = math.sin(U1), math.cos(U1)
    sinU2, cosU2 = math.sin(U2), math.cos(U2)

    lam = L
    for _ in range(100):
        sin_lam, cos_lam = math.sin(lam), math.cos(lam)
        sin_sig = math.hypot(cosU2 * sin_lam, cosU1 * sinU2 - sinU1 * cosU2 * cos_lam)
        if sin_sig == 0.0:
            return 0.0
        cos_sig = sinU1 * sinU2 + cosU1 * cosU2 * cos_lam
        sig = math.atan2(sin_sig, cos_sig)
        sin_alpha = cosU1 * cosU2 * sin_lam / sin_sig
        cos2_alpha = 1.0 - sin_alpha * sin_alpha
        cos2_sig_m = (cos_sig - 2.0 * sinU1 * sinU2 / cos2_alpha) if cos2_alpha > 1e-15 else 0.0
        C = (WGS84_F / 16.0) * cos2_alpha * (4.0 + WGS84_F * (4.0 - 3.0 * cos2_alpha))
        lam_prev = lam
        lam = L + (1.0 - C) * WGS84_F * sin_alpha * (
            sig + C * sin_sig * (cos2_sig_m + C * cos_sig * (-1.0 + 2.0 * cos2_sig_m * cos2_sig_m))
        )
        if abs(lam - lam_prev) < 1e-12:
            u2 = cos2_alpha * (WGS84_A * WGS84_A - WGS84_B * WGS84_B) / (WGS84_B * WGS84_B)
            A = 1.0 + (u2 / 16384.0) * (4096.0 + u2 * (-768.0 + u2 * (320.0 - 175.0 * u2)))
            B = (u2 / 1024.0) * (256.0 + u2 * (-128.0 + u2 * (74.0 - 47.0 * u2)))
            delta_sig = B * sin_sig * (
                cos2_sig_m
                + (B / 4.0)
                * (
                    cos_sig * (-1.0 + 2.0 * cos2_sig_m * cos2_sig_m)
                    - (B / 6.0)
                    * cos2_sig_m
                    * (-3.0 + 4.0 * sin_sig * sin_sig)
                    * (-3.0 + 4.0 * cos2_sig_m * cos2_sig_m)
                )
            )
            return (WGS84_B * A * (sig - delta_sig)) / 1000.0

    # Safe spherical fallback for exact antipodes
    earth_r = 6371.0088
    dphi = phi2 - phi1
    dlam = L
    a = math.sin(dphi / 2.0) ** 2 + math.cos(phi1) * math.cos(phi2) * math.sin(dlam / 2.0) ** 2
    return 2.0 * earth_r * math.asin(math.sqrt(min(1.0, max(0.0, a))))


def wgs84_to_ecef(pt: Union[GeoPoint, GeoLocation]) -> Tuple[float, float, float]:
    """Convert WGS 84 (lat, lon, elev_m) to Earth-Centered Earth-Fixed (X, Y, Z) metres (matches geodesy::figure)."""
    p = _as_point(pt)
    phi, lam = math.radians(p.lat), math.radians(p.lon)
    sp, cp = math.sin(phi), math.cos(phi)
    n = WGS84_A / math.sqrt(1.0 - WGS84_E2 * sp * sp)
    h = float(p.elev_m)
    return (
        (n + h) * cp * math.cos(lam),
        (n + h) * cp * math.sin(lam),
        (n * (1.0 - WGS84_E2) + h) * sp,
    )


def wgs84_to_local_enu(
    origin: Union[GeoPoint, GeoLocation], target: Union[GeoPoint, GeoLocation]
) -> Tuple[float, float, float]:
    """Convert `target` into local East-North-Up metres centered at `origin` (matches visualization/js/gis/frame.js)."""
    o = _as_point(origin)
    ox, oy, oz = wgs84_to_ecef(o)
    tx, ty, tz = wgs84_to_ecef(target)
    dx, dy, dz = tx - ox, ty - oy, tz - oz
    phi, lam = math.radians(o.lat), math.radians(o.lon)
    sp, cp = math.sin(phi), math.cos(phi)
    sl, cl = math.sin(lam), math.cos(lam)
    east = -sl * dx + cl * dy
    north = -sp * cl * dx - sp * sl * dy + cp * dz
    up = cp * cl * dx + cp * sl * dy + sp * dz
    return (east, north, up)


def sample_geodesic_arc(
    u: Union[GeoPoint, GeoLocation], v: Union[GeoPoint, GeoLocation], segments: int = 10
) -> List[Tuple[float, float]]:
    """Sample `segments + 1` (lat_deg, lon_deg) great-circle arc points between `u` and `v` for smooth GIS map lines."""
    p1, p2 = _as_point(u), _as_point(v)
    if segments < 1 or (abs(p1.lat - p2.lat) <= 1e-9 and abs(p1.lon - p2.lon) <= 1e-9):
        return [(p1.lat, p1.lon), (p2.lat, p2.lon)]
    lat1, lon1 = math.radians(p1.lat), math.radians(p1.lon)
    lat2, lon2 = math.radians(p2.lat), math.radians(p2.lon)
    x1, y1, z1 = math.cos(lat1) * math.cos(lon1), math.cos(lat1) * math.sin(lon1), math.sin(lat1)
    x2, y2, z2 = math.cos(lat2) * math.cos(lon2), math.cos(lat2) * math.sin(lon2), math.sin(lat2)
    dot = max(-1.0, min(1.0, x1 * x2 + y1 * y2 + z1 * z2))
    omega = math.acos(dot)
    if omega < 1e-9:
        return [(p1.lat, p1.lon), (p2.lat, p2.lon)]
    sin_o = math.sin(omega)
    pts: List[Tuple[float, float]] = []
    for i in range(segments + 1):
        f = i / segments
        a = math.sin((1.0 - f) * omega) / sin_o
        b = math.sin(f * omega) / sin_o
        x = a * x1 + b * x2
        y = a * y1 + b * y2
        z = a * z1 + b * z2
        lat = math.degrees(math.atan2(z, math.hypot(x, y)))
        lon = math.degrees(math.atan2(y, x))
        pts.append((round(lat, 6), round(lon, 6)))
    return pts


def _to_ms_utc(static: TravelStaticContext, t: ScheduleTime, tz_offset_hours: float) -> int:
    local_dt = static.to_datetime(t.period, t.clock)
    utc_dt = local_dt - datetime.timedelta(hours=tz_offset_hours)
    return int(round(utc_dt.replace(tzinfo=datetime.timezone.utc).timestamp() * 1000.0))


def _to_iso(static: TravelStaticContext, t: ScheduleTime, tz_offset_hours: float) -> str:
    local_dt = static.to_datetime(t.period, t.clock)
    tz = datetime.timezone(datetime.timedelta(hours=tz_offset_hours))
    return local_dt.replace(tzinfo=tz).isoformat(timespec="minutes")


def _dur_hours(t0: ScheduleTime, t1: ScheduleTime) -> float:
    return max(0.0, (t1.period - t0.period) * 24.0 + (t1.clock - t0.clock))


def schedule_to_gis_summary(schedule: EventSchedule, static: TravelStaticContext) -> Dict[str, Any]:
    """Compute WGS 84 geodesic distance total, spatial bounding box, peak elevation, and leg counts."""
    pts: List[GeoPoint] = []
    total_geo_km = 0.0
    stops = 0
    moves = 0
    for entry in schedule.entries:
        ev = entry.event
        if not isinstance(ev, TravelEvent) or entry.kind == "skip_activity":
            continue
        if isinstance(ev, MoveEvent):
            p0 = ev.start_geo_position(static)
            p1 = ev.end_geo_position(static)
            if p0 is not None:
                pts.append(p0)
            if p1 is not None:
                pts.append(p1)
            if p0 is not None and p1 is not None:
                total_geo_km += wgs84_geodesic_km(p0, p1)
            moves += 1
        else:
            pt = ev.geo_position(static)
            if pt is not None:
                pts.append(pt)
                stops += 1
    if not pts:
        return {
            "total_geodesic_km": 0.0,
            "bbox": [0.0, 0.0, 0.0, 0.0],
            "peak_elev_m": 0,
            "stop_count": 0,
            "move_count": 0,
        }
    return {
        "total_geodesic_km": round(total_geo_km, 2),
        "bbox": [
            round(min(p.lat for p in pts), 6),
            round(min(p.lon for p in pts), 6),
            round(max(p.lat for p in pts), 6),
            round(max(p.lon for p in pts), 6),
        ],
        "peak_elev_m": max(p.elev_m for p in pts),
        "stop_count": stops,
        "move_count": moves,
    }


def schedule_to_spacetime_records(
    schedule: EventSchedule,
    static: TravelStaticContext,
    *,
    title: str = "Travel Schedule",
    tz_offset_hours: float = 9.0,
) -> Dict[str, Dict[str, Any]]:
    """Export an EventSchedule into Noetarium ADR 0079 SpaceTime records (`events`, `tracks`, `flows`).

    Schema matches `api/python/science/spacetime.py` and `visualization/js/gis/spacetime.js` exactly:
    WGS 84 degrees `(lat, lon)` and UTC epoch milliseconds `time`.
    """
    ev_time: List[int] = []
    ev_lat: List[float] = []
    ev_lon: List[float] = []
    ev_elev: List[float] = []
    ev_dur: List[float] = []
    ev_cost: List[float] = []
    ev_step: List[int] = []
    ev_labels: List[str] = []

    tr_time: List[int] = []
    tr_lat: List[float] = []
    tr_lon: List[float] = []
    tr_elev: List[float] = []
    tr_cum_cost: List[float] = []

    used_places: Dict[str, Dict[str, Any]] = {}
    flow_items: List[Dict[str, Any]] = []
    cum_jpy = 0.0

    for step_idx, entry in enumerate(schedule.entries, 1):
        delta_jpy = float(entry.incremental_costs[0]) if entry.incremental_costs else 0.0
        cum_jpy += delta_jpy
        ev = entry.event
        if not isinstance(ev, TravelEvent) or entry.kind == "skip_activity":
            continue
        ms0 = _to_ms_utc(static, entry.start_time, tz_offset_hours)
        ms1 = _to_ms_utc(static, entry.end_time, tz_offset_hours)
        dur_h = round(_dur_hours(entry.start_time, entry.end_time), 3)

        if isinstance(ev, MoveEvent):
            p0 = ev.start_geo_position(static)
            p1 = ev.end_geo_position(static)
            if p0 is not None and p1 is not None:
                if not tr_time or tr_time[-1] != ms0:
                    tr_time.append(ms0)
                    tr_lat.append(round(p0.lat, 6))
                    tr_lon.append(round(p0.lon, 6))
                    tr_elev.append(float(p0.elev_m))
                    tr_cum_cost.append(round(cum_jpy - delta_jpy, 1))
                tr_time.append(ms1)
                tr_lat.append(round(p1.lat, 6))
                tr_lon.append(round(p1.lon, 6))
                tr_elev.append(float(p1.elev_m))
                tr_cum_cost.append(round(cum_jpy, 1))

                for k in (ev.strategy.origin_key, ev.strategy.destination_key):
                    if k in static.locations and k not in used_places:
                        loc = static.locations[k]
                        used_places[k] = {
                            "id": k,
                            "lat": round(loc.lat, 6),
                            "lon": round(loc.lon, 6),
                            "name": loc.name,
                        }
                flow_items.append(
                    {
                        "from": ev.strategy.origin_key,
                        "to": ev.strategy.destination_key,
                        "time": ms0,
                        "until": ms1,
                        "value": ev.strategy.fare,
                        "geodesic_km": round(wgs84_geodesic_km(p0, p1), 2),
                        "mode": ev.strategy.mode,
                        "provider": ev.strategy.provider_label,
                    }
                )
        else:
            pt = ev.geo_position(static)
            if pt is not None:
                ev_time.append(ms0)
                ev_lat.append(round(pt.lat, 6))
                ev_lon.append(round(pt.lon, 6))
                ev_elev.append(float(pt.elev_m))
                ev_dur.append(dur_h)
                ev_cost.append(round(delta_jpy, 1))
                ev_step.append(step_idx)
                ev_labels.append(entry.description)

                tr_time.append(ms0)
                tr_lat.append(round(pt.lat, 6))
                tr_lon.append(round(pt.lon, 6))
                tr_elev.append(float(pt.elev_m))
                tr_cum_cost.append(round(cum_jpy, 1))

    return {
        "events": {
            "kind": "events",
            "title": f"{title} — Events",
            "time": ev_time,
            "lat": ev_lat,
            "lon": ev_lon,
            "values": {
                "elev_m": ev_elev,
                "duration_h": ev_dur,
                "monetary_delta": ev_cost,
                "step": ev_step,
            },
            "units": {"elev_m": "m", "duration_h": "h", "monetary_delta": "JPY", "step": "#"},
            "labels": ev_labels,
        },
        "tracks": {
            "kind": "tracks",
            "title": f"{title} — Track",
            "tracks": [
                {
                    "id": "itinerary",
                    "name": title,
                    "time": tr_time,
                    "lat": tr_lat,
                    "lon": tr_lon,
                    "values": {"elev_m": tr_elev, "cumulative_jpy": tr_cum_cost},
                }
            ],
            "units": {"elev_m": "m", "cumulative_jpy": "JPY"},
        },
        "flows": {
            "kind": "flows",
            "title": f"{title} — Flows",
            "places": list(used_places.values()),
            "flows": flow_items,
            "units": {"value": "JPY", "geodesic_km": "km"},
        },
    }


def schedule_to_geojson(
    schedule: EventSchedule,
    static: TravelStaticContext,
    *,
    title: str = "Travel Schedule",
    tz_offset_hours: float = 9.0,
    arc_segments: int = 10,
) -> Dict[str, Any]:
    """Export an EventSchedule as an RFC 7946 GeoJSON FeatureCollection with geodesic arcs and ISO timestamps."""
    features: List[Dict[str, Any]] = []
    cum_jpy = 0.0
    for step_idx, entry in enumerate(schedule.entries, 1):
        delta_jpy = float(entry.incremental_costs[0]) if entry.incremental_costs else 0.0
        cum_jpy += delta_jpy
        ev = entry.event
        if not isinstance(ev, TravelEvent) or entry.kind == "skip_activity":
            continue
        ms0 = _to_ms_utc(static, entry.start_time, tz_offset_hours)
        ms1 = _to_ms_utc(static, entry.end_time, tz_offset_hours)
        iso0 = _to_iso(static, entry.start_time, tz_offset_hours)
        iso1 = _to_iso(static, entry.end_time, tz_offset_hours)
        ann = entry.annotations_dict()

        if isinstance(ev, MoveEvent):
            p0 = ev.start_geo_position(static)
            p1 = ev.end_geo_position(static)
            if p0 is None or p1 is None:
                continue
            arc = sample_geodesic_arc(p0, p1, segments=arc_segments)
            features.append(
                {
                    "type": "Feature",
                    "geometry": {
                        "type": "LineString",
                        "coordinates": [[lon, lat] for lat, lon in arc],
                    },
                    "properties": {
                        "step": step_idx,
                        "kind": "move",
                        "origin": ev.strategy.origin_key,
                        "destination": ev.strategy.destination_key,
                        "mode": ev.strategy.mode,
                        "provider": ev.strategy.provider_label,
                        "fare": ev.strategy.fare,
                        "geodesic_km": round(wgs84_geodesic_km(p0, p1), 2),
                        "overnight": ev.strategy.covers_overnight_lodging,
                        "start_iso": iso0,
                        "end_iso": iso1,
                        "start_ms_utc": ms0,
                        "end_ms_utc": ms1,
                        "monetary_delta": round(delta_jpy, 1),
                        "cumulative_jpy": round(cum_jpy, 1),
                        "description": entry.description,
                    },
                }
            )
        else:
            pt = ev.geo_position(static)
            if pt is None:
                continue
            props: Dict[str, Any] = {
                "step": step_idx,
                "kind": entry.kind,
                "lat": round(pt.lat, 6),
                "lon": round(pt.lon, 6),
                "elev_m": pt.elev_m,
                "start_iso": iso0,
                "end_iso": iso1,
                "start_ms_utc": ms0,
                "end_ms_utc": ms1,
                "monetary_delta": round(delta_jpy, 1),
                "cumulative_jpy": round(cum_jpy, 1),
                "description": entry.description,
            }
            for k in ("activity_id", "location_key", "category", "title", "nights", "lodge_cost"):
                if k in ann:
                    props[k] = ann[k]
            features.append(
                {
                    "type": "Feature",
                    "geometry": {
                        "type": "Point",
                        "coordinates": [round(pt.lon, 6), round(pt.lat, 6), int(pt.elev_m)],
                    },
                    "properties": props,
                }
            )

    return {
        "type": "FeatureCollection",
        "name": title,
        "properties": schedule_to_gis_summary(schedule, static),
        "features": features,
    }
