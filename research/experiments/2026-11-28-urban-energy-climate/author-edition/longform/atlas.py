"""Typeset the fixed edition's comparative readings, tables and figures from the bundled observations."""
from calendar import month_abbr
from hashlib import sha256
from pathlib import Path
from statistics import median
import json
import math
import re
import unicodedata

HERE = Path(__file__).resolve().parent
DATA = json.loads((HERE/"atlas-data.json").read_bytes())
ECON = DATA["economies"]
YEARS = DATA["years"]
A,U,P,C,G = ("electricity-access","urban-share","population","co2-per-capita","ghg-per-capita")
DAYS = (31,28,31,30,31,30,31,31,30,31,30,31)
MONTH = list(month_abbr)[1:]
REGIONS = sorted({e["region"] for e in ECON})
PP = r"\%"
SEP = r"\\"
NODATA = r"\textcolor{soft}{·}"
ZERO = 1e-8


def esc(s):
    table = {"&":r"\&","%":r"\%","$":r"\$","#":r"\#","_":r"\_","{":r"\{","}":r"\}","~":r"\textasciitilde{}"}
    return "".join(table.get(c,c) for c in str(s))


def fmt(n, prec=1):
    if n is None:
        return NODATA
    return f"{n:,.{prec}f}"


def heading(kicker,title):
    return r"\profilehead{"+esc(kicker)+"}{"+esc(title)+"}"


def table(head,rows,cols):
    return "\n".join([r"\begin{tabular*}{\linewidth}{@{\extracolsep{\fill}}"+cols+"@{}}",r"\toprule",
                      " & ".join(head)+SEP,r"\midrule",*(" & ".join(row)+SEP for row in rows),r"\bottomrule",r"\end{tabular*}"])


def value(e,k,y):
    return e["series"][k][y-2000]


def complete(e,keys):
    return [y for y in YEARS if all(value(e,k,y) is not None for k in keys)]


def median_for(e,k,y):
    vals=[value(peer,k,y) for peer in ECON if peer["region"]==e["region"] and peer["code"]!=e["code"]]
    vals=[v for v in vals if v is not None]
    return (median(vals),len(vals)) if vals else (None,0)


def points(n):
    return fmt(abs(n),2)+" percentage "+("point" if abs(abs(n)-1)<ZERO else "points")


