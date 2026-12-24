# Book Sources And Verification

The edition combines six model provisions with regulatory schedules, the recorded trial history, documentary comparisons, worked policy decisions and an international energy and climate atlas. The main source is the parent directory's book.tex. The archived 22-page brief predates this edition and has its own source and PDF in the repository.

## Offline Typesetting

From the directory containing book.tex, run the following with Python 3 and XeLaTeX installed. The TeX Gyre Pagella and Heros fonts, pict2e, multicol, needspace, booktabs and the other packages declared in the preamble must be available. The generated tables, index and vector figures are included. Typesetting uses no network access.

~~~text
python longform/typeset.py build --passes 3
~~~

The result is build/book.pdf. To regenerate the comparative tables, profiles and index before typesetting, run the following in the same directory. Both scripts use only the bundled observations and Python's standard library.

~~~text
python -B longform/compare.py
python -B longform/atlas.py
~~~

For an optional check of every printed profile row and index link, prepare the text extracts with Poppler, then run the verifier with pypdf installed.

~~~text
pdftotext -layout build/book.pdf build/layout.txt
pdftotext -bbox build/book.pdf build/bounds.html
python -B longform/verify_layout.py build
~~~

## Public Data And Study Record

The bundled atlas-data.json contains annual World Development Indicators observations, selected Natural Earth city coordinates, sampled TerraClimate monthly normals and the raw-source SHA-256 digests. The root of the editable ZIP also includes sources/stop-observation.json. It fixes the trial and home counts before editorial work began. The participant BagIt archive is distributed separately by the study. The held-back trial materials play no part in the expanded book.

In a checkout of Noetarium with the corresponding public data cache and NumPy installed, running longform/collect_atlas.py rebuilds atlas-data.json. The script uses the repository's NetCDF reader and place-naming rules. Source profiles, selection, units, temporal alignment and coverage limits appear in the atlas guide. The World Bank, TerraClimate and Natural Earth sources retain their attribution and terms. The source SHA-256 list refers to the particular data releases used in this edition.

## Editorial Attribution

OpenAI Codex wrote the policy text at the project author's direction after the community dispatcher stopped. The six documentary case readings cite their primary sources. All numerical examples in the worked-decisions part are editorial assumptions. The registered community study ended dispatch before adoption. The volume received editorial data, grammar and typesetting checks. It received no independent peer review.
