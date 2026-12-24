// Original art and chiptune score for Brick Snake. Requires only Node.js.
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');
const root = path.resolve(__dirname, '..');
const spritesDir = path.join(root, 'assets', 'sprites');
const soundsDir = path.join(root, 'assets', 'sounds');
fs.mkdirSync(spritesDir, { recursive: true });
fs.mkdirSync(soundsDir, { recursive: true });

// Index zero is transparent. All sprites share this 16-color palette.
const palette = [
  '00000000','172b31ff','24554bff','318a62ff','50c77aff','92e889ff',
  'd6f6adff','f7f3d4ff','293743ff','ff6555ff','c83c4aff','ffb36aff',
  'ffdb72ff','b676e8ff','704ab5ff','63d9e8ff'
].map(s => Buffer.from(s, 'hex'));
function canvas() {
  const pixels = new Uint8Array(256);
  function dot(x,y,c) { if(x>=0&&x<16&&y>=0&&y<16) pixels[y*16+x]=c; }
  function box(x,y,w,h,c) { for(let j=y;j<y+h;j++) for(let i=x;i<x+w;i++) dot(i,j,c); }
  function ellipse(cx,cy,rx,ry,c) {
    for(let y=0;y<16;y++) for(let x=0;x<16;x++)
      if(((x-cx)/rx)**2+((y-cy)/ry)**2<=1) dot(x,y,c);
  }
  return {pixels,dot,box,ellipse};
}
const head=canvas();
head.box(12,9,3,2,9); head.dot(15,8,9); head.dot(15,11,9);
head.ellipse(7,7.5,7.4,7.1,1);
head.ellipse(7,7.5,6.4,6.1,3);
head.ellipse(7,6.4,5.7,4.8,4);
head.box(3,4,4,2,5); head.box(5,3,4,1,6);
head.ellipse(10,5.5,2.2,2.5,1); head.ellipse(10,5.5,1.6,1.9,7);
head.box(11,5,1,2,8); head.dot(11,4,7); head.dot(13,9,1);
head.box(8,11,4,1,2); head.dot(4,8,5); head.dot(6,10,5);
const body=canvas();
body.ellipse(7.5,7.5,7.5,7.5,1);
body.ellipse(7.5,7.5,6.6,6.6,3);
body.ellipse(7.5,6.6,6,5.6,4);
body.box(4,4,4,2,5); body.box(6,3,3,1,6);
body.box(7,8,2,2,3); body.dot(6,9,3); body.dot(9,9,3);
const apple=canvas();
apple.box(7,1,2,5,2); apple.box(9,1,4,2,3); apple.box(10,1,3,1,5);
apple.ellipse(5.5,8.3,4.5,5.7,1); apple.ellipse(10,8.3,4.5,5.7,1);
apple.ellipse(5.5,8.2,3.7,4.9,10); apple.ellipse(10,8.2,3.7,4.9,10);
apple.ellipse(7.5,7.5,5.7,4.5,9); apple.box(4,5,2,2,11); apple.dot(3,7,11);
apple.box(7,13,2,1,10);
const gem=canvas();
for(let y=1;y<15;y++) {
  let half=y<5?y+2:Math.floor((15-y)*0.68)+1;
  gem.box(8-half,y,half*2,1,1);
  if(y>1&&y<14) gem.box(9-half,y,Math.max(1,half*2-2),1,14);
}
gem.box(5,4,5,2,13); gem.box(6,3,3,2,7);
gem.box(6,6,3,3,13); gem.box(7,9,2,3,15);
const coin=canvas();
coin.ellipse(7.5,7.5,7,7.4,1); coin.ellipse(7.5,7.5,6.2,6.5,11);
coin.ellipse(7.5,7,5.3,5.7,12); coin.ellipse(7.5,7,3.9,4.8,11);
coin.box(7,3,2,8,12); coin.box(5,5,1,3,7); coin.dot(6,3,7);
const strawberry=canvas();
strawberry.ellipse(8,9.6,6,5.6,1); strawberry.ellipse(8,9.6,5,4.7,9);
strawberry.ellipse(10.5,11,2.6,2.4,10);
strawberry.box(4,3,8,2,3); strawberry.box(5,2,6,2,4);
strawberry.box(3,4,3,2,3); strawberry.box(10,4,3,2,3);
strawberry.box(7,1,2,2,5);
for(const [x,y] of [[5,7],[8,7],[11,7],[6,10],[9,10],[12,10],[7,13],[10,13]]) strawberry.dot(x,y,7);
const cherry=canvas();
cherry.box(7,1,1,7,2); cherry.box(3,3,5,1,3); cherry.box(9,4,3,1,2);
cherry.box(10,5,1,4,2); cherry.box(8,1,5,2,4); cherry.box(9,2,4,1,5);
cherry.ellipse(4.8,11,4,4,1); cherry.ellipse(4.8,11,3.2,3.2,9);
cherry.ellipse(11,11.5,4,4,1); cherry.ellipse(11,11.5,3.2,3.2,10);
cherry.dot(3,9,7); cherry.dot(4,9,7); cherry.dot(9,10,7); cherry.dot(10,10,7);
const orange=canvas();
orange.ellipse(8,9.5,6.8,6,1); orange.ellipse(8,9.5,5.9,5.1,11);
orange.ellipse(6.5,7.5,2.6,2.2,12); orange.dot(5,6,7); orange.dot(6,6,7);
orange.box(7,2,2,2,2); orange.box(5,2,5,2,3); orange.box(9,1,4,2,4);
orange.box(10,3,2,1,5);
const banana=canvas();
for(let x=2;x<=13;x++) {
  const t=(x-7.5)/5.5, y=Math.round(9.5-4*t*t), thick=Math.abs(t)>0.85?2:Math.abs(t)>0.5?3:4;
  banana.box(x,y-1,1,thick+2,1); banana.box(x,y,1,thick,12); banana.box(x,y,1,1,7);
}
for(let x=2;x<=13;x++) {
  const t=(x-7.5)/5.5, y=Math.round(9.5-4*t*t);
  banana.dot(x,y+(Math.abs(t)>0.85?2:Math.abs(t)>0.5?3:4),1);
}
banana.dot(2,5,8); banana.dot(3,6,8); banana.dot(13,5,8); banana.dot(12,6,8);
const grapes=canvas();
grapes.box(7,1,1,4,2); grapes.box(4,2,5,2,4); grapes.box(8,1,4,2,3);
const berries=[[8,5],[5,7],[11,7],[8,8],[4,10],[8,11],[12,10],[6,13],[10,13]];
for(const [x,y] of berries) grapes.ellipse(x,y,2.1,2.1,1);
for(const [x,y] of berries) grapes.ellipse(x,y,1.5,1.5,14);
for(const [x,y] of berries) grapes.dot(x-1,y-1,13);
const watermelon=canvas();
for(let y=3;y<=14;y++) {
  const k=Math.sqrt(Math.max(0,1-((y-3)/11.5)**2));
  const outer=Math.floor(k*7), rim=Math.floor(k*5.6), flesh=Math.floor(k*4.7);
  watermelon.box(8-outer,y,outer*2+1,1,1);
  watermelon.box(8-outer+1,y,outer*2-1,1,3);
  if(y>=5) watermelon.box(8-rim,y,rim*2+1,1,7);
  if(y>=6) watermelon.box(8-flesh,y,flesh*2+1,1,9);
}
for(const [x,y] of [[6,9],[10,9],[8,12],[5,7],[11,7]]) watermelon.dot(x,y,1);
const lemon=canvas();
lemon.ellipse(8,8,6.5,4.8,1); lemon.ellipse(8,8,5.6,4,12);
lemon.dot(1,8,1); lemon.dot(14,8,1); lemon.dot(2,8,12); lemon.dot(13,8,12);
lemon.box(5,5,3,1,7); lemon.dot(5,6,7);
lemon.box(10,2,4,2,3); lemon.box(7,3,3,1,4);
// Indices 0..1 are the snake, 2..11 are the rotating food items.
const sprites=[['head',head],['body',body],
  ['apple',apple],['strawberry',strawberry],['cherry',cherry],['orange',orange],
  ['banana',banana],['grapes',grapes],['watermelon',watermelon],['lemon',lemon],
  ['gem',gem],['coin',coin]];

