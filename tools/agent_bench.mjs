// SPDX-License-Identifier: GPL-3.0-only
/**
 * Linux, Node 20+, mkfifo, getconf and a native rojo on PATH.
 * Run from the repository after building BloodStudio, with RUSTUDIO_API_DUMP set:
 *   node tools/agent_bench.mjs --engine ./build/bloodstudio \
 *     --rustudio /path/to/rustudio --output results.json
 *
 * For a separate Rojo + built-in RBXL parser baseline, run:
 *   node tools/agent_bench.mjs --portable --output portable.json
 *
 * Scripted MCP tool load on public JumpLab copies. No models or game sessions.
 * The driver sends one request at a time to each independent, warm MCP process.
 * A barrier starts the next wave only after every client has finished its cycle.
 */
import { spawn, spawnSync } from 'node:child_process';
import {
  accessSync, closeSync, constants, copyFileSync, existsSync, mkdirSync, mkdtempSync,
  openSync, readFileSync, rmSync, writeFileSync,
} from 'node:fs';
import { Socket } from 'node:net';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { createInterface } from 'node:readline';
import { setTimeout as sleep } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { parseArgs } from 'node:util';

const root = fileURLToPath(new URL('../', import.meta.url));
const example = join(root, 'examples/JumpLab');
const script = 'Jump.server.luau';
const place = 'build/BloodStudio.rbxl';
const original = readFileSync(join(example, script), 'utf8');
const low = 'local JUMP_HEIGHT = 8', high = 'local JUMP_HEIGHT = 16';
const raised = original.replace(low, high);
const protocol = '2025-06-18';
const maxMiB = 1920, reserveMiB = 768, pollMs = 5;
const clock = () => performance.now();
const round = x => Math.round(x * 1000) / 1000;
const read = path => readFileSync(path, 'utf8').trim();
const required = (ok, message) => { if (!ok) throw new Error(message); };

function sysconf(dir, key) {
  const path = join(dir, key);
  const fd = openSync(path, 'w');
  try {
    const result = spawnSync('getconf', [key], { stdio: ['ignore', fd, 'inherit'] });
    required(result.status === 0, 'getconf failed');
  } finally { closeSync(fd); }
  const value = Number(read(path));
  required(value > 0, 'Invalid system clock or page size');
  return value;
}

function availableMiB() {
  let free = Number(read('/proc/meminfo').match(/MemAvailable:\s+(\d+)/)?.[1]) / 1024;
  const group = read('/proc/self/cgroup').match(/^0::(.*)$/m)?.[1];
  if (group) {
    for (const dir of new Set(['/sys/fs/cgroup', join('/sys/fs/cgroup', group)])) {
      if (!existsSync(join(dir, 'memory.max'))) continue;
      const limit = Number(read(join(dir, 'memory.max')));
      if (Number.isFinite(limit)) {
        free = Math.min(free, (limit - Number(read(join(dir, 'memory.current')))) / 1048576);
      }
    }
  }
  return free;
}

// Linux /proc/PID/stat starts at field 3 after the parenthesized process name.
// Summed RSS includes shared pages per process. CPU includes waited-for children
// via cutime/cstime, counted only at the server roots to avoid double counting.
function sample(servers, pageSize) {
  let rss = 0, ticks = 0, count = 0;
  const seen = new Set();
  function visit(pid, server) {
    if (seen.has(pid)) return;
    seen.add(pid);
    const dir = '/proc/' + pid;
    try {
      const stat = read(dir + '/stat');
      const fields = stat.slice(stat.lastIndexOf(')') + 2).split(' ');
      rss += Number(fields[21]) * pageSize;
      count++;
      if (server) ticks += fields.slice(11, 15).reduce((a, x) => a + Number(x), 0);
      const children = read(dir + '/task/' + pid + '/children');
      if (children) for (const child of children.split(/\s+/)) visit(Number(child), false);
    } catch (e) {
      if (server || !['ENOENT', 'ESRCH'].includes(e.code)) throw e;
    }
  }
  for (const server of servers) visit(server.child.pid, true);
  return { rss: rss / 1048576, ticks, count };
}

