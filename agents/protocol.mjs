// SPDX-License-Identifier: GPL-3.0-only
// MCP 2025-06-18 over stdio. One JSON-RPC message per UTF-8 line.
import { once } from 'node:events';
import { photoSettings } from './workspace.mjs';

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
const artTools = [
  ['playtest_place', 'Build if needed, then inspect the local RBXL with Lune. Never publishes or starts Roblox.', { workspace }, [], true],
  ['craft_export', 'Composite a craft document and export a PNG.', { workspace, document: text('Workspace-relative craft JSON path.'), output: text('Workspace-relative PNG path.') }, ['document','output'], false],
  ['thumbs_brief', 'Write thumbnail or icon prompts without calling a paid API.', { workspace, name: text('Game name.'), kind: text('icon or thumbnail.'), genre: text('Optional genre.'), core_loop: text('Optional core loop.'), n: text('Variant count 1-4.') }, ['name'], true],
  ['thumbs_generate', 'Prepare or generate a thumbnail. Live calls need GEMINI_API_KEY or OPENAI_API_KEY.', { workspace, name: text('Game name.'), kind: text('icon or thumbnail.'), genre: text('Optional genre.'), core_loop: text('Optional core loop.'), provider: text('gemini or openai.'), output: text('Workspace-relative PNG path.'), live: text('true to call a paid API, otherwise dry-run.') }, ['output'], false],
  ['thumbs_compare', 'Compare two thumbnails with Wilson intervals from supplied metrics.', { workspace, imp_a: text('Impressions for A.'), plays_a: text('Qualified plays for A.'), imp_b: text('Impressions for B.'), plays_b: text('Qualified plays for B.'), days: text('Common days.') }, ['imp_a','plays_a','imp_b','plays_b'], true],
  ['thumbs_critique', 'Merge a local critique JSON into an analysis document.', { workspace, analysis: text('Workspace-relative analysis JSON.'), critique: text('Workspace-relative critique JSON.') }, ['analysis','critique'], true],
  ['vfx_gen', 'Generate a 16-frame VFX sheet PNG.', { workspace, kind: text('burst, aura, ring, coins, sparkle, shield, pillar, shards, flash or blast.'), color: text('#rrggbb'), seed: text('Integer seed.'), output: text('Workspace-relative PNG path.') }, ['output'], false],
  ['vfx_check', 'Check a 1024px VFX sheet.', { workspace, sheet: text('Workspace-relative PNG path.'), mode: text('oneshot or loop.') }, ['sheet'], true],
  ['vfx_presets', 'List parametric Périgée VFX presets and exposed parameters.', { workspace }, [], true],
  ['vfx_chain', 'Bake a parametric VFX preset to a flipbook, preview, JSON and Roblox emitter settings.', { workspace, preset: text('lift-beam, plasma, tracer, reentry, glassing or shield.'), seed: text('Integer seed.'), color: text('Optional #rrggbb.'), intensity: text('Optional intensity.'), output: text('Workspace-relative output directory.') }, ['preset','output'], false],
  ['interior_gen', 'Generate a seeded 6-12 room ship interior with OBJ, glTF, SVG and JSON.', { workspace, seed: text('Integer seed.'), rooms: text('Room count 6-12.'), output: text('Workspace-relative output directory.') }, ['output'], false],
  ['interior_check', 'Check a generated interior JSON graph.', { workspace, plan: text('Workspace-relative interior JSON path.') }, ['plan'], true],
].map(([name, description, properties, required, readOnlyHint]) => ({
  name, description, inputSchema: { type:'object', properties, required, additionalProperties:false },
  annotations: { readOnlyHint, destructiveHint: !readOnlyHint, openWorldHint: name === 'thumbs_generate' }
}));

const transpile = {
  name:'transpile_blood',
  description:'Translate 1 to 8 Blood gameplay functions into Luau. No project files are read or written and the result is never executed.',
  inputSchema:{
    type:'object', additionalProperties:false, required:['source'],
    properties:{ source:{ ...text('Blood gameplay source, up to 8192 UTF-8 bytes. Use namespace gameplay and 1 to 8 pub fn declarations with i32 parameters and results. Calls may reference earlier functions.'), minLength:1, maxLength:8192 } }
  },
  annotations:{readOnlyHint:true, destructiveHint:false, openWorldHint:false}
};

