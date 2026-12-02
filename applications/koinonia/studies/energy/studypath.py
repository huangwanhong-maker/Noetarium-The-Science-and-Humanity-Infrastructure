"""Puts on the path what a script of this study imports: Koinonia's package (``applications/koinonia``) and, through
``koinonia.studies``, every study's modules by their names and the API's Python client. A script of the study that is run by its file
name imports this module before any other of the project; one imported by name finds the path already made.

    import studypath  # noqa: F401
"""

import sys
from pathlib import Path

APP = Path(__file__).resolve().parents[2]  # applications/koinonia
if str(APP) not in sys.path:
    sys.path.insert(0, str(APP))

import koinonia.studies  # noqa: E402,F401
