from pathlib import Path
import re
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
forms=read('src/display/w4b_touch_forms.cpp')
routes=re.findall(r'\{"(/api/[^"]+)",\{',forms)
registered=[]
for p in list((r/'src/web/handlers').glob('*.cpp'))+[r/'src/system/system_webserver.cpp']:
 registered+=re.findall(r'W4BAdmin::bind\(server, "([^"]+)"',p.read_text())
assert len(routes)==67 and len(set(routes))==len(registered)==66
assert set(routes)==set(registered)
nav=read('src/web/include/navigation.h')
menu=read('src/display/w4b_touch_menu.inc')
paths=set(re.findall(r"nav \+= \"<a href='([^']+)'",nav))
# All actual web handler forms remain bound. Browser-only and absent hardware
# are deliberately not duplicated in the LCD catalog.
assert '/system-sdcard' not in menu and '/player' not in menu
assert all(x in menu for x in ['/mode-ysf','/mode-dmr','/system-wifi','/system-admin','/system-modem','/system-firmware','/system-backup','/w4b-live','/w4b-desktop','/w4b-messages','/w4b-power'])
assert 'quickReflector' in menu and 'openDirectoryForm' in menu
core=read('src/display/w4b_touch_admin.cpp')
assert 'MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT' in core and 'vTaskCreate' not in core
assert 'W4BAdmin::service();' in read('src/system/system_webserver.cpp')
assert 'w4b_lang' in core and 'CONFLICT' in core
assert 'W4BAdmin::language()' in read('src/web/handlers/w4b_desktop_api.h')
assert 'W4BDirectory::service();' in read('src/system/system_webserver.cpp')
assert 'ADMIN_DIR' in menu and 'selectDir' in menu
assert 'quickFrequency' in menu and 'drawRfQuick' in menu and 'formParent' in menu
assert 'restartRfNow' in menu and 'W4BRfEntry::parseMHz' in menu
print(f'PASS: {len(routes)} forms / shared endpoints, applicable LCD categories, 8 groups, language and no additional task')
