// SPDX-License-Identifier: GPL-3.0-only
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { Workspace } from '../agents/workspace.mjs';

const cli = fileURLToPath(new URL('../agents/compare.mjs', import.meta.url));

async function fixture(t) {
  const parent = fs.mkdtempSync(path.join(fs.realpathSync.native(os.tmpdir()), 'BS review '));
  t.after(() => fs.rmSync(parent, { recursive: true, force: true, maxRetries: 3 }));
  const root = path.join(parent, 'Example');
  fs.mkdirSync(path.join(root, 'src'), {recursive:true});
  const manifest = path.join(root, 'Demo place.project.json');
  fs.writeFileSync(manifest, JSON.stringify({tree:{Shared:{$path:'src'}}}));
  const put = (dir, name, data) => fs.writeFileSync(path.join(dir, 'src', name), data);
  put(root, 'Jump.lua', '-- comment\r\nreturn 8\r\n');
  put(root, 'Rules.luau', 'return true');
  put(root, 'Jump.blood', 'namespace gameplay\n');
  put(root, 'outside.blood', 'ignore this');
  fs.writeFileSync(path.join(root, 'bloodstudio.drafts.json'), JSON.stringify({drafts:['src/Jump.blood']}));
  const ws = new Workspace(root);
  const a = (await ws.run('fork_project', {id:'jump'})).root;
  const b = (await ws.run('fork_project', {id:'hud'})).root;
  const run = (...args) => {
    const child = spawnSync(process.execPath, [cli, ...args], {encoding:'utf8', timeout:15000});
    assert.ifError(child.error);
    return child;
  };
  const review = (...ids) => {
    const child = run(manifest, ...(ids.length ? ids : ['jump','hud']));
    assert.equal(child.status, 0, child.stderr);
    const result = JSON.parse(child.stdout);
    assert.match(result.revision, /^[a-f0-9]{64}$/);
    return result;
  };
  const reject = (...args) => {
    const child = run(...args);
    assert.equal(child.status, 1);
    assert.equal(child.stdout, '');
    assert.ok(child.stderr.trim() && !child.stderr.includes(parent));
  };
  return {root, a, b, manifest, put, review, reject};
}

test('live comparison is read-only and flags divergent scripts and equal draft edits', async t => {
  const {root, a, b, put, review} = await fixture(t);
  const initial = review();
  assert.equal(initial.changes, 0);
  assert.equal(initial.conflicts, 0);
  assert.doesNotMatch(initial.report, /unknown|changed since/i);
  assert.notEqual(review('hud','jump').revision, initial.revision);
  put(a, 'Jump.lua', '-- comment\r\nreturn 16\r\n');
  put(b, 'Jump.lua', '-- comment\r\nreturn 22\r\n');
  for (const dir of [a, b]) put(dir, 'Jump.blood', 'namespace gameplay\n// revision\n');
  put(a, 'outside.blood', 'ignore this');
  const before = [root, a, b].map(dir => fs.readdirSync(dir));
  const result = review();
  assert.equal(result.left, 'jump');
  assert.equal(result.right, 'hud');
  assert.equal(result.changes, 2);
  assert.equal(result.conflicts, 1);
  assert.match(result.report, /CONFLICT.*src\/Jump.lua/);
  assert.match(result.report, /SAME.*src\/Jump.blood/);
  for (const n of [8, 16, 22]) assert.match(result.report, new RegExp('2 .*return ' + n));
  assert.doesNotMatch(result.report, /outside.blood|ignore this/);
  assert.ok(!result.report.includes(root));
  assert.notEqual(result.revision, initial.revision);
  assert.deepEqual(review(), result);
  assert.deepEqual([root, a, b].map(dir => fs.readdirSync(dir)), before);
  assert.equal(fs.readFileSync(path.join(root, 'src/Jump.lua'), 'utf8'), '-- comment\r\nreturn 8\r\n');
});