function photoTool(scoped, allowPreview) {
  const id = description => ({...text(description),pattern:'^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$'});
  const controls = Object.entries(photoSettings).map(([key,[minimum,maximum,initial]]) =>
    [key,{type:'integer',minimum,maximum,default:initial}]);
  return {
    name:'render_photo',
    description:'Crop and retouch a static PNG in the selected copy’s build/photos folder. ' +
      'Choose a 1920×1080 thumbnail or 512×512 icon. Zoom and crop offsets x/y are percentages. ' +
      'Use a new output ID for each version. No upload or publication.',
    inputSchema:{
      type:'object', additionalProperties:false,
      required:scoped ? ['source','output'] : ['workspace','source','output'],
      properties:{
        ...(scoped ? {} : { workspace:id('Copy ID from fork_project.') }),
        source:id('Existing PNG ID in build/photos without extension. Maximum 16 MiB and 16,777,216 pixels.'),
        output:id('New PNG ID in build/photos without extension.'),
        format:{type:'string',enum:['thumbnail','icon'],default:'thumbnail'},
        ...(allowPreview ? {preview:{type:'boolean',default:false,
          description:'Return a reduced PNG of this finished export in the MCP response for visual review.'}} : {}),
        ...Object.fromEntries(controls),
        title:{...text('Single line of text, up to 80 UTF-8 bytes.'),maxLength:80}
      }
    },
    annotations:{readOnlyHint:false, destructiveHint:false, openWorldHint:false}
  };
}

const uiSource = { ...text('Declarative Blood UI document, up to 1 MiB. Roots are ScreenGui, SurfaceGui or BillboardGui.'), minLength:1, maxLength:1048576 };
const uiDevice = text('Optional device preset: phone, tablet, pc or console. Omit to use the document default.');
const uiTools = [
  { name:'ui_devices', description:'List Roblox UI device presets and theme names. Does not read or write project files.',
    inputSchema:{ type:'object', additionalProperties:false, required:[], properties:{} },
    annotations:{readOnlyHint:true, destructiveHint:false, openWorldHint:false} },
  { name:'ui_check', description:'Validate a declarative Roblox UI document and report instance count, theme and device.',
    inputSchema:{ type:'object', additionalProperties:false, required:['source'], properties:{ source:uiSource } },
    annotations:{readOnlyHint:true, destructiveHint:false, openWorldHint:false} },
  { name:'ui_preview', description:'Render an SVG preview of a Roblox UI document at a device resolution.',
    inputSchema:{ type:'object', additionalProperties:false, required:['source'], properties:{ source:uiSource, device:uiDevice } },
    annotations:{readOnlyHint:true, destructiveHint:false, openWorldHint:false} },
  { name:'ui_export', description:'Export a Roblox UI document to RBXLX, RBXM, RBXMX, SVG or PNG. Binary formats are base64. Never publishes.',
    inputSchema:{ type:'object', additionalProperties:false, required:['source','format'],
      properties:{ source:uiSource, format:text('One of rbxlx, rbxm, rbxmx, svg, png.'), device:uiDevice } },
    annotations:{readOnlyHint:true, destructiveHint:false, openWorldHint:false} }
];

