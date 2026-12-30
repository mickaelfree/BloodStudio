// SPDX-License-Identifier: GPL-3.0-only
const $ = id => document.getElementById(id);
const source = $('source');
const token = location.hash.slice(1) || sessionStorage.getItem('bloodstudio') || '';
if (location.hash) {
  history.replaceState(null, '', location.pathname);
  sessionStorage.setItem('bloodstudio', token);
}

let model, workspace = '', file = '', original = '', busy = false, polling = false;
let activityIndex = 0, stale = false, readAfter = 0;
const builds = new Map();
const localTime = value => new Date(value).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', second: '2-digit' });
const normalized = text => text.replace(/\r\n?/g, '\n');
const dirty = () => file && normalized(original) !== source.value;
const copy = () => model?.copies.find(c => c.id === workspace);
const title = id => id || 'Main project';
const scope = id => id ? { workspace: id } : {};
const storagePath = path => (copy()?.root || '') + (model.root.includes('\\') ? '\\' : '/') + path;
const icon = id => {
  const shape = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  const use = document.createElementNS(shape.namespaceURI, 'use');
  use.setAttribute('href', '#i-' + id);
  shape.append(use);
  return shape;
};
function el(tag, text = '', cls = '') {
  const node = document.createElement(tag);
  node.textContent = text;
  if (cls) node.className = cls;
  return node;
}
function notice(message = '') {
  $('noticeText').textContent = message;
  $('notice').hidden = !message;
}
function online(value) {
  $('connection').classList.toggle('live', value);
  $('connection').lastElementChild.textContent = value ? 'Local session' : 'Disconnected';
}
async function request(name, args = {}) {
  let response;
  try {
    response = await fetch('/api', {
      method: 'POST', credentials: 'omit', cache: 'no-store', redirect: 'error',
      headers: { Authorization: 'Bearer ' + token, 'Content-Type': 'application/json' },
      body: JSON.stringify({ name, args }),
    });
  } catch {
    online(false);
    throw new Error('Cannot reach BloodStudio. Keep the local server running and try again.');
  }
  online(response.status !== 403);
  const data = await response.json();
  if (!data.ok) throw new Error(data.error);
  return data.result;
}
function controls() {
  const waiting = busy || !model;
  for (const btn of document.querySelectorAll('[data-op]')) btn.disabled = waiting;
  $('setup').disabled = $('connect').disabled = waiting;
  $('reload').disabled = waiting || !file;
  $('save').disabled = waiting || !dirty() || stale;
  $('build').disabled = waiting || !copy() || copy()?.unavailable;
  source.readOnly = waiting || !file || !original;
  $('saveState').textContent = stale ? 'Changed on disk • Reload before saving'
    : !file ? 'No file open' : !original ? 'Empty file • Read only'
    : dirty() ? 'Unsaved changes' : 'Saved on disk';
  $('saveState').classList.toggle('dirty', Boolean(dirty() || stale));
  $('filename').textContent = file || 'Choose a script';
  $('context').textContent = title(workspace);
  $('blank').hidden = Boolean(file);
  $('jump').hidden = !copy()?.files.includes('Jump.server.luau') || model?.project !== 'JumpLab';
}
async function perform(action, error = notice) {
  if (busy) return;
  busy = true;
  controls();
  notice();
  try { await action(); }
  catch (e) { error(e.message); }
  finally { busy = false; controls(); }
}

