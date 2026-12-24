"""Check the manuscript package, its pinned figures, citations and rendered PDF."""

from __future__ import annotations

import hashlib
import csv
import json
import re
import unicodedata
import zipfile
from pathlib import Path

from pypdf import PdfReader


ROOT = Path(__file__).resolve().parent
SOURCE_COMMIT = '259bf8af9c58e35f9a30e3d6a7cce982dc43062d'
KEYWORDS = ['evidence-based policy making', 'evolutionary governance', 'categorical verification', 'provenance', 'policy transfer']


def check(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def normalise(text: str) -> str:
    return re.sub(r'\s+', ' ', unicodedata.normalize('NFKC', text))


def main() -> None:
    manuscript = (ROOT / 'manuscript.md').read_text(encoding='utf-8')
    bibliography = (ROOT / 'refs/references.bib').read_text(encoding='utf-8')
    cited = set(re.findall(r'(?<![\w.])@([a-z][a-z0-9]+)', manuscript))
    bib_entries = re.findall(r'@\w+\{([^,]+),', bibliography)
    check(len(bib_entries) == len(set(bib_entries)), 'Duplicate BibTeX keys')
    check(cited == set(bib_entries), f'Citation mismatch: {cited ^ set(bib_entries)}')
    check('ostrom1986' not in manuscript + bibliography, 'Superseded bibliographic metadata')
    with (ROOT / 'refs/VERIFICATION_LEDGER.tsv').open(encoding='utf-8', newline='') as ledger_file:
        ledger = list(csv.DictReader(ledger_file, delimiter='\t'))
    check({row['key'] for row in ledger} == cited, 'Citation ledger coverage')
    check(all(row['status'] == 'VERIFIED' for row in ledger), 'Citation verification status')
    check(not re.search(r'\b(?:not|rather than|instead of|cannot|never)\b', manuscript, re.I), 'Negative or contrastive prose')
    check('fancyhead' not in manuscript and '\\pagestyle{plain}' in manuscript, 'Running page header')
    check('$$' not in manuscript and '\\[' not in manuscript, 'Unnumbered equation syntax')
    equation_labels = re.findall(r'\\label\{(eq:[^}]+)\}', manuscript)
    check(len(equation_labels) == len(set(equation_labels)) == 11, 'Numbered equation labels')
    for label in equation_labels:
        check(f'Equation~\\ref{{{label}}}' in manuscript, f'Equation lacks prose reference: {label}')

    figures = re.findall(r'!\[([^\n]+)\]\((figures/[^)]+)\)', manuscript)
    check(len(figures) == 7, 'The manuscript must contain all seven original figures')
    check([int(re.search(r'fig-(\d)-', path)[1]) for _, path in figures] == list(range(1, 8)), 'Figure order')
    for caption, _ in figures:
        check(not re.match(r'(?:One|Two|Three|Four|Five|Six|Seven|Eight|Nine|Ten|All|Every|No)\b', caption), 'Quantifier-led caption')
    for label in re.findall(r'\{#(fig:[^\s}]+)', manuscript):
        check(f'Figure~\\ref{{{label}}}' in manuscript, f'Figure lacks prose reference: {label}')
    check('Table~\\ref{tab:implementation-scope}' in manuscript, 'Table lacks prose reference')
    keyword_block = re.search(r'^keywords:\n((?:  - [^\n]+\n)+)', manuscript, re.M)
    check(keyword_block is not None, 'Keyword metadata')
    check(re.findall(r'^  - (.+)$', keyword_block[1], re.M) == KEYWORDS, 'Keyword selection and count')
    check('**Keywords:** ' + '; '.join(KEYWORDS) + '.' in manuscript, 'Visible keyword line')

    manifest = json.loads((ROOT / 'figures/manifest.json').read_text(encoding='utf-8-sig'))
    check(manifest['source_commit'] == SOURCE_COMMIT, 'Unexpected figure source commit')
    check(len(manifest['files']) == 21, 'Missing figure formats')
    for entry in manifest['files'] + manifest.get('original_files', []):
        path = ROOT / entry['file']
        data = path.read_bytes()
        check(len(data) == entry['bytes'], f'Figure size changed: {path.name}')
        check(hashlib.sha256(data).hexdigest() == entry['sha256'], f'Figure SHA-256 changed: {path.name}')
        # Git stores SVG text with LF; the Windows checkout may use CRLF.
        git_data = data.replace(b'\r\n', b'\n') if path.suffix == '.svg' else data
        blob = hashlib.sha1(f'blob {len(git_data)}\0'.encode() + git_data).hexdigest()
        check(blob == entry['git_blob'], f'Figure content identity changed: {path.name}')
        if path.suffix == '.pdf':
            check(len(PdfReader(path).pages) == 1, f'Figure PDF should be one page: {path.name}')

    latex = (ROOT / 'report.tex').read_text(encoding='utf-8')
    check(len(re.findall(r'\\includegraphics(?:\[[^\]]*\])?\{figures/fig-', latex)) == 7, 'PDF must use seven vector PDF figures')
    check('.svg}' not in latex, 'LaTeX must use PDF figures')
    check(latex.count('\\begin{equation}') == 11, 'PDF equation environments')
    check('\\begin{table}[!t]' in latex and '\\floatplacement{figure}{!t}' in latex, 'Top-of-page floats')
    check('\\raggedbottom' in latex, 'Page spacing')

    pdf = PdfReader(ROOT / 'report.pdf')
    page_texts = [page.extract_text() or '' for page in pdf.pages]
    text = normalise(' '.join(page_texts))
    check(len(pdf.pages) >= 10, 'Unexpectedly short PDF')
    check(all(len(normalise(page)) > 20 for page in page_texts), 'Blank or nearly blank PDF page')
    for term in ['kybernesis', 'A Revisable Meta-Foundation', 'Introduction', 'Conclusion', 'References', '162 of 162', 'Kiser', '1987']:
        check(term in text, f'Expected PDF content absent: {term}')
    for number in range(1, 8):
        check(re.search(rf'Figure\s+{number}\s*:', text) is not None, f'Figure {number} caption absent')
    check('\ufffd' not in text, 'Replacement character in PDF text')
    check(not re.search(r'\[@[a-z]|\?\?', text), 'Unresolved reference in PDF')
    check('From Evidence to Action' not in text, 'Removed title prefix')
    check('Commutativity constraints of the record schema.' in text, 'Revised Figure 7 caption')
    check('huangwanhong@serendip.ngo' in normalise(page_texts[0]), 'Author email in PDF')
    check('19 November 2026' not in page_texts[0], 'Visible title-page date')
    check('Keywords:' in normalise(page_texts[0]), 'Keywords on title page')
    check('Technical Report Note' in page_texts[1] and 'Usage and Scope' in page_texts[1] and 'Notice' in page_texts[1], 'Technical-report and licence page')
    check('Evidential status.' in normalise(page_texts[1]), 'Notice page completeness')
    check('Disclosure of AI Assistance' in page_texts[2] and 'Authorial responsibility.' in normalise(page_texts[2]), 'AI-disclosure page')
    check('Introduction' in page_texts[3], 'Introduction follows front matter')
    check('Creative Commons Attribution 4.0' in text and 'CC BY 4.0' in text, 'Report licence')

    html = (ROOT / 'report.html').read_text(encoding='utf-8')
    check(len(re.findall(r'<figure(?:\s|>)', html)) == 7, 'HTML figure count')
    check(len(re.findall(r'<math(?:\s|>)', html)) >= 10, 'HTML mathematics should be MathML')
    check(not re.search(r'<(?:script|img|link)[^>]+(?:src|href)="https?://', html), 'HTML should not depend on external rendering assets')
    for key in cited:
        check(f'id="ref-{key}"' in html, f'HTML bibliography entry absent: {key}')
    for label in equation_labels:
        check(f'id="{label}"' in html and f'href="#{label}"' in html, f'HTML equation reference: {label}')
    check('Table 1.' in html, 'HTML table caption')
    check('href="mailto:huangwanhong@serendip.ngo"' in html, 'Author email link')
    check('class="subtitle"' not in html and 'class="date"' not in html, 'Uniform title block and date removal')
    check('id="front:report-note"' in html and 'id="front:ai-assistance"' in html, 'HTML front-matter sections')

    with zipfile.ZipFile(ROOT / 'report.docx') as word:
        word_xml = word.read('word/document.xml').decode('utf-8')
        check(len([name for name in word.namelist() if name.startswith('word/media/')]) == 7, 'Word figure count')
        check(len(re.findall(r'<m:oMath(?:\s|>)', word_xml)) >= 10, 'Word should have native equations')
        check('162 of 162' in word_xml and 'Kiser' in word_xml, 'Word content incomplete')
        check(not any(name.startswith('word/header') for name in word.namelist()), 'Running Word header')
        check('huangwanhong@serendip.ngo' in word_xml, 'Author email in Word')
        check('w:val="Subtitle"' not in word_xml, 'Uniform Word title style')
        check(word_xml.count('w:type="page"') >= 3, 'Word front-matter page breaks')
        check('Technical Report Note' in word_xml and 'Disclosure of AI Assistance' in word_xml and 'CC BY 4.0' in word_xml, 'Word front-matter content')

    log = (ROOT / '.build/report.log').read_text(encoding='utf-8', errors='replace')
    check('Missing character:' not in log, 'Missing font glyph')
    check('Overfull \\hbox' not in log and 'Overfull \\vbox' not in log, 'Overfull PDF layout box')
    check('undefined references' not in log.lower(), 'Undefined PDF reference')
    transcript = (ROOT / 'verification/kybernesis-checks.log').read_text(encoding='utf-8-sig')
    check('162 of 162 checks passed.' in transcript, 'Missing successful foundation transcript')
    check(not re.search(r'^FAIL', transcript, re.M), 'Foundation transcript contains failures')

    result = {
        'date': '2026-11-19',
        'source_commit': SOURCE_COMMIT,
        'manuscript_words_including_metadata': len(re.findall(r'\b[\w-]+\b', manuscript)),
        'bibliography_entries': len(cited),
        'figures_in_manuscript': len(figures),
        'publication_figure_assets': len(manifest['files']),
        'adapted_figure_assets': sum('adaptation' in entry for entry in manifest['files']),
        'preserved_original_assets': len(manifest.get('original_files', [])),
        'numbered_equations': len(equation_labels),
        'document_type': 'Technical report',
        'keywords': KEYWORDS,
        'front_matter': 'Technical report note, usage and scope, licence, notice, AI-assistance disclosure',
        'writing_review': 'PASS: positive prose, descriptive captions, plain page style, semantic references',
        'pdf_pages': len(pdf.pages),
        'pdf_bytes': (ROOT / 'report.pdf').stat().st_size,
        'pdf_sha256': hashlib.sha256((ROOT / 'report.pdf').read_bytes()).hexdigest(),
        'foundation_checks': '162 of 162 passed',
        'checks': 'PASS: citations, provenance, vector figures, PDF text/captions, Word figures/equations, self-contained HTML, MathML, fonts and layout log',
    }
    (ROOT / 'verification/artifact-checks.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
