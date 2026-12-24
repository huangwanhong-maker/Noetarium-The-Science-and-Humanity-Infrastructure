// Run from within the repository: node docs/reports/2026-11-19-kybernesis-evidence-to-action/verify_browser.mjs
import { open } from '../../../applications/urban-studio/tests/cdp.mjs';
import { mkdirSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

const root = new URL('./', import.meta.url);
const build = new URL('.build/', root);
mkdirSync(build, { recursive: true });
const page = await open(new URL('report.html', root).href, {
  port: 9457,
  dir: fileURLToPath(new URL('browser-profile/', build)),
  width: 1440,
  height: 1100,
});
const result = { date: '2026-11-19', viewports: [] };
try {
  await page.until('document.readyState === "complete" && [...document.images].every(x => x.complete && x.naturalWidth > 0)');
  for (const width of [1440, 390]) {
    await page.send('Emulation.setDeviceMetricsOverride', { width, height: 1100, deviceScaleFactor: 1, mobile: width < 600 });
    const state = await page.eval(`({
      width: innerWidth,
      figures: document.querySelectorAll('figure').length,
      imagesLoaded: [...document.images].every(x => x.complete && x.naturalWidth > 0),
      math: document.querySelectorAll('math').length,
      references: document.querySelectorAll('.csl-entry').length,
      numberedEquations: document.querySelectorAll('.equation').length,
      brokenReferences: [...document.querySelectorAll('a[href^="#"]')].filter(a => !document.getElementById(decodeURIComponent(a.getAttribute('href').slice(1)))).length,
      scrollWidth: document.documentElement.scrollWidth
    })`);
    if (state.figures !== 7 || !state.imagesLoaded || state.math < 10 || state.references !== 13 || state.numberedEquations !== 11 || state.brokenReferences || state.scrollWidth > state.width + 1) {
      throw new Error(`Browser check failed: ${JSON.stringify(state)}`);
    }
    result.viewports.push(state);
    await page.eval('scrollTo(0, 0)');
    await page.shot(fileURLToPath(new URL(`browser-${width}.png`, build)));
  }
  result.errors = page.errors;
  if (page.errors.length) throw new Error(page.errors.join('\n'));
  result.status = 'PASS';
  writeFileSync(new URL('verification/browser-checks.json', root), `${JSON.stringify(result, null, 2)}\n`);
  console.log(JSON.stringify(result, null, 2));
} finally {
  await page.close();
}
