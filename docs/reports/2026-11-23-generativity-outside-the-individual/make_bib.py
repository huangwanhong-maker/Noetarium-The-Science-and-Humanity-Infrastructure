"""Assembles references.bib for the companion paper from the three verified survey parts and a few entries written by
hand, keeping only the keys the paper cites.   python make_bib.py"""
import io
import re
import sys
from pathlib import Path

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")
PKG = Path(__file__).resolve().parent
SURVEY = PKG.parents[2] / "development" / "ideas" / "2026-11-23-generativity-outside-the-individual" / "survey"
HAND = r"""
@misc{huang2026mechanism,
  author = {Huang, Wanhong},
  title = {Rethinking the Mechanism of Life: Beyond {M--C--M}$'$},
  howpublished = {Working paper, Knowledge Commons},
  year = {2026},
  doi = {10.17613/6tkfn-g2j33},
  url = {https://doi.org/10.17613/6tkfn-g2j33},
}

@misc{huang2026prolonging,
  author = {Huang, Wanhong},
  title = {Generativity Prolonging Generativity: An Epistemic and Topological Correspondence Between Capital Accumulation and Autopoietic Life},
  howpublished = {Working paper, Knowledge Commons},
  year = {2026},
  doi = {10.17613/ja4j4-g6n73},
  url = {https://doi.org/10.17613/ja4j4-g6n73},
}

@unpublished{huang2026generative,
  author = {Huang, Wanhong},
  title = {Towards a Generative Ecology of Projects: A Universal Evolutionary Framework for the Continuing Improvement of a Body of Work by Language-Model Agents},
  note = {Proposal paper, 2026},
  year = {2026},
}

@unpublished{huang2026grammars,
  author = {Huang, Wanhong},
  title = {Generative Grammar Representations for Autonomous Evolutionary Algorithms in Large-Scale Projects},
  note = {Proposal paper, 2026},
  year = {2026},
}

@misc{huang2026evaluative,
  author = {Huang, Wanhong},
  title = {Evaluative Power in Self-Evolving {AI} Knowledge Systems: Temporal and Relational Formation},
  howpublished = {Working paper, Knowledge Commons},
  year = {2026},
  doi = {10.17613/6b8mh-5d956},
  url = {https://doi.org/10.17613/6b8mh-5d956},
}

@misc{huang2026norms,
  author = {Huang, Wanhong},
  title = {An Inquiry into Evaluative Norm Formation and Justice in Self-Evolving {AI} Knowledge Systems},
  howpublished = {Working paper, Knowledge Commons},
  year = {2026},
  doi = {10.17613/0ykav-ybp07},
  url = {https://doi.org/10.17613/0ykav-ybp07},
}

@misc{huang2026archival,
  author = {Huang, Wanhong},
  title = {A Discussion of Archival Representation and Generative Inheritance in Self-Evolving {AI} Inquiry},
  howpublished = {Working paper, Knowledge Commons},
  year = {2026},
  doi = {10.17613/9g6zv-df566},
  url = {https://doi.org/10.17613/9g6zv-df566},
}

@misc{huang2026partial,
  author = {Huang, Wanhong},
  title = {An Inquiry into the Formation of Evidence-Based Partial Orders in the Governance of Human--{AI} Evolutionary Production},
  howpublished = {Knowledge Commons},
  year = {2026},
  doi = {10.17613/73180-mhn03},
  url = {https://doi.org/10.17613/73180-mhn03},
}

@misc{huang2026jurisprudential,
  author = {Huang, Wanhong},
  title = {Jurisprudential Insights for Autonomous {AI} Evolution},
  howpublished = {Knowledge Commons},
  year = {2026},
  doi = {10.17613/1cm8f-zpp95},
  url = {https://doi.org/10.17613/1cm8f-zpp95},
}

@article{losert1983,
  author = {Losert, V. and Akin, E.},
  title = {Dynamics of Games and Genes: Discrete Versus Continuous Time},
  journal = {Journal of Mathematical Biology},
  volume = {17},
  number = {2},
  pages = {241--251},
  year = {1983},
  doi = {10.1007/BF00305762},
}

@book{hofbauer1998,
  author = {Hofbauer, Josef and Sigmund, Karl},
  title = {Evolutionary Games and Population Dynamics},
  publisher = {Cambridge University Press},
  address = {Cambridge},
  year = {1998},
  doi = {10.1017/CBO9781139173179},
}

@article{wilcoxon1945,
  author = {Wilcoxon, Frank},
  title = {Individual Comparisons by Ranking Methods},
  journal = {Biometrics Bulletin},
  volume = {1},
  number = {6},
  pages = {80--83},
  year = {1945},
  doi = {10.2307/3001968},
}

@article{page1963,
  author = {Page, Ellis Batten},
  title = {Ordered Hypotheses for Multiple Treatments: A Significance Test for Linear Ranks},
  journal = {Journal of the American Statistical Association},
  volume = {58},
  number = {301},
  pages = {216--230},
  year = {1963},
  doi = {10.1080/01621459.1963.10500843},
}

@article{baum1967,
  author = {Baum, Leonard E. and Eagon, J. A.},
  title = {An Inequality with Applications to Statistical Estimation for Probabilistic Functions of {Markov} Processes and to a Model for Ecology},
  journal = {Bulletin of the American Mathematical Society},
  volume = {73},
  number = {3},
  pages = {360--363},
  year = {1967},
  doi = {10.1090/S0002-9904-1967-11751-8},
}

@article{taylor1978,
  author = {Taylor, Peter D. and Jonker, Leo B.},
  title = {Evolutionary Stable Strategies and Game Dynamics},
  journal = {Mathematical Biosciences},
  volume = {40},
  number = {1--2},
  pages = {145--156},
  year = {1978},
  doi = {10.1016/0025-5564(78)90077-9},
}

@techreport{moreau2013,
  author = {Moreau, Luc and Missier, Paolo},
  title = {{PROV-DM}: The {PROV} Data Model},
  type = {W3C Recommendation},
  institution = {World Wide Web Consortium},
  year = {2013},
  month = apr,
  url = {https://www.w3.org/TR/2013/REC-prov-dm-20130430/},
  note = {The authors are the editors of the Recommendation},
}

@article{rogers2011,
  author = {Rogers, James and Pullum, Geoffrey K.},
  title = {Aural Pattern Recognition Experiments and the Subregular Hierarchy},
  journal = {Journal of Logic, Language and Information},
  volume = {20},
  number = {3},
  pages = {329--342},
  year = {2011},
  doi = {10.1007/s10849-011-9140-2},
}
"""


