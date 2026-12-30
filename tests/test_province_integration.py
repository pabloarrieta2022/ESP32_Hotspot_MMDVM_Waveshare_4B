from pathlib import Path
r=Path(__file__).resolve().parents[1]
lcd=(r/'src/display/waveshare_display.cpp').read_text()
assert 'settings().region&&iso&&!strcmp(iso,"AR")?W4BGlobe::provinceFromLocation(province.c_str(),city.c_str(),call.c_str())' in lcd
assert 'if(p)globe->focusProvince(p);else globe->focus(lat,lon,iso)' in lcd
assert '"LU1FXX","EA0TEST"' in lcd and '"LU1HXX","LW1MXX"' in lcd
assert 'const char* states[]={"","","","","","","",""}' in lcd
assert 'globe->solarMap()?std::max<uint32_t>(300u' in lcd
assert '1.0.0' in (r/'src/web/handlers/w4b_desktop_api.h').read_text()
print('PASS: provincial callsign wiring for live/last-heard/developer-test, all styles and existing refresh limit')
