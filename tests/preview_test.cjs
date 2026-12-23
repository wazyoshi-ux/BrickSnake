const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(path.join(__dirname,'..','preview.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const rectangles=[],labels=[];
const canvas=new Proxy({}, {get:(_,key)=>key==='fillRect'?(...args)=>rectangles.push(args):
  key==='fillText'?(s)=>labels.push(s):()=>{},set:()=>true});
const element={getContext:()=>canvas};
class Audio { play(){return Promise.resolve()} pause(){} }
class Image { constructor(){this.complete=false} }
const context={document:{getElementById:()=>element,querySelectorAll:()=>[]},
  Audio,Image,localStorage:{getItem:()=>null,setItem:()=>{}},
  performance:{now:()=>0},requestAnimationFrame:()=>{},addEventListener:()=>{},Math};
vm.createContext(context); vm.runInContext(script,context);
vm.runInContext(`
  confirm(); if(screen!=='run') throw Error('start');
  move(3); if(pending!==null) throw Error('reverse');
  move(0); step(); if(body[0][1]!==7) throw Error('turn');
  food=[8,6]; step(); if(score!==10||body.length!==5) throw Error('eat');
  back(); if(screen!=='pause') throw Error('pause');
  confirm(); if(screen!=='run') throw Error('resume');
  draw();
`,context);
assert.deepEqual(labels.filter(s=>['SCORE','BEST','LEVEL','LENGTH'].includes(s)),['SCORE','BEST','LEVEL','LENGTH']);
assert.ok(rectangles.some(([x,y,w,h])=>x===0&&y===32&&w===32&&h===28),'Top-left cell');
assert.ok(rectangles.some(([x,y,w,h])=>x===608&&y===452&&w===32&&h===28),'Bottom-right cell');
assert.ok(!labels.includes('GAMEPLAY'),'No external gameplay caption');
vm.runInContext(`
  dir=1; pending=null; body[0]=[19,8]; step();
  if(screen!=='dying'||flash<=0||!particles.length) throw Error('death effect starts');
  confirm(); back(); move(0);
  if(screen!=='dying') throw Error('input during death');
  frame(16);
  if(screen!=='dying') throw Error('menu appeared early');
  for(let t=32;t<=1200;t+=16) frame(t);
  if(screen!=='end'||particles.length||flash>0) throw Error('menu must wait for effects');
`,context);
console.log('Browser preview logic checks passed.');