// Private FIFO pairs give the server real stdio pipes, including in environments
// where Node cannot identify the socket pairs normally used by spawn().
function launch(dir, server, tool, binary, api) {
  const project = join(dir, 'project');
  mkdirSync(project, { recursive: true });
  for (const name of [script, 'JumpLab.project.json', 'Victory.server.luau',
    'TrailGuide.client.luau', 'rokit.toml']) {
    copyFileSync(join(example, name), join(project, name));
  }
  const pipes = ['in', 'out'].map(name => join(dir, name));
  required(spawnSync('mkfifo', pipes, { stdio: 'inherit' }).status === 0, 'mkfifo failed');
  const [[stdin, requestFd], [replyFd, stdout]] = pipes.map(path => {
    const r = openSync(path, constants.O_RDONLY | constants.O_NONBLOCK);
    const w = openSync(path, constants.O_WRONLY);
    rmSync(path);
    return [r, w];
  });
  const flags = tool === 'portable' ? ['--portable']
    : [tool === 'bloodstudio' ? '--engine' : '--rustudio', binary];
  const env = {
    PATH: process.env.PATH, LANG: 'C.UTF-8', HOME: dir, TMPDIR: dir,
    RUSTUDIO_NO_ADDONS: '1', RUSTUDIO_NO_PLUGINS: '1', RUSTUDIO_DETERMINISTIC: '1',
    RUSTUDIO_API_DUMP: api,
  };
  const child = spawn(process.execPath, [server, 'mcp', '--project', project, ...flags],
    { cwd: dir, env, detached: true, stdio: [stdin, stdout, 'inherit'] });
  closeSync(stdin);
  closeSync(stdout);
  const input = new Socket({ fd: requestFd, readable: false, writable: true });
  const output = new Socket({ fd: replyFd, readable: true, writable: false });
  let id = 0, pending, broken;
  function fail(e) {
    broken = e;
    pending?.reject(e);
  }
  for (const stream of [input, output, child]) stream.on('error', fail);
  child.once('exit', () => fail(new Error('MCP server exited')));
  const lines = createInterface({ input: output });
  lines.on('line', line => {
    try {
      const msg = JSON.parse(line);
      required(msg.jsonrpc === '2.0', 'Invalid JSON-RPC response');
      if (msg.id === undefined && msg.method) return;
      required(pending && msg.id === id, 'Unexpected response ID');
      if (msg.error) pending.reject(new Error('MCP request failed'));
      else pending.resolve(msg.result);
    } catch (e) { fail(e); }
  });
  const send = msg => input.write(JSON.stringify({ jsonrpc: '2.0', ...msg }) + '\n');
  async function rpc(method, params) {
    if (broken) throw broken;
    const timeout = setTimeout(() => fail(new Error('MCP request timed out')), 30000);
    try {
      return await new Promise((resolve, reject) => {
        pending = { resolve, reject };
        send({ id: ++id, method, params });
      });
    } finally { clearTimeout(timeout); pending = undefined; }
  }
  async function call(name, args) {
    const result = await rpc('tools/call', { name, arguments: args });
    required(result && !result.isError, name + ' failed');
    return result.structuredContent ?? JSON.parse(result.content[0].text);
  }
  async function init() {
    const hello = await rpc('initialize', { protocolVersion: protocol, capabilities: {},
      clientInfo: { name: 'jumplab-bench', version: '1' } });
    required(hello?.protocolVersion === protocol, 'MCP version mismatch');
    send({ method: 'notifications/initialized' });
  }
  function stop() {
    lines.close();
    input.destroy();
    output.destroy();
    if (child.pid) {
      try { process.kill(-child.pid, 'SIGKILL'); }
      catch (e) { if (e.code !== 'ESRCH') throw e; }
    }
  }
  return { child, project, init, call, stop };
}

