// SPDX-License-Identifier: GPL-3.0-only
// Run the actual HTTP handler in memory, including on runners that deny listen().
import test from 'node:test';
import assert from 'node:assert/strict';
import { appendFile, cp, mkdtemp, readFile, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Readable } from 'node:stream';
import { fileURLToPath } from 'node:url';
import { createHandler } from '../agents/ui.mjs';
import { Workspace } from '../agents/workspace.mjs';

const host = '127.0.0.1:41239';
const origin = 'http://' + host;
const token = 'in-memory-test-session';
const entry = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const auth = { host, origin, authorization: 'Bearer ' + token, 'content-type': 'application/json' };

function client(ws) {
  const handler = createHandler(ws, { origin, token, entry });
  async function send({ method = 'POST', url = '/api', headers = {}, duplicates = {}, chunks = [] }) {
    const req = Object.assign(Readable.from(chunks), {
      method, url, headers: { ...auth, ...headers }, headersDistinct: duplicates,
    });
    const response = {};
    await handler(req, {
      writeHead(status, fields) { Object.assign(response, { status, fields }); },
      end(data) { response.data = data; },
    });
    assert.equal(response.fields['Cache-Control'], 'no-store');
    assert.equal(response.fields['Referrer-Policy'], 'no-referrer');
    assert.match(response.fields['Content-Security-Policy'], /frame-ancestors 'none'/);
    assert.ok(!Object.keys(response.fields).some(k => k.toLowerCase().startsWith('access-control-')));
    assert.ok(!response.data.includes(token), 'The bearer secret must never be echoed.');
    return response;
  }
  async function api(name, args = {}, expected = 200) {
    const data = Buffer.from(JSON.stringify({ name, args }));
    const r = await send({ chunks: [data.subarray(0, 3), data.subarray(3)] });
    const value = JSON.parse(r.data);
    assert.equal(r.status, expected, value.error || name);
    assert.equal(value.ok, expected === 200);
    if (!value.ok) assert.equal(typeof value.error, 'string');
    return value.result;
  }
  return { send, api };
}

async function sample(t) {
  const tmp = await mkdtemp(join(tmpdir(), 'bloodstudio-ui-'));
  t.after(() => rm(tmp, { recursive: true, force: true }));
  const root = join(tmp, 'JumpLab');
  await cp(fileURLToPath(new URL('../examples/JumpLab/', import.meta.url)), root, {
    recursive: true,
    filter: path => !/(?:^|[\\/])(?:build|\.bloodstudio)$/.test(path),
  });
  const ws = new Workspace(root);
  return { ...client(ws), ws };
}

test('the public shell serves only its four assets without session data', async () => {
  const { send } = client({ root: tmpdir() });
  const get = url => send({ method: 'GET', url, headers: { origin: undefined, authorization: undefined } });
  for (const [url, type] of [['/', 'text/html'], ['/interface.css', 'text/css'],
    ['/interface.js', 'text/javascript'], ['/bloodstudio.png', 'image/png']]) {
    const res = await get(url);
    assert.equal(res.status, 200);
    assert.ok(res.fields['Content-Type'].startsWith(type));
    assert.ok(res.data.length > 50);
  }
  for (const url of ['/api', '/../LICENSE', '/workspace.mjs', '/ui.mjs', '/%2e%2e/LICENSE', '/?token=wrong']) {
    assert.equal((await get(url)).status, 404);
  }
  assert.equal((await send({ method: 'OPTIONS' })).status, 404);
});

test('authorization, origin, Host and fetch context are checked before tool dispatch', async () => {
  const { send } = client({ root: tmpdir() });
  for (const headers of [
    { authorization: undefined }, { authorization: 'Bearer bad' }, { origin: undefined },
    { origin: 'null' }, { origin: 'http://localhost:41239' }, { host: 'localhost:41239' },
    { host: '127.0.0.1:1' }, { 'sec-fetch-site': 'cross-site' },
  ]) assert.equal((await send({ headers })).status, 403);
  for (const key of ['host', 'origin', 'authorization', 'content-type']) {
    assert.equal((await send({ duplicates: { [key]: [auth[key], auth[key]] } })).status, 403);
  }
});

