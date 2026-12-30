from pathlib import Path
import re, subprocess, tempfile
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
for f in ['mmdvm_dmr','mmdvm_ysf','mmdvm_m17','mmdvm_dstar','tgrefl_link']:
 s=read('src/mmdvm/'+f+'.cpp')
 assert 'W4BLive::send(' in s and 'W4BLive::parse(' in s
 assert not re.search(r'\b(?:dmrUdp|udp|m_udp)\.(?:parsePacket|endPacket)\(',s)
s=read('src/display/waveshare_display.cpp')
assert 'header("Atlas Solar")' in s and 'worldMeter()' in s and 'worldLinkInfo(true)' in s
assert '"DEMO"' not in s and 'MAP_TEST' in s
assert 'panel->flushRegion(200,5,128,38)' in s and 'liveRelease()' in s
m=read('src/display/w4b_live_lcd.inc')
assert 'MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT' in m and 'liveChart' in m
api=read('src/web/handlers/w4b_desktop_api.h')
assert 'server.on("/api/w4b-live",HTTP_GET,liveStatus)' in api and 'if(!desktopAuth())return;' in api and 'W4BLive::snapshot()' in api
page=read('src/web/pages/w4b_live_page.h')
assert 'document.hidden||busy' in page and 'setInterval(poll,2000)' in page and 'textContent' in page
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'live.js';p.write_text(re.search(r'<script>(.*?)</script>',page,re.S).group(1));subprocess.run(['node','--check',str(p)],check=True)
print('PASS: real radio UDP counters, live LCD pages and meter region, protected status API, browser polling lifecycle and JavaScript syntax')
