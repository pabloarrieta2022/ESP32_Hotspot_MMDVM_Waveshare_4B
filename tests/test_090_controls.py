from pathlib import Path
r=Path(__file__).resolve().parents[1]
root=r/'src'
core=(root/'mmdvm/mmdvm_mode.cpp').read_text()
lcd=(root/'display/waveshare_display.cpp').read_text()
web=(root/'web/pages/w4b_desktop_page.h').read_text()
api=(root/'web/handlers/w4b_desktop_api.h').read_text()
assert '"GIRAR"' not in lcd and '"CENTRAR"' not in lcd
assert 'globeTap(px,py)' in lcd and 'globe->pan(' in lcd
assert 'drawCountryFlag(worldIso' in lcd and 'drawCountryFlag(flagIso' in lcd
assert 'hideFlags:4096' in web and '0x1fff' in api
for n in ['ysf2nxdn','nxdn2ysf','ysf2p25','p252ysf']:
 s=(root/f'mmdvm/mmdvm_{n}.cpp').read_text()
 assert 'MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT' in s
 assert 'MALLOC_CAP_8BIT);' in s and 'if (!m) m = ' not in s
 assert n+'PrepareBuffers()' in core and n+'BufferBytes()' in core
 assert n+'ReleaseBuffers();' in s and n+'ReleaseBuffers();' in core
 assert 'MMDVM_MODE_'+n.upper() in lcd and '/mode-'+n in web
 assert '/mode-'+n in (root/'system/system_webserver.cpp').read_text()
print('PASS: eight modes in LCD/web; new bridges PSRAM preflight and release; flags and touch rules')
