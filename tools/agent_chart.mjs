// SPDX-License-Identifier: GPL-3.0-only
// Regenerate the README figure with node tools/agent_chart.mjs.
import assert from 'node:assert/strict';
import { readFileSync, writeFileSync } from 'node:fs';

const file = path => new URL('../' + path, import.meta.url);
const read = path => readFileSync(file(path), 'utf8');
const native = JSON.parse(read('results/agent-linux.json'));
const portable = JSON.parse(read('results/agent-portable.json'));
const levels = native.method.workers;
const cycles = native.method.cycles_per_case;
const rows = [...native.rows, ...portable.rows];
const series = [
  { id: 'bloodstudio', name: 'BloodStudio', color: '#dc1f3a' },
  { id: 'rustudio', name: 'Rustudio', color: '#282625' },
  { id: 'portable', name: 'Portable', color: '#63838c' },
];
assert.deepEqual(levels, [1, 2, 4, 8, 16]);
for (const key of ['workers', 'project', 'cycles_per_case', 'protocol', 'workload']) {
  assert.deepEqual(native.method[key], portable.method[key]);
}
assert.equal(native.method.project, 'JumpLab');
assert.equal(rows.length, levels.length * series.length);
for (const row of rows) {
  assert.equal(row.samples, cycles);
  assert.equal(row.successes, cycles);
}

const ink = '#181716', paper = '#f6f2e8';
const fmt = n => n.toLocaleString('en-US', { maximumFractionDigits: 1 });
const number = n => Number(n.toFixed(2));
const logo = read('docs/media/wordmark.svg').match(/<path\b[^>]+\/>/g);
assert(logo?.length);
const svg = [
  '<svg xmlns="http://www.w3.org/2000/svg" width="1240" height="664" viewBox="0 0 1240 664" role="img" aria-labelledby="title desc">',
  '<title id="title">JumpLab scripted MCP benchmark</title>',
  '<desc id="desc">Successful read, edit and build cycles per second and sampled peak resident memory across all servers and tools. Each set of bars shows BloodStudio, Rustudio and Portable in that order. ' +
    cycles + ' cycles per case. Portable ran separately. These are scripted clients without AI calls.</desc>',
  '<rect width="1240" height="664" fill="' + paper + '"/>',
  '<g fill="#dc1f3a" fill-rule="evenodd" transform="translate(38 24) scale(.34)">',
  ...logo, '</g>',
  '<g fill="' + ink + '" font-family="Noto Sans, Arial, Liberation Sans, sans-serif">',
];

function text(x, y, value, size, anchor = 'start', weight = 700, scale = 1, tracking = 0) {
  svg.push(`<text transform="translate(${x} ${y}) scale(${scale} 1)" text-anchor="${anchor}" font-size="${size}" font-weight="${weight}" letter-spacing="${tracking}">${value}</text>`);
}
function rule(x1, y1, x2, y2, width, color = ink) {
  svg.push(`<path d="M${x1} ${y1}L${x2} ${y2}" stroke="${color}" stroke-width="${width}"/>`);
}

function panel(offset, title, metric, step, divisions, unit) {
  const x = offset + 68, top = 202, bottom = 490;
  const stride = 98, width = stride * levels.length;
  const max = step * divisions;
  text(offset, 161, title, 53, 'start', 900, .75, -1.3);
  for (let i = 0; i <= divisions; i++) {
    const y = number(bottom - (bottom - top) * i / divisions);
    text(x - 15, y + 7, fmt(step * i), 22, 'end', 600, .92);
    rule(x, y, x + width, y, i ? 1.5 : 2.5, i ? '#c8c3b9' : ink);
  }
  levels.forEach((workers, i) => {
    const center = x + (i + .5) * stride;
    text(center, 525, workers, 26, 'middle', 800);
    series.forEach(({ id, color, name }, index) => {
      const row = rows.find(row => row.tool === id && row.workers === workers);
      const value = row?.[metric];
      assert(Number.isFinite(value) && value > 0 && value <= max,
        'Missing data or axis too short for ' + id + ' ' + metric);
      const y = number(bottom - (bottom - top) * value / max);
      const label = `${name}, ${workers} worker${workers === 1 ? '' : 's'}: ${fmt(value)} ${unit}`;
      svg.push(`<rect x="${center + (index - 1) * 25 - 11}" y="${y}" width="22" height="${number(bottom - y)}" fill="${color}"><title>${label}</title></rect>`);
    });
  });
  text(x + width / 2, 563, 'CONCURRENT WORKERS', 20, 'middle', 800, .92, 1.5);
}

text(1200, 62, 'JUMPLAB  /  SCRIPTED MCP BENCHMARK', 32, 'end', 900, .8, .7);
rule(40, 96, 1200, 96, 4);
rule(620, 123, 620, 568, 1.5, '#c8c3b9');
panel(40, 'CYCLES PER SECOND', 'throughput_per_s', 100, 5, 'cycles/s');
panel(642, 'PEAK RSS (MiB)', 'peak_rss_mib', 400, 4, 'MiB');
rule(40, 589, 1200, 589, 2);
series.forEach(({ name, color }, i) => {
  const x = [40, 306, 516][i];
  svg.push(`<rect x="${x}" y="614" width="24" height="24" fill="${color}"/>`);
  text(x + 38, 636, name, 27, 'start', 800, .92);
});
text(1200, 635, fmt(cycles) + ' CYCLES PER CASE', 23, 'end', 800, .88, 1.1);
svg.push('</g>', '</svg>', '');
writeFileSync(file('docs/media/agent-results.svg'), svg.join('\n'));
