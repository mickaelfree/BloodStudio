// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const binary = fileURLToPath(new URL('../build/bloodstudio' +
  (process.platform === 'win32' ? '.exe' : ''), import.meta.url));
const audio = fileURLToPath(new URL('../build/bloodstudio-audio' +
  (process.platform === 'win32' ? '.exe' : ''), import.meta.url));
const native = { skip: !(fs.existsSync(binary) && fs.existsSync(audio)) && 'Build native studio and audio CLIs' };

function project(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'BloodStudio audio MCP '));
  t.after(() => fs.rmSync(parent, { recursive: true, force: true }));
  const root = path.join(parent, 'Project');
  fs.mkdirSync(root);
  fs.writeFileSync(path.join(root, 'demo.project.json'), JSON.stringify({ tree: {} }));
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
  const p = spawnSync(process.execPath, [cli, 'mcp', '--project', root, ...flags], {
    input, encoding: 'utf8', windowsHide: true, cwd: root, timeout: 30000,
    env: { ...process.env, BLOODSTUDIO_BIN: binary, BLOODSTUDIO_AUDIO_BIN: audio }
  });
  assert.ifError(p.error);
  assert.equal(p.status, 0, p.stderr);
  const replies = p.stdout.trimEnd().split('\n').map(line => JSON.parse(line));
  const [, list, ...results] = replies;
  return { tools: list.result.tools, results };
}

test('portable MCP sessions omit audio tools', t => {
  const root = project(t);
  const { tools } = request(root, ['--portable'], []);
  assert.ok(!tools.some(tool => tool.name.startsWith('audio_')));
});

test('native MCP lists presets and renders a deterministic jump clip', native, t => {
  const root = project(t);
  const { tools, results } = request(root, [], [
    { method: 'tools/call', params: { name: 'audio_presets', arguments: {} } },
    { method: 'tools/call', params: { name: 'audio_sfx', arguments: { preset: 'jump', out: 'audio/jump.wav', seed: '1' } } },
    { method: 'tools/call', params: { name: 'audio_loudness', arguments: { path: 'audio/jump.wav' } } }
  ]);
  assert.ok(tools.some(tool => tool.name === 'audio_sfx'));
  assert.deepEqual(results[0].result.structuredContent.sfx.includes('jump'), true);
  const rendered = results[1].result.structuredContent;
  assert.equal(rendered.sha256, 'cffb234187fe3fbe4b823f007ecfdd1a3d0a707ecd441d00e496cff3bf6b9ffd');
  assert.equal(fs.existsSync(path.join(root, 'audio/jump.wav')), true);
  assert.equal(results[2].result.structuredContent.passed, true);
});
