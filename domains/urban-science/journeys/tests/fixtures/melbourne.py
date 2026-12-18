"""Independent event-graph reference for Melbourne rail, generated locally from a GTFS Schedule feed.

Victoria Department of Transport and Planning, GTFS Schedule, CC BY 4.0.
https://opendata.transport.vic.gov.au/dataset/gtfs-schedule
Changes include service-day selection, merging platforms, chaining through services and a modelled transfer time.
This script processes metropolitan trains only. No call to the network or changes to the source archive.
"""

from __future__ import annotations

import argparse
import csv
import datetime as dt
import hashlib
import sys
import zipfile
from bisect import bisect_left
from collections import defaultdict, deque
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[5] / "data" / "formats"))
import gtfs

CHANGE = 180
STATIONS = ["BOX", "CGB", "DNG", "FSS", "FSY", "WER"]


def service(feed, day):
    active = gtfs.trips_of(feed, gtfs.services_on(feed, day))
    if not active:
        raise ValueError("no trains on this date, use --date inside the downloaded feed's calendar")
    if "frequencies.txt" in feed.namelist():
        raise ValueError("reference requires explicit schedules")
    stops = {s["id"]: s["parent"] for s in gtfs.stops(feed)}
    calls = defaultdict(list)
    for row in gtfs._rows(feed, "stop_times.txt"):
        trip = row["trip_id"]
        if trip not in active:
            continue
        if not stops[row["stop_id"]]:
            raise ValueError("missing parent station")
        calls[trip].append((int(row["stop_sequence"]), stops[row["stop_id"]],
                            gtfs.seconds(row["arrival_time"]), gtfs.seconds(row["departure_time"]),
                            int(row["pickup_type"] or 0) == 0, int(row["drop_off_type"] or 0) == 0))
    if calls.keys() != active.keys():
        raise ValueError("missing stop times")
    for run in calls.values():
        run.sort()
        if len(run) < 2 or any(a[0] >= b[0] for a, b in zip(run, run[1:])):
            raise ValueError("invalid trip sequence")

    # The type 4 links in this feed permit staying on the vehicle. Keep BOTH calls at the join for dwell.
    succ, pred = {}, {}
    for row in gtfs._rows(feed, "transfers.txt"):
        u, v = row["from_trip_id"], row["to_trip_id"]
        if row["transfer_type"] != "4":
            raise ValueError("feed contains transfer rules beyond this reference's assumptions")
        if u in active and v in active:
            if u in succ or v in pred or calls[u][-1][1] != calls[v][0][1]:
                raise ValueError("inconsistent through service")
            succ[u], pred[v] = v, u
    stations = sorted({c[1] for run in calls.values() for c in run})
    index = {s: i for i, s in enumerate(stations)}
    trains = []
    seen = set()
    for trip in sorted(active.keys() - pred.keys()):
        train = []
        while trip is not None:
            if trip in seen:
                raise ValueError("cycle in through service")
            seen.add(trip)
            train.extend((index[p], arr, dep, pickup, dropoff) for _, p, arr, dep, pickup, dropoff in calls[trip])
            trip = succ.get(trip)
        if any(a[2] > b[1] for a, b in zip(train, train[1:])) or any(c[1] > c[2] for c in train):
            raise ValueError("non-monotonic through service")
        trains.append(train)
    if seen != active.keys():
        raise ValueError("unaccounted trips")
    print(f"{day}   {len(active)} trips   {len(succ)} through links   {len(trains)} trains   "
          f"{sum(map(len, trains))} calls   {len(index)} stations")
    return index, trains


