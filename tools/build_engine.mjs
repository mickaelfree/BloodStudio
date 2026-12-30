#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-only
// Node equivalent of "make studio". The native Blood toolchain must be installed.
import { spawnSync } from 'node:child_process';
import { mkdirSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../', import.meta.url));
const suffix = process.platform === 'win32' ? '.exe' : '';
const compiler = process.env.BLOOD_BIN || 'blood' + suffix;
const output = join(root, 'build', 'bloodstudio' + suffix);
mkdirSync(join(root, 'build'), { recursive: true });

const result = spawnSync(compiler, ['build', '--release', 'bloodstudio.main', '--opt', '3', '-o', output], {
  cwd: join(root, 'studio'), shell: false, windowsHide: true, stdio: 'inherit',
});
if (result.error) {
  console.error('Cannot start Blood. Check PATH or set BLOOD_BIN to the compiler executable.', result.error.message);
  process.exitCode = 1;
} else if (result.status !== 0) {
  process.exitCode = result.status ?? 1;
} else {
  console.log('Built ' + output);
}
