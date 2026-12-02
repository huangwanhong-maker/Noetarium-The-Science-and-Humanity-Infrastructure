// A live reading keeps the observer's filters, current page and open participant record.
const mounted = new WeakMap();
const pageSize = 10;
const integer = new Intl.NumberFormat();
const count = n => Number.isFinite(n) ? integer.format(n) : '—';
const title = value => String(value || '').replaceAll('_', ' ').replace(/^./, c => c.toUpperCase());
const providerName = key => ({ openai: 'OpenAI', anthropic: 'Anthropic' })[key] || title(key);
function participantProvider(agent) {
  if (agent.provider) return providerName(agent.provider);
  if (agent.model?.startsWith('gpt-')) return 'OpenAI';
  if (agent.model?.startsWith('claude-')) return 'Anthropic';
  return 'Unreported';
}
const homeName = key => ({
  'energy-delta-polity': 'Coastal Delta City Polity',
  'energy-coal-cooperative': 'Former Coal Region Energy Cooperative',
  'energy-grid-guild': 'Guild of Grid Engineers and Analysts',
  'energy-island-commons': 'Commons of Island Communities',
  'energy-residents-forum': 'Forum of Residents of Informal Settlements',
  'energy-climate-conference': 'Energy and Climate Conference',
})[key] || key;
const trialName = id => title(String(id || '').replace(/-(\d+)$/, ' · $1').replaceAll('-', ' '));
const phases = [
  null,
  ['Home Declarations', 'The five homes are deciding how to read their values, protect claims and handle exit. Manuscript work opens in phase 4.'],
  ['Evidence and Values', 'Each home is assessing the evidence permitted for its study arm. These readings precede the manuscript.'],
  ['Assessment of Predictions', 'The homes are deciding how to proceed from the frozen predictions and available evidence. Drafting awaits the phase 4 release.'],
  ['Charter and Manuscript', 'The participants can charter their conference, draft provisions and seek peer review. Publication follows the council’s decisions.'],
  ['Council Decisions', 'The conference is recording its final decisions on the reviewed provisions. The volume is assembled after all trial outcomes are recorded.'],
];
function phaseLabel(key) {
  return ({ closed: 'Closed', withheld: 'Closed without publication', unverified: 'Unverified' })[key] || 'Phase ' + key;
}
function awaitingConference(trial) {
  return trial.study?.status === 'active' && trial.study.phase === 4 &&
    trial.faults === 0 && trial.missing === 0 && trial.registered === 5 &&
    trial.communities?.length === 5 && trial.communities.every(community =>
      community.status === 'verified' && community.id !== 'energy-climate-conference');
}
const turnState = agent => title(agent.lastTurn) || (agent.acts ? 'No turn receipt' : 'No turn recorded');
const timeFormat = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium', timeStyle: 'short', timeZone: 'Asia/Tokyo' });
const viewerTime = new Intl.DateTimeFormat(undefined, {
  year: 'numeric', month: 'short', day: 'numeric', hour: 'numeric', minute: '2-digit', timeZoneName: 'short',
});
function time(value) {
  const date = new Date(value);
  return value && Number.isFinite(date.getTime()) ? timeFormat.format(date) + ' JST' : '';
}
function el(tag, text, cls) {
  const node = document.createElement(tag);
  if (text != null) node.textContent = text;
  if (cls) node.className = cls;
  return node;
}
function link(label, href) {
  const a = el('a', label, 'bv-evidence');
  a.href = href;
  a.target = '_blank';
  a.rel = 'noopener noreferrer';
  return a;
}
function button(label, onClick, cls = 'bv-button') {
  const b = el('button', label, cls);
  b.type = 'button';
  b.addEventListener('click', onClick);
  return b;
}
function block(heading) {
  const section = el('section', null, 'bv-block');
  section.append(el('h2', heading, 'bv-heading'));
  return section;
}
function facts(pairs, cls = 'bv-facts') {
  const list = el('dl', null, cls);
  for (const [label, value] of pairs) {
    const entry = el('div');
    entry.append(el('dt', label), el('dd', value));
    list.append(entry);
  }
  return list;
}
function table(headers, rows, label) {
  const t = el('table', null, 'bv-table');
  t.setAttribute('aria-label', label);
  const heading = t.createTHead().insertRow();
  headers.forEach(h => {
    const th = el('th', h);
    th.scope = 'col';
    heading.append(th);
  });
  const body = t.createTBody();
  for (const cells of rows) {
    const tr = body.insertRow();
    cells.forEach((value, i) => {
      const td = tr.insertCell();
      td.dataset.label = headers[i];
      td.append(value == null ? '—' : value);
    });
  }
  return t;
}
function options(select, entries, prompt) {
  const key = JSON.stringify([entries, prompt]);
  if (select.dataset.options === key) return;
  const current = select.value;
  select.replaceChildren();
  if (prompt) select.add(new Option(prompt, ''));
  entries.forEach(([value, label]) => select.add(new Option(label, value)));
  if (Array.from(select.options).some(o => o.value === current)) select.value = current;
  select.dataset.options = key;
}
function field(parent, label, control) {
  const wrapper = el('label', null, 'bv-field');
  wrapper.append(el('span', label), control);
  parent.append(wrapper);
  return control;
}
function participation(data, energy) {
  const section = block('Participation');
  const turns = data.turns || {};
  const c = data.counts || {};
  const metrics = energy
    ? [['Assigned participants', data.roster], ['Completed turns', turns.completed || 0], ['Awaiting turn results', turns.submitted || 0], ['Verified acts', data.acts]]
    : [['Assigned participants', c.total], ['Running sessions', c.running], ['Waiting sessions', c.waiting], ['Passports presented', c.presented]];
  section.append(facts(metrics.map(([k, v]) => [k, count(v)]), 'bv-metrics'));
  if (energy) {
    const rows = Object.entries(data.providers || {}).map(([id, p]) => [
      providerName(id), count(p.roster), count(p.completed), count(p.registeredActors),
    ]);
    if (rows.length) section.append(table(['Provider', 'Assigned', 'Completed turns', 'People with acts'], rows, 'Participation by provider'));
    const notices = [];
    const missing = (data.trials || []).reduce((n, t) => n + (t.missing || 0), 0);
    if (missing) notices.push(count(missing) + ' missing community records');
    if (data.faults) notices.push(count(data.faults) + ' verification faults');
    if (turns['needs reconciliation']) notices.push(count(turns['needs reconciliation']) + ' unresolved submissions');
    if (turns['preflight failed']) notices.push(count(turns['preflight failed']) + ' preflight failures');
    if (turns['subscription refused']) {
      const refusals = turns['subscription refused'];
      notices.push(count(refusals) + (refusals === 1 ? ' turn refused by the subscription' : ' turns refused by the subscription'));
    }
    section.append(el('p', count(data.actors) + ' participants have acts in the verified community records. A submitted turn awaits a provider result.', 'bv-note'));
    if (notices.length) section.append(el('p', notices.join(' · '), 'bv-warning'));
    const dispatcher = data.dispatcher;
    if (dispatcher) {
      section.append(el('h3', 'Community Dispatcher'));
      if (data.bookAvailable) section.append(link('Read the published climate book ↗', 'http://127.0.0.1:9430/book.pdf'));
      else if (data.bookAvailable === false) {
        const pending = (data.trials || []).filter(awaitingConference).length;
        const idle = dispatcher.fresh && dispatcher.state?.startsWith('No eligible') && data.faults === 0;
        const status = idle && pending
          ? 'Provision drafting awaits a conference charter in ' + count(pending) + (pending === 1 ? ' trial.' : ' trials.')
          : 'Awaiting a verified edition.';
        section.append(el('p', 'Publication status · ' + status, 'bv-note'));
      }
      const waiting = dispatcher.state === 'waiting for subscription capacity';
      const stated = dispatcher.fresh ? title(dispatcher.state) :
        (waiting ? 'Dispatcher heartbeat delayed. Last reported state · Waiting for subscription capacity' : 'Dispatcher heartbeat delayed');
      section.append(el('p', stated +
        '. Last check ' + time(dispatcher.observed) + '.', dispatcher.fresh ? 'bv-note' : 'bv-warning'));
      if (waiting && dispatcher.subscription?.nextCheck) {
        const date = new Date(dispatcher.subscription.nextCheck);
        if (Number.isFinite(date.getTime())) {
          const item = el('p', null, 'bv-note');
          const label = date.getTime() < Date.now() ? 'Scheduled capacity check' : 'Next capacity check';
          const instant = el('time', viewerTime.format(date));
          instant.dateTime = date.toISOString();
          item.append(label + ' · ', instant);
          section.append(item);
        }
      }
      section.append(facts([['People with verified acts', count(data.actors)],
        ['Started turns without a terminal receipt', count(data.providerLifecycle?.started || 0)],
        ['Ended turns awaiting community reconciliation', count(data.providerLifecycle?.ended || 0)],
        ['Unverified turn states', count(data.providerLifecycle?.unverified || 0)]]));
      const charterRound = dispatcher.charterOriginRound;
      if (charterRound) {
        section.append(el('h3', 'Optional Charter Round'));
        section.append(facts([
          ['Members eligible for an invitation', count(charterRound.eligibleNow)],
          ['Completed invitation turns', count(charterRound.completedOpportunities)],
          ['Trials in the chartering phase', count(charterRound.phaseFourTrials)],
        ]));
        if (charterRound.verifiedTrials < 8) {
          section.append(el('p', count(charterRound.verifiedTrials) + ' of 8 trials verified at the last check.', 'bv-warning'));
        }
      }
      const petitions = dispatcher.householdPetitions;
      if (petitions) {
        section.append(el('h3', 'Household Petitions'));
        const labels = {
          awaitingIssuance: 'Awaiting household issuance', awaitingHandoff: 'Issued, awaiting holder handoff',
          awaitingPresentation: 'Issued, awaiting presentation', receivingOfficeBlocked: 'Waiting for the receiving office',
          presented: 'Presented', unverified: 'Verification unavailable',
        };
        const rows = [];
        for (const [trial, reading] of Object.entries(petitions.trials)) {
          for (const item of reading.petitions) {
            if (item.state === 'presented') continue;
            const state = labels[item.state] + (item.handoff === 'unverified' ? '. Private handoff unverified' : '');
            rows.push([title(trial), title(item.home.replace(/^energy-/, '')), item.agent + ' · act ' + item.act, state]);
          }
          if (reading.coverage === 'unavailable') rows.push([title(trial), '—', '—', 'Trial records unavailable']);
        }
        let total = 'Outstanding total unavailable';
        if (petitions.outstanding !== null) total = count(petitions.outstanding) + ' outstanding';
        else if (petitions.verifiedOutstanding > 0) total = 'At least ' + count(petitions.verifiedOutstanding) + ' outstanding';
        section.append(el('p', total + ' · ' + count(petitions.issued) + ' issued among the observed petitions.', 'bv-note'));
        if (rows.length) section.append(table(['Trial', 'Home', 'Petitioner', 'Status'], rows, 'Open household petition records'));
      }
    }
    const watch = data.overnight;
    if (watch) {
      section.append(el('h3', 'Unattended Monitoring'));
      const last = 'Last check ' + time(watch.observed) + '.';
      section.append(el('p', (watch.fresh ? watch.state + '. ' : 'Monitor update delayed. ') + last, watch.fresh ? 'bv-note' : 'bv-warning'));
      if (watch.fresh && watch.state !== 'Observation incomplete') {
        if (watch.completion === 'unfinished: no conference founded') section.append(el('p', 'The book is unfinished. None of the eight trials has founded its conference.', 'bv-note'));
        else if (Number.isInteger(watch.conferencesObserved)) section.append(el('p', count(watch.conferencesObserved) + ' trial conferences observed. Book closure awaits verification.', 'bv-note'));
        section.append(facts([['Pending OpenAI invitations', count(watch.pendingInvitations?.openai)],
          ['Pending Claude invitations', count(watch.pendingInvitations?.anthropic)],
          ['Recoverable presentations', count(watch.recoverablePresentations)]]));
      }
    }
  } else {
    const info = [];
    const providers = new Map();
    for (const a of data.agents || []) {
      const name = participantProvider(a);
      providers.set(name, (providers.get(name) || 0) + 1);
    }
    if (providers.size) section.append(table(['Model provider', 'Assigned participants'],
      Array.from(providers, ([p, n]) => [p, count(n)]), 'Assignments by model provider'));
    if (Number.isFinite(c.delivered)) info.push(count(c.delivered) + ' participants have delivered work.');
    if (c.unownedWaits) info.push(count(c.unownedWaits) + ' saved waits have no waiting session.');
    if (info.length) section.append(el('p', info.join(' '), 'bv-note'));
  }
  return section;
}

