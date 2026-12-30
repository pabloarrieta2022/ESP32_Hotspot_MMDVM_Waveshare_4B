#include "src/display/w4b_terminal.h"
#include "src/mmdvm/mmdvm_ysf.h"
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
 * Hardware Settings Page
 * GPIO pin and hardware peripheral settings (LED, OLED, SD Card).
 */

#ifndef WEB_SYSTEM_HARDWARE_H
#define WEB_SYSTEM_HARDWARE_H

#include <Arduino.h>
#include "src/web/include/html_out.h"
#include "src/web/include/styles.h"
#include "src/web/include/navigation.h"
#include "src/web/include/utils.h"
#include "src/web/include/w4b_page_layout.h"
#include "src/display/waveshare_display.h"
#include "src/boards/board.h"
#include "src/display/w4b_ui_settings.h"
#include "src/services/w4b_messages.h"
#include "src/display/w4b_profiles.h"
#include <esp_heap_caps.h>

// --- MMDVM modem pins in use (Modem Settings, NVS; defaults from the board profile) ---
extern int mmdvmRxPin;
extern int mmdvmTxPin;
extern int mmdvmBootPin;
extern int mmdvmResetPin;
extern int mmdvmWakeupPin;

// --- LED/Button ---
extern int buttonPin;
extern int ledPin;

// --- OLED ---
extern int i2cSclPin;
extern int i2cSdaPin;
extern int oledHeight;
extern int oledI2cAddress;
extern bool oledEnabled;
extern int oledWidth;
extern bool oledSh1106;

// --- SD Card ---
extern bool sdcardEnabled;
extern int sdCsPin;
extern int spiMisoPin;
extern int spiMosiPin;
extern int spiSclkPin;

