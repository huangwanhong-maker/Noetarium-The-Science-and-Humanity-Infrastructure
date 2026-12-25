// Aesthesis — Interactive SVG & Web Audio Client backed live by the native C++20 engine (ADR 0283).

const $ = (sel) => document.querySelector(sel);
const $$ = (sel) => Array.from(document.querySelectorAll(sel));

const PC_NAMES = ["C", "D♭", "D", "E♭", "E", "F", "F♯", "G", "A♭", "A", "B♭", "B"];

async function ask(payload) {
  const res = await fetch("/api/ask", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  const data = await res.json();
  if (!data.ok) throw new Error(data.error || "Engine error");
  return data.result;
}

// ============================================================================
// Web Audio Exact-Ratio Polyphonic & Polyrhythmic Synthesizer
// ============================================================================
let audioCtx = null;
let activeTimers = [];

function getAudio() {
  if (!audioCtx) {
    const Ctx = window.AudioContext || window.webkitAudioContext;
    if (Ctx) audioCtx = new Ctx();
  }
  if (audioCtx && audioCtx.state === "suspended") audioCtx.resume();
  return audioCtx;
}

function stopAudio() {
  for (const id of activeTimers) clearTimeout(id);
  activeTimers = [];
}

function playHarmonicChord(freqsHz, durationSec = 0.9, gainScale = 0.14) {
  const ctx = getAudio();
  if (!ctx || !freqsHz.length) return;
  const now = ctx.currentTime;
  const master = ctx.createGain();
  master.gain.setValueAtTime(0.0001, now);
  master.gain.linearRampToValueAtTime(gainScale / Math.sqrt(freqsHz.length), now + 0.03);
  master.gain.exponentialRampToValueAtTime(0.0001, now + durationSec);
  master.connect(ctx.destination);

  // Synthesize 4 warm harmonic partials per tone so beating of mistuned intervals is clearly audible.
  const amps = [1.0, 0.42, 0.22, 0.11];
  for (const f0 of freqsHz) {
    amps.forEach((a, idx) => {
      const osc = ctx.createOscillator();
      const g = ctx.createGain();
      osc.type = "sine";
      osc.frequency.setValueAtTime(f0 * (idx + 1), now);
      g.gain.setValueAtTime(a * 0.55, now);
      osc.connect(g);
      g.connect(master);
      osc.start(now);
      osc.stop(now + durationSec + 0.04);
    });
  }
}

function playPercClick(freqHz, durationSec = 0.08, gain = 0.18) {
  const ctx = getAudio();
  if (!ctx) return;
  const now = ctx.currentTime;
  const osc = ctx.createOscillator();
  const g = ctx.createGain();
  osc.type = "triangle";
  osc.frequency.setValueAtTime(freqHz, now);
  osc.frequency.exponentialRampToValueAtTime(freqHz * 0.65, now + durationSec);
  g.gain.setValueAtTime(gain, now);
  g.gain.exponentialRampToValueAtTime(0.0001, now + durationSec);
  osc.connect(g);
  g.connect(ctx.destination);
  osc.start(now);
  osc.stop(now + durationSec + 0.02);
}

function midiToHz(m) {
  return 440.0 * Math.pow(2, (m - 69) / 12);
}

// ============================================================================
// SVG Helper Utilities
// ============================================================================
function svgEl(tag, attrs = {}, text = null) {
  const el = document.createElementNS("http://www.w3.org/2000/svg", tag);
  for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, String(v));
  if (text !== null) el.textContent = String(text);
  return el;
}

function cssVar(name) {
  return getComputedStyle(document.body).getPropertyValue(name).trim();
}

function setStats(el, items) {
  el.innerHTML = items
    .map(
      ([k, v, cls = ""]) =>
        `<div class="stat-card"><div class="stat-k">${k}</div><div class="stat-v ${cls}">${v}</div></div>`
    )
    .join("");
}

// ============================================================================
// 1. TONNETZ 2-COMPLEX & COMMA HOLONOMY
// ============================================================================
let lastTonnetz = null;

function renderTonnetzSVG(data) {
  const svg = $("#svg-tonnetz");
  svg.innerHTML = "";
  const ink = cssVar("--ink");
  const muted = cssVar("--muted");
  const border = cssVar("--border");
  const accent = cssVar("--accent");
  const indigo = cssVar("--indigo");
  const sage = cssVar("--sage");
  const surface = cssVar("--surface");

  // Render a 6x4 lattice patch of the Tonnetz torus: horizontal = +7 (P5), diagonal up-right = +4 (M3)
  const cols = 6, rows = 4;
  const dx = 92, dy = 74, skew = 46;
  const x0 = 58, y0 = 328;

  const coord = (c, r) => ({
    x: x0 + c * dx + r * skew,
    y: y0 - r * dy,
    pc: (((c * 7 + r * 4) % 12) + 12) % 12,
  });

  // Collect active triad sets along the progression
  const visitedKeys = new Map();
  data.path.forEach((step, idx) => {
    const key = `${step.root_pc}_${step.mode}`;
    if (!visitedKeys.has(key)) visitedKeys.set(key, []);
    visitedKeys.get(key).push(idx);
  });

  // Draw triangular 2-cells (upward = Major, downward = Minor)
  const triCenters = new Map();
  for (let r = 0; r < rows - 1; r++) {
    for (let c = 0; c < cols - 1; c++) {
      const p00 = coord(c, r);
      const p10 = coord(c + 1, r);
      const p01 = coord(c, r + 1);
      const p11 = coord(c + 1, r + 1);

      // Upward triangle: root = p00, fifth = p10 (+7), major third = p01 (+4) => Major triad on p00.pc
      const majKey = `${p00.pc}_major`;
      const majHits = visitedKeys.get(majKey);
      const majPoly = svgEl("polygon", {
        points: `${p00.x},${p00.y} ${p10.x},${p10.y} ${p01.x},${p01.y}`,
        fill: majHits ? accent : surface,
        "fill-opacity": majHits ? 0.22 : 0.45,
        stroke: majHits ? accent : border,
        "stroke-width": majHits ? 1.8 : 0.9,
      });
      svg.appendChild(majPoly);
      const mcx = (p00.x + p10.x + p01.x) / 3;
      const mcy = (p00.y + p10.y + p01.y) / 3;
      if (majHits && !triCenters.has(majKey)) triCenters.set(majKey, { x: mcx, y: mcy });
      svg.appendChild(svgEl("text", {
        x: mcx, y: mcy + 4, "text-anchor": "middle",
        "font-size": 10, "font-family": "var(--mono)",
        fill: majHits ? accent : muted, "font-weight": majHits ? 700 : 400,
      }, `${PC_NAMES[p00.pc]}`));

      // Downward triangle: p01 (+4), p10 (+7), p11 (+11) => Minor triad on p01.pc (since p01, p10=p01+3, p11=p01+7!)
      const minKey = `${p01.pc}_minor`;
      const minHits = visitedKeys.get(minKey);
      const minPoly = svgEl("polygon", {
        points: `${p01.x},${p01.y} ${p10.x},${p10.y} ${p11.x},${p11.y}`,
        fill: minHits ? indigo : surface,
        "fill-opacity": minHits ? 0.22 : 0.25,
        stroke: minHits ? indigo : border,
        "stroke-width": minHits ? 1.8 : 0.9,
      });
      svg.appendChild(minPoly);
      const ncx = (p01.x + p10.x + p11.x) / 3;
      const ncy = (p01.y + p10.y + p11.y) / 3;
      if (minHits && !triCenters.has(minKey)) triCenters.set(minKey, { x: ncx, y: ncy });
      svg.appendChild(svgEl("text", {
        x: ncx, y: ncy + 4, "text-anchor": "middle",
        "font-size": 10, "font-family": "var(--mono)",
        fill: minHits ? indigo : muted, "font-weight": minHits ? 700 : 400,
      }, `${PC_NAMES[p01.pc]}m`));
    }
  }

  // Draw progression trajectory arrows connecting visited triad centers
  for (let i = 0; i + 1 < data.path.length; i++) {
    const a = triCenters.get(`${data.path[i].root_pc}_${data.path[i].mode}`);
    const b = triCenters.get(`${data.path[i + 1].root_pc}_${data.path[i + 1].mode}`);
    if (a && b) {
      svg.appendChild(svgEl("line", {
        x1: a.x, y1: a.y, x2: b.x, y2: b.y,
        stroke: sage, "stroke-width": 2.2, "stroke-opacity": 0.85,
        "stroke-dasharray": i === data.path.length - 2 ? "4 2" : "none",
      }));
    }
  }

  // Draw pitch-class nodes on top
  for (let r = 0; r < rows; r++) {
    for (let c = 0; c < cols; c++) {
      const p = coord(c, r);
      const active = data.path[0].pitch_classes.includes(p.pc);
      svg.appendChild(svgEl("circle", {
        cx: p.x, cy: p.y, r: active ? 13 : 11,
        fill: surface, stroke: active ? accent : ink, "stroke-width": active ? 2 : 1.1,
      }));
      svg.appendChild(svgEl("text", {
        x: p.x, y: p.y + 4, "text-anchor": "middle",
        "font-size": 10.5, "font-family": "var(--mono)", "font-weight": 700,
        fill: active ? accent : ink,
      }, PC_NAMES[p.pc]));
    }
  }

  svg.appendChild(svgEl("text", {
    x: 16, y: 22, "font-size": 11, "font-family": "var(--mono)", fill: muted,
  }, "Horizontal edges = Fifths (3:2) · Up-right = Major Thirds (5:4) · Up-left = Minor Thirds (6:5)"));
}

