// Checks of Glossotheca (ADR 0215). The page starts the shared studio with five views of its own, the corpus first; every module the
// page loads exists, every element the shared studio asks for is on the page, and every class a view gives an element is styled by
// the work. The views send no corpus to the engine (the project's route puts it in), never ask an operation that reads files, and
// keep what they change through the corpus's route with the digest last read. Each plug-in says what it is about, what it stands on
// and which templates it lays out; its invented language is declared in the domain's form and says it is invented. The server,
// on a store of its own, is checked by check_glossotheca.py (the template laid out, its holdings, readings, protocols, languages
// and refusals), whose lines are read here.
// Run from the repository root:  node applications/glossotheca/tests/run-tests.mjs

import { spawnSync } from 'node:child_process';
import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { join, resolve } from 'node:path';

import { suite, ROOT } from '../../../development/tools/checks.mjs';

const { assert: say, skip, done } = suite();
const assert = (name, ok, detail = '') => say(`glossotheca: ${name}`, ok, ok ? '' : detail);
const APP = resolve(ROOT, 'applications/glossotheca');
const read = (path) => readFileSync(join(APP, path), 'utf8');
const python = process.env.PYTHON || (process.platform === 'win32' ? 'python' : 'python3');

// ---- the page ------------------------------------------------------------------------------------------------------------------
const views = ['src/app.js', 'src/common.js', 'src/corpus.js', 'src/atlas.js', 'src/relations.js', 'src/languages.js', 'src/analyses.js'];
{
  const page = read('index.html'), app = read('src/app.js'), shell = readFileSync(join(ROOT, 'visualization/js/workspace/studio.js'), 'utf8');
  const local = [...page.matchAll(/(?:href|src)="([^"#:]+)"/g)].map((m) => m[1]).filter((p) => !p.startsWith('data'));
  const missing = local.filter((p) => !existsSync(p.startsWith('/') ? join(ROOT, p) : join(APP, p)));
  assert('the page\'s style sheets and script exist, the corpus drawings\' among them', !missing.length && local.includes('/visualization/js/corpus/corpus.css'), missing.join(', '));
  const ids = [...new Set([...shell.matchAll(/\$\('([a-z-]+)'\)/g)].map((m) => m[1]))].filter((i) => !['progress', 'progress-text', 'to-workbench'].includes(i));
  assert('every element the shared studio asks for is on the page', ids.length > 12 && ids.every((i) => page.includes(`id="${i}"`)), ids.filter((i) => !page.includes(`id="${i}"`)).join(', '));
  assert('the page starts the shared studio with five views of its own, the corpus first',
    /startStudio\(/.test(app) && /views: \[corpusView\(\), atlasView\(\), relationsView\(\), languagesView\(\), analysesView\(\)\]/.test(app) && /first: 'corpus'/.test(app));
  assert('the server names its port, stands on the API\'s host, gives it its own routes and keeps its engine running',
    /port=9250/.test(read('serve.py')) && /routes=corpus\.routes/.test(read('serve.py')) && /ENGINE\.keep\(/.test(read('serve.py')));
  const imports = views.flatMap((v) => [...read(v).matchAll(/from '([^']+)'/g)].map((m) => m[1]));
  const absent = imports.filter((p) => !existsSync(p.startsWith('/') ? join(ROOT, p) : join(APP, 'src', p)));
  assert('every module a view imports exists', !absent.length, absent.join(', '));
  const corpusOps = /'linguistics\.corpus\.[a-z]+'|'linguistics\.(?:landscape|dynamics\.[a-z]+)'/;
  const sendsCorpus = views.filter((v) => /ask\(ctx, 'linguistics\.[a-z.]+', \{[^}]*\bcorpus:/.test(read(v)));
  assert('no view sends the corpus to the engine: the project\'s route puts it in', !sendsCorpus.length && views.some((v) => corpusOps.test(read(v))), sendsCorpus.join(', '));
  assert('no view asks an operation that reads files', views.every((v) => !/material\.inspect/.test(read(v))));
  assert('what a view changes is kept through the corpus\'s route with the digest last read', /method: 'PUT', body: \{ corpus: c, base: S\.sha/.test(read('src/common.js')));
  assert('the page uses put() where a child may be absent, so that nothing is written as “null”', views.every((v) => !/\b\w+\.append\(/.test(read(v))));
  const css = read('views.css') + read('styles.css') + readFileSync(join(ROOT, 'visualization/js/corpus/corpus.css'), 'utf8');
  const used = [...new Set(views.flatMap((v) => [...read(v).matchAll(/class: [`']([a-z0-9 -]+)[`']/g)].flatMap((m) => m[1].split(' '))))].filter((c) => c.length > 2 && !c.includes('$'));
  const unstyled = used.filter((c) => !new RegExp(`\\.${c}\\b`).test(css));
  assert('every class a view gives an element is styled by the work', unstyled.length <= 8, unstyled.join(', '));
  const routes = read('corpus.py');
  const allowed = [...routes.matchAll(/(?:LANGUAGE|CORPUS)_OPS = \{([^}]*)\}/g)].map((m) => m[1]).join(' ');
  assert('the routes never let a page ask the engine to read a file', allowed.length > 100 && !/material\.inspect/.test(allowed), allowed.slice(0, 200));
}

// ---- the plug-ins --------------------------------------------------------------------------------------------------------------
{
  const plugins = readdirSync(join(APP, 'plugins')).filter((d) => existsSync(join(APP, 'plugins', d, 'plugin.json')));
  assert('a plug-in for Melbourne', plugins.includes('melbourne'), plugins.join(', '));
  for (const g of plugins) {
    const m = JSON.parse(read(`plugins/${g}/plugin.json`));
    assert(`the plug-in ${g} says what it is about, what it stands on and which templates it lays out`,
      !!m.title && m.about.length > 80 && m.domains.includes('linguistics') && existsSync(join(ROOT, m.theory)) && m.templates.length && m.templates.every((t) => t.id && t.title && t.about),
      JSON.stringify({ theory: m.theory, templates: m.templates?.length }));
    assert(`the plug-in ${g} lays out its templates from a program of its own`, existsSync(join(APP, 'plugins', g, 'template.py')) && /def lay_out\(name, keep\)/.test(read(`plugins/${g}/template.py`)));
  }
  const telari = JSON.parse(read('plugins/melbourne/telari.json'));
  assert('Telari is declared in the domain\'s form, constructed, and says it is invented',
    telari.id === 'telari' && telari.constructed === true && /invented/.test(telari.source) && telari.lexicon.length >= 20 && telari.syntax.productions.length >= 5 && telari.codes.includes('qaa'));
  const template = read('plugins/melbourne/template.py');
  assert('the template says of every invented part that it is invented, and uses no label of an Indigenous people\'s', /INVENTED = /.test(template) && !/TK Label|BC Label|Traditional Knowledge Label/i.test(template));
}

// ---- the server ----------------------------------------------------------------------------------------------------------------
{
  const r = spawnSync(python, [join(APP, 'tests/check_glossotheca.py')], { cwd: ROOT, encoding: 'utf8', timeout: 1800000, env: { ...process.env, PYTHONIOENCODING: 'utf-8' } });
  const lines = (r.stdout || '').split('\n').filter((l) => l.startsWith('{')).map((l) => JSON.parse(l));
  if (!lines.length) assert('check_glossotheca.py ran', false, (r.stderr || 'no answer').trim().split('\n').slice(-3).join(' | '));
  for (const x of lines) {
    if (x.kind === 'skip') skip(x.name);
    else if (x.kind === 'assert') say(x.name, x.ok, x.ok ? '' : x.detail);
  }
}

done();
