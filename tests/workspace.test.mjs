// SPDX-License-Identifier: GPL-3.0-only
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import { fileURLToPath } from 'node:url';
import { Workspace } from '../agents/workspace.mjs';

const script = 'src/Set Jump.server.luau';
const initial = '\uFEFF-- Demo\r\nlocal jump = 8\r\n';
const request = { path: script, find: 'jump = 8', replace: 'jump = 16' };
const manifest = 'Demo place.project.json';
const windows = process.platform === 'win32';

function fixture(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'bloodstudio test '));
  t.after(() => fs.rmSync(parent, { recursive: true, force: true }));
  const root = path.join(parent, 'Project');
  fs.mkdirSync(path.join(root, 'src'), { recursive: true });
  const put = (name, data) => fs.writeFileSync(path.join(root, name), data);
  const get = name => fs.readFileSync(path.join(root, name), 'utf8');
  const configure = ref => put(manifest, JSON.stringify({
    name: 'Demo', tree: { Scripts: { $path: ref }, Shared: { $path: 'shared.lua' } },
  }));
  configure('./src');
  put(script, initial);
  put('shared.lua', 'return true');
  put('other.luau', 'return false');
  put('src/.env', 'excluded');
  return { root, parent, put, get, configure, ws: new Workspace(root) };
}

test('lists scoped files, enforces one literal match, preserves BOM and CRLF', async t => {
  const { ws, get } = fixture(t);
  assert.deepEqual(await ws.run('list_scripts'), { scripts: ['shared.lua', script] });
  await assert.rejects(ws.run('read_script', { path: 'other.luau' }));
  await assert.rejects(ws.run('edit_script', request), /read_script/);
  assert.deepEqual(await ws.run('read_script', { path: script }), { path: script, content: initial });
  for (const find of ['', 'not here', '\r\n']) {
    await assert.rejects(ws.run('edit_script', { ...request, find }));
  }
  assert.deepEqual(await ws.run('edit_script', { ...request, replace: 'jump = 16 -- $&' }),
    { path: script, changed: true });
  assert.equal(get(script), '\uFEFF-- Demo\r\nlocal jump = 16 -- $&\r\n');
});

test('expected text and remembered revisions detect conflicts between agents', async t => {
  const { root, ws, get } = fixture(t);
  await ws.run('read_script', { path: script });
  const other = new Workspace(root);
  await other.run('edit_script', { ...request, expected: initial, find: 'Demo', replace: 'Edited' });
  await assert.rejects(ws.run('edit_script', request), /Conflict/);
  await assert.rejects(ws.run('edit_script', { ...request, expected: initial }), /Conflict/);
  assert.equal(get(script), initial.replace('Demo', 'Edited'));
});

test('only registered isolated copies are accessible after restarting', async t => {
  const { root, ws, get } = fixture(t);
  const copy = await ws.run('fork_project', { id: 'alpha' });
  assert.equal(path.dirname(copy.root), path.dirname(ws.root));
  assert.equal(copy.id, 'alpha');
  for (const file of ['src/.env', 'other.luau']) assert.equal(fs.existsSync(path.join(copy.root, file)), false);
  const next = new Workspace(root);
  assert.equal(await next.workspaceRoot('alpha'), copy.root);
  assert.deepEqual(await next.run('list_workspaces'), { workspaces: ['alpha'] });
  await next.run('edit_script', { workspace: 'alpha', ...request, expected: initial });
  assert.equal((await ws.run('read_script', { workspace: 'alpha', path: script })).content, initial.replace('8', '16'));
  assert.equal(get(script), initial);
  await assert.rejects(ws.run('fork_project', { id: 'Alpha' }));
  fs.mkdirSync(root + '.bloodstudio-foreign');
  await assert.rejects(next.run('list_scripts', { workspace: 'foreign' }));
  await assert.rejects(next.run('fork_project', { id: 'foreign' }));
  fs.renameSync(copy.root, copy.root + '-old');
  fs.mkdirSync(copy.root);
  await assert.rejects(next.workspaceRoot('alpha'), /replaced/);
  assert.deepEqual(await next.run('list_workspaces'), { workspaces: [] });
});

