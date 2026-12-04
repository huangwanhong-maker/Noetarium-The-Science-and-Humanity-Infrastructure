"""Serve Glossotheca on this computer (ADR 0215).

Glossotheca is a project-based work for a corpus of language in place and relation: what people said, signed and wrote, each item
at its time and place with its producers, its glosses, the entities it mentions and the materials that hold it (a recording, a
film, an image, a Turtle document, a transcription, each by its SHA-256); the relations its items attest (a person loves a work
of art; a resident speaks a language at home; an artist made a sculpture), read at any instant, along time and on the map; the
languages a corpus declares, invented ones among them, with their sounds, words, affixes and grammar, which parse, gloss,
generate, coin words and derive daughters; and the analyses of a place's languages and of its relational dynamics. Its server is
the API's host for project-based works (api/python/science/studio_host.py), configured here with its page, its plug-ins under
plugins/ (each a place's templates), its own routes (corpus.py) and its projects under data/cache/glossotheca/projects/.

Usage::

    python applications/glossotheca/serve.py [--host 127.0.0.1] [--port 9250] [--open] [--store DIR] [--people --keeper NAME]
"""

from __future__ import annotations

import sys
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path.insert(0, str(APP))
sys.path.insert(0, str(ROOT / "api" / "python"))

import corpus  # noqa: E402
import engine  # noqa: E402
from science import studio_host  # noqa: E402

studio_host.configure(APP, name="glossotheca", title="Glossotheca", port=9250, engines=engine.status, routes=corpus.routes)

# The engine is kept running, a request a line (ADR 0120): every view asks it again whenever the corpus or the instant changes.
engine.ENGINE.keep(3)

if __name__ == "__main__":
    sys.exit(studio_host.main(sys.argv[1:]))
