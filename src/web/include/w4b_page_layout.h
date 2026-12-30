#pragma once
#include "src/web/include/html_out.h"
#include "src/web/include/styles.h"
#include "src/web/include/navigation.h"
#include "src/web/include/utils.h"
#include "src/web/pages/w4b_desktop_page.h"
#include "src/web/pages/w4b_messages_page.h"
#ifdef BOARD_WAVESHARE_4B
#include "src/web/pages/w4b_live_page.h"
#include "src/web/pages/w4b_power_page.h"
#endif

// Only layout constraints specific to the Waveshare cards. The actual colors,
// typography, controls, navigation, footer and modal are the original ones.
static const char W4B_LAYOUT[] PROGMEM=R"W4B(<style>
.w4b-page .admin-grid{grid-template-columns:repeat(auto-fit,minmax(min(300px,100%),1fr));align-items:start}
.w4b-page .card{min-width:0;overflow-wrap:anywhere;scroll-margin-top:75px}
.w4b-page .metric{gap:8px;flex-wrap:wrap}
.w4b-page .metric select,.w4b-page .metric input:not([type=checkbox]){max-width:100%;width:auto;min-width:0;box-sizing:border-box}
.w4b-page .metric select{max-width:58%}
.w4b-page .switch{flex-shrink:0}
.w4b-page .w4b-links{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:10px 0}
.w4b-page .w4b-metrics{display:flex;flex-wrap:wrap;gap:12px}
.w4b-page .w4b-metrics span{padding:5px 10px;border:1px solid var(--border-color);border-radius:4px}
.w4b-page .w4b-overview{margin-top:15px}
.w4b-page .w4b-status{min-height:1.3em;font-weight:bold;color:var(--text-color)}
.w4b-page .w4b-note{font-size:.85em;color:var(--text-muted)}
.w4b-page .w4b-module{border-top:1px solid var(--border-color);padding:6px 0}
.w4b-page .w4b-module p{margin:5px 0}
.w4b-page .w4b-module .btn{padding:7px 9px;font-size:13px}
.w4b-page .w4b-save{margin-top:12px;width:100%}
.w4b-page .w4b-message-body{width:100%;box-sizing:border-box;resize:vertical}
.w4b-page .w4b-history article{padding:10px 0;border-bottom:1px solid var(--border-color)}
.w4b-page .w4b-history article p{white-space:pre-wrap;overflow-wrap:anywhere;margin:6px 0}
.w4b-page pre{white-space:pre-wrap;overflow-wrap:anywhere}
@media(max-width:600px){
.w4b-page.container{margin:15px 6px;padding:12px}
.w4b-native .navbar{padding:0 6px;gap:3px}.w4b-native .nav-item{margin-right:2px}
.w4b-native .nav-link{padding:9px 7px;font-size:13px}
.w4b-native .theme-toggle{padding:7px;font-size:1em;margin-left:0}
.w4b-native .dropdown-menu{left:auto;right:-55px;max-height:76vh;overflow:auto}
.w4b-page .metric select{max-width:65%}
}
</style>)W4B";

// The existing sendPage()/HtmlOut mechanism sends chunks; append the large
// flash-resident markup in slices, not as one large temporary String.
static void w4bChunk(HtmlOut& html,const char* p,size_t n){
  while(n){const size_t k=n>2048?2048:n;html.append(p,k);p+=k;n-=k;}
}
static void w4bChunk(HtmlOut& html,const String& s){w4bChunk(html,s.c_str(),s.length());}
static void w4bPageBegin(HtmlOut& html,const char* title,const char* current){
  html += "<!DOCTYPE html><html lang='es'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>";
  html += title;html += "</title>";
  w4bChunk(html,getSharedStyles());
  w4bChunk(html,W4B_LAYOUT,sizeof(W4B_LAYOUT)-1);
  html += "</head><body class='w4b-native'>";
  w4bChunk(html,getNavigation(current,"",false));
}
static void w4bPageEnd(HtmlOut& html){html += getFooter();html += "</body></html>";}
String getW4BDesktopPageHTML(){
  HtmlOut html;w4bPageBegin(html,"Pantalla y escritorio 4B","w4b-desktop");
  w4bChunk(html,W4B_DESKTOP_PAGE,sizeof(W4B_DESKTOP_PAGE)-1);w4bPageEnd(html);return html;
}
String getW4BMessagesPageHTML(){
  HtmlOut html;w4bPageBegin(html,"Consola de mensajeria","w4b-messages");
  w4bChunk(html,W4B_MESSAGES_PAGE,sizeof(W4B_MESSAGES_PAGE)-1);w4bPageEnd(html);return html;
}

#ifdef BOARD_WAVESHARE_4B
String getW4BPowerPageHTML(){
 HtmlOut html;w4bPageBegin(html,"Bateria y alimentacion","system-admin");
 w4bChunk(html,W4B_POWER_PAGE,sizeof(W4B_POWER_PAGE)-1);w4bPageEnd(html);return html;
}
String getW4BLivePageHTML(){
 HtmlOut html;w4bPageBegin(html,"Estado en tiempo real","w4b-live");
 w4bChunk(html,W4B_LIVE_PAGE,sizeof(W4B_LIVE_PAGE)-1);w4bPageEnd(html);return html;
}
#endif