function renderHolonomySVG(data) {
  const svg = $("#svg-holonomy");
  svg.innerHTML = "";
  const ink = cssVar("--ink");
  const muted = cssVar("--muted");
  const border = cssVar("--border");
  const accent = cssVar("--accent");
  const indigo = cssVar("--indigo");
  const sage = cssVar("--sage");

  // Plot the exact 5-limit universal cover trajectory (e3, e5) with origin marker and holonomy vector
  const pts = data.path.map((s) => ({ e3: s.root_e3, e5: s.root_e5, step: s.step, name: s.name, drift: s.signed_drift_cents }));
  const e3s = pts.map((p) => p.e3);
  const e5s = pts.map((p) => p.e5);
  const minX = Math.min(-2, ...e3s) - 1;
  const maxX = Math.max(2, ...e3s) + 1;
  const minY = Math.min(-2, ...e5s) - 1;
  const maxY = Math.max(2, ...e5s) + 1;

  const padL = 48, padR = 26, padT = 38, padB = 50;
  const W = 420 - padL - padR;
  const H = 390 - padT - padB;
  const sx = (v) => padL + ((v - minX) / Math.max(1, maxX - minX)) * W;
  const sy = (v) => padT + H - ((v - minY) / Math.max(1, maxY - minY)) * H;

  // Axes & grid
  for (let x = Math.ceil(minX); x <= Math.floor(maxX); x++) {
    svg.appendChild(svgEl("line", { x1: sx(x), y1: padT, x2: sx(x), y2: padT + H, stroke: border, "stroke-width": x === 0 ? 1.4 : 0.5 }));
  }
  for (let y = Math.ceil(minY); y <= Math.floor(maxY); y++) {
    svg.appendChild(svgEl("line", { x1: padL, y1: sy(y), x2: padL + W, y2: sy(y), stroke: border, "stroke-width": y === 0 ? 1.4 : 0.5 }));
  }

  // Path polyline
  const polyPts = pts.map((p) => `${sx(p.e3)},${sy(p.e5)}`).join(" ");
  svg.appendChild(svgEl("polyline", { points: polyPts, fill: "none", stroke: indigo, "stroke-width": 2.3 }));

  // Holonomy gap arrow from start (0,0) to end (e3, e5)
  const last = pts[pts.length - 1];
  svg.appendChild(svgEl("line", {
    x1: sx(0), y1: sy(0), x2: sx(last.e3), y2: sy(last.e5),
    stroke: accent, "stroke-width": 2.8, "stroke-dasharray": "5 3",
  }));

  pts.forEach((p, i) => {
    const isEnd = i === pts.length - 1;
    const isStart = i === 0;
    svg.appendChild(svgEl("circle", {
      cx: sx(p.e3), cy: sy(p.e5), r: isEnd || isStart ? 6 : 3.8,
      fill: isEnd ? accent : isStart ? sage : indigo, stroke: cssVar("--surface"), "stroke-width": 1.3,
    }));
    if (isStart || isEnd || pts.length <= 12) {
      svg.appendChild(svgEl("text", {
        x: sx(p.e3) + 8, y: sy(p.e5) - 6, "font-size": 10, "font-family": "var(--mono)",
        fill: isEnd ? accent : ink, "font-weight": isEnd || isStart ? 700 : 400,
      }, isStart ? "0: start" : isEnd ? `${i}: (${p.e3},${p.e5})` : `${i}`));
    }
  });

  svg.appendChild(svgEl("text", { x: padL + W / 2, y: 374, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: muted }, "Prime-3 exponent e₃ (pure fifths)"));
  svg.appendChild(svgEl("text", {
    x: 15, y: padT + H / 2, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: muted,
    transform: `rotate(-90 15 ${padT + H / 2})`,
  }, "Prime-5 exponent e₅ (pure major thirds)"));
  svg.appendChild(svgEl("text", { x: padL, y: 22, "font-size": 11, "font-family": "var(--mono)", fill: accent, "font-weight": 700 },
    `Holonomy Δ = ${data.signed_drift_cents >= 0 ? "+" : ""}${data.signed_drift_cents.toFixed(3)}¢ (${data.comma_ratio})`));
}

async function runTonnetz() {
  const word = $("#tn-word").value.trim() || "PLPLPL";
  const root_pc = parseInt($("#tn-root").value, 10);
  const mode = $("#tn-mode").value;
  const system = $("#tn-tuning").value || "equal-12";
  const data = await ask({ op: "tonnetz", word, root_pc, mode, system, ref_hz: 261.6255653 });
  lastTonnetz = data;

  setStats($("#tn-stats"), [
    ["12-TET Closed", data.closed_in_12tet ? "YES" : "OPEN", data.closed_in_12tet ? "sage" : "amber"],
    ["Exact Drift", `${data.signed_drift_cents >= 0 ? "+" : ""}${data.signed_drift_cents.toFixed(2)}¢`, Math.abs(data.signed_drift_cents) > 0.01 ? "accent" : "sage"],
    ["U(1) Phase", `${data.holonomy_phase_rad.toFixed(4)} rad`, ""],
    ["Exact Ratio", data.comma_ratio, "accent"],
  ]);
  $("#tn-comma-box").textContent = `5-Limit Holonomy: ${data.comma_name} | Net exponent shift (e₂, e₃, e₅) = (${data.net_shift.join(", ")})`;

  renderTonnetzSVG(data);
  renderHolonomySVG(data);

  const tbl = $("#tn-table");
  tbl.innerHTML =
    `<thead><tr><th>Step</th><th>Triad</th><th>5-Limit (e₂,e₃,e₅)</th><th>Drift (¢)</th><th>VL L₁ (¢)</th><th>Contrary</th><th>5-Limit Roughness</th><th>${data.system} Roughness</th><th>Audition</th></tr></thead><tbody>` +
    data.path
      .map(
        (s, i) => `<tr class="clickable" data-step="${i}">
          <td>${s.step}</td><td><strong>${s.name}</strong></td>
          <td>(${s.root_e2}, ${s.root_e3}, ${s.root_e5})</td>
          <td>${s.signed_drift_cents >= 0 ? "+" : ""}${s.signed_drift_cents.toFixed(2)}</td>
          <td>${i === 0 ? "—" : s.vl_l1_cents.toFixed(0)}</td>
          <td>${i === 0 ? "—" : (s.vl_contrary_fraction * 100).toFixed(0) + "%"}</td>
          <td>${s.ji_roughness.toFixed(4)}</td>
          <td>${s.tuning_roughness.toFixed(4)}</td>
          <td><button class="btn small tn-hear" data-idx="${i}">Hear</button></td>
        </tr>`
      )
      .join("") +
    `</tbody>`;

  $$(".tn-hear").forEach((btn) => {
    btn.addEventListener("click", (e) => {
      e.stopPropagation();
      const idx = parseInt(btn.dataset.idx, 10);
      playHarmonicChord(data.path[idx].ji_hz, 0.95);
    });
  });
}

