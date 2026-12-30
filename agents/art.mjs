// SPDX-License-Identifier: GPL-3.0-only
// Host-selected bloodstudio-art binary. Paths stay inside the chosen workspace.
import fs from 'node:fs';
import path from 'node:path';
import { execFile } from 'node:child_process';
import { promisify } from 'node:util';
import { fileURLToPath } from 'node:url';

const execute = promisify(execFile);
const win = process.platform === 'win32';
const defaultArt = fileURLToPath(new URL('../build/bloodstudio-art' + (win ? '.exe' : ''), import.meta.url));

export function artBinary(requested) {
  const candidate = requested || process.env.BLOODSTUDIO_ART || defaultArt;
  try {
    if (fs.statSync(candidate).isFile()) return candidate;
  } catch { /* Missing optional art tools. */ }
  return '';
}

export async function runArt(args, cwd) {
  const bin = artBinary();
  if (!bin) throw new Error('bloodstudio-art is missing. Run make art.');
  try {
    const { stdout } = await execute(bin, args, {
      cwd, shell: false, windowsHide: true, timeout: 180000, maxBuffer: 8 * 1024 * 1024,
      env: process.env,
    });
    const text = stdout.toString('utf8').trim();
    try { return JSON.parse(text); }
    catch { return { ok: true, output: text }; }
  } catch (error) {
    const detail = (error.stderr || error.stdout || error.message || 'art tool failed').toString().trim();
    throw new Error(detail.split('\n').pop() || 'art tool failed');
  }
}

export function localFile(root, name) {
  if (typeof name !== 'string' || !name || name.includes('\0') || path.isAbsolute(name) || name.split(/[\\/]/).includes('..'))
    throw new Error('Use a workspace-relative path.');
  return path.join(root, name);
}
