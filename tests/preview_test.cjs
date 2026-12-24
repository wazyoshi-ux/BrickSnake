const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(path.join(__dirname,'..','preview.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const rectangles=[],labels=[],drawnImages=[];
const canvas=new Proxy({}, {get:(_,key)=>key==='fillRect'?(...args)=>rectangles.push(args):
  key==='fillText'?(s)=>labels.push(s):key==='drawImage'?(im)=>drawnImages.push(im.src):()=>{},set:()=>true});
const element={getContext:()=>canvas};
class Audio { play(){return Promise.resolve()} pause(){} }
class Image { constructor(){this.complete=true;this.naturalWidth=16} }
const context={document:{getElementById:()=>element,querySelectorAll:()=>[],
  createElement:()=>({getContext:()=>canvas,width:0,height:0})},
  Audio,Image,localStorage:{getItem:()=>null,setItem:()=>{}},
  performance:{now:()=>0},requestAnimationFrame:()=>{},addEventListener:()=>{},Math};
vm.createContext(context); vm.runInContext(script,context);
vm.runInContext(`
  confirm(); if(screen!=='run') throw Error('start');
  move(3); if(pending!==null) throw Error('reverse');
  move(0); step(); if(body[0][1]!==7) throw Error('turn');
  food=[8,6]; step(); if(score!==10||body.length!==5) throw Error('eat');
  reset(); screen='run'; food=[0,0];
  move(0); move(3); if(pending!==0||turns.length!==2) throw Error('queue');
  step(); if(dir!==0||body[0][1]!==7) throw Error('queue step 1');
  step(); if(dir!==3||body[0][0]!==7||body[0][1]!==7) throw Error('queue step 2');
  if(turns.length!==0||pending!==null) throw Error('queue drained');
  if(interval()!==130) throw Error('interval');
  back(); if(screen!=='pause') throw Error('pause');
  confirm(); if(screen!=='run') throw Error('resume');
  draw();
`,context);
assert.deepEqual(labels.filter(s=>['SCORE','BEST','LEVEL','LENGTH'].includes(s)),['SCORE','BEST','LEVEL','LENGTH']);
assert.ok(rectangles.some(([x,y,w,h])=>x===0&&y===32&&w===32&&h===32),'Top-left square cell');
assert.ok(rectangles.some(([x,y,w,h])=>x===608&&y===448&&w===32&&h===32),'Bottom-right square cell');
assert.ok(!labels.includes('GAMEPLAY'),'No external gameplay caption');
assert.ok(drawnImages.some(s=>s.endsWith('head.png')),'Head sprite is drawn');
assert.ok(!drawnImages.some(s=>s.endsWith('body.png')),'Body uses a continuous silhouette');
vm.runInContext(`
  dir=1; pending=null;turns=[]; body[0]=[19,8]; step();
  if(screen!=='dying'||flash<=0||!particles.length) throw Error('death effect starts');
  confirm(); back(); move(0);
  if(screen!=='dying') throw Error('input during death');
  frame(16);
  if(screen!=='dying') throw Error('menu appeared early');
  for(let t=32;t<=1200;t+=16) frame(t);
  if(screen!=='end'||particles.length||flash>0) throw Error('menu must wait for effects');
  screen='run'; body=[];
  for(let x=COLS-2;x>=0;x--) body.push([x,0]);
  for(let y=1;y<ROWS;y++) {
    if(y%2) for(let x=0;x<COLS;x++) body.push([x,y]);
    else for(let x=COLS-1;x>=0;x--) body.push([x,y]);
  }
  dir=1; pending=null;turns=[]; food=[COLS-1,0]; score=foods=0; step();
  if(screen!=='win'||body.length!==COLS*ROWS) throw Error('full square board');
  screen='run'; body=[[8,ROWS-1],[8,ROWS-2]]; dir=2; pending=null;turns=[]; step();
  if(screen!=='dying') throw Error('bottom boundary');
  if(themeStart<0||themeStart>=themes.length) throw Error('theme start');
  for(let k=0;k<themes.length;k++) {
    foods=k*10;
    if(theme()!==themes[(themeStart+k)%themes.length]) throw Error('theme every 10 foods');
  }
  foods=0;
  if(!skins.includes(skin)||!headCanvas||headCanvas.src!=='assets/sprites/head.png') throw Error('skin');
  const beforeSkin=skin;
  screen='pause'; menu=0; confirm();
  if(skin!==beforeSkin) throw Error('skin changed on resume');
  randomizeSkin();
  if(!skins.includes(skin)) throw Error('skin random');
  if(itemNames.length!==10) throw Error('item count');
  screen='run'; body=[[8,8],[7,8]]; food=[0,0];
`,context);
for(const [k,name] of vm.runInContext('itemNames',context).entries()) {
  const before=drawnImages.length;
  vm.runInContext(`foods=${k};draw();`,context);
  assert.ok(drawnImages.slice(before).includes('assets/sprites/'+name+'.png'),'Item sprite '+name);
}
console.log('Browser preview logic checks passed.');
