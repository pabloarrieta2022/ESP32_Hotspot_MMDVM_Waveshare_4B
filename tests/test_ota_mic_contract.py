from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
ota=read('src/system/w4b_ota.cpp')
lcd=read('src/display/waveshare_display.cpp')
hw=read('src/display/w4b_local_hw.cpp')
rgb=read('lib/Arduino_GFX-1.6.7/src/databus/Arduino_ESP32RGBPanel.h')
panel=read('lib/Arduino_GFX-1.6.7/src/display/Arduino_RGB_Display.h')
terminal=read('src/display/w4b_terminal.cpp')
health=read('src/system/w4b_health.cpp')
open_flash=ota.split('static bool openFlash')[1].split('bool begin(Owner')[0]
assert open_flash.index('quietDisplay()') < open_flash.index('esp_ota_begin(')
begin=ota.split('bool begin(Owner')[1].split('static bool writeFlash')[0]
assert 'if(who==Web&&bufferWhole)allocateCache(expected)' in begin and 'esp_ota_begin(' not in begin
write=ota.split('static bool writeFlash')[1].split('static bool writeCachedImage')[0]
assert 'memcpy(flashBlock+flashUsed,data+off,n)' in write and 'esp_ota_write(handle,flashBlock,n)' in ota
assert 'MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT' in open_flash
assert 'MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT' in ota and 'n+1048576' in ota
cache=ota.split('static bool writeCachedImage')[1].split('static bool storeBytes')[0]
assert cache.index('openFlash(error)')<cache.index('writeFlash(') and 'releaseDisplay()' not in cache
finish=ota.split('bool finish(Owner')[1].split('bool activate(Owner')[0]
assert finish.index('writeCachedImage(error)') < finish.index('esp_ota_end(') < finish.index('esp_image_verify(') < finish.index('releaseDisplay()')
assert 'persisted.load()!=total' in finish and '!displayMustPark()' in finish
assert 'if(!full&&!(before==WORLD' in lcd and 'now-aboutFrameAt>=150' in lcd
web=read('src/web/pages/system_firmware.h')
assert 'x.upload.onload' in web and 'Esperando escritura y validacion' in web and 'No se reenvia automaticamente' in web
assert 'fwBlocks' in web and 'waitingValidation' in web and 'setInterval(updateElapsed,1000)' in web
assert 'blocks=16,blockWidth=22,pitch=26' in lcd and 'La pantalla se pausara' in lcd
assert 'preFlashNotice();' in cache and 'if(!opened){preFlashNotice();if(!openFlash(error))' in ota
assert 'drawKeyboard(W4BKeyboard::Decimal)' in read('src/display/w4b_touch_menu.inc')

activate=ota.split('bool activate(Owner')[1].split('bool selectPrevious')[0]
assert activate.index('quietDisplay()') < activate.index('esp_ota_set_boot_partition(')
branch=lcd.split('if(active&&W4BOta::displayMustPark())')[1].split('if(otaBlank){')[0]
assert 'digitalWrite(BL,BL_OFF)' in branch and 'audioQuiescentForOta()' in branch
assert branch.index('panel->suspendForOta()') < branch.index('otaParked=true') < branch.index('otaQuietAck.store(otaQuietRequest.load())')
assert 'io->sendCommand(0x28)' in branch and 'io->sendCommand(0x29)' in lcd
assert not any(x in branch for x in ('drawPage(', 'flushRegion(', 'drawOta(', 'resumeAfterOta('))
assert 'panel->resumeAfterOta(lcdMHz.load()*1000000UL)' in lcd and 'if(W4BOta::displayMustPark())continue;' in lcd
assert 'if(!lcdWorker.load())return true' in lcd and 'if(!displayReady.load())return true' not in lcd
assert 'esp_lcd_panel_del(_panel_handle)' in rgb and '_panel_handle=nullptr' in rgb
assert '_rgbpanel->releaseForOta()' in panel and '_framebuffer=nullptr' in panel
assert '_framebuffer=_rgbpanel->getFrameBuffer' in panel
assert 'es7210_codec_new(&cfg)' in hw and 'cfg.mic_selected=ES7210_SEL_MIC1|ES7210_SEL_MIC2' in hw
assert 'audio_codec_delete_codec_if(micAdc)' in hw
a=hw.split('bool adcEnable(){')[1].split('constexpr unsigned MIC_TEST_FRAMES')[0]
assert a.index('micAdc->set_fs') < a.index('micAdc->enable') < a.index('micAdc->set_mic_gain') < a.index('micAdc->mute_mic')
assert 'analog==0x43' in a and '!(m1&3)&&!(m2&3)' in a
assert 'I2S_STD_SLOT_BOTH' in hw and 'if(settle)' in hw and 'micBuffer[testPos]=p' in hw
assert 'memcpy(micRawBuffer+testPos*640,terminalSamples,1280)' in hw
assert 'src[i*2+channel]' in hw and 'free(micRawBuffer)' in hw
assert 'setLocalTest(true)' in hw and 'testing.load()||!safe()' in terminal and 'return !testing.load()&&safe()' in terminal
assert 'return !audioQueue&&!terminalChannel&&!W4BTerminal::localTest();' in hw
assert 'MicTestKind::Codec2' not in hw+lcd and 'codec2Worker' not in hw and 'testNames[]={"PCM16","PCM8"}' in lcd
assert 'm17?24576u' in hw and 'MMDVM_MODE_M17&&m17Linked()' in terminal
assert 'heap_caps_malloc(320*sizeof(int16_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)' in terminal
assert 'LocalWifiNetwork* networks=nullptr' in lcd and 'free(networks)' in lcd
assert 'esp_ota_mark_app_valid_cancel_rollback()' in ota and 'millis()<120000' in ota
assert 'RTC_NOINIT_ATTR Checkpoint retained' in health and 'w4b_bootdiag' in health
checkpoint=health.split('void checkpoint(')[1].split('void begin()')[0];assert 'Preferences' not in checkpoint and 'putBytes' not in checkpoint
assert 'W4BOta::state()!=W4BOta::Idle' in health and 'now>=30000' in health
assert 'esp_ota_get_boot_partition()' in health and 'esp_ota_get_state_partition(p,&state)' in health
assert 'menuCard(12,y,456,51)' in read('src/display/w4b_touch_menu.inc')
print('PASS: single-interval OTA and full PSRAM staging, separate received/written counters, PCM diagnostics, C2 lab removed, M17 retained, PSRAM allocations, reset and OTA telemetry, shared menu cards (source contracts)')
