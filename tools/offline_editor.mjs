// SPDX-License-Identifier: GPL-3.0-only
// Generate the double-click edition from the public editor and Jump Lab.
// Usage from the repository root: node tools/offline_editor.mjs
import { createHash } from 'node:crypto';
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { Script } from 'node:vm';

const url = name => new URL('../' + name, import.meta.url);
const read = name => readFileSync(url(name), 'utf8').replace(/\r\n?/g, '\n');
const manifest = JSON.parse(read('examples/JumpLab/JumpLab.project.json'));
const names = ['Jump.server.luau', 'TrailGuide.client.luau', 'Victory.server.luau'];
const scripts = Object.fromEntries(names.map(name => [name, read('examples/JumpLab/' + name)]));
const logo = readFileSync(url('docs/media/bloodstudio.png')).toString('base64');
const xml = read('agents/export-xml.js');

// The following functions run inside the generated HTML, without Node or HTTP.
function browserStore(seed) {
  const key = 'bloodstudio.jump-lab.v1';
  const names = Object.keys(seed.scripts);
  const validId = id => typeof id === 'string' && /^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$/.test(id);
  const projects = [{ id: '', scripts: { ...seed.scripts }, modified: 0 }];
  let state = { projects, events: [], active: '', selected: names[0] };
  let disk = null, persistent = true, volatileChanges = false;

  function status() {
    $('connection').classList.toggle('live', persistent);
    $('connection').lastElementChild.textContent = persistent ? 'Offline • Browser storage' : 'Offline • Memory only';
    $('storage').textContent = persistent ?
      'Saved in this browser. Download your files before clearing browser data or moving this page.' :
      'Memory only. Download your work before closing or reloading this page.';
    $('storage').classList.toggle('error', !persistent);
  }
  function load() {
    if (!persistent) return;
    try {
      const raw = localStorage.getItem(key);
      if (disk === raw) return;
      if (!raw) throw new Error('Storage cleared');
      const value = JSON.parse(raw);
      const ids = new Set();
      if (!Array.isArray(value.projects) || value.projects[0]?.id !== '' ||
        !Array.isArray(value.events) || !value.events.every(e => e && typeof e.detail === 'string'))
        throw new Error('Invalid workspace data');
      for (const [i, p] of value.projects.entries()) {
        if ((i && !validId(p.id)) || ids.has(p.id.toLowerCase()) ||
          !names.every(name => typeof p.scripts[name] === 'string')) throw new Error('Invalid scripts');
        ids.add(p.id.toLowerCase());
      }
      state = value;
      disk = raw;
    } catch {
      persistent = false;
      status();
    }
  }
  function persist() {
    if (persistent) {
      try {
        const raw = JSON.stringify(state);
        localStorage.setItem(key, raw);
        disk = raw;
      } catch {
        persistent = false;
      }
    }
    if (!persistent) volatileChanges = true;
    status();
  }
  function project(id) {
    const p = state.projects.find(p => p.id === id);
    if (!p) throw new Error('This copy is unavailable.');
    return p;
  }
  function activity(id, action, detail) {
    const n = (state.events[0]?.n || 0) + 1;
    state.events.unshift({ n, time: Date.now(), id, action, detail, source: 'Browser' });
    state.events.length = Math.min(60, state.events.length);
  }
  function download(name, content, type) {
    const blob = new Blob([content], { type });
    const link = document.createElement('a');
    link.href = URL.createObjectURL(blob);
    link.download = name;
    document.body.append(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(link.href), 30000);
    return blob.size;
  }
  try {
    localStorage.setItem(key + '.probe', '1');
    localStorage.removeItem(key + '.probe');
  } catch {
    persistent = false;
  }
  status();
  load();

  async function request(name, args = {}) {
    load();
    const id = args.workspace || '';
    if (name === 'state') {
      return {
        project: 'JumpLab', events: [...state.events], active: state.active, selected: state.selected,
        copies: state.projects.map(p => ({
          id: p.id, root: p.id || 'Main project', files: names,
          latest: p.modified ? { time: p.modified } : null,
        })),
      };
    }
    if (name === 'fork_project') {
      const id = args.id;
      if (!validId(id)) throw new Error('Use 1–48 letters, digits, hyphens or underscores.');
      if (state.projects.some(p => p.id.toLowerCase() === id.toLowerCase()))
        throw new Error('That copy already exists. Choose a different name.');
      state.projects.push({ id, scripts: { ...project('').scripts }, modified: Date.now() });
      state.active = id;
      activity(id, 'Created copy', 'From saved main scripts');
      persist();
      return { id };
    }
    const p = project(id);
    if (name === 'export_xml') {
      const filename = 'JumpLab' + (id ? '-' + id : '') + '.rbxlx';
      const text = window.jumpLabXML(seed.manifest, { ...p.scripts });
      const bytes = download(filename, text, 'application/xml;charset=utf-8');
      activity(id, 'Generated RBXLX', filename);
      state.active = id;
      persist();
      return { path: filename, bytes };
    }
    if (!names.includes(args.path)) throw new Error('Select a Jump Lab script.');
    const content = p.scripts[args.path];
    if (name === 'read_script') return { path: args.path, content };
    if (name === 'edit_script') {
      if (args.expected !== content) throw new Error('Another tab changed this script. Copy your edits before reloading.');
      p.scripts[args.path] = args.content;
      p.modified = Date.now();
      state.active = id;
      state.selected = args.path;
      activity(id, 'Saved script', args.path);
      persist();
      return { changed: true };
    }
    if (name === 'export_script') {
      download(args.path, args.content, 'text/plain;charset=utf-8');
      activity(id, 'Generated Luau file', args.path);
      persist();
      return {};
    }
    throw new Error('This operation requires the Agents kit.');
  }
  return {
    request, stored: () => persistent, atRisk: () => volatileChanges,
    changed: (id, name, text) => project(id).scripts[name] !== text,
  };
}

