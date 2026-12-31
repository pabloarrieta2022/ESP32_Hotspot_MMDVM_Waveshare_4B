from pathlib import Path
import os, contextlib, threading, functools, http.server, json, hashlib
from playwright.sync_api import sync_playwright
root=Path.cwd()
class Quiet(http.server.SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
Handler=functools.partial(Quiet,directory=str(root/'docs'))
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler)
threading.Thread(target=srv.serve_forever,daemon=True).start()
url=f'http://127.0.0.1:{srv.server_port}/instalador-alternativo.html'
with sync_playwright() as p:
 browser=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH'),headless=True,args=['--no-sandbox'])
 page=browser.new_page(viewport={'width':1360,'height':1120},device_scale_factor=1)
 errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.goto(url);page.wait_for_selector('#state');page.wait_for_timeout(700)
 assert page.locator('#state').text_content()!='Verificando compatibilidad del navegador…',errors
 assert not errors,errors
 assert page.locator('#localCount, #globalBox, #shareBox').count()==0
 assert page.evaluate('localStorage.length')==0
 assert page.locator('img').evaluate_all('(els)=>els.every(e=>e.complete&&e.naturalWidth>0)')
 page.screenshot(path=str(root/'docs/images/webflasher-real.png'),full_page=True)
 print('PASS actual WebFlasher desktop render, images, vendor import and no JS exceptions')
 page.set_viewport_size({'width':390,'height':844});page.wait_for_timeout(100)
 assert page.evaluate('document.documentElement.scrollWidth <= innerWidth+1')
 print('PASS mobile layout no horizontal overflow')
 # Simulated browser driver: isolate flows, no physical writes.
 for mode in ['success','failure','wrongchip','badsha']:
  ctx=browser.new_context(viewport={'width':1200,'height':850})
  pg=ctx.new_page()
  pg.add_init_script("Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>({})},configurable:true});")
  js="""
  export class Transport{async disconnect(){}}
  export class ESPLoader{
    constructor(){this.chip={CHIP_NAME:'ESP32-S3',postConnect:async()=>{}};this.secureDownloadMode=false;}
    async detectChip(){if(MODE==='wrongchip')this.chip.CHIP_NAME='ESP32-C3'}
    async getSecurityInfo(){return {flashCryptCnt:0,parsedFlags:{}}}
    usesUsbJtagSerial(){return false} async usesUsbOtg(){return false}
    async runStub(){} async changeBaud(){} async detectFlashSize(){return '16MB'}
    async writeFlash(o){if(MODE==='failure')throw Error('simulated incomplete');o.reportProgress(0,50,100);if(!o.eraseAll||o.fileArray[0].address!==0)throw Error('invalid options');o.reportProgress(0,100,100)}
    async after(){}
  }
  """.replace('MODE',json.dumps(mode))
  data=b'X'*0x20001
  manifest={'version':'1.0.0','board':'waveshare-4b','size':len(data),'offset':0,'sha256':hashlib.sha256(data).hexdigest() if mode!='badsha' else '0'*64}
  pg.route('**/vendor/esptool-js-0.8.1.js',lambda r:r.fulfill(status=200,content_type='application/javascript',body=js))
  pg.route('**/firmware/manifest.json',lambda r:r.fulfill(status=200,json=manifest))
  pg.route('**/firmware/firmware.factory.bin',lambda r:r.fulfill(status=200,body=data))
  pg.goto(url);pg.locator('#board').check();pg.locator('#erase').check();pg.locator('#connect').click()
  if mode in ('success','failure'):
   pg.wait_for_function("!document.querySelector('#install').disabled")
   pg.locator('#install').click()
   pg.wait_for_function("document.querySelector('#state').textContent.includes('verificado')||document.querySelector('#state').textContent.includes('interrumpida')")
   assert pg.locator('#percent').text_content()==('100%' if mode=='success' else '0%')
  else:
   pg.wait_for_function("document.querySelector('#state').textContent.includes('No se pudo')")
   assert pg.locator('#install').is_disabled()
   assert pg.locator('#percent').text_content()=='0%'
  print('PASS mock WebSerial',mode)
  ctx.close()
 browser.close()
srv.shutdown()