function workBoard(progress) {
  const section = block('Completion Work');
  if (progress?.states) {
    const groups = el('div', null, 'bv-work-groups');
    for (const [key, label, empty] of [['section', 'Sections', 'No sections posted.'], ['review', 'Review items', 'No review items posted.'], ['overview', 'Overview', 'No overview posted.']]) {
      const group = el('div', null, 'bv-work-group');
      const entries = Object.entries(progress.states[key] || {});
      group.append(el('h3', label), el('strong', count(entries.reduce((n, [, v]) => n + v, 0)), 'bv-total'));
      if (entries.length) group.append(facts(entries.map(([k, v]) => [title(k), count(v)]), 'bv-work-states'));
      else group.append(el('p', empty, 'bv-note'));
      groups.append(group);
    }
    section.append(groups);
  }
  const notes = [];
  if (progress?.status === 'delayed') notes.push('The last board refresh was delayed.');
  if (!progress?.states) notes.push('Section and review counts are currently unavailable.');
  if (Number.isFinite(progress?.sectionsPendingCheck)) {
    notes.push(count(progress.sectionsPendingCheck) + (progress.sectionsPendingCheck === 1 ? ' section awaits' : ' sections await') + ' a steward check.');
  }
  if (progress?.asOf) notes.push('Board read ' + time(progress.asOf) + '.');
  if (notes.length) section.append(el('p', notes.join(' '), 'bv-note'));
  section.append(link('Read the community work board ↗', '/c/completion/work'));
  return section;
}

