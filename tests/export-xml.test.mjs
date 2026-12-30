// SPDX-License-Identifier: GPL-3.0-only
import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';
const read=p=>readFileSync(new URL('../'+p,import.meta.url),'utf8');
const env={window:{}};
runInNewContext(read('agents/export-xml.js'),env);
const project=JSON.parse(read('examples/JumpLab/JumpLab.project.json'));
const scripts=Object.fromEntries(['Jump.server.luau','TrailGuide.client.luau','Victory.server.luau'].map(p=>[p,read('examples/JumpLab/'+p)]));
const emit=s=>env.window.jumpLabXML(project,s);
test('offline export contains all Jump Lab objects, positions and colors',()=>{
  const xml=emit(scripts);
  assert.equal(xml.match(/<Item class=/g).length,9);
  assert.equal(xml.match(/name="Source"/g).length,3);
  assert.ok(xml.includes('<Y>16</Y><Z>-26</Z>'));
  for(const n of [2045532,3069163,16746288])assert.ok(xml.includes('>'+n+'</Color3uint8>'));
});
test('source changes are escaped as text, invalid XML and missing inputs fail',()=>{
  const change=value=>emit({...scripts,'Jump.server.luau':value});
  assert.ok(change(']]><x>&').includes(']]&gt;&lt;x&gt;&amp;'));
  assert.throws(()=>change('\x01'));
  assert.throws(()=>emit({}));
});
