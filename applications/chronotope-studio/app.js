// Chronotope Studio Frontend — 2.5D/3D Plurimetric GIS, Complex Spacetime 2-Complex, Multimodal Reading Room, RDF & 7-Axis Preservation.

const state = {
  projects: [],
  starters: [],
  slug: null,
  bundle: null,
  analysis: null,
  selectedEventId: null,
  maxYear: 2026,
  playing: false,
  playTimer: null,
  pickedCoord: null,
};

const $ = (id) => document.getElementById(id);

async function api(path, opts = {}) {
  const res = await fetch(path, {
    headers: { "Content-Type": "application/json", ...(opts.headers || {}) },
    ...opts,
  });
  if (!res.ok) {
    const t = await res.text();
    throw new Error(t || `HTTP ${res.status}`);
  }
  return res.json();
}

async function boot() {
  state.starters = await api("/api/starters");
  bindUI();
  await refreshProjects();
}

function bindUI() {
  $("btn-theme").onclick = () => {
    document.body.classList.toggle("night");
    $("btn-theme").textContent = document.body.classList.contains("night") ? "Day" : "Night";
    renderAll();
  };
  $("project-select").onchange = (e) => loadProject(e.target.value);
  $("btn-new-project").onclick = openNewProjectModal;
  $("btn-add-entity").onclick = openNewEntityModal;
  $("btn-new-event").onclick = () => openNewEventModal(state.pickedCoord);
  $("btn-export-rdf").onclick = () => {
    if (state.slug) window.open(`/api/projects/${state.slug}/export/rdf?format=turtle`, "_blank");
  };
  $("btn-export-bagit").onclick = () => {
    if (state.slug) window.open(`/api/projects/${state.slug}/export/bagit`, "_blank");
  };
  $("btn-run-analysis").onclick = runAnalysis;
  $("modal-close").onclick = closeModal;

  document.querySelectorAll(".tab").forEach((btn) => {
    btn.onclick = () => {
      document.querySelectorAll(".tab").forEach((b) => b.classList.remove("active"));
      document.querySelectorAll(".pane").forEach((p) => p.classList.remove("active"));
      btn.classList.add("active");
      $(`tab-${btn.dataset.tab}`).classList.add("active");
      renderAll();
    };
  });

  $("ctrl-vw").oninput = (e) => ($("lbl-vw").textContent = Number(e.target.value).toFixed(1));
  $("ctrl-ceff").oninput = (e) => ($("lbl-ceff").textContent = e.target.value);
  $("ctrl-tevol").oninput = (e) => ($("lbl-tevol").textContent = Number(e.target.value).toFixed(1));
  $("ctrl-beta").oninput = (e) => ($("lbl-beta").textContent = Number(e.target.value).toFixed(1));
  $("ctrl-year").oninput = (e) => {
    state.maxYear = Number(e.target.value);
    $("lbl-year").textContent = state.maxYear;
    drawGIS();
  };
  $("btn-play-time").onclick = togglePlayTime;
  ["chk-hodge", "chk-causal", "chk-extrude"].forEach((id) => ($(id).onchange = drawGIS));
  ["ctrl-yaw", "ctrl-pitch", "ctrl-st-axis"].forEach((id) => ($(id).oninput = drawSpacetime));
  $("rdf-format").onchange = renderRDF;

  $("gis-canvas").onclick = (ev) => {
    if (!state.gisBounds) return;
    const rect = $("gis-canvas").getBoundingClientRect();
    const px = ev.clientX - rect.left;
    const py = ev.clientY - rect.top;
    const b = state.gisBounds;
    const x = b.minX + ((px - b.pad) / b.w) * (b.maxX - b.minX);
    const y = b.maxY - ((py - b.pad) / b.h) * (b.maxY - b.minY);
    state.pickedCoord = { x: Number(x.toFixed(6)), y: Number(y.toFixed(6)) };
    openNewEventModal(state.pickedCoord);
  };
  window.addEventListener("resize", renderAll);
}

function togglePlayTime() {
  state.playing = !state.playing;
  $("btn-play-time").textContent = state.playing ? "Pause" : "Play";
  if (state.playing) {
    const minY = Number($("ctrl-year").min);
    const maxY = Number($("ctrl-year").max);
    if (state.maxYear >= maxY) state.maxYear = minY;
    state.playTimer = setInterval(() => {
      state.maxYear = state.maxYear >= maxY ? minY : state.maxYear + 2;
      $("ctrl-year").value = state.maxYear;
      $("lbl-year").textContent = state.maxYear;
      drawGIS();
    }, 180);
  } else if (state.playTimer) {
    clearInterval(state.playTimer);
  }
}

