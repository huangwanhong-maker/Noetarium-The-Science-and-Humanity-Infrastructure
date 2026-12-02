"""The founding steward and the terms of the proposed additional book steward."""

import hashlib
import json

STEWARD = {"id": "author/claude-code", "provider": "anthropic", "model": "claude-opus-5-5", "agent": "Claude Code"}
STEWARD_KINDS = ["present", "request", "accept", "release", "admit", "answer", "propose", "vote", "deposit", "modify", "report", "recognise",
                 "attest", "consult", "use", "say"]

GPT_STEWARD = 'author/codex-steward'
GPT_MODEL = 'gpt-6.2-sol'
BOOK_STEWARD_KINDS = ['present', 'consult', 'answer', 'attest', 'request', 'accept', 'release', 'report', 'say']
BOOK_STEWARD_TERM = {'from': 0, 'to': 100000}


def candidate_mandate(passport):
    holder, grant = passport.get('holder', {}), passport.get('mandate', {})
    return (holder.get('id') == GPT_STEWARD and holder.get('kind') == 'operative' and holder.get('controller') == 'author'
            and holder.get('provider') == 'openai' and holder.get('model') == GPT_MODEL and grant.get('holder') == GPT_STEWARD
            and passport.get('issuer', {}).get('community') == 'author-household' and grant.get('principal') == 'author'
            and passport.get('principal', {}).get('id') == 'author' and set(grant.get('kinds', [])) == set(BOOK_STEWARD_KINDS)
            and grant.get('matters') == ['the book'] and grant.get('communities') == ['completion']
            and grant.get('turns') == BOOK_STEWARD_TERM and not grant.get('since') and not grant.get('until')
            and not grant.get('delegable') and not grant.get('reserves')
            and not grant.get('parent') and not grant.get('allowance') and not grant.get('slice'))


def mandate_id(proposal):
    return 'book-steward-' + proposal


def appointed_under(record, proposal):
    for act in reversed(record):
        fields = act.get('fields', {})
        if act['kind'] in ('admit', 'assign') and fields.get('whom') == GPT_STEWARD and fields.get('position') == 'steward':
            return act['author'] == 'author' and fields.get('proposal') == proposal and fields.get('candidate mandate') == mandate_id(proposal)
    return False


def overlapping_mandates(records, status):
    """Inventory potentially usable grants. The issuing community's fold supplies the status of the whole chain."""
    inventory = []
    issued = set()
    for issuer, acts in records.items():
        grants = {a['grant']['id']: a['grant'] for a in acts if a['kind'] == 'mandate' and a.get('grant')}
        for ident, grant in grants.items():
            if grant.get('holder') != GPT_STEWARD:
                continue
            issued.add((issuer, ident))
            if grant.get('communities') and 'completion' not in grant['communities']:
                continue
            verdict = status(issuer, ident)
            if verdict == 'revoked':
                continue
            if verdict != 'standing':
                raise ValueError('An existing candidate mandate has no verifiable standing at its issuer.')
            inventory.append({'issuer':issuer, **{k:grant[k] for k in ('id','principal','kinds','matters','communities','parent',
                              'from','to','since','until','slice','allowance','delegable','reserves') if k in grant}})
    for act in records['completion']:
        if act['kind'] == 'present':
            raw = act['fields']['passport']
            p = json.loads(raw) if isinstance(raw,str) else raw
            if p['holder']['id'] == GPT_STEWARD and (p['issuer']['community'],p['mandate']['id']) not in issued:
                raise ValueError('A presented candidate passport has no verifiable issuing record on this node.')
    return sorted(inventory,key=lambda grant:(grant['issuer'],grant['id']))


def spent_candidate_grants(home_record, inventory):
    standing = {g['id'] for g in inventory if g['issuer'] == 'author-household'}
    return sorted(a['grant']['id'] for a in home_record if a['kind'] == 'mandate' and a.get('grant',{}).get('holder') == GPT_STEWARD
                  and a['grant']['id'].startswith('book-steward-') and a['grant']['id'] not in standing)


def appointment_proposal(constitution, founding_seal, amendments, inventory, incumbents, issuer_founding, spent=(), exclude=None):
    def digest(value):
        canonical = json.dumps(value, sort_keys=True, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
        return hashlib.sha256(canonical).hexdigest()

    terms = {'community': 'completion', 'principal': 'author', 'office': 'steward', 'operative': GPT_STEWARD,
             'issuer': 'author-household', 'provider': 'openai', 'model': GPT_MODEL, 'proposed_reasoning_effort': 'medium',
             'proposed_service_tier': 'default', 'kinds': sorted(BOOK_STEWARD_KINDS),
             'matters': ['the book'], 'communities': ['completion'], 'action': 'admit an additional steward',
             'turns': BOOK_STEWARD_TERM, 'delegable': False, 'allowance': {}, 'slice': {},
             'issuer_founding_seal': issuer_founding,
             'existing_offices': sorted(p for p in incumbents if p != GPT_STEWARD), 'review_rule': 'another provider than the writer',
             'other_candidate_mandates_to_retain': [g for g in inventory if (g['issuer'],g['id']) != ('author-household',exclude)],
             'founding_seal': founding_seal, 'constitution_sha256': digest(constitution), 'amendment_seals': amendments}
    if spent:
        terms['previously_spent_candidate_grant_ids'] = sorted(spent)
    return terms, digest(terms)
