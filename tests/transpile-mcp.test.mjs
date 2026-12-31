// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real MCP process. Only this test writes disposable fixtures.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { Workspace } from '../agents/workspace.mjs';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const binary = fileURLToPath(new URL('../build/bloodstudio' +
  (process.platform === 'win32' ? '.exe' : ''), import.meta.url));
const sculta = fileURLToPath(new URL('../build/sculta-blood' +
  (process.platform === 'win32' ? '.exe' : ''), import.meta.url));
const native = { skip: !fs.existsSync(binary) && 'Build the native CLI with make studio' };
const meshReady = fs.existsSync(sculta) || Boolean(process.env.SCULTA_BLOOD);
const readOnlyNative = meshReady
  ? ['list_scripts','read_script','transpile_blood','sculta_eval','sculta_check','sculta_weights','blender_status']
  : ['list_scripts','read_script','transpile_blood'];
const source = 'namespace gameplay\npub fn armor(hit: i32) -> i32 { return hit - 5 }';
const translate = args => ({method:'tools/call', params:{name:'transpile_blood',arguments:args}});

function project(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'BloodStudio MCP '));
  t.after(() => fs.rmSync(parent, {recursive:true, force:true}));
  const root = path.join(parent, 'Project');
  fs.mkdirSync(root);
  fs.writeFileSync(path.join(root,'demo.project.json'), JSON.stringify({tree:{}}));
  return root;
}

function request(root, flags, calls) {
  const messages = [
    {method:'initialize',params:{protocolVersion:'2025-06-18'}},
    {method:'notifications/initialized'},
    {method:'tools/list'}, ...calls, {method:'ping'}
  ];
  const input = messages.map((message, id) => JSON.stringify({
    jsonrpc:'2.0', id:id===1 ? undefined : id, ...message
  })).join('\n')+'\n';
  const p = spawnSync(process.execPath,[cli,'mcp','--project',root,...flags],{
    input, encoding:'utf8', windowsHide:true, cwd:root, timeout:15000,
    env:{...process.env,BLOODSTUDIO_BIN:binary}
  });
  assert.ifError(p.error);
  assert.equal(p.status,0,p.stderr);
  assert.equal(p.stderr,'');
  const replies = p.stdout.trimEnd().split('\n').map(line=>JSON.parse(line));
  assert.equal(replies.length,messages.length-1);
  assert.deepEqual(replies.pop().result,{});
  const [,list,...results] = replies;
  return {tools:list.result.tools, results};
}

test('portable, absent and unsupported checkers omit the optional MCP tool',t=>{
  const root=project(t);
  for(const flags of [['--portable'],['--engine',path.join(root,'missing')],
                      ['--engine',path.join(root,'demo.project.json')],
                      ['--engine',process.execPath],['--rustudio',process.execPath]]) {
    const {tools,results}=request(root,flags,[translate({source})]);
    const core=['list_workspaces','fork_project','list_scripts','read_script','edit_script','build_place'];
    assert.deepEqual(tools.map(t=>t.name).filter(name=>core.includes(name)), core);
    if(flags[0]==='--portable') assert.ok(!tools.some(v=>/^(sculta_|blender_|audio_|ui_)/.test(v.name)));
    assert.ok(!tools.some(v=>v.name==='transpile_blood'));
    assert.equal(results[0].error.code,-32602);
  }
  assert.deepEqual(fs.readdirSync(root),['demo.project.json']);
});

