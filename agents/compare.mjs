// SPDX-License-Identifier: GPL-3.0-only
// Host-side, read-only review of two registered copies. Never offered over MCP.
import { createHash } from 'node:crypto';
import { realpathSync } from 'node:fs';
import path from 'node:path';
import { Workspace } from './workspace.mjs';

const budget = 64 * 1024;
const labels = ['A', 'B'];

// Keep a script from injecting fake headings, direction changes or terminal codes.
function visible(text) {
  return JSON.stringify(text).slice(1, -1).replace(/[\x7f-\x9f\p{Cf}\u2028\u2029]/gu,
    c => '\\u{' + c.codePointAt(0).toString(16) + '}');
}

function line(label, text, at) {
  if (text === undefined) return '    ' + label + '  (absent)';
  if (!text.length) return '    ' + label + '  (empty)';
  let start = 0, number = 1;
  for (let i=0; i<at; ++i) if (text[i] === '\n') { start = i + 1; ++number; }
  const end = text.indexOf('\n', at);
  const from = Math.max(start, at - 64);
  const to = Math.min(end < 0 ? text.length : end, from + 180);
  const suffix = to === end ? '\\n' : to === text.length ? '  [EOF]' : '…';
  return '    ' + label + '  L' + number + '  ' +
    (from > start ? '…' : '') + visible(text.slice(from, to)) + suffix;
}

// One excerpt per differing version, centred on the first changed character.
// Linear even for a two-megabyte single-line source. Avoid a quadratic LCS.
function excerpt(base, copy, label) {
  let at = 0;
  if (base !== undefined && copy !== undefined)
    while (at < base.length && base[at] === copy[at]) ++at;
  return line('–', base, at) + '\n' + line(label, copy, at);
}

function report(left, right, base, versions, origins) {
  const header = [
    'A  ' + left + '    /    B  ' + right,
    'Scripts and opted-in Blood drafts vs current project (–). First differences only.',
  ];
  const byCopy = condition => labels.filter((_, i) => condition(i)).join(' and ');
  const unknown = byCopy(i => origins[i] === null);
  const drift = byCopy(i => origins[i] !== null && origins[i] !== base.revision);
  const assets = byCopy(i => versions[i].otherRevision !== base.otherRevision);
  if (unknown) header.push('Fork baseline unknown for ' + unknown + '.');
  if (drift) header.push('Project changed since the fork of ' + drift + '. Review against current inputs.');
  if (assets) header.push('Other Rojo inputs differ in ' + assets + '. Review these separately.');

  const [a, b] = versions.map(v => v.sources);
  const files = new Set([...base.sources.keys(), ...a.keys(), ...b.keys()]);
  const rows = [];
  let conflicts = 0;
  for (const name of [...files].sort()) {
    const original = base.sources.get(name), x = a.get(name), y = b.get(name);
    if (original === x && original === y) continue;
    const conflict = original !== x && original !== y && x !== y;
    if (conflict) ++conflicts;
    rows.push({name, original, x, y, conflict});
  }

  if (!rows.length) header.push('No script or draft differences.');
  let text = header.join('\n') + '\n';
  let remaining = budget - Buffer.byteLength(text) - 128;
  rows.sort((a,b) => Number(b.conflict) - Number(a.conflict));
  for (const [i, {name, original, x, y, conflict}] of rows.entries()) {
    const kind = value => value === undefined ? 'removed' : original === undefined ? 'added' : 'edited';
    const status = conflict ? 'CONFLICT  A ' + kind(x) + ', B ' + kind(y) :
      x === y ? 'SAME  ' + kind(x) : x === original ? 'B  ' + kind(y) : 'A  ' + kind(x);
    let entry = '\n' + status + '    ' + visible(name);
    if (x !== original) entry += '\n' + excerpt(original, x, x === y ? 'A+B' : 'A');
    if (y !== original && x !== y) entry += '\n' + excerpt(original, y, 'B');
    entry += '\n';
    remaining -= Buffer.byteLength(entry);
    if (remaining < 0) { text += '\n' + (rows.length - i) + ' more file(s) omitted.\n'; break; }
    text += entry;
  }
  return {changes:rows.length, conflicts, report:text};
}

async function compare(args) {
  const [file, left, right] = args;
  if (args.length !== 3 || !path.isAbsolute(file) || path.normalize(file) !== file ||
      realpathSync.native(file) !== file || !left || !right || left.toLowerCase() === right.toLowerCase())
    throw new Error();
  const manifest = path.basename(file);
  const ws = new Workspace(path.dirname(file), {manifest, engine:false});
  const origins = [await ws.reviewBase(left), await ws.reviewBase(right)];
  const base = await ws.reviewSnapshot();
  const versions = [await ws.reviewSnapshot(left), await ws.reviewSnapshot(right)];
  // Bind the desktop selection to ordered IDs and all scoped inputs, including
  // binary models and manifests for which we intentionally show no source text.
  const revision = createHash('sha256').update(JSON.stringify([
    manifest, left, right, origins, base.revision, ...versions.map(v => v.revision),
  ])).digest('hex');
  return {left, right, revision, ...report(left, right, base, versions, origins)};
}

try {
  const result = await compare(process.argv.slice(2));
  process.stdout.write(JSON.stringify(result) + '\n');
} catch (error) {
  // Workspace errors contain fixed diagnostics. Never forward OS paths or data.
  const reason = error?.constructor?.name === 'WorkspaceError' ? error.message :
    'Select a local project and two different, valid copies. Check paths and UTF-8 sources.';
  console.error('Cannot compare copies. ' + reason);
  process.exitCode = 1;
}
