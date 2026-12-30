// SPDX-License-Identifier: GPL-3.0-only
// Refresh the animation with the same measurements shown in the public report.
import { readFileSync } from 'node:fs';
const read = file => JSON.parse(readFileSync(new URL('../results/'+file+'.json',import.meta.url)));
const live = read('agent-live'), {rows} = read('agent-linux');
const agent = id => live.samples.find(s=>s.workspace===id);
const cases = tool => [1,2,4,8,16].map(n=>rows.find(r=>r.workers===n && r.tool===tool));
const series = (name,values) => {
  if(!values.every(Number.isFinite))throw Error('Missing measurements');
  console.log('const double '+name+'[] = {'+values.join(', ')+'};');
};
const agents = ['jump','hud','finish'].map(agent);
if(live.wall_ms > 6900 || agents.some(a=>a.result.verification!=='bloodstudio') ||
    rows.some(r=>r.failures || r.samples!==320)) throw Error('Review the edit, score and subtitles before rendering.');
series('finished',agents.map(a=>a.finish_ms/1000));
series('elapsed',agents.map(a=>a.elapsed_ms/1000));
for(const [tool,name] of [['bloodstudio','blood'],['rustudio','rust']]){
  const data=cases(tool);
  series(name+'Rate',data.map(d=>d.throughput_per_s));
  series(name+'RSS',data.map(d=>d.peak_rss_mib));
}
