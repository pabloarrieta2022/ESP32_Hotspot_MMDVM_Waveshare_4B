/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

/*
 * System Firmware Page
 * Firmware update and version information with OTA support
 */

#ifndef WEB_SYSTEM_FIRMWARE_H
#define WEB_SYSTEM_FIRMWARE_H

#include <Arduino.h>
#include "src/web/include/html_out.h"
#include <Esp.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <Preferences.h>
#include "src/web/include/styles.h"
#include "src/web/include/navigation.h"
#include "src/web/include/utils.h"
#include "include/config.h"
#include "src/system/system_fwcheck.h"
#include "src/system/build_info.h"
#include "src/system/w4b_ota.h"

// External references
extern String firmwareVersion;
extern String modemFirmwareVersion;

// Get current OTA settings
extern bool arduinoOtaEnabled;
extern String arduinoOtaPassword;
extern int arduinoOtaPort;
extern bool fwBannerEnabled;
extern uint8_t fwCheckHours;

// The part of the ESP32 card that depends on the background GitHub check (src/system/system_fwcheck.*):
// remote status, latest version, OTA file size and the status badge. Built here for the page and again
// for /api/firmware-check/card, which the page fetches when the check finishes: the result appears in
// place, without a reload and without this logic in JavaScript as well.
String getFirmwareRemoteBlockHTML() { return String("No hay repositorio de actualizaciones automaticas configurado para esta placa."); }
String getSystemFirmwarePageHTML()
{
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'><title>Firmware</title>";
  html += getSharedStyles(); html += "</head><body>"; html += getNavigation("system-firmware");
  html += "<div class='container'><h1>Firmware - Waveshare 4B</h1><div class='card'><h2>Version instalada</h2><p>"+firmwareVersion+"</p>";
  const auto *r=esp_ota_get_running_partition();
  html+="<p>Placa: ESP32-S3-Touch-LCD-4B / N16R8. Particion activa: "+String(r?r->label:"?")+"</p></div>";
  html+=R"HTML(
<div class="card"><h2>Actualizar por Wi-Fi (OTA web)</h2>
<p>Solo se acepta <b>firmware.bin</b> compilado para Waveshare 4B. No use firmware.factory.bin, versiones originales, imagenes de otras placas ni archivos ZIP. Se verifica el chip, la imagen y su identificador antes de activar la otra particion. No se borra NVS.</p>
<p><a href="https://github.com/pabloarrieta2022/ESP32_Hotspot_MMDVM_Waveshare_4B/releases/tag/v1.0.0" target="_blank" rel="noopener">Firmware exclusivo Waveshare 4B - Release 1</a> &middot; <a href="https://pabloarrieta2022.github.io/ESP32_Hotspot_MMDVM_Waveshare_4B/" target="_blank" rel="noopener">WebFlasher USB</a></p>
<p>Inicie sesion como administrador. Actualice con la radio en reposo y no desconecte la alimentacion.</p>
<p id="fwBoot" role="status">Consultando particiones...</p>
<button id="fwConfirm" disabled onclick="fwCommand('/api/w4b-ota-confirm')">Confirmar arranque</button>
<p><label><input type="checkbox" id="fwPsram"> Almacenar imagen completa en PSRAM (opcional)</label></p>
<p>Por defecto: escritura directa con una sola pausa del LCD. Si se selecciona PSRAM, el LCD muestra la recepcion y se pausa al escribir. No implica que la memoria este disponible.</p>
<input type="file" id="fwFile" accept=".bin"><button id="fwUpload" disabled onclick="uploadFW()">Subir y validar</button>
<div id="fwBlocks" role="progressbar" aria-label="Archivo enviado" aria-valuemin="0" aria-valuemax="100" aria-valuenow="0" style="display:grid;grid-template-columns:repeat(16,minmax(0,1fr));gap:4px;margin:14px 0 8px"></div>
<p id="fwTime" aria-live="off" style="font-variant-numeric:tabular-nums;margin:4px 0"></p><p id="fwMsg" aria-live="polite">Esperando archivo.</p>
<button id="fwApply" onclick="fwCommand('/flash-firmware')" disabled>Activar y reiniciar</button>
<button id="fwCancel" onclick="fwCommand('/cancel-flash')">Cancelar</button> <button onclick="refreshFW()">Consultar estado</button>
</div><div class="card"><h2>ArduinoOTA</h2><p>Deshabilitado en la variante Modular para reservar RAM interna. Use OTA web o USB-to-UART.</p></div>
<script>
const el=id=>document.getElementById(id);
let transferring=false,checking=false,commanding=false,bootPoll=0;
const notice=t=>el('fwMsg').textContent=t;
const blocks=el('fwBlocks');for(let i=0;i<16;i++){let k=document.createElement('span');k.style.cssText='height:16px;border-radius:3px;background:#8191a133';blocks.append(k);}
function setProgress(p){
 p=Math.max(0,Math.min(100,p));blocks.setAttribute('aria-valuenow',Math.floor(p));
 for(let i=0;i<16;i++){let f=Math.max(0,Math.min(100,p*16-i*100));blocks.children[i].style.background='linear-gradient(to right,#1596b8 '+f+'%,#8191a133 '+f+'%)';}
}
let elapsedTimer=0,startedAt=0,waitingValidation=false;
function updateElapsed(){if(!startedAt)return;let sec=Math.floor((Date.now()-startedAt)/1000);el('fwTime').textContent=(waitingValidation?'Esperando confirmacion del ESP32':'Tiempo de envio')+' · '+Math.floor(sec/60)+':'+String(sec%60).padStart(2,'0');}
function stopElapsed(){clearInterval(elapsedTimer);elapsedTimer=0;startedAt=0;el('fwTime').textContent='';}

async function refreshFW(){
 if(transferring||checking||commanding)return;
 checking=true;
 try{
  let r=await fetch('/api/w4b-ota-status',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);
  let s=await r.json();
  el('fwApply').disabled=s.state!==3;el('fwUpload').disabled=s.state!==0||!s.bootAllowed;
  el('fwConfirm').disabled=s.state!==0||!s.bootCanConfirm;
  el('fwBoot').textContent='Activa: '+s.running+' | Arranque: '+s.boot+' | '+s.bootState+(s.bootRemaining?' | Espera: '+s.bootRemaining+' s':'')+(s.bootError&&s.bootError!=='ESP_OK'?' | Ultimo error: '+s.bootError:'');
  if(s.state===0&&!s.bootAllowed)notice('OTA bloqueada hasta confirmar el arranque. Espere o consulte estado.');
  if(s.state===3){setProgress(100);notice('Firmware Waveshare 4B validado. Confirme reinicio o cancele.');}
  else if(s.state!==0){setProgress(s.progress||0);notice('Actualizacion en curso. No vuelva a subir el archivo.');}else setProgress(0);
  if(s.bootState==='PENDING_VERIFY'||s.state===6){clearTimeout(bootPoll);bootPoll=setTimeout(refreshFW,5000);}
 }catch(e){el('fwUpload').disabled=true;el('fwApply').disabled=true;el('fwConfirm').disabled=true;notice('Sin confirmacion del equipo. Consulte su estado antes de volver a subir.');}
 finally{checking=false;}
}
function uploadFW(){
 if(transferring||checking||commanding||el('fwUpload').disabled)return;
 let f=el('fwFile').files[0];if(!f||!f.name.toLowerCase().endsWith('.bin')||f.size<1024||f.size>6291456){notice('Seleccione firmware.bin de hasta 6 MiB');return}
 let x=new XMLHttpRequest(),data=new FormData();data.append('firmware',f);
 transferring=true;el('fwUpload').disabled=true;el('fwApply').disabled=true;el('fwCancel').disabled=true;el('fwConfirm').disabled=true;setProgress(0);stopElapsed();startedAt=Date.now();waitingValidation=false;updateElapsed();elapsedTimer=setInterval(updateElapsed,1000);
 notice('Enviando archivo. El LCD puede quedar en pausa durante la escritura.');x.open('POST','/upload-firmware?size='+f.size+(el('fwPsram').checked?'&psram=1':''));x.timeout=0;
 x.upload.onprogress=e=>{if(e.lengthComputable){let p=Math.min(100,Math.floor(e.loaded/e.total*100));setProgress(p);if(p<100)notice('Enviando archivo: '+p+'%');}};
 x.upload.onload=()=>{setProgress(100);waitingValidation=true;updateElapsed();notice('Archivo enviado. Esperando escritura y validacion del equipo. LCD temporalmente en pausa: no recargue ni reenvie.');};
 const done=()=>{stopElapsed();transferring=false;el('fwCancel').disabled=false;refreshFW();};
 x.onload=()=>{notice(x.status===200&&x.responseText.startsWith('Firmware Waveshare 4B validado')?x.responseText:'Rechazado: '+x.responseText.slice(0,240));done();};
 x.onerror=x.onabort=()=>{notice('Conexion interrumpida. No se reenvia automaticamente. Consulte estado.');done();};
 x.send(data);
}
async function fwCommand(u){
 if(transferring||commanding||checking)return;
 if(u==='/flash-firmware'&&!confirm('Activar el firmware validado y reiniciar?'))return;
 commanding=true;el('fwApply').disabled=true;el('fwUpload').disabled=true;el('fwConfirm').disabled=true;
 try{let r=await fetch(u,{method:'POST',cache:'no-store'});notice(await r.text());if(u==='/flash-firmware'&&r.ok){notice('Reinicio confirmado. Espere antes de volver a ingresar.');return;}}
 catch(e){notice('Conexion perdida. Consulte estado antes de reintentar.');}
 finally{commanding=false;}
 refreshFW();
}
refreshFW();
</script>)HTML";
  html+="<div class='card'><h2>Recuperacion</h2><p>Valida la imagen de la particion inactiva antes de arrancarla. Escriba SI para reiniciar.</p><form method='POST' action='/api/w4b-rollback'><input name='confirm' maxlength='2'><button>Arrancar otra particion validada</button></form></div>";
  html+="<div class='card'><h2>Firmware del modem</h2><p>"+modemFirmwareVersion+"</p><p>BOOT0 y RESET no conectados. Use un programador externo.</p></div></div>";
  html += getFooter(); html += "</body></html>";
  return html;
}
#endif