def expanded(trains, n):
    # States are either waiting to board at a given station-time, or on a specific run at one of its calls.
    # Weight 1 for entering a train, 0 otherwise. Time is encoded in the vertices themselves.
    forward, backward = [], []

    def node():
        forward.append([])
        backward.append([])
        return len(forward) - 1

    def edge(u, v, weight):
        forward[u].append((v, weight))
        backward[v].append((u, weight))

    departures = [dict() for _ in range(n)]
    arrivals = [[] for _ in range(n)]
    for train in trains:
        aboard = [node() for _ in train]
        for i, (p, arr, dep, pickup, dropoff) in enumerate(train):
            if i and dropoff:
                arrivals[p].append((arr, aboard[i]))
            if i + 1 == len(train):
                continue
            edge(aboard[i], aboard[i + 1], 0)
            if pickup:
                if dep not in departures[p]:
                    departures[p][dep] = node()
                edge(departures[p][dep], aboard[i + 1], 1)
    for p, events in enumerate(departures):
        times = sorted(events)
        for a, b in zip(times, times[1:]):
            edge(events[a], events[b], 0)
        for arr, u in arrivals[p]:
            j = bisect_left(times, arr + CHANGE)
            if j < len(times):
                edge(u, events[times[j]], 0)
    print(f"{len(forward)} event vertices   {sum(map(len, forward))} arcs")
    return (forward, [list(d.items()) for d in departures], arrivals), (backward, arrivals, [list(d.items()) for d in departures])


def reference(graph, origin, when, reverse, limit):
    # Multi-source 0-1 BFS gives the fewest boardings for every event, independent of the C++ stop-round method.
    arcs, starts, ends = graph
    work = deque()
    distance = [limit + 1] * len(arcs)
    for t, u in starts[origin]:
        if (t <= when if reverse else t >= when):
            work.append(u)
            distance[u] = 0
    while work:
        u = work.popleft()
        for v, weight in arcs[u]:
            candidate = distance[u] + weight
            if distance[v] > candidate:
                distance[v] = candidate
                if weight:
                    work.append(v)
                else:
                    work.appendleft(v)
    select = max if reverse else min
    result = [select((t for t, u in events if distance[u] <= limit), default=-1) for events in ends]
    result[origin] = when
    return result


def generate(args):
    print("SHA-256", hashlib.sha256(args.feed.read_bytes()).hexdigest())
    with zipfile.ZipFile(args.feed) as feed:
        stations, trains = service(feed, args.date)
        if args.stations:
            metadata = {s["id"]: s for s in gtfs.stops(feed) if s["location_type"] == 1}
            if not stations.keys() <= metadata.keys():
                raise ValueError("missing parent station coordinates")
            with args.stations.open("w", encoding="utf-8", newline="") as f:
                table = csv.writer(f, delimiter="\t", lineterminator="\n")
                table.writerow(["index", "gtfs_id", "latitude", "longitude", "name"])
                for key, index in stations.items():
                    s = metadata[key]
                    table.writerow([index, key, s["lat"], s["lon"], s["name"]])
    graphs = expanded(trains, len(stations))
    queries = []
    for station in STATIONS:
        origin = stations["vic:rail:" + station]
        for reverse in (False, True):
            for clock in ("07:45:00", "16:13:37", "23:50:00"):
                when = gtfs.seconds(clock)
                for limit in (1, 3):
                    times = reference(graphs[reverse], origin, when, reverse, limit)
                    queries.append([origin, int(reverse), when, limit, *times])
                    if station == "BOX" and clock == "07:45:00" and not reverse:
                        count = sum(0 <= time - when <= 3600 for time in times)
                        print(f"Box Hill, {clock}, <= {limit} boardings   {count} stations within one hour")
    print(f"{len(queries)} queries   {len(queries) * len(stations)} station results   "
          f"{sum(q[4:].count(-1) for q in queries)} unreachable")
    with args.output.open("w", encoding="ascii") as out:
        def write(*args):
            print(*args, sep="\t", file=out)

        write(len(stations), len(trains), CHANGE, len(queries))
        for train in trains:
            write(len(train))
            for call in train:
                write(*map(int, call))
        for q in queries:
            write(*q)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--feed", type=Path, required=True, help="Melbourne metropolitan rail 2.zip")
    parser.add_argument("--date", type=dt.date.fromisoformat, default=dt.date(2026, 12, 2))
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--stations", type=Path, help="optional station index and GTFS coordinates as TSV")
    args = parser.parse_args()
    paths = [path.resolve() for path in (args.feed, args.output, args.stations) if path]
    if len(set(paths)) != len(paths):
        parser.error("choose distinct feed and output paths")
    generate(args)
