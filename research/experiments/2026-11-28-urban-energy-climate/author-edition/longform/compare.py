"""Comparative chapters and recalculable tables for the climate policy book."""
from pathlib import Path
from statistics import median

from atlas import A,U,P,C,G,ECON,REGIONS,YEARS,PP,complete,esc,fmt,seasonal,table,value

HERE=Path(__file__).resolve().parent
FOCUS={e["code"]:e for e in ECON if e["code"] in ("BGD","FJI","PHL","POL","ZAF")}
focus=[FOCUS[k] for k in ("BGD","FJI","PHL","POL","ZAF")]
pages=[]


def chapter(name, paras):
    pages.append(r"\major{Comparative Policy Evidence}{"+name+"}\n"+"\n\n".join(paras))


def tbl(head, rows, cols):
    return r"{\small " + table(head,rows,cols) + "}"


def cell(x):
    return fmt(x,2)


def group(reg):
    return [e for e in ECON if e["region"]==reg]


def phase():
    rows=[]
    for e in focus:
        a,u,p,c,g=(value(e,k,2020) for k in (A,U,P,C,G))
        rows.append([esc(e["name"]),cell(a),cell(u),cell(c),cell(g),fmt(p/1e6,2)])
    chapter("Five Economies At A Common Date",[
        "The public evidence shelf used five economies to provide context for five invented community orders. None of those orders represented a real jurisdiction. This reading joins the shelf's four 2020 indicators to the corresponding population series. Keeping the year fixed removes one source of disagreement between indicators. It leaves geographic scale, definitions and the purpose of comparison to be handled explicitly.",
        tbl(["Economy",r"Access \%",r"Urban \%",r"CO\textsubscript{2}/cap.","GHG/cap.","Pop. (M)"],rows,"lrrrrr"),
        "Access and urban share both count people, but they divide the population along different dimensions. An economy with a high access rate can still have an urban district where households lack safe connections. The emissions indicators describe economy-wide territorial series per person, excluding land use, land-use change and forestry. Their denominator and scope make them poor measures of a local utility's carbon factor.",
        r"\subfield{A Comparison With A Defined Use}",
        "Suppose a donor proposes to allocate help to the five settings in proportion to their estimated unconnected populations. The table supplies enough information for a preliminary national arithmetic exercise. It does not identify a city's eligible users, their actual service, or what an additional unit of funding could buy there. Before a negotiation, ask each prospective recipient to submit a local service definition, a coverage measure and an evidence gap. A comparable national indicator can frame the discussion without making the decision.",
        "Suppose instead that an engineer asks where cooling equipment would yield the greatest measured thermal protection. Electricity access alone is still further from the relevant endpoint. A dwelling's envelope, the conditions of supply, a person's ability to pay and their exposure during an alert all intervene. The city calendars in this volume indicate where to begin a field discussion. They do not rank the five places by avoidable harm."])


def bounds():
    rows=[]
    for e in focus:
        a,u=(value(e,k,2020) for k in (A,U))
        lo=max(0.,u-a); hi=min(u,100-a)
        rows.append([esc(e["name"]),cell(100-a),cell(u),cell(lo),cell(hi),cell(100*hi/u)])
    chapter("The Unknown Intersection Of Access And Residence",[
        r"Let \(u\) denote the urban percentage of a population and \(a\) the percentage with electricity. The unconnected percentage is \(100-a\). If \(x\) is the percentage of all people who are both urban and unconnected, it must satisfy \(\max(0,u-a)\le x\le\min(u,100-a)\). The lower end puts as many unconnected people as possible outside the urban group. The upper end puts as many as possible inside it. No assumption about independence is needed.",
        tbl(["Economy","No access","Urban",r"Low $x$",r"High $x$",r"High within urban"],rows,"lrrrrr"),
        "The first four numeric columns are percentages of all residents in 2020. The last is the upper bound as a percentage of urban residents, using the reported inputs. A reported national access value at the ceiling can collapse the bound to zero. Rounding, survey design, definitions of access and undercoverage remain possible sources of error. The arithmetic does not certify that every person has a functioning connection.",
        r"\subfield{A Decision The Bounds Can Support}",
        "A very wide interval is a reason to collect a joint measure before making a geographically targeted funding claim. A narrower interval may still hide the people who have a nominal connection but cannot use it at an affordable price. If the funding decision concerns safe, reliable service, revise the outcome definition and obtain appropriate local data. Merely collecting a larger sample of the wrong variable can leave the decision exactly as uncertain.",
        "A resident-led service survey can close some of the gap. Draw an area sample that includes informal addresses, record the kind of connection and ask about the same reference period for all respondents. Allow shared connections and non-response to have explicit categories. Report the survey's own denominator; it should not inherit the apparent precision of a national series."])