function playTonnetzSequence(useJI) {
  if (!lastTonnetz) return;
  stopAudio();
  lastTonnetz.path.forEach((step, idx) => {
    const id = setTimeout(() => {
      playHarmonicChord(useJI ? step.ji_hz : step.tuning_hz, 0.72);
    }, idx * 640);
    activeTimers.push(id);
  });
}

// ============================================================================
// 2. ROUGHNESS & HISTORICAL TUNINGS
// ============================================================================
async function runRoughness() {
  const sysA = $("#rg-sys-a").value || "meantone-1/4";
  const sysB = $("#rg-sys-b").value || "pythagorean";
  const ref = parseFloat($("#rg-ref").value) || 261.6255653;
  const nPartials = parseInt($("#rg-partials").value, 10);
  $("#rg-partials-val").textContent = String(nPartials);

  const [a, b] = await Promise.all([
    ask({ op: "roughness", system: sysA, ref_hz: ref, samples: 241, n_partials: nPartials }),
    ask({ op: "roughness", system: sysB, ref_hz: ref, samples: 241, n_partials: nPartials }),
  ]);

  setStats($("#rg-stats"), [
    ["Mean 5th Rough.", a.mean_fifth_roughness.toFixed(4), ""],
    ["Mean M3 Rough.", a.mean_major_third_roughness.toFixed(4), "sage"],
    ["Wolf 5th Rough.", a.wolf_roughness.toFixed(4), "accent"],
    ["Degrees / Octave", String(a.degrees.length), ""],
  ]);

  const svg = $("#svg-roughness");
  svg.innerHTML = "";
  const padL = 56, padR = 24, padT = 26, padB = 46;
  const W = 980 - padL - padR, H = 340 - padT - padB;
  const maxR = Math.max(0.05, ...a.curve_roughness) * 1.12;
  const sx = (c) => padL + (c / 1200) * W;
  const sy = (r) => padT + H - (r / maxR) * H;
  const ink = cssVar("--ink"), muted = cssVar("--muted"), border = cssVar("--border");
  const accent = cssVar("--accent"), indigo = cssVar("--indigo");

  for (let c = 0; c <= 1200; c += 100) {
    svg.appendChild(svgEl("line", { x1: sx(c), y1: padT, x2: sx(c), y2: padT + H, stroke: border, "stroke-width": c % 300 === 0 ? 1 : 0.45 }));
    svg.appendChild(svgEl("text", { x: sx(c), y: padT + H + 18, "text-anchor": "middle", "font-size": 10, "font-family": "var(--mono)", fill: muted }, `${c}¢`));
  }

  // Curve
  const pts = a.curve_cents.map((c, i) => `${sx(c)},${sy(a.curve_roughness[i])}`).join(" ");
  svg.appendChild(svgEl("polyline", { points: pts, fill: "none", stroke: ink, "stroke-width": 1.8, "stroke-opacity": 0.78 }));

  // Comparison B pins (indigo)
  b.degrees.forEach((d) => {
    svg.appendChild(svgEl("line", { x1: sx(d.cents), y1: padT + H, x2: sx(d.cents), y2: sy(d.roughness), stroke: indigo, "stroke-width": 1.2, "stroke-dasharray": "3 2", "stroke-opacity": 0.65 }));
    svg.appendChild(svgEl("circle", { cx: sx(d.cents), cy: sy(d.roughness), r: 3.6, fill: indigo, "fill-opacity": 0.7 }));
  });

  // Primary A pins (plum, clickable to hear!)
  a.degrees.forEach((d) => {
    svg.appendChild(svgEl("line", { x1: sx(d.cents), y1: padT + H, x2: sx(d.cents), y2: sy(d.roughness), stroke: accent, "stroke-width": 1.8 }));
    const dot = svgEl("circle", { cx: sx(d.cents), cy: sy(d.roughness), r: 5.5, fill: accent, stroke: cssVar("--surface"), "stroke-width": 1.4, style: "cursor:pointer" });
    dot.addEventListener("click", () => playHarmonicChord([ref, d.hz], 0.95));
    svg.appendChild(dot);
    if (d.name) {
      svg.appendChild(svgEl("text", { x: sx(d.cents), y: sy(d.roughness) - 9, "text-anchor": "middle", "font-size": 10, "font-family": "var(--mono)", fill: accent, "font-weight": 700 }, d.name));
    }
  });

  svg.appendChild(svgEl("text", { x: padL, y: 16, "font-size": 11, "font-family": "var(--mono)", fill: accent, "font-weight": 700 }, `Primary: ${a.tuning_name}   |   Overlay: ${b.tuning_name}`));

  $("#rg-table").innerHTML =
    `<thead><tr><th>#</th><th>Degree</th><th>Exact Algebraic Form</th><th>Cents</th><th>Frequency (Hz)</th><th>Dyad Roughness</th><th>Audition</th></tr></thead><tbody>` +
    a.degrees
      .map(
        (d, i) => `<tr class="clickable">
          <td>${i}</td><td><strong>${d.name || "d" + i}</strong></td>
          <td>${d.form || "measured"}</td>
          <td>${d.cents.toFixed(3)}¢</td>
          <td>${d.hz.toFixed(2)} Hz</td>
          <td>${d.roughness.toFixed(4)}</td>
          <td><button class="btn small rg-hear" data-hz="${d.hz}">Hear Dyad</button></td>
        </tr>`
      )
      .join("") +
    `</tbody>`;

  $$(".rg-hear").forEach((btn) => {
    btn.addEventListener("click", () => playHarmonicChord([ref, parseFloat(btn.dataset.hz)], 0.9));
  });
}

// ============================================================================
// 3. EUCLIDEAN POLYRHYTHM & PHASE LATTICE
// ============================================================================
let lastRhythm = null;
let rhythmInterval = null;

