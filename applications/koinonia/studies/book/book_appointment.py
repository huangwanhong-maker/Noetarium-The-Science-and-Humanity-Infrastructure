"""Prepare the principal's decision on an additional GPT book steward. Preparation is read-only.

    python applications/koinonia/studies/book/book_appointment.py
    python applications/koinonia/studies/book/book_appointment.py --packet data/cache/koinonia-book-offices/steward-decision.json

The principal separately chooses issuance and admission. Only the two explicit session commands start a real model turn.
"""

import argparse
import collections
from datetime import datetime, timezone
import http.client
import json
from pathlib import Path
import sys

import studypath  # noqa: E402,F401
import book_agents
from koinonia.book_roles import GPT_MODEL, GPT_STEWARD, appointed_under, appointment_proposal, candidate_mandate, mandate_id, overlapping_mandates, spent_candidate_grants
from koinonia.dispatch.client import Community

APP = Path(__file__).resolve().parents[2]  # applications/koinonia
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / 'api' / 'python'))
from science.communities import Session

NAME = 'codex-steward'
STORE = ROOT / 'data' / 'cache' / 'koinonia' / 'node' / 'communities'
NODE = 'http://127.0.0.1:9230/'


def replay(community, source=None):
    source = source or json.loads((STORE / community / 'hosted.json').read_bytes())
    session = Session(source['constitution'], [], source['record'], seals=source['seals'], journal=source['journal'])
    try:
        if session.opened.get('replays') is False or session.opened.get('refused'):
            raise ValueError(f'{community} does not replay as sealed.')
        source['candidate_status'] = {a['grant']['id']: session.mandate(GPT_STEWARD, mandate=a['grant']['id']).get('status')
                                      for a in source['record'] if a.get('grant',{}).get('holder') == GPT_STEWARD}
        return source, session.state()
    finally:
        session.close()


def local_passport():
    # This verifies the private prompt and passport still form one pair. Only public metadata leaves this function.
    return Community(NAME, ROOT / 'data' / 'cache' / 'koinonia-book-offices').passport


