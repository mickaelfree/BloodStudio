// SPDX-License-Identifier: GPL-3.0-only
import {test} from 'node:test';
import assert from 'node:assert/strict';
import {PassThrough,Readable} from 'node:stream';
import {createSession,runServer,PROTOCOL} from '../agents/protocol.mjs';

const req = (method,params={},id=1)=>({jsonrpc:'2.0',method,params,id});
const init = req('initialize',{protocolVersion:PROTOCOL, capabilities:{}, clientInfo:{name:'tests',version:'1'}});
const ready = {jsonrpc:'2.0',method:'notifications/initialized'};
const call = (name,args={})=>req('tools/call',{name,arguments:args},2);
const ws = { run: async(name,args)=>({name,...args}) };
async function session(options, workspace=ws){
  const send = createSession(workspace,options);
  assert.equal((await send(init)).result.protocolVersion,PROTOCOL);
  assert.equal(await send(ready),undefined);
  return send;
}
test('initialization, capability negotiation and notifications',async()=>{
  const send=createSession(ws);
  assert.equal((await send(req('tools/list'))).error.code,-32002);
  assert.equal((await send({...init,params:{protocolVersion:'future'}})).result.protocolVersion,PROTOCOL);
  assert.equal((await send(init)).error.code,-32600);
  assert.equal((await send(req('tools/list'))).error.code,-32002);
  await send(ready);
  assert.equal((await send(req('tools/list'))).result.tools.length,6);
  assert.equal((await send(req('unknown'))).error.code,-32601);
  assert.equal(await send({jsonrpc:'2.0',method:'notifications/cancelled'}),undefined);
});
test('read-only and single-copy sessions cannot invoke other operations',async()=>{
  const send=await session({readOnly:true,scope:'alpha'});
  assert.deepEqual((await send(req('tools/list'))).result.tools.map(t=>t.name),['list_scripts','read_script']);
  assert.equal((await send(call('build_place'))).error.code,-32602);
  assert.equal((await send(call('fork_project',{id:'x'}))).error.code,-32602);
  assert.equal((await send(call('list_scripts',{workspace:'beta'}))).error.code,-32602);
  assert.equal((await send(call('list_scripts'))).result.structuredContent.workspace,'alpha');
  const normal=await session({});
  assert.equal((await normal(call('edit_script',{find:3}))).error.code,-32602);
  assert.equal((await normal(call('read_script',{path:'a.lua',command:'exec'}))).error.code,-32602);
  assert.equal((await normal(call('build_place',{engine:'arbitrary'}))).error.code,-32602);
});
test('MCP tool execution errors are structured and leave the session open',async()=>{
  const send=await session({}, {run(){throw Error('Missing file')}});
  assert.equal((await send(call('read_script',{path:'Q.lua'}))).result.isError,true);
  assert.deepEqual((await send(req('ping'))).result,{});
});
test('fragmented input, split Unicode, invalid JSON, CRLF and stdout framing',async()=>{
  const input = Buffer.from([JSON.stringify(init),'invalid',JSON.stringify(ready),
    JSON.stringify(call('read_script',{path:'été.luau'}))].join('\r\n')+'\n');
  const output=new PassThrough();let raw='';
  output.on('data',chunk=>{raw+=chunk.toString()});
  await runServer(ws,{},Readable.from([...input].map(b=>Buffer.from([b]))),output);
  const responses=raw.trimEnd().split('\n').map(l=>JSON.parse(l));
  assert.equal(responses.length,3);
  assert.equal(responses[1].error.code,-32700);
  assert.equal(responses[2].result.structuredContent.path,'été.luau');
});