def economy(e):
    n,code=esc(e["name"]),e["code"]
    lines=[r"\clearpage\phantomsection\label{econ"+code+"}",heading(e["region"]+"  /  Economy series",e["name"]),
           r"{\small World Development Indicators \hfill "+code+r" \enspace|\enspace 2000–2024\par}",
           r"\subfield{Electricity, Urban Settlement And Emissions}"]
    rows=[]
    for i,y in enumerate(YEARS):
        a,u,p,c,g=[e["series"][k][i] for k in (A,U,P,C,G)]
        rows.append([str(y),fmt(a),fmt(u),fmt(p/1e6 if p is not None else None,3),fmt(c,2),fmt(g,2)])
    lines += [r"{\small\renewcommand{\arraystretch}{0.93}",table(["Year","Access (\\%)","Urban (\\%)","Pop. (M)",r"CO\textsubscript{2}/person","GHG/person"],rows,"lrrrrr"),"}",
              r"{\footnotesize M = million people. Emissions in tonnes CO\textsubscript{2}e/person, excluding land use, land-use change and forestry. A dot marks a missing value.\par}"]
    good=complete(e,(A,U))
    if good:
        y=good[-1]; a,u=value(e,A,y),value(e,U,y)
        if u>ZERO:
            lo,hi=max(0.,u-a)*100/u,min(u,100-a)*100/u
            lines += [r"\subfield{Urban Access Bounds}",
                      f"In {y}, national access of {fmt(a,2)}{PP} and urban residence of {fmt(u,2)}{PP} allow {fmt(lo,2)}–{fmt(hi,2)}{PP} of urban residents to lack access. The interval uses the reported shares at face value."]
    ys=complete(e,(A,P))
    if len(ys)>1:
        f,t=ys[0],ys[-1]; pf,pt=value(e,P,f),value(e,P,t)
        af,at=value(e,A,f),value(e,A,t)
        base=pf*(1-af/100); end=pt*(1-at/100)
        rate=-.5*(pf+pt)*(at-af)/100; pop=.5*(2-(af+at)/100)*(pt-pf)
        assert math.isclose(end-base,rate+pop,rel_tol=1e-8,abs_tol=1e-4)
        lines += [r"\subfield{Population And Coverage}",
                  f"Estimated numbers outside coverage were {fmt(base/1000,1)} thousand in {f} and {fmt(end/1000,1)} thousand in {t}. Population change accounts arithmetically for {fmt(pop/1000,1)} thousand of the difference and coverage change for {fmt(rate/1000,1)} thousand."]
    windows=[(value(e,A,y+5)-value(e,A,y),y) for y in YEARS[:-5]
             if value(e,A,y) is not None and value(e,A,y+5) is not None]
    if windows:
        diff,y=max(windows,key=lambda pair:abs(pair[0]))
        if abs(diff)>.005:
            direction="increase" if diff>0 else "decrease"
            lines.append(f"The largest five-year access movement was {points(diff)} ({direction}, {y}–{y+5}).")
        else:
            lines.append(f"Across {len(windows)} five-year endpoint pairs the reported access change stayed below 0.005 percentage point in magnitude. Reliability and affordability require a different series.")
    ys=complete(e,(C,G))
    if ys:
        y=ys[-1]; c=value(e,C,y); g=value(e,G,y); med,num=median_for(e,G,y)
        if num:
            lines += [r"\subfield{Emissions Comparison}",f"In {y} GHG emissions per person were {fmt(g,2)} tonnes, against a median of {fmt(med,2)} for {num} regional peers. The corresponding local economy-wide CO\\textsubscript{{2}} figure was {fmt(c,2)} tonnes."]
    return "\n".join(lines)


def seasonal(c):
    t=c["months"]; lo,hi,r=(t[k] for k in ("tmin","tmax","ppt"))
    mid=[(a+b)/2 for a,b in zip(lo,hi)]
    heat=[max(0,18-a)*d for a,d in zip(mid,DAYS)]
    cool=[max(0,a-24)*d for a,d in zip(mid,DAYS)]
    windows=[sum(r[(i+j)%12] for j in range(3)) for i in range(12)]
    q=max(range(12),key=windows.__getitem__)
    return lo,hi,r,mid,heat,cool,q,windows[q]


def chart(r,lo,hi):
    # Vector marks in source units. Rounding applies only to printed coordinates.
    def line(x1,y1,x2,y2):
        return f"\\Line({x1:.1f},{y1:.1f})({x2:.1f},{y2:.1f})"
    base=8
    t0=math.floor((min(lo)-2)/10)*10;t1=math.ceil((max(hi)+2)/10)*10
    y=lambda v:base+43*(v-t0)/(t1-t0)
    maxr=max(1,max(r))
    pieces=[r"{\setlength{\unitlength}{1mm}\begin{picture}(150,55)"]
    for t in range(t0,t1+1,10):
        pieces.extend([r"\color{axisgray}",line(11,y(t),145,y(t)),f"\\put(1,{y(t)-1:.1f}){{\\tiny {t}}}"])
    for i,rain in enumerate(r):
        x=16+i*11.1
        pieces.append(f"\\color{{palerain}}\\put({x-2.3:.1f},{base:.1f}){{\\rule{{4.6mm}}{{{max(0.02,38*rain/maxr):.2f}mm}}}}")
        pieces.append(f"\\color{{soft}}\\put({x-2.3:.1f},2){{\\tiny {MONTH[i]}}}")
    for vals,color in [(lo,"teal"),(hi,"warm")]:
        pieces.append(r"\color{"+color+"}")
        for i in range(11):
            pieces.append(line(16+i*11.1,y(vals[i]),16+(i+1)*11.1,y(vals[i+1])))
    pieces.append(r"\end{picture}}")
    return "\n".join(pieces)