def prepare(approved=None):
    home, household = replay('author-household')
    host, state = replay('completion')
    p = local_passport()
    declaration = next((r for r in household.get('declared', []) if r['id'] == GPT_STEWARD), None)
    if not declaration or (declaration.get('kind'), declaration.get('provider'), declaration.get('controller')) != ('operative', 'openai', 'author'):
        raise ValueError('The household does not declare the proposed OpenAI operative under this principal.')
    if (p['holder']['id'], p['holder']['provider'], p['issuer']['community'], p['principal']['id']) != (GPT_STEWARD, 'openai', 'author-household', 'author'):
        raise ValueError('The local passport does not match the declared candidate, issuer and principal.')
    offices = sorted(s['party'] for s in state['positions'] if s['position'] == 'steward')
    principals = sorted(s['party'] for s in state['positions'] if s['position'] == 'principal')
    c = host['constitution']
    if 'author' not in principals or (c['boundary']['steward']['entry'].get('assigned by') != 'principal'
                                      or 'operative' not in c['positions']['steward']['held by']):
        raise ValueError('The current constitution and holders do not support this appointment procedure.')
    sources = {'author-household':home,'completion':host}
    for path in STORE.glob('*/hosted.json'):
        name = path.parent.name
        if name not in sources:
            source = json.loads(path.read_bytes())
            if any(a.get('grant',{}).get('holder') == GPT_STEWARD for a in source['record']):
                source, _ = replay(name,source)
            sources[name] = source
    grants = overlapping_mandates({name:s['record'] for name,s in sources.items()},
                                  lambda issuer, ident: sources[issuer]['candidate_status'][ident])
    amendments = [seal for a,seal in zip(host['record'],host['seals']) if a['kind']=='amend']
    args = (c,host['seals'][0],amendments,grants,offices,home['seals'][0],spent_candidate_grants(home['record'],grants))
    terms, digest = appointment_proposal(*args)
    for grant in grants:
        if grant['issuer'] == 'author-household' and grant['id'].startswith('book-steward-'):
            possible, candidate = appointment_proposal(*args, exclude=grant['id'])
            if grant['id'] == mandate_id(candidate) and (approved is None or approved == candidate):
                terms, digest = possible, candidate
                break
    intended = mandate_id(digest)
    issued_before = any(a['kind']=='mandate' and a.get('grant',{}).get('id') == intended for a in home['record'])
    entries = [(i,a) for i,a in enumerate(host['record'],1) if a['author'] == GPT_STEWARD]
    presentations = []
    for i, act in entries:
        if act['kind'] == 'present':
            document = act['fields']['passport']
            document = json.loads(document) if isinstance(document,str) else document
            if candidate_mandate(document) and document['mandate']['id'] == intended:
                presentations.append(i)
    deliveries = [item['deliveries'][-1] for item in state.get('work', []) if item.get('state') == 'delivered' and item.get('deliveries')]
    delivered = collections.Counter(d.get('provider') or 'unrecorded' for d in deliveries)
    declared = {p['id']:p for p in state['declared']}
    controllers = collections.Counter(declared.get(d.get('by'),{}).get('controller') or 'undeclared' for d in deliveries)
    return {'format':'koinonia.book-steward-proposal/1', 'prepared_utc':datetime.now(timezone.utc).isoformat(timespec='seconds'),
            'purpose':'Decision material for the principal. Preparation issues no credential, presents no passport and schedules no model.',
            'proposal_sha256':digest, 'proposal':terms,
            'evidence':{'replayed_completion_acts':len(host['record']), 'last_completion_seal':host['seals'][-1],
                        'proposed_grant_id':intended,'proposed_grant_already_issued':issued_before,
                        'proposed_grant_unrevoked': any(g['issuer'] == 'author-household' and g['id'] == intended for g in grants),
                        'holds_office_under_proposal': GPT_STEWARD in offices and appointed_under(host['record'], digest),
                        'household_founding_seal':home['seals'][0], 'steward_office_holders':offices, 'principal_office_holders':principals,
                        'founding_entry':c['boundary']['steward']['entry'], 'founding_holder_types':c['positions']['steward']['held by'],
                        'founding_section_rule': c['work']['kinds']['section'],
                        'founding_office_rules':[r for r in c['choice'] if r.get('who') == 'steward'],
                        'adopted_amendments':[r for r in state.get('proposals',[]) if r.get('status')=='adopted'],
                        'candidate_community_act_count':len(entries), 'candidate_presentation_acts':[i for i,a in entries if a['kind']=='present'],
                        'scoped_passport_presentation_acts':presentations,
                        'existing_passport':{'id':p['mandate']['id'], 'model_label':p['holder'].get('model'),
                                             'kinds':p['mandate']['kinds'], 'matches_proposed_scope':candidate_mandate(p)},
                        'delivered_sections_by_provider':dict(delivered),
                        'delivery_writers_by_declared_controller':dict(controllers)},
            'decision':{'authority':'author as completion principal', 'status':'prepared for a separate decision',
                        'effects':'The principal appoints one additional steward. The decision covers the new mandate and all recorded mandates listed for the same operative.',
                        'limits':'The new mandate permits nine act kinds under the community rules. The office belongs to the operative. Other listed mandates carry their own act kinds, quotas and terms. The retained contributor mandate can also authorize deposit, use and vote when the rules allow them.',
                        'later_changes':'A household can issue further mandates later. Recheck the inventory after a change to the candidate grants or community rules.',
                        'review':'The steward can check evidence and post review work. For these OpenAI deliveries the reviewer needs both a different provider and a different control origin. The fold checks the reviewer and the party answering for it against the delivery author. The existing Claude reviewer passports share the writers’ principal.',
                        'independent_office':'Binding answers to the current writers and acceptance of their deliveries require an independently controlled officeholder. The candidate shares the writers’ principal. Its appointment can advance checks and review postings.',
                        'overview':'The overview writer offers and an eligible office takes that offer. The proposed mandate has accept but does not grant take for an award.',
                        'if_deferred':'No action is required.'},
            'after_separate_approval':[
                {'by':'household principal', 'purpose':'Issue the narrowly scoped passport to the same declared operative.',
                 'command':f'python applications/koinonia/studies/book/book_appointment.py --issue-approved {digest}'},
                {'by':'actual OpenAI operative', 'purpose':'Present the newly issued passport and inspect its briefing in a dedicated first-party Codex session.',
                 'command':f'python applications/koinonia/studies/book/book_appointment.py --candidate-session {digest}',
                 'route':'POST /c/completion/present (empty MCP body; the local transport supplies its own passport)'},
                {'by':'completion principal', 'purpose':'Make the separate authenticated admission decision after verifying presentation.',
                 'command':f'python applications/koinonia/studies/book/book_appointment.py --appoint {digest}'},
                {'by':'appointed OpenAI steward', 'purpose':'One real subscribed Codex turn after the admission. The launcher checks the live briefing and uses the scoped identity.',
                 'command':f'python applications/koinonia/studies/book/book_appointment.py --steward-session {digest}'}]}