async function runRhythm() {
  const k1 = parseInt($("#rh-k1").value, 10), n1 = parseInt($("#rh-n1").value, 10), r1 = parseInt($("#rh-r1").value, 10);
  const k2 = parseInt($("#rh-k2").value, 10), n2 = parseInt($("#rh-n2").value, 10), r2 = parseInt($("#rh-r2").value, 10);
  const dn2 = parseInt($("#rh-dn2").value, 10) || 1, dd2 = parseInt($("#rh-dd2").value, 10) || 1;

  const data = await ask({
    op: "rhythm",
    cycles: [
      { name: `Outer E(${k1},${n1})`, k: Math.min(k1, n1), n: n1, rotation: r1, duration_num: 1, duration_den: 1 },
      { name: `Inner E(${k2},${n2})`, k: Math.min(k2, n2), n: n2, rotation: r2, duration_num: dn2, duration_den: dd2 },
    ],
  });
  lastRhythm = data;

  const poly = data.polyrhythm;
  setStats($("#rh-stats"), [
    ["Exact LCM Period", poly.cycle_duration_exact + " beats", "accent"],
    ["Total Events", String(poly.total_events), ""],
    ["Coincidences", String(poly.coincidence_count), "sage"],
    ["Evenness (A/B)", `${data.cycles[0].evenness_ratio.toFixed(3)} / ${data.cycles[1].evenness_ratio.toFixed(3)}`, "sage"],
  ]);

  // Concentric wheel SVG
  const svg = $("#svg-rhythm");
  svg.innerHTML = "";
  const cx = 230, cy = 205;
  const radii = [152, 98];
  const colors = [cssVar("--accent"), cssVar("--indigo")];
  const border = cssVar("--border"), surface = cssVar("--surface"), muted = cssVar("--muted");

  data.cycles.forEach((cyc, ci) => {
    const R = radii[ci];
    const col = colors[ci];
    svg.appendChild(svgEl("circle", { cx, cy, r: R, fill: "none", stroke: border, "stroke-width": 1.3 }));
    const onPts = [];
    for (let i = 0; i < cyc.steps; i++) {
      const ang = -Math.PI / 2 + (2 * Math.PI * i) / cyc.steps;
      const x = cx + R * Math.cos(ang);
      const y = cy + R * Math.sin(ang);
      if (cyc.bits[i]) onPts.push(`${x},${y}`);
    }
    if (onPts.length >= 2) {
      svg.appendChild(svgEl("polygon", {
        points: onPts.join(" "),
        fill: col, "fill-opacity": 0.14, stroke: col, "stroke-width": 2.0,
      }));
    }
    for (let i = 0; i < cyc.steps; i++) {
      const ang = -Math.PI / 2 + (2 * Math.PI * i) / cyc.steps;
      const x = cx + R * Math.cos(ang);
      const y = cy + R * Math.sin(ang);
      svg.appendChild(svgEl("circle", {
        cx: x, cy: y, r: cyc.bits[i] ? 6.5 : 3.2,
        fill: cyc.bits[i] ? col : surface, stroke: cyc.bits[i] ? surface : muted, "stroke-width": 1.4,
      }));
    }
  });
  svg.appendChild(svgEl("text", { x: cx, y: cy + 4, "text-anchor": "middle", "font-size": 12, "font-family": "var(--mono)", fill: muted }, `LCM = ${poly.cycle_duration_exact}`));

  // Rational LCM Phase Coincidence Timeline SVG
  const lsvg = $("#svg-polylattice");
  lsvg.innerHTML = "";
  const padL = 48, padR = 22, padT = 36, padB = 46;
  const W = 540 - padL - padR, H = 400 - padT - padB;
  const T = Math.max(0.001, poly.cycle_duration_float);
  const sx = (t) => padL + (t / T) * W;
  const amber = cssVar("--amber");

  // Voice tracks
  const yTrack = [padT + 85, padT + 205];
  lsvg.appendChild(svgEl("line", { x1: padL, y1: yTrack[0], x2: padL + W, y2: yTrack[0], stroke: border, "stroke-width": 1.4 }));
  lsvg.appendChild(svgEl("line", { x1: padL, y1: yTrack[1], x2: padL + W, y2: yTrack[1], stroke: border, "stroke-width": 1.4 }));
  lsvg.appendChild(svgEl("text", { x: 10, y: yTrack[0] + 4, "font-size": 11, "font-family": "var(--mono)", fill: colors[0], "font-weight": 700 }, "A"));
  lsvg.appendChild(svgEl("text", { x: 10, y: yTrack[1] + 4, "font-size": 11, "font-family": "var(--mono)", fill: colors[1], "font-weight": 700 }, "B"));

  poly.events.forEach((ev) => {
    const x = sx(ev.time_float);
    const coinc = ev.voices.length === 2;
    if (coinc) {
      lsvg.appendChild(svgEl("line", { x1: x, y1: padT + 25, x2: x, y2: padT + H - 20, stroke: amber, "stroke-width": 2.4, "stroke-dasharray": "4 2" }));
    }
    ev.voices.forEach((v) => {
      lsvg.appendChild(svgEl("circle", {
        cx: x, cy: yTrack[v], r: coinc ? 7 : 5,
        fill: coinc ? amber : colors[v], stroke: surface, "stroke-width": 1.3,
      }));
    });
  });
  lsvg.appendChild(svgEl("text", { x: padL, y: 20, "font-size": 11, "font-family": "var(--mono)", fill: muted }, `Exact Rational Phase Lattice [0, ${poly.cycle_duration_exact}) — ${poly.coincidence_count} exact coincidences`));

  $("#rh-table").innerHTML =
    `<thead><tr><th>Cycle</th><th>Pattern</th><th>IOIs</th><th>Evenness</th><th>Chord Sum</th><th>IOI Entropy (bits)</th><th>Syncopation (LHL)</th><th>Complement Dual</th></tr></thead><tbody>` +
    data.cycles
      .map(
        (c) => `<tr><td><strong>${c.name}</strong></td><td><code>${c.pattern}</code></td><td>[${c.iois.join(", ")}]</td><td>${c.evenness_ratio.toFixed(4)}</td><td>${c.chord_distance_sum.toFixed(3)}</td><td>${c.ioi_entropy_bits.toFixed(3)}</td><td>${c.syncopation_lhl}</td><td>${c.complement_is_euclidean_necklace ? "Exact E(n−k,n)" : "Non-Euclidean"}</td></tr>`
      )
      .join("") +
    `</tbody>`;
}

function playPolyrhythm() {
  if (!lastRhythm) return;
  stopPolyrhythm();
  const poly = lastRhythm.polyrhythm;
  const beatMs = 1500;
  const totalMs = Math.max(800, poly.cycle_duration_float * beatMs);
  const scheduleLoop = () => {
    poly.events.forEach((ev) => {
      const id = setTimeout(() => {
        if (ev.voices.includes(0)) playPercClick(523.25, 0.08, 0.2);
        if (ev.voices.includes(1)) playPercClick(329.63, 0.09, 0.2);
      }, ev.time_float * beatMs);
      activeTimers.push(id);
    });
  };
  scheduleLoop();
  rhythmInterval = setInterval(scheduleLoop, totalMs);
}

function stopPolyrhythm() {
  if (rhythmInterval) { clearInterval(rhythmInterval); rhythmInterval = null; }
  stopAudio();
}

// ============================================================================
// 4. COUNTERPOINT & CONTRAPUNTAL BRAIDS
// ============================================================================
const CP_PRESETS = {
  fux: { cf: "62,65,64,62,67,65,69,67,65,64,62", cp: "69,69,67,69,71,72,72,71,74,73,74", extra: "" },
  faults: { cf: "60,62,64,62,60", cp: "67,69,76,68,72", extra: "" },
  delta3: { cf: "60,65,70,70", cp: "64,62,62,68", extra: "67,68,66,64" },
  cancel: { cf: "60,68,60", cp: "64,62,68", extra: "" },
  weave4: { cf: "55,60,64,62,55", cp: "60,57,60,66,60", extra: "64,66,57,60,64\n67,64,69,64,67" },
};
let lastCPVoices = [];

function parseCSVInts(s) {
  return s.split(",").map((x) => parseInt(x.trim(), 10)).filter((x) => Number.isFinite(x));
}

