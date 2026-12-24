# Checks every entry of references.bib against a bibliographic record and writes a ledger.
#
#   python refs/verify.py                 checks all entries, writes refs/records/records.json and prints findings
#   python refs/verify.py key1 key2       checks these entries only (the others keep their saved result)
#
# Records are asked of Crossref (by DOI, else by title and first author), of arXiv (by identifier) and of
# Open Library (for books). A request holds only the DOI, the arXiv identifier, or the title and first
# author of the cited work; no address is supplied. The entries of the infrastructure itself and of the
# author's monograph are not looked up here.
import difflib, io, json, os, re, sys, time, unicodedata, urllib.error, urllib.parse, urllib.request
import xml.etree.ElementTree as ET

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8')
HERE = os.path.dirname(os.path.abspath(__file__))
BIB = os.path.join(HERE, 'references.bib')
WORK = os.path.join(HERE, 'records')
os.makedirs(WORK, exist_ok=True)
SAVED = os.path.join(WORK, 'records.json')
OWN = {'noetarium2026', 'huang2026humanist'}
AGENT = 'reference-checker/1.0'


def entries(text):
    out, i = [], 0
    for m in re.finditer(r'@([A-Za-z]+)\{\s*([^,\s]+)\s*,', text):
        if m.start() < i:
            continue
        depth, j = 0, m.start() + len(m.group(1)) + 1
        while j < len(text):
            if text[j] == '{':
                depth += 1
            elif text[j] == '}':
                depth -= 1
                if depth == 0:
                    break
            j += 1
        out.append((m.group(1).lower(), m.group(2), text[m.end():j]))
        i = j + 1
    return out


def fields(body):
    out, i = {}, 0
    while True:
        m = re.compile(r'\s*,?\s*([A-Za-z]+)\s*=\s*').match(body, i)
        if not m:
            break
        name, j = m.group(1).lower(), m.end()
        if j < len(body) and body[j] == '{':
            depth, k = 0, j
            while k < len(body):
                if body[k] == '{':
                    depth += 1
                elif body[k] == '}':
                    depth -= 1
                    if depth == 0:
                        break
                k += 1
            out[name] = body[j + 1:k]
            i = k + 1
        elif j < len(body) and body[j] == '"':
            k = body.index('"', j + 1)
            out[name] = body[j + 1:k]
            i = k + 1
        else:
            m2 = re.compile(r'[^,\s]+').match(body, j)
            if not m2:
                break
            out[name] = m2.group(0)
            i = m2.end()
    return out


def detex(s):
    s = re.sub(r'\\[`\'"^~=.uvHcdbkrt]\s*\{?\\?([A-Za-z])\}?', r'\1', s)
    s = re.sub(r'\\[A-Za-z]+\s*', '', s)
    return re.sub(r'[{}]', '', s)


def norm(s):
    s = unicodedata.normalize('NFKD', detex(s or ''))
    s = ''.join(c for c in s if not unicodedata.combining(c)).lower()
    return re.sub(r'[^a-z0-9]+', ' ', s).strip()


def similar(a, b):
    a, b = norm(a), norm(b)
    if not a or not b:
        return 0.0
    if a in b or b in a:
        return max(0.9, difflib.SequenceMatcher(None, a, b).ratio())
    return difflib.SequenceMatcher(None, a, b).ratio()


def authors_of(s):
    names = [a.strip() for a in re.split(r'\s+and\s+', detex(s or '').replace('\n', ' ')) if a.strip()]
    return names


def family(name):
    name = name.strip()
    if ',' in name:
        return name.split(',')[0].strip()
    return name.split()[-1] if name.split() else ''


def get(url, tries=3, pause=1.5):
    for attempt in range(tries):
        try:
            req = urllib.request.Request(url, headers={'User-Agent': AGENT, 'Accept': 'application/json, application/atom+xml, */*'})
            with urllib.request.urlopen(req, timeout=40) as r:
                return r.read()
        except urllib.error.HTTPError as e:
            if e.code == 404:
                return None
            time.sleep(pause * (attempt + 2))
        except Exception:
            time.sleep(pause * (attempt + 1))
    return None


