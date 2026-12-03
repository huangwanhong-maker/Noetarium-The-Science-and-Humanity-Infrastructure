// What the civic page asks of its server (serve.py, /api/civic/...): readings by GET, changes by POST as JSON from this page alone.
// A person given a key of their own holds it on their device; every request then carries it, and the node answers for that person.

const KEY = 'koinonia.key';
let held = '';
try { held = localStorage.getItem(KEY) || ''; } catch { held = ''; }

export const key = () => held;
export function holdKey(value) {
  held = value || '';
  try { if (held) localStorage.setItem(KEY, held); else localStorage.removeItem(KEY); } catch { /* a device that keeps nothing holds the key for this visit */ }
}
const carried = () => (held ? { Authorization: `Bearer ${held}` } : {});

async function answer(response) {
  let body = {};
  try { body = await response.json(); } catch { /* an empty or broken answer is told by its status */ }
  if (!response.ok) {
    const error = new Error(body.error || `the server answered ${response.status}`);
    error.status = response.status;
    throw error;
  }
  return body;
}

export function get(path, params = {}) {
  const query = Object.entries(params).filter(([, v]) => v !== undefined && v !== null && v !== '').map(([k, v]) => `${encodeURIComponent(k)}=${encodeURIComponent(v)}`).join('&');
  return fetch(`/api/civic/${path}${query ? `?${query}` : ''}`, { cache: 'no-store', headers: carried() }).then(answer);
}

export function post(path, body = {}) {
  return fetch(`/api/civic/${path}`, { method: 'POST', headers: { 'Content-Type': 'application/json', ...carried() }, body: JSON.stringify(body) }).then(answer);
}

export const group = (name) => `groups/${encodeURIComponent(name)}`;
