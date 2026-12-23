const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(path.join(__dirname,'..','preview.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const canvas=new Proxy({}, {get:()=>()=>{},set:()=>true});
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
assert.ok(true);
console.log('Browser preview logic checks passed.');
