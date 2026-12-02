"""The studies made with Koinonia, importable by their modules' names.

A study is a folder of scripts written for one inquiry, kept under ``applications/koinonia/studies/<study>/``: the first cases
(``cases``), the book on the Sustainable Development Goals and its completion (``book``), the case of urban energy and climate
(``energy``). Its modules import one another by their plain names, and a few modules of this package still import them so (the
gateway's sponsor passports, the briefing's scoring guide, the dispatch client's shelves; ADR 0199 says what remains to be moved behind
extensions). Importing this module puts every study's folder, and the API's Python client, at the end of the path; it imports nothing
else.

    import koinonia.studies  # noqa: F401

A script of a study that is run by its file name reaches this module through the ``studypath`` module beside it.
"""

from __future__ import annotations

import sys
from pathlib import Path

APP = Path(__file__).resolve().parents[1]  # applications/koinonia
ROOT = APP.parents[1]
FOLDER = APP / "studies"


def folders() -> list[Path]:
    """Every study's folder, by name."""
    return sorted(p for p in FOLDER.iterdir() if p.is_dir() and not p.name.startswith(("_", "."))) if FOLDER.is_dir() else []


def on_path() -> None:
    """The API's client and each study's folder, added after what the path already holds, once."""
    for folder in (ROOT / "api" / "python", *folders()):
        if str(folder) not in sys.path:
            sys.path.append(str(folder))


on_path()
