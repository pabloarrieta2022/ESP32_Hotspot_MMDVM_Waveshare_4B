const assert=require('node:assert/strict'),{createCodecs,queuePush,hex}=require('./relay.cjs');
(async()=>{const c=await createCodecs();try{
 const p=Buffer.alloc(320);for(let i=0;i<160;i++)p.writeInt16LE(Math.round(9000*Math.sin(i*.22)),i*2);
 for(const [mask,type,len] of [[4,1,8],[1,3,11]]){
  if(!(c.tx&mask))continue;
  await c.resetTx();const e=await c.encode(type,p.toString('hex'));assert(hex(e,len));const out=await c.decode(type,Buffer.from(e,'hex'));assert.equal(out.length,1);assert(hex(out[0],320));console.log('PASS codec',type,'actual codec round trip (synthetic signal)');
 }
 let q=[];queuePush(q,[1,2,3,4],3);assert.deepEqual(q,[2,3,4]);assert.equal(await c.encode(1,'garbage'),null);console.log('PASS queue bounds and invalid PCM');
}finally{c.close()}})().catch(e=>{console.error(e);process.exit(1)});