function crc32(buf) {
  let c=0xffffffff;
  for(const b of buf) { c^=b; for(let k=0;k<8;k++) c=(c>>>1)^((c&1)?0xedb88320:0); }
  return (c^0xffffffff)>>>0;
}
function chunk(type,data) {
  const t=Buffer.from(type), out=Buffer.alloc(data.length+12);
  out.writeUInt32BE(data.length); t.copy(out,4); data.copy(out,8);
  out.writeUInt32BE(crc32(Buffer.concat([t,data])),8+data.length); return out;
}
function png(pixels) {
  const ihdr=Buffer.alloc(13); ihdr.writeUInt32BE(16); ihdr.writeUInt32BE(16,4);
  ihdr[8]=8; ihdr[9]=6;
  const raw=Buffer.alloc(16*(1+16*4));
  for(let y=0;y<16;y++) for(let x=0;x<16;x++)
    palette[pixels[y*16+x]].copy(raw,y*65+1+x*4);
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',ihdr),
    chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);
}
let header='#ifndef BRICK_SPRITES_H\n#define BRICK_SPRITES_H\n';
header+='static const unsigned char sprite_palette[16][4] = {\n'+
  palette.map(p=>'{'+[...p].join(',')+'}').join(',\n')+'\n};\n';
header+='/* 0 head, 1 body, 2 apple, 3 strawberry, 4 cherry, 5 orange, 6 banana,\n   7 grapes, 8 watermelon, 9 lemon, 10 gem, 11 coin */\n';
header+='static const unsigned char sprite_pixels[12][256] = {\n';
header+=sprites.map(([name,c])=>{
  fs.writeFileSync(path.join(spritesDir,name+'.png'),png(c.pixels));
  return '{'+[...c.pixels].join(',')+'}';
}).join(',\n')+'\n};\n#endif\n';
fs.writeFileSync(path.join(root,'src','sprites.h'),header);