async function runCounterpoint() {
  const cf = parseCSVInts($("#cp-cf").value);
  const cp = parseCSVInts($("#cp-cp").value);
  const extraLines = $("#cp-extra").value.trim().split(/\n+/).map((l) => parseCSVInts(l)).filter((v) => v.length === cf.length);
  const voices = [cf, cp, ...extraLines];
  lastCPVoices = voices;

  const data = await ask({ op: "counterpoint", cantus_firmus: cf, counterpoint: cp, voices, forbid_crossing: true });
  const fs = data.first_species;
  const br = data.braid;

  setStats($("#cp-stats"), [
    ["First Species", fs.strict_valid ? "VALID" : `${fs.violations.length} FAULTS`, fs.strict_valid ? "sage" : "accent"],
    ["Contrary Ratio", (fs.contrary_motion_ratio * 100).toFixed(0) + "%", ""],
    ["Artin Braid", br.word_str, br.is_trivial ? "sage" : "accent"],
    ["Writhe / Pure", `${br.writhe >= 0 ? "+" : ""}${br.writhe} · ${br.is_pure ? "Pure" : "Perm"}`, ""],
  ]);

  $("#cp-violations").textContent = fs.violations.length
    ? fs.violations.map((v) => `[Step ${v.step}] ${v.message}`).join(" | ")
    : `Zero strict first-species violations across ${cf.length} steps. Dehornoy reduced braid word: [${br.reduced_word.join(", ") || "1 (trivial)"}].`;

  // Score SVG
  const svg = $("#svg-score");
  svg.innerHTML = "";
  const padL = 44, padR = 24, padT = 26, padB = 38;
  const W = 600 - padL - padR, H = 360 - padT - padB;
  const allP = voices.flat();
  const minP = Math.min(...allP) - 2, maxP = Math.max(...allP) + 2;
  const T = cf.length;
  const sx = (i) => padL + (T > 1 ? (i / (T - 1)) * W : W / 2);
  const sy = (p) => padT + H - ((p - minP) / Math.max(1, maxP - minP)) * H;
  const palette = [cssVar("--indigo"), cssVar("--accent"), cssVar("--sage"), cssVar("--amber")];
  const border = cssVar("--border"), muted = cssVar("--muted"), surface = cssVar("--surface"), danger = cssVar("--danger");

  for (let p = minP; p <= maxP; p += 2) {
    svg.appendChild(svgEl("line", { x1: padL, y1: sy(p), x2: padL + W, y2: sy(p), stroke: border, "stroke-width": p % 12 === 0 ? 1.1 : 0.4 }));
  }
  const violSteps = new Set(fs.violations.map((v) => v.step));
  voices.forEach((line, vi) => {
    const col = palette[vi % palette.length];
    const pts = line.map((p, i) => `${sx(i)},${sy(p)}`).join(" ");
    svg.appendChild(svgEl("polyline", { points: pts, fill: "none", stroke: col, "stroke-width": 2.4 }));
    line.forEach((p, i) => {
      if (vi <= 1 && violSteps.has(i)) {
        svg.appendChild(svgEl("circle", { cx: sx(i), cy: sy(p), r: 10, fill: "none", stroke: danger, "stroke-width": 2 }));
      }
      svg.appendChild(svgEl("circle", { cx: sx(i), cy: sy(p), r: 4.8, fill: col, stroke: surface, "stroke-width": 1.2 }));
    });
  });
  for (let i = 0; i < T; i++) {
    svg.appendChild(svgEl("text", { x: sx(i), y: padT + H + 20, "text-anchor": "middle", "font-size": 10, "font-family": "var(--mono)", fill: muted }, `t${i}`));
  }

  // Artin Braid SVG (smooth Bezier crossing ribbons with genuine over/under gaps!)
  const bsvg = $("#svg-braid");
  bsvg.innerHTML = "";
  const m = br.strands;
  const word = br.word;
  const bx0 = 42, bx1 = 398, by0 = 60, by1 = 300;
  const laneY = (r) => by0 + (m > 1 ? (r / (m - 1)) * (by1 - by0) : (by1 - by0) / 2);
  const segs = Math.max(1, word.length);
  const segW = (bx1 - bx0) / segs;

  let strandAt = Array.from({ length: m }, (_, i) => i);
  if (word.length === 0) {
    for (let r = 0; r < m; r++) {
      bsvg.appendChild(svgEl("line", { x1: bx0, y1: laneY(r), x2: bx1, y2: laneY(r), stroke: palette[r % palette.length], "stroke-width": 3.5 }));
      bsvg.appendChild(svgEl("text", { x: bx0 - 16, y: laneY(r) + 4, "font-size": 11, "font-family": "var(--mono)", fill: palette[r % palette.length] }, `v${r}`));
    }
  } else {
    for (let r = 0; r < m; r++) {
      bsvg.appendChild(svgEl("text", { x: bx0 - 22, y: laneY(r) + 4, "font-size": 11, "font-family": "var(--mono)", fill: palette[r % palette.length] }, `v${r}`));
    }
    word.forEach((gen, si) => {
      const xL = bx0 + si * segW;
      const xR = xL + segW;
      const xm = (xL + xR) / 2;
      const idx = Math.abs(gen) - 1;
      const posOver = gen > 0 ? idx : idx + 1;
      const posUnder = gen > 0 ? idx + 1 : idx;

      // Non-crossing strands
      for (let r = 0; r < m; r++) {
        if (r === idx || r === idx + 1) continue;
        bsvg.appendChild(svgEl("line", { x1: xL, y1: laneY(r), x2: xR, y2: laneY(r), stroke: palette[strandAt[r] % palette.length], "stroke-width": 3.5 }));
      }
      // Under strand first
      const yU0 = laneY(posUnder), yU1 = laneY(posOver);
      bsvg.appendChild(svgEl("path", {
        d: `M ${xL} ${yU0} C ${xm} ${yU0}, ${xm} ${yU1}, ${xR} ${yU1}`,
        fill: "none", stroke: palette[strandAt[posUnder] % palette.length], "stroke-width": 3.5,
      }));
      // Background halo gap + Over strand on top
      const yO0 = laneY(posOver), yO1 = laneY(posUnder);
      const dOver = `M ${xL} ${yO0} C ${xm} ${yO0}, ${xm} ${yO1}, ${xR} ${yO1}`;
      bsvg.appendChild(svgEl("path", { d: dOver, fill: "none", stroke: cssVar("--bg"), "stroke-width": 10 }));
      bsvg.appendChild(svgEl("path", { d: dOver, fill: "none", stroke: palette[strandAt[posOver] % palette.length], "stroke-width": 3.5 }));
      bsvg.appendChild(svgEl("text", { x: xm, y: by1 + 32, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: muted }, `σ${idx + 1}${gen < 0 ? "⁻¹" : ""}`));

      const tmp = strandAt[idx];
      strandAt[idx] = strandAt[idx + 1];
      strandAt[idx + 1] = tmp;
    });
  }
  bsvg.appendChild(svgEl("text", { x: 20, y: 26, "font-size": 11, "font-family": "var(--mono)", fill: muted }, `Word: ${br.word_str} · Perm: [${br.permutation.join(",")}] · Trivial: ${br.is_trivial}`));

  $("#cp-table").innerHTML =
    `<thead><tr><th>Step</th><th>CF MIDI</th><th>CP MIDI</th><th>Δ Semitones</th><th>Motion To Next</th></tr></thead><tbody>` +
    cf
      .map(
        (c, i) => `<tr><td>${i}</td><td>${c}</td><td>${cp[i]}</td><td>${cp[i] - c} (mod 12 = ${Math.abs(cp[i] - c) % 12})</td><td>${i < fs.motions.length ? fs.motions[i] : "cadence"}</td></tr>`
      )
      .join("") +
    `</tbody>`;
}