function makeTrials() {
  const section = block('Trial Records');
  const distribution = el('p', null, 'bv-note');
  section.append(distribution);
  const picker = field(section, 'Trial', el('select'));
  const body = el('div', null, 'bv-trial');
  section.append(body);
  let trials = [];
  function update() {
    const t = trials.find(row => row.id === picker.value);
    if (!t) {
      body.replaceChildren(el('p', 'No trial record is available.', 'bv-note'));
      return;
    }
    const summary = [count(t.people?.length) + ' assigned', count(t.registered) + ' founded communities', count(t.acts) + ' verified acts'];
    const parts = [el('p', summary.join(' · '), 'bv-note')];
    if (t.study) {
      const {status, phase} = t.study;
      const milestone = phases[phase];
      const heading = status === 'active' && milestone ? 'Phase ' + phase + ' · ' + milestone[0] : phaseLabel(status);
      const reason = status === 'withheld' ? 'The trial recorded a sealed decision to withhold its contribution.' :
        status === 'closed' ? 'The council’s final closure is recorded. The publication link appears when the edition is verified.' :
        awaitingConference(t) ? 'The five homes have yet to form their conference. A charter author can ask the homes to consider nominations. Provision drafting follows conference formation.' :
        milestone ? milestone[1] : 'A registered release for this trial could not be verified.';
      parts.push(el('h3', heading), el('p', reason, 'bv-note'));
      const verified = (t.communities || []).filter(c => c.status === 'verified').length;
      if (verified) parts.push(el('p', count(t.proposals) + ' proposal acts and ' + count(t.votes) +
        ' vote acts across ' + count(verified) + ' verified community records.', 'bv-note'));
    }
    if (Array.isArray(t.communities)) {
      parts.push(table(['Community', 'People with acts', 'Verified acts', 'Record'], t.communities.map(c => [
        homeName(c.id), count(c.actors), count(c.acts), c.firstJournalFault
          ? 'Acts verified. Journal fault at entry ' + count(c.firstJournalFault) : title(c.status),
      ]), 'Community records in ' + trialName(t.id)));
    } else {
      parts.push(el('p', 'Community-level counts are unavailable for this reading.', 'bv-note'));
    }
    if (Number.isInteger(t.port) && t.port >= 9431 && t.port <= 9438)
      parts.push(link('Read the trial registry ↗', 'http://127.0.0.1:' + t.port + '/c/platform-league/holdings/registry?content=1'));
    const registryFocused = body.querySelector('.bv-evidence') === document.activeElement;
    body.replaceChildren(...parts);
    if (registryFocused) (body.querySelector('.bv-evidence') || picker).focus({ preventScroll: true });
  }
  picker.addEventListener('change', update);
  return { section, read(data) {
    trials = data.trials || [];
    distribution.textContent = Object.entries(data.phaseCounts || {}).map(([key, total]) =>
      phaseLabel(key) + ' · ' + count(total) + (total === 1 ? ' trial' : ' trials')).join('   /   ');
    distribution.hidden = !distribution.textContent;
    options(picker, trials.map(t => [t.id, trialName(t.id)]));
    update();
  } };
}