async function refreshProjects(selectSlug = null) {
  const { projects } = await api("/api/projects");
  state.projects = projects;
  const sel = $("project-select");
  sel.innerHTML = projects.map((p) => `<option value="${p.slug}">${p.title} (${p.events} ev)</option>`).join("");
  const target = selectSlug || (projects[0] && projects[0].slug);
  if (target) {
    sel.value = target;
    await loadProject(target);
  }
}

async function loadProject(slug) {
  state.slug = slug;
  state.bundle = await api(`/api/projects/${slug}/corpus`);
  $("ctrl-metric").value = state.bundle.corpus.default_metric || "wgs84_3d";
  const years = state.bundle.corpus.events.map((e) => Number(e.stamp?.t_start ?? 2000)).filter(Number.isFinite);
  const minY = years.length ? Math.floor(Math.min(...years)) : 1900;
  const maxY = years.length ? Math.ceil(Math.max(...years)) : 2026;
  $("ctrl-year").min = minY;
  $("ctrl-year").max = Math.max(minY + 1, maxY);
  $("ctrl-year").value = Math.max(minY + 1, maxY);
  state.maxYear = Number($("ctrl-year").value);
  $("lbl-year").textContent = state.maxYear;
  await runAnalysis();
}

async function runAnalysis() {
  if (!state.slug) return;
  state.analysis = await api(`/api/projects/${state.slug}/analyze`, {
    method: "POST",
    body: JSON.stringify({
      metric: $("ctrl-metric").value,
      vertical_weight: Number($("ctrl-vw").value),
      c_eff: Number($("ctrl-ceff").value),
      t_evol: Number($("ctrl-tevol").value),
      beta_evol: Number($("ctrl-beta").value),
      min_standing: $("ctrl-standing").value,
    }),
  });
  renderAll();
}

function renderAll() {
  if (!state.bundle || !state.analysis) return;
  renderSidebar();
  drawGIS();
  drawSpacetime();
  renderEventList();
  drawGraph();
  renderRDF();
  renderPreservation();
}

function renderSidebar() {
  const c = state.bundle.corpus;
  const au = state.analysis.audit;
  const cx = state.analysis.complex;
  const pill = $("audit-pill");
  const ok = au.verdict.status === "holds";
  pill.textContent = ok ? "ARCHEION OK" : `${au.faults.length} FAULT(S)`;
  pill.className = `pill ${ok ? "ok" : "bad"}`;

  $("corpus-stats").innerHTML = [
    ["Events", c.events.length],
    ["Entities", c.entities.length],
    ["Holdings", state.bundle.holdings.length],
    ["2-Complex Lenses", cx.faces],
    ["H1 Silences", cx.betti[1] ?? 0],
    ["H2 Shells", cx.betti[2] ?? 0],
  ]
    .map(([k, v]) => `<div class="stat-card"><div class="stat-k">${k}</div><div class="stat-v">${v}</div></div>`)
    .join("");

  $("ent-count").textContent = c.entities.length;
  $("entity-list").innerHTML = c.entities
    .map((e) => `<div class="list-item"><div class="title">${esc(e.label || e.id)}</div><div class="meta">${esc(e.kind)} · ${esc(e.id)}</div></div>`)
    .join("");
}

function setupCanvas(canvas) {
  const rect = canvas.parentElement.getBoundingClientRect();
  const dpr = window.devicePixelRatio || 1;
  const w = Math.max(300, rect.width);
  const h = Math.max(300, rect.height);
  canvas.width = w * dpr;
  canvas.height = h * dpr;
  const ctx = canvas.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return { ctx, w, h };
}

