// Exercise the unified observatory against the two running read-only monitors.
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { tmpdir } from 'node:os';
import { mkdirSync } from 'node:fs';
import { open } from './cdp.mjs';

const url = 'http://127.0.0.1:9230/';
const out = process.argv[2] || join(tmpdir(), 'koinonia-observatory');
mkdirSync(out, { recursive: true });
const page = await open(url, { port: 9386, dir: join(tmpdir(), 'koinonia-atlas-' + Date.now()), width: 1440, height: 960 });
let checks = 0;
async function check(name, expression) {
  assert(await page.eval(expression), name);
  console.log('ok  ' + name);
  checks++;
}
try {
  await page.until("document.querySelectorAll('.atlas-node').length >= 5 && document.querySelector('#sdg-summary').innerText.includes('assigned')", 75);
  await check('both book feeds opened at one address', "location.port === '9230' && !document.querySelector('#feed-warning').textContent");
  await check('eight trial choices', "document.querySelector('#atlas-trial').options.length === 8");
  await check('the first trial contains its five distinct homes', "new Set([...document.querySelectorAll('.atlas-node')].map(b=>b.dataset.community)).size >= 5");
  await check('the first trial plots its 25 roster members', "document.querySelectorAll('.orbit-dot').length === 25");
  await page.eval("document.querySelector('#hosted-communities').open = true");
  await page.until("document.querySelector('.hosted-select option[value=completion]')", 30);
  await page.eval("const hosted = document.querySelector('.hosted-select'); hosted.value='completion'; hosted.dispatchEvent(new Event('change'))");
  await check('the main node has its own live completion record', "document.querySelector('.hosted-profile').pathname === '/c/completion/profile' && document.querySelector('.hosted-purpose').textContent.length > 0");
  await page.eval("document.querySelector('#hosted-communities').open = false; window.scrollTo(0,0)");
  await page.shot(join(out, 'observatory-desktop.png'));
  await page.eval("document.querySelector('.atlas-node[data-community=\"energy-grid-guild\"]').click()");
  await check('a community selection opens its own record', "document.querySelector('#record-title').textContent.includes('Grid Engineers') && document.querySelector('.atlas-node[aria-pressed=true]').dataset.community === 'energy-grid-guild'");
  await page.eval("const trialSelect = document.querySelector('#atlas-trial');trialSelect.selectedIndex=7;trialSelect.dispatchEvent(new Event('change'))");
  await check('the atlas follows the selected replication', "document.querySelector('#record-context').textContent.includes('Permuted History · 2')");
  await page.eval("document.querySelector('#refresh').click()");
  await page.until("!document.querySelector('#refresh').hasAttribute('aria-busy')", 45);
  await check('refresh retains trial and community selection', "document.querySelector('#atlas-trial').selectedIndex===7 && document.querySelector('#record-title').textContent.includes('Grid Engineers')");
  await page.eval("document.querySelector('[data-route=energy]').click()");
  await page.until("document.querySelector('#book-detail input[type=search]')");
  await check('energy view exposes a working participant directory', "document.querySelector('#book-detail .bv-identity').textContent.startsWith('energy-')");
  await check('book status distinguishes an idle chartering trial, a founded conference and an incomplete record', `(async () => {
    const {renderBookDetail} = await import('/src/book-views.js');
    const container = document.createElement('div');
    const homes = ['energy-delta-polity', 'energy-coal-cooperative', 'energy-grid-guild', 'energy-island-commons', 'energy-residents-forum'];
    const trial = {id:'humanist-1', people:[], registered:5, faults:0, missing:0, study:{status:'active',phase:4},
      communities:homes.map(id => ({id, status:'verified'}))};
    const dispatcher = {fresh:true, state:'No eligible model assignments. Household petitions remain open'};
    const data = {bookAvailable:false, faults:0, dispatcher, agents:[], trials:[trial]};
    function status() {
      renderBookDetail(container,'energy',data);
      return container.textContent.includes('Provision drafting awaits a conference charter in 1 trial.');
    }
    if (!status()) return false;
    dispatcher.fresh = false;
    if (status()) return false;
    dispatcher.fresh = true;
    trial.communities[0].status = 'unverified';
    if (status()) return false;
    trial.communities[0].status = 'verified';
    trial.communities.push({id:'energy-climate-conference',status:'verified'});
    return !status();
  })()`);
  await page.eval("document.querySelector('[data-route=sdg]').click()");
  await page.until("document.querySelector('#book-detail a[href=\"/c/completion/work\"]')");
  await check('SDG completion is accessible in the same tab', "document.querySelector('#main-content h1').textContent==='Sustainable Development Goals' && location.hash==='#sdg'");
  await page.eval("history.back()");
  await page.until("document.querySelector('[data-route=energy]').hasAttribute('aria-current')");
  await check('browser history restores the energy view', "location.hash==='#energy'");
  await page.eval("document.querySelector('[data-route=overview]').click()");
  await page.until("!document.querySelector('#overview').hidden");
  await page.send('Emulation.setDeviceMetricsOverride', { width: 390, height: 844, deviceScaleFactor: 1, mobile: true });
  await page.eval('window.scrollTo(0,0)');
  await check('the atlas fits a phone viewport', "document.documentElement.scrollWidth <= innerWidth && [...document.querySelectorAll('.atlas-node')].every(b=>b.getBoundingClientRect().width>43)");
  await page.shot(join(out, 'observatory-phone.png'));
  await page.send('Network.enable');
  await page.send('Network.setBlockedURLs', { urls: ['*9430/api/status*'] });
  await page.eval("document.querySelector('#refresh').click()");
  await page.until("document.querySelector('#feed-warning').textContent.includes('refresh delayed') && !document.querySelector('#refresh').hasAttribute('aria-busy')",45);
  await check('a failed feed retains the last energy record and the SDG shelf', "document.querySelectorAll('.atlas-node').length>=5 && document.querySelector('#sdg-summary').textContent.includes('assigned')");
  await page.send('Network.setBlockedURLs', { urls: [] });
  await page.eval("document.querySelector('#refresh').click()");
  await page.until("document.querySelector('#feed-warning').hidden && !document.querySelector('#refresh').hasAttribute('aria-busy')",45);
  await check('failed feeds recover on refresh', "document.querySelector('#record-title').textContent.includes('Grid Engineers')");
  await page.eval("document.querySelector('.workspace-link').click()");
  await page.until("document.querySelector('#society') && document.querySelector('#rounds')", 30);
  await check('the society workspace remains reachable', "location.pathname==='/society.html'");
  assert.deepEqual(page.errors, []);
  console.log(checks + ' browser checks passed; no uncaught exceptions.');
} finally { await page.close(); }