def crossref_item(item):
    years = set()
    for k in ('issued', 'published-print', 'published-online', 'published', 'created'):
        parts = (item.get(k) or {}).get('date-parts') or [[None]]
        if parts and parts[0] and parts[0][0]:
            years.add((k, parts[0][0]))
    return {
        'source': 'Crossref', 'record': 'https://doi.org/' + item.get('DOI', ''),
        'title': ' '.join(item.get('title') or []),
        'authors': [((a.get('family') or a.get('name') or '').strip(), (a.get('given') or '').strip()) for a in item.get('author', [])],
        'years': sorted({y for k, y in years if k != 'created'}) or sorted({y for _, y in years}),
        'container': ' '.join(item.get('container-title') or []), 'volume': item.get('volume', ''), 'issue': item.get('issue', ''),
        'pages': item.get('page', ''), 'publisher': item.get('publisher', ''), 'type': item.get('type', ''),
    }


def crossref_doi(doi):
    raw = get('https://api.crossref.org/works/' + urllib.parse.quote(doi, safe='/'))
    if not raw:
        return None
    try:
        return crossref_item(json.loads(raw)['message'])
    except Exception:
        return None


def crossref_search(title, first):
    q = urllib.parse.quote(f'{detex(title)} {first}')
    raw = get(f'https://api.crossref.org/works?query.bibliographic={q}&rows=4')
    if not raw:
        return None
    try:
        items = json.loads(raw)['message']['items']
    except Exception:
        return None
    best = None
    for it in items:
        rec = crossref_item(it)
        s = similar(title, rec['title'])
        if s >= 0.9 and (best is None or s > best[0]):
            best = (s, rec)
    return best[1] if best else None


def arxiv_many(ids):
    out = {}
    for start in range(0, len(ids), 40):
        chunk = ids[start:start + 40]
        raw = get('https://export.arxiv.org/api/query?max_results=100&id_list=' + ','.join(chunk), pause=4)
        time.sleep(3.2)
        if not raw:
            continue
        ns = {'a': 'http://www.w3.org/2005/Atom', 'x': 'http://arxiv.org/schemas/atom'}
        try:
            root = ET.fromstring(raw)
        except Exception:
            continue
        for e in root.findall('a:entry', ns):
            ident = (e.findtext('a:id', '', ns) or '').rsplit('/abs/', 1)[-1]
            ident = re.sub(r'v\d+$', '', ident)
            names = [(n.findtext('a:name', '', ns) or '').strip() for n in e.findall('a:author', ns)]
            out[ident] = {
                'source': 'arXiv', 'record': 'https://arxiv.org/abs/' + ident,
                'title': re.sub(r'\s+', ' ', e.findtext('a:title', '', ns) or '').strip(),
                'authors': [(n.split()[-1] if n.split() else '', ' '.join(n.split()[:-1])) for n in names],
                'years': [int((e.findtext('a:published', '', ns) or '0000')[:4])],
                'container': (e.findtext('x:journal_ref', '', ns) or '').strip(), 'volume': '', 'issue': '', 'pages': '',
                'publisher': '', 'type': 'preprint', 'doi': (e.findtext('x:doi', '', ns) or '').strip(),
            }
    return out


def openlibrary(title, first):
    q = urllib.parse.urlencode({'title': detex(title).split(':')[0], 'author': first, 'limit': 5, 'fields': 'key,title,author_name,first_publish_year,publisher'})
    raw = get('https://openlibrary.org/search.json?' + q)
    if not raw:
        return None
    try:
        docs = json.loads(raw).get('docs', [])
    except Exception:
        return None
    for d in docs:
        if similar(detex(title).split(':')[0], d.get('title', '')) >= 0.85:
            names = d.get('author_name') or []
            return {
                'source': 'Open Library', 'record': 'https://openlibrary.org' + d.get('key', ''),
                'title': d.get('title', ''), 'authors': [(n.split()[-1], ' '.join(n.split()[:-1])) for n in names if n.split()],
                'years': [d['first_publish_year']] if d.get('first_publish_year') else [], 'container': '', 'volume': '', 'issue': '',
                'pages': '', 'publisher': '; '.join((d.get('publisher') or [])[:3]), 'type': 'book',
            }
    return None


def arxiv_id(f):
    for s in (f.get('eprint', ''), f.get('note', ''), f.get('url', ''), f.get('doi', ''), f.get('howpublished', '')):
        m = re.search(r'(?:arXiv[:.]\s*|arxiv\.org/abs/)(\d{4}\.\d{4,5}|[a-z-]+/\d{7})', s, re.I)
        if m:
            return m.group(1)
    if re.fullmatch(r'\d{4}\.\d{4,5}', f.get('eprint', '')) or re.fullmatch(r'[a-z-]+/\d{7}', f.get('eprint', '')):
        return f['eprint']
    return None


def doi_of(f):
    d = f.get('doi', '').strip()
    if not d:
        m = re.search(r'doi\.org/(10\.[^\s}]+)', f.get('url', ''))
        d = m.group(1) if m else ''
    return d if d and 'arxiv' not in d.lower() else ''