async function cycle(client, tool) {
  let stage = 'read';
  const start = clock();
  try {
    const source = await client.call('read_script', { path: script });
    const up = source.content === original;
    required(source.path === script && (up || source.content === raised), 'Unexpected script');
    stage = 'edit';
    const edit = await client.call('edit_script', {
      path: script, find: up ? low : high, replace: up ? high : low,
    });
    required(edit.path === script && edit.changed === true, 'Edit was not confirmed');
    required(readFileSync(join(client.project, script), 'utf8') === (up ? raised : original),
      'Edited bytes differ');
    stage = 'build';
    const destination = join(client.project, place);
    rmSync(destination, { force: true });
    const build = await client.call('build_place', {});
    stage = 'verify';
    const bytes = readFileSync(destination);
    required(build.path === place && build.verification === (tool === 'portable' ? 'rbxl' : tool)
      && bytes.length === build.bytes
      && bytes.length > 32 && bytes.subarray(0, 8).toString() === '<roblox!', 'Invalid build');
    return { ms: clock() - start };
  } catch (error) {
    return { stage, error };
  }
}

export function summarize(times, wall, samples) {
  const values = [...times].sort((a,b) => a-b);
  const n = values.length;
  return { samples, successes: n, failures: samples-n,
    p50_ms: n ? round((values[(n-1)>>1] + values[n>>1]) / 2) : null,
    p95_ms: n ? round(values[Math.ceil(n*0.95)-1]) : null,
    wall_ms: round(wall), throughput_per_s: round(1000*n/wall) };
}

async function runCase(dir, servers, options, tool, workers, pageSize, hz) {
  const wave = () => Promise.all(servers.map(client => cycle(client, tool)));
  let resourceError, peak = 0, processes = 0, polls = 0, measuring = false;
  let previous, maxGap = 0, nextCheck = 0;
  function poll() {
    if (resourceError || !servers.length) return;
    try {
      const now = clock();
      const current = sample(servers, pageSize);
      required(current.rss <= maxMiB, 'Worker RSS limit reached');
      if (now >= nextCheck) {
        required(availableMiB() > reserveMiB, 'Insufficient free memory');
        nextCheck = now + 100;
      }
      if (measuring) {
        peak = Math.max(peak, current.rss);
        processes = Math.max(processes, current.count);
        maxGap = Math.max(maxGap, now - previous);
        previous = now;
        polls++;
      }
    } catch (e) {
      resourceError = e;
      servers.forEach(c => c.stop());
    }
  }
  const timer = setInterval(poll, pollMs);
  try {
    for (let i=0; i<workers; i++) {
      servers.push(launch(join(dir, String(i)), options.server, tool, options[tool], options.api));
    }
    await Promise.all(servers.map(c => c.init()));
    const warm = await wave();
    for (const item of warm) if (item.error) throw item.error;
    await sleep(50);
    const idle = sample(servers, pageSize);
    const times = [], errors = {};
    const rounds = Math.ceil(options.cycles / workers);
    measuring = true;
    const start = previous = clock();
    for (let i=0; i<rounds; i++) {
      const batch = await wave();
      if (resourceError) throw resourceError;
      for (const item of batch) {
        if (item.error) errors[item.stage] = (errors[item.stage] || 0) + 1;
        else times.push(item.ms);
      }
    }
    const wall = clock() - start;
    poll();
    if (resourceError) throw resourceError;
    const cpu = (sample(servers, pageSize).ticks - idle.ticks) * 1000 / hz;
    return { tool, workers, ...summarize(times, wall, rounds * workers), errors,
      idle_rss_mib: round(idle.rss), peak_rss_mib: round(Math.max(peak, idle.rss)),
      peak_processes: processes, polls, max_poll_gap_ms: round(maxGap),
      cpu_ms: round(cpu), mean_cores: round(cpu / wall) };
  } catch (error) {
    throw resourceError || error;
  } finally {
    clearInterval(timer);
    const closed = servers.map(c => new Promise(resolve => {
      if (c.child.exitCode !== null || c.child.signalCode !== null) resolve();
      else c.child.once('exit', resolve);
    }));
    servers.forEach(c => c.stop());
    await Promise.all(closed);
    servers.length = 0;
  }
}

