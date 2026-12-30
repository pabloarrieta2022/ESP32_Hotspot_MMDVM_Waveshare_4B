#!/usr/bin/env python3
"""Render the real native C++ web pages into a standalone offline preview.
All API calls are intercepted by a fixture. No ESP32 or broker is contacted.
"""
from pathlib import Path
import json,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
DESK={
 'version':'0.10.2','config':{'flags':4095,'palette':0,'frame':1,'clock':4,'weatherPeriod':2,'nightStart':22,'nightEnd':7,'keys':[1,2,6,4,5,6],'levels':[3,3,3,2,2,2,3]},
 'sound':True,'chime':True,'key3':True,'voice':False,'volume':1,'weatherPush':False,'city':0,'cities':['Rosario','Buenos Aires','Córdoba','Mendoza'],'delayIndex':3,'rotation':0,'invertX':False,'invertY':False,'screenOff':False,'telemetry':False,'developer':True,
 'modules':[{'name':n,'state':'Listo' if i<3 else 'En reposo','enabled':True,'paused':False} for i,n in enumerate(['Mundo','Reloj','Clima','Audio','IMU','Sol','Logo'])],
 'traceNames':['Radio','Red','UI','Clima','Audio','RTC','Recursos'],
 'geo':{'style':6,'motion':1,'home':'AR','returnIndex':2,'transition':1,'autoTheme':False,'protocolColor':True,'adaptive':True,'showCount':True,'region':True,'lcdMHz':6,'recoveryHold':False},
 'lcd':{'mhz':6,'measured':6000,'trial':0,'bounce':5,'repairs':0,'status':'OK'},'ram':23000,'block':12000,'psram':7000000,'rtc':True,'ntp':True,'activeMode':'DMR','rfMode':'DMR','crossPsram':0,'audio':'Listo','weather':'Cache valida','weatherRelay':'','weatherData':{'valid':True,'temp':26,'cache':True},'wxDiag':{'http':200,'tls':0,'bytes':100,'ram':20000,'block':10000},'notices':[{'source':'Radio','text':'Actividad ilustrativa'}]
}
MSG={'config':{'enabled':True,'ip':True,'monitor':True,'alert':True,'node':'W4B-DEMO','group':'local'},'broker':{'enabled':True,'host':'broker.lan','port':1883,'user':'radio','pending':False},'ready':True,'connected':True,'pending':0,'count':2,'stamp':1,'items':[{'status':'Recibido IP','peer':'W4B-NODO2','text':'Hola desde Rosario. Mensaje de ejemplo.'},{'status':'Acuse nodo','peer':'W4B-NODO2','text':'Recepción confirmada por el nodo.'}]}
def safe(obj):return json.dumps(obj,ensure_ascii=False).replace('</','<\\/')
with tempfile.TemporaryDirectory() as t:
 tmp=Path(t);exe=tmp/'web'
 subprocess.run(['g++','-std=c++17','-DBOARD_WAVESHARE_4B','-Itests/host_web_stubs','-I.','tests/host_web_pages.cpp','-o',str(exe)],cwd=ROOT,check=True)
 subprocess.run([str(exe),t],check=True)
 pages={k:(tmp/(k+'.html')).read_text() for k in ('desktop','messages')}
