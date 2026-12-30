// SPDX-License-Identifier: GPL-3.0-only
// A session-scoped, loopback-only browser interface. No static directory mount.
import { createServer } from 'node:http';
import { randomBytes, timingSafeEqual } from 'node:crypto';
import { readFile, lstat, realpath } from 'node:fs/promises';
import { basename, dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const assets = new Map([
  ['/', ['index.html', 'text/html; charset=utf-8']],
  ['/interface.css', ['interface.css', 'text/css; charset=utf-8']],
  ['/interface.js', ['interface.js', 'text/javascript; charset=utf-8']],
  ['/bloodstudio.png', ['../docs/media/bloodstudio.png', 'image/png']],
]);
const identifier = /^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$/;
const maxScript = 2 * 1024 * 1024;
const maxBody = 12 * maxScript + 8192; // Two strings, possibly escaped as JSON.
const policy = [
  "default-src 'none'", "script-src 'self'", "style-src 'self'", "img-src 'self'",
  "connect-src 'self'", "base-uri 'none'", "frame-ancestors 'none'", "form-action 'none'",
].join('; ');

class ClientError extends Error {
  constructor(code, message) { super(message); this.code = code; }
}
const reject = (message = 'Invalid request.') => { throw new ClientError(400, message); };
const object = value => value !== null && typeof value === 'object' && !Array.isArray(value);
const only = (obj, allowed) => object(obj) && Object.keys(obj).every(k => allowed.includes(k));
const validId = id => typeof id === 'string' && identifier.test(id);
const validPath = p => typeof p === 'string' && /\.lua(u)?$/i.test(p) &&
  !/[\x00-\x1f\\:]/.test(p) && p.split('/').every(s => s && s !== '.' && s !== '..');

function authorize(header, token) {
  if (typeof header !== 'string') return false;
  const have = Buffer.from(header), want = Buffer.from('Bearer ' + token);
  return have.length === want.length && timingSafeEqual(have, want);
}

async function body(req) {
  const size = Number(req.headers['content-length'] || 0);
  if (!Number.isSafeInteger(size) || size < 0 || size > maxBody)
    throw new ClientError(413, 'Request too large.');
  const chunks = [];
  let length = 0;
  for await (const chunk of req) {
    length += chunk.length;
    if (length > maxBody) throw new ClientError(413, 'Request too large.');
    chunks.push(chunk);
  }
  try {
    return JSON.parse(new TextDecoder('utf-8', { fatal: true }).decode(Buffer.concat(chunks)));
  } catch { reject('Expected UTF-8 JSON.'); }
}

// Only observe metadata for scripts already enumerated by the workspace and the
// known build artifact. Do not follow symlinks or read source for activity.
async function stamp(root, relative) {
  const file = resolve(root, relative);
  try {
    if (await realpath(dirname(file)) !== dirname(file)) return null;
    const info = await lstat(file);
    return info.isFile() ? { time: info.mtimeMs, size: info.size } : null;
  } catch { return null; }
}

function session(ws, entry, client) {
  const events = [], previous = new Map();
  const project = basename(ws.root) || 'Rojo project';
  let sequence = 0;
  function log(id, action, detail, source = 'Editor') {
    events.unshift({ n: ++sequence, time: Date.now(), id, action, detail, source });
    events.length = Math.min(60, events.length);
  }
  async function scripts(args) {
    const { scripts } = await ws.run('list_scripts', args);
    return scripts.filter(validPath);
  }
  async function describe(id) {
    const args = id ? { workspace: id } : {};
    const root = id && ws.workspaceRoot ? await ws.workspaceRoot(id) : !id ? ws.root : null;
    const files = await scripts(args);
    const entries = new Map(), old = previous.get(id);
    let latest = null;
    if (root) {
      const paths = [...files, 'build/BloodStudio.rbxl'];
      for (let first = 0; first < paths.length; first += 12) {
        const batch = paths.slice(first, first + 12);
        const info = await Promise.all(batch.map(p => stamp(root, p)));
        for (const [k, item] of info.entries()) {
          if (!item) continue;
          const path = batch[k];
          entries.set(path, item);
          if (!latest || item.time > latest.time) latest = { path, ...item };
        }
      }
    }
    const changed = [];
    if (old) {
      for (const [path, meta] of entries) {
        const prev = old.get(path);
        if (!prev || prev.time !== meta.time || prev.size !== meta.size)
          changed.push(path);
      }
      for (const path of old.keys()) if (!entries.has(path)) changed.push(path);
    }
    if (changed.length)
      log(id, 'Disk changes', changed.slice(0, 3).join(', ') +
        (changed.length > 3 ? ' +' + (changed.length - 3) : ''), 'Disk');
    previous.set(id, entries);
    return { id, root, files, latest };
  }

  async function state() {
    const { workspaces } = await ws.run('list_workspaces', {});
    const copies = [await describe('')];
    for (const id of workspaces.filter(validId)) {
      try { copies.push(await describe(id)); }
      catch { copies.push({ id, files: [], unavailable: true }); }
    }
    return { project, root: ws.root, entry, client, copies, events };
  }

  return async request => {
    if (!only(request, ['name', 'args']) || typeof request.name !== 'string') reject();
    const { name, args = {} } = request;
    if (name === 'state' && only(args, [])) return state();
    if (name === 'fork_project' && only(args, ['id']) && validId(args.id)) {
      const result = await ws.run(name, { id: args.id });
      log(result.id, 'Created copy', 'From the main project');
      return { id: result.id, root: result.root };
    }
    if (!object(args) || (args.workspace !== undefined && !validId(args.workspace))) reject();
    const id = args.workspace || '';
    const target = id ? { workspace: id } : {};
    if (name === 'build_place' && only(args, ['workspace'])) {
      const result = await ws.run(name, target);
      previous.delete(id);
      log(id, 'Built place', result.path);
      return result;
    }
    const reading = name === 'read_script', writing = name === 'edit_script';
    if (!(reading || writing) || !only(args, writing
      ? ['workspace', 'path', 'expected', 'content'] : ['workspace', 'path'])) reject();
    if (!validPath(args.path) || !(await scripts(target)).includes(args.path))
      reject('Choose a listed Luau script.');
    const file = { ...target, path: args.path };
    if (reading) return ws.run('read_script', file);
    if (typeof args.expected !== 'string' || typeof args.content !== 'string' ||
      Buffer.byteLength(args.expected) > maxScript || Buffer.byteLength(args.content) > maxScript)
      reject('A script must be at most 2 MiB.');
    if (!args.expected) reject('The unique replacement tool cannot modify an empty file.');
    const result = await ws.run('edit_script', {
      ...file, find: args.expected, replace: args.content, expected: args.expected,
    });
    previous.delete(id);
    log(id, 'Saved script', args.path);
    return result;
  };
}

// Exported separately so tests can use in-memory requests without binding a socket.
export function createHandler(ws, { origin, token, entry, client }) {
  const host = new URL(origin).host;
  const execute = session(ws, entry, client);
  let queue = Promise.resolve();
  return async (req, res) => {
    const send = (status, data, mime = 'application/json; charset=utf-8') => {
      res.writeHead(status, {
        'Content-Type': mime,
        'Cache-Control': 'no-store',
        'Content-Security-Policy': policy,
        'Referrer-Policy': 'no-referrer',
        'X-Frame-Options': 'DENY',
        'X-Content-Type-Options': 'nosniff',
        'Cross-Origin-Resource-Policy': 'same-origin',
        'Cross-Origin-Opener-Policy': 'same-origin',
        'Permissions-Policy': 'camera=(), microphone=(), geolocation=()',
      });
      res.end(Buffer.isBuffer(data) ? data : JSON.stringify(data));
    };
    const error = (code, message) => send(code, { ok: false, error: message });
    const h = req.headers;
    const duplicate = ['host', 'origin', 'authorization', 'content-type']
      .some(k => (req.headersDistinct?.[k]?.length || 0) > 1);
    if (duplicate || h.host !== host || (h.origin !== undefined && h.origin !== origin))
      return error(403, 'Origin denied.');
    if (req.method === 'GET' && assets.has(req.url)) {
      const [path, mime] = assets.get(req.url);
      try { return send(200, await readFile(new URL(path, import.meta.url)), mime); }
      catch { return error(404, 'Asset unavailable.'); }
    }
    if (req.url !== '/api' || req.method !== 'POST') return error(404, 'Not found.');
    if (h.origin !== origin || (h['sec-fetch-site'] && h['sec-fetch-site'] !== 'same-origin') ||
        !authorize(h.authorization, token)) return error(403, 'Open the full URL from the terminal.');
    if (!/^application\/json(?:\s*;\s*charset=utf-8)?$/i.test(h['content-type'] || ''))
      return error(415, 'Expected application/json.');
    try {
      const message = await body(req);
      // Serialize local mutations and scans so a save cannot race an editor build.
      const op = queue.then(() => execute(message));
      queue = op.catch(() => {});
      return send(200, { ok: true, result: await op });
    } catch (e) {
      return error(e instanceof ClientError ? e.code : 409,
        String(e?.message || 'Operation failed.').slice(0, 1200));
    }
  };
}

export async function serve(ws, options = {}) {
  const client = options.client;
  const token = randomBytes(32).toString('base64url');
  const entry = options.entry || fileURLToPath(new URL('./bloodstudio.mjs', import.meta.url));
  let handler;
  const server = createServer({ requestTimeout: 20000, headersTimeout: 10000 },
    (req, res) => handler(req, res));
  await new Promise((ok, fail) => {
    server.once('error', fail);
    server.listen(0, '127.0.0.1', () => {
      server.off('error', fail);
      const origin = 'http://127.0.0.1:' + server.address().port;
      handler = createHandler(ws, { origin, token, entry, client });
      ok();
    });
  });
  return { url: 'http://127.0.0.1:' + server.address().port + '/#' + token, server };
}