function drawGIS() {
  const canvas = $("gis-canvas");
  if (!canvas || !state.bundle || !state.analysis) return;
  const { ctx, w, h } = setupCanvas(canvas);
  const night = document.body.classList.contains("night");
  ctx.fillStyle = night ? "#1b1624" : "#fcfaf6";
  ctx.fillRect(0, 0, w, h);

  const evs = state.bundle.corpus.events.filter((e) => Number(e.stamp?.t_start ?? 0) <= state.maxYear);
  const allEvs = state.bundle.corpus.events;
  if (!allEvs.length) {
    ctx.fillStyle = night ? "#b0a4ba" : "#665e57";
    ctx.fillText("Empty corpus: click anywhere on the GIS canvas to add an event item.", 24, 40);
    return;
  }

  const xs = allEvs.map((e) => Number(e.stamp?.x ?? 0));
  const ys = allEvs.map((e) => Number(e.stamp?.y ?? 0));
  const zs = allEvs.map((e) => Number(e.stamp?.z ?? 0));
  let minX = Math.min(...xs), maxX = Math.max(...xs);
  let minY = Math.min(...ys), maxY = Math.max(...ys);
  const maxZ = Math.max(10, ...zs.map(Math.abs));
  if (maxX - minX < 1e-4) { minX -= 0.005; maxX += 0.005; }
  if (maxY - minY < 1e-4) { minY -= 0.005; maxY += 0.005; }
  const padX = (maxX - minX) * 0.14, padY = (maxY - minY) * 0.16;
  minX -= padX; maxX += padX; minY -= padY; maxY += padY;

  const pad = 44;
  const pw = w - 2 * pad, ph = h - 2 * pad;
  state.gisBounds = { minX, maxX, minY, maxY, pad, w: pw, h: ph };
  const proj = (x, y) => [pad + ((x - minX) / (maxX - minX)) * pw, pad + ((maxY - y) / (maxY - minY)) * ph];

  // Subtle coordinate grid
  ctx.strokeStyle = night ? "rgba(255,255,255,0.07)" : "rgba(60,50,40,0.09)";
  ctx.lineWidth = 1;
  for (let i = 0; i <= 6; i++) {
    const gx = pad + (i / 6) * pw;
    const gy = pad + (i / 6) * ph;
    ctx.beginPath(); ctx.moveTo(gx, pad); ctx.lineTo(gx, pad + ph); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(pad, gy); ctx.lineTo(pad + pw, gy); ctx.stroke();
  }

  // Causal light-cone links
  const evById = Object.fromEntries(evs.map((e) => [e.id, e]));
  if ($("chk-causal").checked && state.analysis.metrics.causal_edges) {
    ctx.strokeStyle = night ? "rgba(155,143,224,0.22)" : "rgba(75,67,118,0.18)";
    ctx.lineWidth = 1;
    for (const ce of state.analysis.metrics.causal_edges.slice(0, 120)) {
      const a = evById[ce.from], b = evById[ce.to];
      if (!a || !b) continue;
      const [x1, y1] = proj(a.stamp.x, a.stamp.y);
      const [x2, y2] = proj(b.stamp.x, b.stamp.y);
      ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke();
    }
  }

  // Helmholtz-Hodge relational dynamics flows between spatial entity anchors
  const dyn = state.analysis.dynamics;
  if ($("chk-hodge").checked && dyn && dyn.gis_nodes && dyn.hodge_edges) {
    const nodePos = Object.fromEntries(dyn.gis_nodes.map((n) => [n.entity, proj(n.x, n.y)]));
    for (const ed of dyn.hodge_edges) {
      const p1 = nodePos[ed.u], p2 = nodePos[ed.v];
      if (!p1 || !p2) continue;
      const circDom = Math.abs(ed.circ) >= Math.abs(ed.grad);
      ctx.strokeStyle = circDom ? "#983765" : "#4b6b8a";
      ctx.lineWidth = Math.min(4.0, 1.0 + Math.abs(ed.flow) * 0.7);
      ctx.beginPath();
      const mx = 0.5 * (p1[0] + p2[0]) + (circDom ? 14 : -10);
      const my = 0.5 * (p1[1] + p2[1]) - (circDom ? 14 : 6);
      ctx.moveTo(p1[0], p1[1]);
      ctx.quadraticCurveTo(mx, my, p2[0], p2[1]);
      ctx.stroke();
    }
  }

  // Event items with 2.5D vertical z-height pillars!
  const extrude = $("chk-extrude").checked;
  const kindColors = { designation: "#4b4376", transmission: "#3a7054", exhibition: "#983765", film_production: "#a86b1d", hazard: "#b23333", public_event: "#2d6f8e", creation: "#983765" };
  for (const ev of evs) {
    const [px, py] = proj(ev.stamp.x, ev.stamp.y);
    const zVal = Number(ev.stamp?.z ?? 0);
    const zH = extrude ? Math.max(4, Math.min(72, (Math.abs(zVal) / maxZ) * 65)) : 0;
    const col = kindColors[ev.kind] || "#983765";

    // Ground footprint shadow
    ctx.fillStyle = "rgba(0,0,0,0.16)";
    ctx.beginPath(); ctx.ellipse(px, py, 6, 3, 0, 0, Math.PI * 2); ctx.fill();

    // Vertical z-height pillar
    if (extrude && zH > 0) {
      ctx.strokeStyle = col;
      ctx.lineWidth = 2.2;
      ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(px, py - zH); ctx.stroke();
    }

    // Event marker at height z
    ctx.fillStyle = col;
    ctx.beginPath(); ctx.arc(px, py - zH, 5.2, 0, Math.PI * 2); ctx.fill();
    ctx.strokeStyle = night ? "#18141f" : "#ffffff";
    ctx.lineWidth = 1.3;
    ctx.stroke();

    if (evs.length <= 28) {
      ctx.fillStyle = night ? "#dcd4e4" : "#3a322d";
      ctx.font = "10px monospace";
      ctx.fillText(`${ev.id} (z=${zVal.toFixed(0)})`, px + 8, py - zH + 3);
    }
  }

  $("gis-legend").innerHTML =
    `<div><b style="color:#983765">&#9644;</b> Reciprocal Curl Flow · <b style="color:#4b6b8a">&#9644;</b> Gradient Drift</div>` +
    `<div>Vertical bar = height z (${esc(allEvs[0].stamp?.z_datum || "agl_m")})</div>`;

  const m = state.analysis.metrics;
  $("gis-metrics-bar").innerHTML = [
    ["Metric", m.metric],
    ["Mean Dist", `${(m.mean_distance || 0).toFixed(1)} m`],
    ["2D->3D NN Flips", `${m.vertical_nn_flip_count} (${((m.vertical_nn_flip_rate || 0) * 100).toFixed(1)}%)`],
    ["Moran I", (m.moran_I_relational_density || 0).toFixed(3)],
    ["Myrheim-Meyer d", m.myrheim_meyer_dimension ? m.myrheim_meyer_dimension.toFixed(2) : "n/a"],
    ["Hodge Curl Share", `${((dyn.eta_circ || 0) * 100).toFixed(1)}%`],
    ["U(1) Mean Holonomy", `${(dyn.u1_mean_abs_phase_rad || 0).toFixed(3)} rad`],
  ]
    .map(([k, v]) => `<span class="m-chip">${k}: <b>${v}</b></span>`)
    .join("");
}