function fileList() {
  const query = $('filter').value.toLowerCase();
  const names = (copy()?.files || []).filter(p => p.toLowerCase().includes(query));
  const buttons = names.map(path => {
    const row = el('button');
    row.append(icon('file'), el('span', path, 'ellipsis'));
    row.title = path;
    row.setAttribute('aria-current', String(file === path));
    row.onclick = () => {
      if (path !== file && discard()) perform(() => openScript(workspace, path));
    };
    return row;
  });
  const panel = $('files');
  const scroll = panel.scrollTop;
  panel.replaceChildren(...(buttons.length ? buttons : [el('p', 'No matching scripts.')]));
  panel.scrollTop = scroll;
  $('scriptCount').textContent = copy()?.files.length || 0;
}
function workspaceList() {
  const items = model.copies.map(c => {
    const row = el('button');
    const info = el('span', '', 'grow');
    const latest = c.latest ? 'Modified ' + new Date(c.latest.time).toLocaleString([], {
      month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit',
    }) : c.files.length + ' scripts';
    info.append(el('span', title(c.id), 'ellipsis'), el('small', c.unavailable ? 'Unavailable' : latest));
    row.append(icon(c.id ? 'branch' : 'file'), info);
    row.title = c.root || c.id;
    row.disabled = !!c.unavailable;
    row.setAttribute('aria-current', String(c.id === workspace));
    row.onclick = () => {
      if (c.id !== workspace && discard()) perform(() => openScript(c.id, c.files.includes(file) ? file : c.files[0]));
    };
    return row;
  });
  const place = $('copies');
  const scroll = place.scrollTop;
  place.replaceChildren(...items);
  place.scrollTop = scroll;
  $('copyCount').textContent = items.length;
  $('folder').textContent = copy()?.root || 'Unavailable';
}
function activity() {
  const panel = $('events');
  const filtered = model.events.filter(event => $('scope').value === 'all' || event.id === workspace);
  const items = filtered.map(event => {
    const row = el('div', '', 'event');
    const when = el('time', title(event.id) + ' • ' + localTime(event.time));
    row.append(el('strong', event.action), el('span', event.detail), when);
    return row;
  });
  if (!items.length) {
    items.push(el('p', 'Saves, builds and file changes observed during this session appear here.'));
  }
  const scroll = panel.scrollTop;
  panel.replaceChildren(...items);
  panel.scrollTop = scroll;
}
function buildReport() {
  const report = builds.get(workspace);
  const result = $('result');
  $('buildState').textContent = report ? 'Last build' : '';
  if (!report) {
    result.replaceChildren(el('p', 'Build this workspace with Rojo to create a local Roblox place.'));
    return;
  }
  const full = storagePath(report.path);
  const copyButton = el('button', 'Copy output path', 'link');
  copyButton.onclick = () => copyText(full, copyButton);
  result.replaceChildren(
    el('strong', report.path),
    el('p', report.instances + ' instances · ' + report.classes + ' classes'),
    el('p', report.bytes.toLocaleString() + ' bytes · ' + localTime(report.time)),
    el('small', 'Checked with ' + ({ bloodstudio: 'BloodStudio', rbxl: 'RBXL reader', rustudio: 'Rustudio' }[report.verification] || report.verification)),
    copyButton,
  );
}
async function refresh() {
  const fresh = await request('state');
  // A passive refresh never replaces a buffer or changes the active workspace.
  const changed = fresh.events.some(e => e.n > readAfter && e.id === workspace &&
    e.source === 'Disk' && e.detail.split(', ').includes(file));
  if (file && changed) stale = true;
  const old = model;
  model = fresh;
  $('project').textContent = model.project === 'JumpLab' ? 'Jump Lab' : model.project;
  document.title = $('project').textContent + ' • BloodStudio';
  if (!old || JSON.stringify(old.copies) !== JSON.stringify(fresh.copies)) {
    workspaceList();
    fileList();
  }
  if (!old || activityIndex !== fresh.events[0]?.n) activity();
  activityIndex = fresh.events[0]?.n;
  controls();
}
function discard() {
  return !dirty() || confirm('Discard unsaved changes in ' + file + '?');
}
async function openScript(id, path) {
  const text = path ? (await request('read_script', { ...scope(id), path })).content : '';
  original = text;
  stale = false;
  readAfter = activityIndex || 0;
  file = path || '';
  workspace = id;
  source.value = normalized(text);
  source.setSelectionRange(0, 0);
  source.scrollTop = source.scrollLeft = 0;
  $('blank').textContent = 'No scripts in this workspace.';
  $('filter').value = '';
  workspaceList();
  fileList();
  paint();
  buildReport();
  activity();
  controls();
  $('copies').querySelector('[aria-current=true]')?.scrollIntoView({ block: 'nearest' });
}
async function save() {
  if (!dirty()) return;
  if (stale) throw new Error('Another process changed this file. Copy your edits before reloading.');
  const eol = original.match(/\r\n|\r|\n/)?.[0] || '\n';
  const content = source.value.replaceAll('\n', eol);
  await request('edit_script', { ...scope(workspace), path: file, expected: original, content });
  original = content;
  await refresh();
}
async function build() {
  if (!model || !copy()) return;
  if (dirty() && !confirm('Save the current script and build this workspace?')) return;
  await perform(async () => {
    $('buildState').textContent = 'Building…';
    await save();
    const result = await request('build_place', scope(workspace));
    builds.set(workspace, { ...result, time: Date.now() });
    buildReport();
    await refresh();
  }, message => {
    $('buildState').textContent = 'Failed';
    notice(message);
  });
}

