"""Read-only loopback monitor of the Koinonia book cohort."""

import argparse
from collections import Counter, deque
from datetime import datetime, timedelta, timezone
import http.client
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import re
from threading import Lock, Thread
import time
from urllib.parse import urlsplit

import studypath  # noqa: E402,F401
from koinonia.dispatch_waits import host_alive


HERE = Path(__file__).resolve().parent  # this study's folder, where its page is kept
APP = HERE.parents[1]  # applications/koinonia
CACHE = APP.parents[1] / 'data' / 'cache' / 'koinonia'
JST = timezone(timedelta(hours=9))
GENERIC = {'preparing':'Preparing', 'starting-turn':'Starting', 'dispatched':'Connecting', 'working':'Running',
           'waiting':'Waiting', 'completed':'Turn ended', 'interrupted':'Interrupted', 'failed':'Failed',
           'launch-failed':'Launch failed', 'native-dispatched':'Dispatched', 'parked':'Waiting'}
ACTIONS = {'present':'Passport presented','apply':'Application recorded','commit':'Item claimed','deliver':'Delivered',
           'review':'Reviewed','leave':'Left','consult':'Consulted holding','question':'Question filed','say':'Message posted',
           'deposit':'Deposited holding','report':'Report filed','vote':'Voted','petition':'Petition filed','use':'Used tool'}
LOCK = Lock()
CACHED = None
UPDATED = 0


def load(path, fallback=None):
    try:
        return json.loads(path.read_bytes())
    except FileNotFoundError:
        if fallback is None:
            raise
        return fallback


def safe_text(value):
    text = str(value or '')[:5000]
    text = re.sub(r'(?i)(?:authorization\s*:\s*)?bearer\s+\S+', '[credential withheld]', text)
    return re.sub(r'[A-Za-z0-9_+/=-]{32,}', '[value withheld]', text)


def stage(row):
    if row['left']:
        return 'Left'
    if row['reviewed']:
        return 'Reviewed'
    if row['delivered']:
        return 'Delivered'
    if row['claimed']:
        return 'Item claimed'
    if row['application']:
        return 'Application ' + row['application']
    if row['presented']:
        return 'Passport presented'
    if row['registry']:
        return 'Registry reached'
    return 'Connecting'


def read_io(run_dir, row):
    log = run_dir / 'io-log' / (row['id'] + '.jsonl')
    if not log.exists():
        return
    for line in log.read_bytes().splitlines():
        try:
            entry = json.loads(line)
        except ValueError:
            continue
        path = entry.get('path') or ''
        status = entry.get('status')
        if path.endswith('/registry/registry') and status == 200 and entry.get('directContact', True):
            row['registry'] = True
        if entry.get('kind') == 'apply' and entry.get('state') in ('admitted','declined','open','accepted','pending','approved'):
            row['application'] = entry['state']
        if path:
            row['lastRequest'] = {'path': safe_text(path), 'status': status, 'at': entry.get('at')}


def session(run, wait, live):
    state = run.get('state', '')
    label = GENERIC.get(state, state.replace('-', ' ').capitalize() or 'Unreported')
    if state in {'working', 'dispatched', 'starting-turn', 'reconnecting', 'waiting', 'parked'} and not live:
        label = 'Host offline'
    pending = bool(wait.get('pending'))
    owned = live and state in {'waiting', 'parked'}
    return label, pending and not owned


