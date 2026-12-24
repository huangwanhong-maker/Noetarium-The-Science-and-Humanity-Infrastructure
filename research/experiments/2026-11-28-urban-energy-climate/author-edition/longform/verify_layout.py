"""Verify the actual printed profile rows, internal links, source counts and page layout."""
from collections import Counter
from pathlib import Path
from xml.etree import ElementTree as ET
import argparse
import json
import re

from pypdf import PdfReader
from atlas import A,U,P,C,G,ECON,YEARS,MONTH,DAYS

HERE=Path(__file__).resolve().parent


def printed(num, digits):
    return "·" if num is None else f"{num:,.{digits}f}"


def compact(text):
    return "".join(c for c in text.lower() if c.isalnum())


def verify(folder):
    doc=PdfReader(folder/"book.pdf")
    text=[s for s in (folder/"layout.txt").read_text(encoding="utf-8").split("\f") if s.strip()]
    if len(doc.pages)!=len(text) or len(text)<=400:
        raise ValueError("Page count or extraction mismatch")
    if min(len(t.split()) for t in text[1:])<75 or any("??" in t for t in text):
        raise ValueError("Sparse page or unresolved reference")
    log=(folder/"book.log").read_text(encoding="utf-8")
    assert not any(w in log for w in ("Missing character","Overfull","LaTeX Warning","Package hyperref Warning"))
    aux=(folder/"book.aux").read_text(encoding="utf-8")
    labels={k:(int(p),dest) for k,p,dest in re.findall(r'\\newlabel\{((?:econ|city)[A-Z0-9]+)\}\{\{[^}]*\}\{(\d+)\}\{[^}]*\}\{([^}]+)\}',aux)}
    toc=(folder/"book.toc").read_text(encoding="utf-8")
    entries=re.findall(r'\\contentsline \{section\}\{(.+?)\}\{(\d+)\}\{([^}]+)\}',toc)
    destinations=doc.named_destinations
    for title,page,dest in entries:
        physical=int(page)
        assert doc.get_destination_page_number(destinations[dest])+1==physical,(title,physical)
        assert compact(title.replace(r"\&","&")) in compact(text[physical-1]),(title,physical)
    for name,(idx,dest) in labels.items():
        assert doc.get_destination_page_number(destinations[dest])+1==idx,(name,idx)
    numeric_rows=monthly_rows=numbered=missing=0
    for e in ECON:
        page,_=labels["econ"+e["code"]]
        body=text[page-1]
        assert re.search(e["code"]+r"\s*\|\s*2000–2024",body)
        raw={int(s[0]):s[1:] for ln in body.splitlines() if (s:=ln.split()) and s[0] in map(str,YEARS) and len(s)==6}
        for i,year in enumerate(YEARS):
            vals=[e["series"][k][i] for k in (A,U,P,C,G)]
            numbered+=sum(x is not None for x in vals);missing+=vals.count(None)
            if vals[2] is not None: vals[2]/=1e6
            expected=[printed(x,k) for x,k in zip(vals,(1,1,3,2,2))]
            assert raw.get(year)==expected,(e["code"],year,raw.get(year),expected)
            numeric_rows+=1
        for j,c in enumerate(e["cities"]):
            page,_=labels["city"+e["code"]+str(j)]
            lines=text[page-1].splitlines()
            assert compact(c["name"]) in compact("".join(lines[:12]))
            raw={s[0]:s[1:] for ln in lines if (s:=ln.split()) and s[0] in MONTH and len(s)==7}
            for m,month in enumerate(MONTH):
                lo,hi,rain=[c["months"][k][m] for k in ("tmin","tmax","ppt")]
                mean=(hi+lo)/2
                expected=[printed(x,k) for x,k in zip((lo,hi,rain,hi-lo,DAYS[m]*max(0,18-mean),
                                                       DAYS[m]*max(0,mean-24)),(1,1,1,1,0,0))]
                assert raw.get(month)==expected,(e["code"],c["name"],month,raw.get(month),expected)
                monthly_rows+=1
    assert len(labels)==len({v[0] for v in labels.values()})==len(ECON)+sum(len(e["cities"]) for e in ECON)
    clause_source=(HERE.parent/"book.tex").read_text(encoding="utf-8")
    clauses=re.findall(r'\\clause\{([^}]+)\}',clause_source)
    assert len(clauses)==6 and all(sum(compact(c) in compact(t) for t in text)==1 for c in clauses)
    toc_index=next(int(p) for t,p,d in entries if "Alphabetical Place" in t)
    all_index_links=set()
    external=set()
    for idx,page in enumerate(doc.pages,1):
        for item in page.get("/Annots",[]):
            a=item.get_object()
            act=a.get("/A",{})
            if "/URI" in act: external.add(str(act["/URI"]))
            dest=act.get("/D",a.get("/Dest"))
            if isinstance(dest,str):
                assert dest in destinations,dest
                if idx>=toc_index: all_index_links.add(dest)
    assert {dest for _,dest in labels.values()}<=all_index_links
    box_pages=ET.parse(folder/"bounds.html").findall(".//{*}page")
    assert len(box_pages)==len(text)
    for idx,pg in enumerate(box_pages):
        width,height=float(pg.get("width")),float(pg.get("height"))
        for word in pg.findall(".//{*}word"):
            assert (0<=float(word.get("xMin"))<=float(word.get("xMax"))<=width+0.01 and
                    0<=float(word.get("yMin"))<=float(word.get("yMax"))<=height+0.01),(idx+1,word.text)
    result=dict(pages=len(text),contents_entries=len(entries),profile_index_destinations=len(labels),
                national_annual_rows=numeric_rows,national_observations=numbered,displayed_missing_national_values=missing,
                city_monthly_rows=monthly_rows,monthly_source_values=monthly_rows*3,printed_clauses=len(clauses),
                distinct_external_links=len(external),shortest_noncover_page_words=min(len(t.split()) for t in text[1:]))
    print(json.dumps(result,indent=2))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build_folder",type=Path)
    verify(parser.parse_args().build_folder)
