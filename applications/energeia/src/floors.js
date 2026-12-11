// The floors physics puts under every stage, and the account explained.

import { state, render, get, esc, number } from './state.js';
import { svgFloors, joules } from '/visualization/js/energy/index.js';

const asked = { temperature: 300, wavelength: 1550e-9, precision: 0.01, cold: 4 };
let floors = null, error = '';

async function askFloors() {
  try {
    floors = await get(`/api/floors?${new URLSearchParams(Object.entries(asked).map(([k, v]) => [k, String(v)]))}`);
    error = '';
  } catch (err) {
    error = err.message;
  }
  render();
}

export function floorsView() {
  if (!floors && !error) askFloors();
  let html = `<div class="sheet-head"><h1>The floors</h1><div class="where">what no engineering can go beneath</div></div>
    <p class="lede">Each stage of the account stands above a floor physics puts beneath it, where one is known: information carried or erased through thermal
    noise, a conversion of so many bits, light read against its shot noise, a current read to a precision, heat lifted from a cold stage. The account marks a
    declared figure below its floor as a fault. No floor is known for control, verification or the energy of making a device.</p>
    <form class="floor-form" id="floor-form">
      <label>temperature, K<input type="number" name="temperature" value="${asked.temperature}" min="0.001" step="any"></label>
      <label>wavelength, m<input type="number" name="wavelength" value="${asked.wavelength}" min="1e-9" step="any"></label>
      <label>relative precision<input type="number" name="precision" value="${asked.precision}" min="1e-9" step="any"></label>
      <label>cold stage, K<input type="number" name="cold" value="${asked.cold}" min="0.001" step="any"></label>
      <button class="key main" type="submit">Ask</button></form>`;
  if (error) return html + `<p class="wrong">${esc(error)}</p>`;
  if (!floors) return html + '<p class="busy">asking the ledger…</p>';
  const L = floors.laws || {};
  html += `<div class="block"><h2>At ${esc(number(floors.temperature))} K</h2><table class="values">
    <tr><td>a bit erased, or carried through thermal noise</td><td class="v">${esc(joules(floors.landauer))}</td><td class="n">${esc(L.landauer)}</td></tr>
    <tr><td>a photon at ${esc(number(asked.wavelength * 1e9))} nm</td><td class="v">${esc(joules(floors.photon))}</td><td class="n">h c / λ</td></tr>
    <tr><td>a current read to ${esc(number(floors.precision))}</td><td class="v">${esc(joules(floors.tur))}</td><td class="n">${esc(L.tur)}</td></tr>
    <tr><td>a joule lifted from ${esc(number(floors.cold))} K</td><td class="v">${esc(joules(floors.carnot_per_joule))}</td><td class="n">${esc(L.carnot)}</td></tr></table></div>
    <div class="block"><h2>By the bits a reading resolves</h2><div class="drawing">${svgFloors(floors, { width: 900 })}</div>
    <p class="notes">${esc(L.adc)}. ${esc(L.shot)}.</p></div>`;
  return html;
}

document.querySelector('#sheet').addEventListener('submit', (ev) => {
  if (ev.target.id !== 'floor-form') return;
  ev.preventDefault();
  for (const [k, v] of new FormData(ev.target)) {
    const n = Number(v);
    if (Number.isFinite(n) && n > 0) asked[k] = n;
  }
  floors = null;
  askFloors();
});

export function aboutView() {
  return `<div class="sheet-head"><h1>The account</h1><div class="where">the domain's computer::overheads (ADR 0223)</div></div>
  <div class="prose">
  <p>A physical computer is judged by what one <i>verified</i> result costs at the wall plug, not by what its primitive spends. The light that interferes in a mesh, the
  charge that switches in a crossbar, the reaction that runs in a droplet: each is the core of the account, and around it stand the stages that make the core usable.</p>
  <p><b>Eleven stages.</b> Encoding (converters, modulators, transducers); the core; readout (detectors, amplifiers, converters); memory and I/O; the drive, which holds the
  medium in its working state and carries the losses of the source that feeds the primitive (a laser's wall-plug efficiency, a pump's, an amplifier's); control and calibration,
  calibration spread over the results it serves; cooling, the work to lift heat from a cold stage at Carnot's bound divided by a declared fraction; consumables, what a run uses
  up at its embodied energy, spread over the runs it serves; idle, the power drawn between results at the declared utilisation; verification; and the embodied energy of making the
  device and its materials, spread over the results of its lifetime.</p>
  <p><b>Every figure declared.</b> Each parameter is an interval with a grade (A a measurement of this device, B a published figure for its kind, C an estimate) and a source.
  A stage with nothing declared is <i>missing</i>, never zero, and the whole is then a lower bound; a stage declared zero carries its reason. The facility's PUE multiplies the
  electrical stages. A result that needs several runs (to average an error below a target, or to succeed with a confidence) multiplies every per-run stage by their number.</p>
  <p><b>Exact intervals.</b> Every parameter moves the total in one direction only (an efficiency, a utilisation, a lifetime or a reuse lowers it; a power, an energy or a
  number of bits raises it), so the total and each stage are monotone in every parameter, and their intervals are exact at two corners of the box of declared figures
  (the domain's Proposition 1). Shares and factors are enclosures. A midpoint is geometric. What the total turns on moves one parameter from its low to its high end with the
  others at their midpoints.</p>
  <p><b>Floors.</b> Beneath each stage, where physics gives one: k<sub>B</sub>T ln 2 per bit erased or carried (Landauer 1961; Shannon 1949); 8 k<sub>B</sub>T · SNR per conversion
  of b bits, SNR = 1.5 · 4<sup>b</sup> (Murmann 2008); SNR photons of hν per optical reading (shot noise); 2 k<sub>B</sub>T/ε² for a current read to precision ε (Barato and
  Seifert 2015); Carnot's work for heat lifted; the Gibbs energy for what a reaction consumes. A declared figure below its floor is a fault in the profile.</p>
  <p><b>Verdicts.</b> Against a matched digital baseline (the same result, the operations the run says a digital machine needs, at a declared rate, its figures from published
  measurements): superior where the ratio exceeds one at every point of both boxes of figures, inferior where it falls short of one at every point, a tie at exactly one,
  undecided otherwise. The verdict at the core alone is shown beside the verdict at the wall plug, since that is the comparison a report of the primitive makes.</p>
  <p class="quiet">Every number on these pages is the engines': the domain's simulators and its account, composed by the API. The profiles are the domain's data, in
  <code>domains/physical-computing/profiles/</code>; a figure without a source known to us is grade C and says so.</p>
  </div>`;
}
