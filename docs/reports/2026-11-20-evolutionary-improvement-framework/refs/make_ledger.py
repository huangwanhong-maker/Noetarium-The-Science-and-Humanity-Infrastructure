# Writes refs/VERIFICATION_LEDGER.tsv from the records that verify.py saved, and completes author lists.
#
#   python refs/make_ledger.py            writes the ledger and prints what differs between entries and records
#   python refs/make_ledger.py --authors  also replaces incomplete author lists in references.bib by the record's
#
# An entry checked earlier by a search agent may be given in refs/records/agent-ledger.tsv (key, status, date,
# record, corrections, remark); its row is used where the scripted check opened no record.
import csv, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from verify import entries, fields, authors_of, norm  # noqa: E402  (verify sets the output to UTF-8)

BIB = os.path.join(HERE, 'references.bib')
SAVED = os.path.join(HERE, 'records', 'records.json')
AGENT = os.path.join(HERE, 'records', 'agent-ledger.tsv')
DATE = '2026-11-20'
SCOPE = 'bibliographic record: authors, title, year, venue'
RANK = {'VERIFIED': 3, 'PARTLY': 2, 'UNVERIFIED': 1}
# Entries for which the scripted search by title opened the record of another work. Each is set by hand to
# what is known: status, how, record, remark.
OVERRIDE = {
    'grefenstette1992': ('UNVERIFIED', 'no record opened', '',
                         'the record found by title is a different report (Cobb and Grefenstette 1993); the chapter in Parallel Problem Solving from Nature 2 was not opened'),
    'perdomo2020': ('VERIFIED', 'opened by a search agent', 'https://proceedings.mlr.press/v119/perdomo20a.html',
                    'PMLR 119:7599-7609 (ICML 2020); the scripted search by title returned a later paper by other authors'),
    'mandal2023': ('VERIFIED', 'opened by a search agent', 'https://proceedings.mlr.press/v202/mandal23a.html',
                   'PMLR 202:23642-23680 (ICML 2023); the scripted search by title returned a later paper'),
    'huang2026humanist': ('VERIFIED', 'DataCite, by DOI', 'https://doi.org/10.17613/t6kkr-mgm86',
                          "the author's own monograph; title, year, publisher and creator read from the DataCite record of the DOI; "
                          "the title page of the source spells the second word 'Envolutionary'"),
    'wright1932': ('PARTLY', 'Open Library, by title and author', '',
                   'a catalogue record of the title was opened; the volume and pages of the 1932 proceedings were not confirmed'),
}
# Works that have no DOI or arXiv record (proceedings pages, a workshop, a repository, reports) and were opened
# by the search agents of the surveys named in SOURCE_RECORD.md.
SURVEYED = {
    'liu2024': ('VERIFIED', 'the PMLR page was opened in the third survey'),
    'sharma2025': ('VERIFIED', 'the repository was opened in the third survey'),
    'zhuge2026': ('VERIFIED', 'the workshop page was opened in the second and third surveys'),
    'xu2025': ('VERIFIED', 'the record was opened in the second survey'),
    'yudkowsky2013': ('VERIFIED', 'the report was opened in the second survey'),
    'zhao2026': ('VERIFIED', 'the workshop poster page was opened in the second survey'),
    'vonarx2025': ('PARTLY', 'found in a web search in the first survey; the page was not opened again'),
}

text = open(BIB, encoding='utf-8').read()
parsed = [(kind, key, fields(body)) for kind, key, body in entries(text)]
saved = json.load(open(SAVED, encoding='utf-8'))
agent = {}
if os.path.exists(AGENT):
    for row in list(csv.reader(open(AGENT, encoding='utf-8'), delimiter='\t'))[1:]:
        row += [''] * (6 - len(row))
        agent[row[0]] = row