function buildReport() {
  const report = builds.get(workspace);
  $('buildState').textContent = report ? 'Last export' : '';
  const intro = el('p', 'Export a Roblox XML place with the three Jump Lab scripts. Open it in Roblox Studio to playtest.');
  if (!report) return $('result').replaceChildren(intro);
  $('result').replaceChildren(
    el('strong', report.path),
    el('p', report.bytes.toLocaleString() + ' bytes · ' + localTime(report.time)),
    el('small', 'XML generated locally. Test it in Studio.'),
  );
}

async function build() {
  if (!model || !copy()) return;
  if (dirty() && !confirm('Save this script and export all three scripts in one RBXLX file?')) return;
  await perform(async () => {
    await refresh();
    if (stale) throw new Error('Another tab changed this script. Download your edits, then reload before exporting.');
    await save();
    const result = await request('export_xml', scope(workspace));
    builds.set(workspace, { ...result, time: Date.now() });
    buildReport();
    await refresh();
  });
}

function setup() {
  if (!model) return;
  $('command').textContent = 'node agents/bloodstudio.mjs fork jump\nnode agents/bloodstudio.mjs config --workspace jump';
  $('assignment').textContent = 'Read Jump.server.luau and change JUMP_HEIGHT from 8 to 16. Build the copy and report the output path.';
  $('copied').textContent = '';
  $('connectionInfo').showModal();
}

// Fail loudly if the shared UI changes rather than silently shipping a remote
// call or wiring a local action to the wrong button.
function splice(source, from, to, replacement) {
  const a = source.indexOf(from), b = source.indexOf(to, a + from.length);
  if (a < 0 || b < 0) throw new Error('Missing template boundary: ' + from + ' … ' + to);
  return source.slice(0, a) + replacement + '\n' + source.slice(b);
}
function change(source, from, to) {
  if (!source.includes(from)) throw new Error('Missing template text: ' + from);
  return source.replace(from, () => to);
}

const json = JSON.stringify({ manifest, scripts }).replaceAll('<', '\\u003c');
let js = read('agents/interface.js');
js = splice(js, 'const token =', 'let model,', 'const offline = (' + browserStore + ')(' + json + ');');
js = splice(js, 'const storagePath =', 'const icon =', '');
js = splice(js, 'function online(', 'function controls()', 'const request = offline.request;');
js = splice(js, 'function buildReport()', 'async function refresh()', String(buildReport));
js = splice(js, 'async function build()', 'function syncScroll()', String(build));
js = splice(js, 'function setup()', "$('newCopy').addEventListener", String(setup));
js = splice(js, "  $('folder').textContent", 'function activity()', '}');
js = splice(js, "$('folder').onclick", "for (const btn of document.querySelectorAll('[data-copy]'))", `
$('download').onclick = () => perform(async () => {
  if (!file) return;
  await request('export_script', { ...scope(workspace), path: file, content: source.value });
  await refresh();
});`);
js = change(js, "if (btn === $('folder')) notice('Workspace path copied.');\n    else if", 'if');
js = change(js, "source.readOnly = waiting || !file || !original;", "source.readOnly = waiting || !file;\n  $('download').disabled = waiting || !file;");
js = splice(js, "  $('saveState').textContent", "  $('saveState').classList", `
  $('saveState').textContent = stale ? 'Changed in another tab • Reload before saving'
    : !file ? 'No file open' : dirty() ? 'Unsaved changes'
    : offline.stored() ? 'Saved in this browser' : 'Memory only • Download before closing';`);
js = splice(js, '  const changed = fresh.events.some', '  const old = model;',
  '  stale = Boolean(file && offline.changed(workspace, file, original));');
js = change(js, 'stale = false, readAfter = 0;', 'stale = false;');
js = change(js, '  readAfter = activityIndex || 0;\n', '');
js = change(js, "if (dirty()) { e.preventDefault()", "if (dirty() || offline.atRisk()) { e.preventDefault()");
js = change(js, "await openScript('', model.copies[0].files[0]);", `
  const current = model.copies.find(c => c.id === model.active) || model.copies[0];
  await openScript(current.id, current.files.includes(model.selected) ? model.selected : current.files[0]);`);
