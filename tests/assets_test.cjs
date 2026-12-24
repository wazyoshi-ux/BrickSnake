const fs=require('fs'), path=require('path'), assert=require('assert');
const root=path.resolve(__dirname,'..');
const spriteNames=['head','body','apple','strawberry','cherry','orange','banana',
  'grapes','watermelon','lemon','gem','coin'];
const header=fs.readFileSync(path.join(root,'src','sprites.h'),'utf8');
assert.ok(header.includes('sprite_pixels['+spriteNames.length+'][256]'),'Sprite pixel table size');
for(const name of spriteNames) {
  const b=fs.readFileSync(path.join(root,'assets','sprites',name+'.png'));
  assert.equal(b.subarray(0,8).toString('hex'),'89504e470d0a1a0a');
  assert.equal(b.readUInt32BE(16),16); assert.equal(b.readUInt32BE(20),16);
}
for(const name of ['select','eat','level','crash','start','music']) {
  const b=fs.readFileSync(path.join(root,'assets','sounds',name+'.wav'));
  assert.equal(b.toString('ascii',0,4),'RIFF');
  assert.equal(b.toString('ascii',8,12),'WAVE');
  assert.equal(b.readUInt16LE(20),1);
  assert.equal(b.readUInt16LE(22),1);
  assert.equal(b.readUInt32LE(24),22050);
  assert.equal(b.readUInt16LE(34),16);
  assert.equal(b.readUInt32LE(40),b.length-44);
}
console.log('All sprite and WAV asset checks passed.');
