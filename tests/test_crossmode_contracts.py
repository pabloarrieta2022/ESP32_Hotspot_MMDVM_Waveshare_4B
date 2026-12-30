from pathlib import Path
r=Path(__file__).resolve().parents[1]
for path in ['ysf2dmr','dmr2ysf','nxdn2dmr','dmr2nxdn']:
    s=(r/f'src/mmdvm/mmdvm_{path}.cpp').read_text()
    assert 'MALLOC_CAP_SPIRAM' in s
    assert f'{path}PrepareBuffers()' in s
    assert 'xQueueCreateStatic(' in s and 'xQueueCreate(' not in s
    assert 'MALLOC_CAP_INTERNAL' not in s
m=(r/'src/mmdvm/mmdvm_mode.cpp').read_text().split('static void doSwitch(uint8_t to)')[1]
assert m.index('prepareCross(to)')<m.index('stopMode(from)')
assert m.index('!dmrParked')<m.index('applyModemConfig(to, true)')
a=(r/'src/system/system_activity.cpp').read_text()
assert 'setDmrCrossCallRoute' in a and 'dmrNetworkIsBrandMeister()' in a
assert 'live-hose' in (r/'src/web/include/live_js.h').read_text()
p=(r/'src/display/w4b_profiles.cpp').read_text()
assert 'mmdvmCrossMode(p.mode)?v.putBytes(k,&pv' in p and 'if(len==sizeof(p))' in p
print('PASS: lazy PSRAM only, switch preflight, UART ownership, native profiles and Hoseline preservation (source contracts)')