js = change(js, 'Saves, builds and file changes observed during this session appear here.',
  'Your saves, copies and exports appear here.');
js = change(js, "document.title = $('project').textContent + ' • BloodStudio';", "document.title = 'Jump Lab • BloodStudio Offline';");
js = change(js, 'Another process changed this file.', 'Another tab changed this file.');

const standalone = `'use strict';\n(() => {\n${xml}\n})();\n(() => {\n${js}\n})();`
  .replace(/\r\n?/g, '\n').replace(/^[ \t]+$/gm, '').replace(/<\/script/gi, '<\\/script');
new Script(standalone, { filename: 'BloodStudio.html' });
if (/\bfetch\(|sessionStorage|build_place|navigator\.sendBeacon/.test(standalone)) {
  throw new Error('Unexpected online operation in offline code');
}
const css = read('agents/interface.css') + `
#storage{font-size:12px;margin:6px 0 0}
#storage.error{color:var(--coral)}
#connection{display:flex}
#download{color:var(--mint)}
#connectionInfo a{color:var(--mint)}
@media(max-width:980px){#connection{display:none}}
@media(max-width:650px){.pathwrap{display:block;grid-column:1/-1;padding:7px 12px}.pathwrap strong{display:none}.navigation{height:310px;grid-template-rows:245px auto}#storage{margin:0}#download{font-size:12px;padding:7px}.editorTop{gap:4px}#setup{font-size:12px}}
`;
const hash = text => createHash('sha256').update(text).digest('base64');
const csp = "default-src 'none'; script-src 'sha256-" + hash(standalone) +
  "'; style-src 'sha256-" + hash(css) + "'; img-src data:; connect-src 'none'; form-action 'none'; base-uri 'none'";
let html = read('agents/index.html');
html = change(html, '<!doctype html>', '<!doctype html>\n<!-- SPDX-License-Identifier: GPL-3.0-only. Source and license: https://github.com/mickaelfree/BloodStudio -->');
html = splice(html, '  <title>', '</head>', `  <title>Jump Lab • BloodStudio Offline</title>
  <meta http-equiv="Content-Security-Policy" content="${csp}">
  <meta name="referrer" content="no-referrer">
  <link rel="icon" href="data:,">
  <style>${css}</style>`);
html = change(html, 'src="/bloodstudio.png"', 'src="data:image/png;base64,' + logo + '"');
for (const [from, to] of [
  ['Connecting', 'Offline'],
  ['Build place', 'Export RBXLX'],
  ['Build output', 'Offline editor'],
  ['Build this workspace with Rojo to create a local Roblox place.', 'Generate an XML place locally.'],
  ['Save, build and test', 'Save, export and test'],
  ['New agent copy', 'New copy'],
  ['Create agent copy', 'Create a project copy'],
  ['Copy the main Rojo project into a separate folder. Changes stay there until you review them. Creating a folder does not start an AI agent.',
    'Creates a snapshot of the saved main scripts in this browser. The copy is independent of every other workspace.'],
  ['Give it a separate project copy. Connect your own client through MCP.',
    'This offline file runs no agents. Use the separate Agents kit to connect your client.'],
  ['Reload from disk', 'Reload the saved version'],
  ['<button id="save"', '<button id="download" data-op disabled title="Download the current script">↓ Luau</button>\n        <button id="save"'],
]) html = change(html, from, to);
html = splice(html, '      <div class="pathwrap">', '    </aside>',
  '      <div class="pathwrap"><strong>Offline · Jump Lab</strong><p id="storage" role="status"></p></div>');
html = splice(html, '    <p>The editor runs locally.', '    <span id="copied"', `
    <p>This HTML file works entirely in the browser. It cannot run Rojo or start an agent. The separate Agents kit connects your own MCP client to files on disk.</p>
    <p>1. <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Agents.zip" rel="noopener noreferrer" target="_blank">Download the Agents kit</a> and extract it. Install Node.js 24+ and Rojo 7. Open a terminal in the extracted folder.</p>
    <p>2. To carry over edits, download each changed Luau script and put it in <code>examples/JumpLab</code> in a fresh copy of the kit. Browser workspaces do not sync with the kit.</p>
    <div class="heading"><strong>3. Create a copy and print its MCP settings</strong><button class="link" data-copy="command">Copy commands</button></div>
    <pre id="command"></pre>
    <p>4. Add the generated JSON to your MCP client. The tools will operate on the new <code>jump</code> copy. See the <a href="https://github.com/mickaelfree/BloodStudio/blob/main/docs/AGENTS.md" rel="noopener noreferrer" target="_blank">setup guide</a> for custom projects.</p>
    <div class="heading"><strong>Example task</strong><button class="link" data-copy="assignment">Copy task</button></div>
    <pre id="assignment"></pre>`);
html = change(html, '</body>', '<script>' + standalone + '</script>\n</body>');
mkdirSync(url('downloads/'), { recursive: true });
writeFileSync(url('downloads/BloodStudio.html'), html);
console.log('Generated downloads/BloodStudio.html (' + Buffer.byteLength(html) + ' bytes).');
