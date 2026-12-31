// The actual Pages bootstrap is evaluated with a deterministic mock Web Serial / Web Crypto context.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {webcrypto} from 'node:crypto';
const source=readFileSync('docs/install.js','utf8').replace(
  'await import("./vendor/install-button.js");',
  'await __loadVendor();'
);
const manifest=JSON.parse(readFileSync('docs/manifest.json','utf8'));
const image=readFileSync('docs/firmware/firmware.factory.bin');
const loc=new URL('https://example.github.io/W4B/');
async function scenario(name,alter={}) {
  const confirm={checked:false,addEventListener(type,fn){this.change=fn;}};
  const install={disabled:true};
  const component={hidden:true,getAttribute(){return './manifest.json?v=v1.0.0';}};
  const status={textContent:''};let loaded=0, calls=[];
  const window={isSecureContext:!alter.insecure};
  const navigator=alter.mobile?{userAgent:'Android',serial:{}}:alter.noSerial?{userAgent:'Linux'}:{userAgent:'Linux',serial:{}};
  const document={querySelector(id){return {'#confirm':confirm,'#install':install,'esp-web-install-button':component,'#status':status}[id];}};
  const fetch=async (u)=>{
    calls.push(String(u));
    if(String(u).includes('manifest.json')){
      const copy=structuredClone(manifest);if(alter.badManifest)copy.builds[0].parts[0].path='firmware/wrong.bin';
      return {ok:!alter.missingManifest,json:async()=>copy};
    }
    const bytes=Buffer.from(image);if(alter.corrupt)bytes[123]^=1;
    return {ok:!alter.missingImage,headers:{get:()=>alter.html?'text/html':'application/octet-stream'},arrayBuffer:async()=>bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.byteLength)};
  };
  const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;
  await new AsyncFunction('window','navigator','document','location','fetch','crypto','customElements','__loadVendor',source)(
    window,navigator,document,loc,fetch,webcrypto,{whenDefined:async()=>{}},async()=>{loaded++});
  if(name==='valid'){
    assert.equal(loaded,1);assert.equal(component.hidden,false);
    assert.equal(install.disabled,true);confirm.checked=true;confirm.change();assert.equal(install.disabled,false);
    confirm.checked=false;confirm.change();assert.equal(install.disabled,true);assert.match(status.textContent,/SHA-256/);
  } else {assert.equal(loaded,0);assert.equal(component.hidden,true);assert.equal(install.disabled,true);}
  console.log('PASS Pages install:',name,status.textContent);
}
for(const [name,opts] of Object.entries({valid:{},insecure:{insecure:true},mobile:{mobile:true},unsupported:{noSerial:true},manifest:{badManifest:true},missingManifest:{missingManifest:true},missingImage:{missingImage:true},notBinary:{html:true},corrupt:{corrupt:true}}))await scenario(name,opts);
