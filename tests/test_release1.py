from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
ui=read('src/display/waveshare_display.cpp')
head=ui.split('void header(const char* title)')[1].split('void tag(')[0]
assert 'worldPower(true)' in head and '302' in head
assert 'if(!backlightOff){static uint32_t powerAt' in ui
assert 'button(204,9,124,34,"TX / DIAG"' in ui and 'x>=204&&x<328' in ui
assert 'tag(350,9,116' not in ui and 'tag(350,10,118' not in ui
assert 'BOOT_LOGO_MS=6000' in ui and 'By Pablo Arrieta' in ui and '"2027"' in ui
assert 'if(!active&&now-splashAt<BOOT_LOGO_MS)' in ui
ota=read('src/system/w4b_ota.cpp')
activate=ota.split('bool activate(Owner')[1].split('bool selectPrevious')[0]
assert activate.index('setPhase(5)')<activate.index('quietDisplay()')<activate.index('esp_ota_set_boot_partition')<activate.index('releaseDisplay()')
assert 'Imagen lista: autorice desde la web' in ui
for p in ['src/web/include/live_js.h','src/web/handlers/web_handlers_bootlogos.cpp','src/system/player_decoder.cpp','src/web/pages/player.h']:
 t=read(p)
 assert 'pabloarrieta2022/esp32_hotspot_mmdvm_waveshare_4b' in t.lower() and 'v1.0.0' in t
 assert 'raw.githubusercontent.com/javastraat/' not in t and 'cdn.jsdelivr.net/gh/javastraat/' not in t
assert 'ORIGIN_UPSTREAM_URL' in read('src/system/system_origin.h')
assert 'pabloarrieta2022' in read('include/config.h')
app=read('webflasher/app.js')
assert 'detectChip' in app and 'readMac(' not in app and 'SHA-256' in app
assert "size!=='16MB'" in app and "eraseAll:true" in app
assert app.index('await loader.writeFlash')<app.index('verified=true;progress(100)')
for term in ['localStorage','countLocal','sendEvent','counter.json','/v1/events','/v1/count']:
 assert term not in app,term
assert not (r/'webflasher/counter.json').exists()
assert not (r/'extras/webflasher-counter').exists()
for f in (r/'webflasher').rglob('*'):
 if f.is_file():
  dest=r/'docs'/f.relative_to(r/'webflasher')
  if f.relative_to(r/'webflasher').as_posix()=='index.html': dest=r/'docs/instalador-alternativo.html'
  assert dest.read_bytes()==f.read_bytes(),f
assert 'MAC:' not in app
print('PASS: common indicator, splash nonblocking OTA preemption, protected activation, release URLs, WebFlasher privacy and guards')