test('independent agents can fork and edit separate copies in parallel', async t => {
  const { ws, get } = fixture(t);
  const ids = ['one', 'two', 'three'];
  await Promise.all(ids.map(id => ws.run('fork_project', { id })));
  assert.deepEqual((await ws.run('list_workspaces')).workspaces, [...ids].sort());
  await Promise.all(ids.map(async (workspace, i) => {
    await ws.run('read_script', { workspace, path: script });
    await ws.run('edit_script', { ...request, workspace, replace: 'jump = ' + i });
    const { content } = await ws.run('read_script', { workspace, path: script });
    assert.equal(content, initial.replace('8', String(i)));
  }));
  assert.equal(get(script), initial);
});

test('rejects ambiguous paths, hostile IDs, unapproved tools and escaped manifests', async t => {
  const { root, ws, configure, put } = fixture(t);
  for (const name of ['../test', '/etc', 'a/b', 'a\\b', 'C:tmp', 'CON', 'NUL', 'com1', 'lpt²',
                      'a~1', 'x.', 'x ', 'x\0', 'a|b', 'a<b', 'a*', 'a?', '//server/share']) {
    await assert.rejects(ws.run('fork_project', { id: name }));
    await assert.rejects(ws.run('read_script', { path: name + '.lua' }));
    configure(name);
    await assert.rejects(ws.run('list_scripts'));
  }
  configure('src');
  put('extra.project.json', '{}');
  assert.throws(() => new Workspace(root), /exactly one/);
  assert.equal((await new Workspace(root, { manifest }).run('list_scripts')).scripts.length, 2);
  assert.throws(() => new Workspace(root, { manifest: '../extra.project.json' }));
  await assert.rejects(ws.run('execute', { command: 'nothing' }), /Unknown/);
  put('src/default.project.json', '{"tree":{"$path":"../external"}}');
  await assert.rejects(ws.run('fork_project', { id: 'blocked' }));
});

test('rejects linked or replaced files, metadata and build directories', async t => {
  const { root, parent, put, ws } = fixture(t);
  const file = path.join(root, script);
  fs.linkSync(file, path.join(parent, 'linked'));
  await assert.rejects(ws.run('read_script', { path: script }), /hard link/);
  await assert.rejects(ws.run('fork_project', { id: 'linked' }), /hard link/);
  fs.unlinkSync(path.join(parent, 'linked'));
  await ws.run('read_script', { path: script });
  fs.unlinkSync(file);
  put(script, initial);
  await assert.rejects(ws.run('edit_script', request), /Conflict/);
  const external = path.join(parent, 'outside');
  fs.mkdirSync(external);
  const link = name => fs.symlinkSync(external, path.join(root, name), windows ? 'junction' : 'dir');
  link('build');
  await assert.rejects(ws.run('build_place'), /links|junction/);
  fs.renameSync(path.join(root, '.bloodstudio'), path.join(root, 'old'));
  link('.bloodstudio');
  await assert.rejects(ws.run('fork_project', { id: 'unsafe' }), /links|junction/);
  link('src/out');
  await assert.rejects(ws.run('list_scripts'), /links|junction/);
  assert.deepEqual(fs.readdirSync(external), []);
});

test('rejects invalid scripts and non-unique overlapping matches', async t => {
  const { ws, put } = fixture(t);
  for (const data of [Buffer.of(0xff), 'binary\0data', Buffer.alloc(2 * 1024 * 1024 + 1)]) {
    put(script, data);
    await assert.rejects(ws.run('read_script', { path: script }));
  }
  put(script, 'aaa');
  await assert.rejects(ws.run('edit_script', { ...request, expected: 'aaa', find: 'aa' }), /exactly once/);
});