test('the API rejects malformed UTF-8, JSON, content types, oversized and unknown requests', async () => {
  const { send, api } = client({ root: tmpdir() });
  for (const item of [Buffer.from([0xff]), Buffer.from('{'), Buffer.from('[]'), Buffer.from('null')]) {
    assert.equal((await send({ chunks: [item] })).status, 400);
  }
  assert.equal((await send({ headers: { 'content-type': 'text/plain' } })).status, 415);
  assert.equal((await send({ headers: { 'content-length': '30000000' } })).status, 413);
  await api('unknown_tool', {}, 400);
  await api('fork_project', { id: '../folder' }, 400);
  await api('build_place', { workspace: 'bad/path' }, 400);
  await api('build_place', { output: 'caller-chosen.rbxl' }, 400);
  await api('state', { root: 'alternate' }, 400);
});

test('script access requires an inventoried relative path, including for edits', async t => {
  const { api, ws } = await sample(t);
  const hidden = join(ws.root, 'outside.luau');
  await writeFile(hidden, 'return 1');
  for (const path of ['outside.luau', '/a.lua', '../b.luau', 'C:\\bad.lua', 'x/../../a.luau', 'README.md']) {
    await api('read_script', { path }, 400);
    await api('edit_script', { path, expected: 'return 1', content: 'return 2' }, 400);
  }
  assert.equal(await readFile(hidden, 'utf8'), 'return 1');
});

test('a real Jump Lab copy isolates saves, rejects stale content and reports external changes once', async t => {
  const { api, ws } = await sample(t);
  const state = await api('state');
  assert.equal(state.root, ws.root);
  assert.equal(state.entry, entry);
  assert.deepEqual(state.events, []);
  const path = 'Jump.server.luau';
  assert.ok(state.copies[0].files.includes(path));
  const { id, root } = await api('fork_project', { id: 'movement' });
  assert.notEqual(root, ws.root);
  const { content: expected } = await api('read_script', { path, workspace: id });
  const content = expected + '\n-- Test α\n';
  const edit = { workspace: id, path, expected, content };
  assert.equal((await api('edit_script', edit)).changed, true);
  await api('edit_script', { ...edit, content: 'conflicting change' }, 409);
  assert.equal((await api('read_script', { path })).content, expected);
  assert.equal(await readFile(join(root, path), 'utf8'), content);
  const before = await api('state');
  assert.deepEqual(before.copies.map(c => c.id), ['', id]);
  await appendFile(join(root, path), '-- A separate editor saved this file.\n');
  const after = await api('state');
  assert.equal(after.events.length, before.events.length + 1);
  assert.equal(after.events[0].source, 'Disk');
  assert.equal(after.events[0].id, id);
  assert.equal(after.events[0].detail, path);
  assert.deepEqual((await api('state')).events, after.events);
});

test('queued build requests stay scoped and a failure does not block the next request', async () => {
  // A controlled stand-in isolates routing and serialization from external Rojo availability.
  const calls = [];
  const { api } = client({
    root: tmpdir(),
    async run(name, args) {
      assert.equal(name, 'build_place');
      calls.push(['start', args]);
      await new Promise(resolve => setImmediate(resolve));
      calls.push(['end', args]);
      if (args.workspace === 'first') throw new Error('test failure');
      return { path: 'build/BloodStudio.rbxl' };
    },
  });
  const first = { workspace: 'first' }, second = { workspace: 'second' };
  const [, ok] = await Promise.all([api('build_place', first, 409), api('build_place', second)]);
  assert.equal(ok.path, 'build/BloodStudio.rbxl');
  assert.deepEqual(calls, [['start', first], ['end', first], ['start', second], ['end', second]]);
});
