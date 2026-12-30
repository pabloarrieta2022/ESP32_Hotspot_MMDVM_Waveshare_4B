"""Exercise the real host-built native shell, route discoverability and form preservation."""
from pathlib import Path
from html.parser import HTMLParser
import re, subprocess, tempfile
r=Path(__file__).resolve().parents[1]
class Page(HTMLParser):
 def __init__(self):
  super().__init__();self.ids=[];self.hrefs=[];self.nav=0;self.footer=0;self.styles=0
 def handle_starttag(self,t,attrs):
  a=dict(attrs)
  if 'id' in a:self.ids.append(a['id'])
  if t=='a' and 'href' in a:self.hrefs.append(a['href'])
  if t=='nav' and a.get('class')=='navbar':self.nav+=1
  if t=='div' and a.get('class')=='footer-links':self.footer+=1
  if t=='style':self.styles+=1
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);exe=p/'host_web'
 subprocess.run(['g++','-std=c++17','-DBOARD_WAVESHARE_4B','-Itests/host_web_stubs','-I.','tests/host_web_pages.cpp','-o',str(exe)],cwd=r,check=True)
 subprocess.run([str(exe),tmp],check=True)
 for file in ['desktop.html','messages.html','power.html']:
  s=(p/file).read_text();page=Page();page.feed(s)
  assert page.nav==page.footer==1 and page.styles==2, (page.nav,page.footer,page.styles)
  assert len(page.ids)==len(set(page.ids)),file
  assert all(x in page.hrefs for x in ['/','/live','/system-hardware','/w4b-desktop','/w4b-desktop#mundo','/w4b-messages','/service-mqtt','/system-firmware'])
  assert "localStorage.getItem('theme')" in s and "function toggleTheme()" in s and "function logoutNow()" in s
  assert ':root{color-scheme:dark' not in s and 'uiConfirm(' in s
  assert s.count('<!DOCTYPE html>')==1 and s.endswith('</body></html>')
api=(r/'src/web/handlers/w4b_desktop_api.h').read_text()
assert 'sendPage(getW4BDesktopPageHTML' in api and 'sendPage(getW4BMessagesPageHTML' in api
assert 'if(desktopAuth()){++requestCount;server.sendHeader("Cache-Control","no-store");sendPage(' in api
home=(r/'src/web/pages/main.h').read_text()
for url in ['/w4b-desktop','/w4b-desktop#mundo','/w4b-messages']:assert "href='"+url+"'" in home
hardware=(r/'src/web/pages/system_hardware.h').read_text()
assert 'HtmlOut html; w4bPageBegin(' in hardware and 'w4bPageEnd(html)' in hardware
assert 'waveshareLcdClockMHz()' in hardware
for name in ['toggle','off','options','advanced','profile-save','profile-load','relay','calibrate']:assert "value='"+name+"'" in hardware
print('PASS: original streamed stylesheet, navbar, links, footer, theme, dialogs, route auth, unique IDs and hardware forms')