def local_post(path, body, token=None):
    conn = http.client.HTTPConnection('127.0.0.1',9230,timeout=60)
    try:
        headers = {'Content-Type':'application/json'}
        if token:
            headers['Authorization'] = 'Bearer ' + token
        conn.request('POST',path,body=json.dumps(body).encode(),headers=headers)
        r = conn.getresponse()
        status, value = r.status, json.loads(r.read())
        if status not in (200,201):
            raise ValueError(f'HTTP {status}: {value.get("refused") or value.get("error") or "request failed"}')
        return value
    finally:
        conn.close()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--packet', type=Path, help='Save the non-secret proposal to a new file.')
    mode.add_argument('--issue-approved', metavar='PROPOSAL_SHA256', help='Issue only the approved candidate mandate.')
    mode.add_argument('--appoint', metavar='PROPOSAL_SHA256', help='Submit the principal admission of the already-presented candidate.')
    mode.add_argument('--candidate-session', metavar='PROPOSAL_SHA256', help='Start one real candidate turn to present the approved passport.')
    mode.add_argument('--steward-session', metavar='PROPOSAL_SHA256', help='Start one real steward turn after the recorded appointment.')
    a = parser.parse_args(argv)
    approval = next((v for v in (a.issue_approved,a.appoint,a.candidate_session,a.steward_session) if v is not None),None)
    packet = prepare(approval)
    if approval is None:
        encoded = json.dumps(packet, ensure_ascii=False, indent=2) + '\n'
        if a.packet:
            a.packet.parent.mkdir(parents=True,exist_ok=True)
            with a.packet.open('x',encoding='utf-8') as f:
                f.write(encoded)
            print(a.packet)
        else:
            print(encoded, end='')
        return
    if approval != packet['proposal_sha256']:
        raise ValueError('The stated decision must match the current proposal SHA-256. Prepare it again if the founding or constitution changed.')
    if a.candidate_session or a.steward_session:
        from book_office import ROOT as OFFICE_RUNS, exclusive
        from koinonia.dispatch.office import launch
        stage = 'candidate' if a.candidate_session else 'steward'
        with exclusive(NAME):
            current = prepare(approval)
            if current['proposal_sha256'] != approval:
                raise ValueError('The approved proposal changed before the session could start.')
            launch(current,stage,OFFICE_RUNS)
            after = prepare(approval)['evidence']
            if stage == 'candidate' and not after['scoped_passport_presentation_acts']:
                raise ValueError('The candidate turn ended without a recorded presentation. Inspect the turn before retrying.')
            print(json.dumps({'stage':stage,'presentation_acts':after['scoped_passport_presentation_acts'],
                              'candidate_acts':after['candidate_community_act_count']}))
        return
    passport = local_passport()
    intended = mandate_id(packet['proposal_sha256'])
    if a.issue_approved is not None:
        if packet['evidence']['proposed_grant_already_issued'] and not packet['evidence']['proposed_grant_unrevoked']:
            raise ValueError('The approved mandate was revoked. Its one-time grant ID is spent.')
        if packet['evidence']['proposed_grant_already_issued'] and candidate_mandate(passport) and passport['mandate']['id'] == intended:
            print('The existing candidate passport already has the proposed scope. No issuance performed.')
            return
        if packet['evidence']['proposed_grant_already_issued']:
            raise ValueError('The proposed mandate already appears in the issuing record. Reconcile the original credential pair before any new decision.')
        agent = (NAME,GPT_STEWARD,'openai','steward candidate',GPT_MODEL)
        if book_agents.issue(NODE,'author-household',[agent],False,book_agents.settings(),again=True,candidate_grant=intended) != 1:
            raise ValueError('The household did not issue the candidate passport.')
        print('The candidate mandate is issued. The principal has yet to appoint the operative.')
    else:
        if not candidate_mandate(passport) or passport['mandate']['id'] != intended:
            raise ValueError('The proposed candidate mandate has not been issued.')
        token = local_post('/api/node/principal',{'home':'completion','person':'author'})['credential']
        result = local_post('/c/completion/steward-appointments',{'proposal':packet['proposal_sha256']},token)
        print(json.dumps({k:v for k,v in result.items() if k in ('admitted','already_holds_office','operative','seal','episode')}))


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, KeyError) as exc:
        raise SystemExit(str(exc))