function recordDialog(energy, agent, data) {
  const parts = [el('p', [agent.model, agent.effort, title(agent.role)].filter(Boolean).join(' · '), 'bv-note')];
  if (energy) {
    parts.push(facts([['Provider', providerName(agent.provider)], ['Community', homeName(agent.home)], ['Trial', trialName(agent.trial)],
      ['Latest turn', turnState(agent)], ['Verified acts', count(agent.acts)], ...Object.entries(agent.turns || {}).map(([s, n]) => [title(s) + ' turns', count(n)])]));
    const acts = (data.recentActs || []).filter(act => act.agent === agent.id);
    if (agent.latestAct && !acts.some(act => act.trial === agent.latestAct.trial && act.community === agent.latestAct.community && act.n === agent.latestAct.n)) {
      acts.unshift(agent.latestAct);
    }
    parts.push(el('h3', 'Recent Verified Acts'));
    if (acts.length) {
      const list = el('ul', null, 'bv-acts');
      for (const a of acts) list.append(el('li', ['#' + a.n, title(a.kind), homeName(a.community), time(a.when)].filter(Boolean).join(' · ')));
      parts.push(list);
    } else {
      parts.push(el('p', 'This participant has no entries in the current recent feed.', 'bv-note'));
    }
  } else {
    parts.push(facts([['Session', agent.runtime], ['Community stage', agent.stage], ['Section', agent.item || 'Unassigned'], ['Recorded acts', count(agent.actCount)]]));
    const wait = agent.waitCondition;
    if (wait?.until) parts.push(el('h3', agent.unownedWait ? 'Saved Wait Without a Session' : 'Saved Wait'), el('p', [title(wait.until), wait.item].filter(Boolean).join(' · ')));
    if (agent.report) parts.push(el('h3', 'Participant Report'), el('p', agent.report));
    const req = agent.lastRequest;
    if (req) parts.push(el('h3', 'Latest Node Request'), el('p', [req.path, 'HTTP ' + (req.status ?? 'pending'), time(req.at)].filter(Boolean).join(' · ')));
    const list = el('ul', null, 'bv-acts');
    for (const a of agent.acts || []) list.append(el('li', ['#' + a.n, a.kind, a.item, time(a.at)].filter(Boolean).join(' · ')));
    parts.push(el('h3', 'Recent Recorded Acts'), list.children.length ? list : el('p', 'No recorded acts.', 'bv-note'));
  }
  return parts;
}