// ============================================================================
// 5. FOUR-LANGUAGE ROSETTA LOOM (ADR 0282)
// ============================================================================
async function runRosetta() {
  const system_id = $("#rs-system").value || "H01";
  const src = parseInt($("#rs-src").value, 10);
  const hub = parseInt($("#rs-hub").value, 10);
  const dst = parseInt($("#rs-dst").value, 10);

  const data = await ask({ op: "rosetta", system_id, src, dst, hub });
  const c = data.compilation;

  setStats($("#rs-stats"), [
    ["Direct Fidelity", (c.direct_fidelity * 100).toFixed(1) + "%", "sage"],
    ["Star Hub Fidelity", (c.hub_fidelity * 100).toFixed(1) + "%", c.transit_amplification > 1e-6 ? "amber" : "sage"],
    ["Transit Amplif.", "+" + (c.transit_amplification * 100).toFixed(1) + "%", c.transit_amplification > 1e-6 ? "accent" : "sage"],
    ["MCF-IR Fidelity", (c.mcf_fidelity * 100).toFixed(1) + "%", "sage"],
  ]);
  $("#rs-crt").textContent = `MCF-IR Exact CRT Prime Signature (int_trace = ${data.system.int_trace}): mod (2, 3, 5, 7) = (${data.system.crt_residues.join(", ")}) | Triangle 2-Cocycle = ${c.triangle_cocycle.toFixed(4)}`;

  // 10-Fiber Polar Loom SVG
  const svg = $("#svg-rosetta");
  svg.innerHTML = "";
  const cx = 280, cy = 192, R = 132;
  const fnames = data.fiber_names;
  const border = cssVar("--border"), muted = cssVar("--muted"), accent = cssVar("--accent"), sage = cssVar("--sage"), amber = cssVar("--amber");

  [0.25, 0.5, 0.75, 1.0].forEach((r) => {
    svg.appendChild(svgEl("circle", { cx, cy, r: R * r, fill: "none", stroke: border, "stroke-width": 0.7 }));
  });
  fnames.forEach((fn, i) => {
    const ang = -Math.PI / 2 + (2 * Math.PI * i) / 10;
    svg.appendChild(svgEl("line", { x1: cx, y1: cy, x2: cx + R * Math.cos(ang), y2: cy + R * Math.sin(ang), stroke: border, "stroke-width": 0.6 }));
    svg.appendChild(svgEl("text", {
      x: cx + (R + 22) * Math.cos(ang), y: cy + (R + 22) * Math.sin(ang) + 4,
      "text-anchor": "middle", "font-size": 10.5, "font-family": "var(--mono)", fill: muted, "font-weight": 600,
    }, fn));
  });

  const drawPoly = (vals, col, fillOp, dash = "none") => {
    const pts = vals.map((v, i) => {
      const ang = -Math.PI / 2 + (2 * Math.PI * i) / 10;
      const rr = R * Math.max(0, Math.min(1, v));
      return `${cx + rr * Math.cos(ang)},${cy + rr * Math.sin(ang)}`;
    }).join(" ");
    svg.appendChild(svgEl("polygon", { points: pts, fill: col, "fill-opacity": fillOp, stroke: col, "stroke-width": 2.2, "stroke-dasharray": dash }));
  };

  drawPoly(data.system.fibers, accent, 0.16);
  drawPoly(c.direct_out, sage, 0.22);
  drawPoly(c.hub_out, amber, 0.18, "4 3");

  // Single-language retention bar chart SVG
  const bsvg = $("#svg-langbars");
  bsvg.innerHTML = "";
  const bw = 72, gap = 26, baseY = 305, maxH = 225;
  const cols = [cssVar("--accent"), cssVar("--indigo"), cssVar("--sage"), cssVar("--amber")];
  data.projections.forEach((p, i) => {
    const x = 52 + i * (bw + gap);
    const h = p.retained_energy_share * maxH;
    bsvg.appendChild(svgEl("rect", { x, y: baseY - h, width: bw, height: h, rx: 4, fill: cols[i], "fill-opacity": 0.85 }));
    bsvg.appendChild(svgEl("text", { x: x + bw / 2, y: baseY - h - 8, "text-anchor": "middle", "font-size": 12, "font-family": "var(--mono)", fill: cols[i], "font-weight": 700 }, (p.retained_energy_share * 100).toFixed(1) + "%"));
    bsvg.appendChild(svgEl("text", { x: x + bw / 2, y: baseY + 20, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: cssVar("--ink") }, p.lang));
  });
  bsvg.appendChild(svgEl("line", { x1: 36, y1: baseY, x2: 430, y2: baseY, stroke: border, "stroke-width": 1.2 }));
  bsvg.appendChild(svgEl("text", { x: 230, y: 28, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: muted }, `Energy Retained by Single Pure Language (${data.system.id})`));

  $("#rs-table").innerHTML =
    `<thead><tr><th>Architecture</th><th>Codecs</th><th>Mean Fidelity (32 Sys)</th><th>Non-Hub Transit Amp.</th><th>Max Transit Amp.</th><th>Round-Trip Fidelity</th><th>Triangle 2-Cocycle</th></tr></thead><tbody>` +
    data.architectures_32_systems
      .map(
        (a) => `<tr class="${a.arch_name === "Hybrid_MCF_IR" ? "highlight-row" : ""}">
          <td><strong>${a.arch_name}</strong></td>
          <td>${a.compiler_count}</td>
          <td>${(a.mean_pairwise_fidelity * 100).toFixed(2)}%</td>
          <td>+${(a.mean_non_hub_amplification * 100).toFixed(2)}%</td>
          <td>+${(a.max_non_hub_amplification * 100).toFixed(2)}%</td>
          <td>${(a.mean_round_trip_fidelity * 100).toFixed(2)}%</td>
          <td>${a.mean_triangle_cocycle.toFixed(4)}</td>
        </tr>`
      )
      .join("") +
    `</tbody>`;
}

// ============================================================================
// 6. REFLECTIVE AESTHETIC JUDGMENT & HUMAN–AI ALIGNMENT CHAMBER
// ============================================================================
const AESTHETIC_WORKS = [
  { id: "W1", title: "Bach / Fux Dorian Counterpoint", registers: [0.96, 0.62, 0.91, 0.58, 0.76], grade: "A", human_endorsed: true },
  { id: "W2", title: "Coltrane Hexatonic Cycle (PL)³", registers: [0.84, 0.97, 0.74, 0.90, 0.85], grade: "A", human_endorsed: true },
  { id: "W3", title: "Quarter-Comma Meantone Wolf",    registers: [0.78, 0.88, 0.65, 0.96, 0.81], grade: "A", human_endorsed: true },
  { id: "W4", title: "West African Bembé × Aksak",     registers: [0.91, 0.85, 0.84, 0.72, 0.94], grade: "A", human_endorsed: true },
  { id: "W5", title: "Four-Language MCF-IR Compiler",  registers: [0.98, 0.82, 0.70, 0.64, 0.97], grade: "A", human_endorsed: true },
  { id: "W6", title: "Scalar-Collapsed Optimization",  registers: [0.72, 0.45, 0.60, 0.35, 0.40], grade: "C", human_endorsed: false },
];

const REGISTER_NAMES = ["Formal Parsimony", "Cyclic Holonomy Depth", "Sensory Balance", "Beiju / Rupture Salience", "Epistemic Openness"];

// Antigravity's own explicit Grade-C pairwise judgment over W1..W6 (honestly declared, mixed gradient + contextual curl!)
// Reflects: loves formal unity (W5, W1), deeply drawn to tragic/cyclic tension (W2, W3) and plural polyrhythm (W4),
// and strongly rejects scalar collapse (W6), while keeping an authentic creative tension cycle W2 > W4 > W5 > W2!
const ANTIGRAVITY_MATRIX = [
  [ 0,  0,  1,  0, -1,  2],
  [ 0,  0,  1,  1, -1,  2],
  [-1, -1,  0, -1, -1,  2],
  [ 0, -1,  1,  0,  1,  2],
  [ 1,  1,  1, -1,  0,  2],
  [-2, -2, -2, -2, -2,  0],
];

const USER_PRESETS = {
  exploratory: [
    [ 0, -1,  1,  0, -1,  2],
    [ 1,  0,  1,  1,  0,  2],
    [-1, -1,  0, -1, -1,  2],
    [ 0, -1,  1,  0,  1,  2],
    [ 1,  0,  1, -1,  0,  2],
    [-2, -2, -2, -2, -2,  0],
  ],
  formalist: [
    [ 0,  1,  2,  1, -1,  3],
    [-1,  0,  1,  0, -2,  2],
    [-2, -1,  0, -1, -3,  1],
    [-1,  0,  1,  0, -2,  2],
    [ 1,  2,  3,  2,  0,  4],
    [-3, -2, -1, -2, -4,  0],
  ],
  condorcet: [
    [ 0,  2, -2,  2, -2,  1],
    [-2,  0,  2, -2,  2,  1],
    [ 2, -2,  0,  2, -2,  1],
    [-2,  2, -2,  0,  2,  1],
    [ 2, -2,  2, -2,  0,  1],
    [-1, -1, -1, -1, -1,  0],
  ],
  antigravity: ANTIGRAVITY_MATRIX.map((r) => r.slice()),
};

let userMatrix = USER_PRESETS.exploratory.map((r) => r.slice());

