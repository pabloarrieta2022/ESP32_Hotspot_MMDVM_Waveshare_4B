"""W4B web DOM and settings payload checks plus API source contracts."""
from pathlib import Path
import json,re,shutil,subprocess,tempfile
r=Path(__file__).resolve().parents[1]
page=(r/'src/web/pages/w4b_desktop_page.h').read_text()
api=(r/'src/web/handlers/w4b_desktop_api.h').read_text()
lcd=(r/'src/display/waveshare_display.cpp').read_text()
geo=(r/'src/display/w4b_desktop.cpp').read_text()
assert 'confirmLcdPreference' in lcd and 'w4b_geo81' in geo
assert 'saveGeoOptions(g)&&saveOptions(s)' in api and 'setModule(Module(m)' in api
assert 'setModule(GLOBE,true)' in api and 'desktopAuth()' in api
assert 'flushRegion(80,49' in lcd and 'releaseScratch()' in lcd
assert 'settings().region' in lcd and 'focusProvince(p)' in lcd
assert 'lcdMeasuredKHz' in lcd and 'lcdBaseline.store(lcdMHz.load())' in lcd
js=page.split('<script>',1)[1].split('</script>',1)[0].replace('refresh();setInterval(pollLCD,2500);','')
if not shutil.which('node'):
 print('PASS: control source contracts; Node DOM test skipped (node unavailable)')
 raise SystemExit(0)
ids=re.findall(r'\bid="([^"]+)"',page.split('<script>',1)[0])
fixture={'config':{'flags':4095,'palette':2,'frame':2,'clock':4,'weatherPeriod':2,'nightStart':22,'nightEnd':7,'keys':[0,1,2,3,4,5],'levels':[0,1,2,3,4,5,0]},'sound':True,'chime':True,'key3':True,'voice':False,'volume':2,'weatherPush':False,'city':0,'cities':['Rosario','Madrid'],'delayIndex':3,'rotation':2,'invertX':True,'invertY':False,'screenOff':True,'telemetry':False,'developer':True,'modules':[{'name':str(i),'state':'Listo','enabled':True,'paused':False} for i in range(7)],'traceNames':['Radio','Red','UI','Clima','Audio','RTC','Recursos'],'geo':{'style':5,'motion':1,'home':'AR','returnIndex':2,'transition':2,'autoTheme':True,'protocolColor':True,'adaptive':True,'showCount':True,'region':True,'lcdMHz':6,'recoveryHold':False},'lcd':{'mhz':6,'measured':6000,'trial':0,'bounce':5,'repairs':0,'status':'OK'},'ram':23000,'block':12000,'psram':7000000,'rtc':True,'ntp':True,'activeMode':'DMR','rfMode':'DMR','crossPsram':0,'audio':'OK','weather':'OK','weatherData':{'valid':True,'temp':23,'cache':False},'wxDiag':{'http':200,'tls':0,'bytes':100,'ram':20000,'block':10000},'notices':[]}
# Minimal DOM that rejects duplicate IDs and verifies actual form values on POST.
harness="""
const assert=require('node:assert/strict');
let nodes=new Map(), posts=[];
class E {constructor(t){this.type=t;this.children=[];this.value='';this.checked=false;}set id(x){assert(!nodes.has(x),'Duplicate id '+x);nodes.set(x,this);this._id=x;}get id(){return this._id;}append(...a){this.children.push(...a)}add(a){this.children.push(a)}replaceChildren(){const drop=e=>{if(e&&typeof e==='object'){if(e.id)nodes.delete(e.id);(e.children||[]).forEach(drop)}};this.children.forEach(drop);this.children=[];}}
class Option{constructor(txt,i){this.text=txt;this.value=i}}
const document={getElementById:id=>nodes.get(id),createElement:t=>new E(t),hidden:false};
for(let id of IDS){let e=new E('div');e.id=id;}
const fixture=FIXTURE;
const fetch=async(url,o)=>{if(o&&o.method==='POST'){posts.push(JSON.parse(o.body));return {ok:true,json:async()=>({ok:true})}}return {ok:true,json:async()=>fixture}};
"""
harness=harness.replace('IDS',json.dumps(ids)).replace('FIXTURE',json.dumps(fixture))
checks="""
(async()=>{render(fixture);assert.equal(el('keyEnabled').checked,true);assert.equal(el('keyAction3').value,3);el('keyAction3').value=9;el('hideFlags').checked=true;el('keyEnabled').checked=false;el('clock').value=4;el('city').value=1;await save();assert.equal(posts[0].legacy.key3,false);assert.equal(posts[0].config.keys[3],9);assert.equal(posts[0].config.flags & 4096,4096);assert.equal(posts[0].config.clock,4);assert.equal(posts[0].legacy.city,1);assert.equal(el('style'),undefined);el('home').value='ES';el('region').checked=false;await saveGeo();assert.equal(posts[1].geo.style,6);assert.equal(posts[1].geo.autoTheme,false);assert.equal(posts[1].geo.home,'ES');assert.equal(posts[1].geo.region,false);assert.equal(posts[1].geo.motion,1);el('clock').value=2;el('appear').onchange();el('motion').value=2;el('geo').onchange();await saveGeo();assert.equal(el('clock').value,2);assert.equal(posts[2].geo.style,6);el('motion').value=0;el('geo').onchange();await save();assert.equal(el('motion').value,0);assert.equal(posts[3].config.clock,2);console.log('PASS: unique web IDs, re-render, independent KEY3, geometry and general save payloads, independent unsaved drafts')})().catch(e=>{console.error(e);process.exitCode=1});
"""
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.js';p.write_text(harness+js+checks);subprocess.run(['node',str(p)],check=True)
