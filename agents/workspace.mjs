// SPDX-License-Identifier: GPL-3.0-only
// Local Rojo working copies. Only the host chooses executables and the project root.
import fs from 'node:fs';
import path from 'node:path';
import { createHash, randomUUID } from 'node:crypto';
import { execFile } from 'node:child_process';
import { promisify } from 'node:util';
import { fileURLToPath } from 'node:url';
import * as zlib from 'node:zlib';
import { artBinary, localFile, runArt } from './art.mjs';

const execute = promisify(execFile);
const win = process.platform === 'win32';
const defaultEngine = fileURLToPath(new URL('../build/bloodstudio' + (win ? '.exe' : ''), import.meta.url));
const photoEngine = fileURLToPath(new URL('../build/bloodstudio-photo' + (win ? '.exe' : ''), import.meta.url));
const photoDir = 'build/photos';
const defaultAudio = fileURLToPath(new URL('../build/bloodstudio-audio' + (win ? '.exe' : ''), import.meta.url));
const bundledTools = fileURLToPath(new URL('../build/tools', import.meta.url));
const playtestScript = fileURLToPath(new URL('../tools/playtest.luau', import.meta.url));
const MiB = 1024 * 1024;
const scriptLimit = 2 * MiB;
const placeLimit = 256 * MiB;
const output = 'build/BloodStudio.rbxl';
const registry = '.bloodstudio/workspaces.json';
const script = /\.luau?$/i;
const draft = /\.blood$/i;
const draftList = 'bloodstudio.drafts.json';
const draftLimit = 8192;
const project = /\.project\.json$/i;
const digest = data => createHash('sha256').update(data).digest('hex');
const decoder = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true });

class WorkspaceError extends Error {}
function check(ok, message) {
  if (!ok) throw new WorkspaceError(message);
}