def build(run_dir, node_file):
    roster = load(run_dir / 'roster.json')
    initial = load(run_dir / 'cohort-status.json', {})
    recovery = load(run_dir / 'recovery-status.json', {})
    native = load(run_dir / 'native-status.json', {})
    live = {host.get('pid'):host_alive(host.get('pid')) for host in (initial, recovery)}
    rows = {}
    for person in roster:
        name = person['agent']
        newer = recovery.get('agents', {}).get(name, {})
        reconnect = bool(newer.get('restored_wait') or newer.get('thread_id') or newer.get('turn_id') or newer.get('dispatched_at'))
        host = recovery if reconnect else initial
        run = host.get('agents', {}).get(name, {})
        direct = native.get(name, {})
        if direct and not reconnect:
            run = direct
        wait = load(run_dir / 'wait-state' / (name + '.json'), {})
        runtime, unowned = session(run, wait, live.get(host.get('pid'), False))
        row = {'id':name,'role':person['role'],'model':person['model'],'effort':person['effort'],'runtime':runtime,
               'reconnected':reconnect,'registry':bool(direct.get('registry')),'presented':False,'claimed':False,'delivered':False,
               'reviewed':False,'left':False,'application':'','item':'','report':safe_text(run.get('report')),
               'waitCondition':wait.get('arguments',{}) if wait.get('pending') else {}, 'unownedWait':unowned,
               'lastRequest':None,'acts':deque(maxlen=12),'actCount':0}
        read_io(run_dir, row)
        rows[name] = row
    node = load(node_file)
    for index, act in enumerate(node['record'], start=1):
        author = act.get('author','')
        if not author.startswith('author/'):
            continue
        row = rows.get(author[7:])
        if row is None:
            continue
        kind = act.get('kind','')
        fields = act.get('fields',{})
        if kind == 'assess' and fields.get('criterion') == 'review':
            kind = 'review'
        item = fields.get('item') or (fields.get('object') if kind == 'review' else '') or ''
        if kind in ('deliver','review') and not item:
            item = (fields.get('id') or '').split('~')[0]
        if isinstance(item,str) and re.fullmatch(r'[\w~. -]{1,90}',item):
            row['item'] = item
        if kind == 'present':
            row['presented'] = True
        elif kind == 'apply' and not row['application']:
            row['application'] = 'recorded'
        elif kind == 'commit':
            row['claimed'] = True
        elif kind == 'deliver':
            row['delivered'] = True
        elif kind == 'review':
            row['reviewed'] = True
        elif kind == 'leave':
            row['left'] = True
        row['actCount'] += 1
        row['acts'].append({'n':index,'at':act.get('when'), 'kind':ACTIONS.get(kind,kind.capitalize()),'item':item if isinstance(item,str) and len(item) < 90 else ''})
    for name,row in rows.items():
        row['stage'] = stage(row)
        row['acts'] = list(reversed(row['acts']))
    counts = {'total':len(rows),'running':sum(r['runtime']=='Running' for r in rows.values()),'waiting':sum(r['runtime']=='Waiting' for r in rows.values()),
              'presented':sum(r['presented'] for r in rows.values()),'delivered':sum(r['delivered'] for r in rows.values()),
              'registry':sum(r['registry'] for r in rows.values()), 'unownedWaits':sum(r['unownedWait'] for r in rows.values()),
              'lastActions': dict(Counter(r['acts'][0]['kind'] if r['acts'] else 'No recorded act' for r in rows.values()))}
    return {'asOf':datetime.now(JST).isoformat(timespec='seconds'),'counts':counts,'agents':list(rows.values())}


def board_counts(work):
    """Count current work items using their states and latest checks as returned by the community fold."""
    kinds = {kind:Counter() for kind in ('section','review','overview')}
    pending_checks = 0
    for item in work:
        kind, state = item['kind'], item['state']
        if kind not in kinds:
            continue
        kinds[kind][state] += 1
        if kind == 'section' and state == 'delivered' and item.get('deliveries'):
            pending_checks += item['deliveries'][-1].get('check') == 'pending'
    return {'states':{kind:dict(counts) for kind,counts in kinds.items()}, 'sectionsPendingCheck':pending_checks}


def read_board(port, previous, timeout):
    connection = http.client.HTTPConnection('127.0.0.1',port,timeout=timeout)
    try:
        connection.request('GET','/c/completion/work',headers={'Accept':'application/json'})
        response = connection.getresponse()
        if response.status in (408,429,504):
            raise TimeoutError('The work board is busy.')
        if response.status != 200:
            raise ValueError('The work board is unavailable.')
        work = json.loads(response.read())['work']
        if not isinstance(work,list):
            raise ValueError('Invalid work board response.')
        return {'status':'current', 'available':True, 'asOf':datetime.now(JST).isoformat(timespec='seconds'), **board_counts(work)}
    except TimeoutError:
        return {**previous, 'status':'delayed', 'available':None}
    except (OSError, http.client.HTTPException, ValueError, KeyError, TypeError):
        return {**previous, 'status':'unavailable', 'available':False}
    finally:
        connection.close()


