// SPDX-License-Identifier: GPL-3.0-only
// Exercise mesh CLI and MCP exposure. Live eval needs a built sculta-blood.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { probe } from '../agents/mesh.mjs';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const binary = fileURLToPath(new URL('../build/sculta-blood' +
  (process.platform === 'win32' ? '.exe' : ''), import.meta.url));
const box = 'Crate = box(2,2,2) | color(0.8,0.2,0.1)\n';
const cube = `v 0 0 0
v 1 0 0
v 1 1 0
v 0 1 0
v 0 0 1
v 1 0 1
v 1 1 1
v 0 1 1
f 1 2 3 4
f 5 8 7 6
f 1 5 6 2
f 2 6 7 3
f 3 7 8 4
f 5 1 4 8
`;

function project(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'BloodStudio mesh '));
  t.after(() => fs.rmSync(parent, { recursive: true, force: true }));
  const root = path.join(parent, 'Project');
  fs.mkdirSync(root);
  fs.writeFileSync(path.join(root, 'demo.project.json'), JSON.stringify({ tree: {} }));
  fs.writeFileSync(path.join(root, 'cube.obj'), cube);
  return root;
}

function request(root, flags, calls) {
  const messages = [
    { method: 'initialize', params: { protocolVersion: '2025-06-18' } },
    { method: 'notifications/initialized' },
    { method: 'tools/list' }, ...calls, { method: 'ping' }
  ];
  const input = messages.map((message, id) => JSON.stringify({
    jsonrpc: '2.0', id: id === 1 ? undefined : id, ...message
  })).join('\n') + '\n';
  const env = { ...process.env };
  if (fs.existsSync(binary)) env.SCULTA_BLOOD = binary;
  const p = spawnSync(process.execPath, [cli, 'mcp', '--project', root, ...flags], {
    input, encoding: 'utf8', windowsHide: true, cwd: root, timeout: 20000, env
  });
  assert.ifError(p.error);
  assert.equal(p.status, 0, p.stderr);
  const replies = p.stdout.trimEnd().split('\n').map(line => JSON.parse(line));
  assert.equal(replies.length, messages.length - 1);
  assert.deepEqual(replies.pop().result, {});
  const [, list, ...results] = replies;
  return { tools: list.result.tools, results };
}

function cliRun(root, args, input) {
  const env = { ...process.env };
  if (fs.existsSync(binary)) env.SCULTA_BLOOD = binary;
  return spawnSync(process.execPath, [cli, ...args, '--project', root], {
    input, encoding: 'utf8', windowsHide: true, cwd: root, timeout: 20000, env
  });
}

const meshLive = { skip: !fs.existsSync(binary) && !process.env.SCULTA_BLOOD && 'Build sculta-blood with python3 tools/build_sculta.py' };

test('portable MCP sessions omit mesh tools', t => {
  const root = project(t);
  const { tools, results } = request(root, ['--portable'], [
    { method: 'tools/call', params: { name: 'sculta_eval', arguments: { source: box } } },
    { method: 'tools/call', params: { name: 'blender_status', arguments: {} } }
  ]);
  assert.equal(tools.length, 6);
  assert.ok(!tools.some(tool => /^(sculta_|blender_)/.test(tool.name)));
  assert.equal(results[0].error.code, -32602);
  assert.equal(results[1].error.code, -32602);
});