const rate=22050;
function wav(name,samples) {
  const out=Buffer.alloc(44+samples.length*2);
  out.write('RIFF'); out.writeUInt32LE(out.length-8,4); out.write('WAVEfmt ',8);
  out.writeUInt32LE(16,16); out.writeUInt16LE(1,20); out.writeUInt16LE(1,22);
  out.writeUInt32LE(rate,24); out.writeUInt32LE(rate*2,28); out.writeUInt16LE(2,32);
  out.writeUInt16LE(16,34); out.write('data',36); out.writeUInt32LE(samples.length*2,40);
  for(let i=0;i<samples.length;i++) out.writeInt16LE(Math.round(Math.max(-1,Math.min(1,samples[i]))*30000),44+i*2);
  fs.writeFileSync(path.join(soundsDir,name+'.wav'),out);
}
const hz=n=>440*2**((n-69)/12);
function tone(t,f,kind) {
  const p=(t*f)%1;
  if(kind==='tri') return 1-4*Math.abs(p-0.5);
  if(kind==='square') return p<0.25?0.8:-0.35;
  return Math.sin(2*Math.PI*p);
}
function noteInto(out,start,duration,n,amp,kind) {
  const at=Math.floor(start*rate), count=Math.floor(duration*rate), f=hz(n);
  for(let i=0;i<count&&at+i<out.length;i++) {
    const t=i/rate, env=Math.min(1,t/0.008,(duration-t)/0.035)*Math.exp(-t*2.5);
    out[at+i]+=amp*env*tone(t,f,kind);
  }
}
function effect(name,notes) {
  const duration=notes.reduce((a,n)=>a+n[1],0)+0.04;
  const out=new Float64Array(Math.ceil(duration*rate)); let t=0;
  for(const [n,d] of notes) { noteInto(out,t,d,n,0.48,'tri'); t+=d; }
  wav(name,out);
}
effect('select',[[76,0.07]]);
effect('eat',[[79,0.075],[86,0.12]]);
effect('level',[[72,0.08],[76,0.08],[79,0.08],[84,0.19]]);
effect('crash',[[55,0.13],[51,0.13],[46,0.26]]);
effect('start',[[62,0.08],[69,0.08],[74,0.16]]);
// Eight bars of original D minor music, with a bass line and offbeat arpeggios.
const beat=60/128, duration=32*beat;
const music=new Float64Array(Math.round(duration*rate));
const chords=[[50,57,62,65],[46,53,58,62],[48,55,60,64],[45,52,57,61],
              [50,57,62,65],[46,53,58,62],[43,50,55,58],[45,52,57,61]];
const melody=[[74,0,77,76,74,0,69,72],[70,0,74,72,70,0,65,69],
              [72,0,76,74,72,0,67,71],[69,0,73,76,73,0,69,0],
              [74,77,81,79,77,74,69,72],[70,74,77,76,74,70,65,69],
              [67,70,74,72,70,67,62,65],[69,73,76,73,69,67,64,61]];
for(let bar=0;bar<8;bar++) {
  const t=bar*4*beat, chord=chords[bar];
  for(let k=0;k<4;k++) {
    noteInto(music,t+k*beat,beat*0.83,chord[k%2?1:0]-12,0.14,'tri');
    noteInto(music,t+(k+0.5)*beat,beat*0.40,chord[2+k%2],0.065,'square');
  }
  for(let k=0;k<8;k++) if(melody[bar][k])
    noteInto(music,t+k*beat/2,beat*0.45,melody[bar][k],0.13,'tri');
}
wav('music',music);
console.log('Generated 12 sprites, 5 effects and one music loop.');