function component(name) {
  check(typeof name === 'string' && name.length && !/^[. ]|[. ]$|[<>:"\/\\|?*\x00-\x1f\x7f]|~\d/.test(name)
    && !/^(?:con|prn|aux|nul|clock\$|conin\$|conout\$|com[0-9¹²³]|lpt[0-9¹²³])(?:\.|$)/i.test(name),
    'Unsafe or ambiguous path component.');
  return name;
}
function relative(name) {
  check(typeof name === 'string' && name.length <= 2048, 'Invalid project path.');
  name.split('/').forEach(component);
  return name;
}
function validId(id) {
  check(typeof id === 'string' && /^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$/.test(id), 'Invalid workspace id.');
  return component(id);
}

function stat(file) {
  return fs.lstatSync(file, { bigint: true, throwIfNoEntry: false });
}
function identity(info) {
  return [info.dev, info.ino, info.birthtimeNs].join(':');
}
function version(info) {
  return [identity(info), info.size, info.mtimeNs, info.ctimeNs].join(':');
}
function regular(info) {
  check(info?.isFile() && info.nlink === 1n, 'Expected a regular file without symbolic or hard links.');
}
function directory(file, expected) {
  const info = stat(file);
  check(info?.isDirectory() && (expected === undefined || expected === identity(info)), 'Missing, linked or replaced workspace directory.');
  return identity(info);
}

// All names here are either internal constants or already checked by relative().
// lstat every ancestor, then pin the final file through a descriptor before reading.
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
function read(root, name, limit = scriptLimit) {
  const info = inspect(root, name);
  regular(info);
  check(info.size <= BigInt(limit), 'File exceeds the workspace size limit.');
  const fd = fs.openSync(path.join(root, name), fs.constants.O_RDONLY | (fs.constants.O_NOFOLLOW || 0));
  try {
    const current = () => version(fs.fstatSync(fd, { bigint: true })) === version(info);
    check(current(), 'File changed during access.');
    const data = fs.readFileSync(fd);
    check(current() && data.length <= limit, 'File changed during access.');
    return { data, info };
  } finally { fs.closeSync(fd); }
}
function parse(data) {
  try { return JSON.parse(decoder.decode(data).replace(/^\uFEFF/, '')); }
  catch { throw new WorkspaceError('Invalid UTF-8 JSON in project or workspace metadata.'); }
}
function ensureDirectory(root, name) {
  const target = path.join(root, name);
  if (!inspect(root, name)) {
    try { fs.mkdirSync(target, { mode: 0o700 }); }
    catch (e) { if (e.code !== 'EEXIST') throw e; }
  }
  directory(target);
}
function atomic(root, name, data, validate, mode = 0o600) {
  const file = path.join(root, name);
  const tmp = path.join(path.dirname(file), '.write-' + randomUUID());
  fs.writeFileSync(tmp, data, { mode, flag: 'wx' });
  try {
    validate();
    fs.renameSync(tmp, file);
  } finally { fs.rmSync(tmp, { force: true }); }
}
async function locked(root, action) {
  ensureDirectory(root, '.bloodstudio');
  const owner = directory(root);
  const metadata = directory(path.join(root, '.bloodstudio'));
  const lock = path.join(root, '.bloodstudio', 'write.lock');
  try { fs.mkdirSync(lock, { mode: 0o700 }); }
  catch (e) {
    if (e.code === 'EEXIST') throw new WorkspaceError('Workspace busy. Retry when the current operation finishes.');
    throw e;
  }
  const ticket = directory(lock);
  try {
    const result = action();
    return result instanceof Promise ? await result : result;
  } finally {
    directory(root, owner);
    directory(path.dirname(lock), metadata);
    directory(lock, ticket);
    fs.rmdirSync(lock);
  }
}

function chooseManifest(root, requested) {
  let name = requested;
  if (name === undefined) {
    const found = fs.readdirSync(root).filter(n => project.test(n));
    check(found.length === 1, 'Select exactly one .project.json manifest.');
    [name] = found;
  }
  if (typeof name === 'string' && path.isAbsolute(name)) name = path.relative(root, name);
  check(project.test(component(name)) && !name.startsWith('-'), 'Expected a .project.json at project root.');
  regular(inspect(root, name));
  return name;
}

// Follow Rojo references, including nested projects, rather than copying the
// containing repository. Exclude dotfiles, build outputs and unrelated assets.
function inventory(root, manifest, draftOwner) {
  const entries = new Map();
  const manifests = new Set();
  const names = new Set();
  const scripts = [];
  let total = 0;
  function add(name, optional = false, direct = true, optedIn = false) {
    if (entries.has(name)) return;
    if (name) relative(name);
    // Neither Rojo's directory traversal nor an explicit $path grants access
    // to the host's draft list. Never put these files in the build snapshot.
    if (!optedIn && (draft.test(name) || name.toLowerCase() === draftList)) {
      check(!direct, 'Blood drafts must be selected outside the Rojo tree.');
      return;
    }
    check(!/^build(\/|$)/i.test(name), 'Build output cannot be a source.');
    const info = inspect(root, name);
    if (optional && !info) return;
    check(info, 'A referenced project file is missing.');
    const key = name.normalize('NFC').toLowerCase();
    check(!names.has(key), 'Case or Unicode collision in project paths.');
    names.add(key);
    check(names.size <= 25000, 'Too many project files.');
    if (optedIn) regular(info);
    if (info.isDirectory()) {
      entries.set(name, { info });
      for (const child of fs.readdirSync(path.join(root, name))) {
        if (child.startsWith('.') || /^(node_modules|target)$/i.test(child) || (!name && /^build$/i.test(child))) continue;
        add(name ? name + '/' + child : child, false, false);
      }
      return;
    }
    regular(info);
    if (!optedIn && !/\.(luau?|json|rbxmx?|csv|txt|toml|ya?ml)$/i.test(name)) {
      check(!direct, 'Unsupported Rojo source type.');
      return;
    }
    check(info.size <= BigInt(script.test(name) ? scriptLimit : placeLimit), 'Source exceeds size limit.');
    total += Number(info.size);
    check(total <= placeLimit, 'Project exceeds size limit.');
    entries.set(name, { info });
    if (optedIn) {
      const { data } = read(root, name, name === draftList ? 64 * 1024 : draftLimit);
      entries.get(name).hash = digest(data);
      if (name === draftList) return data;
      check(!decoder.decode(data).includes('\0'), 'Binary Blood draft is not supported.');
    } else if (script.test(name)) scripts.push(name);
    if (project.test(name)) {
      const { data } = read(root, name);
      entries.get(name).hash = digest(data);
      manifests.add(name);
      const config = parse(data);
      const base = path.posix.dirname(name);
      function visit(node) {
        check(node && typeof node === 'object' && !Array.isArray(node), 'Invalid Rojo project tree.');
        for (const [k,v] of Object.entries(node)) {
          if (k === '$path') {
            const optional = typeof v === 'object' && v !== null;
            let ref = optional ? v.optional : v;
            check(typeof ref === 'string' && ref.length, 'Invalid Rojo reference.');
            if (ref.startsWith('./')) ref = ref.slice(2) || '.';
            if (ref !== '.') relative(ref);
            const target = path.posix.join(base, ref);
            check(!manifests.has(target), 'Recursive Rojo project reference.');
            add(target === '.' ? '' : target, optional);
          } else if (!k.startsWith('$')) visit(v);
        }
      }
      visit(config?.tree);
      manifests.delete(name);
    } else if (direct && script.test(name)) {
      add(name.replace(/(?:\.(?:client|server))?\.luau?$/i, '.meta.json'), true);
    }
  }
  add(manifest);
  add('rokit.toml', true);
  if (draftOwner) {
    const data = add(draftList, true, true, true);
    if (root !== draftOwner) {
      const original = inspect(draftOwner, draftList) && read(draftOwner, draftList, 64 * 1024).data;
      check(original ? data && original.equals(data) : !data,
        'Blood draft selection changed. Create a fresh copy.');
    }
    if (data) {
      // Parse only the array so duplicate JSON keys cannot override consent.
      const match = /^\s*\{\s*"drafts"\s*:\s*(\[[\s\S]*\])\s*\}\s*$/.exec(decoder.decode(data));
      check(match, 'Expected one drafts array in bloodstudio.drafts.json.');
      const paths = parse(Buffer.from(match[1]));
      check(Array.isArray(paths) && paths.length <= 64, 'Expected at most 64 Blood drafts.');
      for (const name of paths) {
        relative(name);
        check(draft.test(name) && !entries.has(name) && Buffer.from(name).toString() === name &&
          !/(^|\/)(build|target|node_modules)\//i.test(name), 'Invalid or duplicate Blood draft path.');
        add(name, false, true, true);
      }
    }
  }
  return { entries, scripts: scripts.sort() };
}

function revision(hashes) {
  const sorted = [...hashes].sort(([a], [b]) => a < b ? -1 : a > b ? 1 : 0);
  return digest(JSON.stringify(sorted));
}

function snapshot(root, dest, files, hashes = new Map()) {
  const owner = directory(dest);
  for (const [name, { info, hash }] of files.entries) {
    if (!name) continue;
    const target = path.join(dest, name);
    const parent = info.isDirectory() ? name : path.posix.dirname(name);
    if (parent !== '.') {
      inspect(dest, parent);
      fs.mkdirSync(path.join(dest, parent), { recursive: true, mode: 0o700 });
      check(inspect(dest, parent)?.isDirectory(), 'Invalid copy destination.');
    }
    if (info.isDirectory()) hashes.set(name, null);
    else {
      const item = read(root, name, placeLimit);
      const sum = digest(item.data);
      check(version(item.info) === version(info) && (!hash || sum === hash), 'Source changed during copy.');
      hashes.set(name, sum);
      fs.writeFileSync(target, item.data, { flag: 'wx', mode: 0o600 });
    }
  }
  return () => {
    directory(dest, owner);
    for (const [name, hash] of hashes) {
      if (hash === null) continue;
      check(digest(read(root, name, placeLimit).data) === hash, 'Source changed during operation.');
    }
  };
}

// A Rojo RBXL consists of a 32-byte header and length-delimited chunks.
// Only INST payloads are expanded in fallback mode. Their class and instance
// counts must match the header. This is a structural check, not a simulator.
function validRBXL(ok) { check(ok, 'Malformed or unsupported RBXL output.'); }
function expand(data, size) {
  validRBXL(size <= 32 * MiB);
  if (data.length >= 4 && data.readUInt32LE(0) === 0xfd2fb528) {
    check(zlib.zstdDecompressSync, 'Zstd RBXL requires BloodStudio or a Node version with Zstd.');
    return zlib.zstdDecompressSync(data, { maxOutputLength: size });
  }
  // LZ4 block, with overlap permitted on backward copies.
  const out = Buffer.alloc(size);
  let i = 0, j = 0;
  function length(n) {
    if (n === 15) {
      let next;
      do { validRBXL(i < data.length); next = data[i++]; n += next; } while (next === 255);
    }
    return n;
  }
  while (i < data.length) {
    const tag = data[i++];
    const literals = length(tag >>> 4);
    validRBXL(i + literals <= data.length && j + literals <= size);
    data.copy(out, j, i, i + literals);
    i += literals;
    j += literals;
    if (i === data.length) break;
    validRBXL(i + 2 <= data.length);
    const offset = data.readUInt16LE(i);
    i += 2;
    const count = 4 + length(tag & 15);
    validRBXL(offset > 0 && offset <= j && j + count <= size);
    for (let k = 0; k < count; ++k, ++j) out[j] = out[j - offset];
  }
  validRBXL(j === size);
  return out;
}
function counts(data, fallback) {
  validRBXL(data.length >= 32 && data.subarray(0, 16).toString('hex') === '3c726f626c6f782189ff0d0a1a0a0000');
  const classes = data.readUInt32LE(16), instances = data.readUInt32LE(20);
  let pos = 32, total = 0, chunks = 0, end = false, parents = false, budget = placeLimit;
  const ids = new Set();
  while (pos < data.length) {
    validRBXL(pos + 16 <= data.length);
    const kind = data.toString('latin1', pos, pos + 4);
    const compressed = data.readUInt32LE(pos + 4), size = data.readUInt32LE(pos + 8);
    pos += 16;
    const next = pos + (compressed || size);
    validRBXL(next <= data.length && size > 0);
    const body = data.subarray(pos, next);
    if (kind === 'INST') {
      ++chunks;
      if (fallback) {
        budget -= size;
        validRBXL(budget >= 0);
        const block = compressed ? expand(body, size) : body;
        validRBXL(block.length === size && size >= 13);
        const id = block.readUInt32LE(0), length = block.readUInt32LE(4);
        validRBXL(!ids.has(id) && length > 0 && 13 + length <= size);
        ids.add(id);
        const items = block.readUInt32LE(9 + length);
        validRBXL(13 + length + items * 4 <= size);
        total += items;
      }
    } else if (kind === 'PRNT') parents = true;
    else if (kind === 'END\0') {
      validRBXL(next === data.length && body.toString() === '</roblox>');
      end = true;
    }
    pos = next;
  }
  validRBXL(end && parents && classes > 0 && instances > 0 && classes === chunks && (!fallback || total === instances));
  return { instances, classes };
}

function hostTool(explicit, envName, fallback) {
  if (explicit) return explicit;
  if (process.env[envName]) return process.env[envName];
  const bundled = path.join(bundledTools, fallback + (win ? '.exe' : ''));
  if (fs.existsSync(bundled)) return bundled;
  return fallback;
}
function executable(requested) {
  check(typeof requested === 'string' && requested.length && !/\.(bat|cmd)$/i.test(requested), 'A native executable is required.');
  if (path.isAbsolute(requested) || /[\\/]/.test(requested)) return path.resolve(requested);
  // Never search the untrusted working copy, even on Windows.
  const exe = win && !/\.exe$/i.test(requested) ? requested + '.exe' : requested;
  for (const dir of (process.env.PATH || '').split(path.delimiter)) {
    if (!path.isAbsolute(dir)) continue;
    const candidate = path.join(dir, exe);
    try {
      fs.accessSync(candidate, fs.constants.X_OK);
      if (fs.statSync(candidate).isFile()) return candidate;
    } catch { /* Continue the explicit PATH search. */ }
  }
  throw new WorkspaceError('Executable unavailable. Check your local tool configuration.');
}
async function invoke(tool, program, args, cwd) {
  const bin = executable(program);
  try {
    const { stdout } = await execute(bin, args, {
      cwd, shell: false, windowsHide: true, timeout: 180000, maxBuffer: 8 * MiB,
    });
    return stdout;
  } catch {
    // Third-party diagnostics can contain absolute paths or source text.
    throw new WorkspaceError(tool + ' failed. Check the local installation and project.');
  }
}
// Host-selected native CLI only. Neither paths nor flags are derived from
// source text. No script, model, manifest or shell participates in translation.
async function translate(engine, source) {
  check(typeof source === 'string' && source.length && Buffer.byteLength(source) <= 8192 &&
    !source.includes('\0') && Buffer.from(source).toString() === source,
    'Expected a non-empty UTF-8 Blood source of at most 8192 bytes.');
  try {
    const {bin, revision} = engine;
    check(version(stat(bin)) === revision, 'Engine changed.');
    const running = execute(bin, ['--transpile', '-'], {
      cwd:path.dirname(bin), windowsHide:true, shell:false, timeout:3000,
      killSignal:'SIGKILL', maxBuffer:128 * 1024, encoding:'buffer'
    });
    // Old CLIs may close their input immediately when rejecting the flag.
    if (running.child.stdin) {
      running.child.stdin.on('error', () => {});
      running.child.stdin.end(source, 'utf8');
    }
    const { stdout } = await running;
    const luau = decoder.decode(stdout);
    check(luau.startsWith('local function ') && luau.endsWith('end\n'), 'Invalid output.');
    return {luau};
  } catch (error) {
    // Do not forward source excerpts, partial output, or host filesystem paths.
    const line = /^gameplay: Ligne (\d{1,4}),/.exec(error.stderr?.toString())?.[1];
    throw new WorkspaceError('Blood translation failed' + (line ? ' at line ' + line : '') +
      '. Check the supported gameplay subset and native engine.');
  }
}

// Ordered to match the fixed Blood command line. Both MCP and CLI consume
// this table so the defaults, signed ranges and argument order stay in sync.
export const photoSettings = {
  zoom:[100,300,100], x:[0,100,50], y:[0,100,50],
  brightness:[-100,100,0], contrast:[-100,100,0], saturation:[-100,100,0],
  vignette:[0,100,0], rays:[0,100,0], glow:[0,100,0]
};

function photoCommand(args) {
  const format = args.format === undefined ? 'thumbnail' : args.format;
  check(format === 'thumbnail' || format === 'icon', 'Choose thumbnail or icon.');
  const command = [format];
  for (const [key,[min,max,initial]] of Object.entries(photoSettings)) {
    const value = args[key] === undefined ? initial : args[key];
    check(Number.isInteger(value) && value >= min && value <= max, 'Invalid photo control: ' + key);
    command.push(String(value));
  }
  const title = args.title === undefined ? '' : args.title;
  check(typeof title === 'string' && !/[\x00-\x1f\x7f-\x9f\u2028\u2029]/.test(title) &&
    Buffer.byteLength(title) <= 80 && Buffer.from(title).toString() === title,
    'Title must use at most 80 UTF-8 bytes without control characters.');
  return [...command,title];
}

// Keep source and result packets bounded before decoding or exposing any file.
// The native decoder is responsible for image data and supported pixel formats.
function checkPhoto(png) {
  const error = 'Expected a complete static PNG within photo limits.';
  check(png.length >= 57 && png.subarray(0,8).toString('hex') === '89504e470d0a1a0a', error);
  const width = png.readUInt32BE(16), height = png.readUInt32BE(20);
  check(width && height && width <= 16384 && height <= 16384 && width * height <= 16777216, error);
  let pixels = false;
  for (let at=8, count=0; at+12<=png.length;) {
    check(++count <= 16384,error);
    const length = png.readUInt32BE(at);
    const kind = png.toString('latin1',at+4,at+8);
    const end = at+8+length;
    check(end+4 <= png.length && zlib.crc32(png.subarray(at+4,end)) === png.readUInt32BE(end),error);
    check(at===8 ? kind==='IHDR' && length===13 : kind!=='IHDR',error);
    check(!['acTL','fcTL','fdAT'].includes(kind),error);
    if (kind==='IDAT' && length) pixels=true;
    if (kind==='IEND') {
      check(pixels && !length && end+4===png.length,error);
      return {width,height};
    }
    at=end+4;
  }
  throw new WorkspaceError(error);
}

async function renderPhoto(root, args, engine, validateCopy) {
  const command = photoCommand(args);
  const name = key => {
    const id = args[key];
    check(typeof id === 'string' && /^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$/.test(id),
      'Use a photo ID without a path or extension.');
    return photoDir + '/' + component(id) + '.png';
  };
  const src = name('source'), dest = name('output');
  check(src.toLowerCase() !== dest.toLowerCase(), 'Use a new output photo ID.');
  const limit = 16 * MiB;
  const dir = path.join(root,photoDir);
  check(inspect(root,src), 'Place the input PNG in build/photos of the selected copy.');
  const parent = directory(dir);
  const {data,info} = read(root,src,limit);
  checkPhoto(data);
  const validate = () => {
    validateCopy();
    const current = inspect(root,src);
    directory(dir,parent);
    check(current && version(current) === version(info),
      'Photo source changed. Retry with a fresh input.');
    check(!inspect(root,dest), 'Output photo already exists. Choose a new ID.');
    check(version(stat(photoEngine)) === engine, 'Photo engine changed. Restart the session.');
  };
  validate();
  async function render(input, argv) {
    const job = execute(photoEngine,argv,{
      cwd:path.dirname(photoEngine), shell:false, windowsHide:true, timeout:30000,
      killSignal:'SIGKILL', maxBuffer:limit, encoding:'buffer'
    });
    job.child.stdin?.on('error',()=>{});
    job.child.stdin?.end(input);
    return (await job).stdout;
  }
  let png, preview;
  try {
    png = await render(data,command);
    if (args.preview===true) {
      validate();
      preview = await render(png,['preview-'+command[0],'100','50','50','0','0','0','0','0','0','']);
      const size=checkPhoto(preview);
      check(command[0]==='icon' ? size.width===256 && size.height===256 :
        size.width===384 && size.height===216, 'Unexpected preview dimensions.');
    }
  } catch {
    throw new WorkspaceError('Photo render failed. Check the input PNG and local engine.');
  }
  const {width,height} = checkPhoto(png);
  check(command[0]==='icon' ? width===512 && height===512 : width===1920 && height===1080,
    'Unexpected photo dimensions.');
  validate();
  // Link a finished, private file into place. Unlike rename(), this can
  // never replace a file another process created while rendering.
  const tmp = path.join(dir,'.photo-' + randomUUID());
  const fd = fs.openSync(tmp,'wx+',0o600);
  try {
    fs.writeFileSync(fd,png);
    fs.fsyncSync(fd);
    // Verify the exact bytes behind the returned digest and preview before
    // the output becomes visible. Use positional reads on the same handle.
    const staged = fs.fstatSync(fd,{bigint:true});
    regular(staged);
    check(staged.size === BigInt(png.length), 'Staged photo length changed.');
    const block = Buffer.allocUnsafe(Math.min(65536,png.length));
    for (let at=0; at<png.length;) {
      const count = fs.readSync(fd,block,0,Math.min(block.length,png.length-at),at);
      check(count && block.subarray(0,count).equals(png.subarray(at,at+count)),
        'Staged photo bytes changed.');
      at += count;
    }
    validate();
    check(version(staged) === version(stat(tmp)), 'Staged photo changed.');
    fs.linkSync(tmp,path.join(root,dest));
  } finally {
    fs.closeSync(fd);
    directory(dir,parent);
    fs.unlinkSync(tmp);
  }
  const result={path:dest,width,height,bytes:png.length,sha256:digest(png)};
  // Only the opted-in, scoped MCP handler can attach this in-memory reduction.
  if (preview) Object.defineProperty(result,'previewPng',{value:preview});
  return result;
}

async function runUi(engine, args, source) {
  const {bin, revision} = engine;
  check(version(stat(bin)) === revision, 'Engine changed.');
  const running = execute(bin, args, {
    cwd:path.dirname(bin), windowsHide:true, shell:false, timeout:8000,
    killSignal:'SIGKILL', maxBuffer:8 * MiB, encoding:'buffer'
  });
  if (running.child.stdin) {
    running.child.stdin.on('error', () => {});
    running.child.stdin.end(source, 'utf8');
  }
  const { stdout } = await running;
  return stdout;
}

function uiSource(source) {
  check(typeof source === 'string' && source.length && Buffer.byteLength(source) <= 1048576 &&
    !source.includes('\0') && Buffer.from(source).toString() === source,
    'Expected a non-empty UTF-8 UI document of at most 1 MiB.');
  return source;
}

function uiDevice(device) {
  if (device === undefined || device === '') return [];
  check(['phone','tablet','pc','console'].includes(device), 'Unknown device preset.');
  return [device];
}

function previous(root) {
  if (!inspect(root, output)) return null;
  const sum = digest(read(root, output, placeLimit).data);
  const stamp = output + '.sha256';
  check(inspect(root, stamp) && read(root, stamp, 128).data.toString().trim() === sum,
    'Existing RBXL changed outside BloodStudio. Save it separately before rebuilding.');
  return sum;
}
async function build(root, manifest, options) {
  const owner = directory(root);
  const files = inventory(root, manifest);
  ensureDirectory(root, 'build');
  const outputDir = directory(path.join(root, 'build'));
  const before = previous(root);
  const staging = fs.mkdtempSync(path.join(root, '.bloodstudio', 'rojo-'));
  const staged = directory(staging);
  const metadata = directory(path.dirname(staging));
  function checkDirectories() {
    directory(root, owner);
    directory(path.dirname(staging), metadata);
    directory(staging, staged);
  }
  const dest = path.join(staging, 'place.rbxl');
  try {
    const checkSources = snapshot(root, staging, files);
    await invoke('Rojo', hostTool(options.rojo, 'ROJO_BIN', 'rojo'),
      ['build', manifest, '-o', dest], staging);
    checkDirectories();
    const rbxl = read(staging, 'place.rbxl', placeLimit).data;
    const engine = options.engine === false ? false :
      options.engine || process.env.BLOODSTUDIO_BIN || (fs.existsSync(defaultEngine) && defaultEngine);
    const verification = options.rustudio ? 'rustudio' : engine ? 'bloodstudio' : 'rbxl';
    const stats = counts(rbxl, verification === 'rbxl');
    if (verification === 'rustudio') {
      const report = await invoke('Rustudio', options.rustudio, ['--stats', dest], staging);
      check(/^\s*[1-9]\d*\s+(?:(?:Local|Module)?Script|Part)\s*$/m.test(report), 'Rustudio did not report script or part statistics.');
    } else if (verification === 'bloodstudio') {
      const report = parse(Buffer.from(await invoke('BloodStudio', engine, ['--classes', dest], staging)));
      check(report?.classes === stats.classes && report?.instances === stats.instances, 'BloodStudio reported inconsistent counts.');
    }
    const hash = digest(rbxl);
    checkDirectories();
    directory(path.join(root, 'build'), outputDir);
    checkSources();
    check(digest(read(staging, 'place.rbxl', placeLimit).data) === hash, 'RBXL changed during verification.');
    check(previous(root) === before, 'Existing copy changed during build.');
    const stamp = output + '.sha256';
    if (inspect(root, stamp)) regular(inspect(root, stamp));
    fs.renameSync(dest, path.join(root, output));
    atomic(root, stamp, hash + '\n', () => { if (inspect(root, stamp)) regular(inspect(root, stamp)); });
    return { path: output, bytes: rbxl.length, ...stats, verification };
  } finally {
    checkDirectories();
    fs.rmSync(staging, { recursive: true, force: true });
  }
}

export class Workspace {
  #rootId;
  #manifest;
  #options;
  #reads = new Map();
  #transpiler;
  #photo;
  #uiEngine;
  #audio;

  constructor(rootDir, options = {}) {
    const dir = path.resolve(rootDir);
    this.#rootId = directory(dir);
    this.root = fs.realpathSync.native(dir);
    this.#manifest = chooseManifest(this.root, options.manifest);
    this.#options = { ...options };
  }

  supportsPhoto() {
    // The portable kit and alternate checkers never auto-load a renderer.
    if (this.#options.engine !== undefined || this.#options.rustudio) return false;
    if (this.#photo) return true;
    try {
      const info = stat(photoEngine);
      regular(info);
      fs.accessSync(photoEngine,fs.constants.X_OK);
      this.#photo = version(info);
      return true;
    } catch { return false; }
  }

  supportsArt() {
    if (this.#options.portable || this.#options.engine === false) return false;
    return Boolean(artBinary(this.#options.art));
  }

  supportsPlaytest() {
    if (this.#options.portable || this.#options.engine === false) return false;
    try {
      executable(hostTool(this.#options.lune, 'LUNE_BIN', 'lune'));
      return true;
    } catch { return false; }
  }

  async supportsUi() {
    if (this.#options.engine === false || this.#options.rustudio) return false;
    if (this.#uiEngine) return true;
    try {
      const bin = executable(this.#options.engine || process.env.BLOODSTUDIO_BIN || defaultEngine);
      const info = stat(bin);
      if (!info?.isFile()) return false;
      const engine = {bin, revision:version(info)};
      const report = await runUi(engine, ['--ui-devices'], '');
      if (!report.includes('phone 390x844') || !report.includes('themes')) return false;
      this.#uiEngine = engine;
      return true;
    } catch { return false; }
  }

  async supportsMesh() {
    if (this.#options.portable || this.#options.engine === false) return false;
    try {
      const mesh = await import('./mesh.mjs');
      return await mesh.probe();
    } catch { return false; }
  }

  async playtest(root) {
    const built = inspect(root, output) ? { path: output } : await build(root, this.#manifest, this.#options);
    const place = path.join(root, output);
    const script = path.join(root, 'Jump.server.luau');
    const args = ['run', playtestScript, place];
    if (fs.existsSync(script)) args.push(script);
    const stdout = await invoke('Lune', hostTool(this.#options.lune, 'LUNE_BIN', 'lune'), args, root);
    let report;
    try { report = JSON.parse(stdout.toString()); }
    catch { throw new WorkspaceError('Lune playtest did not return JSON.'); }
    check(report && report.ok === true, 'Local playtest failed.');
    return { ...built, playtest: report };
  }

  async artTool(root, name, args) {
    const file = key => localFile(root, args[key]);
    switch (name) {
      case 'craft_export':
        return await runArt(['craft', 'export', file('document'), '--out', file('output')], root);
      case 'thumbs_brief':
        return await runArt(['thumbs', 'brief', '--name', args.name || 'Game', '--kind', args.kind || 'thumbnail',
          '--genre', args.genre || '', '--core-loop', args.core_loop || '', '--n', args.n || '4'], root);
      case 'thumbs_generate':
        return await runArt(['thumbs', 'generate', '--name', args.name || 'Game', '--kind', args.kind || 'thumbnail',
          '--genre', args.genre || '', '--core-loop', args.core_loop || '', '--provider', args.provider || '',
          '--out', file('output'), args.live === 'true' ? '--live' : '--dry-run'], root);
      case 'thumbs_critique':
        return await runArt(['thumbs', 'critique', file('analysis'), file('critique')], root);
      case 'thumbs_compare':
        return await runArt(['thumbs', 'compare', '--imp-a', args.imp_a, '--plays-a', args.plays_a,
          '--imp-b', args.imp_b, '--plays-b', args.plays_b, '--days', args.days || '0'], root);
      case 'vfx_gen':
        return await runArt(['vfx', 'gen', '--kind', args.kind || 'burst', '--color', args.color || '#ffb400',
          '--seed', args.seed || '1', '--out', file('output')], root);
      case 'vfx_check':
        return await runArt(['vfx', 'check', file('sheet'), '--mode', args.mode || 'oneshot'], root);
      case 'vfx_presets':
        return await runArt(['vfx', 'presets'], root);
      case 'vfx_chain': {
        const chain = ['vfx', 'chain', '--preset', args.preset, '--out', file('output'), '--seed', args.seed || '1'];
        if (args.color) chain.push('--color', args.color);
        if (args.intensity) chain.push('--intensity', args.intensity);
        return await runArt(chain, root);
      }
      case 'interior_gen':
        return await runArt(['interior', 'gen', '--seed', args.seed || '1', '--rooms', args.rooms || '8', '--out', file('output')], root);
      case 'interior_check':
        return await runArt(['interior', 'check', file('plan')], root);
      default:
        throw new WorkspaceError('Unknown art tool.');
    }
  }

  async supportsTranspile() {
    if (this.#options.engine === false || this.#options.rustudio) return false;
    if (this.#transpiler) return true;
    try {
      const bin = executable(this.#options.engine || process.env.BLOODSTUDIO_BIN || defaultEngine);
      const info = stat(bin);
      if (!info?.isFile()) return false;
      const engine = {bin, revision:version(info)};
      const {luau} = await translate(engine, 'namespace gameplay\npub fn mcpProbe() -> i32 { return 7 }');
      if (!luau.startsWith('local function mcpProbe()\n') || !luau.endsWith('    return 7\nend\n'))
        return false;
      this.#transpiler = engine;
      return true;
    } catch { return false; }
  }

  async supportsAudio() {
    if (this.#options.engine === false || this.#options.rustudio) return false;
    if (this.#audio) return true;
    try {
      const requested = this.#options.audio || process.env.BLOODSTUDIO_AUDIO_BIN || defaultAudio;
      const bin = path.isAbsolute(requested) || /[\\/]/.test(requested) ? path.resolve(requested) : requested;
      const info = stat(bin);
      if (!info?.isFile()) return false;
      const { stdout } = await execute(bin, ['presets'], {
        cwd: path.dirname(bin), windowsHide: true, shell: false, timeout: 5000, maxBuffer: 64 * 1024,
      });
      const report = JSON.parse(stdout);
      if (!Array.isArray(report.sfx) || !report.sfx.includes('jump')) return false;
      this.#audio = { bin, revision: version(info) };
      return true;
    } catch { return false; }
  }

  #index() {
    directory(this.root, this.#rootId);
    if (!inspect(this.root, registry)) return { root: this.#rootId, folders: [] };
    const index = parse(read(this.root, registry).data);
    check(index?.root === this.#rootId && Array.isArray(index.folders), 'Workspace registry does not belong to this project.');
    const seen = new Set();
    for (const entry of index.folders) {
      const key = validId(entry?.id).toLowerCase();
      check(!seen.has(key) && typeof entry.directory === 'string' && entry.directory.length && typeof entry.manifest === 'string',
        'Invalid workspace registry.');
      seen.add(key);
    }
    return index;
  }

  #sibling(id) {
    return path.join(path.dirname(this.root), path.basename(this.root) + '.bloodstudio-' + validId(id));
  }

  async workspaceRoot(id) {
    directory(this.root, this.#rootId);
    if (id === undefined) return this.root;
    return this.#registration(id).folder;
  }

  #registration(id) {
    validId(id);
    const entry = this.#index().folders.find(item => item.id === id && item.manifest === this.#manifest);
    check(entry, 'Unknown workspace. Create it with fork_project first.');
    const folder = this.#sibling(id);
    directory(folder, entry.directory);
    return { entry, folder };
  }

  #fork(id) {
    const dest = this.#sibling(id);
    const index = this.#index();
    check(!index.folders.some(folder => folder.id.toLowerCase() === id.toLowerCase()), 'Workspace already exists.');
    const files = inventory(this.root, this.#manifest, this.root);
    fs.mkdirSync(dest, { mode: 0o700 });
    const owner = directory(dest);
    try {
      const hashes = new Map();
      const verify = snapshot(this.root, dest, files, hashes);
      verify();
      if (this.supportsPhoto()) {
        directory(dest,owner);
        ensureDirectory(dest,'build');
        ensureDirectory(dest,photoDir);
      }
      index.folders.push({ id, directory: owner, manifest: this.#manifest, base: revision(hashes) });
      const encoded = JSON.stringify(index);
      check(Buffer.byteLength(encoded) <= scriptLimit, 'Workspace registry is full.');
      atomic(this.root, registry, encoded, () => {
        directory(dest, owner);
        if (inspect(this.root, registry)) regular(inspect(this.root, registry));
      });
      return { root: dest, id };
    } catch (e) {
      directory(dest, owner);
      fs.rmSync(dest, { force: true, recursive: true });
      throw e;
    }
  }

  // Host-only review. These methods are never reachable via run() or MCP.
  async reviewBase(id) {
    const { entry } = this.#registration(id);
    check(entry.base === undefined || (typeof entry.base === 'string' &&
      /^[a-f0-9]{64}$/.test(entry.base)), 'Invalid workspace base revision.');
    return entry.base ?? null;
  }

  async reviewSnapshot(id) {
    const { folder: root, entry } = id === undefined ? { folder: this.root } : this.#registration(id);
    const checkIdle = () => {
      directory(root, entry?.directory ?? this.#rootId);
      directory(this.root, this.#rootId);
      check(!inspect(root, '.bloodstudio/write.lock') && !inspect(this.root, '.bloodstudio/write.lock'),
        'Workspace busy. Retry when the current operation finishes.');
    };
    checkIdle();
    const { entries } = inventory(root, this.#manifest, this.root);
    const hashes = new Map(), sources = new Map();
    let remaining = 16 * MiB;
    for (const [name, { info, hash }] of entries) {
      if (!name) continue;
      if (info.isDirectory()) { hashes.set(name, null); continue; }
      const source = script.test(name) || draft.test(name);
      const item = read(root, name, source ? Math.min(remaining, scriptLimit) : placeLimit);
      const sum = digest(item.data);
      check(version(item.info) === version(info) && (!hash || sum === hash), 'Source changed during review.');
      hashes.set(name, sum);
      if (!source) continue;
      check(sources.size < 4096, 'Too many scripts and drafts for one review.');
      remaining -= item.data.length;
      const content = decoder.decode(item.data);
      check(!content.includes('\0'), 'Binary source is not supported.');
      sources.set(name, content);
    }
    checkIdle();
    for (const [name, { info }] of entries) {
      const current = inspect(root, name);
      check(current && version(current) === version(info), 'Source changed during review.');
    }
    const other = [...hashes].filter(([name]) => !sources.has(name));
    return { sources, revision: revision(hashes), otherRevision: revision(other) };
  }

  #script(root, name, args) {
    const file = relative(args.path);
    check(script.test(file) && inventory(root, this.#manifest).scripts.includes(file), 'Unknown project script.');
    const { data, info } = read(root, file);
    const content = decoder.decode(data);
    check(!content.includes('\0'), 'Binary source is not supported.');
    const key = path.join(root, file);
    const revision = version(info) + ':' + digest(data);
    if (name === 'read_script') {
      this.#reads.set(key, revision);
      return { path: file, content };
    }

    const { find, replace, expected } = args;
    check(typeof find === 'string' && find.length && typeof replace === 'string'
      && find !== replace && !replace.includes('\0') && Buffer.from(replace).toString() === replace,
      'Supply a non-empty find string and a different UTF-8 replacement.');
    check(expected !== undefined || this.#reads.has(key), 'Call read_script first or supply the complete expected text.');
    check(expected !== undefined ? expected === content : this.#reads.get(key) === revision,
      'Conflict: script changed. Read the script again.');
    const at = content.indexOf(find);
    check(at >= 0 && at === content.lastIndexOf(find), 'The find string must occur exactly once.');
    const next = content.slice(0, at) + replace + content.slice(at + find.length);
    check(Buffer.byteLength(next) <= scriptLimit && Buffer.from(next).toString() === next, 'Invalid or oversized replacement.');
    atomic(root, file, next, () => {
      const current = read(root, file);
      check(version(current.info) === version(info) && current.data.equals(data), 'Conflict: script changed during edit.');
    }, Number(info.mode & 0o777n));
    this.#reads.delete(key);
    return { path: file, changed: true };
  }

  async #audioCall(name, args) {
    const engine = this.#audio;
    check(version(stat(engine.bin)) === engine.revision, 'Audio engine changed.');
    const root = await this.workspaceRoot(args.workspace);
    const runAudio = async (argv) => {
      try {
        const { stdout } = await execute(engine.bin, argv, {
          cwd: root, windowsHide: true, shell: false, timeout: 60000, maxBuffer: 2 * MiB,
        });
        return stdout;
      } catch (error) {
        const detail = (error.stderr || '').toString().trim().split('\n')[0];
        throw new WorkspaceError(detail && detail.startsWith('audio:') ? detail : 'Audio operation failed.');
      }
    };
    const local = (value, label) => {
      const file = relative(value);
      check(!file.startsWith('.') && !file.includes('/.') , 'Unsafe ' + label + '.');
      return file;
    };
    if (name === 'audio_presets') return JSON.parse(await runAudio(['presets']));
    if (name === 'audio_loudness') {
      const src = local(args.path, 'audio path');
      check(inspect(root, src), 'Unknown audio file.');
      return JSON.parse(await runAudio(['loudness', '--in', src]));
    }
    const write = async (argv, out) => {
      const dest = local(out, 'output path');
      const parent = path.posix.dirname(dest);
      if (parent !== '.') ensureDirectory(root, parent);
      const stdout = await runAudio(argv);
      return JSON.parse(stdout);
    };
    if (name === 'audio_sfx') {
      const argv = ['sfx', '--preset', args.preset, '--out', local(args.out, 'output path')];
      if (args.seed) argv.push('--seed', args.seed);
      if (args.format) argv.push('--format', args.format);
      return write(argv, args.out);
    }
    if (name === 'audio_music') {
      const argv = ['music', '--preset', args.preset, '--out', local(args.out, 'output path')];
      if (args.bpm) argv.push('--bpm', args.bpm);
      if (args.bars) argv.push('--bars', args.bars);
      if (args.loop === '1') argv.push('--loop');
      if (args.format) argv.push('--format', args.format);
      return write(argv, args.out);
    }
    if (name === 'audio_edit') {
      const argv = ['edit', '--in', local(args.in, 'input path'), '--out', local(args.out, 'output path')];
      if (args.trim_start) argv.push('--trim-start', args.trim_start);
      if (args.trim_end) argv.push('--trim-end', args.trim_end);
      if (args.fade_in) argv.push('--fade-in', args.fade_in);
      if (args.fade_out) argv.push('--fade-out', args.fade_out);
      if (args.normalize === '1') argv.push('--normalize');
      if (args.pitch) argv.push('--pitch', args.pitch);
      if (args.speed) argv.push('--speed', args.speed);
      if (args.format) argv.push('--format', args.format);
      return write(argv, args.out);
    }
    if (name === 'audio_layer') {
      const inputs = String(args.inputs || '').split(',').map(v => v.trim()).filter(Boolean);
      check(inputs.length >= 2, 'Layer needs at least two input paths.');
      const argv = ['layer', '--out', local(args.out, 'output path')];
      for (const input of inputs) argv.push('--in', local(input, 'input path'));
      if (args.start) argv.push('--start', args.start);
      if (args.gain_db) argv.push('--gain-db', args.gain_db);
      if (args.format) argv.push('--format', args.format);
      return write(argv, args.out);
    }
    if (name === 'audio_export') {
      return write(['export', '--in', local(args.in, 'input path'), '--out', local(args.out, 'output path'),
        '--format', args.format], args.out);
    }
    if (name === 'audio_ai') {
      check(typeof args.prompt === 'string' && args.prompt.length > 0 && args.prompt.length <= 2000, 'Invalid prompt.');
      return write(['ai', '--prompt', args.prompt, '--out', local(args.out, 'output path')], args.out);
    }
    throw new WorkspaceError('Unknown audio tool.');
  }

  async run(name, args = {}) {
    try {
      check(args && typeof args === 'object' && !Array.isArray(args), 'Tool arguments must be an object.');
      if (name === 'transpile_blood') {
        check(this.#transpiler, 'Native Blood translation is unavailable.');
        return await translate(this.#transpiler, args.source);
      }
      if (name === 'ui_devices' || name === 'ui_check' || name === 'ui_preview' || name === 'ui_export') {
        check(this.#uiEngine, 'Native Blood UI tools are unavailable.');
        try {
          if (name === 'ui_devices') {
            return { devices: (await runUi(this.#uiEngine, ['--ui-devices'], '')).toString('utf8') };
          }
          const source = uiSource(args.source);
          if (name === 'ui_check') {
            return { report: (await runUi(this.#uiEngine, ['--ui-check', '-'], source)).toString('utf8') };
          }
          const device = uiDevice(args.device);
          if (name === 'ui_preview') {
            return { svg: (await runUi(this.#uiEngine, ['--ui-preview', '-', ...device], source)).toString('utf8') };
          }
          const format = args.format;
          check(['rbxlx','rbxm','rbxmx','svg','png'].includes(format), 'Unknown UI export format.');
          const flag = format === 'rbxlx' ? '--ui-export' : format === 'rbxm' ? '--ui-rbxm' :
            format === 'rbxmx' ? '--ui-rbxmx' : format === 'svg' ? '--ui-preview' : '--ui-png';
          const output = await runUi(this.#uiEngine, [flag, '-', ...device], source);
          if (format === 'rbxm' || format === 'png') return { format, base64: output.toString('base64') };
          return { format, text: output.toString('utf8') };
        } catch (error) {
          if (error instanceof WorkspaceError) throw error;
          const line = /^ui line (\d{1,6}):/.exec(error.stderr?.toString())?.[1];
          throw new WorkspaceError('UI operation failed' + (line ? ' at line ' + line : '') + '.');
        }
      }
      if (name === 'sculta_eval' || name === 'sculta_import' || name === 'sculta_check' ||
          name === 'sculta_rig' || name === 'sculta_weights' || name === 'sculta_animate' ||
          name === 'blender_status' || name === 'blender_mesh') {
        check(!this.#options.portable && this.#options.engine !== false, 'Mesh tools are unavailable in portable mode.');
        if (name !== 'blender_status' && name !== 'blender_mesh')
          check(await this.supportsMesh(), 'ScultaBlood is not built. Run python3 tools/build_sculta.py.');
        const mesh = await import('./mesh.mjs');
        try { return await mesh.runTool(await this.workspaceRoot(args.workspace), name, args); }
        catch (err) {
          if (err instanceof mesh.MeshError) throw new WorkspaceError(err.message);
          throw err;
        }
      }
      if (name.startsWith('audio_')) {
        check(this.#audio, 'Native Blood audio tools are unavailable.');
        return await this.#audioCall(name, args);
      }
      if (name === 'playtest_place' || name.startsWith('craft_') || name.startsWith('thumbs_') || name.startsWith('vfx_') || name.startsWith('interior_')) {
        const root = await this.workspaceRoot(args.workspace);
        if (name === 'playtest_place') return await locked(root, () => this.playtest(root));
        check(this.supportsArt(), 'bloodstudio-art is unavailable.');
        return await this.artTool(root, name, args);
      }
      if (name === 'list_workspaces' || name === 'fork_project') {
        check(args.workspace === undefined, 'This tool only operates on the main project.');
        if (name === 'fork_project') {
          return await locked(await this.workspaceRoot(), () => this.#fork(args.id));
        }
        const workspaces = [];
        for (const entry of this.#index().folders) {
          if (entry.manifest !== this.#manifest) continue;
          const info = stat(this.#sibling(entry.id));
          // A copy may have been removed manually. Never expose a replacement
          // directory or let a stale registration hide the remaining copies.
          if (info?.isDirectory() && identity(info) === entry.directory) workspaces.push(entry.id);
        }
        return { workspaces: workspaces.sort() };
      }
      if (name === 'render_photo') {
        check(args.workspace !== undefined, 'Photo rendering requires an isolated copy. Use --workspace ID.');
        const {folder,entry} = this.#registration(args.workspace);
        check(this.supportsPhoto(), 'Native photo renderer unavailable. Build bloodstudio-photo first.');
        const validate = () => check(this.#registration(args.workspace).entry.directory === entry.directory,
          'Photo workspace changed.');
        return await locked(folder,()=>renderPhoto(folder,args,this.#photo,validate));
      }
      const root = await this.workspaceRoot(args.workspace);
      switch (name) {
        case 'list_scripts': return { scripts: inventory(root, this.#manifest).scripts };
        case 'read_script': return this.#script(root, name, args);
        case 'edit_script': return await locked(root, () => this.#script(root, name, args));
        case 'build_place': return await locked(root, () => build(root, this.#manifest, this.#options));
        default: throw new WorkspaceError('Unknown workspace tool.');
      }
    } catch (err) {
      if (err instanceof WorkspaceError) throw err;
      if (err.code === 'EEXIST') throw new WorkspaceError('Destination already exists. Nothing was overwritten.');
      throw new WorkspaceError('Workspace operation failed (' + (err.code || 'invalid data') + ').');
    }
  }
}
