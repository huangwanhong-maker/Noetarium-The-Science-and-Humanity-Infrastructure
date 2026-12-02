"""Check session ownership independently of saved wait files and sealed book acts."""
import json
import http.client
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import sys
import time
from tempfile import TemporaryDirectory
from threading import Event, Thread

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from book_dashboard import build, host_alive, session
import book_dashboard as dashboard


def check(name, ok):
    print(json.dumps({'kind': 'assert', 'name': name, 'ok': bool(ok)}))
    assert ok, name


def write(path, value):
    path.write_text(json.dumps(value), encoding='utf-8')


with TemporaryDirectory() as folder:
    run = Path(folder)
    waits = run / 'wait-state'
    waits.mkdir()
    people = ['writer-a', 'writer-b', 'writer-c']
    write(run / 'roster.json', [{'agent': n, 'role':'writer', 'model':'fixture', 'effort':'low'} for n in people])
    write(run / 'cohort-status.json', {'pid':os.getpid(),'agents':{n:{'state':'completed'} for n in people}})
    write(run / 'recovery-status.json', {'pid':os.getpid(),'agents':{
        'writer-b':{'state':'waiting','restored_wait':True}, 'writer-c':{'state':'working','thread_id':'fixture'}}})
    for name in people[:2]:
        write(waits / (name + '.json'), {'pending':True,'arguments':{'until':'item_change','item':'question-a'}})
    node = run / 'node.json'
    write(node, {'record':[{'kind':'deliver','author':'author/writer-a','fields':{'item':'section-1'}}]})
    result = build(run, node)
    a,b,c = result['agents']
    check('an ended turn with a stale wait stays ended', a['runtime']=='Turn ended' and a['unownedWait'])
    check('restored wait belongs to a live new host before a model turn starts', b['runtime']=='Waiting' and not b['unownedWait'])
    check('delivery is independent from session ownership', a['delivered'] and c['runtime']=='Running' and not c['delivered'])
    check('the summary separates live waits, stale waits, running agents and contributors',
          all(result['counts'][k]==1 for k in ['waiting','unownedWaits','running','delivered']))
    check('offline owner is never presented as waiting', session({'state':'waiting'},{'pending':True},False)==('Host offline',True))
    check('a running host can be verified without signalling the process', host_alive(os.getpid()) and not host_alive(None))

    class Board(BaseHTTPRequestHandler):
        def do_GET(self):
            assert self.path == '/c/completion/work'
            self.server.requests += 1
            self.server.arrived.set()
            self.server.release.wait(5)
            try:
                self.send_response(self.server.code)
                self.end_headers()
                self.wfile.write(json.dumps({'work': self.server.items}).encode())
            except ConnectionError:
                pass

        def log_message(self,*args):
            pass

    with ThreadingHTTPServer(('127.0.0.1',0),Board) as board, ThreadingHTTPServer(('127.0.0.1',0),dashboard.Handler) as monitor:
        board.code = 200
        board.requests, board.arrived, board.release = 0,Event(),Event()
        board.release.set()
        board.items = [{'kind':'section','state':'open'},{'kind':'section','state':'taken'},
                       {'kind':'section','state':'delivered','deliveries':[{'check':'pending','body':'private-draft-sentinel'}]},
                       {'kind':'section','state':'delivered','deliveries':[{'check':'pending'},{'check':'passed'}]},
                       {'kind':'review','state':'open'}, {'kind':'overview','state':'waiting'}]
        monitor.run_dir, monitor.node_file = run, node
        monitor.board = dashboard.BoardMonitor(board.server_port)
        for service in (board,monitor):
            Thread(target=service.serve_forever,daemon=True).start()

        def fetch(path, *, origin=None, headers_only=False):
            connection = http.client.HTTPConnection('127.0.0.1',monitor.server_port,timeout=5)
            try:
                connection.request('GET',path,headers={'Origin':origin} if origin else {})
                response = connection.getresponse()
                assert response.status == 200
                body = response.read()
                return dict(response.getheaders()) if headers_only else body
            finally:
                connection.close()

        def settled():
            monitor.board.refresh()
            deadline = time.monotonic()+4
            while time.monotonic() < deadline:
                with monitor.board.lock:
                    if monitor.board.started is None:
                        return
                time.sleep(0.01)
            raise AssertionError('The isolated board did not settle.')

        try:
            settled()
            for origin in ('http://127.0.0.1:9230','http://localhost:9230'):
                headers = fetch('/api/status', origin=origin, headers_only=True)
                assert headers.get('Access-Control-Allow-Origin') == origin and headers.get('Vary') == 'Origin'
                assert 'Access-Control-Allow-Credentials' not in headers
                assert 'Access-Control-Allow-Origin' not in fetch('/', origin=origin, headers_only=True)
            check('only the two main loopback web origins can read status across origins', all(
                'Access-Control-Allow-Origin' not in fetch('/api/status',origin=origin,headers_only=True)
                for origin in (None, 'null', 'http://127.0.0.1:9431','http://localhost:9230.other.test','https://example.org')))
            data = json.loads(fetch('/api/status'))
            progress = data['bookProgress']
            check('the dashboard counts live sections independently of participating writers',data['counts']['delivered'] == 1 and
                  progress['available'] and progress['states']['section'] == {'open':1,'taken':1,'delivered':2} and
                  progress['sectionsPendingCheck'] == 1)
            check('the dashboard separates review work and the overview and serves only board counts',
                  progress['states']['review'] == {'open':1} and progress['states']['overview'] == {'waiting':1} and
                  'private-draft-sentinel' not in json.dumps(progress))
            # Hold the response open while updating the local dispatcher record.
            board.release.clear()
            board.arrived.clear()
            monitor.board.next_refresh = 0
            monitor.board.delay_notice = 0
            monitor.board.timeout = 0.5
            monitor.board.refresh()
            assert board.arrived.wait(2)
            outstanding = board.requests
            changed = json.loads((run/'recovery-status.json').read_bytes())
            changed['agents']['writer-c']['state'] = 'completed'
            write(run/'recovery-status.json',changed)
            dashboard.UPDATED = 0
            delayed = json.loads(fetch('/api/status'))
            check('a late board refresh leaves the last confirmed counts and updates local agent activity without duplicating requests',
                  delayed['bookProgress']['status'] == 'delayed' and delayed['bookProgress']['asOf'] == progress['asOf'] and
                  delayed['bookProgress']['states'] == progress['states'] and delayed['counts']['running'] == 0 and
                  board.requests == outstanding and not board.release.is_set())
            settled()
            timed_out = json.loads(fetch('/api/status'))['bookProgress']
            check('a socket timeout reports a delayed refresh while preserving the last confirmed board',
                  timed_out['status'] == 'delayed' and timed_out['available'] is None and timed_out['states'] == progress['states'])
            board.release.set()
            monitor.board.next_refresh = 0
            settled()
            check('a successful background reply clears the delay',json.loads(fetch('/api/status'))['bookProgress']['status'] == 'current')
            progress = monitor.board.status()
            board.code = 503
            monitor.board.next_refresh = 0
            settled()
            stale = json.loads(fetch('/api/status'))
            check('agent rows stay available during a node outage, with the previous board timestamp',
                  stale['bookProgress']['status'] == 'unavailable' and stale['bookProgress']['states'] == progress['states'] and
                  stale['bookProgress']['asOf'] == progress['asOf'] and len(stale['agents']) == 3)
            # A released loopback port refuses new connections.
            board.shutdown()
            board.server_close()
            monitor.board = dashboard.BoardMonitor(board.server_port)
            settled()
            offline = json.loads(fetch('/api/status'))
            check('an unavailable initial board is distinguished from an empty board',
                  offline['bookProgress'] == {'asOf':None,'available':False,'status':'unavailable'} and len(offline['agents']) == 3)
            page = fetch('/').decode()
            check('the monitor labels aggregate work, latest check results and agents who ever delivered',
                  all(label in page for label in ('Completion Work','Review Items','Overview','sectionsPendingCheck','Agents who ever delivered')))
        finally:
            board.release.set()
            monitor.shutdown()
            board.shutdown()
