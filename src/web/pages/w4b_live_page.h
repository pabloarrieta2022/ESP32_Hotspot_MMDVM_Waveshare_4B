#pragma once
// Flash resident. No CDN, no browser codec, no synthetic records. History lives in the browser.
static const char W4B_LIVE_PAGE[] PROGMEM=R"TEL(
<style>
.w4b-live .live-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,310px),1fr));gap:15px}
.w4b-live .card{min-width:0;margin:0}
.w4b-live .topline{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}
.w4b-live .metric dd{margin:0;text-align:right;overflow-wrap:anywhere;font-variant-numeric:tabular-nums;font-weight:600}
.w4b-live .metric dt{opacity:.8}.w4b-live dl{margin:0}
.w4b-live .live-value{font-size:1.6rem;font-weight:700;font-variant-numeric:tabular-nums}
.w4b-live .canvas{height:180px;display:block;width:100%;margin-top:8px}
.w4b-live .legend{font-size:.88rem;display:flex;flex-wrap:wrap;gap:18px}
.w4b-live .rx{color:#0891b2;font-weight:700}.w4b-live .tx{color:#16a34a;font-weight:700}
.w4b-live meter{width:100%;height:22px;display:block}
.w4b-live .note{opacity:.8;font-size:.85rem}
.w4b-live .audio-row{display:grid;grid-template-columns:90px 1fr 70px;align-items:center;gap:10px}
</style>
<div class="container w4b-page w4b-live">
 <div class="topline"><h1 id="title">Estado en tiempo real</h1><div><select id="live-lang" aria-label="Language"><option value="es">Español</option><option value="en">English</option><option value="de">Deutsch</option></select> <button id="live-pause" class="btn btn-secondary">Pausar</button></div></div>
 <p id="live-indicator" class="status" role="status">Esperando datos...</p>
 <div class="live-grid">
  <div class="card"><h3>Radio / Link</h3><div class="live-value" id="live-mode">--</div><p id="live-call">--</p><dl id="radio-data"></dl></div>
  <div class="card"><h3 data-i="system">Sistema</h3><div class="live-value" id="live-ram">--</div><dl id="system-data"></dl><canvas class="canvas" id="ram-plot" aria-label="RAM libre / Free RAM"></canvas></div>
  <div class="card"><h3>Diagnostico / Health / Diagnose</h3><dl id="health-data"></dl></div>
  <div class="card"><h3 data-i="network">Red digital (UDP)</h3><div class="live-value" id="live-rate">--</div><dl id="net-data"></dl><div class="legend"><span class="rx">● RX</span><span class="tx">● TX</span></div><canvas class="canvas" id="net-plot" aria-label="UDP payload bytes per second"></canvas><p class="note" data-i="scope">Solo UDP del protocolo de radio; no tráfico total Wi-Fi ni capacidad de enlace.</p></div>
  <div class="card"><h3>MMDVM / UART</h3><div class="live-value" id="live-modem">--</div><dl id="modem-data"></dl><div class="legend"><span class="rx">● RX</span><span class="tx">● TX</span></div><canvas class="canvas" id="modem-plot" aria-label="UART frames per second"></canvas></div>
  <div class="card"><h3>Radio Terminal</h3><div class="audio-row"><span id="input-label">RX IN</span><meter id="input-meter" min="-48" max="0" low="-12" high="-3" optimum="-24" value="-48"></meter><span id="input-db">--</span></div>
  <div class="audio-row"><span id="output-label">SPK OUT</span><meter id="output-meter" min="-48" max="0" low="-12" high="-3" optimum="-24" value="-48"></meter><span id="output-db">--</span></div>
  <dl id="audio-data"></dl><p class="note" data-i="audiohelp">RMS PCM (dBFS), no RSSI de RF. Instantánea cada 2 s; vúmetro rápido en LCD.</p><a href="/system-hardware" class="btn btn-secondary" data-i="audiocfg">Configurar audio</a></div>
 </div>
 <p class="note" data-i="history">Hasta 120 s de datos desde que se abrió esta página. Sin consultas cuando la pestaña está oculta o se pausa.</p><p><a href="/system-status" data-i="classic">Estado clásico</a> · <a href="/system-hardware" data-i="hardware">Servicios y hardware</a></p>
</div>
<script>
(()=>{'use strict';
const $=id=>document.getElementById(id), words={
 es:{title:'Estado en tiempo real',system:'Sistema',network:'Red digital (UDP)',scope:'Solo UDP del protocolo de radio; no tráfico total Wi-Fi ni capacidad de enlace.',audiohelp:'RMS PCM (dBFS), no RSSI de RF. Instantánea cada 2 s; vúmetro rápido en LCD.',audiocfg:'Configurar audio',history:'Hasta 120 s de datos desde que se abrió esta página. Sin consultas cuando la pestaña está oculta o se pausa.',classic:'Estado clásico',hardware:'Servicios y hardware',pause:'Pausar',resume:'Reanudar',live:'Datos reales · actualización cada 2 s',waiting:'Esperando datos',error:'Datos no disponibles / RAM / OTA / conexión',last:'Última llamada',now:'En comunicación',idle:'En escucha',free:'RAM libre',min:'Mínimo',block:'Mayor bloque',age:'Antigüedad de status',state:'Estado',fail:'Fallos de envío local',today:'Llamadas hoy / RF',air:'Airtime hoy / RF',duration:'Duración',dest:'Destino',loss:'Pérdida última en red',ber:'BER último',quality:'Calidad del último informe',status:'Status válido',yes:'Sí',no:'No'},
 en:{title:'Real-time status',system:'System',network:'Digital network (UDP)',scope:'Radio protocol UDP payload only; not total Wi-Fi traffic or link capacity.',audiohelp:'PCM RMS (dBFS), not RF RSSI. Snapshot every 2 s; fast meter on LCD.',audiocfg:'Audio settings',history:'Up to 120 s of data since opening this page. No requests when hidden or paused.',classic:'Classic status',hardware:'Services and hardware',pause:'Pause',resume:'Resume',live:'Real data · updates every 2 s',waiting:'Waiting for data',error:'Data unavailable / RAM / OTA / connection',last:'Last heard',now:'In communication',idle:'Listening',free:'Free RAM',min:'Minimum',block:'Largest block',age:'Status age',state:'State',fail:'Local send failures',today:'Calls today / RF',air:'Airtime today / RF',duration:'Duration',dest:'Destination',loss:'Last network loss',ber:'Last BER',quality:'Last reported quality',status:'Valid status',yes:'Yes',no:'No'},
 de:{title:'Live-Status',system:'System',network:'Digitalfunk (UDP)',scope:'Nur UDP-Nutzdaten des Funkprotokolls; kein WLAN-Gesamtverkehr oder Linkrate.',audiohelp:'PCM RMS (dBFS), kein HF-RSSI. Messung alle 2 s; schnelle Anzeige am LCD.',audiocfg:'Audioeinstellungen',history:'Bis zu 120 s seit Seitenaufruf. Keine Abfragen bei Pause oder verborgenem Tab.',classic:'Klassischer Status',hardware:'Dienste und Hardware',pause:'Pause',resume:'Fortsetzen',live:'Echte Daten · alle 2 s',waiting:'Warte auf Daten',error:'Keine Daten / RAM / OTA / Verbindung',last:'Letzter Ruf',now:'Im Gespräch',idle:'Empfang',free:'Freier RAM',min:'Minimum',block:'Groesster Block',age:'Statusalter',state:'Status',fail:'Lokale Sendefehler',today:'Rufe heute / HF',air:'Sprechzeit heute / HF',duration:'Dauer',dest:'Ziel',loss:'Letzter Netzverlust',ber:'Letzter BER',quality:'Letzte Qualitätsmessung',status:'Gueltiger Status',yes:'Ja',no:'Nein'}};
let lang='es',chosen=false,paused=false,busy=false,last=null,history=[],timer=null,data=null;
const tr=k=>words[lang][k]||k, fmt=n=>n==null?'--':Number(n).toLocaleString(lang), kib=n=>n==null?'--':(n/1024).toFixed(1)+' KiB', pct=n=>n==null?'--':Number(n).toFixed(1)+'%', yes=n=>tr(n?'yes':'no'), text=(id,t)=>{$(id).textContent=t}, mhex=n=>n==null?'--':'0x'+n.toString(16).toUpperCase().padStart(2,'0');
function rows(id,pairs){const e=$(id),frag=document.createDocumentFragment();for(const[k,v] of pairs){const row=document.createElement('div');row.className='metric';const dt=document.createElement('dt'),dd=document.createElement('dd');dt.textContent=k;dd.textContent=v??'--';row.append(dt,dd);frag.append(row)}e.replaceChildren(frag)}
function db(v){return v>0?Math.max(-48,20*Math.log10(v/32768)):-48}
function meter(id,value,active){const d=db(value);$(id+'-meter').value=d;text(id+'-db',active?d.toFixed(0)+' dBFS':'--')}
function chart(id,keys,unit,min){
 const el=$(id),r=el.getBoundingClientRect();if(r.width<10)return;const w=Math.floor(r.width),h=180,dpr=Math.min(2,window.devicePixelRatio||1);el.width=w*dpr;el.height=h*dpr;const ctx=el.getContext('2d');ctx.scale(dpr,dpr);
 const left=52,right=w-10,top=8,bottom=h-24,t0=history.length?history[history.length-1].t-120000:0;
 let max=min;for(const p of history)for(const k of keys)if(Number.isFinite(p[k]))max=Math.max(max,p[k]);max=Math.max(1,Math.ceil(max));
 const ink=getComputedStyle(el).color;ctx.font='11px sans-serif';ctx.fillStyle=ink;ctx.strokeStyle=ink;ctx.globalAlpha=.22;
 for(let i=0;i<=4;i++){let y=bottom-(bottom-top)*i/4;ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(right,y);ctx.stroke();ctx.globalAlpha=.75;ctx.textAlign='right';ctx.fillText(Math.round(max*i/4),left-5,y+4);ctx.globalAlpha=.22}
 ctx.globalAlpha=.75;ctx.textAlign='left';ctx.fillText(unit,4,12);ctx.fillText('-120 s',left,h-6);ctx.textAlign='right';ctx.fillText('0 s',right,h-6);ctx.globalAlpha=1;
 ['#0891b2','#16a34a'].slice(0,keys.length).forEach((color,j)=>{ctx.strokeStyle=color;ctx.lineWidth=2;ctx.beginPath();let prev=null;
 for(const p of history){const v=p[keys[j]];if(!Number.isFinite(v)){prev=null;continue}const x=left+Math.max(0,Math.min(1,(p.t-t0)/120000))*(right-left),y=bottom-v/max*(bottom-top);
 if(prev==null||p.t-prev>6000){ctx.moveTo(x,y);ctx.lineTo(x+.5,y)}else ctx.lineTo(x,y);prev=p.t}ctx.stroke()});
}
function localize(){document.querySelectorAll('[data-i]').forEach(e=>e.textContent=tr(e.dataset.i));text('title',tr('title'));text('live-pause',tr(paused?'resume':'pause'));if(data)render(data)}
function render(d){
 const n=d.net,r=d.radio,m=d.modem,a=d.audio,p=history[history.length-1],ys=d.ysfLocal||{},sc=d.screenModules||{};
 const names=['Atlas','History','Wi-Fi scan','Admin form','Terminal'];const mods=mask=>names.filter((name,i)=>(mask||0)&(1<<i)).join(' / ')||'--';
 text('live-mode',d.mode+' · '+(d.linked?'LINK OK':'NO LINK'));text('live-call',(r.onAir?tr('now'):r.hasCall?tr('last'):tr('idle'))+(r.callsign?' · '+r.callsign:''));
 text('live-ram',kib(d.ram));text('live-rate',p&&p.rb!=null?fmt(p.rb)+' / '+fmt(p.tb)+' B/s':'-- B/s');
 text('live-modem',m.present?'MMDVM OK':'MMDVM --');
 rows('system-data',[[tr('free'),kib(d.ram)],[tr('min'),kib(d.minimum)],[tr('block'),kib(d.block)],['PSRAM',kib(d.psram)],['Uptime',Math.floor(d.ms/60000)+' min'],['LCD',d.lcdMHz+' MHz'],['Screen modules',mods(sc.requested)],['Allocated / background',mods(sc.active)],['Transitions',sc.transitions]]);
 const h=d.health||{},prev=h.previous||{},fault=h.fault||{},slots=h.slots||[],stack=h.stackMin||{};
 const lh=(es,en,de)=>({es,en,de}[lang]||es);
 rows('health-data',[[lh('Reinicio','Reset','Neustart'),h.reset],['Boot #',h.bootCount],['Core dump',h.coreDumpBytes?fmt(h.coreDumpBytes)+' B':'--'],['OTA running / boot',h.running+' / '+h.boot],...slots.map(s=>['OTA '+s.slot,s.state+' | '+(s.lastBootVersion||'--')]),[lh('Etapa anterior','Previous phase','Vorherige Phase'),(prev.activity||'--')+' / '+(prev.step??'--')+' | '+(prev.version||'--')],[lh('RAM anterior','Previous RAM','Vorheriger RAM'),kib(prev.ram)+' / '+kib(prev.block)],[lh('Ultimo fallo','Last fault','Letzter Fehler'),h.lastFault+' | '+(fault.activity||'--')+'/'+(fault.step??'--')],[lh('Memoria fallo','Fault memory','Fehlerspeicher'),kib(fault.ram)+' / '+kib(fault.block)],[lh('Mayor DMA','Largest DMA','Groesster DMA'),kib(h.dmaBlock)],['PSRAM block',kib(h.psramBlock)],...Object.entries(stack).map(([k,v])=>['Stack min '+k,v?fmt(v)+' B':'--'])]);
 rows('net-data',[['SSID',n.ssid||'--'],['IP',n.ip||'--'],['Gateway',n.gateway||'--'],['RSSI / CH',n.rssi!=null?n.rssi+' dBm / '+n.channel:'--'],['UDP RX / TX pkt',fmt(n.rxPackets)+' / '+fmt(n.txPackets)],['UDP RX / TX pkt/s',p&&p.rp!=null?fmt(p.rp)+' / '+fmt(p.tp):'--'],['Payload RX / TX',kib(n.rxBytes)+' / '+kib(n.txBytes)],[tr('fail'),fmt(n.txFailures)]]);
 rows('radio-data',[['Station',d.station],['Name / Country',[(r.source||''),(r.country||'')].filter(Boolean).join(' / ')||'--'],[tr('dest'),r.tg?'TG '+r.tg+(r.slot?' / TS '+r.slot:''):r.dest||'--'],['RX / TX MHz',(r.rxHz/1e6).toFixed(6)+' / '+(r.txHz/1e6).toFixed(6)],[tr('duration'),r.hasCall?r.seconds+' s':'--'],[tr('ber'),pct(r.berLast)],[tr('loss'),pct(r.lossLast)],[tr('today'),fmt(r.today)+' / '+fmt(r.rfToday)],[tr('air'),Math.floor(r.airSec/60)+' / '+Math.floor(r.rfAirSec/60)+' min']]);
 rows('modem-data',[['Firmware',m.version||'--'],[tr('status'),yes(m.fresh)],[tr('age'),m.ageMs!=null?m.ageMs+' ms':'--'],[tr('state')+' / Modes',m.state!=null?m.state+' / '+mhex(m.modes):'--'],['Flags',m.flags==null?'--':mhex(m.flags)+' '+[[2,'ADC'],[4,'RX'],[8,'TXOV'],[16,'LOCK'],[32,'DAC']].filter(x=>m.flags&x[0]).map(x=>x[1]).join(' ')],['TX buffer',m.space!=null?m.space+' frames':'--'],['UART RX / TX',fmt(m.rx)+' / '+fmt(m.tx)],['NAK / LOST',fmt(m.naks)+' / '+fmt(m.lost)],['Drop / Underrun',fmt(m.drops)+' / '+fmt(m.underruns)],['Status / TOT',fmt(m.replies)+' / '+fmt(m.tot)]]);
 text('input-label',a.tx?'MIC IN':'RX IN');text('output-label',a.tx?'MIC OUT':'SPK OUT');meter('input',a.inputRms,a.active);meter('output',a.outputRms,a.active);
 rows('audio-data',[['Terminal / Monitor',(a.enabled?'ON':'OFF')+' / '+(a.monitor?'ON':'OFF')],['RX AGC / LIMIT',(a.agc?'ON':'OFF')+' / '+(a.limited?'ON':'--')],['TX AGC / MIC',(a.txAgc?'ON':'OFF')+' / '+(['AUTO','ADC1','ADC2'][a.selectedMic]||'--')],['YSF local',ys.calls?(ys.wide?'VW':'DN')+' / '+(ys.legacy?'LEGACY':'DIRECT')+' / DG '+ys.dgid:'--'],['YSF reflector ID',ys.reflector||'--'],['YSF UDP OK / total',fmt(ys.sent)+' / '+fmt(ys.attempts)],['YSF voice / padding / invalid',fmt(ys.voice)+' / '+fmt(ys.padded)+' / '+fmt(ys.invalid)],['YSF failed / max late',fmt(ys.failed)+' / '+fmt(ys.lateMaxMs)+' ms'],['YSF end (1 normal)',ys.endReason||'--'],['Remote bridge','Not confirmed'],['Gain',a.active?Math.round(a.gainQ8*100/256)+'%':'--'],['PCM clip',fmt(a.clips)],['Vocoder',a.codecUs+' μs'],['RX / MIC / Drop',fmt(a.played)+' / '+fmt(a.captured)+' / '+fmt(a.drops)],['Error',fmt(a.error)+' '+(a.errorText||'')],['TX phase / heap / block / stack',(a.txStage||0)+' / '+fmt(a.txHeap)+' B / '+fmt(a.txLargest)+' B / '+fmt(a.txStack)+' B'],['Mic ADC1 / ADC2 RMS',fmt(a.micL)+' / '+fmt(a.micR)],['Mic peak hold ADC1 / ADC2',fmt(a.micPeakL)+' / '+fmt(a.micPeakR)],['Mic ADC / clips / frames',fmt(a.micChannel)+' / '+fmt(a.micClips)+' / '+fmt(a.micFrames)],['Local mic test', ['PCM16','PCM8'][a.micTestKind??1]+' / '+['--','REC','PLAY','DONE','STOP'][a.micTest||0]]]);
 chart('ram-plot',['ram'],'KiB',32);chart('net-plot',['rb','tb'],'B/s',1);chart('modem-plot',['mr','mt'],'f/s',1);
}
function record(d){const t=Date.now(),p={t,ram:d.ram/1024};if(last&&d.ms>last.ms){const dt=d.ms-last.ms,rate=(a,b)=>Math.round(((a-b)>>>0)*1000/dt);if(dt<=6000){p.rb=rate(d.net.rxBytes,last.net.rxBytes);p.tb=rate(d.net.txBytes,last.net.txBytes);p.rp=rate(d.net.rxPackets,last.net.rxPackets);p.tp=rate(d.net.txPackets,last.net.txPackets);p.mr=rate(d.modem.rx,last.modem.rx);p.mt=rate(d.modem.tx,last.modem.tx)}}
 if(last&&d.ms<last.ms)history=[];history.push(p);history=history.filter(x=>t-x.t<=120000).slice(-61);last=d}
async function poll(){if(paused||document.hidden||busy)return;busy=true;try{const res=await fetch('/api/w4b-live',{cache:'no-store'});if(!res.ok)throw Error(res.status);const d=await res.json();if(!chosen){lang=['es','en','de'][d.language]||'es';$('live-lang').value=lang;chosen=true;localize()}record(d);data=d;render(d);text('live-indicator',tr('live')+' · '+new Date().toLocaleTimeString(lang))}catch(e){last=null;text('live-indicator',tr('error'))}finally{busy=false}}
$('live-lang').onchange=e=>{chosen=true;lang=e.target.value;localize()};$('live-pause').onclick=()=>{paused=!paused;last=null;text('live-pause',tr(paused?'resume':'pause'));if(!paused)poll();else text('live-indicator',tr('pause'))};
document.addEventListener('visibilitychange',()=>{last=null;if(!document.hidden)poll()});window.addEventListener('resize',()=>{if(data)render(data)});
timer=setInterval(poll,2000);poll();
})();
</script>
)TEL";
