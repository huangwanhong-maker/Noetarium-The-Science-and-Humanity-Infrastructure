export function mountHostedCommunities(details) {
  const element = (tag, className, text) => {
    const node = document.createElement(tag);
    node.className = className;
    if (text) node.textContent = text;
    return node;
  };
  const body = element("div", "hosted-body");
  const controls = element("div", "hosted-controls");
  const label = element("label", "hosted-label", "Community");
  const select = element("select", "hosted-select");
  const status = element("span", "hosted-status");
  status.setAttribute("role", "status");
  const record = element("div", "hosted-record");
  const meta = element("p", "hosted-meta");
  const purpose = element("p", "hosted-purpose");
  const profile = element("a", "hosted-profile", "Public profile");
  select.disabled = true;
  record.hidden = true;
  label.append(select);
  controls.append(label, status);
  record.append(meta, purpose, profile);
  body.append(controls, record);
  details.append(body);

  let communities = [], observed = false, disposed = false, request = null, timer;
  const visible = () => !disposed && details.isConnected && details.open && !document.hidden && !details.closest("[hidden]");
  const count = new Intl.NumberFormat("en");

  function showSelection() {
    const community = communities.find(c => c.name === select.value);
    record.hidden = !community;
    if (!community) return;
    const size = community.head?.size;
    const sizeText = Number.isSafeInteger(size) && size >= 0 ?
      count.format(size) + (size === 1 ? " recorded act" : " recorded acts") : "Record size unavailable";
    meta.textContent = [community.order, sizeText].filter(Boolean).join(" · ");
    purpose.textContent = typeof community.purpose === "string" ? community.purpose : "";
    purpose.hidden = !purpose.textContent;
    // A public profile on this gateway has a fixed path derived from its community name.
    profile.hidden = !/^[a-zA-Z0-9][a-zA-Z0-9_-]*$/.test(community.name);
    if (profile.hidden) profile.removeAttribute("href");
    else profile.href = "/c/" + encodeURIComponent(community.name) + "/profile";
  }

  function updateDirectory(data) {
    if (data.format !== "noetarium.node/1" || !Array.isArray(data.communities) ||
        data.communities.some(c => typeof c?.name !== "string" || !c.name)) throw new Error("Incomplete discovery record");
    const selected = select.value;
    communities = data.communities;
    const options = [...select.options];
    if (options.length !== communities.length || communities.some((c, i) => options[i].value !== c.name)) {
      select.replaceChildren(...communities.map(c => new Option(c.name, c.name)));
      if (communities.some(c => c.name === selected)) select.value = selected;
    }
    observed = true;
    select.disabled = !communities.length;
    const summary = count.format(communities.length) + (communities.length === 1 ? " community" : " communities");
    if (status.textContent !== summary) status.textContent = summary;
    showSelection();
  }

  async function refresh() {
    timer = undefined;
    if (!visible() || request) return;
    const controller = new AbortController();
    request = controller;
    const timeout = setTimeout(() => controller.abort(), 10000);
    if (!observed) status.textContent = "Reading the node…";
    try {
      const response = await fetch("/.well-known/noetarium.json", {
        mode: "same-origin", credentials: "omit", cache: "no-store", redirect: "error", signal: controller.signal,
      });
      if (!response.ok) throw new Error("Discovery unavailable");
      const data = await response.json();
      if (request === controller && visible()) updateDirectory(data);
    } catch {
      if (request === controller && visible()) {
        status.textContent = observed ? "Refresh delayed. Showing the last directory." : "Node directory unavailable.";
      }
    } finally {
      clearTimeout(timeout);
      if (request === controller) {
        request = null;
        if (visible()) timer = setTimeout(refresh, 10000);
      }
    }
  }

  function sync() {
    if (visible()) {
      if (!request && timer === undefined) refresh();
    } else {
      clearTimeout(timer);
      timer = undefined;
      request?.abort();
      request = null;
    }
  }

  const overview = details.closest("#overview");
  const observer = new MutationObserver(sync);
  if (overview) observer.observe(overview, { attributes: true, attributeFilter: ["hidden"] });
  details.addEventListener("toggle", sync);
  document.addEventListener("visibilitychange", sync);
  select.addEventListener("change", showSelection);
  sync();
  return () => {
    disposed = true;
    sync();
    observer.disconnect();
    details.removeEventListener("toggle", sync);
    document.removeEventListener("visibilitychange", sync);
    body.remove();
  };
}