def compare(kind, f, rec):
    """What agrees and what differs between an entry and a record."""
    notes, ok = [], True
    names = authors_of(f.get('author') or f.get('editor') or '')
    title_s = similar(f.get('title', ''), rec['title'])
    if title_s < 0.9:
        ok = False
        notes.append(f'title differs (similarity {title_s:.2f}): record has "{rec["title"][:110]}"')
    rec_fam = [norm(a[0]) for a in rec['authors']]
    if names and rec_fam:
        first = norm(family(names[0]))
        if first and first not in ' '.join(rec_fam[:2]) and rec_fam[0] not in first:
            ok = False
            notes.append(f'first author differs: record has {rec["authors"][0][0]}')
        listed = [n for n in names if norm(n) != 'others']
        if any(norm(n) == 'others' for n in names) or len(listed) != len(rec_fam):
            notes.append(f'authors: entry lists {len(listed)}{" and others" if len(listed) != len(names) else ""}, record lists {len(rec_fam)}')
    year = re.search(r'\d{4}', f.get('year', '') or '')
    if year and rec['years'] and int(year.group(0)) not in rec['years']:
        gap = min(abs(int(year.group(0)) - y) for y in rec['years'])
        if gap > 1:
            ok = False
        notes.append(f'year: entry {year.group(0)}, record {"/".join(map(str, rec["years"]))}')
    if rec.get('volume') and f.get('volume') and norm(rec['volume']) != norm(f['volume']):
        notes.append(f'volume: entry {f["volume"]}, record {rec["volume"]}')
    if rec.get('pages') and f.get('pages'):
        a, b = re.sub(r'[^0-9a-z]+', '-', f['pages'].lower()).strip('-'), re.sub(r'[^0-9a-z]+', '-', rec['pages'].lower()).strip('-')
        if a.split('-')[0] != b.split('-')[0]:
            notes.append(f'pages: entry {f["pages"]}, record {rec["pages"]}')
    return ok, notes


def main():
    parsed = [(kind, key, fields(body)) for kind, key, body in entries(open(BIB, encoding='utf-8').read())]
    saved = json.load(open(SAVED, encoding='utf-8')) if os.path.exists(SAVED) else {}
    only = set(sys.argv[1:])
    todo = [(k, key, f) for k, key, f in parsed if key not in OWN and (key in only if only else True)]
    ax = arxiv_many(sorted({arxiv_id(f) for _, _, f in todo if arxiv_id(f)}))
    for n, (kind, key, f) in enumerate(todo, 1):
        first = family(authors_of(f.get('author') or f.get('editor') or '')[0]) if (f.get('author') or f.get('editor')) else ''
        rec, how = None, ''
        doi, aid = doi_of(f), arxiv_id(f)
        if doi:
            rec, how = crossref_doi(doi), 'Crossref, by DOI'
            time.sleep(0.25)
        if not rec and aid and aid in ax:
            rec, how = ax[aid], 'arXiv, by identifier'
        if not rec and kind in ('book', 'incollection') and not doi:
            rec, how = openlibrary(f.get('booktitle') if kind == 'incollection' and False else f.get('title', ''), first), 'Open Library, by title and author'
            time.sleep(0.4)
        if not rec and f.get('title'):
            rec, how = crossref_search(f['title'], first), 'Crossref, by title and first author'
            time.sleep(0.35)
        if not rec and kind not in ('book',) and f.get('title'):
            rec, how = openlibrary(f.get('title', ''), first), 'Open Library, by title and author'
        if rec:
            ok, notes = compare(kind, f, rec)
            saved[key] = {'status': 'VERIFIED' if ok else 'PARTLY', 'how': how, 'record': rec['record'], 'notes': notes, 'rec': rec}
        else:
            saved[key] = {'status': 'UNVERIFIED', 'how': 'no record opened', 'record': '', 'notes': [], 'rec': None}
        print(f'{n:3d}/{len(todo)} {key:26s} {saved[key]["status"]:10s} {how:36s} {"; ".join(saved[key]["notes"])[:150]}')
        if n % 20 == 0:
            json.dump(saved, open(SAVED, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    json.dump(saved, open(SAVED, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    counts = {}
    for key in [k for _, k, _ in parsed if k not in OWN]:
        s = saved.get(key, {}).get('status', 'NOT CHECKED')
        counts[s] = counts.get(s, 0) + 1
    print(counts)


if __name__ == '__main__':
    main()