def change():
    rows=[]
    for e in focus:
        p0,p1=(value(e,P,y) for y in (2000,2020))
        a0,a1=(value(e,A,y)/100 for y in (2000,2020))
        first=p0*(1-a0); last=p1*(1-a1); pop=(1-(a1+a0)/2)*(p1-p0); cov=-(p1+p0)*(a1-a0)/2
        assert abs(last-first-pop-cov)<1e-4
        rows.append([esc(e["name"]),fmt(first/1e6,3),fmt(last/1e6,3),fmt(pop/1e6,3),fmt(cov/1e6,3)])
    chapter("Demographic Change And Coverage",[
        "A percentage can improve while the number of people outside a service rises. A growing denominator makes this possible without any contradiction. To understand the change, multiply the unconnected share by population at both ends of the interval. These products are derived estimates. They are not counts from a register of individual customers.",
        tbl(["Economy","Outside 2000","Outside 2020","Population term","Coverage term"],rows,"lrrrr"),
        r"Entries are millions of people. With \(P\) the population and \(s\) the unconnected fraction, the exact identity is \(\Delta(Ps)=\bar s\,\Delta P+\bar P\,\Delta s\), using arithmetic means of the two endpoints. The population term measures the contribution of denominator change holding the share at its midpoint; the coverage term measures share change at midpoint population. The two terms sum to the observed product change before rounding.",
        "This decomposition does not assign credit for a change to any institution. A new enumeration, a revised survey method, household migration, a grid extension and a household solar system can all influence the measured quantities. An evaluator needs dates, an exposure definition and an appropriate comparison to attribute a result to a particular programme.",
        r"\subfield{A Hearing On The Reach Of An Access Grant}",
        "The treasury may favour funding where the national unconnected count is large. A municipal claimant may show that shared connections disguise an affordability problem where national access is already high. The two claims refer to different deficits. Define a budget line for each or explain the priority order. Asking one measure to settle both is likely to exclude people whose need is invisible in the preferred denominator."])


def concentration():
    r=[]
    for name in REGIONS:
        g=[e for e in group(name) if all(value(e,k,2020) is not None for k in (A,P))]
        s=[value(e,A,2020) for e in g]; pop=sum(value(e,P,2020) for e in g)
        wa=sum(value(e,P,2020)*value(e,A,2020) for e in g)/pop
        short={"Middle East, North Africa, Afghanistan & Pakistan":"MENA, Afghanistan and Pakistan"}.get(name,name)
        r.append([esc(short),str(len(g)),fmt(pop/1e6,1),fmt(median(s),2),fmt(wa,2)])
    chapter("Regional Weights And Political Representation",[
        "Should each economy receive one vote in a comparison, or should each resident receive an equal weight? Both principles have plausible constituencies. The table shows how the choice changes the description before anyone begins to negotiate a funding formula. It uses only covered economies with contemporaneous access and population values in 2020. Region names follow the archived source classification.",
        tbl(["Source region","Count","Pop. (M)","Median access","Weighted access"],r,"lrrrr"),
        "The median locates the middle reporting economy. Population weighting instead sums estimated people with access across covered economies and divides by the corresponding combined population. A large economy can dominate the latter. A small island's access question can nearly disappear in a weighted statistic while representing a grave service problem locally. Neither figure is an official regional aggregate.",
        r"\subfield{A Two-Channel Allocation}",
        "In one possible compact, a minimum fixed window supports participation and preparedness for small jurisdictions. A second pool addresses population-level unmet need. The design expresses two political commitments openly. The council should publish how much goes into each window, what counts as unmet need, and who can appeal a data omission. A fixed amount can help a small jurisdiction pay the overhead of participation even when the variable allocation would not cover the application costs.",
        "Test the formula by removing the largest economy in a region or changing the denominator to eligible service users. The resulting allocation is a sensitivity result. It is not evidence that representation should always favour the largest or smallest participant. A separate deliberate decision on constitutional voting can coexist with a population-based allocation of resources."])