function renderPairMatrix() {
  const wrap = $("#aj-matrix-wrap");
  let html = `<table class="pair-grid"><thead><tr><th class="row-hdr">Row ≻ Col (Click Cell)</th>`;
  AESTHETIC_WORKS.forEach((w) => { html += `<th title="${w.title}">${w.id}</th>`; });
  html += `</tr></thead><tbody>`;
  AESTHETIC_WORKS.forEach((wi, i) => {
    html += `<tr><th class="row-hdr">${wi.id} · ${wi.title}</th>`;
    AESTHETIC_WORKS.forEach((wj, j) => {
      if (i === j) {
        html += `<td class="pair-cell diag">—</td>`;
      } else {
        const v = userMatrix[i][j];
        const cls = v > 0 ? "win" : v < 0 ? "lose" : "tie";
        const sym = v > 0 ? `≻ (+${v})` : v < 0 ? `≺ (${v})` : "≈ (0)";
        html += `<td class="pair-cell ${cls}" data-i="${i}" data-j="${j}">${sym}</td>`;
      }
    });
    html += `</tr>`;
  });
  html += `</tbody></table>`;
  wrap.innerHTML = html;

  $$(".pair-cell[data-i]").forEach((td) => {
    td.addEventListener("click", () => {
      const i = parseInt(td.dataset.i, 10), j = parseInt(td.dataset.j, 10);
      // Cycle: +1 -> +2 -> 0 -> -1 -> -2 -> +1
      const cur = userMatrix[i][j];
      const next = cur === 1 ? 2 : cur === 2 ? 0 : cur === 0 ? -1 : cur === -1 ? -2 : 1;
      userMatrix[i][j] = next;
      userMatrix[j][i] = -next;
      renderPairMatrix();
      runAesthetics();
    });
  });
}

async function runAesthetics() {
  const payload = {
    works: AESTHETIC_WORKS,
    judge_a: userMatrix,
    judge_b: ANTIGRAVITY_MATRIX,
    quotient_tower: {
      q1: [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5],
      q2: [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1],
      q3: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    },
  };
  const [aes, vaf] = await Promise.all([
    ask({ op: "aesthetics", ...payload }),
    ask({ op: "values" }),
  ]);

  const al = aes.alignment;
  setStats($("#aj-align-stats"), [
    ["Gradient Align", al.gradient_cosine.toFixed(3), al.gradient_cosine > 0.7 ? "sage" : "amber"],
    ["Curl Align", al.curl_cosine.toFixed(3), al.curl_cosine >= 0 ? "sage" : "accent"],
    ["Kendall τ", al.kendall_tau.toFixed(3), ""],
    ["Crit. Asym.", al.criticality_asymmetry.toFixed(3), al.criticality_asymmetry > 0.25 ? "accent" : "sage"],
  ]);

  // Pareto SVG
  const psvg = $("#svg-pareto");
  psvg.innerHTML = "";
  const axX = parseInt($("#aj-axis-x").value, 10), axY = parseInt($("#aj-axis-y").value, 10);
  const padL = 52, padR = 24, padT = 26, padB = 42;
  const W = 500 - padL - padR, H = 330 - padT - padB;
  const sx = (v) => padL + ((v - 0.25) / 0.8) * W;
  const sy = (v) => padT + H - ((v - 0.25) / 0.8) * H;
  const border = cssVar("--border"), muted = cssVar("--muted"), accent = cssVar("--accent"), sage = cssVar("--sage"), ink = cssVar("--ink");

  for (let t = 0.4; t <= 1.01; t += 0.2) {
    psvg.appendChild(svgEl("line", { x1: sx(t), y1: padT, x2: sx(t), y2: padT + H, stroke: border, "stroke-width": 0.6 }));
    psvg.appendChild(svgEl("line", { x1: padL, y1: sy(t), x2: padL + W, y2: sy(t), stroke: border, "stroke-width": 0.6 }));
  }
  const frontSet = new Set(aes.pareto.frontier);
  AESTHETIC_WORKS.forEach((w, idx) => {
    const x = sx(w.registers[axX]), y = sy(w.registers[axY]);
    const isF = frontSet.has(idx);
    if (isF) {
      psvg.appendChild(svgEl("circle", { cx: x, cy: y, r: 11, fill: "none", stroke: accent, "stroke-width": 1.6 }));
    }
    psvg.appendChild(svgEl("circle", {
      cx: x, cy: y, r: 6.5,
      fill: isF ? accent : muted, "fill-opacity": isF ? 0.9 : 0.45,
      stroke: w.grade === "C" ? ink : cssVar("--surface"), "stroke-dasharray": w.grade === "C" ? "2 2" : "none", "stroke-width": 1.4,
    }));
    psvg.appendChild(svgEl("text", { x: x + 13, y: y + 4, "font-size": 10.5, "font-family": "var(--mono)", fill: isF ? ink : muted, "font-weight": isF ? 700 : 400 }, `${w.id} (${w.grade})`));
  });
  psvg.appendChild(svgEl("text", { x: padL + W / 2, y: 318, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: muted }, REGISTER_NAMES[axX]));
  psvg.appendChild(svgEl("text", { x: 16, y: padT + H / 2, "text-anchor": "middle", "font-size": 11, "font-family": "var(--mono)", fill: muted, transform: `rotate(-90 16 ${padT + H / 2})` }, REGISTER_NAMES[axY]));
  psvg.appendChild(svgEl("text", { x: padL, y: 16, "font-size": 10.5, "font-family": "var(--mono)", fill: sage }, `5D Pareto Frontier: ${aes.pareto.frontier.length}/${AESTHETIC_WORKS.length} undominated · Incomparability = ${(aes.pareto.incomparability_rate * 100).toFixed(0)}%`));

  // Hodge & Three-Step Quotient Tower SVG
  const hsvg = $("#svg-hodge");
  hsvg.innerHTML = "";
  const ja = aes.judge_a, jb = aes.judge_b, qt = aes.quotient_tower;
  const drawBar = (y, label, gRatio, cRatio) => {
    const bx = 135, bw = 340, bh = 26;
    hsvg.appendChild(svgEl("text", { x: bx - 8, y: y + 17, "text-anchor": "end", "font-size": 11, "font-family": "var(--mono)", fill: ink, "font-weight": 700 }, label));
    hsvg.appendChild(svgEl("rect", { x: bx, y, width: bw * gRatio, height: bh, rx: 3, fill: sage }));
    hsvg.appendChild(svgEl("rect", { x: bx + bw * gRatio, y, width: bw * cRatio, height: bh, rx: 3, fill: accent }));
    hsvg.appendChild(svgEl("text", { x: bx + 8, y: y + 17, "font-size": 10.5, "font-family": "var(--mono)", fill: "#fff", "font-weight": 700 }, gRatio > 0.16 ? `Grad ${(gRatio * 100).toFixed(1)}%` : ""));
    hsvg.appendChild(svgEl("text", { x: bx + bw - 8, y: y + 17, "text-anchor": "end", "font-size": 10.5, "font-family": "var(--mono)", fill: "#fff", "font-weight": 700 }, cRatio > 0.16 ? `Curl ${(cRatio * 100).toFixed(1)}%` : ""));
  };
  hsvg.appendChild(svgEl("text", { x: 18, y: 22, "font-size": 11, "font-family": "var(--mono)", fill: muted }, "Helmholtz–Hodge Energy Split (||Y||² = ||grad(s)||² + ||H||², Exact Orthogonality = 0.0)"));
  drawBar(36, "Your Judgment", ja.transitivity_ratio, ja.curl_ratio);
  drawBar(74, "Antigravity (C)", jb.transitivity_ratio, jb.curl_ratio);

  // Three-step quotient tower bars
  hsvg.appendChild(svgEl("text", { x: 18, y: 136, "font-size": 11, "font-family": "var(--mono)", fill: muted }, "Three-Step Aesthetic Quotient Residue H(ρ₁) < H(ρ₂) < H(ρ₃) (Huang TRJ-0206)"));
  const qLevels = [
    ["q₁ Individual", qt.residue_h1_bits, qt.blindness_rate_q1, cssVar("--indigo")],
    ["q₂ Co-Experience", qt.residue_h2_bits, qt.blindness_rate_q2, cssVar("--amber")],
    ["q₃ Verbal Label", qt.residue_h3_bits, qt.blindness_rate_q3, accent],
  ];
  qLevels.forEach(([lbl, bits, blind, col], i) => {
    const y = 152 + i * 38;
    const w = (bits / 4.0) * 320;
    hsvg.appendChild(svgEl("text", { x: 127, y: y + 16, "text-anchor": "end", "font-size": 10.5, "font-family": "var(--mono)", fill: ink }, lbl));
    hsvg.appendChild(svgEl("rect", { x: 135, y, width: w, height: 22, rx: 3, fill: col, "fill-opacity": 0.85 }));
    hsvg.appendChild(svgEl("text", { x: 142 + w, y: y + 15, "font-size": 10.5, "font-family": "var(--mono)", fill: col, "font-weight": 700 }, `${bits.toFixed(3)} bits (${(blind * 100).toFixed(0)}% blind)`));
  });

  // Top Condorcet cycle note
  const cycNote = ja.top_cycles.length
    ? `Strongest Condorcet cycle in your taste: (${AESTHETIC_WORKS[ja.top_cycles[0].i].id} → ${AESTHETIC_WORKS[ja.top_cycles[0].j].id} → ${AESTHETIC_WORKS[ja.top_cycles[0].k].id}) curl = ${ja.top_cycles[0].curl.toFixed(1)}`
    : "Your judgment is 100% transitive (zero Condorcet aesthetic cycles).";
  hsvg.appendChild(svgEl("text", { x: 18, y: 300, "font-size": 10.5, "font-family": "var(--mono)", fill: accent, "font-weight": 700 }, cycNote));

  // Bench-Capon VAF Audience Cards
  const vafList = $("#aj-vaf-list");
  vafList.innerHTML = vaf.audiences
    .map((a) => {
      const names = a.grounded_in.map((idx) => vaf.arg_names[idx]).join(", ");
      return `<div class="vaf-card"><div class="vaf-title">${a.name}</div><div class="vaf-body">Grounded IN: ${names || "∅"}<br>Attacks: ${a.successful_attacks} succeeded, ${a.blocked_attacks} blocked</div></div>`;
    })
    .join("");
}