export async function benchmark(options) {
  required(process.platform === 'linux', 'Requires Linux /proc');
  required(raised !== original, 'JumpLab baseline changed');
  const tools = options.portable ? ['portable'] : ['bloodstudio', 'rustudio'];
  const servers = [], rows = [], skipped = [];
  const temp = mkdtempSync(join(tmpdir(), 'jump-bench-'));
  const cleanup = () => {
    servers.forEach(c => c.stop());
    rmSync(temp, { recursive: true, force: true });
  };
  const interrupt = () => process.exit(130);
  process.on('exit', cleanup);
  process.on('SIGINT', interrupt);
  process.on('SIGTERM', interrupt);
  try {
    const hz = sysconf(temp, 'CLK_TCK'), pageSize = sysconf(temp, 'PAGESIZE');
    const estimates = { bloodstudio: 90, rustudio: 100, portable: 90 };
    for (const [index, workers] of options.workers.entries()) {
      for (const tool of index % 2 ? [...tools].reverse() : tools) {
        const predicted = workers * estimates[tool];
        if (predicted > maxMiB || availableMiB() < predicted + reserveMiB) {
          skipped.push({ tool, workers, reason: 'Memory budget' });
          continue;
        }
        const dir = join(temp, tool + workers);
        const row = await runCase(dir, servers, options, tool, workers, pageSize, hz);
        rows.push(row);
        estimates[tool] = Math.max(80, row.peak_rss_mib / workers);
        rmSync(dir, { recursive: true, force: true });
        options.progress?.(row);
      }
    }
    return { method: {
      project: 'JumpLab', node: process.version, protocol, platform: 'linux',
      workload: 'Scripted MCP read / edit 8 ↔ 16 / build and verify. No AI or Play.',
      workers: options.workers, cycles_per_case: options.cycles, warmups_per_worker: 1,
      concurrency: 'One isolated server per client, synchronized waves, no startup timing.',
      latency: 'Successful cycles only, including file checks. Median p50, nearest rank p95.',
      throughput: 'Successful cycles divided by full measured wall time including barriers.',
      rss: 'Summed Linux stat RSS of MCP servers and recursive main-thread children. Excludes driver. Shared pages count repeatedly. Brief processes and peaks can be missed.',
      cpu: 'Server utime + stime + waited child CPU delta. Clock tick resolution. Driver excluded.',
      hz, poll_ms: pollMs, rss_limit_mib: maxMiB, free_reserve_mib: reserveMiB,
    }, rows, skipped };
  } finally {
    process.off('exit', cleanup);
    process.off('SIGINT', interrupt);
    process.off('SIGTERM', interrupt);
    cleanup();
  }
}

async function main() {
  const { values } = parseArgs({ options: {
    engine: { type:'string' }, rustudio: { type:'string' }, output: { type:'string' },
    portable: { type:'boolean' },
    workers: { type:'string', default:'1,2,4,8,16' }, cycles: { type:'string', default:'32' },
  } });
  const { portable } = values;
  required(values.output && (portable ? !values.engine && !values.rustudio
    : values.engine && values.rustudio && process.env.RUSTUDIO_API_DUMP),
    'Supply --output plus either --portable or both --engine and --rustudio with RUSTUDIO_API_DUMP');
  const bloodstudio = portable ? undefined : resolve(values.engine);
  const rustudio = portable ? undefined : resolve(values.rustudio);
  const api = portable ? undefined : resolve(process.env.RUSTUDIO_API_DUMP);
  const server = join(root, 'agents/bloodstudio.mjs');
  const workers = values.workers.split(',').map(Number), cycles = Number(values.cycles);
  required(!existsSync(values.output), 'Choose a new report path');
  required(Number.isInteger(cycles) && cycles >= 32 && cycles <= 4096, 'Expected 32–4096 cycles');
  required(workers.every((w,i) => [1,2,4,8,16].includes(w) && (!i || workers[i-1]<w)),
    'Expected increasing worker levels from 1,2,4,8,16');
  if (!portable) {
    for (const file of [bloodstudio, rustudio]) accessSync(file, constants.X_OK);
    accessSync(api, constants.R_OK);
  }
  accessSync(server, constants.R_OK);
  const report = await benchmark({ bloodstudio, rustudio, server, api, workers, cycles, portable,
    progress: r => console.error(r.tool, r.workers, r.successes, 'cycles', r.throughput_per_s, '/s',
      r.peak_rss_mib, 'MiB') });
  writeFileSync(values.output, JSON.stringify(report,null,2)+'\n', { flag:'wx' });
  if (report.skipped.length || report.rows.some(r => r.failures)) process.exitCode = 1;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  main().catch(e => { console.error(e.message); process.exitCode = 1; });
}
