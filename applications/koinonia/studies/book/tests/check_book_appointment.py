"""A temporary household and completion exercise the actual fold and the local principal procedure."""

import json
import os
import asyncio
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch
from urllib.parse import urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
sys.path.insert(0, str(studypath.APP / "tests"))  # the node case the framework's checks share
from nodecase import Clock, Gateway, Node, passports
import book_appointment as decision
import book_agents
from koinonia.book_roles import BOOK_STEWARD_KINDS, GPT_MODEL, GPT_STEWARD, candidate_mandate, mandate_id
from koinonia.dispatch.client import BASE, Community
from koinonia.dispatch.office import OfficeHost, ready


def check(name, ok):
    print(json.dumps({'kind': 'assert', 'name': 'koinonia book appointment: ' + name, 'ok': bool(ok)}))
    assert ok, name


with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    node = Node(root / 'node', name='test', url='http://127.0.0.1:9231/', clock=Clock(), operator='keeper')
    node.found('notary', 'commons', 'keeper', [['keeper','steward']], [{'id':'keeper','kind':'person'}])
    node.notary = 'notary'
    home = passports.found_household(node, 'author', [{'id':GPT_STEWARD,'provider':'openai'}])
    node.found('completion', 'completion', 'author', [['author','principal'],['author','steward']], [{'id':'author','kind':'person'}])
    assert node.step('completion',[node.act('author','recognise',{'of':'notary','level':'evidence'})])['outcomes'][0]['admitted']
    gateway = Gateway(node, open_to_agents=True)
    home_token = passports.principal_credential(node, home, 'author')
    office_token = passports.principal_credential(node, 'completion', 'author')
    candidate_path = '/c/author-household/book-steward-passports'
    appointment_path = '/c/completion/steward-appointments'

    def request(path, token, body, address='127.0.0.1', **headers):
        return gateway.handle('POST',path,{}, {'Authorization':'Bearer ' + token, **headers},body,address)[:2]

    def through_node(url, method, body, token):
        assert method == 'POST'
        return request(urlsplit(url).path, token, body)

    def console_post(path, body, token=None):
        if path == '/api/node/principal':
            assert body == {'home':'completion','person':'author'}
            return {'credential':office_token}
        status, outcome = request(path, token, body)
        if status >= 400:
            raise ValueError(outcome['refused'])
        return outcome

    def count(community, kind):
        return sum(a['kind'] == kind for a in node.hosted(community).record)

    with patch.dict(os.environ, {'APPDATA': str(root / 'settings')}), patch.object(decision,'STORE',node.folder / 'communities'), \
            patch.object(book_agents,'principal',return_value=home_token), patch.object(book_agents,'call',side_effect=through_node), \
            patch.object(decision,'local_post',side_effect=console_post):
        ordinary = (decision.NAME, GPT_STEWARD, 'openai', 'reviewer', 'Ordinary GPT')
        book_agents.issue(decision.NODE, home, [ordinary], False, book_agents.settings())
        packet = decision.prepare()
        digest = packet['proposal_sha256']
        check('preparation preserves the board and lists the older mandate of the operative',
              count(home,'mandate') == 1 and count('completion','present') == 0 and
              packet['proposal']['other_candidate_mandates_to_retain'][0]['allowance'] == {'bench runs':120})
        check('the wrong principal and browser or remote requests cannot issue the mandate',
              request(candidate_path,office_token,{'proposal':digest})[0] == 401 and
              request(candidate_path,home_token,{'proposal':digest},'192.0.2.10')[0] == 403 and
              request(candidate_path,home_token,{'proposal':digest},Origin='http://localhost')[0] == 403 and
              request(candidate_path,home_token,{'proposal':digest},Host='example.test')[0] == 403)
        check('a stale proposal cannot issue a credential', request(candidate_path,home_token,{'proposal':'0'*64})[0] == 409)
        decision.main(['--issue-approved',digest])
        client = Community(decision.NAME, root / 'records')
        issued_packet = decision.prepare()
        private = book_agents.settings() / decision.NAME
        pair = private / 'issued' / mandate_id(digest)
        check('the complete new credential pair survives interruption of either active file write',
              all((private/name).read_bytes() == (pair/name).read_bytes() for name in ('passport.json','prompt.txt')))
        ready(issued_packet,client.passport,'candidate')
        try:
            ready(issued_packet,client.passport,'steward')
        except ValueError:
            check('only the presentation session can start before principal admission',True)
        else:
            raise AssertionError('An unappointed model could start steward work.')
        host = object.__new__(OfficeHost)
        host.stage = 'candidate'
        host.ids = {'thread': decision.NAME}
        messages = []
        host.send = messages.append
        asyncio.run(host.handle({'method':'item/tool/call','id':1,'params':{'threadId':'thread','tool':'community_act',
                       'arguments':{'path':BASE+'/acts','body':{'kind':'answer'}}}}))
        check('the candidate session blocks office acts at its tool boundary',not messages[0]['result']['success'])
        check('the approved issuance creates the exact scoped real passport without an office',
              candidate_mandate(client.passport) and client.passport['mandate']['id'] == mandate_id(digest) and
              set(client.passport['mandate']['kinds']) == set(BOOK_STEWARD_KINDS) and
              request(appointment_path,office_token,{'proposal':digest})[0] == 409)
        decision.main(['--issue-approved',digest])
        check('repeating the console or wire issuance cannot create a second grant',
              request(candidate_path,home_token,{'proposal':digest})[0] == 409 and count(home,'mandate') == 2)
        # A lost response would have left the private files on the preceding ordinary grant.
        folder = book_agents.settings() / decision.NAME
        backup = next((folder / 'previous').iterdir())
        files = {f:(folder/f).read_bytes() for f in ('passport.json','prompt.txt')}
        try:
            for f in files:
                (folder/f).write_bytes((backup/f).read_bytes())
            decision.main(['--issue-approved',digest])
        except ValueError as error:
            check('a lost issuance response requires reconciliation without another grant',
                  'Reconcile' in str(error) and count(home,'mandate') == 2)
        else:
            raise AssertionError('A lost one-time credential was silently replaced.')
        finally:
            for f,data in files.items():
                (folder/f).write_bytes(data)

        prior_digest = digest
        assert passports.revoke(node,home,'author',mandate_id(prior_digest))['admitted']
        replacement = decision.prepare()
        digest = replacement['proposal_sha256']
        check('explicit revocation of a lost credential requires a fresh decision and provides a new grant ID',
              digest != prior_digest and replacement['proposal']['previously_spent_candidate_grant_ids'] == [mandate_id(prior_digest)]
              and request(candidate_path,home_token,{'proposal':prior_digest})[0] == 409)
        decision.main(['--issue-approved',digest])
        client = Community(decision.NAME, root / 'records')

        def wire(method,path,route,wire,headers,body):
            status, out, _, _ = gateway.handle(method,path,{},headers,body,'127.0.0.1')
            return status,json.dumps(out).encode(),out

        with patch.object(client,'exchange',side_effect=wire):
            check('the candidate presents its signed passport through its own identity-bound client',
                  client.call('community_act',{'path':BASE+'/present'})['status'] == 201)
        check('a household principal, a candidate, and a stale decision cannot confer the office',
              request(appointment_path,home_token,{'proposal':digest})[0] == 401 and
              request(appointment_path,client.bearer,{'proposal':digest})[0] == 401 and
              request(appointment_path,office_token,{'proposal':'0'*64})[0] == 409)
        decision.main(['--appoint',digest])
        ready(decision.prepare(),client.passport,'steward')
        try:
            ready(decision.prepare(),client.passport,'candidate')
        except ValueError:
            check('the recorded appointment enables the steward session and retires the presentation session',True)
        else:
            raise AssertionError('The operative could start the presentation session again.')
        previous = count('completion','admit')
        check('the separate principal admission confers the office exactly once',
              any(p['party'] == GPT_STEWARD and p['position'] == 'steward' for p in node.state('completion')['positions']) and
              request(appointment_path,office_token,{'proposal':digest})[1].get('already_holds_office') and
              count('completion','admit') == previous)
        check('the original proposal survives its own issuance and admission', decision.prepare()['proposal_sha256'] == digest)
        passports.issue(node,home,'author',{'operative':GPT_STEWARD,'model':GPT_MODEL,'kinds':['say'],'communities':['completion']})
        check('a new overlapping mandate invalidates prior consent at the node',request(appointment_path,office_token,{'proposal':digest})[0] == 409)
        revised = decision.prepare()['proposal_sha256']
        check('a new proposal cannot take credit for an existing office', request(candidate_path,home_token,{'proposal':revised})[0] == 409)
        old = packet['proposal']['other_candidate_mandates_to_retain'][0]['id']
        assert passports.revoke(node,home,'author',old)['admitted']
        check('the issuing fold removes a revoked grant from the effective inventory',
              old not in [g['id'] for g in decision.prepare()['proposal']['other_candidate_mandates_to_retain']])