// A tiny synthetic binary validates chunk bounds independently of any locally installed tools.
function fixtureRBXL() {
  function int(value) { const n = Buffer.alloc(4); n.writeUInt32LE(value); return n; }
  function chunk(name, data) {
    return Buffer.concat([Buffer.from(name), int(0), int(data.length), int(0), data]);
  }
  const cls = Buffer.concat([int(0), int(4), Buffer.from('Part'), Buffer.of(0), int(1), int(0)]);
  return Buffer.concat([
    Buffer.from('3c726f626c6f782189ff0d0a1a0a0000','hex'), int(1), int(1), Buffer.alloc(8),
    chunk('INST', cls), chunk('PRNT', Buffer.concat([Buffer.of(0), int(1), int(0), int(1)])),
    chunk('END\0', Buffer.from('</roblox>')),
  ]);
}

test('checks alternative engines, output conflicts, and malformed builds', { skip: windows }, async t => {
  const { root, parent, put, get } = fixture(t);
  const exe = (name, source) => {
    const file = path.join(parent, name);
    fs.writeFileSync(file, '#!/usr/bin/env node\n' + source, { mode: 0o700 });
    return file;
  };
  const makeRojo = bytes => exe('test rojo', `
    if (process.argv[2] !== 'build' || process.argv[3] !== '${manifest}' || process.argv[4] !== '-o') process.exit(1);
    require('node:fs').writeFileSync(process.argv[5], Buffer.from('${bytes.toString('hex')}','hex'));
  `);
  const engine = exe('checker', 'if(process.argv[2]!=="--classes")process.exit(1); require("node:fs").writeSync(1,JSON.stringify({instances:1,classes:1}))');
  const rustudio = exe('stats', 'if(process.argv[2]!=="--stats")process.exit(1); require("node:fs").writeSync(1,"   1 Part")');
  const bytes = fixtureRBXL();
  const rojo = makeRojo(bytes);
  const build = opts => new Workspace(root, { rojo, ...opts }).run('build_place');
  for (const [options, verification] of [[{engine:false},'rbxl'], [{engine},'bloodstudio'], [{rustudio, engine},'rustudio']]) {
    const pending = build(options);
    await assert.rejects(build(options), /busy/);
    const result = await pending;
    assert.deepEqual(result, {path:'build/BloodStudio.rbxl',bytes:bytes.length,instances:1,classes:1,verification});
  }
  await assert.rejects(build({rustudio:engine}));
  await assert.rejects(build({engine:rustudio}));
  const output = 'build/BloodStudio.rbxl';
  for (const invalid of [bytes.subarray(0,40), Buffer.alloc(20), Buffer.from(bytes)]) {
    if (invalid.length === bytes.length) invalid.writeUInt32LE(42, 20);
    makeRojo(invalid);
    await assert.rejects(build({ engine: false }), /RBXL/);
    assert.deepEqual(fs.readFileSync(path.join(root, output)), bytes);
  }
  makeRojo(bytes);
  const sourceChange = build({ engine:false });
  await Promise.resolve();
  put(script, initial + '-- external edit');
  await assert.rejects(sourceChange, /Source changed/);
  assert.deepEqual(fs.readFileSync(path.join(root, output)), bytes);
  const outputChange = build({ engine:false });
  await Promise.resolve();
  put(output, 'external edit');
  await assert.rejects(outputChange, /changed/);
  await assert.rejects(build({ engine:false }), /changed/);
  assert.equal(get(output), 'external edit');
});

test('real Rojo and Jump Lab with fallback verification', { skip: !process.env.ROJO_BIN }, async t => {
  const { parent } = fixture(t);
  const root = path.join(parent, 'JumpLab');
  const sample = fileURLToPath(new URL('../examples/JumpLab', import.meta.url));
  fs.cpSync(sample, root, { recursive: true, filter: name => !['build', '.bloodstudio'].includes(path.basename(name)) });
  const ws = new Workspace(root, { engine: false });
  const report = await ws.run('build_place');
  assert.equal(report.instances, 9);
  assert.equal(report.classes, 7);
  assert.equal(report.verification, 'rbxl');
});
