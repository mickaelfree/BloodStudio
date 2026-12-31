// SPDX-License-Identifier: GPL-3.0-only
// Exercise the stdio process on scriptless, disposable copies. Never load a user image.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { crc32, deflateSync } from 'node:zlib';
import { Workspace } from '../agents/workspace.mjs';

const cli = fileURLToPath(new URL('../agents/bloodstudio.mjs', import.meta.url));
const binary = fileURLToPath(new URL('../build/bloodstudio-photo' +
  (process.platform === 'win32' ? '.exe' : ''), import.meta.url));
const native = {skip: !fs.existsSync(binary) && 'Build bloodstudio-photo first'};
const scope = ['--workspace', 'artist'];
const u32 = n => { const out = Buffer.alloc(4); out.writeUInt32BE(n); return out; };
function chunk(kind, data) {
  const block = Buffer.concat([Buffer.from(kind), data]);
  return Buffer.concat([u32(data.length), block, u32(crc32(block))]);
}
function scene(width=2, height=1, extra=[]) {
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',Buffer.concat([u32(width),u32(height),Buffer.from([8,2,0,0,0])])),
    ...extra,chunk('IDAT',deflateSync(Buffer.from([0,255,140,12,10,120,210]))),chunk('IEND',Buffer.alloc(0))]);
}
const call = args => ({method:'tools/call', params:{name:'render_photo',arguments:args}});
const base = {source:'frame',output:'cover'};

function setup(t) {
  const parent = fs.mkdtempSync(path.join(os.tmpdir(), 'Photo MCP '));
  t.after(() => fs.rmSync(parent,{recursive:true,force:true}));
  const root = path.join(parent,'Demo');
  fs.mkdirSync(root);
  fs.writeFileSync(path.join(root,'demo.project.json'),'{"tree":{}}');
  const run = (args,input) => {
    const p = spawnSync(process.execPath,[cli,...args,'--project',root],{
      input,encoding:'utf8',cwd:root,windowsHide:true,timeout:30000
    });
    assert.ifError(p.error);
    return p;
  };
  const result = run(['fork','artist']);
  assert.equal(result.status,0,result.stderr);
  const copy = JSON.parse(result.stdout).root;
  const dir = path.join(copy,'build','photos');
  fs.mkdirSync(dir,{recursive:true});
  fs.writeFileSync(path.join(dir,'frame.png'),scene());
  const mcp = (flags, calls) => {
    const messages = [
      {method:'initialize',params:{protocolVersion:'2025-06-18'}},
      {method:'notifications/initialized'}, {method:'tools/list'},...calls,{method:'ping'}
    ];
    const input = messages.map((message,id) => JSON.stringify({
      jsonrpc:'2.0',id:id===1?undefined:id,...message
    })).join('\n')+'\n';
    const p = run(['mcp',...flags],input);
    assert.equal(p.status,0,p.stderr);
    assert.equal(p.stderr,'');
    const replies = p.stdout.trimEnd().split('\n').map(line=>JSON.parse(line));
    assert.equal(replies.length,messages.length-1);
    assert.deepEqual(replies.pop().result,{});
    const [,list,...results] = replies;
    return {tool:list.result.tools.find(t=>t.name==='render_photo'),results};
  };
  return {root,dir,run,mcp};
}

test('photo output requires a writable native session and a registered copy',t=>{
  const {root,dir,run,mcp} = setup(t);
  for (const flags of [['--read-only'], ['--portable'], ['--rustudio',process.execPath]]) {
    const {tool,results} = mcp([...scope,...flags],[call(base)]);
    assert.equal(tool,undefined);
    assert.equal(results[0].error.code,-32602);
  }
  for(const flags of [[],[...scope,'--read-only'],[...scope,'--portable']])
    assert.equal(run(['photo','frame','cover',...flags]).status,1);
  assert.deepEqual(fs.readdirSync(dir),['frame.png']);
  assert.ok(!fs.existsSync(path.join(root,'build')));
});

