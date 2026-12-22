#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for test in test_argentina test_globe_renderer test_solar_and_orbit test_globe081 test_globe090 test_atlas_solar test_province_callsign; do
  g++ -std=c++17 -O2 -I. -Itests/host_globe_stubs "tests/$test.cpp" src/display/waveshare_globe.cpp -o "$tmp/$test"
  "$tmp/$test"
done
for test in test_globe_math test_module_policy test_profile test_message_wire; do
  g++ -std=c++17 -DBOARD_WAVESHARE_4B -I. "tests/$test.cpp" -o "$tmp/$test"
  "$tmp/$test"
done
g++ -std=c++17 -O2 -Itests/host_msg_stubs -I. tests/test_message_service.cpp src/services/w4b_messages.cpp -o "$tmp/test_message_service"
"$tmp/test_message_service"
for test in test_factory_profile test_modular_profile test_weather_relay test_weather_push test_rc2_controls test_crossmode_contracts test_081_controls test_090_controls test_message_web test_province_integration test_native_web; do
  python "tests/$test.py"
done
g++ -std=c++17 -O2 -I. tests/test_crossmode.cpp src/mmdvm/{ysf2dmr_codec,nxdn2dmr_codec,ysf_codec,nxdn_codec,dmr_encode,dmr_lc}.cpp -o "$tmp/test_crossmode"
"$tmp/test_crossmode"
g++ -std=c++17 -O2 -I. tests/test_crossmode_imbe.cpp src/mmdvm/{ysfp25_codec,ysf_codec,p25_codec}.cpp -o "$tmp/test_crossmode_imbe"
"$tmp/test_crossmode_imbe"
gcc -I. tests/test_qr.c src/display/qr/qrcodegen.c -o "$tmp/test_qr"
"$tmp/test_qr" > "$tmp/qr.pbm"
echo "PASS: QR generation"
if [ "${1:-}" = "--with-bin" ]; then
  python tests/test_ota_images.py
  g++ -std=c++17 -DBOARD_WAVESHARE_4B -Itests/host_ota_stubs -I. tests/test_ota_guard.cpp src/system/w4b_ota.cpp src/system/fw_board_check.cpp -o "$tmp/test_ota_guard"
  "$tmp/test_ota_guard" bin/firmware.bin
  "$tmp/test_ota_guard" bin/firmware.bin previous
  (cd bin && sha256sum -c SHA256SUMS.txt)
fi
g++ -std=c++17 -DBOARD_WAVESHARE_4B -Itests/host_admin_stubs -I. -fsyntax-only src/display/w4b_touch_forms.cpp tests/host_touch_menu.cpp src/display/w4b_touch_directory.cpp
g++ -std=c++17 -Itests/host_admin_stubs -I. tests/test_touch_admin.cpp src/display/w4b_touch_admin.cpp -o "$tmp/test_touch_admin"
"$tmp/test_touch_admin"
g++ -std=c++17 -Itests/host_admin_stubs -I. tests/test_touch_directory.cpp src/display/w4b_touch_directory.cpp -o "$tmp/test_touch_directory"
"$tmp/test_touch_directory"
python tests/test_touch_catalog.py
echo "Host tests complete; hardware validation remains separate."