const meshTools = [
  ['sculta_eval', 'Evaluate Sculta source with the native sculta-blood CLI. Does not write project files.',
    { source: { ...text('Sculta source, up to 256 KiB of UTF-8.'), minLength:1 },
      scene: text('Optional "true" or "false". Export or measure every part when true.'),
      preview: text('Optional "true" or "false". Also render an isometric preview when true.') },
    ['source'], true],
  ['sculta_import', 'Import a project-relative OBJ or GLB through sculta-blood and return JSON. Writes no files.',
    { path: text('Project-relative .obj or .glb path.') }, ['path'], false],
  ['sculta_check', 'Check a project-relative mesh with sculta-blood for Roblox MeshPart or accessory limits.',
    { path: text('Project-relative mesh path.'), kind: text('Optional meshpart or accessory.') }, ['path'], true],
  ['sculta_rig', 'Build a skeleton, skin weights, locomotion clips and optional LODs, then export animated glTF.',
    { kind: text('Optional biped, quadruped or walker template.'),
      path: text('Optional project-relative .rig path or template name.'),
      out: text('Optional new project-relative .glb path.'),
      preview: text('Optional new project-relative .png path.'),
      clip: text('Optional clip name such as walk or grab.'),
      time: text('Optional pose time in seconds.') }, [], false],
  ['sculta_weights', 'Inspect automatic skin weights, with an optional VERTEX BONE WEIGHT override.',
    { kind: text('Optional biped, quadruped or walker template.'),
      path: text('Optional project-relative .rig path or template name.'),
      override: text('Optional "VERTEX BONE WEIGHT" override.') }, [], true],
  ['sculta_animate', 'Pose a rig clip and optionally export the animated GLB or a preview PNG.',
    { kind: text('Optional biped, quadruped or walker template.'),
      path: text('Optional project-relative .rig path or template name.'),
      clip: text('Clip name: walk, run, jump, fall, grab or down.'),
      time: text('Optional pose time in seconds.'),
      out: text('Optional new project-relative .glb path.'),
      preview: text('Optional new project-relative .png path.') }, [], false],
  ['blender_status', 'Report whether a local Blender executable is available for the optional mesh pipeline.',
    {}, [], true],
  ['blender_mesh', 'Clean, decimate or convert a project mesh with Blender. Writes a new output file. Skips if Blender is missing.',
    { input: text('Project-relative source mesh path.'), output: text('Project-relative new .fbx or .obj path.'),
      decimate: text('Optional collapse ratio in (0, 1].'), tris: text('Optional positive triangle budget.'),
      cleanup: text('Optional "true" or "false".') }, ['input','output'], false]
].map(([name, description, properties, required, readOnlyHint]) => ({
  name, description, inputSchema: { type:'object', properties, required, additionalProperties:false },
  annotations: { readOnlyHint, destructiveHint: name === 'blender_mesh', openWorldHint:false }
}));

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
export function createSession(ws, { scope, readOnly = false, photoPreview = false } = {}) {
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
      if (!readOnly && ws.supportsPhoto?.()) available.push(photoTool(scope,scope && photoPreview));
      if (await ws.supportsUi?.()) available.push(...uiTools);
      if (await ws.supportsMesh?.()) {
        for (const tool of meshTools)
          if (!readOnly || tool.annotations.readOnlyHint) available.push(tool);
      }
      if (await ws.supportsAudio?.()) {
        for (const tool of audioTools) {
          if (readOnly && !tool.annotations.readOnlyHint) continue;
          if (scope) {
            const { workspace, ...others } = tool.inputSchema.properties;
            available.push({ ...tool, inputSchema:{ ...tool.inputSchema, properties: others } });
          } else available.push(tool);
        }
      }
      const extras = [];
      if (ws.supportsPlaytest?.()) extras.push(artTools[0]);
      if (ws.supportsArt?.()) extras.push(...artTools.slice(1));
      for (const tool of extras) {
        if (readOnly && !tool.annotations.readOnlyHint) continue;
        available.push(scope ? { ...tool, inputSchema: { ...tool.inputSchema, properties: Object.fromEntries(Object.entries(tool.inputSchema.properties).filter(([k]) => k !== 'workspace')) } } : tool);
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
      Object.entries(args).some(([k,v])=>!Object.hasOwn(properties,k) ||
        (properties[k].type==='integer' ? !Number.isInteger(v) : typeof v!==properties[k].type)))
      return failure(id,-32602,'Invalid tool arguments');
    try {
      const result = await ws.run(tool.name,scope?{...args,workspace:scope}:args);
      const content=[{type:'text',text:JSON.stringify(result)}];
      if (tool.name==='render_photo' && scope && photoPreview && args.preview)
        content.push({type:'image',mimeType:'image/png',data:result.previewPng.toString('base64')});
      return success(id,{content,structuredContent:result});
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
