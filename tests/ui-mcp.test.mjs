// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const binary = fileURLToPath(new URL('../build/bloodstudio', import.meta.url));
const native = { skip: !fs.existsSync(binary) && 'Build the native CLI with make studio' };
const source = `ui Hud {
  theme dark
  device phone
  ScreenGui Panel {
    IgnoreGuiInset true
    TextLabel Title { Size 1 0 0 40 Text "HUD" }
  }
}
`;

function project(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'BloodStudio UI MCP '));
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
    input, encoding: 'utf8', windowsHide: true, cwd: root, timeout: 20000,
    env: { ...process.env, BLOODSTUDIO_BIN: binary }
  });
  assert.ifError(p.error);
  assert.equal(p.status, 0, p.stderr);
  const replies = p.stdout.trimEnd().split('\n').map(line => JSON.parse(line));
  replies.pop();
  const [, list, ...results] = replies;
  return { tools: list.result.tools, results };
}

test('native MCP lists UI tools and previews a HUD without writing the project', native, t => {
  const root = project(t);
  const { tools, results } = request(root, ['--engine', binary, '--read-only'], [
    { method: 'tools/call', params: { name: 'ui_devices', arguments: {} } },
    { method: 'tools/call', params: { name: 'ui_check', arguments: { source } } },
    { method: 'tools/call', params: { name: 'ui_preview', arguments: { source, device: 'phone' } } },
    { method: 'tools/call', params: { name: 'ui_export', arguments: { source, format: 'rbxlx' } } }
  ]);
  for (const name of ['ui_devices', 'ui_check', 'ui_preview', 'ui_export']) {
    assert.ok(tools.some(tool => tool.name === name), name);
  }
  assert.match(results[0].result.structuredContent.devices, /phone 390x844/);
  assert.match(results[1].result.structuredContent.report, /ok 2 instances/);
  assert.match(results[2].result.structuredContent.svg, /width="390"/);
  assert.match(results[3].result.structuredContent.text, /class="ScreenGui"/);
  assert.deepEqual(fs.readdirSync(root), ['demo.project.json']);
});