def entries(text):
    out = {}
    for m in re.finditer(r"^@(\w+)\{([^,\s]+),", text, flags=re.M):
        depth, j = 0, m.start()
        while j < len(text):
            if text[j] == "{":
                depth += 1
            elif text[j] == "}":
                depth -= 1
                if depth == 0:
                    break
            j += 1
        out.setdefault(m.group(2), text[m.start():j + 1])
    return out


def doi_of(v):
    m = re.search(r"doi\s*=\s*\{([^}]*)\}", v, flags=re.I)
    return m.group(1).lower() if m else None


pool = {}
for part in ["part-f-culture.bib", "part-g-teaching-partners.bib", "part-h-archives.bib"]:
    for k, v in entries((SURVEY / part).read_text(encoding="utf-8")).items():
        if k in pool:
            if doi_of(pool[k]) != doi_of(v):
                print("KEY CLASH with a different DOI:", k, part)
            continue
        pool[k] = v
for k, v in entries(HAND).items():
    pool[k] = v
texts = "\n".join(p.read_text(encoding="utf-8") for p in [PKG / "paper.tex", *sorted((PKG / "sections").glob("*.tex"))])
cited = sorted({k.strip() for g in re.findall(r"\\cite[pt]?\*?(?:\[[^\]]*\])*\{([^}]*)\}", texts) for k in g.split(",")})
missing = [k for k in cited if k not in pool]
out = "% Assembled from the three verified parts of the survey and entries written by hand; only cited keys.\n\n"
out += "\n\n".join(pool[k] for k in cited if k in pool) + "\n"
out = out.replace("\u2014", "--").replace("\u2013", "--")
MONTHS = {"jan": "jan", "january": "jan", "feb": "feb", "february": "feb", "mar": "mar", "march": "mar", "apr": "apr",
          "april": "apr", "may": "may", "jun": "jun", "june": "jun", "jul": "jul", "july": "jul", "aug": "aug",
          "august": "aug", "sep": "sep", "sept": "sep", "september": "sep", "oct": "oct", "october": "oct",
          "nov": "nov", "november": "nov", "dec": "dec", "december": "dec"}
out = re.sub(r"month\s*=\s*\{?([A-Za-z]+)\}?", lambda m: f"month = {MONTHS[m.group(1).lower()]}" if m.group(1).lower() in MONTHS else m.group(0), out)
out = re.sub(r"\n\s*,\s*\n", "\n", out)
out = re.sub(r",[ \t]*,", ",", out)
fixed = []
for block in re.split(r"(?=^@)", out, flags=re.M):
    if block.startswith("@article") and not re.search(r"journal\s*=", block, flags=re.I) and "arxiv" in block.lower():
        block = block.replace("@article", "@misc", 1)
    fixed.append(block)
out = "".join(fixed)


def title_case_names(m):
    names = m.group(2)
    if re.search(r"\b[A-Z]{3,}\b", names):
        names = re.sub(r"[A-Z][A-Z'\-]+", lambda w: "-".join(p.capitalize() for p in w.group(0).split("-")), names)
    return m.group(1) + names + "}"


out = re.sub(r"(author\s*=\s*\{)([^}]*)\}", title_case_names, out)
lines = []
for line in out.split("\n"):
    if not re.match(r"\s*(url|doi)\s*=", line, flags=re.I) and "url={" not in line.lower():
        line = re.sub(r"(?<!\\)_", r"\\_", line)
    lines.append(line)
out = "\n".join(lines)
(PKG / "references.bib").write_text(out, encoding="utf-8")
print(len(cited), "cited;", len(missing), "missing:", missing)