function drawSpacetime() {
  const canvas = $("spacetime-canvas");
  if (!canvas || !state.bundle || !state.analysis) return;
  const { ctx, w, h } = setupCanvas(canvas);
  const night = document.body.classList.contains("night");
  ctx.fillStyle = night ? "#1b1624" : "#fcfaf6";
  ctx.fillRect(0, 0, w, h);

  const evs = state.bundle.corpus.events;
  const cx = state.analysis.complex;
  if (!evs.length) return;

  const yaw = (Number($("ctrl-yaw").value) * Math.PI) / 180;
  const pitch = (Number($("ctrl-pitch").value) * Math.PI) / 180;
  const mode = $("ctrl-st-axis").value;

  const xs = evs.map((e) => Number(e.stamp?.x ?? 0));
  const ys = evs.map((e) => Number(e.stamp?.y ?? 0));
  const ts = evs.map((e) => Number(mode === "complex" ? (e.stamp?.beta_imag ?? 0) : (e.stamp?.t_start ?? 0)));
  const norm = (v, arr) => {
    const mn = Math.min(...arr), mx = Math.max(...arr);
    return mx - mn < 1e-9 ? 0 : ((v - mn) / (mx - mn)) * 2 - 1;
  };

  const scale = Math.min(w, h) * 0.34;
  const project3 = (nx, ny, nz) => {
    const x1 = nx * Math.cos(yaw) - ny * Math.sin(yaw);
    const y1 = nx * Math.sin(yaw) + ny * Math.cos(yaw);
    const z1 = nz * Math.cos(pitch) - y1 * Math.sin(pitch);
    return [w * 0.5 + x1 * scale, h * 0.55 - z1 * scale];
  };

  // Draw bounding cube axes
  ctx.strokeStyle = night ? "rgba(255,255,255,0.14)" : "rgba(40,30,20,0.16)";
  ctx.lineWidth = 1;
  const o = project3(-1, -1, -1), ox = project3(1, -1, -1), oy = project3(-1, 1, -1), oz = project3(-1, -1, 1);
  [[o, ox, "Space X"], [o, oy, "Space Y"], [o, oz, mode === "complex" ? "Imag Memory beta" : "Chronology t"]].forEach(([a, b, lbl]) => {
    ctx.beginPath(); ctx.moveTo(a[0], a[1]); ctx.lineTo(b[0], b[1]); ctx.stroke();
    ctx.fillStyle = night ? "#b0a4ba" : "#665e57";
    ctx.font = "11px monospace";
    ctx.fillText(lbl, b[0] + 5, b[1]);
  });

  const posMap = {};
  evs.forEach((e, i) => {
    posMap[e.id] = project3(norm(xs[i], xs), norm(ys[i], ys), norm(ts[i], ts));
  });

  // Draw 2-cell lenses as translucent shaded ribbons
  ctx.fillStyle = night ? "rgba(217,122,164,0.18)" : "rgba(152,55,101,0.14)";
  ctx.strokeStyle = night ? "rgba(217,122,164,0.55)" : "rgba(152,55,101,0.45)";
  for (const L of (cx.lenses || []).slice(0, 120)) {
    const p1 = posMap[L.from_event], p2 = posMap[L.to_event];
    if (!p1 || !p2) continue;
    ctx.beginPath();
    ctx.moveTo(p1[0], p1[1]);
    ctx.quadraticCurveTo((p1[0] + p2[0]) / 2 + 18, (p1[1] + p2[1]) / 2, p2[0], p2[1]);
    ctx.quadraticCurveTo((p1[0] + p2[0]) / 2 - 18, (p1[1] + p2[1]) / 2, p1[0], p1[1]);
    ctx.fill();
    ctx.stroke();
  }

  // Draw entity worldlines (1-cells)
  ctx.strokeStyle = night ? "#9b8fe0" : "#4b4376";
  ctx.lineWidth = 1.4;
  for (const seg of (cx.segments || []).slice(0, 200)) {
    const p1 = posMap[seg.from_event], p2 = posMap[seg.to_event];
    if (!p1 || !p2) continue;
    ctx.beginPath(); ctx.moveTo(p1[0], p1[1]); ctx.lineTo(p2[0], p2[1]); ctx.stroke();
  }

  // Draw event vertices (0-cells)
  for (const ev of evs) {
    const p = posMap[ev.id];
    ctx.fillStyle = "#983765";
    ctx.beginPath(); ctx.arc(p[0], p[1], 4.2, 0, Math.PI * 2); ctx.fill();
  }

  const cs = state.analysis.dynamics.complex_spacetime;
  $("spacetime-summary").innerHTML = [
    ["Vertices V", cx.vertices],
    ["Worldline Edges E", cx.edges],
    ["Relational Lenses F", cx.faces],
    ["Euler chi", cx.euler_characteristic],
    ["Betti (b0,b1,b2)", `(${cx.betti.join(", ")})`],
    ["Frustrated Triangles", `${cx.frustrated_triangles}/${cx.total_triangles}`],
    ["Lens Phase Coherence", (cx.mean_lens_phase_coherence || 0).toFixed(3)],
    ["||U(t,beta) psi||", (cs.survival_norm || 0).toFixed(4)],
    ["||[Ut, Ub]|| Commutator", (cs.commutator_norm || 0).toFixed(4)],
  ]
    .map(([k, v]) => `<span class="m-chip">${k}: <b>${v}</b></span>`)
    .join("");
}

