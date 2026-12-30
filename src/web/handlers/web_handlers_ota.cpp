#include "src/display/w4b_touch_admin.h"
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
 * web_handlers_ota.cpp - OTA Firmware Update & Modem Flashing Routes
 *
 * Extracted from system_webserver.cpp to keep that file manageable.
 * All routes registered here use the global `server` object (extern WebServer server).
 */

#include <esp_ota_ops.h>
#include "src/system/w4b_ota.h"
#include "src/web/handlers/web_handlers_ota.h"
#include "src/system/system_webserver.h"   // extern WebServer server
#include "src/system/system_logger.h"      // addLogMessage()
#include "src/system/system_oled.h"        // displayRebootMessage(), oledTaskHandle
#include "src/system/system_firmware.h"    // handleSwitchPartition(), modemFirmwareVersion
#include "src/system/modem_flasher.h"     // modem flash functions and state globals
#include "src/system/fw_board_check.h"
#include "src/system/system_fwupdate.h"   // fwDownloadAndStage()
#include "include/config.h"            // OTA URLs, MMDVM_RX_PIN, OTA_TIMEOUT …
#include <HTTPClient.h>
#include <Update.h>
#include "src/system/system_heapdebug.h"

// Runtime MMDVM pin/baud variables (defined in esp32-rtos-mmdvm.ino)
extern int mmdvmRxPin;
extern int mmdvmTxPin;
extern int mmdvmBootPin;
extern int mmdvmResetPin;
extern int mmdvmWakeupPin;
extern int mmdvmBaudrate;
extern bool mmdvmDebug;
extern void saveSettings();

// ESP32 firmware update progress (defined in modem_flasher.cpp)
extern volatile bool espFirmwareUpdateActive;
extern volatile int espFirmwareUpdateProgress;
extern volatile unsigned long espFirmwareBytesTotal;
extern volatile unsigned long espFirmwareBytesWritten;
extern volatile bool espFirmwareReadyToFlash;

// OLED display flag: show "Firmware Ready" overlay (defined in system_oled.cpp)
extern volatile bool firmwareReadyMessageActive;

// Reason why the last uploaded file was refused (wrong board), empty = OK
static String uploadBoardProblem;

