// Publication-copy wording revisions; repository source figures retain their text.
import { open } from '../../../applications/urban-studio/tests/cdp.mjs';
import { readFileSync, writeFileSync, copyFileSync, mkdirSync } from 'node:fs';
import { createHash } from 'node:crypto';
import { fileURLToPath } from 'node:url';

const root = new URL('./', import.meta.url);
const figures = new URL('figures/', root);
const originals = new URL('original/', figures);
const manifestPath = new URL('manifest.json', figures);
const manifest = JSON.parse(readFileSync(manifestPath, 'utf8').replace(/^\uFEFF/, ''));
const replacements = {
  'fig-1-loop': [
    ['across the three registers', 'across the registers'],
    ['referred to, not recorded', 'referred condition'],
    ['examples (not elements of the loop)', 'operator-declared examples'],
    ['referred to, not established', 'ontological reference'],
  ],
  'fig-7-rules': [
    ['7  Changes preserve the system', '7  System of the revised policy'],
    ['8  Changes by empowered holders', '8  Authority for policy revision'],
    ['9  Changes answer the holder’s own uptake', '9  Uptake addressed by policy revision'],
  ],
};
mkdirSync(originals, { recursive: true });
if (!manifest.original_files) {
  manifest.original_files = [];
  for (const stem of Object.keys(replacements)) {
    for (const extension of ['svg', 'pdf', 'png']) {
      const name = `${stem}.${extension}`;
      copyFileSync(new URL(name, figures), new URL(name, originals));
      const entry = manifest.files.find(item => item.file === `figures/${name}`);
      manifest.original_files.push({ ...entry, file: `figures/original/${name}` });
    }
  }
}

const page = await open('about:blank', {
  port: 9458,
  dir: fileURLToPath(new URL('.build/figure-browser/', root)),
  width: 1200,
  height: 800,
});
try {
  for (const [stem, edits] of Object.entries(replacements)) {
    let svg = readFileSync(new URL(`${stem}.svg`, originals), 'utf8');
    for (const [before, after] of edits) {
      if (!svg.includes(before)) throw new Error(`Missing source phrase: ${before}`);
      svg = svg.replace(before, after);
    }
    writeFileSync(new URL(`${stem}.svg`, figures), svg);
    const [, widthText, heightText] = svg.match(/viewBox="0 0 ([\d.]+) ([\d.]+)"/);
    const width = Number(widthText), height = Number(heightText);
    await page.send('Emulation.setDeviceMetricsOverride', { width, height, deviceScaleFactor: 2, mobile: false });
    const html = `<!doctype html><html><head><meta charset="utf-8"><style>@page{size:${width}px ${height}px;margin:0}html,body{margin:0;padding:0;width:${width}px;height:${height}px;background:white}svg{display:block;width:${width}px;height:${height}px}</style></head><body>${svg}</body></html>`;
    await page.eval(`document.open();document.write(${JSON.stringify(html)});document.close()`);
    await page.eval('document.fonts.ready.then(() => true)');
    const pdf = await page.send('Page.printToPDF', {
      displayHeaderFooter: false, printBackground: true, preferCSSPageSize: true,
      paperWidth: width / 96, paperHeight: height / 96,
      marginTop: 0, marginBottom: 0, marginLeft: 0, marginRight: 0,
    });
    writeFileSync(new URL(`${stem}.pdf`, figures), Buffer.from(pdf.data, 'base64'));
    await page.shot(fileURLToPath(new URL(`${stem}.png`, figures)));
    for (const extension of ['svg', 'pdf', 'png']) {
      const entry = manifest.files.find(item => item.file === `figures/${stem}.${extension}`);
      const data = readFileSync(new URL(`${stem}.${extension}`, figures));
      const gitData = extension === 'svg' ? Buffer.from(data.toString('utf8').replace(/\r\n/g, '\n')) : data;
      const original = manifest.original_files.find(item => item.file === `figures/original/${stem}.${extension}`);
      Object.assign(entry, {
        bytes: data.length,
        sha256: createHash('sha256').update(data).digest('hex'),
        git_blob: createHash('sha1').update(`blob ${gitData.length}\0`).update(gitData).digest('hex'),
        source_git_blob: original.git_blob,
        original_file: original.file,
        adaptation: 'Positive labels and descriptive panel captions; diagram geometry and references retained.',
      });
    }
    console.log(`Revised publication labels: ${stem}`);
  }
  manifest.wording_revisions = replacements;
  writeFileSync(manifestPath, `${JSON.stringify(manifest, null, 2)}\n`);
} finally {
  await page.close();
}
