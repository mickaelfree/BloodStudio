// SPDX-License-Identifier: GPL-3.0-only
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import { Workspace } from '../agents/workspace.mjs';

const list = 'bloodstudio.drafts.json', draft = 'src/règle.blood', script = 'src/Rules.luau';
const source = '\uFEFFnamespace gameplay\r\npub fn points() -> i32 { return 12 }\r\n';

function fixture(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'bloodstudio drafts '));
  t.after(() => fs.rmSync(parent, { recursive:true, force:true }));
  const root = path.join(parent, 'Project');
  fs.mkdirSync(path.join(root, 'src'), { recursive:true });
  const put = (file, content, dir = root) => fs.writeFileSync(path.join(dir, file), content);
  const select = (drafts, dir) => put(list, JSON.stringify({ drafts }), dir);
  put('default.project.json', JSON.stringify({ name:'Drafts', tree:{
    $className:'DataModel', ReplicatedStorage:{ $path:'src' }
  }}));
  put(script, 'return 12\n');
  put(draft, source);
  put('src/private.blood', 'not selected');
  const ws = new Workspace(root, { engine:false });
  const fork = async id => (await ws.run('fork_project', { id })).root;
  return { ws, parent, root, put, select, fork };
}

test('only explicit drafts enter copies and host review, never editable scripts', async t => {
  const { ws, root, fork, select, put } = fixture(t);
  const plain = await fork('plain');
  assert.deepEqual(fs.readdirSync(path.join(plain, 'src')), ['Rules.luau']);
  assert.deepEqual([...(await ws.reviewSnapshot()).sources.keys()], [script]);
  select([draft]);
  const copy = await fork('agent');
  for (const file of [draft, list]) {
    assert.deepEqual(fs.readFileSync(path.join(copy, file)), fs.readFileSync(path.join(root, file)));
  }
  assert.equal(fs.existsSync(path.join(copy, 'src/private.blood')), false);
  assert.deepEqual(await ws.run('list_scripts',{ workspace:'agent' }), { scripts:[script] });
  for (const name of ['read_script','edit_script','reviewSnapshot','reviewBase']) {
    await assert.rejects(ws.run(name,{ workspace:'agent', path:draft, expected:source, find:'12', replace:'99' }));
  }
  const restart = new Workspace(root);
  const base = await restart.reviewSnapshot();
  assert.equal(base.sources.get(draft), source);
  assert.equal(await restart.reviewBase('agent'), base.revision);
  assert.deepEqual(await restart.reviewSnapshot('agent'), base);
  await assert.rejects(ws.reviewSnapshot('plain'), /selection changed/);
  put(draft, source.replace('12','20'), copy);
  const changed = await restart.reviewSnapshot('agent');
  assert.notEqual(changed.revision, base.revision);
  assert.equal(changed.otherRevision, base.otherRevision);
  assert.equal((await ws.reviewSnapshot()).sources.get(draft), source);
  put('src/level.txt', 'new', copy);
  assert.notEqual((await ws.reviewSnapshot('agent')).otherRevision, base.otherRevision);
  select(['src/private.blood'], copy);
  await assert.rejects(ws.reviewSnapshot('agent'), /selection changed/);
});

test('rejects invalid selection metadata, paths, oversized and binary drafts before copy', async t => {
  const { ws, root, select, fork, put } = fixture(t);
  for (const bad of ['[]', '{}', ' {"drafts":[],"drafts":[]}', '{"drafts":[],"extra":0}',
                     '{"drafts":[true]}', Buffer.alloc(65537), Buffer.of(0xff)]) {
    put(list, bad);
    await assert.rejects(fork('unsafe'));
  }
  for (const paths of [[draft,draft], [script], ['../a.blood'], ['src/.secret.blood'],
                       ['/a.blood'], ['a\\b.blood'], ['src/missing.blood'], [draft.toUpperCase(),draft],
                       ['build/a.blood'], ['src/target/a.blood'], ['node_modules/a.blood'],
                       Array.from({length:65}, (_,i) => i + '.blood')]) {
    select(paths);
    await assert.rejects(fork('unsafe'));
  }
  select([draft]);
  for (const bad of [Buffer.of(0xff), 'binary\0source', 'é'.repeat(4097)]) {
    put(draft, bad);
    await assert.rejects(fork('unsafe'));
  }
  assert.equal(fs.existsSync(root + '.bloodstudio-unsafe'), false);
  assert.deepEqual(await ws.run('list_workspaces'), { workspaces:[] });
  put(draft, 'x'.repeat(8192));
  await fork('valid');
});

test('rejects linked drafts, changed directory identity and active writers', async t => {
  const { ws, root, parent, fork, select } = fixture(t);
  select([draft]);
  const outside = path.join(parent, 'outside');
  for (const name of [list, draft]) {
    fs.linkSync(path.join(root, name), outside);
    await assert.rejects(fork('linked'), /hard link/);
    fs.unlinkSync(outside);
  }
  const copy = await fork('valid');
  for (const dir of [copy, root]) {
    const lock = path.join(dir, '.bloodstudio/write.lock');
    fs.mkdirSync(lock, { recursive:true });
    await assert.rejects(ws.reviewSnapshot('valid'), /busy/);
    fs.rmdirSync(lock);
  }
  fs.renameSync(path.join(copy, 'src'), outside);
  fs.symlinkSync(outside, path.join(copy, 'src'), process.platform === 'win32' ? 'junction' : 'dir');
  await assert.rejects(ws.reviewSnapshot('valid'), /links|junction/);
  fs.renameSync(copy, copy + '-moved');
  fs.mkdirSync(copy);
  await assert.rejects(ws.reviewSnapshot('valid'), /replaced/);
  await assert.rejects(ws.reviewBase('valid'), /replaced/);
});

test('old registrations have no known base, invalid revisions are rejected', async t => {
  const { ws, root, fork } = fixture(t);
  await fork('old');
  const registry = path.join(root, '.bloodstudio/workspaces.json');
  const index = JSON.parse(fs.readFileSync(registry));
  delete index.folders[0].base;
  fs.writeFileSync(registry, JSON.stringify(index));
  assert.equal(await ws.reviewBase('old'), null);
  index.folders[0].base = 'bad';
  fs.writeFileSync(registry, JSON.stringify(index));
  await assert.rejects(ws.reviewBase('old'), /Invalid/);
});

test('Rojo place does not include Blood drafts', { skip: !process.env.ROJO_BIN }, async t => {
  const { ws, select, fork } = fixture(t);
  const plain = await fork('plain');
  select([draft]);
  const opted = await fork('opted');
  const a = await ws.run('build_place', { workspace:'plain' });
  const b = await ws.run('build_place', { workspace:'opted' });
  assert.deepEqual(fs.readFileSync(path.join(plain, a.path)), fs.readFileSync(path.join(opted, b.path)));
});
