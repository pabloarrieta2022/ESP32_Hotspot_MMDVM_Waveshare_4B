import { ESPLoader, Transport } from './vendor/esptool-js-0.8.1.js';
const el=id=>document.getElementById(id);
let loader,transport,ready=false,busy=false,image;
const supported=window.isSecureContext&&'serial' in navigator&&!!crypto.subtle;
function status(title,detail='',error=false){el('state').textContent=title;el('state').dataset.error=String(error);el('detail').textContent=detail}
function progress(n){n=Math.max(0,Math.min(100,Math.floor(n)));el('bar').value=n;el('percent').textContent=n+'%'}
function step(n){for(let i=1;i<=3;i++)el('step'+i).classList.toggle('selected',i===n)}
function log(t){ // log is local and bounded; never include device identifiers
 t=String(t).replace(/(?:[0-9a-f]{2}[:-]){5}[0-9a-f]{2}/gi,'[oculto]');
 const l=el('log');l.textContent=(l.textContent+t).slice(-16000);l.scrollTop=l.scrollHeight;
}
const terminal={clean(){el('log').textContent=''},write:log,writeLine(s){log(s+'\n')}};
function refresh(){el('connect').disabled=!supported||busy||!!transport||!el('board').checked||!el('erase').checked;el('install').disabled=busy||!ready||!el('board').checked||!el('erase').checked;el('disconnect').disabled=busy||!transport;el('board').disabled=busy;el('erase').disabled=busy;}
async function close(){ready=false;image=undefined;const t=transport;transport=undefined;loader=undefined;if(t){try{await t.disconnect()}catch(e){log('Puerto: '+e.message+'\n')}}}
async function binary(){
 const m=await fetch('./firmware/manifest.json',{cache:'no-store'}).then(r=>{if(!r.ok)throw Error('Manifest no disponible');return r.json()});
 if(m.version!=='1.0.0'||m.board!=='waveshare-4b'||m.size>0x620000||m.size<=0x20000||m.offset!==0||!/^[a-f0-9]{64}$/.test(m.sha256))throw Error('Manifest incompatible');
 const r=await fetch('./firmware/firmware.factory.bin');if(!r.ok)throw Error('Firmware no disponible');
 const b=new Uint8Array(await r.arrayBuffer());const sha=[...new Uint8Array(await crypto.subtle.digest('SHA-256',b))].map(x=>x.toString(16).padStart(2,'0')).join('');
 if(b.length!==m.size||sha!==m.sha256)throw Error('SHA-256 no coincide: instalación bloqueada');
 return b;
}
async function connect(){
 if(el('connect').disabled)return;busy=true;refresh();step(1);progress(0);
 try{
  // The browser prompts once, on an explicit click. No device metrics are collected.
  const port=await navigator.serial.requestPort();
  transport=new Transport(port,false);loader=new ESPLoader({transport,baudrate:460800,romBaudrate:115200,terminal,debugLogging:false});
  status('Detectando ESP32-S3…','No se ha escrito ni borrado Flash.');
  await loader.detectChip('default_reset');
  if(loader.chip?.CHIP_NAME!=='ESP32-S3'||loader.secureDownloadMode)throw Error('Chip incompatible o modo seguro');
  const security=await loader.getSecurityInfo();let bits=security.flashCryptCnt,ones=0;while(bits){ones+=bits&1;bits>>>=1}
  if(security.parsedFlags.SECURE_BOOT_EN||security.parsedFlags.SECURE_DOWNLOAD_ENABLE||ones%2)throw Error('Secure Boot / cifrado activos: no se puede instalar esta imagen');
  if(loader.usesUsbJtagSerial()||await loader.usesUsbOtg())throw Error('Utilizá USB TO UART, no USB nativo');
  if(loader.chip.postConnect)await loader.chip.postConnect(loader);
  await loader.runStub();await loader.changeBaud();
  const size=await loader.detectFlashSize();if(size!=='16MB')throw Error('Flash detectada: '+(size||'desconocida')+'; se requieren 16 MB');
  step(2);status('Verificando firmware…','ESP32-S3 y Flash de 16 MB detectados. Descargando imagen.');
  image=await binary();ready=true;status('Listo para instalar','Imagen 1.0.0 verificada. Confirmá el modelo físico antes de pulsar Instalar.');
 }catch(e){status('No se pudo preparar la instalación',e.message||String(e),true);await close()}
 finally{busy=false;refresh()}
}
async function install(){
 if(el('install').disabled||!image||!ready)return;busy=true;ready=false;refresh();step(3);status('Borrando y escribiendo Flash','No desconectes el cable. El progreso puede permanecer unos instantes en 0%.');progress(0);
 let verified=false;
 try{
  await loader.writeFlash({fileArray:[{data:image,address:0}],flashMode:'keep',flashFreq:'keep',flashSize:'keep',eraseAll:true,compress:true,reportProgress(i,w,total){progress(Math.min(99,100*w/total));if(w>=total)status('Comprobando integridad…','Esperando verificación MD5 de lo escrito.')}});
  // ESP32-S3 with the stub performs MD5 verification within writeFlash.
  verified=true;progress(100);status('Firmware grabado y verificado','Reiniciando el dispositivo. Esperá a que arranque el LCD.');
  try{await loader.after('hard_reset',false)}catch{status('Firmware verificado','Reiniciá manualmente la placa si no arranca.')}
 }catch(e){status('Instalación interrumpida',e.message||String(e),true);if(!verified)progress(0)}
 finally{await close();busy=false;refresh()}
}
el('connect').addEventListener('click',connect);el('install').addEventListener('click',install);
el('disconnect').addEventListener('click',async()=>{if(busy)return;busy=true;refresh();await close();busy=false;step(1);status('Dispositivo desconectado');refresh()});
for(const id of ['board','erase'])el(id).addEventListener('change',refresh);
if(supported)status('Preparado','Confirmá las dos casillas para conectar.');else status('Web Serial no disponible','Abrí esta página por HTTPS en Chrome o Edge de escritorio; o usá el archivo OTA / USB.',true);
refresh();
