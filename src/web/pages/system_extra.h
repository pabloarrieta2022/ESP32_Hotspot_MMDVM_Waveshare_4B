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
 * system_extra.h - Extra System Tools
 *
 * Provides interface for:
 * - Bootlogos package installer (LittleFS and SD card)
 */

#ifndef WEB_SYSTEM_EXTRA_H
#define WEB_SYSTEM_EXTRA_H

#include <Arduino.h>
#include "src/web/include/html_out.h"
#include "src/web/include/styles.h"
#include "src/web/include/navigation.h"
#include "src/web/include/utils.h"

extern bool sdcardEnabled;

String getSystemExtraPageHTML() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Extras</title>";
  html += getSharedStyles(); html += "</head><body>"; html += getNavigation("system-extra");
  html += "<div class='container'><h1>System extras</h1><p>Legacy bootlogo packs are not compatible with the native 480x480 display.</p></div>";
  html += getFooter(); html += "</body></html>"; return html;
}
#endif
