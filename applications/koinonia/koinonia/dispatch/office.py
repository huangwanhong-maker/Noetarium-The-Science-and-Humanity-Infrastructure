"""One explicitly requested GPT turn under the candidate's own signed mandate."""

import asyncio
import json
from pathlib import Path
import tempfile

from ..book_roles import GPT_MODEL, GPT_STEWARD, candidate_mandate
from .client import BASE, Community, gateway_path
from .host import Cohort
from .transport import DYNAMIC_TOOLS, result


NAME = 'codex-steward'


def ready(packet, passport, stage):
    evidence = packet['evidence']
    if (not evidence['proposed_grant_unrevoked'] or not candidate_mandate(passport) or
            passport['mandate']['id'] != evidence['proposed_grant_id']):
        raise ValueError('Issue and reconcile the approved candidate mandate before a model session.')
    if stage == 'candidate':
        if evidence['scoped_passport_presentation_acts'] or GPT_STEWARD in evidence['steward_office_holders']:
            raise ValueError('The candidate already presented the scoped passport or holds the office.')
    elif stage == 'steward':
        if not evidence['scoped_passport_presentation_acts'] or not evidence['holds_office_under_proposal']:
            raise ValueError('The steward session requires the recorded presentation and principal admission under this decision.')
    else:
        raise ValueError('Unknown book office session.')


class OfficeHost(Cohort):
    def __init__(self, directory, stage, before_turn=None):
        super().__init__(directory)
        self.stage = stage
        self.before_turn = before_turn
        self.finished = asyncio.Event()
        self.state[NAME] = {**self.people[NAME], 'state':'starting'}

    async def request(self, method, params):
        if method == 'turn/start' and self.before_turn:
            self.before_turn(self.directory)
        return await super().request(method, params)

    async def handle(self, message):
        params = message.get('params', {})
        if message['method'] == 'item/tool/call' and self.ids.get(params.get('threadId')) == NAME:
            if self.stage == 'candidate' and params.get('tool') == 'community_act':
                arguments = params.get('arguments') or {}
                try:
                    path, _ = gateway_path('POST', arguments.get('path'))
                except (TypeError, ValueError):
                    path = ''
                if path != BASE + '/present' or arguments.get('body'):
                    self.send({'id':message['id'], 'result':result({'error':'The candidate may only present its own passport.'},False)})
                    return
        await super().handle(message)
        if message['method'] == 'turn/completed' and self.ids.get(params.get('threadId')) == NAME:
            self.finished.set()

    async def run_once(self):
        reader = None
        try:
            reader = await self.boot()
            account = await self.request('account/read', {'refreshToken':False})
            if (account.get('account') or {}).get('type') != 'chatgpt':
                raise ValueError('The local first-party Codex subscription is unavailable.')
            instructions = ('You act only under your issued book passport. Your community tools supply your credential. '
                            'For pending requests collect the receipt. Never resend an uncertain act. ')
            if self.stage == 'candidate':
                instructions += ('Present your own passport at /c/completion/present with an empty body; read your briefing. '
                                 'End the turn after the presentation and state its outcome. The principal decides your office separately.')
            else:
                instructions += ('Read your authenticated briefing and the community record. Carry out the steward duties '
                                 'within your mandate. Answer outstanding questions using recorded sources, check evidence under '
                                 'the section standard, and post the review work the rules require. Preserve all writer attribution '
                                 'and independent provider review. Follow the work and answer routes shown in your briefing. '
                                 'For returns, overview awards, assembly decisions and acceptance, use only the powers and '
                                 'independent control your current mandate permits. Report your admitted acts and remaining work, then end the turn.')
            await self.start(NAME, instructions=instructions, tools=[t for t in DYNAMIC_TOOLS if t['name'] != 'wait_for_community'],
                             service_tier='default')
            if self.state[NAME]['state'] != 'launch-failed':
                ended = asyncio.create_task(self.finished.wait())
                try:
                    await asyncio.wait({reader,ended}, return_when=asyncio.FIRST_COMPLETED)
                finally:
                    ended.cancel()
            if self.state[NAME]['state'] != 'completed':
                raise ValueError('The office turn did not complete. Inspect its local status and the chronicle before retrying.')
        finally:
            self.snapshot()
            await self.io.close()
            if hasattr(self,'proc') and self.proc.returncode is None:
                self.proc.stdin.close()
                await self.proc.wait()
            if reader is not None:
                await reader
            self.events.close()


def launch(packet, stage, output, *, before_turn=None):
    """Requires a revalidated proposal, selects one subscription turn, and keeps its receipts locally."""
    output = Path(output)
    private = Community(NAME, output)
    ready(packet,private.passport,stage)
    if stage == 'steward':
        path = BASE + '/briefing'
        status, _, brief = private.request('GET',path,path,None)
        who = brief.get('you',{})
        grant = who.get('mandate',{})
        if (status != 200 or who.get('party') != GPT_STEWARD or who.get('model') != GPT_MODEL or who.get('provider') != 'openai'
                or who.get('answers for you') != 'author' or grant.get('status') != 'standing'
                or grant.get('id') != private.passport['mandate']['id']
                or not any(p['position'] == 'steward' for p in brief.get('positions',[]))):
            raise ValueError('The live briefing did not confirm the operative, standing mandate and steward office.')
    directory = Path(tempfile.mkdtemp(prefix=stage+'-session-',dir=output))
    roster = [{'agent':NAME, 'model':GPT_MODEL, 'effort':'medium'}]
    (directory/'roster.json').write_text(json.dumps(roster),encoding='utf-8')
    print(directory, flush=True)
    asyncio.run(OfficeHost(directory,stage,before_turn).run_once())