function syncScroll() {
  $('numbers').scrollTop = $('paint').scrollTop = source.scrollTop;
  $('paint').scrollLeft = source.scrollLeft;
}
function caret() {
  const before = source.value.slice(0, source.selectionStart);
  $('caret').textContent = file ? 'Ln ' + before.split('\n').length + '   Col ' + (before.length - before.lastIndexOf('\n')) : '';
}
function paint() {
  const text = source.value;
  const lines = text.split('\n').length;
  const raw = text.length > 120000;
  source.classList.toggle('raw', raw);
  $('numbers').textContent = file && lines <= 20000 ? Array.from({ length: lines }, (_, n) => n + 1).join('\n') : '';
  const pre = $('paint');
  pre.replaceChildren();
  if (!raw) {
    // All tokens are text nodes. No script content is parsed as HTML.
    const re = /--[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|\b(?:and|break|continue|do|else|elseif|end|false|for|function|if|in|local|nil|not|or|repeat|return|then|true|until|while)\b|\b(?:game|workspace|script|task|math|string|table|Enum|Vector3|Color3|Instance)\b|\b\d+(?:\.\d+)?\b/g;
    let end = 0;
    const tokens = document.createDocumentFragment();
    for (const match of text.matchAll(re)) {
      const t = match[0];
      tokens.append(text.slice(end, match.index));
      const kind = t.startsWith('--') ? 'comment' : /^['"]/.test(t) ? 'str' : /^\d/.test(t) ? 'num'
        : /^(game|workspace|script|task|math|string|table|Enum|Vector3|Color3|Instance)$/.test(t) ? 'obj' : 'kw';
      tokens.append(el('span', t, kind));
      end = match.index + t.length;
    }
    tokens.append(text.slice(end) + '\n');
    pre.append(tokens);
  }
  syncScroll();
  caret();
  controls();
}

async function copyText(text, btn) {
  const old = btn.textContent;
  try {
    await navigator.clipboard.writeText(text);
    if (btn === $('folder')) notice('Workspace path copied.');
    else if (btn.closest('dialog')) $('copied').textContent = 'Copied to clipboard.';
    else {
      btn.textContent = 'Copied';
      setTimeout(() => { btn.textContent = old; }, 1300);
    }
  } catch {
    if (btn.closest('dialog')) $('copied').textContent = 'Select the text above and copy it manually.';
    else prompt('Copy this path', text);
  }
}
function setup() {
  if (!model) return;
  const command = model.client?.command || 'node';
  const args = model.client ? [...model.client.args] : [model.entry, 'mcp', '--project', model.root];
  if (workspace) args.push('--workspace', workspace);
  $('config').textContent = JSON.stringify({ mcpServers: { bloodstudio: { command, args } } }, null, 2);
  const isWin = /^[A-Za-z]:\\/.test(model.entry);
  const quote = x => isWin ? "'" + x.replaceAll("'", "''") + "'" : "'" + x.replaceAll("'", "'\\''") + "'";
  $('command').textContent = (isWin ? '& ' : '') + [command, ...args].map(quote).join(' ');
  $('assignment').textContent = workspace
    ? 'Work only in the ' + workspace + ' copy. Use list_scripts and read_script before making a single targeted edit. Run build_place and report the output path and verification result.'
    : 'Create a project copy with fork_project. Pass its workspace ID on every subsequent tool call. Read the script before editing it. Build the copy and report the result.';
  $('copied').textContent = '';
  $('connectionInfo').showModal();
}
$('newCopy').addEventListener('close', () => { $('forkError').textContent = ''; });
$('fork').onclick = () => {
  if (!discard()) return;
  $('copyId').value = '';
  $('newCopy').showModal();
  $('copyId').focus();
};
$('cancelFork').onclick = () => $('newCopy').close();
$('forkForm').onsubmit = e => {
  e.preventDefault();
  const id = $('copyId').value.trim();
  $('forkError').textContent = '';
  perform(async () => {
    await request('fork_project', { id });
    await refresh();
    const choice = model.copies.find(c => c.id === id);
    if (!choice) throw new Error('Copy not found after creation. Refresh the workspace list.');
    await openScript(id, choice.files.includes(file) ? file : choice.files[0]);
    $('newCopy').close();
  }, error => { $('forkError').textContent = error; });
};
$('setup').onclick = $('connect').onclick = setup;
$('closeSetup').onclick = () => $('connectionInfo').close();
$('folder').onclick = () => copyText($('folder').textContent, $('folder'));
for (const btn of document.querySelectorAll('[data-copy]')) {
  btn.onclick = () => copyText($(btn.dataset.copy).textContent, btn);
}
$('save').onclick = () => perform(save);
$('reload').onclick = () => { if (file && discard()) perform(() => openScript(workspace, file)); };
$('refresh').onclick = () => perform(refresh);
$('dismiss').onclick = () => notice();
$('scope').onchange = activity;
$('filter').oninput = () => { if (model) fileList(); };
$('build').onclick = build;
source.oninput = paint;
source.onscroll = syncScroll;
source.onkeyup = source.onclick = source.onselect = caret;
source.onkeydown = e => {
  if (e.key === 'Tab' && !e.shiftKey && !source.readOnly) {
    e.preventDefault();
    source.setRangeText('    ', source.selectionStart, source.selectionEnd, 'end');
    paint();
  }
};
window.addEventListener('beforeunload', e => {
  if (dirty()) { e.preventDefault(); e.returnValue = ''; }
});
window.addEventListener('keydown', e => {
  if (!(e.metaKey || e.ctrlKey) || e.altKey || document.querySelector('dialog[open]')) return;
  const key = e.key.toLowerCase();
  if (key === 's' || key === 'b') {
    e.preventDefault();
    if (key === 's') perform(save);
    else build();
  }
});
perform(async () => {
  await refresh();
  await openScript('', model.copies[0].files[0]);
  setInterval(async () => {
    if (document.hidden || busy || polling) return;
    polling = true;
    try { await refresh(); } catch (e) { notice(e.message); }
    finally { polling = false; }
  }, 6000);
});
