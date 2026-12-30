#pragma once
#include <Arduino.h>
static const char W4B_POWER_PAGE[] PROGMEM=R"W4BHTML(<div class="container w4b-page">
<h1>Batería y alimentación</h1>
<p>Controlador AXP2101 · Waveshare 4B</p>
<div class="w4b-links"><a class="btn btn-secondary" href="/system-admin">Volver a administración</a><button id="batRefresh" class="btn btn-secondary">Actualizar</button></div>
<div class="admin-grid">
<section class="card"><h3>Estado en tiempo real</h3>
<div class="metric"><span>Alimentación</span><strong id="batInput">Consultando…</strong></div>
<div class="metric"><span>Batería presente</span><strong id="batPresent">—</strong></div>
<div class="metric"><span>Carga</span><strong id="batCharge">—</strong></div>
<div class="metric"><span>Medidor AXP2101</span><strong id="batGauge">—</strong></div>
<div class="metric"><span>Nivel mostrado</span><strong id="batPct">—</strong></div>
<progress id="batBar" max="100" style="width:100%"></progress>
<div class="metric"><span>Voltaje bruto</span><strong id="batRaw">—</strong></div>
<div class="metric"><span>Voltaje corregido</span><strong id="batCorrected">—</strong></div>
<div class="metric"><span>Señal Wi-Fi</span><strong id="batWifi">—</strong></div>
<p id="batAge" class="w4b-note"></p></section>
<section class="card"><h3>Calibración de la indicación</h3>
<p>El medidor nativo es el recomendado. La estimación por tensión es aproximada y depende de la carga y la celda.</p>
<form id="batForm">
<div class="metric"><label for="batSource">Fuente de porcentaje</label><select id="batSource"><option value="0">AXP2101 (nativo)</option><option value="1">Estimación por voltaje</option></select></div>
<div class="metric"><label for="batOffset">Corrección (mV)</label><input id="batOffset" type="number" min="-200" max="200" step="1" required></div>
<div class="metric"><label for="batReference">Lectura de multímetro (mV, opcional)</label><input id="batReference" type="number" min="2500" max="4500" step="1" placeholder="Ej. 4010"></div>
<div class="metric"><label for="batFull">Referencia 100% (mV)</label><input id="batFull" type="number" min="4050" max="4250" step="1" required></div>
<button type="button" id="batCapture" class="btn btn-secondary" disabled>Capturar 100% al terminar la carga</button>
<p class="w4b-note">La lectura de multímetro, si se completa, calcula la corrección desde la última muestra. La referencia 100% solo afecta la estimación visual. No modifica voltaje, corriente, protecciones ni parámetros del cargador.</p>
<div class="w4b-links"><button id="batSave" class="btn btn-success" disabled>Guardar</button><button type="button" id="batDefaults" class="btn btn-secondary">Restablecer valores</button></div>
</form><p id="batMessage" role="status" aria-live="polite">Consultando controlador…</p>
</section></div></div>
<script>
(()=>{const el=id=>document.getElementById(id),f=el('batForm');let snapshot=null,working=false,loaded=false;
const fmt=(v,unit)=>v<0?'—':v+unit;
function render(d,fields){snapshot=d;
 el('batInput').textContent=!d.valid?'Sin datos':d.usb?'USB / VBUS':d.present?'Batería':'Sin batería / VBUS';
 el('batPresent').textContent=!d.valid?'—':d.present?'Sí':'No';
 el('batCharge').textContent=!d.valid||!d.present?'—':!d.usb?'En batería':d.charge===4?'Completa':d.charge<=3?'Cargando':d.charge===5?'Sin carga':'Desconocida';
 el('batGauge').textContent=fmt(d.gauge,'%');el('batPct').textContent=(d.source===1&&d.percent>=0?'~':'')+fmt(d.percent,'%');
 if(d.percent<0)el('batBar').removeAttribute('value');else el('batBar').value=d.percent;
 el('batRaw').textContent=fmt(d.rawMv,' mV');el('batCorrected').textContent=fmt(d.mv,' mV');
 el('batWifi').textContent=d.sta?(d.rssi<0?d.rssi+' dBm · '+d.bars+'/4':'Sin lectura'):d.ap?'Modo AP':'Sin enlace';
 el('batAge').textContent=d.valid?'Última muestra: '+d.age+' s · lectura limitada durante radio/OTA':'Muestra no disponible o caducada';
 el('batCapture').disabled=!(d.valid&&d.present&&d.usb&&d.charge===4&&d.rawMv>0);
 if(fields){el('batSource').value=d.source;el('batOffset').value=d.offset;el('batFull').value=d.full;el('batReference').value='';loaded=true;}
 el('batSave').disabled=!loaded;
}
async function refresh(fields=false){if(working||document.hidden&&!fields)return;working=true;try{
 let r=await fetch('/api/w4b-power',{cache:'no-store'});if(!r.ok)throw Error(await r.text());render(await r.json(),fields||!loaded);
 if(fields)el('batMessage').textContent='Datos actualizados';
 }catch(e){el('batMessage').textContent='Sin respuesta: '+e.message;el('batCapture').disabled=true;}finally{working=false;}}
el('batRefresh').onclick=()=>refresh(false);
el('batDefaults').onclick=()=>{el('batSource').value=0;el('batOffset').value=0;el('batFull').value=4200;el('batReference').value='';el('batMessage').textContent='Valores por defecto preparados. Guardar para aplicar.'};
el('batCapture').onclick=()=>{if(!snapshot||el('batCapture').disabled)return;const mv=snapshot.rawMv+Number(el('batOffset').value);
 if(mv<4050||mv>4250){el('batMessage').textContent='La tensión no está dentro del intervalo de referencia.';return;}
 el('batFull').value=mv;el('batMessage').textContent='Referencia preparada. Guardar para aplicar.';};
f.onsubmit=async e=>{e.preventDefault();if(working||!loaded||!f.reportValidity())return;working=true;el('batSave').disabled=true;
 try{const body=new URLSearchParams({source:el('batSource').value,offset:el('batOffset').value,full:el('batFull').value,reference:el('batReference').value});
 let r=await fetch('/api/w4b-power',{method:'POST',body,cache:'no-store'});if(!r.ok)throw Error(await r.text());render(await r.json(),true);el('batMessage').textContent='Calibración guardada.';
 }catch(err){el('batMessage').textContent=err.message;}finally{working=false;el('batSave').disabled=!loaded;}};
refresh(true);setInterval(()=>refresh(false),10000);
})();
</script>)W4BHTML";
