#include "src/display/w4b_terminal.h"
#include "src/system/voice_tap.h"
#include "src/display/w4b_touch_admin.h"
#include "src/display/waveshare_display.h"
#include "src/display/w4b_ui_settings.h"
#include "src/display/w4b_weather.h"
#include "src/display/w4b_profiles.h"
#include "src/web/handlers/w4b_desktop_api.h"
#include <ArduinoJson.h>
#include "src/system/w4b_ota.h"
/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

/*
 * web_handlers_hw_settings.cpp - Hardware Settings Routes (LED, OLED, SD card, OTA, Security, Ethernet SPI)
 *
 * Extracted from web_handlers_settings.cpp.
 * All routes registered here use the global `server` object (extern WebServer server).
 *
 * Routes:
  *   /api/oled-framebuffer         - raw OLED framebuffer (128x64 monochrome)
  *   /api/save-led-button-settings + reset
  *   /api/save-oled-settings + reset
  *   /api/save-eth-settings + reset    - Ethernet SPI pins
  *   /api/save-sdcard-settings + reset
  *   /api/save-ota-settings + reset    - ArduinoOTA config
  *   /api/save-security-settings + reset - web auth credentials
 */

#include "src/web/handlers/web_handlers_hw_settings.h"
#include "src/system/system_webserver.h"
#include "src/system/system_logger.h"
#include "src/system/system_oled.h"
#include <Adafruit_SSD1306.h>   // SSD1306_DISPLAYON/OFF/SETCONTRAST opcode values - same bytes on SH1106
#include "include/config.h"
#include "src/system/sdcard_handlers.h"

extern int ledPin;
extern int buttonPin;
extern bool oledEnabled;
extern bool oledSh1106;
extern int i2cSdaPin;
extern int i2cSclPin;
extern int oledI2cAddress;
extern int oledWidth;
extern int oledHeight;
extern bool sdcardEnabled;
extern int spiMisoPin;
extern int spiMosiPin;
extern int spiSclkPin;
extern int sdCsPin;
extern bool ethEnabled;
extern bool ethDebug;
extern bool webEnabled;
extern uint16_t webServerPort;
extern String webUsername;
extern String webPassword;
extern void saveSettings();

void registerHwSettingsRoutes()
{
  registerDesktopRoutes();
#ifdef BOARD_WAVESHARE_4B
  server.on("/api/w4b-terminal-config",HTTP_POST,[](){
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}
    auto val=[](const char*k){return server.arg(k)=="1";};
    String gain=server.arg("gain");int g=gain.toInt();
    if(gain!=String(g)||g<0||g>100){server.send(400,"text/plain","Invalid mic gain");return;}
    auto opt=W4BTerminal::interop();bool updateInterop=server.hasArg("interopPresent");
    if(updateInterop){String dg=server.arg("dgid"),mi=server.arg("mic");int d=dg.toInt(),m=mi.toInt();
      if(dg!=String(d)||mi!=String(m)||d<0||d>99||m<0||m>2){server.send(400,"text/plain","Invalid DG-ID / microphone");return;}
      opt={val("legacy"),val("txAgc"),uint8_t(d),uint8_t(m)};
    }
    if(updateInterop&&!W4BTerminal::setInterop(opt)){server.send(409,"text/plain","Radio / OTA activa o error NVS");return;}
    if(!W4BTerminal::audioOptions(g,val("wide"))||!W4BTerminal::configure(val("enabled"),val("monitor"),val("tx"))||(server.hasArg("agcPresent")&&!W4BTerminal::setAgc(val("agc")))){server.send(409,"text/plain","Radio / OTA activa o error NVS");return;}
    server.sendHeader("Location","/system-hardware");server.send(303,"text/plain","Guardado");
  });
  // Old LAN clients must not inject PCM or digital frames into the autonomous terminal.
  server.on("/api/w4b-terminal-io",HTTP_POST,[](){server.send(410,"text/plain","Native vocoder; LAN relay retired");});
