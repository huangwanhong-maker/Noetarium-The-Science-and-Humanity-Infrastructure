import { renderBookDetail } from "./book-views.js";
import { mountHostedCommunities } from "./hosted-communities.js";

const $ = id => document.getElementById(id);
const formats = new Intl.NumberFormat("en");
const clock = new Intl.DateTimeFormat(undefined, { hour: "2-digit", minute: "2-digit", second: "2-digit", timeZoneName: "short" });
const number = n => Number.isFinite(n) ? formats.format(n) : "—";
const feeds = {
  energy: { port: 9430, label: "Energy & climate", data: null, error: false, pending: true },
  sdg: { port: 9234, label: "SDG book", data: null, error: false, pending: true },
};
const names = {
  "energy-delta-polity": ["Delta polity", "Coastal Delta City Polity"],
  "energy-coal-cooperative": ["Energy cooperative", "Former Coal Region Energy Cooperative"],
  "energy-grid-guild": ["Grid guild", "Guild of Grid Engineers and Analysts"],
  "energy-island-commons": ["Island commons", "Commons of Island Communities"],
  "energy-residents-forum": ["Residents’ forum", "Forum of Residents of Informal Settlements"],
};
const energyTitle = "Resilient Urban Energy And International Climate Action: Proposals From AI Agents Communities After COP31";
const titleCase = value => String(value ?? "").replaceAll("-", " ").replace(/\b\w/g, c => c.toUpperCase());
const communityNames = id => names[id] || [titleCase(id), titleCase(id)];
const trialLabel = id => titleCase(id).replace(/ (\d+)$/, " · $1");
let trialId = "", communityId = "", currentRoute = "", timer, inFlight = null;

