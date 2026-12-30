"""Source contracts for experimental controls; not a substitute for board testing."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
lcd=(r/'src/display/waveshare_display.cpp').read_text()
weather=(r/'src/display/w4b_weather.cpp').read_text()
api=(r/'src/web/handlers/w4b_desktop_api.h').read_text()
assert 'mhz<6||mhz>8' in lcd
assert 'lcdDeadline.store(now+30000)' in lcd
assert 'lcdBaseline.load()*1000000UL' in lcd
assert 'lcdMHz{6}' in lcd and 'bootMHz*1000000UL' in lcd
assert 'waveshareCanRestart()' in lcd and 'W4BOta::state()==W4BOta::Idle' in lcd
assert 'fillRect(i*96,56,96,285' in lcd and 'fillRect(0,56,480,285' in lcd
assert 'aboutDragging&&page==ABOUT' in lcd and 'aboutPaused' not in lcd
assert 'WxAllocator alloc' in weather and 'JsonDocument doc(&alloc)' in weather
assert 'cacheValid(saved)&&saved.city==city' in weather and 'w.epoch<saved.epoch+3600' in weather
assert 'W4B_WEATHER_CA' in weather and 'setInsecure' not in weather
assert 'desktopAuth()' in api and 'lcd-clock' in api and 'lcd-confirm' in api and 'REINICIAR' in api
print('PASS: RC2 clock bounds/recovery, full-width patterns, manual credits, PSRAM JSON, bounded NVS cache and authenticated controls (source contracts)')
