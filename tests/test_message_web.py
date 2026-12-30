"""Verify web controls, request data, access gates and cross-mode isolation."""
from pathlib import Path
import json,re,shutil,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
page=(root/'src/web/pages/w4b_messages_page.h').read_text()
api=(root/'src/web/handlers/w4b_desktop_api.h').read_text()
lcd=(root/'src/display/waveshare_display.cpp').read_text()
mqtt=(root/'src/services/service_mqtt.cpp').read_text()
dmr=(root/'src/mmdvm/mmdvm_dmr.cpp').read_text()
assert 'void messageStatus(){\n if(!desktopAuth())return;' in api
assert 'void messagePost(){\n if(!desktopAuth())return;' in api
assert 'if(W4BMsg::mqttReceive(topic,payload,length))return;' in mqtt
assert 'W4BMsg::mqttService(mqttClient,true)' in mqtt
assert dmr.count('mmdvmActiveMode==MMDVM_MODE_DMR)W4BMsg::observeDmr')==2
assert 'case MSG_BROKER:drawMsgBroker()' in lcd and 'touchMessage(x,y)' in lcd
assert 'j["password"]' not in api
assert 'p.textContent=v.text' in page
if not shutil.which('node'):
 print('PASS: messaging source contracts; DOM test skipped');raise SystemExit
ids=re.findall(r'\bid="([^"]+)"',page.split('<script>')[0]);assert len(ids)==len(set(ids))
js=page.split('<script>',1)[1].split('</script>',1)[0].replace('refresh();setInterval(refresh,3000);','')
fixture={'config':{'enabled':True,'ip':True,'monitor':False,'alert':True,'node':'W4B-A','group':'local'},'broker':{'enabled':True,'host':'broker.lan','port':1883,'user':'test','pending':False},'ready':True,'connected':True,'pending':0,'count':1,'stamp':1,'items':[{'status':'Recibido IP','peer':'PC','text':'<img src=x>'}]}
harness="""
const assert=require('node:assert/strict');let posts=[];let nodes=new Map();
class E {constructor(){this.children=[];this.value='';this.checked=false;}append(...v){this.children.push(...v)}replaceChildren(){this.children=[];}}
for(let id of IDS)nodes.set(id,new E());
const document={getElementById:id=>nodes.get(id),createElement:()=>new E(),hidden:false};
const fixture=FIXTURE;
const fetch=async(url,o)=>{if(o&&o.method==='POST'){posts.push(JSON.parse(o.body));return {ok:true}}return {ok:true,json:async()=>fixture}};
""".replace('IDS',json.dumps(ids)).replace('FIXTURE',json.dumps(fixture))
checks="""
(async()=>{await refresh();assert.equal(e('node').value,'W4B-A');assert.equal(e('history').children[0].children[1].textContent,'<img src=x>');e('dst').value='PC';e('body').value='Hola';await send();assert.deepEqual(posts[0],{action:'send',to:'PC',text:'Hola'});e('node').value='W4B-B';e('monitor').checked=true;save();await new Promise(r=>setTimeout(r,0));assert.equal(posts[1].node,'W4B-B');assert.equal(posts[1].monitor,true);e('pass').value='';broker();await new Promise(r=>setTimeout(r,0));assert.equal(posts[2].password,undefined);e('erase').checked=true;broker();await new Promise(r=>setTimeout(r,0));assert.equal(posts[3].password,'');console.log('PASS: messaging DOM data, text-only rendering, broker secret omitted and clear intent')})().catch(e=>{console.error(e);process.exitCode=1});
"""
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.js';p.write_text(harness+js+checks);subprocess.run(['node',str(p)],check=True)
