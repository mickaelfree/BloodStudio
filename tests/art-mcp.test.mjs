// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const art = fileURLToPath(new URL('../build/bloodstudio-art', import.meta.url));
const native = { skip: !fs.existsSync(art) && 'Build bloodstudio-art with make art' };

function project(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'BloodStudio art MCP '));
  t.after(() => fs.rmSync(parent, { recursive: true, force: true }));
  const root = path.join(parent, 'Project');
  fs.mkdirSync(root);
  fs.writeFileSync(path.join(root, 'demo.project.json'), JSON.stringify({ tree: {} }));
  return root;
}

function request(root, calls) {
  const messages = [
    { method: 'initialize', params: { protocolVersion: '2025-06-18' } },
    { method: 'notifications/initialized' },
    { method: 'tools/list' }, ...calls, { method: 'ping' }
  ];
  const input = messages.map((message, id) => JSON.stringify({
    jsonrpc: '2.0', id: id === 1 ? undefined : id, ...message
  })).join('\n') + '\n';
  const p = spawnSync(process.execPath, [cli, 'mcp', '--project', root, '--portable'], {
    input, encoding: 'utf8', timeout: 20000, env: { ...process.env, BLOODSTUDIO_ART: art }
  });
  assert.ifError(p.error);
  assert.equal(p.status, 0, p.stderr);
  const replies = p.stdout.trimEnd().split('\n').map(line => JSON.parse(line));
  const [, list, ...results] = replies;
  return { tools: list.result.tools, results };
}

test('MCP advertises thumbnail, VFX and craft tools when the art binary exists', native, t => {
  const root = project(t);
  const { tools, results } = request(root, [
    { method: 'tools/call', params: { name: 'thumbs_brief', arguments: { name: 'Jump Lab', kind: 'icon', n: '1' } } },
    { method: 'tools/call', params: { name: 'vfx_gen', arguments: { kind: 'ring', color: '#44ffaa', seed: '3', output: 'ring.png' } } },
    { method: 'tools/call', params: { name: 'vfx_check', arguments: { sheet: 'ring.png', mode: 'oneshot' } } },
    { method: 'tools/call', params: { name: 'vfx_presets', arguments: {} } },
    { method: 'tools/call', params: { name: 'vfx_chain', arguments: { preset: 'shield', seed: '4', output: 'shield' } } },
    { method: 'tools/call', params: { name: 'interior_gen', arguments: { seed: '7', rooms: '8', output: 'ship' } } },
    { method: 'tools/call', params: { name: 'interior_check', arguments: { plan: 'ship/interior.json' } } }
  ]);
  const names = tools.map(tool => tool.name);
  for (const name of ['thumbs_brief', 'thumbs_generate', 'thumbs_critique', 'vfx_gen', 'vfx_check', 'craft_export',
    'vfx_presets', 'vfx_chain', 'interior_gen', 'interior_check'])
    assert.ok(names.includes(name), name);
  assert.equal(results[0].result.structuredContent.ok, true);
  assert.equal(results[1].result.isError, undefined);
  assert.equal(results[2].result.structuredContent.ok, true);
  assert.ok(fs.existsSync(path.join(root, 'ring.png')));
  assert.equal(results[3].result.structuredContent.ok, true);
  assert.equal(results[4].result.structuredContent.preset, 'shield');
  assert.equal(results[5].result.structuredContent.rooms, 8);
  assert.equal(results[6].result.structuredContent.ok, true);
  assert.ok(fs.existsSync(path.join(root, 'shield', 'flipbook.png')));
  assert.ok(fs.existsSync(path.join(root, 'ship', 'plan.svg')));
});
