#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
adc=lib/Espressif-ES7210-1.5.2/src
gcc -std=c11 -Itests/host_es7210_stubs -I"$adc" tests/test_es7210_upstream.c "$adc/es7210.c" "$adc/esp_codec_dev_if.c" -o "$tmp/test_es7210_upstream"
"$tmp/test_es7210_upstream"
for test in test_argentina test_globe_renderer test_solar_and_orbit test_globe081 test_globe090 test_atlas_solar test_province_callsign; do
  g++ -std=c++17 -O2 -I. -Itests/host_globe_stubs "tests/$test.cpp" src/display/waveshare_globe.cpp -o "$tmp/$test"
  "$tmp/$test"
done
for test in test_globe_math test_module_policy test_profile test_message_wire test_rf_entry test_mic_pcm test_keyboard test_power test_time_mark; do
  g++ -std=c++17 -DBOARD_WAVESHARE_4B -I. "tests/$test.cpp" -o "$tmp/$test"
  "$tmp/$test"
done
g++ -std=c++17 -DBOARD_WAVESHARE_4B -Itests/host_power_stubs -I. tests/test_power_driver.cpp src/display/w4b_power.cpp -o "$tmp/test_power_driver"
"$tmp/test_power_driver"
g++ -std=c++17 -O2 -Itests/host_msg_stubs -I. tests/test_message_service.cpp src/services/w4b_messages.cpp -o "$tmp/test_message_service"
"$tmp/test_message_service"
for test in test_factory_profile test_modular_profile test_weather_relay test_weather_push test_rc2_controls test_crossmode_contracts test_081_controls test_090_controls test_message_web test_province_integration test_native_web test_ota_mic_contract test_power_contract; do
  python "tests/$test.py"
done
g++ -std=c++17 -O2 -I. tests/test_crossmode.cpp src/mmdvm/{ysf2dmr_codec,nxdn2dmr_codec,ysf_codec,nxdn_codec,dmr_encode,dmr_lc}.cpp -o "$tmp/test_crossmode"
"$tmp/test_crossmode"
g++ -std=c++17 -O2 -I. tests/test_crossmode_imbe.cpp src/mmdvm/{ysfp25_codec,ysf_codec,p25_codec}.cpp -o "$tmp/test_crossmode_imbe"
"$tmp/test_crossmode_imbe"
g++ -std=c++17 -O2 -I. tests/test_ysf_origin.cpp src/mmdvm/{w4b_ysf_origin,ysfp25_codec,p25_codec,ysf2dmr_codec,ysf_codec,dmr_encode,dmr_lc}.cpp -o "$tmp/test_ysf_origin"
"$tmp/test_ysf_origin"
gcc -I. tests/test_qr.c src/display/qr/qrcodegen.c -o "$tmp/test_qr"
"$tmp/test_qr" > "$tmp/qr.pbm"
echo "PASS: QR generation"
if [ "${1:-}" = "--with-bin" ]; then
  python tests/test_ota_images.py
  python tests/test_usb_recovery.py
  g++ -std=c++17 -DBOARD_WAVESHARE_4B -DW4B_HOST_OTA_QUIET -DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1 -Itests/host_ota_stubs -I. tests/test_ota_guard.cpp src/system/w4b_ota.cpp src/system/fw_board_check.cpp -o "$tmp/test_ota_guard"
  "$tmp/test_ota_guard" bin/firmware.bin
  "$tmp/test_ota_guard" bin/firmware.bin previous
  (cd bin && sha256sum -c SHA256SUMS.txt)
fi
g++ -std=c++17 -DBOARD_WAVESHARE_4B -Itests/host_admin_stubs -I. -fsyntax-only src/display/w4b_touch_forms.cpp tests/host_touch_menu.cpp src/display/w4b_touch_directory.cpp
g++ -std=c++17 -Itests/host_admin_stubs -I. tests/test_touch_admin.cpp src/display/w4b_touch_admin.cpp -o "$tmp/test_touch_admin"
"$tmp/test_touch_admin"
g++ -std=c++17 -Itests/host_admin_stubs -I. tests/test_touch_directory.cpp src/display/w4b_touch_directory.cpp -o "$tmp/test_touch_directory"
"$tmp/test_touch_directory"
g++ -std=c++17 -Itests/host_admin_stubs -I. tests/test_touch_rf_flow.cpp src/display/w4b_touch_admin.cpp -o "$tmp/test_touch_rf_flow"
"$tmp/test_touch_rf_flow"
python tests/test_touch_catalog.py
g++ -std=c++17 -O2 -I. tests/test_terminal_wire.cpp src/mmdvm/{ysfp25_codec,ysf_codec,p25_codec,ysf2dmr_codec,dmr_encode,dmr_lc}.cpp -o "$tmp/test_terminal_wire"
"$tmp/test_terminal_wire"
g++ -std=c++17 -O2 -I. tests/test_native_packets.cpp src/mmdvm/{p25_codec,nxdn2dmr_codec,nxdn_codec,ysf2dmr_codec,ysf_codec,dmr_encode,dmr_lc,dstar_codec}.cpp -o "$tmp/test_native_packets"
"$tmp/test_native_packets"
root="$PWD"
mkdir "$tmp/vocoder"
(cd "$tmp/vocoder" && gcc -O2 -DNDEBUG -c "$root"/src/display/vocoder/ambe/*.c "$root"/src/display/vocoder/rf/mbe/*.c "$root"/src/display/vocoder/codec2/*.c)
g++ -std=c++17 -O2 -I. tests/test_native_vocoder.cpp src/display/w4b_vocoder.cpp "$tmp"/vocoder/*.o -lm -o "$tmp/test_native_vocoder"
"$tmp/test_native_vocoder"
g++ -std=c++17 -O2 -I. tests/test_native_ysf_bridge.cpp src/display/w4b_vocoder.cpp src/mmdvm/{ysf2dmr_codec,ysf_codec,dmr_encode,dmr_lc,ysfp25_codec,p25_codec}.cpp "$tmp"/vocoder/*.o -lm -o "$tmp/test_native_ysf_bridge"
"$tmp/test_native_ysf_bridge"
g++ -std=c++17 -DBOARD_WAVESHARE_4B -Itests/host_terminal_stubs -Itests/host_admin_stubs -I. tests/test_terminal_service.cpp src/display/w4b_terminal.cpp src/display/w4b_vocoder.cpp "$tmp"/vocoder/*.o -lm -o "$tmp/test_terminal_service"
"$tmp/test_terminal_service"
g++ -std=c++17 -O2 -I. tests/test_agc_live.cpp -o "$tmp/test_agc_live"
"$tmp/test_agc_live"
g++ -std=c++17 -O2 -Itests/host_terminal_stubs -I. tests/test_live_counters.cpp src/system/w4b_live_stats.cpp -o "$tmp/test_live_counters"
"$tmp/test_live_counters"
python tests/test_live_contract.py
python tests/test_release1.py
node tests/test_pages_installer.mjs
node --check extras/radio-terminal/relay.cjs
node tests/test_ota_ui.js
echo "Host tests complete; hardware validation remains separate."