def paired():
    rows=[]
    for code in ("PHL","ZAF","IND","JPN","BRA","CAN","USA","IDN"):
        e=next((i for i in ECON if i["code"]==code),None)
        if not e or len(e["cities"])!=2:continue
        left,right=e["cities"]
        s0,s1=seasonal(left),seasonal(right)
        rows.append([code,esc(left["name"]),esc(right["name"]),fmt(sum(s1[4])-sum(s0[4]),0),fmt(sum(s1[5])-sum(s0[5]),0),fmt(sum(s1[2])-sum(s0[2]),0)])
    chapter("Variation Within A National Energy Policy",[
        "The same treasury or regulator may serve cities with markedly different seasonal conditions. Pairing two cities within an economy makes this easy to see without pretending that either is representative. The eight comparison codes below were selected to span different regions with two eligible urban profiles. Each difference is the second city minus the first. A negative sign therefore has a precise geographic meaning.",
        tbl(["Code","First city","Second city",r"$\Delta$ H",r"$\Delta$ C",r"$\Delta$ mm"],rows,"lllrrr"),
        "H and C are annual sums of the book's monthly-mean heating and cooling screens in °C-days. The final column is a difference in annual normal precipitation measured in millimetres. The normals refer to 1991–2020 at sampled grid points. These are outdoor conditions, not measured indoor temperatures, energy bills or design-event hazards.",
        r"\subfield{A Common Duty With Different Local Means}",
        "A national obligation can establish that a household may seek usable thermal relief. The operating calendar, means of travel, building modifications and evidence of safe use will depend on local conditions and local law. When budgets are delegated, require the implementing office to publish why it chose a particular mix. A central ministry can inspect the reasoning and compare outcomes without imposing an identical building design in both cities.",
        "A negative cooling-screen difference cannot be read as a monetary saving. The number of dwellings, their construction, tariffs, occupancy and actual daily weather can all vary. For a first local study, select a meaningful service denominator, recruit both well-served and poorly served streets, and measure outdoor conditions and delivered service over the same period."])


def seasonality():
    rows=[]
    for e in focus:
        for c in e["cities"]:
            lo,hi,r,mid,h,d,q,wet=seasonal(c); annual=sum(r)
            from calendar import month_abbr
            rows.append([esc(c["name"]),month_abbr[q+1]+"–"+month_abbr[(q+2)%12+1],fmt(wet),fmt(annual),fmt(100*wet/annual)])
    chapter("Seasonal Concentration And Standby Procurement",[
        "A fixed annual precipitation amount can arrive evenly or fall mainly in one season. For a procurement officer concerned about access routes, the distinction can affect when to perform site inspections, rehearse communications or renew transport agreements. A monthly normal can guide the calendar for a discussion. It cannot establish a safe engineering threshold or predict a road closure.",
        tbl(["Urban sample","Wet window","Window mm","Annual mm",r"Share \%"],rows,"llrrr"),
        "For each city take all twelve three-month sums, including windows that cross December into January. Select the largest sum and divide by total normal annual precipitation. In the event of an exact tie the printed interval begins earliest in calendar order. The same rule is used for every urban profile. Local managers may find another window more relevant to their operations.",
        r"\subfield{A Precaution With A Verifiable Benefit}",
        "Suppose an island authority moves an inventory inspection before its wettest normal quarter. It can directly check whether more equipment was located, usable and matched to an authorised contact before the seasonal period began. It cannot attribute an avoided disaster to the inspection merely because no major event happened that year. Direct service-readiness outcomes are valuable and more readily observable.",
        "The policy can also backfire. Scheduling every inspection in the same week could overwhelm the few qualified operators and leave some equipment unchecked. A sensible test compares the spread of inspections, time to remedy defects and coverage of peripheral sites. A single ambitious deadline is less valuable than a calendar the required workforce can actually fulfil."])


