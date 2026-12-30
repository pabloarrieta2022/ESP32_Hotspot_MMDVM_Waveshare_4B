from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(path):return (root/path).read_text()
model=read('src/display/w4b_power.cpp'); local=read('src/display/w4b_local_hw.cpp'); web=read('src/web/handlers/w4b_desktop_api.h'); ui=read('src/display/waveshare_display.cpp'); page=read('src/web/pages/w4b_power_page.h')
assert 'W4BPower::poll()' in local and 'W4BPower::begin()' in local
assert 'xTaskCreate' not in model and 'malloc' not in model
assert 'adc|1' in model and '0x30' in model and '0xa4' in model
assert 'waveshareCanRestart()' in model and 'w4b_power' in model
assert 'W4BPower::status()' in web and 'Wire.' not in web
assert 'worldPower()' in ui and 'POWER_CFG' in ui and 'openPower' in ui
assert 'fullReference' in ui and 'referenceOffset' in web
assert '/w4b-power' in web and '/w4b-power' in page
import subprocess,tempfile
with tempfile.NamedTemporaryFile(suffix='.js',mode='w') as f:
 f.write(page.split('<script>')[1].split('</script>')[0]);f.flush();subprocess.run(['node','--check',f.name],check=True)
assert 'P(POWER_CFG)' in read('src/display/w4b_touch_menu.inc')
assert '--wrap=dns_clear_cache' in read('platformio.ini')
assert 'LOCK_TCPIP_CORE()' in read('src/system/dns_cache_guard.cpp')
print('PASS: power service, cached web/UI, protected calibration and native menu')
