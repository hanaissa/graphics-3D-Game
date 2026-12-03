import fs from 'node:fs/promises';
import crypto from 'node:crypto';
import {fileURLToPath} from 'node:url';
const root=fileURLToPath(new URL('.',import.meta.url));
const text=await fs.readFile(root+'logs/interactive.csv','utf8');
const lines=text.trim().split(/\r?\n/),header=lines.shift().split(',');
const rows=lines.map(l=>l.split(',')).filter(v=>v.length===header.length).map(v=>Object.fromEntries(header.map((h,i)=>[h,Number(v[i])])));
const results=[];function check(name,ok,detail){results.push({name,status:ok?'PASS':'FAIL',detail});}
const distance=(a,b,cols)=>Math.hypot(...cols.map(k=>a[k]-b[k]));
check('all rendered view/projection matrices finite',rows.every(r=>r.finite===1),{frames:rows.length});
for(let mode=1;mode<=6;mode++)for(const replay of [0,1]){
 const subset=rows.filter(r=>r.mode===mode&&r.replay===replay);let mask=subset.reduce((m,r)=>m|r.keys,0);
 check(`mode ${mode} ${replay?'simulated holds':'Windows taps'} eight input keys`,mask===255,{mask,frames:subset.length});
}
let worstMove=0,moveFrames=0;
for(let i=1;i<rows.length;i++){
 let a=rows[i-1],b=rows[i];if(a.mode!==b.mode||a.replay!==b.replay||b.step!==a.step||!b.keys)continue;
 let x=((b.keys&8)?1:0)-((b.keys&2)?1:0),z=((b.keys&4)?1:0)-((b.keys&1)?1:0),n=Math.hypot(x,z);if(!n)continue;
 let error=Math.hypot((b.px-a.px)-x/n*4*b.dt,(b.pz-a.pz)-z/n*4*b.dt);
 worstMove=Math.max(worstMove,error);moveFrames++;
}
check('movement is 4 units/sec times sampled dt',worstMove<0.0001,{worstError:worstMove,moveFrames});
const first=rows.filter(r=>r.mode===1);
check('first person exact eye height',first.every(r=>Math.abs(r.cy-r.py-1.6)<0.00001&&Math.abs(r.cx-r.px)<0.00001&&Math.abs(r.cz-r.pz)<0.00001),{frames:first.length});
const third=rows.filter(r=>r.mode===2);
const radiusError=Math.max(...third.map(r=>Math.abs(Math.hypot(r.cx-r.px,r.cy-r.py-1.2,r.cz-r.pz)-6)));
check('third person orbit radius stable',radiusError<0.0001,{maxRadiusError:radiusError,frames:third.length});
let drift=0,stationary=0;
for(let i=1;i<rows.length;i++){let a=rows[i-1],b=rows[i];if(a.mode===2&&b.mode===2&&!a.keys&&!b.keys&&a.step===b.step&&distance(a,b,['px','py','pz'])<1e-8){drift=Math.max(drift,distance(a,b,['cx','cy','cz']));stationary++;}}
check('third person stationary updates do not drift',drift<1e-6,{maxDrift:drift,stationaryFrames:stationary});
let focusEntries=[];for(let i=1;i<rows.length;i++)if(rows[i].mode===6&&rows[i-1].mode!==6)focusEntries.push(rows[i]);
check('focus centers target when mode entered',focusEntries.every(r=>Math.hypot(r.focusX,r.focusY)<0.00001),focusEntries.map(r=>({frame:r.frame,x:r.focusX,y:r.focusY})));
const aspectError=Math.max(...rows.map(r=>Math.abs((r.projY/r.projX)-(r.width/r.height))));
check('projection follows framebuffer aspect ratio',aspectError<0.00001,{aspectError,sizes:[...new Set(rows.map(r=>r.width+'x'+r.height))]});
const shaken=rows.filter(r=>r.shake);const shakeMax=shaken.length?Math.max(...shaken.map(r=>Math.hypot(r.rx-r.cx,r.ry-r.cy,r.rz-r.cz))):null;
check('interactive shake bounded at 0.08',shaken.length>0&&shakeMax<0.0801,{frames:shaken.length,maxOffset:shakeMax});
check('shake off renders base position',rows.filter(r=>!r.shake).every(r=>Math.hypot(r.rx-r.cx,r.ry-r.cy,r.rz-r.cz)<1e-6));
for(const name of ['08-shake-off-before','09-shake-on-a','10-shake-on-b','11-shake-off-after','12-before-views','13-after-views','17-reset','18-reset-reference']){
 try{const b=await fs.readFile(root+'screenshots/'+name+'-0.png');results.push({name,status:'EVIDENCE',sha256:crypto.createHash('sha256').update(b).digest('hex')});}catch{}
}
for(const [label,a,b,same] of [
 ['shake off identical screenshot','08-shake-off-before','11-shake-off-after',true],
 ['shake samples visibly change pixels','09-shake-on-a','10-shake-on-b',false],
 ['navigation restored identical screenshot','12-before-views','13-after-views',true],
 ['reset identical screenshot','17-reset','18-reset-reference',true]
]){const ba=await fs.readFile(root+'screenshots/'+a+'-0.png'),bb=await fs.readFile(root+'screenshots/'+b+'-0.png');check(label,ba.equals(bb)===same);}
let dts=rows.map(r=>r.dt).sort((a,b)=>a-b);
const output={results,timing:{medianDt:dts[Math.floor(dts.length/2)],p99Dt:dts[Math.floor(dts.length*.99)],maxDt:dts.at(-1)},frames:rows.length};
await fs.writeFile(root+'logs/analysis.json',JSON.stringify(output,null,2));
console.log(JSON.stringify(output,null,2));