function renderEventList() {
  const evs = state.bundle.corpus.events;
  $("event-list").innerHTML = evs
    .map(
      (e) => `<div class="list-item ${state.selectedEventId === e.id ? "selected" : ""}" data-ev="${esc(e.id)}">
        <div class="title">${esc(e.title || e.id)}</div>
        <div class="meta">${esc(e.kind)} · t=${e.stamp?.t_start ?? "?"} · z=${e.stamp?.z ?? 0} (${esc(e.stamp?.z_datum || "agl_m")}) · ${(e.relations || []).length} rel · ${(e.materials || []).length} mat</div>
      </div>`
    )
    .join("");
  document.querySelectorAll("#event-list .list-item").forEach((el) => {
    el.onclick = () => {
      state.selectedEventId = el.dataset.ev;
      renderEventList();
      renderEventDetail();
    };
  });
  if (state.selectedEventId) renderEventDetail();
}

function renderEventDetail() {
  const ev = state.bundle.corpus.events.find((e) => e.id === state.selectedEventId);
  if (!ev) return;
  const hMap = Object.fromEntries(state.bundle.holdings.map((h) => [h.digest, h]));
  const st = ev.stamp || {};

  const matsHtml = (ev.materials || [])
    .map((m) => {
      const h = hMap[m.holding_digest] || {};
      const url = `/api/projects/${state.slug}/holdings/${m.holding_digest}`;
      let preview = "";
      if ((m.media_type || "").startsWith("image/")) preview = `<img src="${url}" alt="${esc(m.name)}">`;
      else if ((m.media_type || "").startsWith("audio/")) preview = `<audio controls src="${url}"></audio>`;
      else if ((m.media_type || "").startsWith("video/")) preview = `<video controls src="${url}"></video>`;
      else preview = `<div class="meta"><a href="${url}" target="_blank">Open raw holding (${esc(m.media_type)})</a></div>`;
      return `<div class="media-box">
        <div><b>${esc(m.name)}</b> <span class="pill ${h.fixity === "intact" ? "ok" : "bad"}">${esc(h.fixity || "unverified")}</span></div>
        <div class="meta">${esc(m.media_type)} · role: ${esc(m.role)} · sha256: ${esc((m.holding_digest || "").slice(0, 16))}…</div>
        ${preview}
      </div>`;
    })
    .join("");

  const relsHtml = (ev.relations || [])
    .map(
      (r) => `<div class="rel-row"><b>${esc(r.source_entity)}</b> —[${esc(r.predicate)} / ${esc(r.colour)}, v=${r.valence}, w=${r.weight}, &theta;=${r.phase_rad} rad]→ <b>${esc(r.target_entity)}</b> · Grade ${esc(r.grade)} · ${esc(r.standing)} (${esc(r.attributed_to)})</div>`
    )
    .join("");

  const statesHtml = (ev.states || [])
    .map((s) => `<div class="rel-row"><b>${esc(s.entity_id)}</b>.${esc(s.attribute)}: ${esc(s.before_value)} &rarr; <b>${esc(s.after_value)}</b> (${esc(s.unit)}, Grade ${esc(s.grade)})</div>`)
    .join("");

  $("event-detail").innerHTML = `
    <div class="card">
      <h3>${esc(ev.title)} <span class="pill">${esc(ev.kind)}</span></h3>
      <div class="meta">ID: ${esc(ev.id)} · Frame: ${esc(st.frame || "WGS84")} · Space: (${st.x}, ${st.y}, z=${st.z} ${esc(st.z_datum || "agl_m")})</div>
      <div class="meta">Time: [${st.t_start}, ${st.t_end}] · Complex Memory Depth &beta; = ${st.beta_imag ?? 0}</div>
    </div>
    <div class="card">
      <h3>Relational Assertions (${(ev.relations || []).length})</h3>
      ${relsHtml || '<div class="muted">No relational assertions recorded at this event.</div>'}
    </div>
    <div class="card">
      <h3>Entity State Transitions (${(ev.states || []).length})</h3>
      ${statesHtml || '<div class="muted">No state transitions recorded.</div>'}
    </div>
    <div class="card">
      <div class="panel-head">
        <span>Multimodal Material Holdings (${(ev.materials || []).length})</span>
        <label class="btn small">Upload Video / Audio / Image / RDF
          <input id="file-upload-mat" type="file" hidden>
        </label>
      </div>
      ${matsHtml || '<div class="muted">Attach video, audio, image, RDF (.ttl/.jsonld), or document holdings.</div>'}
    </div>
  `;

  $("file-upload-mat").onchange = async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    const buf = await file.arrayBuffer();
    const b64 = btoa(String.fromCharCode(...new Uint8Array(buf)));
    const holding = await api(`/api/projects/${state.slug}/holdings`, {
      method: "POST",
      body: JSON.stringify({ name: file.name, media_type: file.type || "application/octet-stream", content_base64: b64 }),
    });
    const updated = structuredClone(ev);
    updated.materials = updated.materials || [];
    updated.materials.push({
      holding_digest: holding.digest,
      name: holding.name,
      media_type: holding.media_type,
      role: "attached_material",
      locator: "",
      convention_id: "cidoc-crm-geosparql",
    });
    await api(`/api/projects/${state.slug}/events`, { method: "POST", body: JSON.stringify(updated) });
    await loadProject(state.slug);
  };
}

