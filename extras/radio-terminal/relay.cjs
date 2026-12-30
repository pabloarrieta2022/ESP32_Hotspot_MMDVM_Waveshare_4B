'use strict';
// Radio Terminal LAN service. No RF connection of its own, no microphone of the PC.
const fs=require('node:fs'),crypto=require('node:crypto'),{spawn}=require('node:child_process'),readline=require('node:readline'),path=require('node:path');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const hex=(s,n)=>typeof s==='string'&&s.length===n*2&&/^[0-9a-f]*$/i.test(s);
const format={1:8,2:8,3:11,4:9,5:9};
class Worker {
 constructor(command,args=[]){this.child=spawn(command,args,{stdio:['pipe','pipe','inherit']});this.queue=[];this.dead=false;
  const die=()=>{this.dead=true;for(const q of this.queue.splice(0))q.reject(Error('codec worker stopped'));};
  this.child.on('error',die);this.child.on('exit',die);this.child.stdin.on('error',die);readline.createInterface({input:this.child.stdout}).on('line',l=>{const q=this.queue.shift();if(q)q.resolve(l.trim());});
 }
 ask(line){if(this.dead)return Promise.reject(Error('codec worker unavailable'));return new Promise((resolve,reject)=>{const timer=setTimeout(()=>{this.child.kill();reject(Error('codec timeout'));},1000);
  this.queue.push({resolve:v=>{clearTimeout(timer);resolve(v)},reject:e=>{clearTimeout(timer);reject(e)}});this.child.stdin.write(line+'\n');});}
 close(){this.child.kill();}
}
class Wasm {
 constructor(m){this.m=m;this.last={};this.rx=0;
  for(const [n,prefix] of [[3,'imbe'],[4,'dstar'],[5,'ambe']])if(['_in','_out','_reset','_decode'].every(k=>typeof m['_'+prefix+k]==='function'))this.rx|=1<<n;
 }
 decode(codec,data){const m=this.m,prefix={3:'imbe',4:'dstar',5:'ambe'}[codec];if(!(this.rx&(1<<codec))||!prefix)return null;
  if(Date.now()-(this.last[codec]||0)>1000)m['_'+prefix+'_reset']();
  this.last[codec]=Date.now();m.HEAPU8.set(data,m['_'+prefix+'_in']());m['_'+prefix+'_decode'](0);
  const p=m['_'+prefix+'_out']();return Buffer.from(m.HEAPU8.slice(p,p+320));
 }
}
async function loadWasm(file){
 if(!file||!fs.existsSync(file))return null;
 // Only an operator-supplied official voice.js, not arbitrary remote code loaded by this daemon.
 const full=path.resolve(file);let factory;
 try{const exp=require(full);factory=typeof exp==='function'?exp:exp?.default;}catch(e){console.warn('voice.js direct load:',e.message);}
 if(typeof factory!=='function'){
  const vm=require('node:vm'),{createRequire}=require('node:module'),{pathToFileURL}=require('node:url');
  const module={exports:{}};const context={console,Buffer,process,require:createRequire(full),module,exports:module.exports,__filename:full,__dirname:path.dirname(full),WebAssembly,TextDecoder,TextEncoder,URL,fetch,performance,setTimeout,clearTimeout,queueMicrotask};
  context.self=context;context.window=context;context.global=context;context.document={currentScript:{src:pathToFileURL(full).href}};
  vm.runInNewContext(fs.readFileSync(full,'utf8'),context,{filename:full,timeout:5000});
  factory=typeof context.VoiceModule==='function'?context.VoiceModule:typeof module.exports==='function'?module.exports:module.exports.default;
 }
 if(typeof factory!=='function')throw Error('voice.js does not export VoiceModule; see README');
 return new Wasm(await factory({locateFile:n=>path.join(path.dirname(full),n)}));
}
function blocks(buf){if(!Buffer.isBuffer(buf)||buf.length%320)return [];let a=[];for(let p=0;p<buf.length;p+=320)a.push(buf.subarray(p,p+320).toString('hex'));return a;}
function queuePush(q,a,cap){q.push(...a);if(q.length>cap)q.splice(0,q.length-cap);}
async function createCodecs(opts={}){
 const native=new Worker(opts.native||process.env.CODEC_HELPER||'/app/codec_helper');let rx=0,tx=0;
 const caps=await native.ask('CAPS');if(!/^\d+ \d+$/.test(caps))throw Error('Invalid codec capabilities');
 [rx,tx]=caps.split(' ').map(Number);let wasm=null,ambe=null;
 try{wasm=await loadWasm(opts.voice||process.env.VOICE_JS);if(wasm)rx|=wasm.rx;}catch(e){console.warn('voice.js:',e.message);}
 // An optional operator-provided licensed AMBE process must follow the documented E5/D5 protocol.
 if(process.env.AMBE_HELPER){try{ambe=new Worker(process.env.AMBE_HELPER);const c=await ambe.ask('CAPS');if(!/^\d+ \d+$/.test(c))throw Error('Invalid AMBE caps');const [r,t]=c.split(' ').map(Number);rx|=r&32;tx|=t&2;}catch(e){console.warn('AMBE helper:',e.message);if(ambe)ambe.close();ambe=null;}}
 let lastNative=0;
 return {rx,tx,close(){native.close();if(ambe)ambe.close()},async resetTx(){await native.ask('RESET_TX');if(ambe)await ambe.ask('RESET_TX');},
  async decode(c,b){if(!(rx&(1<<c))||!format[c]||b.length%format[c])return [];
   const output=[];for(let i=0;i<b.length;i+=format[c]){
    const data=b.subarray(i,i+format[c]);let pcm=null;
    if(c===4||c===5){
     if(wasm&&(wasm.rx&(1<<c)))pcm=wasm.decode(c,data);
     else if(c===5&&ambe){let h=await ambe.ask('D5 '+data.toString('hex'));if(hex(h,320))pcm=Buffer.from(h,'hex');}
    }else{
     if(Date.now()-lastNative>1000)await native.ask('RESET_RX');lastNative=Date.now();
     let h=await native.ask('D'+c+' '+data.toString('hex'));if(hex(h,c===2?640:320))pcm=Buffer.from(h,'hex');
    }
    if(pcm)output.push(...blocks(pcm));
   }return output;
  },
  async encode(c,h){if(!hex(h,320))return null;let w=c===5?ambe:native;if(!w)return null;let v=await w.ask('E'+c+' '+h);return hex(v,format[c])?v:null;},
 };
}
async function run(){
 const cfg={url:process.env.HOTSPOT_URL,username:process.env.HOTSPOT_USER,password:process.env.HOTSPOT_PASSWORD};
 if(!cfg.url||!cfg.username||!cfg.password)throw Error('Set HOTSPOT_URL, HOTSPOT_USER and HOTSPOT_PASSWORD in .env');
 const base=new URL(cfg.url);if(!['http:','https:'].includes(base.protocol)||base.username||base.password)throw Error('Invalid hotspot URL');
 // Avoid leaking Basic credentials to redirects or public devices.
 if(!/^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.)/.test(base.hostname)&&base.hostname!=='127.0.0.1')throw Error('Use a private IPv4 LAN address');
 const endpoint=new URL('/api/w4b-terminal-io',base), codec=await createCodecs();
 console.log('Radio Terminal ready. RX mask',codec.rx,'TX mask',codec.tx,'; physical PTT only.');
 const auth='Basic '+Buffer.from(cfg.username+':'+cfg.password).toString('base64');
 let id=crypto.randomBytes(4).readUInt32LE()||1,seq=0,since=0,sid=0,pcm=[],enc=[],lastError='',lastErrorAt=0;
 const stop=()=>{codec.close();process.exit(0)};process.on('SIGINT',stop);process.on('SIGTERM',stop);
 while(true){
  const now=Date.now(),sentSid=sid;
  const request=new URLSearchParams({id:String(id),rx:String(codec.rx),tx:String(codec.tx),sid:String(sid),seq:String(++seq),since:String(since),pcm:pcm.splice(0,4).join(''),encoded:enc.splice(0,4).join('')});
  try{
   const response=await fetch(endpoint,{method:'POST',headers:{Authorization:auth,'Content-Type':'application/x-www-form-urlencoded'},body:request,redirect:'error',signal:AbortSignal.timeout(1000)});
   if(!response.ok)throw Error(response.status+' '+(await response.text()).slice(0,120));
   const d=await response.json();
   if(!Number.isInteger(d.session)||!Number.isInteger(d.codec)||!d.voice||!Number.isInteger(d.voice.seq)||!Array.isArray(d.voice.f))throw Error('Invalid terminal response');
   if(d.session!==sid){sid=d.session;enc=[];pcm=[];if(sid){console.log('Local PTT: codec',d.codec);await codec.resetTx();}else if(sentSid)console.log('Local PTT released');}
   if(sid){
    since=0;pcm=[];const h=d.mic||'';
    if(typeof h!=='string'||h.length>2560||h.length%640||!/^[a-f0-9]*$/i.test(h))throw Error('Invalid microphone packet');
    for(let i=0;i<h.length;i+=640){const v=await codec.encode(d.codec,h.slice(i,i+640));if(v)queuePush(enc,[v],12);}
   }else{
    enc=[];since=d.voice.seq;
    for(const f of d.voice.f.slice(0,12)){
     if(!Array.isArray(f)||!format[f[1]]||typeof f[2]!=='string'||f[2].length>64||f[2].length%2||!/^[0-9a-f]+$/i.test(f[2]))continue;
     queuePush(pcm,await codec.decode(f[1],Buffer.from(f[2],'hex')),24);
    }
   }
   lastError='';
  }catch(e){if(e.message!==lastError||Date.now()-lastErrorAt>5000){console.error('Relay:',e.message);lastError=e.message;lastErrorAt=Date.now();}sid=since=0;pcm=[];enc=[];if(e.message.includes('codec worker')||e.message.includes('codec timeout')){codec.close();throw e;}await sleep(e.message.includes('Terminal disabled / resource or lease')?1200:200);}
  await sleep(Math.max(10,65-(Date.now()-now)));
 }
}
module.exports={Worker,Wasm,hex,blocks,queuePush,createCodecs,run};
if(require.main===module)run().catch(e=>{console.error(e.message);process.exit(1)});
