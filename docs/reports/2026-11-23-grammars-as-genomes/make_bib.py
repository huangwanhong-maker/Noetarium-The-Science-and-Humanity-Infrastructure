"""Assembles references.bib for the grammars-as-genomes paper from the four verified survey parts and a few entries
written by hand, keeping only the keys the paper cites.   python make_bib.py"""
import io
import re
import sys
from pathlib import Path

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")
PKG = Path(__file__).resolve().parent
SURVEY = PKG.parents[2] / "development" / "ideas" / "2026-11-23-grammars-as-genomes" / "survey"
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

@unpublished{huang2026debt,
  author = {Huang, Wanhong},
  title = {The Strategic Relocation of Generativity in the {AI} Era with an Evolutionary Algorithm, and the Debt of Generativity},
  note = {Discussion paper, 2026},
  year = {2026},
}

@misc{huang2026cw,
  author = {Huang, Wanhong},
  title = {Social Spacetime Topology and Generative Grammars in {CW} Complexes},
  howpublished = {Discussion paper, PhilArchive},
  year = {2026},
  url = {https://philarchive.org/rec/HUASST},
}

@misc{huang2026history,
  author = {Huang, Wanhong},
  title = {Human History in Complexes},
  howpublished = {Discussion paper, PhilArchive},
  year = {2026},
  url = {https://philarchive.org/rec/HUAHHI},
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

@unpublished{huang2026outside,
  author = {Huang, Wanhong},
  title = {The Prolongation of Generativity through External Carriers and Adaptive Power in Projects: Insights for Evolutionary Frameworks},
  note = {Proposal paper, 2026},
  year = {2026},
}

@inproceedings{mech1996,
  author = {M{\v{e}}ch, Radom{\'\i}r and Prusinkiewicz, Przemyslaw},
  title = {Visual Models of Plants Interacting with Their Environment},
  booktitle = {Proceedings of the 23rd Annual Conference on Computer Graphics and Interactive Techniques ({SIGGRAPH} '96)},
  publisher = {ACM},
  pages = {397--410},
  year = {1996},
  doi = {10.1145/237170.237279},
}

@inproceedings{fiser2016,
  author = {Fiser, Marek and Benes, Bedrich and Galicia, Jorge Garcia and Abdul-Massih, Michel and Aliaga, Daniel G. and Krs, Vojtech},
  title = {Learning Geometric Graph Grammars},
  booktitle = {Proceedings of the 32nd Spring Conference on Computer Graphics ({SCCG} '16)},
  publisher = {ACM},
  pages = {7--15},
  year = {2016},
  doi = {10.1145/2948628.2948635},
}

@article{biermann1972,
  author = {Biermann, A. W. and Feldman, J. A.},
  title = {On the Synthesis of Finite-State Machines from Samples of Their Behavior},
  journal = {IEEE Transactions on Computers},
  volume = {C-21},
  number = {6},
  pages = {592--597},
  year = {1972},
  doi = {10.1109/TC.1972.5009015},
}

@article{lack2005,
  author = {Lack, Stephen and Soboci{\'n}ski, Pawe{\l}},
  title = {Adhesive and Quasiadhesive Categories},
  journal = {RAIRO -- Theoretical Informatics and Applications},
  volume = {39},
  number = {3},
  pages = {511--545},
  year = {2005},
  doi = {10.1051/ita:2005028},
}

@article{spivak2012,
  author = {Spivak, David I.},
  title = {Functorial Data Migration},
  journal = {Information and Computation},
  volume = {217},
  pages = {31--51},
  year = {2012},
  doi = {10.1016/j.ic.2012.05.001},
}

@inproceedings{brown2022,
  author = {Brown, Kristopher and Patterson, Evan and Hanks, Tyler and Fairbanks, James},
  title = {Computational Category-Theoretic Rewriting},
  booktitle = {Graph Transformation ({ICGT} 2022)},
  series = {Lecture Notes in Computer Science},
  volume = {13349},
  publisher = {Springer},
  pages = {155--172},
  year = {2022},
  doi = {10.1007/978-3-031-09843-7_9},
}

@article{patterson2022,
  author = {Patterson, Evan and Lynch, Owen and Fairbanks, James},
  title = {Categorical Data Structures for Technical Computing},
  journal = {Compositionality},
  volume = {4},
  pages = {5},
  year = {2022},
  doi = {10.32408/compositionality-4-5},
}

@inproceedings{moulton2018,
  author = {Moulton, Ryan and Jiang, Yunjiang},
  title = {Maximally Consistent Sampling and the {Jaccard} Index of Probability Distributions},
  booktitle = {2018 IEEE International Conference on Data Mining ({ICDM})},
  publisher = {IEEE},
  pages = {347--356},
  year = {2018},
  doi = {10.1109/ICDM.2018.00050},
}

@book{lynch2007,
  author = {Lynch, Michael},
  title = {The Origins of Genome Architecture},
  publisher = {Sinauer Associates},
  address = {Sunderland, MA},
  year = {2007},
  isbn = {978-0-87893-484-3},
}

@book{vonneumann1966,
  author = {{von Neumann}, John},
  title = {Theory of Self-Reproducing Automata},
  publisher = {University of Illinois Press},
  address = {Urbana and London},
  year = {1966},
  note = {Edited and completed by Arthur W. Burks},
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
RENAME = {("part-e-spin-foams.bib", "nederhof2008"): "nederhof2008partition"}   # two papers of one year by one pair
for part in ["part-a-encodings.bib", "part-b-induction.bib", "part-c-biology.bib", "part-d-theory.bib",
             "part-e-spin-foams.bib"]:
    for k, v in entries((SURVEY / part).read_text(encoding="utf-8")).items():
        if (part, k) in RENAME:
            v = v.replace("{" + k + ",", "{" + RENAME[(part, k)] + ",", 1)
            k = RENAME[(part, k)]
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
out = "% Assembled from the four verified parts of the survey and entries written by hand; only cited keys.\n\n"
out += "\n\n".join(pool[k] for k in cited if k in pool) + "\n"
out = out.replace("\u2014", "--").replace("\u2013", "--")
MONTHS = {"jan": "jan", "january": "jan", "feb": "feb", "february": "feb", "mar": "mar", "march": "mar", "apr": "apr",
          "april": "apr", "may": "may", "jun": "jun", "june": "jun", "jul": "jul", "july": "jul", "aug": "aug",
          "august": "aug", "sep": "sep", "sept": "sep", "september": "sep", "oct": "oct", "october": "oct",
          "nov": "nov", "november": "nov", "dec": "dec", "december": "dec"}
out = re.sub(r"month\s*=\s*\{?([A-Za-z]+)\}?", lambda m: f"month = {MONTHS[m.group(1).lower()]}" if m.group(1).lower() in MONTHS else m.group(0), out)
out = re.sub(r"\n\s*,\s*\n", "\n", out)                        # a stray comma on a line of its own
out = re.sub(r",[ \t]*,", ",", out)
fixed = []
for block in re.split(r"(?=^@)", out, flags=re.M):              # arXiv records typed as articles without a journal
    if block.startswith("@article") and not re.search(r"journal\s*=", block, flags=re.I) and "arxiv" in block.lower():
        block = block.replace("@article", "@misc", 1)
    fixed.append(block)
out = "".join(fixed)
def title_case_names(m):                                        # registries that write authors in capitals
    names = m.group(2)
    if re.search(r"\b[A-Z]{3,}\b", names):
        names = re.sub(r"[A-Z][A-Z'\-]+", lambda w: "-".join(p.capitalize() for p in w.group(0).split("-")), names)
    return m.group(1) + names + "}"


out = re.sub(r"(author\s*=\s*\{)([^}]*)\}", title_case_names, out)
lines = []
for line in out.split("\n"):                                    # underscores outside url and doi fields
    if not re.match(r"\s*(url|doi)\s*=", line, flags=re.I) and "url={" not in line.lower():
        line = re.sub(r"(?<!\\)_", r"\\_", line)
    lines.append(line)
out = "\n".join(lines)
(PKG / "references.bib").write_text(out, encoding="utf-8")
print(len(cited), "cited;", len(missing), "missing:", missing)