test('scoped photo MCP matches the Blood renderer and never overwrites an earlier output',native,t=>{
  const {root,dir,mcp,run} = setup(t);
  const options = {...base,format:'icon',zoom:125,x:35,y:50,brightness:-15,contrast:24,
                   saturation:56,vignette:62,rays:20,glow:55,title:'Étoile $42!'};
  const {tool,results} = mcp(scope,[call(options),call(base),call({...base,workspace:'other'})]);
  assert.deepEqual(tool.inputSchema.required,['source','output']);
  assert.equal(tool.inputSchema.properties.workspace,undefined);
  assert.equal(tool.annotations.readOnlyHint,false);
  const file = fs.readFileSync(path.join(dir,'cover.png'));
  const check = spawnSync(binary,['icon','125','35','50','-15','24','56','62','20','55',options.title],
    {input:scene(),maxBuffer:16*1024*1024,timeout:20000});
  assert.equal(check.status,0);
  assert.ok(file.equals(check.stdout));
  const result = results[0].result.structuredContent;
  assert.equal(result.path,'build/photos/cover.png');
  assert.equal(result.width,512);
  assert.equal(result.height,512);
  assert.equal(result.bytes,file.length);
  assert.equal(result.sha256,createHash('sha256').update(file).digest('hex'));
  assert.deepEqual(JSON.parse(results[0].result.content[0].text),result);
  assert.equal(results[1].result.isError,true);
  assert.equal(results[2].error.code,-32602);
  const thumb = run(['photo','frame','wide',...scope,'--brightness','-12','--title','River']);
  assert.equal(thumb.status,0,thumb.stderr);
  const data = fs.readFileSync(path.join(dir,'wide.png'));
  assert.equal(data.readUInt32BE(16),1920);
  assert.equal(data.readUInt32BE(20),1080);
  assert.equal(JSON.parse(thumb.stdout).bytes,data.length);
  assert.ok(fs.readFileSync(path.join(dir,'frame.png')).equals(scene()));
  assert.ok(!fs.existsSync(path.join(root,'build')));
});

test('unscoped MCP requires explicit copy and rejects unsafe names, parameters and invalid PNGs',native,t=>{
  const {dir,mcp,run} = setup(t);
  fs.writeFileSync(path.join(dir,'big.png'),scene(12000,12000));
  fs.writeFileSync(path.join(dir,'anim.png'),scene(2,1,[chunk('acTL',Buffer.alloc(8))]));
  fs.writeFileSync(path.join(dir,'bad.png'),scene().subarray(0,-12));
  fs.writeFileSync(path.join(dir,'huge.png'),'');
  fs.truncateSync(path.join(dir,'huge.png'),16*1024*1024+1);
  fs.writeFileSync(path.join(dir,'ok.png'),scene());
  fs.linkSync(path.join(dir,'ok.png'),path.join(dir,'linked.png'));
  if(process.platform!=='win32')fs.symlinkSync('frame.png',path.join(dir,'alias.png'));
  const invalid = [{source:'../frame'},{output:'nul'},{format:'wide'},{output:'frame'},
    {workspace:'other'},{x:-1},{brightness:-101},{glow:101},{zoom:'125'},{zoom:120.5},
    {title:'é'.repeat(41)},{title:'\ud800'},{title:'line\nbreak'},{path:'frame.png'},
    ...['big','anim','bad','huge','linked','alias','missing'].map(source=>({source}))];
  const args = {...base,workspace:'artist'};
  const {tool,results} = mcp([], [call(base), ...invalid.map(a=>call({...args,...a})),call(args)]);
  assert.ok(tool.inputSchema.required.includes('workspace'));
  assert.equal(results[0].error.code,-32602);
  for(const reply of results.slice(1,-1)) {
    assert.ok(reply.error?.code===-32602 || reply.result?.isError,JSON.stringify(reply));
    assert.ok(!JSON.stringify(reply).includes(dir));
  }
  assert.equal(results.at(-1).result.structuredContent.width,1920);
  assert.equal(run(['photo','frame','later',...scope,'--zoom','1e2']).status,1);
  assert.ok(!fs.existsSync(path.join(dir,'later.png')));
  assert.ok(fs.readFileSync(path.join(dir,'frame.png')).equals(scene()));
});

test('photo rendering fails closed on concurrent changes and releases its copy lock',native,async t=>{
  const {root,dir} = setup(t);
  const first = new Workspace(root), second = new Workspace(root);
  const render = ws => ws.run('render_photo',{...base,workspace:'artist'});
  const src = path.join(dir,'frame.png'), dest = path.join(dir,'cover.png');
  // render_photo takes the lock and snapshots synchronously before it awaits
  // the helper. Change the file before Node can dispatch the helper result.
  const pending = render(first);
  await assert.rejects(render(second),/busy/);
  fs.writeFileSync(src,'changed');
  await assert.rejects(pending,/source changed/);
  assert.ok(!fs.existsSync(dest));
  fs.writeFileSync(src,scene());
  const race = render(second);
  fs.writeFileSync(dest,'keep this output',{flag:'wx'});
  await assert.rejects(race,/already exists/);
  assert.equal(fs.readFileSync(dest,'utf8'),'keep this output');
  assert.deepEqual(fs.readdirSync(dir).sort(),['cover.png','frame.png']);
  assert.ok(!fs.existsSync(path.join(dir,'..','..','.bloodstudio','write.lock')));
});