test('read-only MCP returns the same Luau as the native CLI without modifying a copy',native,async t=>{
  const root=project(t);
  const copy=await new Workspace(root).run('fork_project',{id:'naval'});
  const original=fs.readFileSync(path.join(copy.root,'demo.project.json'));
  // An installed photo worker provisions an empty output folder at fork time.
  // Read-only translation must preserve the complete tree in either installation.
  const snapshot=()=>fs.readdirSync(copy.root,{recursive:true}).sort();
  const before=snapshot();
  const files=before.includes('build')
    ? ['build',path.join('build','photos'),'demo.project.json'] : ['demo.project.json'];
  assert.deepEqual(before,files);
  const {tools,results}=request(root,['--workspace','naval','--read-only'],[translate({source})]);
  // Optional native modules add tools. A read-only session may expose only readers.
  assert.deepEqual(tools.slice(0,3).map(t=>t.name),['list_scripts','read_script','transpile_blood']);
  assert.ok(tools.every(t=>t.annotations.readOnlyHint));
  const tool=tools.find(t=>t.name==='transpile_blood');
  assert.deepEqual(tool.annotations,{readOnlyHint:true,destructiveHint:false,openWorldHint:false});
  assert.deepEqual(tool.inputSchema.required,['source']);
  assert.deepEqual(Object.keys(tool.inputSchema.properties),['source']);
  const expected=spawnSync(binary,['--transpile','-'],{input:source,encoding:'utf8',timeout:5000});
  assert.equal(expected.status,0,expected.stderr);
  assert.match(expected.stdout,/^local function armor\(hit\)/);
  assert.deepEqual(results[0].result.structuredContent,{luau:expected.stdout});
  assert.deepEqual(JSON.parse(results[0].result.content[0].text),{luau:expected.stdout});
  assert.deepEqual(snapshot(),before);
  assert.deepEqual(fs.readFileSync(path.join(copy.root,'demo.project.json')),original);
  assert.deepEqual(fs.readdirSync(root).sort(),['.bloodstudio','demo.project.json']);
});

test('MCP enforces a UTF-8 byte limit and rejects invalid input without emitting partial Luau',native,t=>{
  const root=project(t);
  const prefix=source+' // café';
  const limit=prefix.padEnd(8192-(Buffer.byteLength(prefix)-prefix.length),' ');
  assert.equal(Buffer.byteLength(limit),8192);
  const badArgs=[{}, {source:3}, {source,path:'any'}, {source,workspace:'other'}, {source,engine:'other'}];
  const rejected=[limit+'é', '\ud800',source+' // \0',source+'\nrequire(game.Secret)', ''];
  const {results}=request(root,['--engine',binary],[
    ...badArgs.map(translate),...rejected.map(source=>translate({source})),translate({source:limit})
  ]);
  for(const reply of results.slice(0,badArgs.length)) assert.equal(reply.error.code,-32602);
  for(const {result} of results.slice(badArgs.length,-1)){
    assert.equal(result.isError,true);
    assert.equal(result.structuredContent,undefined);
    assert.doesNotMatch(result.content[0].text,/Secret|local function|namespace gameplay/);
  }
  assert.match(results.at(-1).result.structuredContent.luau,/^local function armor/);
  assert.deepEqual(fs.readdirSync(root),['demo.project.json']);
});

test('MCP translates linked gameplay functions and discards all output on an unresolved call',native,t=>{
  const root=project(t);
  const manifest=path.join(root,'demo.project.json');
  const original=fs.readFileSync(manifest);
  const stamp=fs.statSync(manifest,{bigint:true}).mtimeNs;
  const linked=source+'\npub fn damage(power: i32) -> i32 { return armor(power) }\n';
  const unresolved=linked.replace('armor(power)','secretUnknown(power)');
  const expected=spawnSync(binary,['--transpile','-'],{input:linked,encoding:'utf8',timeout:5000});
  assert.ifError(expected.error);
  assert.equal(expected.status,0,expected.stderr);
  assert.match(expected.stdout,/local function armor\(hit\)[\s\S]*local function damage\(power\)[\s\S]*armor\(power\)/);
  const {results}=request(root,['--read-only'],[
    translate({source:unresolved}),translate({source:linked})
  ]);
  const [failure,success]=results.map(reply=>reply.result);
  assert.equal(failure.isError,true);
  assert.equal(failure.structuredContent,undefined);
  assert.doesNotMatch(JSON.stringify(failure),/secretUnknown|armor|damage|local function|namespace gameplay/);
  assert.deepEqual(success.structuredContent,{luau:expected.stdout});
  assert.deepEqual(JSON.parse(success.content[0].text),success.structuredContent);
  assert.deepEqual(fs.readdirSync(root),['demo.project.json']);
  assert.deepEqual(fs.readFileSync(manifest),original);
  assert.equal(fs.statSync(manifest,{bigint:true}).mtimeNs,stamp);
});
