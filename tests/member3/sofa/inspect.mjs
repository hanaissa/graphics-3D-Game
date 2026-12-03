import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
const out=path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Z]:)/i,'$1'));
const asset=path.resolve(out,'../../../assets/scene1/member3/sofa');
const obj=fs.readFileSync(path.join(asset,'Vintage_Striped_Sofa.obj'),'utf8');
const p=[],n=[],uv=[],faces=[],faceObjects=[];let mtllib='',used=new Set(),objects=[];
for(const line of obj.split(/\r?\n/)){const [t,...v]=line.trim().split(/\s+/);if(t==='v')p.push(v.map(Number));if(t==='vn')n.push(v.map(Number));if(t==='vt')uv.push(v.map(Number));if(t==='f'){faces.push(v.map(x=>x.split('/').map(Number)));faceObjects.push(objects.at(-1));}if(t==='mtllib')mtllib=v.join(' ');if(t==='usemtl')used.add(v.join(' '));if(t==='o')objects.push(v.join(' '));}
const opposedByObject={},degenerateUVByObject={};let faceIndex=-1;let invalidIndex=0,nonTriangle=0,nonFinite=0,opposed=0,uvDegenerate=0;
const sub=(a,b)=>a.map((v,i)=>v-b[i]);const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
for(const f of faces){faceIndex++;if(f.length!==3){nonTriangle++;continue;}if(f.some(v=>v.length!==3||v.some((x,i)=>!Number.isInteger(x)||x<1||x>[p.length,uv.length,n.length][i]))){invalidIndex++;continue;}const a=p[f[0][0]-1],b=p[f[1][0]-1],c=p[f[2][0]-1],normal=cross(sub(b,a),sub(c,a)),avg=[0,1,2].map(i=>f.reduce((s,v)=>s+n[v[2]-1][i],0));if(normal.reduce((s,v,i)=>s+v*avg[i],0)<-1e-10){opposed++;const name=faceObjects[faceIndex];opposedByObject[name]=(opposedByObject[name]||0)+1;}const u=uv[f[0][1]-1],v=uv[f[1][1]-1],w=uv[f[2][1]-1];if(Math.abs((v[0]-u[0])*(w[1]-u[1])-(v[1]-u[1])*(w[0]-u[0]))<1e-12){uvDegenerate++;const name=faceObjects[faceIndex];degenerateUVByObject[name]=(degenerateUVByObject[name]||0)+1;}}
nonFinite=[...p,...n,...uv].filter(v=>v.some(x=>!Number.isFinite(x))).length;
const mtl=fs.readFileSync(path.join(asset,mtllib),'utf8');const refs=[...mtl.matchAll(/^(map_Kd|norm)\s+(.+)$/gm)].map(m=>({type:m[1],file:m[2].trim()}));
const textures=refs.map(r=>{const b=fs.readFileSync(path.join(asset,r.file));return {...r,width:b.readUInt32BE(16),height:b.readUInt32BE(20)}});
const result={rawPositions:p.length,rawNormals:n.length,rawUVs:uv.length,faces:faces.length,objects:objects.length,mtllib,mtlExists:fs.existsSync(path.join(asset,mtllib)),usedMaterials:[...used],declaredMaterials:[...mtl.matchAll(/^newmtl\s+(.+)$/gm)].map(m=>m[1].trim()),textures,invalidIndex,nonTriangle,nonFinite,opposedFaceNormals:opposed,uvDegenerateTriangles:uvDegenerate,opposedByObject,degenerateUVByObject,uvMin:[0,1].map(i=>Math.min(...uv.map(v=>v[i]))),uvMax:[0,1].map(i=>Math.max(...uv.map(v=>v[i]))),boundsMin:[0,1,2].map(i=>Math.min(...p.map(v=>v[i]))),boundsMax:[0,1,2].map(i=>Math.max(...p.map(v=>v[i]))),hashes:Object.fromEntries(fs.readdirSync(asset).map(f=>[f,crypto.createHash('sha256').update(fs.readFileSync(path.join(asset,f))).digest('hex')]))};
fs.writeFileSync(path.join(out,'inspection.json'),JSON.stringify(result,null,2));console.log(JSON.stringify(result,null,2));