function makeDirectory(energy) {
  const section = block('Participant Directory');
  const filters = el('div', null, 'bv-filters');
  const search = field(filters, 'Search', el('input'));
  search.type = 'search';
  search.placeholder = energy ? 'Participant or community' : 'Participant or section';
  const selectors = {};
  const values = energy
    ? { provider: [a => providerName(a.provider), 'Provider'], trial: [a => trialName(a.trial), 'Trial'], role: [a => title(a.role), 'Role'], turn: [turnState, 'Latest turn'] }
    : { role: [a => title(a.role), 'Role'], runtime: [a => a.runtime, 'Session'], stage: [a => a.stage, 'Community stage'], action: [a => a.acts?.[0]?.kind || 'No recorded act', 'Latest act'] };
  for (const [key, [, label]] of Object.entries(values)) selectors[key] = field(filters, label, el('select'));
  const leaders = el('input');
  leaders.type = 'checkbox';
  if (energy) {
    const toggle = el('label', null, 'bv-toggle');
    toggle.append(leaders, 'Astra Ultra conveners');
    filters.append(toggle);
  }
  const records = el('div', null, 'bv-records');
  const nav = el('div', null, 'bv-pager');
  const caption = el('span', null, 'bv-note');
  const back = button('Previous', () => { page--; draw(); });
  const next = button('Next', () => { page++; draw(); });
  nav.append(caption, back, next);
  const dialog = el('dialog', null, 'bv-dialog');
  const dialogHead = el('header');
  const dialogTitle = el('h2');
  dialogTitle.id = 'bv-participant-' + (energy ? 'energy' : 'sdg');
  dialog.setAttribute('aria-labelledby', dialogTitle.id);
  const detail = el('div');
  const close = button('Close', () => dialog.close());
  dialogHead.append(dialogTitle, close);
  dialog.append(dialogHead, detail);
  section.append(filters, records, nav, dialog);
  let page = 0, selected = '', data;
  function agentButton(id) {
    return Array.from(records.querySelectorAll('[data-agent]')).find(b => b.dataset.agent === id);
  }
  function show(agent) {
    selected = agent.id;
    dialogTitle.textContent = agent.id;
    detail.replaceChildren(...recordDialog(energy, agent, data));
  }
  dialog.addEventListener('close', () => {
    if (section.isConnected) (agentButton(selected) || search).focus({ preventScroll: true });
    selected = '';
  });
  function draw() {
    if (!data) return;
    const query = search.value.trim().toLowerCase();
    const agents = data.agents || [];
    const matching = agents.filter(a => {
      if (energy && leaders.checked && !a.leader) return false;
      if (Object.entries(values).some(([key, [value]]) => selectors[key].value && value(a) !== selectors[key].value)) return false;
      return !query || [a.id, a.home, homeName(a.home), a.item, a.waitCondition?.item, a.model].filter(Boolean).join(' ').toLowerCase().includes(query);
    });
    page = Math.min(Math.max(0, page), Math.max(0, Math.ceil(matching.length / pageSize) - 1));
    const start = page * pageSize;
    const shown = matching.slice(start, start + pageSize);
    const focusId = document.activeElement?.dataset.agent;
    const rows = shown.map(a => {
      const name = button(a.id, () => { show(a); dialog.showModal(); }, 'bv-identity');
      name.dataset.agent = a.id;
      return energy ? [name, providerName(a.provider), title(a.role), trialName(a.trial), turnState(a), count(a.acts)] :
        [name, title(a.role), a.runtime, a.stage, a.item || '—', count(a.actCount)];
    });
    const headers = energy ? ['Participant', 'Provider', 'Role', 'Trial', 'Latest turn', 'Acts'] : ['Participant', 'Role', 'Session', 'Stage', 'Section', 'Acts'];
    records.replaceChildren(rows.length ? table(headers, rows, 'Participants') : el('p', 'No participants match these filters.', 'bv-empty'));
    if (focusId) (agentButton(focusId) || search).focus({ preventScroll: true });
    caption.textContent = (shown.length ? count(start + 1) + '–' + count(start + shown.length) + ' of ' : '') + count(matching.length) + ' participants';
    back.disabled = page === 0;
    next.disabled = start + pageSize >= matching.length;
    if (dialog.open) {
      const agent = agents.find(a => a.id === selected);
      if (agent) show(agent);
      else dialog.close();
    }
  }
  filters.addEventListener('change', () => { page = 0; draw(); });
  search.addEventListener('input', () => { page = 0; draw(); });
  return { section, read(newData) {
    data = newData;
    for (const [key, [value]] of Object.entries(values)) {
      const choices = [...new Set((data.agents || []).map(value).filter(Boolean))].sort();
      options(selectors[key], choices.map(v => [v, v]), 'All');
    }
    draw();
  } };
}

export function renderBookDetail(container, book, data) {
  const energy = book === 'energy';
  let state = mounted.get(container);
  if (!data) {
    mounted.delete(container);
    container.replaceChildren(el('p', 'The book record is currently unavailable.', 'bv-empty'));
    return;
  }
  if (state?.book !== book || !container.contains(state?.root || null)) {
    const root = el('div', null, 'bv');
    const summary = el('div');
    const trials = energy ? makeTrials() : null;
    const board = trials?.section || el('div');
    const directory = makeDirectory(energy);
    root.append(summary, board, directory.section);
    container.replaceChildren(root);
    state = { book, root, summary, trials, board, directory };
    mounted.set(container, state);
  }
  state.summary.replaceChildren(participation(data, energy));
  if (state.trials) state.trials.read(data);
  else {
    const evidenceFocused = state.board.querySelector('.bv-evidence') === document.activeElement;
    state.board.replaceChildren(workBoard(data.bookProgress));
    if (evidenceFocused) state.board.querySelector('.bv-evidence').focus({ preventScroll: true });
  }
  state.directory.read(data);
}
