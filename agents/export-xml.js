// SPDX-License-Identifier: GPL-3.0-only
// Only the embedded Jump Lab manifest is supported. Game scripts are text.
window.jumpLabXML = function jumpLabXML(manifest, scripts) {
  const tree = manifest.tree;
  const xml = ['<roblox version="4">'];
  let id = 0;
  const string = s => {
    if (typeof s !== 'string' || /[\u0000-\u0008\u000b\u000c\u000e-\u001f\ufffe\uffff\ud800-\udfff]/u.test(s))
      throw new Error('Missing source or unsupported XML character.');
    return s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('\r','&#13;');
  };
  function item(type,name,fields,children) {
    xml.push('<Item class="'+type+'" referent="'+(id++)+'"><Properties>',
      '<string name="Name">'+string(name)+'</string>',fields,'</Properties>');
    children?.();
    xml.push('</Item>');
  }
  function script(name,type,file) {
    const run = type==='Script' ? '<token name="RunContext">0</token>' : '';
    item(type,name,run+'<string name="Source">'+string(scripts[file])+'</string>');
  }
  function vector(components,values) {
    if (components.length!==values.length || !values.every(Number.isFinite)) throw new Error('Invalid vector');
    return components.map((key,i)=>'<'+key+'>'+values[i]+'</'+key+'>').join('');
  }
  item('ServerScriptService','ServerScriptService','',()=>{
    for (const name of ['Jump','Victory']) script(name,'Script',tree.ServerScriptService[name].$path);
  });
  item('StarterGui','StarterGui','',()=>script('TrailGuide','LocalScript',tree.StarterGui.TrailGuide.$path));
  item('Workspace','Workspace','<bool name="NeedsPivotMigration">false</bool>',()=>{
    for(const name of ['Finish','Start','Step']){
      const p=tree.Workspace[name].$properties;
      const color=p.Color.reduce((n,x)=>n*256+Math.round(x*255),0);
      if(!Number.isInteger(color)||color<0||color>16777215) throw new Error('Invalid color');
      const fields=['<bool name="Anchored">true</bool>',
        '<CoordinateFrame name="CFrame">'+vector('X Y Z R00 R01 R02 R10 R11 R12 R20 R21 R22'.split(' '),p.CFrame)+'</CoordinateFrame>',
        '<Color3uint8 name="Color3uint8">'+color+'</Color3uint8>'];
      if(name==='Start')fields.push('<int name="Duration">0</int><bool name="Neutral">true</bool>');
      if(p.Material==='Neon')fields.push('<token name="Material">288</token>');
      fields.push('<Vector3 name="size">'+vector(['X','Y','Z'],p.Size)+'</Vector3>');
      item(name==='Start'?'SpawnLocation':'Part',name,fields.join(''));
    }
  });
  return xml.join('\n')+'\n</roblox>';
};