# Only the preview wrapper is new. The inner HTML comes from the compiled
# page builders; the injected fetch handler prevents any external requests.
intro="""<script>
try{Object.defineProperty(window,'localStorage',{value:parent.previewStorage,configurable:true})}catch(e){}
window.fetch=async function(url,opt={}){
 let u=String(url),d=parent.demoDesk,m=parent.demoMsg,a=opt.body?JSON.parse(opt.body):{},result={ok:true};
 if(opt.method==='POST'){
  if(u.endsWith('/api/w4b-desktop')){
   if(a.action==='geo-save')Object.assign(d.geo,a.geo);if(a.action==='save'){Object.assign(d.config,a.config);Object.assign(d,a.legacy)}
   if(a.action==='enable')d.modules[a.module].enabled=a.enabled;
   if(a.action==='pause'||a.action==='resume')d.modules[a.module].paused=a.action==='pause';
   if(a.action==='lcd-clock'){d.lcd.mhz=a.mhz;d.lcd.measured=a.mhz*1000;d.lcd.trial=30;}
   if(a.action==='lcd-confirm'){d.lcd.trial=0;d.geo.lcdMHz=d.lcd.mhz;}
   if(a.action==='lcd-repair')d.lcd.repairs++;
  }
  if(u.includes('/api/w4b-messages')){
   if(a.action==='save')Object.assign(m.config,a);if(a.action==='broker'){Object.assign(m.broker,a,{pending:true});delete m.broker.password;}
   if(a.action==='broker-cancel')m.broker.pending=false;
   if(a.action==='send'){m.items.unshift({status:'Publicado (demo)',peer:a.to,text:a.text});m.stamp++;m.count=m.items.length;}
   if(a.action==='clear'){m.items=[];m.count=0;m.stamp++;}
  }
 }else if(u.includes('/api/w4b-debug'))result=d;
 else if(u.includes('/api/w4b-lcd'))result=d.lcd;
 else if(u.includes('/api/w4b-messages'))result=m;
 return {ok:true,json:async()=>JSON.parse(JSON.stringify(result)),text:async()=>JSON.stringify(result)};
};
document.addEventListener('click',function(ev){
 const a=ev.target.closest('a');if(!a)return;let href=a.getAttribute('href')||'';
 if(href.startsWith('#'))return;
 ev.preventDefault();
 if(href.startsWith('/w4b-desktop'))parent.showPreview('desktop',href.includes('#')?href.split('#')[1]:'');
 else if(href==='/w4b-messages')parent.showPreview('messages','');
 else parent.notice('En el equipo: '+a.textContent.trim()+' ('+href+'). Esta vista no se conecta al hotspot.');
},true);
document.addEventListener('click',function(ev){let b=ev.target.closest('button.theme-toggle');if(!b)return;if(b.title==='Log out'||b.title.startsWith('Player:')){ev.preventDefault();ev.stopImmediatePropagation();parent.notice('Función disponible únicamente en el equipo.');}},true);
</script>"""
pages={k:v.replace('<head>','<head>'+intro,1) for k,v in pages.items()}
out='''<!doctype html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Vista previa web MMDVM Waveshare 4B v0.10.2</title>
<style>html,body{margin:0;height:100%;font:14px Arial,sans-serif}body{display:flex;flex-direction:column;background:#f0f0f0}header{padding:9px 15px;background:#f8f9fa;border-bottom:1px solid #dee2e6;display:flex;gap:10px;align-items:center;flex-wrap:wrap}header button{border:0;padding:8px 12px;border-radius:4px;color:white;background:#6c757d;cursor:pointer}header strong{color:#333}header small{color:#555}#hint{margin:0 12px;line-height:1.4;color:#333}iframe{flex:1;width:100%;border:0;min-height:0}</style>
<header><strong>v0.10.2 · Vista previa offline</strong><button onclick="showPreview('desktop')">Pantalla y escritorio</button><button onclick="showPreview('desktop','mundo')">Mundo / Atlas Solar</button><button onclick="showPreview('messages')">Mensajería</button><small>Datos de demostración; no se conecta al equipo.</small></header>
<div id="hint" role="status"></div><iframe id="view" title="Panel web del firmware"></iframe>
<script>
const pages=PAGES;window.demoDesk=DESK;window.demoMsg=MSG;
const mem={};window.previewStorage={getItem(k){return mem[k]??null},setItem(k,v){mem[k]=String(v)},removeItem(k){delete mem[k]}};
function notice(t){document.getElementById('hint').textContent=t}
function showPreview(k,anchor=''){notice('');const frame=document.getElementById('view');frame.onload=()=>{if(anchor)setTimeout(()=>frame.contentDocument.getElementById(anchor)?.scrollIntoView(),120);};frame.srcdoc=pages[k]}
showPreview('desktop');
</script></html>'''.replace('PAGES',safe(pages)).replace('DESK',safe(DESK)).replace('MSG',safe(MSG))
dest=ROOT/'docs/web-preview.html';dest.write_text(out)
print(dest, dest.stat().st_size)