#endif

  server.on("/api/w4b-ui",HTTP_POST,[](){
    using namespace W4BUI;
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion como administrador");return;}
    if(W4BOta::state()!=W4BOta::Idle){server.send(409,"text/plain","OTA activa");return;}
    String action=server.arg("action");bool ok=false;
    if(action=="toggle"){
      String m=server.arg("module"),en=server.arg("enabled");int i=m.toInt();
      if(m!=String(i)||i<0||i>=COUNT_MODULES||(en!="0"&&en!="1")){server.send(400,"text/plain","Modulo no valido");return;}
      ok=setModule(Module(i),en=="1");
    }else if(action=="off"){
      ok=disableAll();
    }else if(action=="options"){
      auto s=settings();String city=server.arg("city"),vol=server.arg("volume"),delay=server.arg("delay");
      int c=city.toInt(),v=vol.toInt(),d=delay.toInt();
      if(city!=String(c)||vol!=String(v)||delay!=String(d)||c<0||c>=cityCount||v<0||v>100||d<0||d>=IDLE_COUNT){server.send(400,"text/plain","Opciones no validas");return;}
      s.city=c;s.volume=v;s.delayIndex=d;s.voice=server.hasArg("voice");s.invertX=server.hasArg("invertX");s.invertY=server.hasArg("invertY");ok=saveOptions(s);
    }else if(action=="advanced"){
      auto s=settings();String rot=server.arg("rotation");int r=rot.toInt();if(rot!=String(r)||r<0||r>3){server.send(400,"text/plain","Orientacion invalida");return;}
      s.rotation=r;s.region=server.hasArg("region");s.chime=server.hasArg("chime");s.screenOff=server.hasArg("screenOff");s.key3=server.hasArg("key3");s.weatherPush=server.hasArg("weatherPush");s.telemetry=server.hasArg("telemetry");ok=saveOptions(s);
    }else if(action=="profile-save"||action=="profile-load"){
      String id=server.arg("slot");int i=id.toInt();if(id!=String(i)||i<0||i>=PROFILE_COUNT){server.send(400,"text/plain","Perfil invalido");return;}
      if(action=="profile-load"&&server.arg("confirm")!="SI"){server.send(400,"text/plain","Confirme reinicio");return;}
      ok=action=="profile-save"?captureProfile(i,server.arg("name").c_str()):queueProfile(i);
    }else if(action=="relay"){ok=setWeatherRelay(server.arg("relay").c_str());if(!ok){server.send(400,"text/plain","Use IP privada IPv4:puerto, o vacio para HTTPS directo");return;}}else if(action=="calibrate"){requestCalibration();ok=true;}
    else{server.send(400,"text/plain","Accion no valida");return;}
    if(!ok){server.send(503,"text/plain","No se pudo guardar");return;}
    server.sendHeader("Location","/system-hardware");server.send(303,"text/plain","Guardado");
  });
  server.on("/api/w4b-weather",HTTP_POST,[](){
    if(!w4bFirmwareAuthorized(server)&&!(webPassword!=WEB_PASSWORD&&server.authenticate(webUsername.c_str(),webPassword.c_str()))){server.send(401,"text/plain","Autenticacion requerida");return;}
    if(W4BOta::state()!=W4BOta::Idle){server.send(409,"text/plain","OTA activa");return;}
    const String body=server.arg("plain");if(body.length()>512||!body.length()){server.send(400,"text/plain","JSON requerido (max 512)");return;}
    JsonDocument d;if(deserializeJson(d,body)||!d["city"].is<int>()||!d["temp"].is<float>()||!d["apparent"].is<float>()||!d["humidity"].is<float>()||!d["wind"].is<float>()||!d["code"].is<int>()||!d["day"].is<int>()){server.send(400,"text/plain","Campos invalidos");return;}
    int city=d["city"];if(city<0||city>=W4BUI::cityCount||!W4BUI::receiveWeather(city,d["temp"].as<float>(),d["apparent"].as<float>(),d["humidity"].as<float>(),d["wind"].as<float>(),d["code"].as<int>(),d["day"].as<int>())){server.send(409,"text/plain","Clima push no habilitado, ciudad o valores invalidos");return;}
    server.send(200,"application/json","{\"ok\":true}");
  });
  server.on("/api/w4b-lcd-repair",HTTP_POST,[](){if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}requestWaveshareLcdRepair();server.sendHeader("Location","/system-hardware");server.send(303,"text/plain","Pantalla resincronizada");});
  // No legacy OLED API: GPIO47/48 belongs to the native touchscreen/expander.
  // LED/Button Settings endpoints
  server.on("/api/save-led-button-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    if (server.hasArg("ledpin") && server.hasArg("buttonpin")) {
      int led = server.arg("ledpin").toInt();
      int btn = server.arg("buttonpin").toInt();
      if (led < 0 || led > 48) {
        server.send(400, "text/plain", "LED pin must be 0-48");
        return;
      }
      if (btn < 0 || btn > 48) {
        server.send(400, "text/plain", "Button pin must be 0-48");
        return;
      }
      ledPin = led;
      buttonPin = btn;
      saveSettings();
      addLogMessage("[Settings] LED/Button settings saved: LED=" + String(led) + ", Button=" + String(btn));
      server.send(200, "text/plain", "LED/Button settings saved");
    } else {
      server.send(400, "text/plain", "Missing parameters");
    } });
  server.on("/api/reset-led-button-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    ledPin = LED_PIN;
    buttonPin = BUTTON_PIN;
    saveSettings();
    addLogMessage("[Settings] LED/Button settings reset to default");
    server.send(200, "text/plain", "LED/Button settings reset to default"); });

  // OLED Settings endpoints
  server.on("/api/save-oled-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    if (server.hasArg("oledenabled") && server.hasArg("i2csda") && server.hasArg("i2cscl") && server.hasArg("oledaddr") && server.hasArg("oledwidth") && server.hasArg("oledheight")) {
      bool oledEn = (server.arg("oledenabled") == "1");
      int sda = server.arg("i2csda").toInt();
      int scl = server.arg("i2cscl").toInt();
      // Parse hex address (e.g., "0x3C" or "60")
      String addrStr = server.arg("oledaddr");
      int addr;
      if (addrStr.startsWith("0x") || addrStr.startsWith("0X")) {
        addr = (int)strtol(addrStr.c_str(), NULL, 16);
      } else {
        addr = addrStr.toInt();
      }
      int width = server.arg("oledwidth").toInt();
      int height = server.arg("oledheight").toInt();
      if (sda < 0 || sda > 48) {
        server.send(400, "text/plain", "I2C SDA pin must be 0-48");
        return;
      }
      if (scl < 0 || scl > 48) {
        server.send(400, "text/plain", "I2C SCL pin must be 0-48");
        return;
      }
      if (addr != 0x3C && addr != 0x3D) {
        server.send(400, "text/plain", "OLED I2C address must be 0x3C or 0x3D");
        return;
      }
      if (width < 64 || width > 256) {
        server.send(400, "text/plain", "OLED width must be 64-256");
        return;
      }
      if (height < 32 || height > 128) {
        server.send(400, "text/plain", "OLED height must be 32-128");
        return;
      }
      oledEnabled = oledEn;
      if (server.hasArg("oledsh1106")) oledSh1106 = (server.arg("oledsh1106") == "1");
      i2cSdaPin = sda;
      i2cSclPin = scl;
      oledI2cAddress = addr;
      oledWidth = width;
      oledHeight = height;
      saveSettings();
      addLogMessage("[Settings] OLED settings saved: Enabled=" + String(oledEn) + ", Type=" + (oledSh1106 ? "6 (SH1106)" : "3/4 (SSD1306)") + ", SDA=" + String(sda) + ", SCL=" + String(scl) + ", Addr=0x" + String(addr, HEX) + ", WxH=" + String(width) + "x" + String(height));
      server.send(200, "text/plain", "OLED settings saved");
    } else {
      server.send(400, "text/plain", "Missing parameters");
    } });
  server.on("/api/reset-oled-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    oledEnabled = OLED_ENABLED;
    oledSh1106 = false;
    i2cSdaPin = I2C_SDA_PIN;
    i2cSclPin = I2C_SCL_PIN;
    oledI2cAddress = OLED_I2C_ADDRESS;
    oledWidth = OLED_WIDTH;
    oledHeight = OLED_HEIGHT;
    saveSettings();
    addLogMessage("[Settings] OLED settings reset to default");
    server.send(200, "text/plain", "OLED settings reset to default"); });

  // SD Card API handlers
  setupSDCardHandlers(server);

  // Ethernet Settings (simple version for system settings page)
  server.on("/api/save-eth-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    extern int ethMisoPin;
    extern int ethMosiPin;
    extern int ethSclkPin;
    extern int ethCsPin;
    extern int ethIntPin;
    extern int ethRstPin;
    extern int ethAddr;
    extern int ethConnectTimeout;
    ethEnabled = (server.arg("ethenabled") == "1");
    ethDebug = (server.arg("ethdebug") == "1");
    ethMisoPin = server.arg("ethmiso").toInt();
    ethMosiPin = server.arg("ethmosi").toInt();
    ethSclkPin = server.arg("ethsclk").toInt();
    ethCsPin = server.arg("ethcs").toInt();
    ethIntPin = server.arg("ethint").toInt();
    ethRstPin = server.arg("ethrst").toInt();
    ethAddr = server.arg("ethaddr").toInt();
    ethConnectTimeout = server.arg("ethconntimeout").toInt();
    saveSettings();
    addLogMessage("[Settings] Ethernet settings saved: Enabled=" + String(ethEnabled));
    server.send(200, "text/plain", "Ethernet settings saved"); });
  server.on("/api/reset-eth-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    extern int ethMisoPin;
    extern int ethMosiPin;
    extern int ethSclkPin;
    extern int ethCsPin;
    extern int ethIntPin;
    extern int ethRstPin;
    extern int ethAddr;
    extern int ethConnectTimeout;
    ethEnabled = ETH_ENABLED;
    ethDebug = ETH_DEBUG;
    ethMisoPin = ETH_MISO_PIN;
    ethMosiPin = ETH_MOSI_PIN;
    ethSclkPin = ETH_SCLK_PIN;
    ethCsPin = ETH_CS_PIN;
    ethIntPin = ETH_INT_PIN;
    ethRstPin = ETH_RST_PIN;
    ethAddr = ETH_ADDR;
    ethConnectTimeout = ETH_CONNECT_TIMEOUT;
    saveSettings();
    addLogMessage("[Settings] Ethernet settings reset to default");
    server.send(200, "text/plain", "Ethernet settings reset to default"); });

  // SD Card Settings
  server.on("/api/save-sdcard-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    extern bool sdcardEnabled;
    extern int spiMisoPin;
    extern int spiMosiPin;
    extern int spiSclkPin;
    extern int sdCsPin;
    sdcardEnabled = (server.arg("sdcard_en") == "1");
    spiMisoPin = server.arg("spi_miso").toInt();
    spiMosiPin = server.arg("spi_mosi").toInt();
    spiSclkPin = server.arg("spi_sclk").toInt();
    sdCsPin = server.arg("sd_cs").toInt();
    saveSettings();
    addLogMessage("[Settings] SD Card settings saved: Enabled=" + String(sdcardEnabled));
    server.send(200, "text/plain", "SD Card settings saved"); });
  // Arduino OTA Settings endpoints
  server.on("/api/save-ota-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    if (server.hasArg("enabled") && server.hasArg("password") && server.hasArg("port")) {
      bool otaEnabled = (server.arg("enabled") == "1");
      String otaPassword = server.arg("password");
      int otaPort = server.arg("port").toInt();
      if (otaPort < 1 || otaPort > 65535) {
        server.send(400, "text/plain", "Port must be 1-65535");
        return;
      }
      extern bool arduinoOtaEnabled;
      extern String arduinoOtaPassword;
      extern int arduinoOtaPort;
      arduinoOtaEnabled = otaEnabled;
      arduinoOtaPassword = otaPassword;
      arduinoOtaPort = otaPort;
      saveSettings();
      addLogMessage("[Settings] ArduinoOTA settings saved: Enabled=" + String(otaEnabled) + ", Port=" + String(otaPort));
      server.send(200, "text/plain", "ArduinoOTA settings saved");
    } else {
      server.send(400, "text/plain", "Missing parameters");
    } });
  server.on("/api/reset-ota-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    extern bool arduinoOtaEnabled;
    extern String arduinoOtaPassword;
    extern int arduinoOtaPort;
    arduinoOtaEnabled = ARDUINO_OTA_ENABLED;
    arduinoOtaPassword = ARDUINO_OTA_PASSWORD;
    arduinoOtaPort = ARDUINO_OTA_PORT;
    saveSettings();
    addLogMessage("[Settings] ArduinoOTA settings reset to default");
    server.send(200, "text/plain", "ArduinoOTA settings reset to default"); });
  server.on("/api/reset-sdcard-settings", HTTP_POST, []()
            {
    server.send(403, "text/plain", "Waveshare 4B: fixed hardware or unsupported peripheral"); return;
    extern bool sdcardEnabled;
    extern int spiMisoPin;
    extern int spiMosiPin;
    extern int spiSclkPin;
    extern int sdCsPin;
    sdcardEnabled = SDCARD_ENABLED;
    spiMisoPin = SPI_MISO_PIN;
    spiMosiPin = SPI_MOSI_PIN;
    spiSclkPin = SPI_SCLK_PIN;
    sdCsPin = SD_CS_PIN;
    saveSettings();
    addLogMessage("[Settings] SD Card settings reset to default");
    server.send(200, "text/plain", "SD Card settings reset to default"); });

  // Security Settings endpoints
  W4BAdmin::bind(server, "/api/save-security-settings", [](W4BAdmin::Request &server)
            {
    if (!server.hasArg("webenabled") || !server.hasArg("port") || !server.hasArg("username") || !server.hasArg("password")) {
      server.send(400, "text/plain", "ERROR: Missing parameters");
      return;
    }
    bool authEn = (server.arg("webenabled") == "1");
    int port = server.arg("port").toInt();
    String user = server.arg("username");
    String pass = server.arg("password");
    if (port < 1 || port > 65535) {
      server.send(400, "text/plain", "Web port must be 1-65535");
      return;
    }
    if (user.length() < 1) {
      server.send(400, "text/plain", "Username cannot be empty");
      return;
    }
    if (pass.length() < 1) {
      server.send(400, "text/plain", "Password cannot be empty");
      return;
    }
    extern bool webEnabled;
    extern uint16_t webServerPort;
    extern String webUsername;
    extern String webPassword;
    webEnabled = authEn;
    webServerPort = (uint16_t)port;
    webUsername = user;
    webPassword = pass;
    saveSettings();
    addLogMessage("[Settings] Security settings saved: auth=" + String(authEn ? "on" : "off") + ", port=" + String(port) + ", user=" + user);
    server.send(200, "text/plain", "Security settings saved"); });

  server.on("/api/reset-security-settings", HTTP_POST, []()
            {
    extern bool webEnabled;
    extern uint16_t webServerPort;
    extern String webUsername;
    extern String webPassword;
    webEnabled = WEB_ENABLED;
    webServerPort = WEB_SERVER_PORT;
    webUsername = WEB_USERNAME;
    webPassword = WEB_PASSWORD;
    saveSettings();
    addLogMessage("[Settings] Security settings reset to default");
    server.send(200, "text/plain", "Security settings reset to default"); });

}