String getSystemHardwarePageHTML()
{
  HtmlOut html; w4bPageBegin(html,"Servicios y hardware 4B","system-hardware");
  using namespace W4BUI;auto s=settings();
  html += "<div class='container w4b-page'><h1>Servicios y hardware 4B</h1><div class='w4b-links'><a class='btn btn-primary' href='/w4b-desktop'>Pantalla y escritorio</a><a class='btn btn-secondary' href='/w4b-desktop#mundo'>Mundo / Atlas Solar</a><a class='btn btn-secondary' href='/w4b-messages'>Mensajería</a></div><div class='admin-grid'><div class='card'><h3>Módulos opcionales</h3><p>Los graficos ON quedan en reposo cuando su pantalla no esta visible. El clima actualiza cache en segundo plano. El perfil basico de Wi-Fi, radio, pantalla y recuperacion permanece siempre activo.</p><p>Si falta memoria, un modulo permanece en espera. No se ejecutan programas externos.</p>";
  for(unsigned i=0;i<COUNT_MODULES;i++){
    bool on=enabled(Module(i),s);
    html += "<form method='POST' action='/api/w4b-ui' class='metric'><input type='hidden' name='action' value='toggle'><input type='hidden' name='module' value='"+String(i)+"'><input type='hidden' name='enabled' value='"+String(on?0:1)+"'><span style='flex:1'><b>"+String(moduleNames[i])+"</b><br>"+String(stateName(state(Module(i))))+"</span><button type='submit' class='btn "+String(on?"btn-danger":"btn-success")+"'>"+String(on?"Desactivar":"Activar")+"</button></form>";
  }
  html += "<p><b>Mensajeria</b> · "+String(W4BMsg::config().enabled?"Activa":"OFF")+" · <a href='/w4b-messages'>Configurar / abrir consola</a></p>";
  html += "<form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='off'><button class='btn btn-danger w4b-save'>Desactivar todos los opcionales</button></form><p>Clima depende de reloj; IMU y luz solar dependen de globo. Actualizar la pagina para consultar estados.</p></div>";
  #ifdef BOARD_WAVESHARE_4B
  {auto r=W4BTerminal::status();html+="<div class='card'><h3>Radio Terminal</h3><p>Vocoder nativo: "+String(r.ready?"listo":r.enabled?"en espera":"desactivado")+" · RX "+String(r.played)+" · Mic "+String(r.captured)+"</p><p>PTT: "+String(W4BTerminal::errorText(r.error))+" · RAM "+String(r.txHeap/1024)+" KiB · Bloque "+String(r.txLargest/1024)+" KiB · Pila "+String(r.txStack)+" B</p><form method='POST' action='/api/w4b-terminal-config'>";
  const char*names[]={"enabled","monitor","tx","agc"};const char*labels[]={"Servicio habilitado","Monitor de voz","Autorizar PTT local","AGC de recepcion (limitador siempre activo)"};const bool on[]={r.enabled,r.monitor,r.txAllowed,r.agc};html+="<input type='hidden' name='agcPresent' value='1'>";
  for(int i=0;i<4;i++)html+="<div class='metric'><label>"+String(labels[i])+"</label><label class='switch'><input type='checkbox' name='"+names[i]+"' value='1' "+(on[i]?"checked":"")+"><span class='slider'></span></label></div>";
  html+="<p><a href='/w4b-live'>Vumetros y telemetria en tiempo real</a></p><p>PTT solo desde LCD. YSF VW/DN, M17, DMR TS2 (seleccionar TG), NXDN (ID propio), P25 y D-STAR. En Cross Mode: monitor RX. TX experimental, probar en un reflector privado.</p><label>Ganancia microfono (0-100%)</label><input name='gain' type='range' min='0' max='100' value='"+String(r.gain)+"' oninput='this.nextElementSibling.value=this.value'><output>"+String(r.gain)+"</output><label>YSF VW (desmarcado = DN) <input type='checkbox' name='wide' value='1' "+String(r.wide?"checked":"")+"></label><p>Tiempo de vocoder: "+String(r.codecUs)+" us; error: "+String(r.error)+"; descartes: "+String(r.drops)+"</p>";
  auto io=W4BTerminal::interop();auto d=ysfLocalStats();
  html+="<h4>Interoperabilidad YSF / Audio TX</h4><input type='hidden' name='interopPresent' value='1'><label>Formato anterior (Legacy) <input type='checkbox' name='legacy' value='1' "+String(io.legacy?"checked":"")+"></label><p>DIRECT es el formato de origen local recomendado; Legacy conserva el anterior para pruebas A/B.</p><label>DG-ID (00 a 99)</label><input name='dgid' type='number' min='0' max='99' value='"+String(io.dgid)+"' required><label>Microfono</label><select name='mic'>";
  for(int i=0;i<3;i++)html+="<option value='"+String(i)+"' "+String(io.mic==i?"selected":"")+">"+String(i==0?"Auto":i==1?"ADC1":"ADC2")+"</option>";
  html+="</select><label>AGC TX <input type='checkbox' name='txAgc' value='1' "+String(io.txAgc?"checked":"")+"></label><p>Limitador TX siempre activo. El monitor RX sigue activo fuera de la pantalla si esta habilitado.</p><button class='btn btn-success'>Guardar Terminal</button></form>";
  html+="<h4>Ultima sesion YSF local</h4><p>Reflector "+String(d.reflector)+" / "+String(d.wide?"VW":"DN")+" / "+String(d.legacy?"LEGACY":"DIRECT")+" / DG-ID "+String(d.dgid)+"</p><p>UDP OK "+String(d.sent)+" / "+String(d.attempts)+"; fallos "+String(d.failed)+"; voz "+String(d.voice)+"; relleno "+String(d.padded)+"; invalidos "+String(d.invalid)+"; jitter max "+String(d.lateMax)+" ms. Fin "+String(d.reason)+" (1 normal, 2 abortado, 3 sin voz, 4 UDP).</p><p>WIRES-X: sin confirmacion remota. Consulte el reflector o una estacion receptora.</p></div>";}
  #endif
  html += "<div class='card'><h3>Ajustes de modulos</h3><form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='options'>";
  auto check=[&](const char*name,const char*label,bool on){html+="<div class='metric'><label class='metric-label' for='hw-"+String(name)+"'>"+label+"</label><label class='switch'><input type='checkbox' id='hw-"+String(name)+"' name='"+name+"' "+String(on?"checked":"")+"><span class='slider'></span></label></div>";};
  html += "<p><a href='/w4b-desktop'>Estilos y movimiento del mundo</a></p>";check("voice","Mensajes de voz (en vez de tonos)",s.voice);check("invertX","Invertir IMU X",s.invertX);check("invertY","Invertir IMU Y",s.invertY);
  html += "<p>Ciudad: <select name='city'>";
  for(unsigned i=0;i<cityCount;i++)html+="<option value='"+String(i)+"' "+String(s.city==i?"selected":"")+">"+cities[i].name+"</option>";
  html+="</select></p><p>Volumen: <input type='range' min='0' max='100' step='1' name='volume' value='"+String(s.volume)+"' oninput='this.nextElementSibling.textContent=this.value+\" %\"'><output>"+String(s.volume)+" %</output></p><p>Reposo: <select name='delay'>";
  for(int i=0;i<IDLE_COUNT;i++)html+="<option value='"+String(i)+"' "+String(s.delayIndex==i?"selected":"")+">"+String(idleSeconds[i]/60)+" min</option>";
  html+="</select></p><button class='btn btn-success w4b-save'>Guardar ajustes</button></form><form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='calibrate'><button class='btn btn-primary w4b-save'>Calibrar IMU</button></form></div>";
  html+="<div class='card'><h3>Escritorio avanzado</h3><form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='advanced'>";
  check("region","Zoom provincial Argentina",s.region);check("chime","Aviso al recibir llamada (requiere Audio)",s.chime);check("screenOff","Apagar un minuto despues del salvapantallas",s.screenOff);check("key3","Habilitar KEY3 EXIO4 (entrada experimental)",s.key3);check("weatherPush","Clima recibido por HTTP/MQTT",s.weatherPush);check("telemetry","Publicar actividad MQTT (requiere servicio MQTT)",s.telemetry);
  html+="<p>Orientacion: <select name='rotation'>";for(int i=0;i<4;i++)html+="<option value='"+String(i)+"' "+String(s.rotation==i?"selected":"")+">"+String(i*90)+" grados</option>";
  html+="</select></p><button class='btn btn-success w4b-save'>Guardar avanzado</button></form><p>Clima LAN: POST JSON autenticado a /api/w4b-weather. Ciudad actualmente "+String(s.city)+" ("+cities[s.city].name+").</p></div>";
  html+="<div class='card'><h3>Perfiles de operacion</h3><p>Capturar configuracion actual; cargar exige confirmar reinicio cuando la radio este libre. Conserva Wi-Fi/hardware.</p>";
  for(int i=0;i<PROFILE_COUNT;i++){char n[40];uint8_t mode;bool ex=profileLabel(i,n,sizeof(n),&mode);String safe=String(n);safe.replace("&","&amp;");safe.replace("<","&lt;");safe.replace(">","&gt;");safe.replace("'","&#39;");safe.replace("\"","&quot;");
    html+="<p><b>"+safe+"</b></p><form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='profile-save'><input type='hidden' name='slot' value='"+String(i)+"'><input name='name' maxlength='24' value='"+safe+"'><button class='btn btn-success'>Guardar actual</button></form>";
    if(ex)html+="<form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='profile-load'><input type='hidden' name='slot' value='"+String(i)+"'><label>Escriba SI: <input name='confirm' maxlength='2'></label><button class='btn btn-warning'>Cargar y reiniciar</button></form>";
  }html+="</div>";
  char relay[32];weatherRelay(relay,sizeof(relay));html+="<div class='card' id='clima-relay'><h3>Clima: origen de datos</h3><p>Vacio: HTTPS directo Open-Meteo. Alternativa de bajo consumo: relay de clima en una IP privada de la LAN (ejemplo 192.168.1.30:8088). No usar fuera de una LAN de confianza.</p><form method='POST' action='/api/w4b-ui'><input type='hidden' name='action' value='relay'><input name='relay' maxlength='31' value='"+String(relay)+"'><button class='btn btn-success w4b-save'>Guardar origen</button></form></div>";
  html += "<div class='card'><h3>Memoria y hardware fijo</h3><p>RAM interna: "+String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" KiB; minimo: "+String(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" KiB; mayor bloque: "+String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" KiB; PSRAM libre: "+String(ESP.getFreePsram()/1024)+" KiB.</p>";
  html+="<p>RGB 480 x 480, un framebuffer 450 KiB PSRAM. GPIO4 retroiluminacion activa LOW. MMDVM RX 19 / TX 20. LCD "+String(waveshareLcdClockMHz())+" MHz.</p><p>Red Wi-Fi y Factory Reset disponibles en Sistema de pantalla; hardware fijo.</p><form method='POST' action='/api/w4b-lcd-repair'><button class='btn btn-primary w4b-save'>Reparar LCD</button></form>";
  html += "</div></div></div>"; w4bPageEnd(html); return html;
}
#endif
