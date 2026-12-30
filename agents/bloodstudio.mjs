#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-only
import { fileURLToPath } from 'node:url';
import { dirname, join, resolve, basename, isAbsolute } from 'node:path';
import { spawn } from 'node:child_process';
import { createReadStream, createWriteStream, fstatSync } from 'node:fs';
import { readFile } from 'node:fs/promises';
import { runServer, VERSION } from './protocol.mjs';
import { Workspace, photoSettings } from './workspace.mjs';

const entry = fileURLToPath(import.meta.url);
const sample = join(dirname(entry),'..','examples','JumpLab');
const help = `BloodStudio ${VERSION} • local Roblox projects
  node agents/bloodstudio.mjs ui                         Open the local editor
  node agents/bloodstudio.mjs config                     Print client JSON for MCP
  node agents/bloodstudio.mjs mcp                        Start an MCP stdio server
  node agents/bloodstudio.mjs fork scout                 Create a project copy
  node agents/bloodstudio.mjs workspaces                 List project copies
  node agents/bloodstudio.mjs list                       List scripts
  node agents/bloodstudio.mjs read Jump.server.luau      Read a script
  node agents/bloodstudio.mjs edit Jump.server.luau --find "JUMP_HEIGHT = 8" --replace "JUMP_HEIGHT = 16"
  node agents/bloodstudio.mjs photo frame cover --workspace scout --format thumbnail --title "GO!"
      Create build/photos/cover.png from build/photos/frame.png in the copy
      --format thumbnail|icon --title TEXT (80 UTF-8 bytes max)
      --zoom 100..300 --x 0..100 --y 0..100
      --brightness -100..100 --contrast -100..100 --saturation -100..100
      --vignette 0..100 --rays 0..100 --glow 0..100
  node agents/bloodstudio.mjs build                      Build a verified RBXL
Options:
  --project DIR or FILE.project.json (default: bundled Jump Lab)
  --workspace ID       operate only on a previously created copy
  --photo-preview      allow an MCP client scoped to one copy to request small rendered PNG previews
  --read-only          expose only read operations to the MCP client
  --portable           skip the native Blood checker
  --engine FILE        native Blood checker
  --rustudio FILE      use Rustudio --stats for a comparison
  --rojo FILE          path to the Rojo executable
  --no-open            print local URL without opening a browser`;

