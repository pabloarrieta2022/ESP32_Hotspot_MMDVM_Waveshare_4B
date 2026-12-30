// Included in LCD task only. History allocated exclusively in PSRAM while a status tab is visible.
const char* liveTr(const char*a,const char*b,const char*c){return W4BAdmin::tr({a,b,c});}
W4BLive::History* liveHistory=nullptr;
uint32_t liveAt=0,liveTry=0,vuAt=0;
bool liveAllocated(){return liveHistory!=nullptr;}
void liveRelease(){if(liveHistory){liveHistory->~History();free(liveHistory);liveHistory=nullptr;}liveAt=liveTry=0;}
void liveSample(uint32_t now){
 if(!liveHistory&&(!liveTry||now-liveTry>=5000)){
  liveTry=now;void*p=heap_caps_malloc(sizeof(W4BLive::History),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(p)liveHistory=new(p) W4BLive::History{};
 }
 if(liveHistory)liveHistory->sample(W4BLive::snapshot(),now,heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024);
}
void levelBar(int x,int y,int w,int h,unsigned rms,unsigned peak){
 // 12 steps covering -48..0 dBFS, RMS bar and peak marker. Only LCD task uses logs.
 auto step=[](unsigned a){if(!a)return 0;float db=20.f*log10f(float(a)/32768.f);return std::max(0,std::min(12,int((db+48.f)/4.f+0.5f)));};
 int n=step(rms),pk=step(peak),seg=w/12;
 for(int i=0;i<12;i++)panel->fillRect(x+i*seg,y,std::max(1,seg-2),h,i<n?(i>=10?RED:i>=8?AMBER:GREEN):LINE);
 if(pk>0)panel->drawFastVLine(x+pk*seg-3,y,h,INK);
}
void worldMeter(){
 auto st=W4BTerminal::status();auto m=W4BTerminal::meter();
 panel->fillRect(200,5,128,38,BG);
 if(!st.enabled){button(200,7,128,34,liveTr("ESTADO","STATUS","STATUS"),false,CARD2,1);return;}
 panel->fillRoundRect(200,7,128,34,6,CARD2);
 label(204,9,120,m.active?(m.tx?"TX MIC":m.limited?"RX LIMIT":"RX AUDIO"):st.monitor?"RX READY":"MON OFF",m.limited?AMBER:m.active?GREEN:MUTED,1,true,true);
 levelBar(207,26,114,8,m.outputRms,m.outputPeak);
}
void terminalMeter(){
 auto st=W4BTerminal::status();auto m=W4BTerminal::meter();char b[40];
 panel->fillRoundRect(12,77,456,57,7,CARD);
 text(20,82,m.tx?"MIC IN":"RX IN",MUTED,1,83);levelBar(106,83,240,10,m.inputRms,m.inputPeak);
 text(20,100,m.tx?"MIC OUT":"SPK OUT",MUTED,1,83);levelBar(106,101,240,10,m.outputRms,m.outputPeak);
 auto db=[&](unsigned v,int y){char d[24];if(!m.active)strcpy(d,"--");else if(v<130)strcpy(d,"<-48 dB");else snprintf(d,sizeof d,"%.0f dB",20.f*log10f(float(v)/32768.f));label(350,y,110,d,CYAN,1,true);};db(m.inputRms,83);db(m.outputRms,101);
 snprintf(b,sizeof b,"%s %u%% %s",m.tx?"MIC":st.agc?"AGC":"MAN",unsigned(m.gainQ8)*100/256,m.limited?"LIMIT":"");text(20,117,b,m.limited?AMBER:MUTED,1,220);label(242,117,208,"RMS / PEAK dBFS",MUTED,1,true);
}
void liveTabs(){
 const char* labels[]={liveTr("ESTADO","STATUS","STATUS"),liveTr("RED","NETWORK","NETZ"),"RADIO","MMDVM"};
 for(int i=0;i<4;i++)button(12+i*115,50,111,33,labels[i],page==Page(LIVE_STATUS+i),CARD2,1);
}
void liveLine(int y,const char*key,const char*value,uint16_t col=INK){
 panel->fillRect(12,y-1,456,22,BG);text(20,y,key,MUTED,1,208);label(228,y,232,value,col,1,false,true);
 panel->drawFastHLine(20,y+20,440,LINE);
}
void liveChart(int y,int h,const char*name,uint32_t W4BLive::Point::*a,uint32_t W4BLive::Point::*b,const char*unit,uint32_t floorMax){
 panel->fillRoundRect(12,y,456,h,9,CARD);text(22,y+8,name,INK,1,310);
 if(!liveHistory||!liveHistory->count){text(22,y+32,liveHistory?liveTr("Midiendo...","Measuring...","Messung..."):liveTr("Sin PSRAM para historial","No PSRAM for history","Kein PSRAM fuer Verlauf"),MUTED,1,433);return;}
 auto&H=*liveHistory;uint32_t top=floorMax;
 for(unsigned i=0;i<H.count;i++){const auto&p=H.get(i);top=std::max(top,p.*a);if(b)top=std::max(top,p.*b);}
 // Dynamic scale from actual samples, no invented values.
 unsigned x0=24,x1=450,yt=y+28,yb=y+h-18;
 char n[36];snprintf(n,sizeof n,"%lu %s",(unsigned long)top,unit);label(348,y+8,108,n,MUTED,1,true);
 for(int j=0;j<3;j++)panel->drawFastHLine(x0,yt+(yb-yt)*j/2,x1-x0,LINE);
 auto plot=[&](uint32_t W4BLive::Point::*v,uint16_t color){
  if(!v)return;int ox=0,oy=0;
  for(unsigned i=0;i<H.count;i++){int x=x1-int((H.count-1-i)*(x1-x0)/(W4BLive::HISTORY-1));int py=yb-int(uint64_t(H.get(i).*v)*(yb-yt)/std::max<uint32_t>(1,top));if(i)panel->drawLine(ox,oy,x,py,color);else panel->drawPixel(x,py,color);ox=x;oy=py;}
 };
 plot(a,CYAN);plot(b,GREEN);text(24,y+h-15,"-60 s",MUTED,1,95);if(b){label(175,y+h-15,70,"RX",CYAN,1,true);label(250,y+h-15,70,"TX",GREEN,1,true);}label(370,y+h-15,82,"0 s",MUTED,1,true);
}
void liveBody(){
 auto c=W4BLive::snapshot();const auto*p=liveHistory&&liveHistory->count?&liveHistory->last:nullptr;uint32_t now=millis();
 char a[96],b[96],v[96];bool sta=WiFi.status()==WL_CONNECTED;
 auto val=[&](uint32_t n){snprintf(v,sizeof v,"%lu",(unsigned long)n);return v;};
 if(page==LIVE_STATUS){
  uint32_t ram=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024,ps=ESP.getFreePsram()/1024;
  snprintf(a,sizeof a,"%lu KiB",(unsigned long)ram);snprintf(b,sizeof b,"%lu KiB",(unsigned long)ps);
  tile(12,89,224,66,liveTr("RAM libre","Free RAM","Freier RAM"),a,ram<18?AMBER:CYAN);tile(244,89,224,66,liveTr("PSRAM libre","Free PSRAM","Freier PSRAM"),b,GREEN);
  snprintf(a,sizeof a,"%lu KiB / %lu KiB",(unsigned long)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024),(unsigned long)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024));
  liveLine(164,liveTr("Minimo / bloque mayor","Minimum / largest block","Minimum / groesster Block"),a);
  snprintf(a,sizeof a,"%s / %s",mmdvmModeName(mmdvmActiveMode),linkedNow()?"LINK OK":"NO LINK");liveLine(188,"Radio",a,linkedNow()?GREEN:AMBER);
  snprintf(a,sizeof a,"%lu h %02lu m / LCD %u MHz",(unsigned long)(now/3600000),(unsigned long)((now/60000)%60),waveshareLcdClockMHz());liveLine(212,"Uptime / LCD",a);
  liveChart(242,88,liveTr("RAM interna libre (KiB)","Free internal RAM (KiB)","Interner RAM frei (KiB)"),&W4BLive::Point::ramKiB,nullptr,"KiB",32);
  liveChart(334,88,"UDP RX / TX (B/s)",&W4BLive::Point::rxB,&W4BLive::Point::txB,"B/s",1);
 }else if(page==LIVE_NETWORK){
  snprintf(a,sizeof a,sta?"%ld dBm / CH %d":"--",(long)(sta?WiFi.RSSI():0),sta?WiFi.channel():0);
  tile(12,89,224,66,"Wi-Fi RSSI",a,sta?GREEN:AMBER);tile(244,89,224,66,"IP",sta?WiFi.localIP().toString().c_str():softAPActive?WiFi.softAPIP().toString().c_str():"--",CYAN);
  liveLine(160,"SSID",sta?WiFi.SSID().c_str():softAPActive?"SoftAP":"--");liveLine(182,"Gateway",sta?WiFi.gatewayIP().toString().c_str():"--");
  snprintf(a,sizeof a,"%lu / %lu",(unsigned long)c.rxPackets,(unsigned long)c.txPackets);liveLine(204,liveTr("UDP RX / TX paquetes","UDP RX / TX packets","UDP RX / TX Pakete"),a);
  if(p)snprintf(a,sizeof a,"%lu / %lu",(unsigned long)p->rxP,(unsigned long)p->txP);else strcpy(a,"-- / --");liveLine(226,"UDP RX / TX pkt/s",a);
  snprintf(a,sizeof a,"%lu / %lu KiB",(unsigned long)c.rxBytes/1024,(unsigned long)c.txBytes/1024);liveLine(248,liveTr("UDP RX / TX total","UDP RX / TX total","UDP RX / TX gesamt"),a);
  liveLine(270,liveTr("Fallos envio local","Local send failures","Lokale Sendefehler"),val(c.txFailures),c.txFailures?AMBER:INK);
  if(p)snprintf(a,sizeof a,"%lu / %lu B/s",(unsigned long)p->rxB,(unsigned long)p->txB);else strcpy(a,"-- / --");liveLine(292,"UDP RX / TX B/s",a,CYAN);
  liveChart(317,105,"UDP RX / TX - payload B/s",&W4BLive::Point::rxB,&W4BLive::Point::txB,"B/s",1);
 }else if(page==LIVE_RADIO){
  panel->fillRect(12,86,456,90,BG);panel->fillRect(12,347,456,29,BG);
  auto call=getDmrCallInfo();auto h=getDmrLastHeard();bool on=call.active&&int32_t(call.displayUntil-now)>0;auto today=getDmrToday();
  snprintf(a,sizeof a,"%s | %s",mmdvmModeName(mmdvmActiveMode),linkedNow()?"LINK OK":"NO LINK");text(18,92,a,linkedNow()?GREEN:AMBER,2,444);
  const String &id=on?(call.callsign.length()?call.callsign:call.id):(h.callsign.length()?h.callsign:h.id);
  text(18,120,id.length()?id.c_str():"--",CYAN,3,444);text(18,153,on?(call.fromNetwork?"RED > RF":"RF > RED"):h.valid?liveTr("Ultima llamada","Last heard","Letzter Ruf"):"--",MUTED,1,440);
  unsigned mode=on?call.mode:h.mode;uint32_t tg=on?call.talkgroup:h.talkgroup;
  if(mode==MMDVM_MODE_DMR&&tg)snprintf(a,sizeof a,"TG %lu / TS %u",(unsigned long)tg,on?call.slot:h.slot);else snprintf(a,sizeof a,"%s",(on?call.dest:h.dest).c_str());liveLine(179,liveTr("Destino","Target","Ziel"),a[0]?a:"--");
  snprintf(a,sizeof a,"%lu s",(unsigned long)(on?(now-call.startMillis)/1000:h.durationSec));liveLine(203,liveTr("Duracion","Duration","Dauer"),a);
  if(h.valid&&h.berX10>=0)snprintf(a,sizeof a,"%.1f%%",h.berX10/10.f);else strcpy(a,"--");liveLine(227,liveTr("BER ultimo","Last BER","Letzter BER"),a,h.berX10>30?AMBER:INK);
  if(h.valid&&h.lossX10>=0)snprintf(a,sizeof a,"%.1f%%",h.lossX10/10.f);else strcpy(a,"--");liveLine(251,liveTr("Perdida ultima red","Last network loss","Letzter Netzverlust"),a,h.lossX10>30?AMBER:INK);
  snprintf(a,sizeof a,"%u / %u",today.calls,today.rfCalls);liveLine(275,liveTr("Llamadas hoy / RF","Calls today / RF","Rufe heute / HF"),a);
  snprintf(a,sizeof a,"%lu min / %lu min",(unsigned long)today.airSec/60,(unsigned long)today.rfAirSec/60);liveLine(299,liveTr("Airtime hoy / RF","Airtime today / RF","Sprechzeit heute / HF"),a);
  W4BRfEntry::formatMHz(dmrRxFreq,a,sizeof a);W4BRfEntry::formatMHz(dmrTxFreq,b,sizeof b);snprintf(v,sizeof v,"%s / %s",a,b);liveLine(323,"RX / TX MHz",v);
  auto m=W4BTerminal::meter();auto st=W4BTerminal::status();snprintf(a,sizeof a,"Vocoder %lu us / drop %lu",(unsigned long)st.codecUs,(unsigned long)st.drops);text(18,350,a,MUTED,1,440);
  panel->fillRoundRect(12,377,456,42,8,CARD);text(20,386,m.tx?"TX MIC":"RX PCM",MUTED,1,105);levelBar(122,391,328,12,m.outputRms,m.outputPeak);
 }else if(page==LIVE_MODEM){
  panel->fillRect(12,86,456,30,BG);
  bool fresh=W4BLive::recentStatus(c,now)&&modemPresent;
  text(18,90,modemPresent?modemFirmwareVersion.c_str():"MMDVM --",modemPresent?CYAN:AMBER,2,444);
  if(fresh)snprintf(a,sizeof a,"%u / 0x%02X / %lu ms",c.modemMode,c.modemModes,(unsigned long)(now-c.statusAt));else strcpy(a,"-- / -- / --");
  liveLine(118,liveTr("Estado / modos / edad","State / modes / age","Status / Modi / Alter"),a,fresh?GREEN:AMBER);
  if(fresh)snprintf(a,sizeof a,"0x%02X %s%s%s%s%s%s",c.modemFlags,c.modemFlags&2?"ADC ":"",c.modemFlags&4?"RX ":"",c.modemFlags&8?"TXOV ":"",c.modemFlags&16?"LOCK ":"",c.modemFlags&32?"DAC ":"",c.modemFlags&0x3e?"":c.modemFlags&1?"TX":"OK");else strcpy(a,"--");liveLine(142,"Flags status / error",a,fresh&&(c.modemFlags&0x3e)?AMBER:INK);
  if(fresh&&c.spaceValid)snprintf(a,sizeof a,"%u frames",c.space);else strcpy(a,"--");liveLine(166,liveTr("Buffer TX libre","Free TX buffer","Freier TX-Puffer"),a);
  snprintf(a,sizeof a,"%lu / %lu",(unsigned long)c.modemRx,(unsigned long)c.modemTx);liveLine(190,"UART RX / TX frames",a);
  snprintf(a,sizeof a,"%lu / %lu",(unsigned long)c.naks,(unsigned long)c.lost);liveLine(214,"NAK / LOST",a,c.naks||c.lost?AMBER:INK);
  snprintf(a,sizeof a,"%lu / %lu",(unsigned long)c.queueDrops,(unsigned long)c.underruns);liveLine(238,liveTr("Cola drop / underrun","Queue drop / underrun","Queue drop / underrun"),a,c.queueDrops||c.underruns?AMBER:INK);
  snprintf(a,sizeof a,"%lu / %lu",(unsigned long)c.statusReplies,(unsigned long)rfTotHits);liveLine(262,"Status replies / TOT",a);
  text(18,289,"UART 115200 | GPIO19 RX / GPIO20 TX",MUTED,1,444);
  liveChart(308,112,"UART RX / TX frames/s",&W4BLive::Point::modemR,&W4BLive::Point::modemT,"f/s",1);
 }
}
void drawLive(){
 const char* titles[]={liveTr("Estado en vivo","Live status","Live-Status"),liveTr("Red digital","Network traffic","Netzverkehr"),liveTr("Datos de radio","Radio details","Funkdaten"),liveTr("Modem MMDVM","MMDVM modem","MMDVM-Modem")};
 header(titles[page-LIVE_STATUS]);back();liveTabs();liveSample(millis());liveBody();liveAt=millis();
}