void registerOtaRoutes()
{
  // All application changes are authorized here (even when general web auth is disabled).
  server.on("/download-update",HTTP_POST,[](){server.send(403,"text/plain","No hay repositorio OTA exclusivo configurado. Suba firmware.bin local.");});
  server.on("/switch-partition",HTTP_POST,[](){server.send(403,"text/plain","Cambio manual de particion bloqueado.");});
  server.on("/api/w4b-rollback",HTTP_POST,[](){
   if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}
   if(server.arg("confirm")!="SI"){server.send(400,"text/plain","Escriba SI");return;}
   String e;if(!W4BOta::selectPrevious(e)){server.send(409,"text/plain",e);return;}server.send(200,"text/plain","Particion anterior validada. Reiniciando");delay(1000);ESP.restart();
  });
  server.on("/upload-firmware",HTTP_POST,[](){
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion como administrador");return;}
    if(uploadBoardProblem.length()||W4BOta::state()!=W4BOta::StagedWeb){
      server.send(400,"text/plain",uploadBoardProblem.length()?uploadBoardProblem:"Archivo no validado");return;
    }
    server.send(200,"text/plain","Firmware Waveshare 4B validado. Confirme reinicio para activarlo.");
  },[](){
    // The Arduino WebServer parses multipart bodies before global middleware.
    static bool accepted=false;
    HTTPUpload &u=server.upload();
    if(u.status==UPLOAD_FILE_START){
      if(accepted){W4BOta::cancel(W4BOta::Web);accepted=false;uploadBoardProblem="Un solo archivo por carga";return;}
      uploadBoardProblem="";
      if(!w4bFirmwareAuthorized(server)){uploadBoardProblem="Inicie sesion";return;}
      if(W4BOta::state()!=W4BOta::Idle){uploadBoardProblem="Cancele la actualizacion anterior";return;}
      String size=server.arg("size");size_t n=0;
      if(!size.length()||size.length()>7){uploadBoardProblem="Falta tamano valido";return;}
      for(unsigned i=0;i<size.length();i++){if(!isdigit(size[i])){uploadBoardProblem="Tamano invalido";return;}n=n*10+(size[i]-'0');}
      accepted=W4BOta::begin(W4BOta::Web,n,uploadBoardProblem,server.arg("psram")=="1");
    }else if(u.status==UPLOAD_FILE_WRITE&&accepted){
      if(!W4BOta::write(W4BOta::Web,u.buf,u.currentSize,uploadBoardProblem))accepted=false;
    }else if(u.status==UPLOAD_FILE_END&&accepted){
      W4BOta::finish(W4BOta::Web,uploadBoardProblem);accepted=false;
    }else if(u.status==UPLOAD_FILE_ABORTED&&accepted){
      W4BOta::cancel(W4BOta::Web);accepted=false;uploadBoardProblem="Carga interrumpida";
    }
  });
  server.on("/flash-firmware",HTTP_POST,[](){
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}
    String error;if(!W4BOta::activate(W4BOta::Web,error)){server.send(409,"text/plain",error);return;}
    server.send(200,"text/plain","Firmware validado. Reiniciando...");delay(1800);ESP.restart();
  });
  server.on("/cancel-flash",HTTP_POST,[](){
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}
    if(W4BOta::state()!=W4BOta::Idle&&!W4BOta::cancel(W4BOta::Web)){server.send(409,"text/plain","Otra actualizacion activa");return;}
    uploadBoardProblem="";server.send(200,"text/plain","Actualizacion cancelada; arranque sin cambios");
  });
  server.on("/api/w4b-ota-confirm",HTTP_POST,[](){
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}
    String error;if(!W4BOta::confirmRunning(error)){server.send(409,"text/plain",error);return;}
    server.send(200,"text/plain","Arranque confirmado. OTA habilitada.");
  });
  server.on("/api/w4b-ota-status",HTTP_GET,[](){
    if(!w4bFirmwareAuthorized(server)){server.send(401,"text/plain","Inicie sesion");return;}
    auto p=W4BOta::progress();auto b=W4BOta::bootStatus();
    server.send(200,"application/json",String("{\"state\":")+String(W4BOta::state())+",\"progress\":"+String(espFirmwareUpdateProgress)+",\"phase\":"+String(p.phase)+",\"received\":"+String(p.received)+",\"written\":"+String(p.written)+",\"total\":"+String(p.total)+",\"cache\":"+String(p.cache)+",\"lcdParkRequested\":"+(p.park?"true":"false")+",\"running\":\""+String(b.running)+"\",\"boot\":\""+String(b.boot)+"\",\"bootState\":\""+String(b.imageState)+"\",\"bootAllowed\":"+(b.allowed?"true":"false")+",\"bootCanConfirm\":"+(b.canConfirm?"true":"false")+",\"bootRemaining\":"+String(b.remaining)+",\"bootError\":\""+String(esp_err_to_name(b.lastError))+"\"}");
  });
  server.on("/api/w4b-native-ota",HTTP_POST,[](){server.send(403,"text/plain","ArduinoOTA deshabilitado en Modular. Use OTA web.");});

  // ---------------------------------------------------------------------------
  // Modem settings (serial pins / baud rate)
  // ---------------------------------------------------------------------------

  server.on("/api/reset-modem-settings", HTTP_POST, []()
            {
    mmdvmRxPin    = MMDVM_RX_PIN;
    mmdvmTxPin    = MMDVM_TX_PIN;
    mmdvmBootPin  = MMDVM_BOOT_PIN;
    mmdvmResetPin = MMDVM_RESET_PIN;
    mmdvmWakeupPin = MMDVM_WAKEUP_PIN;   // board default (ETH-Elite: 13, T-Display: none)
    mmdvmBaudrate  = MMDVM_SERIAL_BAUD;
    mmdvmDebug     = MMDVM_DEBUG;
    saveSettings();
    server.send(200, "text/plain", "SUCCESS: Modem settings reset to defaults"); });

  W4BAdmin::bind(server, "/api/save-modem-settings", [](W4BAdmin::Request &server)
            {
    if (!server.hasArg("rxpin") || !server.hasArg("txpin") || !server.hasArg("bootpin") ||
        !server.hasArg("resetpin") || !server.hasArg("wakeuppin") || !server.hasArg("baudrate")) {
      server.send(400, "text/plain", "ERROR: Missing one or more parameters");
      return;
    }
    if (server.hasArg("debug")) mmdvmDebug = server.arg("debug") == "1";
    saveSettings();
    server.send(200, "text/plain", "SUCCESS: Modem settings saved"); });

  server.on("/get-modem-version", HTTP_GET, []()
            {
    String version = modemFirmwareVersion;
    if (version == "Unknown" || version.length() == 0) {
      version = "Not detected";
    }
    server.send(200, "text/plain", version); });

  // ---------------------------------------------------------------------------
  // Modem flashing — URL-based (stream from HTTP directly to STM32)
  // ---------------------------------------------------------------------------

  server.on("/flash-modem-status", HTTP_GET, []()
            {
    String json = "{";
    json += "\"inProgress\":" + String(modemFlashInProgress ? "true" : "false") + ",";
    json += "\"progress\":" + String(modemFlashProgress) + ",";
    json += "\"status\":\"" + modemFlashStatus + "\"";
    json += "}";
    server.send(200, "application/json", json); });

  server.on("/flash-modem-url", HTTP_POST, []() {
    server.send(403, "text/plain", "BOOT0/RESET not connected. External programmer only.");
  });
  server.on("/flash-modem-upload", HTTP_POST, []() {
    server.send(403, "text/plain", "BOOT0/RESET not connected. External programmer only.");
  });
}
