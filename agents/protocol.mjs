// SPDX-License-Identifier: GPL-3.0-only
// MCP 2025-06-18 over stdio. One JSON-RPC message per UTF-8 line.
import { once } from 'node:events';

export const VERSION = '0.3.0';
export const PROTOCOL = '2025-06-18';
const MAX_BYTES = 16 * 1024 * 1024;
const text = (description) => ({ type: 'string', description });
const path = text('Project-relative .luau or .lua path, as returned by list_scripts.');
const workspace = text('Optional ID of a copy created with fork_project. Omit for the selected project.');
export const tools = [
  ['list_workspaces', 'List isolated project copies available to this server.', {}, [], true],
  ['fork_project', 'Create a new local copy for one agent. Never overwrites an existing copy.',
    { id: text('Unique agent ID. Use 1-48 letters, digits, underscores or hyphens, starting with a letter or digit.') }, ['id'], false],
  ['list_scripts', 'List editable Luau and Lua source files in this local project.', { workspace }, [], true],
  ['read_script', 'Read a script and remember its revision for the next edit.', { workspace, path }, ['path'], true],
  ['edit_script', 'Replace one exact matching string after read_script. Use a separate workspace for each agent.',
    { workspace, path, find: text('Nonempty unique text to replace.'), replace: text('Replacement text.') }, ['path','find','replace'], false],
  ['build_place', 'Build a local RBXL with Rojo and check its structure. Never publish or run game code.', { workspace }, [], false]
].map(([name, description, properties, required, readOnlyHint]) => ({
  name, description, inputSchema: { type:'object', properties, required, additionalProperties:false },
  annotations: { readOnlyHint, destructiveHint: ['edit_script','build_place'].includes(name), openWorldHint:false }
}));

// This tool is optional. Only advertise it after a successful native probe.
const transpile = {
  name:'transpile_blood',
  description:'Translate 1 to 8 Blood gameplay functions into Luau. No project files are read or written and the result is never executed.',
  inputSchema:{
    type:'object', additionalProperties:false, required:['source'],
    properties:{ source:{ ...text('Blood gameplay source, up to 8192 UTF-8 bytes. Use namespace gameplay and 1 to 8 pub fn declarations with i32 parameters and results. Calls may reference earlier functions.'), minLength:1, maxLength:8192 } }
  },
  annotations:{readOnlyHint:true, destructiveHint:false, openWorldHint:false}
};

const audioPath = text('Project-relative audio path inside the selected workspace.');
const audioTools = [
  ['audio_presets', 'List procedural SFX and music presets.', {}, [], true],
  ['audio_loudness', 'Measure Roblox-oriented loudness and format checks for a WAV file.',
    { path: audioPath }, ['path'], true],
  ['audio_sfx', 'Render a procedural SFX preset to WAV, OGG or MP3.',
    { preset: text('hit, jump, coin, explosion, laser, click or footsteps.'),
      out: audioPath, seed: text('Optional integer seed. Default 1.'),
      format: text('wav, ogg or mp3. Default follows the output extension.') }, ['preset','out'], false],
  ['audio_music', 'Render a short looping music bed.',
    { preset: text('loop, adventure or battle.'), out: audioPath,
      bpm: text('Tempo from 60 to 200. Default 120.'),
      bars: text('Bar count from 1 to 16. Default 2.'),
      loop: text('Set to 1 to bounce a seamless loop.'),
      format: text('wav, ogg or mp3.') }, ['preset','out'], false],
  ['audio_edit', 'Trim, fade, normalize, pitch-shift or change speed of a WAV clip.',
    { in: audioPath, out: audioPath,
      trim_start: text('Start time in seconds.'), trim_end: text('End time in seconds.'),
      fade_in: text('Fade-in duration in seconds.'), fade_out: text('Fade-out duration in seconds.'),
      normalize: text('Set to 1 to peak-normalize.'), pitch: text('Pitch shift in semitones.'),
      speed: text('Playback speed multiplier.'), format: text('wav, ogg or mp3.') }, ['in','out'], false],
  ['audio_layer', 'Mix two or more WAV clips.',
    { inputs: text('Comma-separated project-relative WAV paths.'), out: audioPath,
      start: text('Overlay start time in seconds.'), gain_db: text('Overlay gain in dB.'),
      format: text('wav, ogg or mp3.') }, ['inputs','out'], false],
  ['audio_export', 'Convert a WAV file to WAV, OGG or MP3.',
    { in: audioPath, out: audioPath, format: text('wav, ogg or mp3.') }, ['in','out','format'], false],
  ['audio_ai', 'Call the optional external audio API using environment keys.',
    { prompt: text('Text prompt, 1 to 2000 characters.'), out: audioPath }, ['prompt','out'], false]
].map(([name, description, properties, required, readOnlyHint]) => ({
  name, description, inputSchema: { type:'object', properties, required, additionalProperties:false },
  annotations: { readOnlyHint, destructiveHint: !readOnlyHint, openWorldHint: name === 'audio_ai' }
}));

