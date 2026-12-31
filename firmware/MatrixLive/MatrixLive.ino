#include "ESP32-HUB75-MatrixPanel-I2S-DMA.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>

#include "LiveControls.h"
#include "LiveCelebration.h"
#include "LiveTests.h"
void startSetup() {
  if(apActive) return;
  WiFi.mode(WIFI_AP_STA); WiFi.softAP(apName.c_str(),pairKey.c_str()); apActive=true;
  Serial.printf("SETUP WIFI: %s\nSETUP PASSWORD / PAIR KEY: %s\nOpen http://192.168.4.1 on that Wi-Fi\n",apName.c_str(),pairKey.c_str());
}
bool setupRequest() { return apActive && server.client().localIP()==WiFi.softAPIP(); }
void setupRoutes() {
  const char* headers[]={"X-Matrix-Key"}; server.collectHeaders(headers,1);
  server.on("/api/state",HTTP_GET,[]{if(authorized()) server.send(200,"application/json",stateJson());});
  server.on("/api/settings",HTTP_POST,applySettings);
  server.on("/api/demo/score", HTTP_POST, [] {
    if (!authorized()) return;
    opponentScore = false;
    int effect = 0;
    if (server.hasArg("effect") && !numberArg("effect", 0, SCORE_EFFECT_COUNT - 1, effect)) {
      server.send(400, "application/json", "{\"error\":\"Unknown score effect\"}");
      return;
    }
    if (!startCelebration("DEMO", 6, 0x4276FF, effect)) {
      server.send(409, "application/json", "{\"error\":\"Turn the display on, or wait for the current celebration\"}");
      return;
    }
    opponentScore = server.arg("opponent") == "1";
    if (opponentScore) {
      celebrationTeam = "DAL";
      opponentEffect = effect;
    }
    server.send(200, "application/json", String("{\"demo\":true,\"opponent\":") + (opponentScore ? "true" : "false") + ",\"durationMs\":" + CELEBRATION_MS + ",\"effect\":" + effect + "}");
  });
  server.on("/",HTTP_GET,[]{
    if(!setupRequest()) { server.send(200,"text/plain","Matrix Remote online. Use the Android app to pair."); return; }
    server.send(200,"text/html", "<!doctype html><meta name='viewport' content='width=device-width,initial-scale=1'><title>Matrix Wi-Fi</title><h1>Connect your scoreboard</h1><p>Enter your home 2.4 GHz Wi-Fi details. These stay on your ESP32.</p><form method='post' action='/wifi'><label>Wi-Fi name <input name='ssid' maxlength='32' required></label><br><label>Password <input type='password' name='password' maxlength='63'></label><br><button>Connect</button></form>");
  });
  server.on("/wifi",HTTP_POST,[]{
    if(!setupRequest()) { server.send(403,"text/plain","Use setup Wi-Fi"); return; }
    String s=server.arg("ssid"),p=server.arg("password");
    if(s.length()==0 || s.length()>32 || p.length()>63 || (p.length()>0 && p.length()<8)) { server.send(400,"text/plain","Check Wi-Fi name/password length"); return; }
    ssid=s; password=p; prefs.putString("ssid",ssid); prefs.putString("wifiPass",password);
    server.send(200,"text/html","<h1>Connecting...</h1><p>When setup Wi-Fi disappears, reconnect your phone to home Wi-Fi. The computer serial monitor shows the scoreboard IP address. If setup Wi-Fi stays available, check the password and try again.</p>");
    connectAt=millis()+1000;
  });
  server.onNotFound([]{server.send(404,"text/plain","Not found");}); server.begin();
}
void setup() {
  Serial.begin(115200); delay(500); prefs.begin("matrix-remote",false);
  pairKey=prefs.getString("key","");
  if(pairKey.isEmpty()) { char key[17]; snprintf(key,sizeof(key),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random()); pairKey=key; prefs.putString("key",pairKey); }
  apName="Matrix-Setup-"+pairKey.substring(12);
  enabled=prefs.getBool("on",false); brightness=prefs.getInt("bright",8);
  layout=prefs.getInt("layout",0); mode=prefs.getInt("liveSchema",0)==2?prefs.getInt("mode",1):1; intervalSeconds=prefs.getInt("interval",10);
  scoreEffects = prefs.getInt("scoreEffects", ALL_SCORE_EFFECTS) & ALL_SCORE_EFFECTS;
  opponentEffects = prefs.getInt("oppEffects", ALL_SCORE_EFFECTS) & ALL_SCORE_EFFECTS;
  favorites=prefs.getString("favorites","PHI"); selectedId=prefs.getString("eventId",""); selectedIds=prefs.getString("eventIds","");
  HUB75_I2S_CFG cfg(96,48,1);
  cfg.gpio.r1=6; cfg.gpio.g1=5; cfg.gpio.b1=4; cfg.gpio.r2=9; cfg.gpio.g2=8; cfg.gpio.b2=7;
  cfg.gpio.a=10; cfg.gpio.b=11; cfg.gpio.c=12; cfg.gpio.d=-1; cfg.gpio.e=-1;
  cfg.gpio.clk=15; cfg.gpio.lat=16; cfg.gpio.oe=17;
  cfg.driver=HUB75_I2S_CFG::SHIFTREG; cfg.line_decoder=HUB75_I2S_CFG::SM5368;
  cfg.i2sspeed=HUB75_I2S_CFG::HZ_16M; cfg.clkphase=false; cfg.min_refresh_rate=240;
  panel=new MatrixPanel_I2S_DMA(cfg); ready=panel->begin();
  if(ready) { panel->setTextWrap(false); drawBoard(); }
  WiFi.setHostname("matrix-scoreboard"); WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
  ssid=prefs.getString("ssid",""); password=prefs.getString("wifiPass","");
  if(ssid.isEmpty()) startSetup(); else WiFi.begin(ssid.c_str(),password.c_str());
  configTzTime("EST5EDT,M3.2.0,M11.1.0","pool.ntp.org","time.nist.gov");
  feedMutex=xSemaphoreCreateMutex();
  if(feedMutex) xTaskCreate(fetchNfl,"NFL feed",16384,nullptr,1,nullptr);
  setupRoutes(); Serial.printf("PAIR KEY: %s\nMatrix ready: %s\n",pairKey.c_str(),ready?"yes":"no");
}
void loop() {
  server.handleClient();
  if(feedMutex && xSemaphoreTake(feedMutex,0)==pdTRUE) {
    if(feedPending) {
      checkForScore(incomingFeed);
      if(incomingFeed.error.isEmpty()) for(int i=0;i<incomingFeed.count;i++) {
        NflGame &next=incomingFeed.games[i];
        for(int j=0;j<liveFeed.count;j++) {
          const NflGame &old=liveFeed.games[j]; if(next.id!=old.id) continue;
          if(next.state=="post") next.finalSeen=old.state=="in" ? incomingFeed.updated : old.finalSeen;
          int om,os,nm,ns; char ox,nx;
          if(next.state=="in" && old.state=="in" && next.status=="STATUS_IN_PROGRESS" && next.period==old.period && sscanf(old.clock.c_str(),"%d:%d%c",&om,&os,&ox)==2 && sscanf(next.clock.c_str(),"%d:%d%c",&nm,&ns,&nx)==2)
            next.clockRunning=(nm*60+ns)<(om*60+os);
          break;
        }
      }
      String current=game>=0?liveFeed.games[game].id:String("");
      liveFeed=incomingFeed; feedPending=false; game=-1;
      for(int i=0;i<liveFeed.count;i++) if(liveFeed.games[i].id==current) game=i;
      chooseGame(false); dirty=true;
    }
    xSemaphoreGive(feedMutex);
  }
  uint32_t pollMs=300000;
  for(int i=0;i<liveFeed.count;i++) if(eligible(i)) {
    const NflGame &item=liveFeed.games[i];
    if(item.state=="in") pollMs=15000;
    else if(item.state=="pre") {
      long until=item.starts-time(nullptr);
      if(until<=300 && until>=-7200) pollMs=min(pollMs,(uint32_t)max(15000L,until*1000));
    }
  }
  pollIntervalMs.store(pollMs);
  if(millis()-lastPaint>=1000) { lastPaint=millis(); chooseGame(false); dirty=true; }
  if(Serial.available()) {
    String command=Serial.readStringUntil('\n'); command.trim();
    if(command=="CHECK") runLiveTests();
    if(command=="DEMO SCORE") Serial.println(startCelebration("DEMO", 6, 0x4276FF, 0)?"SCORE DEMO: started":"SCORE DEMO: unavailable");
    if(command=="INFO") {
      Serial.printf("SETUP WIFI: %s\nPAIR KEY: %s\nMATRIX READY: %s\n",apName.c_str(),pairKey.c_str(),ready?"yes":"no");
      Serial.print("HOME IP: "); Serial.println(WiFi.localIP());
      Serial.printf("NFL: %d games; updated %ld; %s\n",liveFeed.count,(long)liveFeed.updated,liveFeed.error.c_str());
    }
  }
  if(connectAt && (long)(millis()-connectAt)>=0) { connectAt=0; WiFi.begin(ssid.c_str(),password.c_str()); lastRetry=millis(); }
  static bool wasConnected=false;
  bool connected=WiFi.status()==WL_CONNECTED;
  if(connected && !wasConnected) {
    Serial.print("HOME IP: "); Serial.println(WiFi.localIP());
    MDNS.begin("matrix-scoreboard"); MDNS.addService("http","tcp",80);
    if(apActive) { WiFi.softAPdisconnect(true); apActive=false; WiFi.mode(WIFI_STA); }
  }
  wasConnected=connected;
  if(!connected && millis()-lastRetry>30000) {
    lastRetry=millis(); startSetup();
    if(!ssid.isEmpty()) WiFi.begin(ssid.c_str(),password.c_str());
  }
  if(enabled && !celebrating && mode!=0 && millis()-lastRotate>=(unsigned long)intervalSeconds*1000) {
    lastRotate=millis(); chooseGame(true); dirty=true;
  }
  playQueuedScore();
  if (celebrating) advanceCelebration();
  else {
    if(dirty) { dirty=false; drawBoard(); }
    advanceTransition();
  }
  delay(2);
}