function parse(words) {
  const args = [], flags = Object.create(null);
  const values = ['project','workspace','find','replace','engine','rustudio','rojo','manifest','expected-file',
    'format','title',...Object.keys(photoSettings)];
  const booleans = ['photo-preview','portable','read-only','no-open','help','version'];
  for(let i=0;i<words.length;i++){
    const word = words[i];
    if(!word.startsWith('--')) {args.push(word); continue;}
    const k=word.slice(2);
    if(booleans.includes(k)) flags[k]=true;
    else if(values.includes(k) && i+1<words.length) flags[k]=words[++i];
    else throw new Error('Invalid or incomplete option '+word);
  }
  if(['engine','rustudio','portable'].filter(k=>Object.hasOwn(flags,k)).length>1)
    throw new Error('Select just one checker');
  return {args, flags};
}
const print = v => process.stdout.write(JSON.stringify(v,null,2)+'\n');
async function main(){
  const {args,flags:f} = parse(process.argv.slice(2));
  const [cmd,arg] = args;
  if(f.help || cmd==='help' || (!cmd&&!f.version)) return console.log(help);
  if(f.version || cmd==='version') return console.log(VERSION);
  if(cmd==='ui' && !f.project) {
    // Desktop users can select a local project without typing a command.
    const file=join(dirname(entry),'..','project.txt');
    const chosen=await readFile(file,'utf8').catch(e=>{if(e.code!=='ENOENT')throw e;return ''});
    if(chosen.trim()){
      if(!isAbsolute(chosen.trim())) throw new Error('Use an absolute project path in project.txt');
      f.project=chosen.trim();
    }
  }
  let folder=resolve(f.project||sample),manifest=f.manifest;
  if(folder.toLowerCase().endsWith('.project.json')){manifest=basename(folder);folder=dirname(folder);}
  if(f.workspace!==undefined&&!/^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$/.test(f.workspace)) throw new Error('Invalid workspace ID');
  const photoPreview=Boolean(f['photo-preview']);
  if(photoPreview && (!f.workspace || !['mcp','config'].includes(cmd) ||
      f['read-only'] || f.portable || f.rustudio || f.engine))
    throw new Error('Photo previews require a writable native MCP session scoped to one workspace.');
  const ws = new Workspace(folder,{ manifest, engine:f.portable?false:f.engine, rojo:f.rojo, rustudio:f.rustudio });
  function clientConfig(){
    const config=[entry,'mcp','--project',ws.root];
    for(const [name,value] of Object.entries({manifest,workspace:f.workspace,engine:f.engine,rojo:f.rojo,rustudio:f.rustudio}))
      if(value!==undefined)config.push('--'+name,value);
    if(photoPreview)config.push('--photo-preview');
    if(f.portable)config.push('--portable');
    if(f['read-only'])config.push('--read-only');
    return {command:process.execPath,args:config};
  }
  if(cmd==='config')return print({mcpServers:{bloodstudio:clientConfig()}});
  if(cmd==='mcp'){
    // A stdio client may supply anonymous socket pairs. If Node cannot infer
    // their stream type it creates placeholder streams. Use the same inherited
    // descriptors in that case. Real pipes and terminal streams stay untouched.
    const input=process.stdin.constructor.name==='Readable' && fstatSync(0).isSocket()
      ?createReadStream(null,{fd:0,autoClose:false}):process.stdin;
    const output=process.stdout.constructor.name==='Writable' && fstatSync(1).isSocket()
      ?createWriteStream(null,{fd:1,autoClose:false}):process.stdout;
    return runServer(ws,{scope:f.workspace,photoPreview,readOnly:f['read-only']},input,output);
  }
  if(cmd==='ui'){
    if(f.workspace||f['read-only'])throw new Error('For a restricted session use mcp instead of ui');
    const {serve}=await import('./ui.mjs');
    const {url,server}=await serve(ws,{entry,client:clientConfig()});
    console.log('BloodStudio · '+url+'\nKeep this window open. Ctrl+C stops the local server.');
    if(!f['no-open']){
      const [bin,...args]=process.platform==='win32'?['rundll32.exe','url.dll,FileProtocolHandler',url]:
        process.platform==='darwin'?['open',url]:['xdg-open',url];
      const child=spawn(bin,args,{stdio:'ignore',windowsHide:true});
      child.on('error',()=>console.error('Open the address above in your browser.'));
    }
    const stop=()=>{server.close();server.closeAllConnections?.();};
    process.once('SIGINT',stop);process.once('SIGTERM',stop);
    return;
  }
  const options=f.workspace?{workspace:f.workspace}:{};
  if(f['read-only']&&!['list','workspaces','read'].includes(cmd))throw new Error('Read-only session');
  if(f.workspace&&['fork','workspaces'].includes(cmd))throw new Error('Remove --workspace for this command');
  switch(cmd){
    case 'workspaces':return print(await ws.run('list_workspaces',{}));
    case 'fork':if(!arg)throw new Error('Specify a new workspace ID');return print(await ws.run('fork_project',{id:arg}));
    case 'list':return print(await ws.run('list_scripts',options));
    case 'read':if(!arg)throw new Error('Specify a script path');return print(await ws.run('read_script',{...options,path:arg}));
    case 'edit':{
      if(!arg||!f.find||f.replace===undefined)throw new Error('Specify a path, --find and --replace');
      const current=await ws.run('read_script',{...options,path:arg});
      if(f['expected-file'] && current.content!==await readFile(f['expected-file'],'utf8'))throw new Error('File no longer matches the expected version');
      return print(await ws.run('edit_script',{...options,path:arg,find:f.find,replace:f.replace}));
    }
    case 'photo':{
      if(args.length!==3)throw new Error('Specify source and output photo IDs without extensions');
      const recipe={...options,source:arg,output:args[2],format:f.format,title:f.title};
      for(const key of Object.keys(photoSettings)){
        if(f[key]===undefined)continue;
        if(!/^-?\d{1,3}$/.test(f[key]))throw new Error('Expected an integer for --'+key);
        recipe[key]=Number(f[key]);
      }
      return print(await ws.run('render_photo',recipe));
    }
    case 'build':return print(await ws.run('build_place',options));
    default:throw new Error('Unknown command. Use --help.');
  }
}
main().catch(e=>{console.error('BloodStudio · '+e.message);process.exitCode=1;});
