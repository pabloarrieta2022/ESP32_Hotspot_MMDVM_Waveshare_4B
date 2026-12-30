// Copyright 2024 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at

//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef LWIP_OPEN_SRC
#define LWIP_OPEN_SRC
#endif
#include <functional>
#include <inttypes.h>
#include "src/system/w4b_arduinoota_protocol.h"
#include "src/system/w4b_ota.h"
#include "src/system/system_logger.h"
#include "NetworkClient.h"
#include "ESPmDNS.h"
#include "HEXBuilder.h"
#include "SHA2Builder.h"
#include "PBKDF2_HMACBuilder.h"
#include "Update.h"

// #define OTA_DEBUG Serial

W4BArduinoOTAClass::W4BArduinoOTAClass(UpdateClass *updater)
  : _updater(updater), _port(0), _initialized(false), _rebootOnSuccess(true), _mdnsEnabled(true), _state(OTA_IDLE), _size(0), _cmd(0), _ota_port(0),
    _ota_timeout(1000), _start_callback(NULL), _end_callback(NULL), _error_callback(NULL), _progress_callback(NULL)
#ifdef UPDATE_SIGN
    ,
    _sign(NULL)
#endif /* UPDATE_SIGN */
{
}

W4BArduinoOTAClass::~W4BArduinoOTAClass() {
  end();
}

