// Test the actual firmware upload script, with a small browser shim.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const text=fs.readFileSync('src/web/pages/system_firmware.h','utf8');
const start=text.indexOf('<script>',text.indexOf('<div class="card"><h2>Actualizar'));
const js=text.slice(start+8,text.indexOf('</script>',start));
const nodes={};
const node=()=>({style:{},children:[],attrs:{},textContent:'',disabled:false,append(child){this.children.push(child)},setAttribute(k,v){this.attrs[k]=v}});
const get=id=>nodes[id]??(nodes[id]=node());
let state=0,bootAllowed=false,sent=0,xhr,interval=null;
class Xhr{
 constructor(){this.upload={};xhr=this;}
 open(method,url){assert.equal(method,'POST');assert.equal(url,'/upload-firmware?size=5500400');}
 send(){++sent;}
}
const context={document:{getElementById:get,createElement:node},fetch:async()=>({ok:true,json:async()=>({state,progress:state===3?100:0,bootAllowed,bootCanConfirm:!bootAllowed,bootState:bootAllowed?"VALID":"PENDING_VERIFY",running:"app0",boot:"app0"})}),XMLHttpRequest:Xhr,FormData:class{append(){}},setInterval:f=>{interval=f;return 1;},clearInterval:()=>{interval=null;},setTimeout:()=>1,clearTimeout:()=>{},Date,console};
vm.createContext(context);
vm.runInContext(js,context);
const settle=()=>new Promise(resolve=>setImmediate(resolve));
(async()=>{
 await settle();assert.equal(get('fwBlocks').children.length,16);assert.equal(get('fwUpload').disabled,true);assert.equal(get('fwConfirm').disabled,false);bootAllowed=true;vm.runInContext('refreshFW()',context);await settle();assert.equal(get('fwUpload').disabled,false);
 get('fwFile').files=[{name:'firmware.bin',size:5500400}];
 vm.runInContext('uploadFW()',context);assert.equal(sent,1);
 xhr.upload.onprogress({lengthComputable:true,loaded:50,total:100});assert.equal(get('fwBlocks').attrs['aria-valuenow'],50);
 assert.match(get('fwBlocks').children[7].style.background,/100%/);assert.match(get('fwBlocks').children[8].style.background,/0%/);
 xhr.upload.onload();assert.match(get('fwMsg').textContent,/Esperando escritura y validacion/);assert.equal(get('fwApply').disabled,true);
 assert.match(get('fwTime').textContent,/Esperando confirmacion/);assert(interval);
 vm.runInContext('uploadFW()',context);assert.equal(sent,1);
 state=3;xhr.status=200;xhr.responseText='Firmware Waveshare 4B validado.';xhr.onload();await settle();
 assert.equal(sent,1);assert.equal(interval,null);assert.equal(get('fwApply').disabled,false);assert.equal(get('fwBlocks').attrs['aria-valuenow'],100);
 console.log('PASS: OTA web actual segmented transfer, elapsed wait, no duplicate upload, activation only after validated status');
})().catch(e=>{console.error(e);process.exitCode=1});