rows, review = [], []
for kind, key, f in parsed:
    if key == 'noetarium2026':
        rows.append([key, 'AUTHOR-OWN', DATE, f.get('url', ''), 'the infrastructure the paper concerns', 'the author\'s own repository; not looked up'])
        continue
    s = saved.get(key)
    status, record, how = (s['status'], s['record'], s['how']) if s else ('UNVERIFIED', '', 'not checked')
    notes = list(s['notes']) if s else []
    a = agent.get(key)
    if a and RANK.get(a[1], 0) > RANK.get(status, 0):
        status, record, how = a[1], a[3], 'opened by a search agent'
        notes = [x for x in (a[4], a[5]) if x]
    elif a and a[5] and status != 'VERIFIED':
        notes.append('search agent: ' + a[5])
    if key in OVERRIDE:
        status, how, record, notes = OVERRIDE[key][0], OVERRIDE[key][1], OVERRIDE[key][2] or record, [OVERRIDE[key][3]]
    if status == 'UNVERIFIED' and key in SURVEYED:
        status, how, record = SURVEYED[key][0], 'opened by a search agent', f.get('url', '') or record
        notes = [SURVEYED[key][1] + '; the scripted check opened no record of it']
    if status == 'VERIFIED':
        rec = '; '.join([how + '; title, first author and year agree'] + notes)
    elif status == 'PARTLY':
        rec = '; '.join([how + '; a record was opened and differs or is incomplete'] + notes)
    else:
        rec = '; '.join(['no record opened; cited from the literature as commonly given'] + notes)
    rows.append([key, status, DATE, record, SCOPE, re.sub(r'\s+', ' ', rec)])
    if notes:
        review.append((key, status, notes))

with open(os.path.join(HERE, 'VERIFICATION_LEDGER.tsv'), 'w', encoding='utf-8', newline='') as out:
    w = csv.writer(out, delimiter='\t', lineterminator='\n')
    w.writerow(['key', 'status', 'verified_date', 'primary_record', 'claim_scope', 'verification_record'])
    w.writerows(rows)

counts = {}
for r in rows:
    counts[r[1]] = counts.get(r[1], 0) + 1
print('ledger:', counts)
for key, status, notes in review:
    print(f'{key:26s} {status:10s} {" | ".join(notes)[:260]}')

if '--authors' in sys.argv:
    changed = 0
    for kind, key, f in parsed:
        s = saved.get(key)
        if not s or not s.get('rec') or s['status'] == 'UNVERIFIED' or '{{' in f.get('author', ''):
            continue
        names = authors_of(f.get('author', ''))
        if not names:
            continue
        incomplete = any(norm(n) == 'others' for n in names) or any(',' not in n and len(n.split()) == 1 for n in names)
        rec = [(fam, giv) for fam, giv in s['rec']['authors'] if fam]
        if not incomplete or not rec or not all(giv for _, giv in rec[:3]):
            continue
        if norm(names[0].split(',')[0]) not in norm(rec[0][0]) and norm(rec[0][0]) not in norm(names[0]):
            continue
        listed = rec if len(rec) <= 25 else rec[:3]
        value = ' and '.join(f'{fam}, {giv}' for fam, giv in listed) + (' and others' if len(rec) > 25 else '')
        m = re.search(r'@\w+\{\s*' + re.escape(key) + r'\s*,', text)
        end = text.index('\n@', m.end()) if '\n@' in text[m.end():] else len(text)
        block = text[m.start():end]
        am = re.search(r'author\s*=\s*\{', block)
        depth, k = 0, am.end() - 1
        while k < len(block):
            if block[k] == '{':
                depth += 1
            elif block[k] == '}':
                depth -= 1
                if depth == 0:
                    break
            k += 1
        block2 = block[:am.end()] + value + block[k:]
        text = text[:m.start()] + block2 + text[end:]
        changed += 1
        print(f'authors completed: {key} ({len(rec)} in the record)')
    open(BIB, 'w', encoding='utf-8', newline='\n').write(text)
    print(changed, 'author lists completed')
