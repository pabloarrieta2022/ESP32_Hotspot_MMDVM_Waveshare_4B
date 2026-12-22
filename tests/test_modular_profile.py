from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text()
lcd=read("src/display/waveshare_display.cpp")
wifi=read("src/system/system_wifi.cpp")
ino=read("esp32_mmdvm_hotspot.ino")
mgr=read("src/display/w4b_ui_settings.cpp")
audio=read("src/display/w4b_local_hw.cpp")
weather=read("src/display/w4b_weather.cpp")
globe=read("src/display/waveshare_globe.cpp")
web=read("src/web/handlers/web_handlers_hw_settings.cpp")
assert "Arduino_Canvas" not in lcd and "PsCanvas" not in lcd
assert lcd.count("new(std::nothrow) Arduino_RGB_Display")==1
assert "WIDTH,HEIGHT,rgb,0,false" in lcd
assert "Page page=WORLD" in lcd and all(x in lcd for x in ("MUNDO","RADIO","RED","SISTEMA","ADMIN_HOME"))
assert "FreeSansBold24pt7b" in lcd and "draw16bitRGBBitmap(80,49" in lcd
assert "!resources(42000" not in lcd and "heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)" in lcd
for method in ("wifiRequestLocalScan()","wifiRequestTry(","wifiRequestManualAP(true)","wifiRequestManualAP(false)","factoryResetMarker=FACTORY_RESET_MAGIC","disableAll()","serviceGlobe(active)","idleDue(","wanted(GLOBE)","globe->~Globe();free(globe)"):
    assert method in lcd,method
assert "WiFi.scanDelete()" in wifi and "WiFi.softAPConfig(AP_IP,AP_IP,AP_MASK,AP_FIRST,AP_IP)" in wifi
assert "esp_netif_dhcps_get_status" in wifi and "esp_netif_dhcps_start" in wifi
assert ino.index("W4BUI::beginSettings();")<ino.index("initWiFiTask();")<ino.index("initWaveshareDisplay();")
assert "w4b_mod52" in mgr and "w4b_mod60" in mgr and "w4b_mod51" in mgr and "ESP_RST_PANIC" in mgr and "resumeGlobeRecovery()" in mgr
assert "vQueueDelete(audioQueue)" in audio and "i2s_del_channel" in audio and "audioExited.store(true)" in audio and "wanted(IMU)" in audio and "pendingCue" in audio
assert "vTaskDelete(nullptr)" in weather and "wanted(WEATHER)" in weather and "claimTransient(WEATHER)" in weather and "viaRelay" in weather
assert "ATLAS_FLASH" in globe and "void Globe::end()" in globe and "free(pixels)" in globe
assert 'w4bFirmwareAuthorized(server)' in web and "setWeatherRelay" in web
assert "0.12.0_FULL_TOUCH_RC" in read("include/version.h")
print("PASS: direct framebuffer, v3 fonts, World-first, foreground lifecycle, wake/screensaver policy, WiFi/reset, authenticated web")