def city(e,c,idx):
    lo,hi,r,mid,h,d,q,wet=seasonal(c)
    name=esc(c["name"]); yr=sum(r)
    rows=[[MONTH[i],fmt(lo[i]),fmt(hi[i]),fmt(r[i]),fmt(hi[i]-lo[i]),fmt(h[i],0),fmt(d[i],0)] for i in range(12)]
    lines=[r"\clearpage\phantomsection\label{city"+e["code"]+str(idx)+"}",heading(e["name"]+"  /  Urban climate",c["name"]),
           f"City point ({fmt(c['y'],3)}°, {fmt(c['x'],3)}°). Sample ({fmt(c['grid_y'],3)}°, {fmt(c['grid_x'],3)}°), {fmt(c['distance_km'])} km away. Latitude first. Normal period 1991–2020.",
           r"\subfield{Seasonal Temperature And Precipitation}",chart(r,lo,hi),
           r"{\footnotesize Lines use the temperature axis (°C), warm for daily highs and teal for daily lows. Rain bars have a local scale; the tallest represents "+fmt(max(r))+r" mm. Compare rainfall across cities using the table.\par}",
           r"{\small\renewcommand{\arraystretch}{1.02}",table(["Month","Low °C","High °C","Rain mm","Range °C",r"H$_{18}$",r"C$_{24}$"],rows,"lrrrrrr"),"}",
           r"{\footnotesize H and C are monthly-mean temperature screens in °C-days, using a 365-day year and bases of 18 °C and 24 °C respectively. They do not measure bills, indoor temperatures or network loads.\par}"]
    i=max(range(12),key=hi.__getitem__); j=min(range(12),key=lo.__getitem__); z=max(range(12),key=lo.__getitem__)
    lines += [r"\subfield{Service Calendar}",
              f"{MONTH[i]} has the highest normal daily high ({fmt(hi[i])} °C). {MONTH[z]} has the warmest normal night ({fmt(lo[z])} °C) and {MONTH[j]} the coldest ({fmt(lo[j])} °C). The annual screening sums are {fmt(sum(h),0)} heating and {fmt(sum(d),0)} cooling °C-days."]
    if yr>0:
        lines.append(f"The wettest consecutive three months run from {MONTH[q]} through {MONTH[(q+2)%12]}, including wraparound at year end. They receive {fmt(wet,1)} of {fmt(yr,1)} mm, or {fmt(100*wet/yr,1)}{PP} of this sample's annual normal.")
    lines.append(r"\subfield{Comparison For Field Verification}")
    if len(e["cities"])==2:
        other=e["cities"][1-idx]; ol,oh,rr,_,hh,dd,_,_=seasonal(other)
        lines.append(f"The companion sample at {esc(other['name'])} has {fmt(sum(hh),0)} heating and {fmt(sum(dd),0)} cooling °C-days and {fmt(sum(rr),1)} mm of normal annual precipitation. Compare the two seasonal calendars before pooling a maintenance budget. See p.~\\pageref{{city{e['code']}{1-idx}}}.")
    else:
        peers=[]
        for p in ECON:
            if p["region"]!=e["region"] or p["code"]==e["code"]:
                continue
            for k,other in enumerate(p["cities"]):
                other_mid=seasonal(other)[3]
                rms=math.sqrt(sum((a-b)**2 for a,b in zip(mid,other_mid))/12)
                peers.append((rms,p["code"],k,other))
        if peers:
            rms,code,k,other=min(peers,key=lambda item:item[:3])
            rain_difference=sum(other["months"]["ppt"])-yr
            lines.append(f"Across other economies in this source region, {esc(other['name'])} has the closest monthly midpoint-temperature profile (RMS difference {fmt(rms,2)} °C). Its annual precipitation differs by {fmt(rain_difference,1)} mm (peer minus this site). The pairing tests how far a seasonal comparison travels before rain, housing or network conditions change the answer. See p.~\\pageref{{city{code}{k}}}.")
    return "\n".join(lines)


