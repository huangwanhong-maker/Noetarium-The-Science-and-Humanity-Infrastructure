// What the civic page asks of its server (serve.py, /api/civic/...): readings by GET, changes by POST as JSON from this page alone.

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
  return fetch(`/api/civic/${path}${query ? `?${query}` : ''}`, { cache: 'no-store' }).then(answer);
}

export function post(path, body = {}) {
  return fetch(`/api/civic/${path}`, { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) }).then(answer);
}

export const group = (name) => `groups/${encodeURIComponent(name)}`;
