// SPDX-License-Identifier: GPL-3.0-only
// node --test tests/portable.test.mjs
// Set ROJO_BIN to a Rojo executable to include both real RBXL builds.
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawn, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { once } from 'node:events';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { createInterface } from 'node:readline';
import { fileURLToPath } from 'node:url';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const example = fileURLToPath(new URL('../examples/JumpLab/', import.meta.url));
const files = ['Jump.server.luau', 'TrailGuide.client.luau', 'Victory.server.luau'];
const script = files[0];
const manifest = 'JumpLab.project.json';
const low = 'local JUMP_HEIGHT = 8', high = 'local JUMP_HEIGHT = 16';
const protocol = '2025-06-18';

function fixture(t) {
  const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'BloodStudio portable '));
  t.after(() => fs.rmSync(temp, { recursive: true, force: true, maxRetries: 3 }));
  const root = path.join(temp, 'Jump Lab');
  fs.mkdirSync(root);
  for (const file of [manifest, 'rokit.toml', ...files]) {
    fs.copyFileSync(path.join(example, file), path.join(root, file));
  }
  const original = fs.readFileSync(path.join(root, script), 'utf8');
  assert.ok(original.includes(low));
  // An installed checker must never mask a regression in --portable.
  const env = { ...process.env, BLOODSTUDIO_BIN: path.join(temp, 'not-installed') };
  if (env.ROJO_BIN && /[\\/]/.test(env.ROJO_BIN)) env.ROJO_BIN = path.resolve(env.ROJO_BIN);
  const options = { cwd:temp, env, shell:false, windowsHide:true, timeout:60_000 };

  // Redirect via file descriptors to keep the CLI usable in restricted shells
  // as well as native Windows terminals. MCP below uses live bidirectional pipes.
  function run(...args) {
    const out = path.join(temp, 'stdout.json'), err = path.join(temp, 'stderr.txt');
    const stdout = fs.openSync(out, 'w'), stderr = fs.openSync(err, 'w');
    let child;
    try {
      child = spawnSync(process.execPath, [cli, ...args, '--project', path.join(root, manifest), '--portable'],
        { ...options, stdio:['ignore', stdout, stderr] });
    } finally { fs.closeSync(stdout); fs.closeSync(stderr); }
    assert.ifError(child.error);
    assert.equal(child.status, 0, fs.readFileSync(err, 'utf8'));
    return JSON.parse(fs.readFileSync(out, 'utf8'));
  }
  return { root, run, options, original };
}

async function withServer(config, options, exercise) {
  const { command, args } = config.mcpServers.bloodstudio;
  assert.equal(command, process.execPath);
  assert.equal(args[0], cli);
  assert.equal(args[1], 'mcp');
  assert.ok(args.includes('--portable'));
  const child = spawn(command, args, { ...options, stdio:['pipe', 'pipe', 'pipe'] });
  const closed = once(child, 'close');
  let stderr = '';
  child.stderr.setEncoding('utf8').on('data', data => { stderr += data; });
  const responses = createInterface({ input:child.stdout, crlfDelay:Infinity })[Symbol.asyncIterator]();
  let id = 0;
  function send(data) {
    child.stdin.write(JSON.stringify({ jsonrpc:'2.0', ...data }) + '\n');
  }
  async function request(method, params = {}) {
    send({ id:++id, method, params });
    const line = await responses.next();
    assert.equal(line.done, false, 'MCP stopped before replying. ' + stderr);
    const reply = JSON.parse(line.value);
    assert.equal(reply.jsonrpc, '2.0');
    assert.equal(reply.id, id);
    assert.equal(reply.error, undefined, reply.error?.message);
    return reply.result;
  }
  async function tool(name, args = {}) {
    const result = await request('tools/call', { name, arguments:args });
    assert.ok(!result.isError, result.content[0].text);
    assert.deepEqual(JSON.parse(result.content[0].text), result.structuredContent);
    return result.structuredContent;
  }
  try {
    const hello = await request('initialize', {
      protocolVersion:protocol, capabilities:{}, clientInfo:{name:'portable-test', version:'1'},
    });
    assert.equal(hello.protocolVersion, protocol);
    assert.equal(hello.serverInfo.name, 'bloodstudio');
    send({ method:'notifications/initialized' });
    await exercise(tool, request);
  } finally {
    child.stdin.end();
    const [exit, signal] = await closed;
    assert.equal(exit, 0, stderr || signal || 'MCP exited abnormally');
  }
}

function verifyPlace(folder, report) {
  assert.equal(report.path, 'build/BloodStudio.rbxl');
  assert.equal(report.verification, 'rbxl');
  const output = path.join(folder, report.path);
  const data = fs.readFileSync(output);
  assert.equal(report.bytes, data.length);
  assert.equal(data.subarray(0, 8).toString(), '<roblox!');
  assert.equal(data.subarray(-9).toString(), '</roblox>');
  assert.equal(data.readUInt32LE(16), 7);
  assert.equal(data.readUInt32LE(20), 9);
  assert.equal(report.classes, 7);
  assert.equal(report.instances, 9);
  assert.equal(fs.readFileSync(output + '.sha256', 'utf8').trim(), createHash('sha256').update(data).digest('hex'));
}

test('portable CLI edits a persistent copy, then a scoped stdio client edits it again', async t => {
  const { root, run, options, original } = fixture(t);
  assert.deepEqual(run('list').scripts, files);
  const { root:copy } = run('fork', 'jumper');
  assert.deepEqual(run('workspaces').workspaces, ['jumper']);
  const scope = ['--workspace', 'jumper'];
  assert.equal(run('read', script, ...scope).content, original);
  assert.deepEqual(run('edit', script, '--find', low, '--replace', high, ...scope), { path:script, changed:true });
  await withServer(run('config', ...scope), options, async (tool, request) => {
    const { tools } = await request('tools/list');
    const names = tools.map(t => t.name);
    for (const name of ['build_place', 'edit_script', 'list_scripts', 'read_script'])
      assert.ok(names.includes(name), name);
    assert.ok(!names.includes('fork_project') && !names.includes('list_workspaces'));
    assert.deepEqual((await tool('list_scripts')).scripts, files);
    assert.equal((await tool('read_script', { path:script })).content, original.replace(low, high));
    const replacement = 'local JUMP_HEIGHT = 18';
    const result = await tool('edit_script', { path:script, find:high, replace:replacement });
    assert.equal(result.changed, true);
    assert.equal(fs.readFileSync(path.join(copy, script), 'utf8'), original.replace(low, replacement));
  });
  assert.equal(fs.readFileSync(path.join(root, script), 'utf8'), original);
});

test('portable CLI and MCP both build verified Jump Lab copies with real Rojo',
  { skip: !process.env.ROJO_BIN && 'Set ROJO_BIN to enable real builds' }, async t => {
    const { root, run, options } = fixture(t);
    verifyPlace(root, run('build'));
    await withServer(run('config'), options, async tool => {
      const { root:copy } = await tool('fork_project', { id:'builder' });
      const target = { workspace:'builder', path:script };
      await tool('read_script', target);
      await tool('edit_script', { ...target, find:low, replace:high });
      verifyPlace(copy, await tool('build_place', { workspace:'builder' }));
      assert.notDeepEqual(fs.readFileSync(path.join(copy, 'build/BloodStudio.rbxl')),
        fs.readFileSync(path.join(root, 'build/BloodStudio.rbxl')));
    });
  });