def carbon():
    rows=[]
    for e in focus:
        vals=[]
        for y in (2000,2010,2020):
            c,g=value(e,C,y),value(e,G,y)
            vals.append(fmt(g-c,2) if c is not None and g is not None else "·")
        rows.append([esc(e["name"]),*vals])
    chapter("Emissions Boundaries And A False Grid Factor",[
        "The atlas includes total greenhouse gases and carbon dioxide per person, with the same exclusion of land use, land-use change and forestry. Subtracting the CO₂ series from the total is one descriptive check on the size of the residual in the published sources. These rounded display values are computed from the original observations before rounding the difference.",
        tbl(["Economy","Residual 2000","Residual 2010","Residual 2020"],rows,"lrrr"),
        "All figures are tonnes of CO₂-equivalent per person. They do not isolate electricity, identify a fuel or reveal the emissions intensity of a local grid. Differences can arise from the composition of the inventory and the source's accounting methodology. If independently revised series do not reconcile perfectly, retain the discrepancy and check metadata before assigning it to a specific gas or activity.",
        r"\subfield{A Reproducible Building Comparison}",
        "For a building proposal the buyer should specify the electricity quantity, time and location, the grid factor in emissions per unit of electricity, any direct fuel use and the service delivered. A national annual quantity per person has the wrong denominator. Dividing it by a local building's electricity use does not cure the mismatch. Where no suitable factor exists, report the metered energy difference and a range of explicitly assumed factors.",
        "A useful public decision identifies the factor at which the ranking between two service options reverses. It can then ask whether any defensible local factor spans that threshold. This test makes a disagreement about uncertain data visible. It also protects a useful energy-saving measure from an exaggerated claim about its exact emissions effect."])


def missing():
    rows=[]
    for k,label in ((A,"Access"),(U,"Urban share"),(P,"Population"),(C,"Carbon dioxide"),(G,"All GHG")):
        counts=[sum(value(e,k,y) is not None for e in ECON) for y in (2000,2010,2020,2024)]
        complete_count=sum(len(complete(e,(k,)))==25 for e in ECON)
        rows.append([label,*map(str,counts),str(complete_count)])
    n=len(ECON); cityn=sum(map(lambda e:len(e["cities"]),ECON))
    chapter("The Boundaries Of This Atlas",[
        f"The inclusion rule retains {n} source economies with at least one electricity-access observation in the release window. Aggregates are excluded. The urban selection produces {cityn} profiles. An economy without a city plate can still have a full national series. A missing plate can arise from the place matching or the 25 km climate sampling radius, particularly on small islands and coasts.",
        tbl(["Series","2000","2010","2020","2024","All 25 years"],rows,"lrrrrr"),
        "Counts refer to non-missing observations in the included economy set. A complete column for an indicator cannot establish complete observation of household conditions. A blank final year for a series can simply reflect the publication lag of that archive. The individual profiles preserve the source years and mark missing values instead of substituting a nearby observation.",
        r"\subfield{The Political Meaning Of Statistical Absence}",
        "Thin observational coverage can make a vulnerable place look unimportant in a funding system that rewards the quantity of available evidence. One remedy is a budget for local measurement and representation. Another is to allow a provisional application supported by a narrower evidence claim, with a later verification stage. Neither requires an administrator to invent values or publish a false precision.",
        "A new data release may revise past figures, update geographic units or change a catalogue definition. The source bundle keeps the exact digests and derived observations used for this edition. Future work can compare a new run with the preserved version and identify whether a changed conclusion comes from new observations, a revised rule or a genuinely different political judgement."])


for write in (phase,bounds,change,concentration,paired,seasonality,carbon,missing):
    write()
(HERE/"comparisons.tex").write_text("\n\n".join(pages).replace("CO₂",r"CO\textsubscript{2}")+"\n",encoding="utf-8")
