# Checks the manuscript before a build:  python check.py
# Every cited key is in the bibliography, every reference has its label, every figure file exists,
# and no figure or table is left without a reference to it.
import glob, io, os, re, sys

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8')
here = os.path.dirname(os.path.abspath(__file__))
parts = sorted(glob.glob(os.path.join(here, 'manuscript', '*.md')))
text = ''.join(open(f, encoding='utf-8').read() for f in parts)
bib = open(os.path.join(here, 'refs', 'references.bib'), encoding='utf-8').read()

plain = re.sub(r'\{#[^}]*\}|mailto:\S+|\S+@\S+\.\w+', '', text)
cited = set(re.findall(r'(?<![\w.])@([A-Za-z][A-Za-z0-9_-]*)', plain))
keys = re.findall(r'^@\w+\{\s*([^,\s]+)', bib, re.M)
labels = set(re.findall(r'\{#((?:sec|fig|tab):[^ }]*)', text)) | set(re.findall(r'\\label\{([^}]+)\}', text))
refs = set(re.findall(r'\\ref\{([^}]+)\}', text))
figures = re.findall(r'\]\((figures/fig-[0-9a-z-]+\.svg)\)', text)

problems = []
if sorted(cited - set(keys)):
    problems.append('cited but not in the bibliography: ' + ', '.join(sorted(cited - set(keys))))
if len(keys) != len(set(keys)):
    problems.append('duplicate keys: ' + ', '.join(sorted({k for k in keys if keys.count(k) > 1})))
if sorted(refs - labels):
    problems.append('references without a label: ' + ', '.join(sorted(refs - labels)))
unreferenced = sorted(l for l in labels - refs if l.startswith(('fig:', 'tab:')))
if unreferenced:
    problems.append('figures or tables never referred to: ' + ', '.join(unreferenced))
for f in figures:
    for ext in ('.svg', '.pdf', '.png'):
        if not os.path.exists(os.path.join(here, f[:-4] + ext)):
            problems.append('missing ' + f[:-4] + ext)
numbers = [int(re.search(r'fig-(\d+)-', f).group(1)) for f in figures]
if numbers != sorted(numbers):
    problems.append('figures are not in the order of their numbers: ' + str(numbers))

print(f'{len(parts)} parts, {len(re.findall(r"\S+", text))} words, {len(cited)} works cited of {len(keys)} in the bibliography,')
print(f'{len(figures)} figures, {len([l for l in labels if l.startswith("tab:")])} tables, {len([l for l in labels if l.startswith("eq:")])} numbered equations, {len([l for l in labels if l.startswith("sec:")])} labelled sections.')
print('uncited entries:', ', '.join(sorted(set(keys) - cited)) or 'none')
if problems:
    print('\n'.join('PROBLEM: ' + p for p in problems))
    sys.exit(1)
print('no problems found')