def comparison(region,group):
    year=2020
    rows=[]
    for k,label,unit in ((A,"Electricity access",r"\%"),(U,"Urban population",r"\%"),(C,r"CO\textsubscript{2} per person","t"),(G,"GHG per person","t")):
        pairs=sorted((value(e,k,year),e["name"]) for e in group if value(e,k,year) is not None)
        vals=[v for v,_ in pairs]
        if not vals:continue
        rows.append([label,str(len(vals)),fmt(min(vals),2),fmt(median(vals),2),fmt(max(vals),2),unit])
    usable=[e for e in group if all(value(e,k,year)!=None for k in (A,P))]
    people=sum(value(e,P,year) for e in usable)
    weighted=sum(value(e,P,year)*value(e,A,year) for e in usable)/people
    middle=median([value(e,A,year) for e in usable])
    cities=[(c,e) for e in group for c in e["cities"]]
    out=[r"\major{International Evidence Atlas}{"+esc(region)+r"}",f"This section includes {len(group)} economy histories and {len(cities)} urban climate profiles. The 2020 comparison fixes a common observation year. The following pages preserve the annual records through 2024 wherever a value was published.",
         r"\subfield{Range Across Reporting Economies}",table(["Series","Count","Low","Median","High","Unit"],rows,"lrrrrl"),
         r"\subfield{Two Different Regional Questions}",
         f"Among the {len(usable)} economies with both access and population in 2020, population weighting gives {fmt(weighted,2)}{PP} connected. Giving each of those economies equal standing, the middle observed share is {fmt(middle,2)}{PP}. The first summarises people in the covered economies. The second locates an economy in a comparison. Neither supplies a regional outage rate."]
    if cities:
        largest=max(cities,key=lambda a:sum(seasonal(a[0])[5])); cold=max(cities,key=lambda a:sum(seasonal(a[0])[4]))
        out.extend([r"\subfield{Two Seasonal Reference Points}",f"{esc(largest[0]['name'])} has the largest cooling-screen sum in the selected regional sample ({fmt(sum(seasonal(largest[0])[5]),0)} °C-days). {esc(cold[0]['name'])} has the largest heating-screen sum ({fmt(sum(seasonal(cold[0])[4]),0)} °C-days). The bases, sampling radius and source scale are common. The selected places do not constitute a population-weighted or random sample."])
    out.append(r"\subfield{Economy Finder}")
    out.append(r"{\small "+r" \enspace·\enspace ".join(r"\hyperref[econ"+e["code"]+"]{"+esc(e["name"])+"}" for e in group)+r"\par}")
    return "\n\n".join(out)


def build():
    sections=[]
    for region in REGIONS:
        group=[e for e in ECON if e["region"]==region]
        sections.append(comparison(region,group))
        for e in group:
            sections.append(economy(e))
            sections.extend(city(e,c,i) for i,c in enumerate(e["cities"]))
    (HERE/"atlas.tex").write_text("\n\n".join(sections)+"\n",encoding="utf-8")
    out=[r"\major{Reference}{Alphabetical Place And Economy Index}",
         r"Economy entries lead to annual series. City entries lead directly to seasonal climate profiles. Page numbers and names are linked.",
         r"\begin{multicols}{2}\small\raggedright"]
    names=[(e["name"],"econ"+e["code"],"economy") for e in ECON]
    names.extend((c["name"],"city"+e["code"]+str(i),e["code"]) for e in ECON for i,c in enumerate(e["cities"]))
    alpha=lambda s:unicodedata.normalize("NFKD",s).encode("ascii","ignore").decode().lower()
    for n,ref,kind in sorted(names,key=lambda v:alpha(v[0])):
        out.append(r"\noindent\hyperref["+ref+"]{"+esc(n)+r"} {\scriptsize "+kind+r"} \dotfill~\pageref{"+ref+r"}\par")
    out.append(r"\end{multicols}")
    (HERE/"index.tex").write_text("\n".join(out)+"\n",encoding="utf-8")
    print(len(ECON),"economies;",len(names)-len(ECON),"urban profiles")


if __name__ == "__main__":
    build()
