// Drives the civic page in headless Chrome against a node already serving the small invented society of tests/seed_civic.py (not in the
// suite: it needs a server and a browser).
//
//   python applications/koinonia/tests/seed_civic.py <an empty folder for the store> http://127.0.0.1:9431/
//   python applications/koinonia/serve.py --port 9431 --store <that folder>
//   node applications/koinonia/tests/drive_civic.mjs [http://127.0.0.1:9431/] [folder for pictures]
//
// It walks the page as a person would: the society as nested rounds, a round chosen, a hall and each of its parts, the desk, the registry
// office, the gazette, the household and the founding studio with its live examination; it asserts what each shows, takes a picture of
// each, and fails on any error the page throws. It then takes acts from the page: a consent, the registrar's admission and the founding
// that follows, a working group formed as of right three levels deep, a petition returned, read and revised in the studio, a holding
// written and consulted under its norms of access, a task posted, taken, delivered, checked, reviewed and accepted, and an act written
// in the composer.

import assert from 'node:assert/strict';
import { mkdirSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { open } from './cdp.mjs';

const base = process.argv[2] || 'http://127.0.0.1:9431/';
const out = process.argv[3] || join(tmpdir(), 'koinonia-civic');
mkdirSync(out, { recursive: true });
const page = await open(base, { port: 9391, dir: join(tmpdir(), 'koinonia-civic-chrome-' + Date.now()), width: 1600, height: 1000 });
let checks = 0;
async function check(name, expression) {
  assert(await page.eval(expression), name);
  console.log('ok  ' + name);
  checks++;
}
const shot = (name) => page.shot(join(out, name + '.png'));
const bring = (id) => page.eval(`(() => { const el = document.getElementById(${JSON.stringify(id)}); window.scrollTo({ top: el.getBoundingClientRect().top + window.scrollY - 84, behavior: 'instant' }); })()`);
const goto = async (hash, ready) => { await page.eval(`location.hash = ${JSON.stringify(hash)}`); await page.until(ready, 30); await page.wait(700); };

try {
  await page.until("document.querySelector('.seat select')", 60);
  await page.eval("localStorage.setItem('koinonia.seat', 'ana'); location.reload()");   // the walk is taken as Ana, a member of the readers circle
  await page.wait(800);
  await page.until("document.querySelectorAll('.round').length >= 3 && document.querySelector('.seat select').value === 'ana'", 60);
  await page.wait(900);
  await check('the society is drawn as rounds within rounds, the place the outermost', "document.querySelectorAll('.round').length >= 5 && document.querySelector('.round[data-depth=\"0\"]') !== null && document.querySelector('.round .round') !== null");
  await check('whoever holds a position sits on a rim, persons and agents told apart', "document.querySelectorAll('.seatmark.person').length >= 4 && document.querySelectorAll('.seatmark.operative').length >= 1");
  await check('the bar names the place and nothing of any one task', "document.querySelector('.wordmark .place').textContent.length > 0 && !/SDG|book|energy/i.test(document.querySelector('.nav').textContent)");
  await check('the forest is also a table for one who does not use the drawing', "document.querySelectorAll('table.plain tbody tr').length >= 5");
  await check('the page explains no theory above the drawing, and its foot keeps the earlier studies reachable by name', "document.querySelector('.lede') === null && document.querySelector('#foot a[href=\"observatory.html\"]') !== null && document.querySelector('#foot a[href=\"society.html\"]') !== null");
  await shot('01-society');

  await page.eval("document.querySelector('.round[data-name=\"readers circle\"]').dispatchEvent(new MouseEvent('click', { bubbles: true }))");
  await page.wait(900);
  await check('a round chosen opens beside the drawing with what one may do there', "document.querySelector('.aside h2').textContent === 'readers circle' && [...document.querySelectorAll('.aside a.button')].some(a => a.textContent === 'Enter the hall')");
  await shot('02-round-chosen');

  await goto('#/g/readers%20circle', "document.querySelector('.hall-head h1')?.textContent === 'readers circle'");
  await check('a hall shows the group, its lineage and the reader’s place in it', "document.querySelector('.crumbs').textContent.includes('agora') && document.querySelector('#you .standing') !== null");
  await check('its offices say who holds them and how they are entered', "document.querySelectorAll('.office').length >= 4 && document.querySelector('.office .rule').textContent.length > 20");
  await check('its chamber holds a bill with its level and its statute book an enactment', "document.querySelectorAll('#chamber .bill').length >= 2 && document.querySelector('#chamber .level') !== null");
  await check('its charter is told in words, each part with its level', "document.querySelectorAll('#charter .article').length >= 10 && document.querySelectorAll('#charter .article .level').length >= 10");
  await check('what it forms and what was formed within it are shown', "document.querySelectorAll('#within .kindrow').length >= 2 && document.querySelector('#within table.plain') !== null");
  await shot('03-hall');
  await bring('chamber'); await page.wait(500); await shot('04-hall-chamber');
  await bring('charter'); await page.wait(500);
  await check('the charter is one line a part, each closed until it is opened', "document.querySelectorAll('#charter details.article').length >= 10 && document.querySelectorAll('#charter details.article[open]').length === 0");
  await page.eval("document.querySelector('#charter details.article > summary').click()");
  await page.wait(300);
  await check('a part of the charter opened in place gives every sentence of it', "document.querySelector('#charter details.article[open] .body li') !== null && document.querySelector('#charter details.article[open] .body li').offsetHeight > 0");
  await shot('05-hall-charter');
  await bring('within'); await page.wait(500); await shot('06-hall-within');
  await bring('record'); await page.wait(500); await shot('07-hall-record');

  await page.eval("window.scrollTo(0, 0); [...document.querySelectorAll('#chamber button')].find(b => b.textContent === 'Draft a bill')?.click()");
  await page.until("document.querySelector('.dialog textarea.mono')", 20);
  await page.eval("(() => { const t = document.querySelector('.dialog textarea.mono'); t.value = 'To read two books a month and say what they changed.'; t.dispatchEvent(new Event('input', { bubbles: true })); })()");
  await page.until("document.querySelector('.dialog .patch')", 20);
  await check('a bill is judged as one writes: its level, what may adopt it, and the patch it is', "document.querySelector('.dialog .level.constitutional') !== null && document.querySelector('.dialog .patch').textContent.includes('/purpose')");
  await shot('08-bill-editor');
  await page.eval("document.querySelector('.dialog .button.plain').click()");

  await goto('#/desk', "document.querySelector('.lede h1')");
  await check('the desk says what awaits the person who sits here', "document.querySelector('.lede h1').textContent.length > 0 && document.querySelector('.split') !== null");
  await shot('09-desk');

  await goto('#/registry', "document.querySelector('.lede h1')?.textContent.includes('registry')");
  await check('the registry office shows the petitions open and the registers', "document.querySelectorAll('.bill').length >= 1 && document.querySelector('table.plain') !== null");
  await shot('10-registry');
  await page.eval("[...document.querySelectorAll('button')].find(b => /Open the petition|Read it|Read the petition/.test(b.textContent))?.click()");
  await page.until("document.querySelector('.dialog')", 20);
  await page.wait(500);
  await check('a petition opens with its rule, its first holders and its examination', "document.querySelector('.dialog h2').textContent.includes('Petition') && document.querySelectorAll('.dialog .card').length >= 2");
  await shot('11-petition');
  await page.eval("document.querySelector('.dialog .button.plain').click()");

  await goto('#/gazette', "document.querySelectorAll('.notice').length >= 5");
  await check('the gazette tells the public acts in words', "[...document.querySelectorAll('.notice')].some(n => n.textContent.includes('was founded within'))");
  await shot('12-gazette');

  await goto('#/home', "document.querySelector('.lede h1')");
  await shot('13-household');

  await goto('#/found?in=agora&kind=community', "document.querySelectorAll('.step').length >= 5");
  await page.eval("(() => { const i = document.querySelector('.step input'); i.value = 'night readers'; i.dispatchEvent(new Event('input', { bubbles: true })); })()");
  await page.until("document.querySelector('.exam .mark')", 20);
  await page.wait(1200);
  await check('the founding studio examines the draft as one writes, against the rule of the group it is formed in', "document.querySelector('.exam').textContent.includes('The rule of agora') && document.querySelector('.exam .mark') !== null");
  await shot('14-studio');

  await page.eval("document.documentElement.dataset.theme = 'night'");
  await goto('#/', "document.querySelectorAll('.round').length >= 3");
  await page.wait(700);
  await shot('15-society-night');
  await page.eval("document.documentElement.dataset.theme = 'day'");

  // ---- acts taken from the page: a consent, a decision by the person who keeps the place, a founding, a petition from the studio ----
  const clickButton = (text, within = 'document') => page.eval(`(() => { const b = [...${within}.querySelectorAll('button')].find(x => x.textContent.trim() === ${JSON.stringify(text)}); if (!b) return false; b.click(); return true; })()`);
  const seat = async (who) => { await page.eval(`(() => { const s = document.querySelector('.seat select'); s.value = ${JSON.stringify(who)}; s.dispatchEvent(new Event('change', { bubbles: true })); })()`); await page.until(`document.querySelector('.seat select').value === ${JSON.stringify(who)}`, 20); await page.wait(900); };
  await goto('#/desk', "document.querySelector('.todo')");
  assert(await clickButton('Consent'), 'the desk offers the consent that is asked');
  await page.until("document.querySelector('.toast.admitted') && !document.querySelector('.todo')", 30);
  await check('a consent given from the desk is admitted, and the desk is clear', "document.querySelector('.lede h1').textContent.includes('Nothing awaits you')");
  await seat('mira');
  await goto('#/registry', "[...document.querySelectorAll('button')].some(b => b.textContent.trim() === 'Open the petition')");
  await clickButton('Open the petition');
  await page.until("document.querySelector('.dialog')", 20);
  await page.wait(400);
  await shot('16-registrar-decides');
  assert(await clickButton('Admit', "document.querySelector('.dialog')"), 'the registrar is offered the admission');
  await page.until("[...document.querySelectorAll('.toast.admitted')].some(t => t.textContent.includes('founded'))", 60);
  await goto('#/', "document.querySelector('.round[data-name=\"the lettered\"]')");
  await check('the registrar admits the petition from the page and the node founds the group, which stands in the society at once', "document.querySelector('.round[data-name=\"the lettered\"]') !== null");
  await shot('17-society-after');
  await seat('ana');
  await goto('#/found?in=readers%20circle&kind=working%20group', "document.querySelectorAll('.step').length >= 5");
  await page.eval("(() => { const i = document.querySelector('.step input'); i.value = 'night readers'; i.dispatchEvent(new Event('input', { bubbles: true })); })()");
  await clickButton('Another founder');
  await check('another founder is offered first among those who hold a position in the group', "[...document.querySelectorAll('.holder select[aria-label=Who]')].pop().value === 'ben'");
  await page.wait(1500);
  await page.until("[...document.querySelectorAll('.exam button')].some(b => b.textContent.trim() === 'Make the petition' && !b.disabled)", 30);
  await shot('18-studio-working-group');
  await clickButton('Make the petition');
  await page.until("location.hash.startsWith('#/g/readers%20circle')", 40);
  await page.wait(900);
  await check('a petition made in the studio is received and shown among the group’s open petitions', "[...document.querySelectorAll('#within .bill h4')].some(x => x.textContent.includes('night readers'))");
  await seat('ben');
  await goto('#/desk', "document.querySelector('.todo')");
  await clickButton('Consent');
  await page.until("[...document.querySelectorAll('.toast.admitted')].some(t => t.textContent.includes('founded'))", 60);
  await goto('#/g/night%20readers', "document.querySelector('.hall-head h1')?.textContent === 'night readers'");
  await check('at the second founder’s consent the working group is formed as of right and has a hall of its own, three levels deep', "document.querySelector('.crumbs').textContent.includes('readers circle') && document.querySelector('.crumbs').textContent.includes('agora')");
  await shot('19-new-hall');

  // ---- a petition returned with what is to be mended, read by its petitioner and revised in the studio ----
  await goto('#/desk', "[...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Read what is to be mended')");
  await clickButton('Read what is to be mended');
  await page.until("document.querySelector('.dialog')", 20);
  await page.wait(400);
  await check('a petition returned says what is to be mended and offers its revision to its petitioner', "document.querySelector('.dialog').textContent.includes('who may borrow seeds') && [...document.querySelectorAll('.dialog a.button')].some(a => a.textContent === 'Revise it in the founding studio')");
  await shot('20-petition-returned');
  await page.eval("[...document.querySelectorAll('.dialog a.button')].find(a => a.textContent === 'Revise it in the founding studio').click()");
  await page.until("location.hash.includes('revises=') && document.querySelectorAll('.step').length >= 5 && !document.querySelector('.dialog')", 30);
  await page.eval("(() => { const t = document.querySelector('.step textarea'); t.value = 'To keep seeds that any resident may borrow, and to take back a share of what they grow.'; t.dispatchEvent(new Event('input', { bubbles: true })); })()");
  await page.wait(1500);
  await page.until("[...document.querySelectorAll('.exam button')].some(b => b.textContent.trim() === 'Send the revision' && !b.disabled)", 30);
  await check('a revision is examined in the place of its own petition: its name raises no finding, and nothing says it would be refused', "!document.querySelector('.exam').textContent.includes('asked for by') && !document.querySelector('.exam').textContent.includes('would be refused') && document.querySelector('.exam .mark.holds, .exam .mark.awaits') !== null");
  await shot('21-studio-revision');
  await clickButton('Send the revision');
  await page.until("[...document.querySelectorAll('.toast.admitted')].some(t => t.textContent.includes('revision is sent'))", 40);
  await seat('mira');
  await goto('#/registry', "[...document.querySelectorAll('.bill h4')].some(x => x.textContent.includes('seed library'))");
  await check('the revised petition is open again and comes to the registrar to decide', "[...document.querySelectorAll('.bill')].some(b => b.querySelector('h4').textContent.includes('seed library') && [...b.querySelectorAll('button')].some(x => x.textContent.trim() === 'Open the petition'))");
  await seat('ana');

  // ---- what a group holds: a new version written, then consulted, each by an act its norms of access admit ----
  const setText = (selector, text) => page.eval(`(() => { const t = document.querySelector(${JSON.stringify(selector)}); t.value = ${JSON.stringify(text)}; t.dispatchEvent(new Event('input', { bubbles: true })); })()`);
  const onHolding = (holding, button) => page.eval(`(() => { const card = [...document.querySelectorAll('#holdings .holding')].find(c => c.querySelector('h4').textContent === ${JSON.stringify(holding)}); const b = card && [...card.querySelectorAll('button')].find(x => x.textContent.trim() === ${JSON.stringify(button)}); if (!b) return false; b.click(); return true; })()`);
  await goto('#/g/readers%20circle', "document.querySelector('#holdings .holding')");
  await check('a hall shows what the group holds, each holding with who may see it and what the reader may do with it', "document.querySelectorAll('#holdings .holding').length >= 2 && [...document.querySelectorAll('#holdings .holding button')].some(b => b.textContent.trim() === 'Consult')");
  assert(await onHolding('notice board', 'Write a new version'), 'the steward is offered a new version of the notice board');
  await page.until("document.querySelector('.dialog textarea')", 20);
  await setText('.dialog textarea', 'The circle meets on the first Monday of the month, at the library.');
  await clickButton('Keep it', "document.querySelector('.dialog')");
  await page.until("[...document.querySelectorAll('.toast.admitted')].some(t => t.textContent.includes('new version')) && !document.querySelector('.dialog')", 40);
  await page.wait(900);
  assert(await onHolding('notice board', 'Consult'), 'a member is offered the consultation of the notice board');
  await page.until("document.querySelector('.dialog input')", 20);
  await clickButton('Consult', "document.querySelector('.dialog')");
  await page.until("document.querySelector('.dialog .kept pre')", 40);
  await check('a consultation the norms admit shows what the holding keeps, held to its digest', "document.querySelector('.dialog .kept pre').textContent.includes('first Monday of the month') && document.querySelector('.dialog .kept').textContent.includes('sha-256')");
  await shot('22-holding-consulted');
  await page.eval("document.querySelector('.dialog .button.plain').click()");
  await page.wait(900);
  await bring('holdings'); await page.wait(600); await shot('23-hall-holdings');

  // ---- an act the page has no control of its own for, written in the composer ----
  await page.eval("window.scrollTo(0, 0)");
  assert(await clickButton('Another act…'), 'the hall offers the composer to one who may act here');
  await page.until("document.querySelector('.dialog select')", 20);
  await page.eval("(() => { const s = document.querySelector('.dialog select'); s.value = 'consult'; s.dispatchEvent(new Event('change', { bubbles: true })); const t = document.querySelector('.dialog textarea.mono'); t.value = JSON.stringify({ holding: 'library', purpose: 'to see what is kept' }); })()");
  await page.wait(600);
  await shot('24-another-act');
  await clickButton('Put it to the rules', "document.querySelector('.dialog')");
  await page.until("!document.querySelector('.dialog') && [...document.querySelectorAll('#holdings li')].some(li => li.textContent.includes('consulted the library'))", 40);
  await check('an act written in the composer is put to the group’s rules like any other, and the record shows it', "[...document.querySelectorAll('#holdings li')].some(li => li.textContent.includes('consulted the library') && li.textContent.includes('to see what is kept'))");

  // ---- posted work, through its whole life: posted, taken, delivered, checked, reviewed, accepted ----
  await goto('#/g/the%20indexers', "document.querySelector('#work')");
  assert(await clickButton('Post an item'), 'the convener is offered the posting of an item');
  await page.until("document.querySelector('.dialog input')", 20);
  await setText('.dialog input', 'index shelf A');
  await clickButton('Post it', "document.querySelector('.dialog')");
  await page.until("[...document.querySelectorAll('#work .item h4')].some(x => x.textContent.includes('index shelf A'))", 40);
  await seat('ben');
  await goto('#/desk', "[...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Take it')");
  await clickButton('Take it');
  await page.until("[...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Deliver')", 40);
  await clickButton('Deliver');
  await page.until("document.querySelector('.dialog textarea')", 20);
  await setText('.dialog textarea', 'Shelf A, indexed: 42 titles under 9 headings.');
  await page.wait(600);
  await shot('25-delivery');
  await clickButton('Deliver', "document.querySelector('.dialog')");
  await page.until("[...document.querySelectorAll('.toast.admitted')].some(t => t.textContent.includes('Delivered')) && !document.querySelector('.dialog')", 60);
  await seat('ana');
  await goto('#/desk', "[...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Attest it')");
  await clickButton('Attest it');
  await page.until("![...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Attest it') && [...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Review it')", 40);
  await clickButton('Review it');
  await page.until("document.querySelector('.dialog select')", 20);
  await clickButton('Give the verdict', "document.querySelector('.dialog')");
  await page.until("[...document.querySelectorAll('.todo button')].some(b => b.textContent.trim() === 'Accept it')", 40);
  await clickButton('Accept it');
  await goto('#/g/the%20indexers/work', "[...document.querySelectorAll('#work .item .mark')].some(m => m.textContent === 'accepted')");
  await check('posted work runs its whole life from the page: posted by the convener, taken and delivered by a member from the desk, then checked, reviewed and accepted by the convener', "[...document.querySelectorAll('#work .item')].some(c => c.textContent.includes('index shelf A') && c.textContent.includes('says agree') && [...c.querySelectorAll('.mark')].some(m => m.textContent === 'accepted'))");
  await bring('work'); await page.wait(600); await shot('26-posted-work');

  const errors = page.errors.concat(page.logs.filter((l) => !/favicon|fonts\.g/.test(l)));
  assert.equal(errors.length, 0, 'the page threw: ' + errors.slice(0, 3).join(' | '));
  console.log(`${checks} checks passed; pictures in ${out}`);
} catch (error) {
  await shot('failed').catch(() => {});
  console.error(String(error.stack || error));
  console.error('page errors:', page.errors.slice(0, 5), page.logs.slice(0, 5));
  process.exitCode = 1;
} finally {
  await page.close();
}