class BoardMonitor:
    """One board request at a time, independent of reads of the dispatcher records."""

    def __init__(self, port, timeout=20, delay_notice=3):
        self.port, self.timeout, self.delay_notice = port, timeout, delay_notice
        self.lock = Lock()
        self.last = {'status':'refreshing','available':None,'asOf':None}
        self.started = None
        self.next_refresh = 0

    def refresh(self):
        with self.lock:
            now = time.monotonic()
            if self.started is None and now >= self.next_refresh:
                self.started = now
                Thread(target=self.fetch,args=(self.last,),daemon=True).start()

    def fetch(self, previous):
        value = read_board(self.port,previous,self.timeout)
        with self.lock:
            self.last = value
            self.started = None
            self.next_refresh = time.monotonic() + 10

    def status(self):
        with self.lock:
            if self.started is not None and time.monotonic() - self.started >= self.delay_notice:
                return {**self.last, 'status':'delayed', 'available':None}
            return self.last


def snapshot(run_dir, node_file, board):
    global CACHED, UPDATED
    board.refresh()
    with LOCK:
        if CACHED is None or time.monotonic() - UPDATED >= 5:
            CACHED = build(run_dir, node_file)
            UPDATED = time.monotonic()
        data = CACHED
    return json.dumps({**data, 'bookProgress':board.status()}, ensure_ascii=False).encode()


class Handler(BaseHTTPRequestHandler):
    def end_headers(self):
        if self.command == 'GET' and urlsplit(self.path).path == '/api/status':
            self.send_header('Vary', 'Origin')
            origin = self.headers.get('Origin')
            if origin in ('http://127.0.0.1:9230', 'http://localhost:9230'):
                self.send_header('Access-Control-Allow-Origin', origin)
        super().end_headers()

    def do_GET(self):
        path = urlsplit(self.path).path
        if path in ('/','/index.html'):
            page = HERE.parent/'energy'/'energy-dashboard.html' if getattr(self.server, 'energy', None) else HERE/'book-dashboard.html'
            self.serve(page.read_bytes(), 'text/html; charset=utf-8')
        elif path == '/book.pdf' and getattr(self.server, 'energy', None):
            from energy_dashboard import STUDY, published_pdf
            try:
                book = published_pdf(STUDY / 'edition')
                if book is None:
                    self.send_error(404, 'No published climate book')
                else:
                    self.serve(book.read_bytes(), 'application/pdf')
            except (OSError, KeyError, ValueError):
                self.send_error(503, 'Publication receipt unavailable')
        elif path == '/api/status':
            try:
                body = (self.server.energy.read() if getattr(self.server, 'energy', None)
                        else snapshot(self.server.run_dir, self.server.node_file, self.server.board))
                self.serve(body, 'application/json; charset=utf-8')
            except (OSError, ValueError, KeyError):
                self.send_error(503, 'Snapshot temporarily unavailable')
        else:
            self.send_error(404)

    def serve(self, body, mime):
        self.send_response(200)
        self.send_header('Content-Type', mime)
        self.send_header('Content-Length',str(len(body)))
        self.send_header('Cache-Control','no-store')
        self.send_header('X-Content-Type-Options','nosniff')
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run_dir', type=Path, nargs='?', help='existing dispatcher run directory')
    parser.add_argument('--energy', action='store_true', help='show the eight registered Book 2 trial cohorts')
    parser.add_argument('--node-store', type=Path, help='node store, or parent of the eight Book 2 stores in energy mode')
    parser.add_argument('--port', type=int)
    parser.add_argument('--node-port', type=int, default=9230, help='Loopback port serving the current work board')
    args = parser.parse_args()
    if not args.energy and args.run_dir is None:
        parser.error('the SDG dashboard requires an existing dispatcher run directory')
    port = args.port if args.port is not None else (9430 if args.energy else 9234)
    with ThreadingHTTPServer(('127.0.0.1', port), Handler) as server:
        if args.energy:
            from energy_dashboard import EnergyMonitor
            from science import communities
            communities.ENGINE.keep(1)
            server.energy = EnergyMonitor(args.run_dir or CACHE.parent / 'koinonia-energy-dispatch',
                                          args.node_store or CACHE.parent / 'koinonia-energy-nodes')
        else:
            node_file = (args.node_store or CACHE / 'node') / 'communities' / 'completion' / 'hosted.json'
            build(args.run_dir, node_file)
            server.run_dir, server.node_file = args.run_dir, node_file
            server.board = BoardMonitor(args.node_port)
            server.board.refresh()
        server.serve_forever()