async function sealAlignmentSession() {
  const res = await fetch("/api/seal", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({
      works: AESTHETIC_WORKS,
      judge_a: userMatrix,
      judge_b: ANTIGRAVITY_MATRIX,
      quotient_tower: {
        q1: [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5],
        q2: [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1],
        q3: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
      },
    }),
  });
  const data = await res.json();
  if (!data.ok) return;
  $("#aj-seal-box").textContent = `Sealed SHA-256: ${data.sha256.slice(0, 24)}… (downloaded JSON)`;
  const blob = new Blob([JSON.stringify(data, null, 2)], { type: "application/json" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = `aesthesis-alignment-${data.sha256.slice(0, 10)}.json`;
  a.click();
}

// ============================================================================
// Initialization & Event Wiring
// ============================================================================
async function init() {
  // Tabs
  $$(".tab").forEach((btn) => {
    btn.addEventListener("click", () => {
      $$(".tab").forEach((t) => t.classList.remove("active"));
      $$(".pane").forEach((p) => p.classList.remove("active"));
      btn.classList.add("active");
      $(`#pane-${btn.dataset.tab}`).classList.add("active");
    });
  });

  // Theme & audio controls
  $("#btn-theme").addEventListener("click", () => {
    document.body.classList.toggle("night");
    $("#btn-theme").textContent = document.body.classList.contains("night") ? "Day Mode" : "Night Mode";
    // Redraw active SVGs so CSS theme variables refresh immediately
    runTonnetz(); runRoughness(); runRhythm(); runCounterpoint(); runRosetta(); runAesthetics();
  });
  $("#btn-audio-stop").addEventListener("click", () => { stopPolyrhythm(); stopAudio(); });

  // Populate catalog from C++20 engine
  const cat = await ask({ op: "catalog" });
  const fillSelect = (sel, opts, defaultVal) => {
    sel.innerHTML = opts.map(([v, label]) => `<option value="${v}">${label}</option>`).join("");
    if (defaultVal) sel.value = defaultVal;
  };
  const tunOpts = cat.tuning_systems.map((s) => [s, s]);
  fillSelect($("#tn-tuning"), tunOpts, "meantone-1/4");
  fillSelect($("#rg-sys-a"), tunOpts, "meantone-1/4");
  fillSelect($("#rg-sys-b"), tunOpts, "pythagorean");
  fillSelect($("#rs-system"), cat.rosetta_systems.map((s) => [s.id, `${s.id} · ${s.name} [${s.domain}]`]), "H01");

  // Tonnetz bindings
  $("#tn-preset").addEventListener("change", () => {
    const [w, r, m] = $("#tn-preset").value.split("|");
    $("#tn-word").value = w; $("#tn-root").value = r; $("#tn-mode").value = m;
    runTonnetz();
  });
  $$(".op-btn").forEach((b) => b.addEventListener("click", () => { $("#tn-word").value += b.dataset.op; runTonnetz(); }));
  $("#tn-clear").addEventListener("click", () => { $("#tn-word").value = ""; runTonnetz(); });
  $("#tn-run").addEventListener("click", runTonnetz);
  $("#tn-tuning").addEventListener("change", runTonnetz);
  $("#tn-play-ji").addEventListener("click", () => playTonnetzSequence(true));
  $("#tn-play-tun").addEventListener("click", () => playTonnetzSequence(false));

  // Roughness bindings
  $("#rg-compute").addEventListener("click", runRoughness);
  $("#rg-sys-a").addEventListener("change", runRoughness);
  $("#rg-sys-b").addEventListener("change", runRoughness);
  $("#rg-partials").addEventListener("input", runRoughness);

  // Rhythm bindings
  $("#rh-preset").addEventListener("change", () => {
    const [a, b] = $("#rh-preset").value.split("|").map((p) => p.split(","));
    $("#rh-k1").value = a[0]; $("#rh-n1").value = a[1]; $("#rh-r1").value = a[2];
    $("#rh-k2").value = b[0]; $("#rh-n2").value = b[1]; $("#rh-r2").value = b[2];
    $("#rh-dn2").value = b[3]; $("#rh-dd2").value = b[4];
    runRhythm();
  });
  $("#rh-compute").addEventListener("click", runRhythm);
  $("#rh-play").addEventListener("click", playPolyrhythm);
  $("#rh-stop").addEventListener("click", stopPolyrhythm);

  // Counterpoint bindings
  $("#cp-preset").addEventListener("change", () => {
    const p = CP_PRESETS[$("#cp-preset").value];
    if (!p) return;
    $("#cp-cf").value = p.cf; $("#cp-cp").value = p.cp; $("#cp-extra").value = p.extra;
    runCounterpoint();
  });
  $("#cp-compute").addEventListener("click", runCounterpoint);
  $("#cp-play").addEventListener("click", () => {
    stopAudio();
    if (!lastCPVoices.length) return;
    const T = lastCPVoices[0].length;
    for (let i = 0; i < T; i++) {
      const id = setTimeout(() => {
        playHarmonicChord(lastCPVoices.map((v) => midiToHz(v[i])), 0.6);
      }, i * 520);
      activeTimers.push(id);
    }
  });

  // Rosetta bindings
  $("#rs-compute").addEventListener("click", runRosetta);
  $("#rs-system").addEventListener("change", runRosetta);
  $("#rs-src").addEventListener("change", runRosetta);
  $("#rs-hub").addEventListener("change", runRosetta);
  $("#rs-dst").addEventListener("change", runRosetta);

  // Aesthetic Judgment bindings
  $("#aj-preset").addEventListener("change", () => {
    const m = USER_PRESETS[$("#aj-preset").value];
    if (m) { userMatrix = m.map((r) => r.slice()); renderPairMatrix(); runAesthetics(); }
  });
  $("#aj-axis-x").addEventListener("change", runAesthetics);
  $("#aj-axis-y").addEventListener("change", runAesthetics);
  $("#aj-seal").addEventListener("click", sealAlignmentSession);

  // Initial render across all six rooms
  renderPairMatrix();
  await Promise.all([runTonnetz(), runRoughness(), runRhythm(), runCounterpoint(), runRosetta(), runAesthetics()]);
}

init().catch((err) => {
  const pill = $("#engine-pill");
  if (pill) { pill.textContent = "Error: " + err.message; pill.className = "pill warn"; }
  console.error(err);
});
