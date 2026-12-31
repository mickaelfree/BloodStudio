// SPDX-License-Identifier: GPL-3.0-only
// Optional 3D mesh helpers. Host-selected executables only; project paths stay relative.
import fs from 'node:fs';
import path from 'node:path';
import { execFile } from 'node:child_process';
import { promisify } from 'node:util';
import { fileURLToPath } from 'node:url';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';

const execute = promisify(execFile);
const win = process.platform === 'win32';
const repo = fileURLToPath(new URL('..', import.meta.url));
const defaultSculta = path.join(repo, 'build', 'sculta-blood' + (win ? '.exe' : ''));
const pipeline = path.join(repo, 'tools', 'mesh_pipeline.py');
const SOURCE_LIMIT = 256 * 1024;
const MESH_LIMIT = 32 * 1024 * 1024;
const decoder = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true });

export class MeshError extends Error {}
function check(ok, message) {
  if (!ok) throw new MeshError(message);
}

function component(name) {
  check(typeof name === 'string' && name.length && !/^[. ]|[. ]$|[<>:"\/\\|?*\x00-\x1f\x7f]|~\d/.test(name)
    && !/^(?:con|prn|aux|nul|clock\$|conin\$|conout\$|com[0-9¹²³]|lpt[0-9¹²³])(?:\.|$)/i.test(name),
    'Unsafe or ambiguous path component.');
  return name;
}
export function relative(name) {
  check(typeof name === 'string' && name.length && name.length <= 2048, 'Invalid project path.');
  check(!path.isAbsolute(name) && !name.includes('\\') && !name.includes('\0'), 'Invalid project path.');
  name.split('/').forEach(component);
  return name;
}

function stat(file) {
  return fs.lstatSync(file, { bigint: true, throwIfNoEntry: false });
}
function directory(file) {
  const info = stat(file);
  check(info?.isDirectory() && !info.isSymbolicLink(), 'Missing, linked or replaced workspace directory.');
}
function inspect(root, name) {
  let file = root;
  directory(root);
  if (!name) return stat(root);
  for (const part of name.split('/')) {
    if (file !== root) directory(file);
    file = path.join(file, part);
    const info = stat(file);
    if (!info) return undefined;
    check(!info.isSymbolicLink(), 'Symbolic links are not allowed in a workspace.');
    if (win) check(fs.realpathSync.native(file) === file, 'Ambiguous path or junction.');
  }
  return stat(file);
}
function regular(info) {
  check(info?.isFile() && info.nlink === 1n, 'Expected a regular file without symbolic or hard links.');
}
function existingFile(root, name, limit = MESH_LIMIT) {
  const file = relative(name);
  const info = inspect(root, file);
  regular(info);
  check(info.size <= BigInt(limit), 'File exceeds the mesh size limit.');
  return path.join(root, file);
}
function newFile(root, name) {
  const file = relative(name);
  check(!inspect(root, file), 'Destination already exists. Nothing was overwritten.');
  const parent = path.posix.dirname(file);
  if (parent !== '.') {
    const info = inspect(root, parent);
    check(info?.isDirectory() && !info.isSymbolicLink(), 'Missing output directory.');
  } else directory(root);
  return path.join(root, file);
}

function truthy(value) {
  if (value === undefined || value === false || value === '' || value === 'false' || value === '0') return false;
  if (value === true || value === 'true' || value === '1') return true;
  throw new MeshError('Expected "true" or "false".');
}
function sourceText(source) {
  check(typeof source === 'string' && source.length && Buffer.byteLength(source) <= SOURCE_LIMIT &&
    !source.includes('\0') && Buffer.from(source).toString() === source,
    'Expected a non-empty UTF-8 Sculta source of at most 256 KiB.');
  return source;
}

function hostFile(candidate) {
  try {
    const resolved = path.resolve(candidate);
    const info = fs.statSync(resolved);
    if (info.isFile()) return resolved;
  } catch { /* Missing host tool. */ }
  return undefined;
}
export function locateSculta() {
  const requested = process.env.SCULTA_BLOOD;
  if (typeof requested === 'string' && requested.trim()) return hostFile(requested.trim());
  return hostFile(defaultSculta);
}
export function locatePipeline() {
  return hostFile(pipeline);
}
function findBlender() {
  const requested = (process.env.BLENDER || '').trim();
  if (requested) {
    const direct = hostFile(requested);
    if (direct) {
      try { fs.accessSync(direct, fs.constants.X_OK); return direct; } catch { /* Continue. */ }
    }
  }
  const names = requested && !/[\\/]/.test(requested) ? [requested] : ['blender'];
  for (const name of names) {
    const exe = win && !/\.exe$/i.test(name) ? name + '.exe' : name;
    for (const dir of (process.env.PATH || '').split(path.delimiter)) {
      if (!path.isAbsolute(dir)) continue;
      const candidate = path.join(dir, exe);
      try {
        fs.accessSync(candidate, fs.constants.X_OK);
        if (fs.statSync(candidate).isFile()) return candidate;
      } catch { /* Continue the explicit PATH search. */ }
    }
  }
  return undefined;
}

async function run(bin, args, { cwd, input, timeout = 30000, maxBuffer = 8 * 1024 * 1024 } = {}) {
  try {
    const running = execute(bin, args, {
      cwd, shell: false, windowsHide: true, timeout, killSignal: 'SIGKILL',
      maxBuffer, encoding: 'buffer'
    });
    if (input !== undefined && running.child.stdin) {
      running.child.stdin.on('error', () => {});
      running.child.stdin.end(input);
    }
    const { stdout, stderr } = await running;
    return { code: 0, stdout: stdout ?? Buffer.alloc(0), stderr: stderr ?? Buffer.alloc(0) };
  } catch (error) {
    return {
      code: error.code === 'ENOENT' ? 127 : (typeof error.code === 'number' ? error.code : 1),
      stdout: error.stdout ?? Buffer.alloc(0),
      stderr: error.stderr ?? Buffer.alloc(0),
      timedOut: error.killed === true
    };
  }
}

function parseJson(buffer) {
  const text = decoder.decode(buffer).trim();
  if (!text) return undefined;
  try { return JSON.parse(text); } catch { /* Try the last JSON line. */ }
  for (const line of text.split(/\n/).reverse()) {
    const trimmed = line.trim();
    if (trimmed.startsWith('{') && trimmed.endsWith('}')) {
      try { return JSON.parse(trimmed); } catch { /* Keep looking. */ }
    }
  }
  return undefined;
}
function stdoutValue(buffer) {
  const parsed = parseJson(buffer);
  if (parsed !== undefined) return parsed;
  const text = decoder.decode(buffer);
  return text;
}

let probed = false;
export async function probe() {
  if (probed) return true;
  const bin = locateSculta();
  if (!bin) return false;
  const result = await run(bin, ['--version'], { timeout: 3000, maxBuffer: 16 * 1024 });
  probed = result.code === 0 && /ScultaBlood/i.test(decoder.decode(result.stdout));
  return probed;
}

async function sculta(args, { cwd, input } = {}) {
  const bin = locateSculta();
  check(bin, 'ScultaBlood is not built. Run python3 tools/build_sculta.py.');
  const result = await run(bin, args, { cwd, input, timeout: 20000 });
  if (result.timedOut) throw new MeshError('ScultaBlood timed out.');
  const parsed = parseJson(result.stdout);
  if (parsed && parsed.ok === false) throw new MeshError(parsed.error || 'ScultaBlood rejected the request.');
  if (result.code !== 0) {
    const err = decoder.decode(result.stderr).trim() || decoder.decode(result.stdout).trim();
    if ((args[0] === 'import' || args[0] === 'check') &&
        /Invalid options for native ScultaBlood/i.test(err))
      throw new MeshError('This sculta-blood build does not support ' + args[0] +
        '. Rebuild after the Blood CLI adds the ' + args[0] + ' command.');
    throw new MeshError(parsed?.error || 'ScultaBlood failed. Check the model and native executable.');
  }
  return stdoutValue(result.stdout);
}

export async function sculta_eval(root, { source, scene, preview, out } = {}) {
  directory(root);
  const text = sourceText(source);
  const wantScene = truthy(scene);
  const wantPreview = truthy(preview);
  const outputs = [];
  if (out !== undefined) {
    check(typeof out === 'string' && out.length, 'Expected a project-relative output path.');
    for (const item of out.split(',')) outputs.push(newFile(root, item.trim()));
  }
  const args = ['eval', '--strict', '--no-fs', '--json'];
  if (wantScene) args.push('--scene');
  if (outputs.length) args.push('--out', outputs.map(file => path.relative(root, file).split(path.sep).join('/')).join(','));
  const evaluated = await sculta(args, { cwd: root, input: text });
  if (!wantPreview) return evaluated;
  const folder = await mkdtemp(path.join(tmpdir(), 'bloodstudio-preview-'));
  try {
    const png = path.join(folder, 'preview.png');
    const render = ['render', '--strict', '--no-fs', '--json', '--view', 'iso', '--size', '768', '--out', png];
    if (wantScene) render.push('--scene');
    const previewed = await sculta(render, { cwd: folder, input: text });
    return { eval: evaluated, preview: previewed };
  } finally {
    await rm(folder, { recursive: true, force: true });
  }
}

export async function sculta_import(root, { path: name } = {}) {
  directory(root);
  const file = existingFile(root, name);
  check(/\.(obj|glb)$/i.test(file), 'Import expects a project-relative OBJ or GLB file.');
  return sculta(['import', file, '--json'], { cwd: root });
}

export async function sculta_check(root, { path: name, kind } = {}) {
  directory(root);
  const file = existingFile(root, name);
  const args = ['check', file, '--json'];
  if (kind !== undefined && kind !== '') {
    check(kind === 'meshpart' || kind === 'accessory', 'Expected kind meshpart or accessory.');
    args.push('--kind', kind);
  }
  return sculta(args, { cwd: root });
}

function rigSource(kind) {
  check(kind === 'biped' || kind === 'quadruped' || kind === 'walker',
    'Expected kind biped, quadruped or walker.');
  return kind;
}

function rigTarget(root, { kind, path: name } = {}) {
  if (kind) return rigSource(kind);
  check(typeof name === 'string' && name.length, 'Expected kind or a project-relative .rig path.');
  if (name === 'biped' || name === 'quadruped' || name === 'walker') return name;
  const file = existingFile(root, name, SOURCE_LIMIT);
  check(/\.rig$/i.test(file), 'Rig tools expect a .rig file or a built-in template.');
  return file;
}

function addOut(root, args, out, preview) {
  if (out !== undefined) {
    check(typeof out === 'string' && out.endsWith('.glb'), 'Export requires a new project-relative .glb path.');
    args.push('--out', path.relative(root, newFile(root, out)).split(path.sep).join('/'));
  }
  if (preview !== undefined) {
    check(typeof preview === 'string' && preview.endsWith('.png'), 'Preview requires a new project-relative .png path.');
    args.push('--preview', path.relative(root, newFile(root, preview)).split(path.sep).join('/'));
  }
}

export async function sculta_rig(root, argsIn = {}) {
  directory(root);
  const args = ['rig', rigTarget(root, argsIn), '--json', '--lods'];
  if (argsIn.clip) args.push('--clip', argsIn.clip);
  if (argsIn.time) args.push('--time', String(argsIn.time));
  addOut(root, args, argsIn.out, argsIn.preview);
  return sculta(args, { cwd: root });
}

export async function sculta_weights(root, argsIn = {}) {
  directory(root);
  const args = ['weights', rigTarget(root, argsIn), '--json'];
  if (argsIn.override) args.push('--override', argsIn.override);
  return sculta(args, { cwd: root });
}

export async function sculta_animate(root, argsIn = {}) {
  directory(root);
  const args = ['animate', rigTarget(root, argsIn), '--json', '--clip', argsIn.clip || 'walk'];
  if (argsIn.time) args.push('--time', String(argsIn.time));
  addOut(root, args, argsIn.out, argsIn.preview);
  return sculta(args, { cwd: root });
}

export async function blender_status() {
  const script = locatePipeline();
  if (script) {
    const result = await run(process.platform === 'win32' ? 'python' : 'python3',
      [script, 'blender-status'], { timeout: 35000, maxBuffer: 64 * 1024 });
    const parsed = parseJson(result.stdout);
    if (parsed && typeof parsed === 'object') return parsed;
  }
  const blender = findBlender();
  const payload = { ok: true, available: Boolean(blender), blender: blender || null, pipeline: Boolean(script) };
  if (!blender) payload.reason = 'blender not installed';
  else {
    const version = await run(blender, ['--version'], { timeout: 30000, maxBuffer: 16 * 1024 });
    const first = decoder.decode(version.stdout || version.stderr).split(/\n/)[0];
    if (first) payload.version = first.trim();
  }
  return payload;
}

export async function blender_mesh(root, { input, output, decimate, tris, cleanup } = {}) {
  directory(root);
  // Reject unsafe paths even when the optional converter is missing.
  const src = existingFile(root, input);
  const dst = newFile(root, output);
  const blender = findBlender();
  if (!blender) return { ok: true, skipped: true, reason: 'blender not installed' };
  const script = locatePipeline();
  check(script, 'Mesh pipeline is unavailable.');
  const args = [script, 'blender', '--in', src, '--out', dst];
  if (decimate !== undefined && decimate !== '') {
    const ratio = Number(decimate);
    check(Number.isFinite(ratio) && ratio > 0 && ratio <= 1, 'Expected decimate in (0, 1].');
    args.push('--decimate', String(ratio));
  }
  if (tris !== undefined && tris !== '') {
    const count = Number(tris);
    check(Number.isInteger(count) && count >= 1, 'Expected a positive triangle count.');
    args.push('--tris', String(count));
  }
  if (truthy(cleanup)) args.push('--cleanup');
  const result = await run(process.platform === 'win32' ? 'python' : 'python3', args, {
    cwd: repo, timeout: 130000, maxBuffer: 2 * 1024 * 1024
  });
  const parsed = parseJson(result.stdout);
  if (parsed?.skipped) return parsed;
  if (result.code !== 0 || parsed?.ok === false)
    throw new MeshError(parsed?.error || 'Blender mesh pipeline failed.');
  check(inspect(root, relative(output))?.isFile(), 'Blender did not write the output file.');
  return parsed || { ok: true, out: relative(output) };
}

export const tools = [
  'sculta_eval', 'sculta_import', 'sculta_check', 'sculta_rig', 'sculta_weights',
  'sculta_animate', 'blender_status', 'blender_mesh'
];
export const readOnly = new Set(['sculta_eval', 'sculta_check', 'sculta_weights', 'blender_status']);

export async function runTool(root, name, args = {}) {
  switch (name) {
    case 'sculta_eval': return sculta_eval(root, args);
    case 'sculta_import': return sculta_import(root, args);
    case 'sculta_check': return sculta_check(root, args);
    case 'sculta_rig': return sculta_rig(root, args);
    case 'sculta_weights': return sculta_weights(root, args);
    case 'sculta_animate': return sculta_animate(root, args);
    case 'blender_status': return blender_status();
    case 'blender_mesh': return blender_mesh(root, args);
    default: throw new MeshError('Unknown mesh tool.');
  }
}