test('preview is opt-in on both sides and shows the finished version, never the source',native,t=>{
  const {root,dir,run,mcp}=setup(t);
  const review=[...scope,'--photo-preview'];
  const req={...base,format:'thumbnail',title:'ON AIR',preview:true};
  const denied=mcp(scope,[call(req)]);
  assert.equal(denied.tool.inputSchema.properties.preview,undefined);
  assert.equal(denied.results[0].error.code,-32602);
  assert.ok(!fs.existsSync(path.join(dir,'cover.png')));
  assert.equal(run(['config','--photo-preview']).status,1);
  const config=JSON.parse(run(['config',...review]).stdout);
  assert.ok(config.mcpServers.bloodstudio.args.includes('--photo-preview'));
  const {tool,results}=mcp(review,[call(req),call({...req,output:'square',format:'icon'}),
    call({...req,output:'quiet',preview:false}),call({...req,output:'oops',preview:'true'})]);
  assert.equal(tool.inputSchema.properties.preview.type,'boolean');
  for(const [index,name,width,height] of [[0,'cover',384,216],[1,'square',256,256]]){
    const response=results[index].result;
    const frame=response.content[1];
    assert.equal(frame.type,'image');
    assert.equal(frame.mimeType,'image/png');
    const data=Buffer.from(frame.data,'base64');
    assert.equal(data.readUInt32BE(16),width);
    assert.equal(data.readUInt32BE(20),height);
    const input=fs.readFileSync(path.join(dir,name+'.png'));
    const direct=spawnSync(binary,[index?'preview-icon':'preview-thumbnail','100','50','50',
      '0','0','0','0','0','0',''],{input});
    assert.ok(data.equals(direct.stdout));
    assert.deepEqual(response.structuredContent,JSON.parse(response.content[0].text));
  }
  assert.equal(results[2].result.content.length,1);
  assert.equal(results[3].error.code,-32602);
  assert.deepEqual(fs.readdirSync(dir).sort(),['cover.png','frame.png','quiet.png','square.png']);
  assert.ok(!fs.existsSync(path.join(root,'build')));
});

test('verify staged photo bytes before linking in an isolated copy', {
  skip: process.platform === 'win32' && 'test double requires a POSIX executable'
}, async t=>{
  // The double only supplies a predictable output packet. It never replaces
  // an installed worker or tests Blood rendering quality.
  const {root,dir} = setup(t);
  const sandbox = fs.mkdtempSync(path.join(os.tmpdir(),'photo staging '));
  t.after(()=>fs.rmSync(sandbox,{recursive:true,force:true}));
  fs.mkdirSync(path.join(sandbox,'agents'));
  fs.mkdirSync(path.join(sandbox,'build'));
  const entry = path.join(sandbox,'agents','workspace.mjs');
  for(const file of ['workspace.mjs','art.mjs'])
    fs.copyFileSync(new URL('../agents/'+file,import.meta.url),path.join(sandbox,'agents',file));
  const pixels = Buffer.alloc(512*(512*3+1));
  const packet = Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',Buffer.concat([u32(512),u32(512),Buffer.from([8,2,0,0,0])])),
    chunk('tEXt',Buffer.from('Note\0'+'X'.repeat(70000))),
    chunk('IDAT',deflateSync(pixels)),chunk('IEND',Buffer.alloc(0))]);
  fs.writeFileSync(path.join(sandbox,'build','bloodstudio-photo'),
    '#!/usr/bin/env node\nprocess.stdin.resume();process.stdout.write(Buffer.from('+
    JSON.stringify(packet.toString('base64'))+',"base64"));\n',{mode:0o700});
  const {pathToFileURL} = await import('node:url');
  const {Workspace: Isolated} = await import(pathToFileURL(entry).href);
  const ws = new Isolated(root);
  const render = () => ws.run('render_photo',{...base,format:'icon',workspace:'artist'});
  const write = fs.writeFileSync;
  let mode = '';
  t.mock.method(fs,'writeFileSync',(fd,data,...rest)=>{
    if (typeof fd==='number' && Buffer.isBuffer(data) && data.equals(packet)) {
      data = Buffer.from(data);
      if (mode==='byte') data[65536]^=1;
      if (mode==='short') data=data.subarray(0,data.length-1);
      if (mode==='long') data=Buffer.concat([data,Buffer.of(0)]);
    }
    return write(fd,data,...rest);
  });
  for (mode of ['byte','short','long']) {
    await assert.rejects(render(),/Staged photo/);
    assert.deepEqual(fs.readdirSync(dir),['frame.png']);
    assert.deepEqual(fs.readFileSync(path.join(dir,'frame.png')),scene());
  }
  mode='';
  const saved=await render();
  assert.equal(saved.sha256,createHash('sha256').update(packet).digest('hex'));
  assert.deepEqual(fs.readFileSync(path.join(dir,'cover.png')),packet);
  await assert.rejects(render(),/already exists/);
  assert.deepEqual(fs.readdirSync(dir).sort(),['cover.png','frame.png']);
});
