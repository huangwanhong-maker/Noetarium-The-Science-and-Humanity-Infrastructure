// Checks of the Emerging Computing Workbench (ADR 0223, ADR 0224). Every module the page loads exists, every view it names is drawn by a module, every element its
// script asks for is on the page, and no page module computes an energy: every number is the engines'. The recipe holds a step for
// the ledger and for each family whose engine is written. The server, on a free port, is checked by check_workbench.py (every
// experiment run at its defaults and its account held to its invariants, figures changed by hand, refusals), whose lines are read
// here.
// Run from the repository root:  node applications/emerging-computing-workbench/tests/run-tests.mjs

import { spawnSync } from 'node:child_process';
import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { join, resolve } from 'node:path';

import { suite, ROOT } from '../../../development/tools/checks.mjs';

const { assert: say, skip, done } = suite();
const assert = (name, ok, detail = '') => say(`emerging computing workbench: ${name}`, ok, ok ? '' : detail);
const APP = resolve(ROOT, 'applications/emerging-computing-workbench');
const read = (path) => readFileSync(join(APP, path), 'utf8');
const python = process.env.PYTHON || (process.platform === 'win32' ? 'python' : 'python3');

{
  const page = read('index.html');
  const local = [...page.matchAll(/(?:href|src)="([^"#:]+)"/g)].map((m) => m[1]).filter((p) => !p.startsWith('data'));
  const missing = local.filter((p) => !existsSync(p.startsWith('/') ? join(ROOT, p) : join(APP, p)));
  assert('the page\'s style sheets and script exist, the energy drawings\' among them', !missing.length && local.includes('/visualization/js/energy/energy.css'), missing.join(', '));
  const modules = readdirSync(join(APP, 'src')).filter((f) => f.endsWith('.js'));
  const imports = modules.flatMap((m) => [...read(`src/${m}`).matchAll(/from '([^']+)'/g)].map((x) => x[1]));
  const absent = imports.filter((p) => !existsSync(p.startsWith('/') ? join(ROOT, p) : join(APP, 'src', p)));
  assert('every module the page imports exists', !absent.length, absent.join(', '));
  const ids = [...new Set(modules.flatMap((m) => [...read(`src/${m}`).matchAll(/\$\('#([a-z-]+)'/g)].map((x) => x[1])))];
  const drawn = (i) => page.includes(`id="${i}"`) || modules.some((m) => read(`src/${m}`).includes(`id="${i}"`));
  assert('every element the script asks for by id is on the page or drawn by a module', ids.length >= 5 && ids.every(drawn), ids.filter((i) => !drawn(i)).join(', '));
  const tabs = [...page.matchAll(/data-view="([a-z]+)"/g)].map((m) => m[1]);
  assert('every view the page names is drawn', tabs.length === 6 && tabs.every((t) => new RegExp(`\\b${t}: \\w+View`).test(read('src/main.js'))), tabs.join(', '));
  const computing = modules.filter((m) => /Math\.log\(|k_B\s*\*|1\.380649e-23/.test(read(`src/${m}`)));
  assert('no page module computes an energy: every number is the engines\'', !computing.length, computing.join(', '));
  assert('the server names its port and keeps the engines running', /default=9270/.test(read('serve.py')) && /\.keep\(1\)/.test(read('serve.py')));
  const recipe = JSON.parse(read('recipe.json'));
  const written = readdirSync(join(ROOT, 'api/cpp/engines/physical-computing')).filter((d) => d !== 'ledger' && existsSync(join(ROOT, 'api/cpp/engines/physical-computing', d, 'main.cpp')));
  assert('the recipe builds the ledger and every family whose engine is written', recipe.steps[0].id === 'ledger' && written.every((f) => recipe.steps.some((s) => s.id === f)),
    written.filter((f) => !recipe.steps.some((s) => s.id === f)).join(', '));
}

{
  const r = spawnSync(python, [join(APP, 'tests/check_workbench.py')], { cwd: ROOT, encoding: 'utf8', timeout: 3600000, env: { ...process.env, PYTHONIOENCODING: 'utf-8' } });
  const lines = (r.stdout || '').split('\n').filter((l) => l.startsWith('{')).map((l) => JSON.parse(l));
  if (!lines.length) assert('check_workbench.py ran', false, (r.stderr || 'no answer').trim().split('\n').slice(-3).join(' | '));
  for (const x of lines) {
    if (x.kind === 'skip') skip(x.name);
    else if (x.kind === 'assert') say(x.name, x.ok, x.ok ? '' : x.detail);
  }
}

done();