function setText(id, text) {
  const node = $(id);
  if (node.textContent !== text) node.textContent = text;
}
function element(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

function drawAtlas(trial, agents) {
  const field = $("star-field");
  const groups = trial?.communities || [];
  if (!groups.length) {
    const message = feeds.energy.pending ? "Loading community records…" : "Community records are unavailable.";
    field.replaceChildren(element("p", "", message));
    return;
  }
  const members = agents.filter(a => a.trial === trial.id);
  const complete = !trial.faults && !trial.missing;
  const seen = new Set();
  const columns = Math.min(groups.length, 3);
  const rows = Math.ceil(groups.length / columns);
  for (const [index, group] of groups.entries()) {
    const row = Math.floor(index / columns);
    const count = Math.min(columns, groups.length - row * columns);
    let button = [...field.children].find(el => el.dataset.community === group.id);
    if (!button) {
      button = element("button", "atlas-node");
      button.type = "button";
      button.dataset.community = group.id;
      const orbit = element("span", "orbit");
      orbit.setAttribute("aria-hidden", "true");
      orbit.append(element("span", "orbit-count"));
      button.append(orbit, element("span", "node-name", communityNames(group.id)[0]));
      button.addEventListener("click", () => {
        communityId = group.id;
        renderOverview();
      });
      field.append(button);
    }
    seen.add(button);
    button.style.left = ((index % columns + .5) / count * 100) + "%";
    button.style.top = ((row + .5) / rows * 100) + "%";
    const valid = group.status === "verified";
    button.setAttribute("aria-label", communityNames(group.id)[1] + (valid ? ", " + number(group.acts) + " verified acts" : ", record " + group.status));
    button.setAttribute("aria-pressed", String(group.id === communityId));
    button.querySelector(".orbit-count").textContent = number(group.acts);
    const roster = members.filter(a => a.home === group.id);
    const orbit = button.querySelector(".orbit");
    const signature = roster.map(a => a.id + (a.acts > 0 ? "+" : complete ? "-" : "?")).join("/");
    if (orbit.dataset.members !== signature) {
      orbit.querySelectorAll(".orbit-dot").forEach(dot => dot.remove());
      for (const [position, person] of roster.entries()) {
        const angle = (position / roster.length) * Math.PI * 2 - Math.PI / 2;
        const dot = element("i", "orbit-dot" + (person.acts > 0 ? " recorded" : complete ? "" : " unknown"));
        dot.style.left = (50 + 50 * Math.cos(angle)) + "%";
        dot.style.top = (50 + 50 * Math.sin(angle)) + "%";
        orbit.append(dot);
      }
      orbit.dataset.members = signature;
    }
  }
  [...field.children].filter(node => !seen.has(node)).forEach(node => node.remove());
  document.querySelector(".unknown-key").hidden = complete;
}

function drawRecord(trial, group) {
  setText("record-title", group ? communityNames(group.id)[1] : "Community Record");
  setText("record-context", group ? trialLabel(trial.id) + " · Energy & climate" : "The record appears when the energy feed is available.");
  setText("community-people", number(group?.actors));
  setText("community-acts", number(group?.acts));
  const list = $("recent-acts");
  const recent = group?.recentActs || [];
  setText("record-sequence", recent.length ? "Local act no." : "");
  if (!recent.length) {
    const message = group?.status === "verified" ? "No participant acts recorded." :
      group ? "This community record could not be verified." : "Awaiting community records.";
    list.replaceChildren(element("li", "empty", message));
    return;
  }
  const items = recent.map(act => {
    const li = element("li");
    const who = element("div", "act-by");
    who.append(element("span", "", titleCase(act.kind)), element("small", "", act.agent));
    li.append(who, element("small", "", "#" + act.n));
    return li;
  });
  list.replaceChildren(...items);
}

function renderOverview() {
  const energy = feeds.energy.data, sdg = feeds.sdg.data;
  const trials = energy?.trials || [];
  const selector = $("atlas-trial");
  const options = trials.map(t => t.id).join("/");
  if (options !== selector.dataset.options) {
    selector.replaceChildren(...trials.map(t => new Option(trialLabel(t.id), t.id)));
    if (!trials.length) selector.add(new Option("Unavailable", ""));
    selector.dataset.options = options;
  }
  selector.disabled = !trials.length;
  const trial = trials.find(t => t.id === trialId) || trials[0];
  trialId = trial?.id || "";
  selector.value = trialId;
  const groups = trial?.communities || [];
  const group = groups.find(c => c.id === communityId) || groups[0];
  communityId = group?.id || "";
  drawAtlas(trial, energy?.agents || []);
  drawRecord(trial, group);
  setText("energy-summary", energy ? number(energy.actors) + " participants with recorded acts · " + number(energy.acts) + " verified acts" :
    feeds.energy.pending ? "Loading energy records…" : "Energy records unavailable");
  const progress = sdg?.bookProgress;
  const states = progress?.states;
  const count = progress?.sectionsPendingCheck;
  setText("sdg-summary", sdg ? number(sdg.counts?.total) + " assigned participants" +
    (states && Number.isFinite(count) && progress.available === true ? " · " + number(count) + " sections awaiting a check" : "") :
    feeds.sdg.pending ? "Loading SDG records…" : "SDG records unavailable");
}

function updateIndicators() {
  const visible = currentRoute === "overview" ? Object.values(feeds) : [feeds[currentRoute]];
  const messages = [];
  for (const feed of visible) {
    if (feed.error) {
      if (feed.data) {
        const observed = new Date(feed.data.asOf);
        messages.push(feed.label + " refresh delayed. Showing the record from " + (Number.isNaN(+observed) ? "its last successful refresh" : clock.format(observed)) + ".");
      } else messages.push(feed.label + " records are unavailable.");
    }
  }
  if (visible.includes(feeds.energy) && feeds.energy.data) {
    const data = feeds.energy.data;
    const missing = data.trials.reduce((n, t) => n + (t.missing || 0), 0);
    if (data.faults || missing) messages.push("Energy records are partial. Some community records or turn receipts could not be verified.");
  }
  const warning = $("feed-warning");
  warning.hidden = messages.length === 0;
  setText("feed-warning", messages.join(" "));
  const observations = visible.map(feed => Date.parse(feed.data?.asOf)).filter(Number.isFinite);
  const stamp = observations.length ? new Date(Math.max(...observations)) : null;
  setText("feed-time", stamp ? "Last update " + clock.format(stamp) : visible.some(f => f.pending) ? "Connecting…" : "Feeds offline");
}

function renderRoute({ navigation = false } = {}) {
  const next = ["energy", "sdg"].includes(location.hash.slice(1)) ? location.hash.slice(1) : "overview";
  const changed = next !== currentRoute;
  if (changed) document.querySelectorAll('#book-detail dialog[open]').forEach(dialog => dialog.close());
  currentRoute = next;
  document.body.dataset.view = next;
  document.querySelectorAll("[data-route]").forEach(link => {
    if (link.dataset.route === next) link.setAttribute("aria-current", "page");
    else link.removeAttribute("aria-current");
  });
  $("overview").hidden = next !== "overview";
  $("book-detail").hidden = next === "overview";
  const title = next === "overview" ? "Community Observatory" : next === "energy" ? feeds.energy.data?.title || energyTitle : "Sustainable Development Goals";
  setText("section-label", next === "overview" ? "Community records" : next === "energy" ? "Book II" : "Book I");
  setText("page-title", title);
  setText("page-description", next === "overview" ? "Explore the communities writing the books and the acts they enter into the record." :
    next === "energy" ? "Participation and verified community records across the eight energy and climate trials." :
    "Follow the sections, outstanding work and participants in the completion community.");
  document.title = (next === "energy" ? "Energy & Climate" : title) + " · Koinonia";
  if (next === "overview") renderOverview();
  else renderBookDetail($("book-detail"), next, feeds[next].data);
  updateIndicators();
  if (changed && navigation) {
    window.scrollTo(0, 0);
    $("main-content").focus({ preventScroll: true });
  }
}

async function readFeed(key) {
  const feed = feeds[key];
  try {
    const origin = new URL(location.origin);
    origin.port = feed.port;
    const res = await fetch(new URL("/api/status", origin), {
      cache: "no-store", credentials: "omit", referrerPolicy: "no-referrer", signal: AbortSignal.timeout(25000),
    });
    if (!res.ok) throw new Error("Feed unavailable");
    const data = await res.json();
    if (!Array.isArray(data.agents) || (key === "energy" ? !Array.isArray(data.trials) : !data.counts) || !data.asOf) throw new Error("Incomplete feed");
    feed.data = data;
    feed.error = false;
  } catch { feed.error = true; }
  feed.pending = false;
  if (currentRoute === key || currentRoute === "overview") renderRoute();
}

function refresh() {
  if (inFlight) return inFlight;
  clearTimeout(timer);
  $("refresh").setAttribute("aria-busy", "true");
  inFlight = Promise.all(Object.keys(feeds).map(readFeed)).finally(() => {
    inFlight = null;
    $("refresh").removeAttribute("aria-busy");
    if (!document.hidden) timer = setTimeout(refresh, 10000);
  });
  return inFlight;
}

if (!["127.0.0.1", "localhost"].includes(location.hostname) || location.port !== "9230") {
  location.replace("society.html" + location.search + location.hash);
} else {
  mountHostedCommunities($("hosted-communities"));
  document.querySelector('.skip').addEventListener('click', event => {
    event.preventDefault();
    $("main-content").focus();
  });
  $("atlas-trial").addEventListener("change", event => { trialId = event.target.value; renderOverview(); });
  $("refresh").addEventListener("click", refresh);
  window.addEventListener("hashchange", () => renderRoute({ navigation: true }));
  document.addEventListener("visibilitychange", () => { if (document.hidden) clearTimeout(timer); else refresh(); });
  renderRoute();
  refresh();
}