function drawGraph() {
  const canvas = $("graph-canvas");
  if (!canvas || !state.bundle || !state.analysis) return;
  const { ctx, w, h } = setupCanvas(canvas);
  const night = document.body.classList.contains("night");
  ctx.fillStyle = night ? "#1b1624" : "#fcfaf6";
  ctx.fillRect(0, 0, w, h);

  const ents = state.bundle.corpus.entities;
  if (!ents.length) return;
  const cx = w / 2, cy = h / 2, rad = Math.min(w, h) * 0.36;
  const pos = {};
  ents.forEach((e, i) => {
    const ang = (2 * Math.PI * i) / ents.length;
    pos[e.id] = [cx + rad * Math.cos(ang), cy + rad * Math.sin(ang)];
  });

  for (const ed of state.analysis.dynamics.hodge_edges || []) {
    const a = pos[ed.u], b = pos[ed.v];
    if (!a || !b) continue;
    ctx.strokeStyle = Math.abs(ed.circ) >= Math.abs(ed.grad) ? "#983765" : "#4b6b8a";
    ctx.lineWidth = Math.min(3.5, 1 + Math.abs(ed.weight) * 0.5);
    ctx.beginPath(); ctx.moveTo(a[0], a[1]); ctx.lineTo(b[0], b[1]); ctx.stroke();
  }
  ents.forEach((e) => {
    const p = pos[e.id];
    ctx.fillStyle = e.kind === "artwork" ? "#983765" : e.kind === "institution" ? "#3a7054" : "#4b4376";
    ctx.beginPath(); ctx.arc(p[0], p[1], 6, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = night ? "#ece6f0" : "#221d1a";
    ctx.font = "10px monospace";
    ctx.fillText(e.id.slice(0, 18), p[0] + 8, p[1] + 3);
  });
}

function renderRDF() {
  if (!state.analysis?.rdf) return;
  const fmt = $("rdf-format").value;
  $("rdf-preview").textContent = fmt === "jsonld" ? JSON.stringify(state.analysis.rdf.jsonld, null, 2) : state.analysis.rdf.turtle;
}

function renderPreservation() {
  const au = state.analysis.audit;
  const prof = au.plural_preservation_profile;
  const axes = prof.axes || [];
  $("preservation-chart").innerHTML = axes
    .map((a) => {
      const pct = Math.round((a.value || 0) * 100);
      const col = a.status === "satisfied" ? "#3a7054" : a.status === "failed" ? "#983765" : "#a86b1d";
      return `<div style="margin-bottom:8px;">
        <div style="display:flex;justify-content:space-between;font-family:var(--mono);font-size:12px;">
          <span><b>${esc(a.name)}</b> (${esc(a.status)})</span>
          <span>${pct}% (${a.numerator}/${a.denominator})</span>
        </div>
        <div style="height:10px;background:var(--surface-alt);border:1px solid var(--border);border-radius:3px;overflow:hidden;margin:3px 0;">
          <div style="width:${pct}%;height:100%;background:${col};"></div>
        </div>
        <div class="meta">${esc(a.note)}</div>
      </div>`;
    })
    .join("");

  const fHtml = au.faults.length
    ? au.faults.map((f) => `<div class="rel-row"><b style="color:#983765">${esc(f.code)}</b> @ ${esc(f.where)}: ${esc(f.what)}</div>`).join("")
    : `<div class="pill ok">0 faults detected across ${au.events_checked} events &amp; ${au.materials_checked} material holdings</div>`;
  const cHtml = au.coincidences.length
    ? `<div style="margin-top:8px;"><b>Unmerged Manifesting Coincidences (${au.coincidences.length}):</b>` +
      au.coincidences.slice(0, 8).map((c) => `<div class="meta">${esc(c.first)} &harr; ${esc(c.second)} (${c.shared_holdings.length} shared holding)</div>`).join("") +
      `</div>`
    : "";
  $("faults-box").innerHTML = fHtml + cHtml;

  const j = au.journal;
  const jOk = j && j.verdict && j.verdict.status === "holds";
  const resHtml = (au.restriction_audits || [])
    .map((r) => `<div class="rel-row"><b>${esc(r.id)}</b> (${esc(r.ground)}): ${esc(r.verdict.status)} — ${esc(r.verdict.reason)}</div>`)
    .join("");
  $("journal-box").innerHTML =
    `<div class="pill ${jOk ? "ok" : "bad"}">Journal: ${j ? j.entries : 0} sealed entries (${j ? j.verdict.status : "n/a"})</div>` +
    `<div class="meta" style="margin:6px 0;">Head SHA-256: ${esc((state.bundle.journal_head || "").slice(0, 24))}…</div>` +
    resHtml;
}

function openModal(title, html) {
  $("modal-title").textContent = title;
  $("modal-body").innerHTML = html;
  $("modal-backdrop").classList.remove("hidden");
}
function closeModal() { $("modal-backdrop").classList.add("hidden"); }

function openNewProjectModal() {
  const opts = `<option value="">Blank Project</option>` + state.starters.map((s) => `<option value="${s.id}">${esc(s.title)}</option>`).join("");
  openModal(
    "Create New Corpus Project",
    `<form id="frm-proj" class="form-grid">
      <label class="span2">Project Title <input name="title" type="text" placeholder="e.g. Civic Art & Urban Heritage Corpus" required></label>
      <label class="span2">Starter Empirical Corpus <select name="starter">${opts}</select></label>
      <label>Default Metric
        <select name="default_metric">
          <option value="wgs84_3d">WGS-84 3D</option><option value="cartesian_3d">Cartesian 3D</option><option value="manhattan_3d">Manhattan 3D</option><option value="complex_spacetime">Complex Spacetime</option>
        </select>
      </label>
      <label>Description <input name="description" type="text" placeholder="Historical scope & charter"></label>
      <div class="span2"><button class="btn primary full" type="submit">Create Project</button></div>
    </form>`
  );
  $("frm-proj").onsubmit = async (e) => {
    e.preventDefault();
    const fd = Object.fromEntries(new FormData(e.target));
    const created = await api("/api/projects", { method: "POST", body: JSON.stringify(fd) });
    closeModal();
    await refreshProjects(created.slug);
  };
}

function openNewEntityModal() {
  openModal(
    "Add Persistent Entity",
    `<form id="frm-ent" class="form-grid">
      <label>Entity ID <input name="id" type="text" placeholder="art_mural_01" required></label>
      <label>Kind <select name="kind"><option value="artwork">artwork</option><option value="collective">collective</option><option value="building">building</option><option value="place">place</option><option value="institution">institution</option><option value="practice">practice</option><option value="person_role">person_role</option></select></label>
      <label class="span2">Label <input name="label" type="text" placeholder="Public Mural / Civic Guild" required></label>
      <label>Authority URI <input name="authority_uri" type="text" placeholder="optional Wikidata / VHR / LPC ID"></label>
      <label>Born / Earliest Date <input name="born" type="text" placeholder="1925"></label>
      <div class="span2"><button class="btn primary full" type="submit">Save Entity</button></div>
    </form>`
  );
  $("frm-ent").onsubmit = async (e) => {
    e.preventDefault();
    const fd = Object.fromEntries(new FormData(e.target));
    await api(`/api/projects/${state.slug}/entities`, { method: "POST", body: JSON.stringify(fd) });
    closeModal();
    await loadProject(state.slug);
  };
}

function openNewEventModal(coord = null) {
  const ents = state.bundle?.corpus?.entities || [];
  const eOpts = ents.map((e) => `<option value="${esc(e.id)}">${esc(e.label || e.id)} (${esc(e.kind)})</option>`).join("");
  const defX = coord ? coord.x : (state.bundle?.corpus?.events[0]?.stamp?.x ?? 144.9631);
  const defY = coord ? coord.y : (state.bundle?.corpus?.events[0]?.stamp?.y ?? -37.8136);
  openModal(
    "Record Event-Based Historical Item",
    `<form id="frm-ev" class="form-grid">
      <label>Event ID <input name="id" type="text" value="ev_${Date.now().toString().slice(-5)}" required></label>
      <label>Event Kind <select name="kind"><option value="encounter">encounter</option><option value="creation">creation</option><option value="exhibition">exhibition</option><option value="transmission">transmission</option><option value="designation">designation</option><option value="alteration">alteration</option><option value="hazard">hazard</option></select></label>
      <label class="span2">Title <input name="title" type="text" placeholder="e.g. Subject-Artwork Exhibition Encounter on Floor 3" required></label>
      <label>Space X (lon or Easting) <input name="x" type="number" step="any" value="${defX}" required></label>
      <label>Space Y (lat or Northing) <input name="y" type="number" step="any" value="${defY}" required></label>
      <label>Height Z <input name="z" type="number" step="any" value="9.6" required></label>
      <label>Height Datum <select name="z_datum"><option value="agl_m">agl_m</option><option value="floor_level">floor_level</option><option value="msl_m">msl_m</option><option value="subsurface_m">subsurface_m</option></select></label>
      <label>Time Start (year) <input name="t_start" type="number" step="any" value="2025.0" required></label>
      <label>Complex Memory Depth &beta; <input name="beta_imag" type="number" step="any" value="0.5"></label>
      <label>Relation Source Entity <select name="src">${eOpts}</select></label>
      <label>Relation Target Entity <select name="dst">${eOpts}</select></label>
      <label>Predicate <input name="predicate" type="text" value="encounters"></label>
      <label>Phase &theta; (rad) <input name="phase_rad" type="number" step="0.05" value="0.25"></label>
      <label>Epistemic Grade <select name="grade"><option value="B">B (Named Source)</option><option value="A">A (Primary Record)</option><option value="C">C (Proposed)</option></select></label>
      <label>Attribution <input name="attributed_to" type="text" value="Field Archive" required></label>
      <div class="span2"><button class="btn primary full" type="submit">Commit Event to Sealed Journal</button></div>
    </form>`
  );
  $("frm-ev").onsubmit = async (e) => {
    e.preventDefault();
    const f = Object.fromEntries(new FormData(e.target));
    const rels =
      f.src && f.dst && f.src !== f.dst
        ? [
            {
              id: `rel_${f.id}`,
              source_entity: f.src,
              target_entity: f.dst,
              predicate: f.predicate || "encounters",
              colour: "art",
              valence: 1,
              weight: 1.0,
              phase_rad: Number(f.phase_rad || 0),
              grade: f.grade,
              standing: f.grade === "A" ? "established" : f.grade === "B" ? "attested" : "proposed",
              attributed_to: f.attributed_to,
              holding_digest: "",
              convention_id: "cidoc-crm-geosparql",
            },
          ]
        : [];
    const evObj = {
      id: f.id,
      title: f.title,
      kind: f.kind,
      stamp: {
        frame: "WGS84",
        x: Number(f.x),
        y: Number(f.y),
        z: Number(f.z),
        z_datum: f.z_datum,
        t_start: Number(f.t_start),
        t_end: Number(f.t_start),
        beta_imag: Number(f.beta_imag || 0),
      },
      participants: [f.src, f.dst].filter(Boolean).filter((v, i, a) => a.indexOf(v) === i).map((id) => ({ entity_id: id, role: "participant" })),
      relations: rels,
      states: [],
      materials: [],
    };
    await api(`/api/projects/${state.slug}/events`, { method: "POST", body: JSON.stringify(evObj) });
    closeModal();
    state.selectedEventId = evObj.id;
    await loadProject(state.slug);
  };
}

function esc(s) {
  return String(s ?? "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}

boot().catch((e) => console.error(e));
