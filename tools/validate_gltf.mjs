#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-only
// Validate a GLB with the Khronos glTF Validator when the package is available.
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { createRequire } from 'node:module';

const file = process.argv[2];
if (!file) {
  console.error('Usage: node tools/validate_gltf.mjs FILE.glb');
  process.exit(2);
}

async function loadValidator() {
  const require = createRequire(import.meta.url);
  const candidates = [
    process.env.GLTF_VALIDATOR,
    path.resolve('node_modules/gltf-validator/module.mjs'),
    path.resolve('build/gltf-validator/node_modules/gltf-validator/module.mjs'),
    '/tmp/gltf-validator/node_modules/gltf-validator/module.mjs'
  ].filter(Boolean);
  for (const candidate of candidates) {
    if (candidate.endsWith('.mjs') && fs.existsSync(candidate))
      return import(pathToFileURL(candidate).href);
    try { return require(candidate); } catch { /* Try the next location. */ }
  }
  try { return await import('gltf-validator'); } catch { /* Missing package. */ }
  return undefined;
}

const validator = await loadValidator();
if (!validator?.validateBytes) {
  console.log(JSON.stringify({ ok: false, skipped: true, reason: 'gltf-validator not installed' }));
  process.exit(0);
}
const bytes = fs.readFileSync(file);
const report = await validator.validateBytes(new Uint8Array(bytes), { uri: file, maxIssues: 50 });
const ok = report.issues.numErrors === 0;
console.log(JSON.stringify({
  ok,
  errors: report.issues.numErrors,
  warnings: report.issues.numWarnings,
  infos: report.issues.numInfos,
  messages: report.issues.messages.slice(0, 20)
}));
process.exit(ok ? 0 : 1);