test('additions, deletions, changed base, manifest and auxiliary files change the review', async t => {
  const {root, a, b, put, manifest, review} = await fixture(t);
  put(a, 'New.lua', '');
  fs.unlinkSync(path.join(b, 'src/Rules.luau'));
  const r = review();
  assert.equal(r.changes, 2);
  assert.equal(r.conflicts, 0);
  assert.match(r.report, /added.*src\/New.lua/);
  assert.match(r.report, /removed.*src\/Rules.luau/);
  put(a, 'data.json', '{}');
  const data = review();
  assert.equal(data.changes, 2);
  assert.notEqual(data.revision, r.revision);
  assert.match(data.report, /Other Rojo inputs differ.*A/);
  fs.appendFileSync(manifest, '\n');
  const base = review();
  assert.notEqual(base.revision, data.revision);
  assert.match(base.report, /changed since.*A.*B/);
  put(root, 'Jump.lua', 'return 99');
  assert.notEqual(review().revision, base.revision);
});

test('rejects invalid IDs, traversal, missing or replaced copies, links and busy workspaces', async t => {
  const {root, a, b, manifest, reject} = await fixture(t);
  reject(manifest, 'jump', 'jump');
  reject(manifest, 'jump', '../hud');
  reject(manifest, 'jump', 'missing');
  reject(manifest, 'jump', 'hud', 'extra');
  reject('default.project.json', 'jump', 'hud');
  reject(root + path.sep + '..' + path.sep + path.basename(root) + path.sep + path.basename(manifest), 'jump', 'hud');
  const lock = path.join(root, '.bloodstudio/write.lock');
  fs.mkdirSync(lock);
  reject(manifest, 'jump', 'hud');
  fs.rmdirSync(lock);
  const linked = path.join(b, 'src/alias.lua');
  fs.linkSync(path.join(a, 'src/Jump.lua'), linked);
  reject(manifest, 'jump', 'hud');
  fs.unlinkSync(linked);
  fs.symlinkSync(path.join(b, 'src'), path.join(a, 'src/link'), process.platform === 'win32' ? 'junction' : 'dir');
  reject(manifest, 'jump', 'hud');
  fs.unlinkSync(path.join(a, 'src/link'));
  fs.renameSync(b, b + '-old');
  fs.cpSync(b + '-old', b, {recursive:true});
  reject(manifest, 'jump', 'hud');
});

test('summaries stay bounded and escape misleading control characters', async t => {
  const {a, b, put, review} = await fixture(t);
  for (let i=0; i<340; i++) put(a, 'Extra' + i + '.lua', 'x'.repeat(4096));
  put(a, 'Jump.lua', '-- comment\r\n\u202e\x1b[0m\u2028\n');
  put(b, 'Jump.lua', 'return 12');
  const r = review();
  assert.equal(r.changes, 341);
  assert.equal(r.conflicts, 1);
  assert.match(r.report, /CONFLICT.*Jump.lua/);
  assert.ok(r.report.includes('omitted'));
  assert.ok(r.report.includes('\\u{202e}\\u001b'));
  assert.doesNotMatch(r.report, /[\u202e\x1b\u2028]/);
  assert.ok(Buffer.byteLength(r.report) <= 64 * 1024);
});

test('older registrations stay readable with an explicit unknown baseline', async t => {
  const {root, a, b, put, review} = await fixture(t);
  const registry = path.join(root, '.bloodstudio/workspaces.json');
  const index = JSON.parse(fs.readFileSync(registry, 'utf8'));
  const current = review();
  for (const item of index.folders) delete item.base;
  fs.writeFileSync(registry, JSON.stringify(index));
  const legacy = review();
  assert.match(legacy.report, /baseline unknown for A and B/);
  assert.notEqual(current.revision, legacy.revision);
  put(a, 'Jump.lua', 'return 16');
  fs.unlinkSync(path.join(b, 'src/Jump.lua'));
  const changed = review();
  assert.equal(changed.conflicts, 1);
  assert.match(changed.report, /CONFLICT  A edited, B removed/);
});