const object = value => value !== null && typeof value === 'object' && !Array.isArray(value);
const failure = (id,code,message) => ({jsonrpc:'2.0', id, error:{ code, message }});
const success = (id,result) => ({jsonrpc:'2.0', id, result});
export function createSession(ws, { scope, readOnly = false } = {}) {
  let phase = 'new';
  let available = tools.filter(tool => (!scope || !['fork_project','list_workspaces'].includes(tool.name)) &&
    (!readOnly || tool.annotations.readOnlyHint));
  if (scope) available = available.map(t => {
    const { workspace, ...others } = t.inputSchema.properties;
    return { ...t, inputSchema:{ ...t.inputSchema, properties:others } };
  });
  return async function handle(message) {
    if (!object(message) || message.jsonrpc !== '2.0' || typeof message.method !== 'string')
      return failure(null,-32600,'Invalid JSON-RPC request');
    const {id,method,params = {}} = message;
    if (id === undefined) {
      if (method === 'notifications/initialized' && phase === 'initializing') phase = 'ready';
      return;
    }
    if (!Number.isSafeInteger(id) && typeof id !== 'string') return failure(null,-32600,'Invalid request ID');
    if (!object(params)) return failure(id,-32602,'Expected an object for params');
    if (method === 'ping') return success(id,{});
    if (method === 'initialize') {
      if (phase !== 'new') return failure(id,-32600,'Already initialized');
      if (typeof params.protocolVersion !== 'string') return failure(id,-32602,'Missing protocolVersion');
      phase = 'initializing';
      if (await ws.supportsTranspile?.()) available.push(transpile);
      if (await ws.supportsAudio?.()) {
        for (const tool of audioTools) {
          if (readOnly && !tool.annotations.readOnlyHint) continue;
          if (scope) {
            const { workspace, ...others } = tool.inputSchema.properties;
            available.push({ ...tool, inputSchema:{ ...tool.inputSchema, properties: others } });
          } else available.push(tool);
        }
      }
      return success(id,{
        protocolVersion:PROTOCOL, capabilities:{tools:{listChanged:false}},
        serverInfo:{name:'bloodstudio', version:VERSION},
        instructions:scope?'Use the selected project copy. Read each script before editing it.':
          'Give each parallel agent its own fork_project ID. Pass that workspace to reads, edits and builds. Inspect the result before integrating it. No publishing.'
      });
    }
    if (phase !== 'ready') return failure(id,-32002,'Complete the MCP initialization handshake first');
    if (method === 'tools/list') return success(id,{tools:available});
    if (method !== 'tools/call') return failure(id,-32601,'Method not found');
    const tool = available.find(t => t.name === params.name);
    if (!tool) return failure(id,-32602,'Unknown or disabled tool');
    const args = params.arguments === undefined ? {} : params.arguments;
    const {required, properties} = tool.inputSchema;
    if (!object(args) || required.some(k=>!Object.hasOwn(args,k)) ||
      Object.entries(args).some(([k,v])=>!Object.hasOwn(properties,k)||typeof v!=='string'))
      return failure(id,-32602,'Invalid tool arguments');
    try {
      const result = await ws.run(tool.name,scope?{...args,workspace:scope}:args);
      return success(id,{content:[{type:'text',text:JSON.stringify(result)}],structuredContent:result});
    } catch (e) {
      return success(id,{isError:true,content:[{type:'text',text:e.message || 'Operation failed'}]});
    }
  };
}

export async function runServer(ws, opts, input=process.stdin, output=process.stdout) {
  const session = createSession(ws,opts);
  async function send(response) {
    if (response && !output.write(JSON.stringify(response)+'\n')) await once(output,'drain');
  }
  async function dispatch(line) {
    if (!line.trim()) return;
    let request;
    try { request = JSON.parse(line); }
    catch { return send(failure(null,-32700,'Parse error')); }
    await send(await session(request));
  }
  let pending = '', discard = false;
  input.setEncoding('utf8');
  for await (const chunk of input) {
    let pos = 0;
    while (pos < chunk.length) {
      const end = chunk.indexOf('\n', pos);
      if (!discard) pending += chunk.slice(pos, end < 0 ? chunk.length : end);
      if (Buffer.byteLength(pending)>MAX_BYTES) {
        pending = ''; discard = true;
        await send(failure(null,-32600,'Request exceeds 16 MiB'));
      }
      if (end < 0) break;
      if (!discard) await dispatch(pending);
      pending = ''; discard = false; pos = end+1;
    }
  }
  if (!discard && pending.trim()) await dispatch(pending);
}
