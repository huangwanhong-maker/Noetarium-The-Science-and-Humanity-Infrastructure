"""Read fixed public sources from the Noetarium data library and prepare the editorial atlas."""
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import json
import math
import sys

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
CACHE = ROOT / "data/cache"
sys.path.insert(0, str(ROOT / "data/formats"))
sys.path.insert(0, str(ROOT / "data/products"))
from netcdf3 import Dataset
from naming import POLICY, AREAS

SERIES = ("electricity-access", "urban-share", "population", "co2-per-capita", "ghg-per-capita")
YEARS = list(range(2000, 2025))


def verified(folder, filename, sources):
    manifest = json.loads((folder / "retrieval.json").read_bytes())
    items = manifest.get("requests") or manifest["files"]
    entry = next(e for e in items if e["file"] == filename)
    raw = (folder / filename).read_bytes()
    digest = sha256(raw).hexdigest()
    if digest != entry["sha256"]:
        raise ValueError(f"Source changed: {folder.name}/{filename}")
    sources.append(dict(file=(folder / filename).relative_to(CACHE).as_posix(), sha256=digest,
                        url=entry.get("url", ""), retrieved=manifest.get("retrieved_at")))
    return raw


def distance(lon, lat, x, y):
    a = math.sin(math.radians(lat-y)/2)**2
    a += math.cos(math.radians(lat))*math.cos(math.radians(y))*math.sin(math.radians(lon-x)/2)**2
    return 12742 * math.asin(min(1, math.sqrt(a)))


def atlas():
    sources = []
    base = CACHE / "worldbank-indicators"
    econ = json.loads(verified(base / SERIES[0], "economies.json", sources))[1]
    data = {}
    for item in econ:
        if item["region"]["value"] == "Aggregates":
            continue
        data[item["id"]] = dict(code=item["id"], name=item["name"].strip(), region=item["region"]["value"].strip(),
                                series={}, cities=[])
    for profile in SERIES:
        rows = json.loads(verified(base / profile, "values.json", sources))[1]
        seen = set()
        for row in rows:
            code = row["countryiso3code"]
            year = int(row["date"])
            if code in data and year in YEARS:
                if (code, year) in seen:
                    raise ValueError("Duplicate economy-year")
                seen.add((code, year))
                values = data[code]["series"].setdefault(profile, [None]*len(YEARS))
                values[year-YEARS[0]] = row["value"]
    for item in data.values():
        for profile in SERIES:
            item["series"].setdefault(profile, [None]*len(YEARS))
    data = {k:v for k,v in data.items() if any(x is not None for x in v["series"]["electricity-access"])}
    grid = {}
    for var in ("tmin", "tmax", "ppt"):
        dataset = Dataset(verified(CACHE / "terraclimate-normals/medium", var+".nc", sources))
        grid[var] = dataset.array(var)
        if var == "tmin":
            lons, lats = dataset.array("lon"), dataset.array("lat")
        elif not (np.array_equal(lons, dataset.array("lon")) and np.array_equal(lats, dataset.array("lat"))):
            raise ValueError("Climate coordinates differ")
    places = json.loads(verified(CACHE / "natural-earth-50m", "ne_50m_populated_places.geojson", sources))
    by_economy = defaultdict(list)
    for feat in places["features"]:
        p = feat["properties"]
        x,y = feat["geometry"]["coordinates"][:2]
        _, keep = POLICY.place(p["NAME"], p["FEATURECLA"], (p["ADM0_A3"], p.get("SOV_A3")), x, y, AREAS)
        code = p.get("ISO_A2")
        # Use the source's map-unit identifier. Avoid assigning dependencies to a sovereign by fallback.
        candidates = [p.get("ADM0_A3")]
        if code:
            candidates.extend(it["id"] for it in econ if it["iso2Code"] == code)
        match = next((k for k in candidates if k in data), None)
        if keep and match:
            by_economy[match].append((int(p.get("POP_MAX") or 0), p["NAME"], x, y))
    for code, group in by_economy.items():
        selected = []
        for rank, name, x, y in sorted(group, key=lambda row:(-row[0],row[1])):
            if selected and (rank < 1000000 or distance(x,y,selected[0]["x"],selected[0]["y"]) < 250):
                continue
            ii = np.where(np.abs(lats-y) <= .26)[0]
            jj = np.where(np.abs((lons-x+180)%360-180) <= .26/max(.03, math.cos(math.radians(y))))[0]
            candidates = sorted((distance(x,y,float(lons[j]),float(lats[i])),i,j) for i in ii for j in jj)
            for km, i, j in candidates:
                if km>25 or not all(np.isfinite(g[:,i,j]).all() for g in grid.values()):
                    continue
                c = dict(name=name,x=round(x,5),y=round(y,5),grid_x=round(float(lons[j]),5),
                         grid_y=round(float(lats[i]),5),distance_km=round(km,2),
                         months={k:[round(float(v),3) for v in g[:,i,j]] for k,g in grid.items()})
                if any(a>b for a,b in zip(c["months"]["tmin"], c["months"]["tmax"])) or min(c["months"]["ppt"])<0:
                    raise ValueError("Climate ranges failed")
                selected.append(c)
                break
            if len(selected) == 2:
                break
        data[code]["cities"] = selected
    out = dict(years=YEARS, sources=sources, economies=sorted(data.values(),key=lambda e:(e["region"],e["name"])))
    (HERE/"atlas-data.json").write_text(json.dumps(out, ensure_ascii=False, separators=(",",":"),allow_nan=False)+"\n",encoding="utf-8")
    print(len(data),"economies,",sum(len(e["cities"]) for e in data.values()),"city profiles,",len(sources),"sources")


if __name__ == "__main__":
    atlas()