W4BArduinoOTAClass &W4BArduinoOTAClass::onStart(THandlerFunction fn) {
  _start_callback = fn;
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::onEnd(THandlerFunction fn) {
  _end_callback = fn;
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::onProgress(THandlerFunction_Progress fn) {
  _progress_callback = fn;
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::onError(THandlerFunction_Error fn) {
  _error_callback = fn;
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setPort(uint16_t port) {
  if (!_initialized && !_port && port) {
    _port = port;
  }
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setHostname(const char *hostname) {
  if (!_initialized && !_hostname.length() && hostname) {
    _hostname = hostname;
  }
  return *this;
}

String W4BArduinoOTAClass::getHostname() {
  return _hostname;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setPassword(const char *password) {
  if (_state == OTA_IDLE && password) {
    // Hash the password with SHA256 for storage (not plain text)
    SHA256Builder pass_hash;
    pass_hash.begin();
    pass_hash.add(password);
    pass_hash.calculate();
    _password.clear();
    _password = pass_hash.toString();
  }
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setPasswordHash(const char *password) {
  if (_state == OTA_IDLE && password) {
    size_t len = strlen(password);
    bool is_hex = HEXBuilder::isHexString(password, len);

    if (!is_hex) {
      log_e("Invalid password hash. Expected hex string (0-9, a-f, A-F).");
      return *this;
    }

    if (len == 32) {
      // Warn if MD5 hash is detected (32 hex characters)
      log_w("MD5 password hash detected. MD5 is deprecated and insecure.");
      log_w("Please use setPassword() with plain text or setPasswordHash() with SHA256 hash (64 chars).");
      log_w("To generate SHA256: echo -n 'yourpassword' | sha256sum");
    } else if (len == 64) {
      log_i("Using SHA256 password hash.");
    } else {
      log_e("Invalid password hash length. Expected 32 (deprecated MD5) or 64 (SHA256) characters.");
      return *this;
    }

    // Store the pre-hashed password directly
    _password.clear();
    _password = password;
  }
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setPartitionLabel(const char *partition_label) {
  if (_state == OTA_IDLE && partition_label) {
    _partition_label.clear();
    _partition_label = partition_label;
  }
  return *this;
}

String W4BArduinoOTAClass::getPartitionLabel() {
  return _partition_label;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setRebootOnSuccess(bool reboot) {
  _rebootOnSuccess = reboot;
  return *this;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setMdnsEnabled(bool enabled) {
  _mdnsEnabled = enabled;
  return *this;
}

#ifdef UPDATE_SIGN
W4BArduinoOTAClass &W4BArduinoOTAClass::setSignature(UpdaterVerifyClass *sign) {
  if (_state == OTA_IDLE && sign) {
    _sign = sign;
    int hashType = sign->getHashType();
    [[maybe_unused]]
    const char *hashName = (hashType == HASH_SHA256)   ? "SHA-256"
                           : (hashType == HASH_SHA384) ? "SHA-384"
                                                       : "SHA-512";
    log_i("Signature verification enabled for ArduinoOTA (hash: %s)", hashName);
  }
  return *this;
}
#endif /* UPDATE_SIGN */

void W4BArduinoOTAClass::begin() {
  if (_initialized) {
    log_w("already initialized");
    return;
  }

  if (!_port) {
    _port = 3232;
  }

  if (!_udp_ota.begin(_port)) {
    log_e("udp bind failed");
    return;
  }

  if (!_hostname.length()) {
    char tmp[20];
    uint8_t mac[6];
    Network.macAddress(mac);
    snprintf(tmp, sizeof(tmp), "esp32-%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    _hostname = tmp;
  }
#ifdef CONFIG_MDNS_MAX_INTERFACES
  if (_mdnsEnabled) {
    MDNS.begin(_hostname.c_str());
    MDNS.enableArduino(_port, (_password.length() > 0));
  }
#endif
  _initialized = true;
  _state = OTA_IDLE;
  log_i("OTA server at: %s.local:%d", _hostname.c_str(), _port);
}

int W4BArduinoOTAClass::parseInt() {
  char data[INT_BUFFER_SIZE];
  uint8_t index = 0;
  char value;
  while (_udp_ota.peek() == ' ') {
    _udp_ota.read();
  }
  while (index < INT_BUFFER_SIZE - 1) {
    value = _udp_ota.peek();
    if (value < '0' || value > '9') {
      data[index++] = '\0';
      return atoi(data);
    }
    data[index++] = _udp_ota.read();
  }
  return 0;
}

String W4BArduinoOTAClass::readStringUntil(char end) {
  String res = "";
  int value;
  while (true) {
    value = _udp_ota.read();
    if (value <= 0 || value == end) {
      return res;
    }
    res += (char)value;
  }
  return res;
}

void W4BArduinoOTAClass::_onRx() {
  if (_state == OTA_IDLE) {
    int cmd = parseInt();
    if (cmd != U_FLASH || _password.length() == 0) {
      _udp_ota.beginPacket(_udp_ota.remoteIP(), _udp_ota.remotePort());
      _udp_ota.print("ERR: solo firmware de aplicacion Waveshare 4B"); _udp_ota.endPacket();
      return;
    }
    _cmd = cmd;
    _ota_port = parseInt();
    _size = parseInt();
    if (_size < 1024 || _size > 0x600000 || _ota_port <= 0 || _ota_port > 65535 || W4BOta::state()!=W4BOta::Idle) return;
    _udp_ota.read();
    _md5 = readStringUntil('\n');
    _md5.trim();
    if (_md5.length() != 32) {  // MD5 produces 32 character hex string for firmware integrity
      log_e("bad md5 length");
      return;
    }

    if (_password.length()) {
      // Generate a random challenge (nonce)
      SHA256Builder nonce_sha256;
      nonce_sha256.begin();
      for(int i=0;i<8;i++) nonce_sha256.add(String(esp_random(),HEX));
      nonce_sha256.calculate();
      _nonce = nonce_sha256.toString();

      _udp_ota.beginPacket(_udp_ota.remoteIP(), _udp_ota.remotePort());
      _udp_ota.printf("AUTH %s", _nonce.c_str());
      _udp_ota.endPacket();
      _auth_ip=_udp_ota.remoteIP(); _auth_port=_udp_ota.remotePort(); _auth_time=millis();
      _state = OTA_WAITAUTH;
      return;
    } else {
      _udp_ota.beginPacket(_udp_ota.remoteIP(), _udp_ota.remotePort());
      _udp_ota.print("OK");
      _udp_ota.endPacket();
      _ota_ip = _udp_ota.remoteIP();
      _state = OTA_RUNUPDATE;
    }
  } else if (_state == OTA_WAITAUTH) {
    if (_udp_ota.remoteIP()!=_auth_ip || millis()-_auth_time>30000) {_state=OTA_IDLE;return;}
    int cmd = parseInt();
    if (cmd != U_AUTH) {
      log_e("%d was expected. got %d instead", U_AUTH, cmd);
      _state = OTA_IDLE;
      return;
    }
    _udp_ota.read();
    String cnonce = readStringUntil(' ');
    String response = readStringUntil('\n');
    if (cnonce.length() != 64 || response.length() != 64) {  // SHA256 produces 64 character hex string
      log_e("auth param fail");
      _state = OTA_IDLE;
      return;
    }

    // Verify the challenge/response using PBKDF2-HMAC-SHA256
    // The client should derive a key using PBKDF2-HMAC-SHA256 with:
    // - password: the OTA password (or its hash if using setPasswordHash)
    // - salt: nonce + cnonce
    // - iterations: 10000 (or configurable)
    // Then hash the challenge with the derived key

    String salt = _nonce + ":" + cnonce;
    SHA256Builder sha256;
    // Use the stored password hash for PBKDF2 derivation
    PBKDF2_HMACBuilder pbkdf2(&sha256, _password, salt, 10000);

    pbkdf2.begin();
    pbkdf2.calculate();
    String derived_key = pbkdf2.toString();

    // Create challenge: derived_key + nonce + cnonce
    String challenge = derived_key + ":" + _nonce + ":" + cnonce;
    SHA256Builder challenge_sha256;
    challenge_sha256.begin();
    challenge_sha256.add(challenge);
    challenge_sha256.calculate();
    String expected_response = challenge_sha256.toString();

    if (expected_response.equals(response)) {
      _udp_ota.beginPacket(_udp_ota.remoteIP(), _udp_ota.remotePort());
      _udp_ota.print("OK");
      _udp_ota.endPacket();
      _ota_ip = _udp_ota.remoteIP();
      _state = OTA_RUNUPDATE;
    } else {
      _udp_ota.beginPacket(_udp_ota.remoteIP(), _udp_ota.remotePort());
      _udp_ota.print("Authentication Failed");
      log_w("Authentication Failed");
      _udp_ota.endPacket();
      if (_error_callback) {
        _error_callback(OTA_AUTH_ERROR);
      }
      _state = OTA_IDLE;
    }
  }
}

// Guarded transfer: original espota wire protocol, shared native IDF OTA validation.
// No Update.end() path (it would select the boot partition prematurely).
void W4BArduinoOTAClass::_runUpdate() {
  String error;
  NetworkClient client;
  if (!client.connect(_ota_ip, _ota_port, 5000)) {
    _state=OTA_IDLE;if(_error_callback)_error_callback(OTA_CONNECT_ERROR);return;
  }
  if(_cmd!=U_FLASH||!W4BOta::begin(W4BOta::Arduino,_size,error)){
    client.print("ERR: "+error);client.stop();_state=OTA_IDLE;
    if(_error_callback)_error_callback(OTA_BEGIN_ERROR);return;
  }
  if(_start_callback)_start_callback();
  if(_progress_callback)_progress_callback(0,_size);
  MD5Builder md5;md5.begin();
  uint8_t buf[1460];size_t total=0;uint32_t last=millis();bool ok=true;
  while(total<(size_t)_size){
    int avail=client.available();
    if(avail>0){
      size_t cnt=std::min((size_t)avail,std::min(sizeof(buf),(size_t)_size-total));
      int n=client.read(buf,cnt);
      if(n>0){
        if(!W4BOta::write(W4BOta::Arduino,buf,n,error)){ok=false;break;}
        md5.add(buf,n);total+=n;last=millis();
        // espota acknowledges each chunk before reading/sending the next.
        if(!client.printf("%d",n)){error="Conexion perdida";ok=false;break;}
        if(_progress_callback)_progress_callback(total,_size);
      }
    } else if(!client.connected()||millis()-last>15000){error="Transferencia interrumpida";ok=false;break;}
    else delay(1);
  }
  if(ok){
    md5.calculate();
    if(!md5.toString().equalsIgnoreCase(_md5)){error="MD5 incorrecto";ok=false;}
  }
  if(ok)ok=W4BOta::finish(W4BOta::Arduino,error);
  if(ok)ok=W4BOta::activate(W4BOta::Arduino,error);
  if(ok){
    client.print("OK");client.stop();if(_end_callback)_end_callback();delay(300);ESP.restart();
  }else{
    W4BOta::cancel(W4BOta::Arduino);client.print("ERR: "+error);client.stop();
    addLogMessage("[W4B ArduinoOTA] "+error);if(_error_callback)_error_callback(OTA_END_ERROR);
  }
  _state=OTA_IDLE;
}

void W4BArduinoOTAClass::end() {
  _initialized = false;
  _udp_ota.stop();
#ifdef CONFIG_MDNS_MAX_INTERFACES
  if (_mdnsEnabled) {
    MDNS.end();
  }
#endif
  _state = OTA_IDLE;
  log_i("OTA server stopped.");
}

void W4BArduinoOTAClass::handle() {
  if (!_initialized) {
    return;
  }
  if(_state==OTA_WAITAUTH && millis()-_auth_time>30000)_state=OTA_IDLE;
  if (_state == OTA_RUNUPDATE) {
    _runUpdate();
    _state = OTA_IDLE;
  }
  if (_udp_ota.parsePacket()) {
    _onRx();
  }
  _udp_ota.clear();  // always clear, even zero length packets must be cleared.
}

int W4BArduinoOTAClass::getCommand() {
  return _cmd;
}

void W4BArduinoOTAClass::setTimeout(int timeoutInMillis) {
  _ota_timeout = timeoutInMillis;
}

W4BArduinoOTAClass &W4BArduinoOTAClass::setUpdaterInstance(UpdateClass *updater) {
  _updater = updater;
  return *this;
}

#if !defined(NO_GLOBAL_INSTANCES) && !defined(NO_GLOBAL_ARDUINOOTA)
W4BArduinoOTAClass W4BArduinoOTA;
#endif