test('mesh MCP rejects path traversal, absolute paths and writes stay inside the project', meshLive, t => {
  const root = project(t);
  fs.writeFileSync(path.join(path.dirname(root), 'outside.obj'), cube);
  const { tools, results } = request(root, ['--read-only'], [
    { method: 'tools/call', params: { name: 'sculta_eval', arguments: { source: box } } },
    { method: 'tools/call', params: { name: 'sculta_check', arguments: { path: '../outside.obj' } } },
    { method: 'tools/call', params: { name: 'sculta_check', arguments: { path: path.join(root, 'cube.obj') } } },
    { method: 'tools/call', params: { name: 'sculta_import', arguments: { path: 'cube.obj' } } },
    { method: 'tools/call', params: { name: 'blender_mesh', arguments: { input: 'cube.obj', output: 'cube.fbx' } } },
    { method: 'tools/call', params: { name: 'blender_status', arguments: {} } }
  ]);
  const names = tools.map(tool => tool.name);
  assert.ok(names.includes('sculta_eval'));
  assert.ok(names.includes('sculta_check'));
  assert.ok(names.includes('sculta_weights'));
  assert.ok(names.includes('blender_status'));
  assert.ok(!names.includes('sculta_import'));
  assert.ok(!names.includes('sculta_rig'));
  assert.ok(!names.includes('blender_mesh'));
  assert.equal(results[0].result.isError, undefined);
  const evaluated = results[0].result.structuredContent;
  assert.equal(evaluated.ok, true);
  assert.ok(evaluated.parts.Crate || evaluated.parts?.Crate);
  for (const reply of results.slice(1, 5)) {
    assert.equal(reply.error?.code === -32602 || reply.result?.isError, true);
  }
  const status = results[5].result.structuredContent;
  assert.equal(status.ok, true);
  assert.equal(typeof status.available, 'boolean');
  assert.deepEqual(fs.readdirSync(root).sort(), ['cube.obj', 'demo.project.json']);
});

test('writable mesh MCP can import or report a missing Blood import command', meshLive, t => {
  const root = project(t);
  const { tools, results } = request(root, [], [
    { method: 'tools/call', params: { name: 'sculta_import', arguments: { path: 'cube.obj' } } },
    { method: 'tools/call', params: { name: 'sculta_check', arguments: { path: 'cube.obj', kind: 'meshpart' } } },
    { method: 'tools/call', params: { name: 'blender_mesh', arguments: { input: '../cube.obj', output: 'out.fbx' } } }
  ]);
  const names = tools.map(tool => tool.name);
  assert.ok(names.includes('sculta_import'));
  assert.ok(names.includes('sculta_rig'));
  assert.ok(names.includes('sculta_animate'));
  assert.ok(names.includes('blender_mesh'));
  const imported = results[0].result;
  if (imported.isError) assert.match(imported.content[0].text, /does not support import|ScultaBlood failed|rejected/i);
  else assert.equal(imported.structuredContent.ok, true);
  const checked = results[1].result;
  if (checked.isError) assert.match(checked.content[0].text, /does not support check|ScultaBlood failed|rejected/i);
  else assert.equal(checked.structuredContent.ok ?? true, true);
  assert.equal(results[2].result.isError, true);
  assert.equal(fs.existsSync(path.join(root, 'out.fbx')), false);
});

test('CLI mesh eval, check and blender-status', meshLive, t => {
  const root = project(t);
  const evaluated = cliRun(root, ['mesh', 'eval'], box);
  assert.equal(evaluated.status, 0, evaluated.stderr);
  const report = JSON.parse(evaluated.stdout);
  assert.equal(report.ok, true);
  const checked = cliRun(root, ['mesh', 'check', 'cube.obj']);
  if (checked.status !== 0) assert.match(checked.stderr, /does not support check|ScultaBlood failed|rejected/i);
  const rig = cliRun(root, ['mesh', 'weights', 'biped']);
  if (fs.existsSync(binary) || process.env.SCULTA_BLOOD) {
    assert.equal(rig.status, 0, rig.stderr);
    assert.equal(JSON.parse(rig.stdout).ok, true);
  }
  const status = cliRun(root, ['mesh', 'blender-status']);
  assert.equal(status.status, 0, status.stderr);
  const blender = JSON.parse(status.stdout);
  assert.equal(blender.ok, true);
  assert.equal(typeof blender.available, 'boolean');
  const escaped = cliRun(root, ['mesh', 'check', '../cube.obj']);
  assert.notEqual(escaped.status, 0);
});

test('probe matches a built sculta-blood when present', async () => {
  if (!fs.existsSync(binary) && !process.env.SCULTA_BLOOD) {
    assert.equal(await probe(), false);
    return;
  }
  if (fs.existsSync(binary)) process.env.SCULTA_BLOOD = binary;
  assert.equal(await probe(), true);
});
