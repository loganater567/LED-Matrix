#include "ESP32-HUB75-MatrixPanel-I2S-DMA.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>

// Local controls milestone: clearly labeled SAMPLE scores, not a live feed.
MatrixPanel_I2S_DMA *panel;
WebServer server(80);
Preferences prefs;
bool ready=false, enabled=false, apActive=false, dirty=true;
int brightness=8, game=0, layout=0, mode=0, intervalSeconds=10, gamesMask=7;
String favorites="PHI", pairKey, ssid, password, apName;
unsigned long lastRotate=0, lastRetry=0, connectAt=0;
const char* teams[3][2]={{"PHI","DAL"},{"KC","BUF"},{"DET","GB"}};
const char* points[3][2]={{"24","17"},{"14","21"},{"10","10"}};
const char* clocks[]={"Q3 08:42","Q4 05:16","HALFTIME"};
const char* allTeams="ARI,ATL,BAL,BUF,CAR,CHI,CIN,CLE,DAL,DEN,DET,GB,HOU,IND,JAX,KC,LAC,LAR,LV,MIA,MIN,NE,NO,NYG,NYJ,PHI,PIT,SEA,SF,TB,TEN,WAS";

bool member(String csv,String team) { return (","+csv+",").indexOf(","+team+",")>=0; }
bool eligible(int index) {
  if(mode==0) return index==game;
  if(mode==1) return member(favorites,teams[index][0]) || member(favorites,teams[index][1]);
  return gamesMask & (1<<index);
}
bool hasGame() { for(int i=0;i<3;i++) if(eligible(i)) return true; return false; }
void chooseGame(bool advance) {
  if(mode==0) return;
  if(!advance && eligible(game)) return;
  for(int n=1;n<=3;n++) { int candidate=(game+n)%3; if(eligible(candidate)) { game=candidate; break; } }
}
void saveSettings() {
  prefs.putBool("on",enabled); prefs.putInt("bright",brightness); prefs.putInt("game",game);
  prefs.putInt("layout",layout); prefs.putInt("mode",mode); prefs.putInt("interval",intervalSeconds);
  prefs.putInt("games",gamesMask); prefs.putString("favorites",favorites);
}
void drawBoard() {
  if(!ready) return;
  panel->clearScreen(); panel->setBrightness8(enabled ? brightness*255/100 : 0);
  if(!enabled || brightness==0) return;
  uint16_t white=panel->color565(255,255,255), mint=panel->color565(101,224,170);
  panel->setTextSize(1); panel->setTextColor(mint); panel->setCursor(30,1); panel->print("SAMPLE");
  if(!hasGame()) { panel->setCursor(3,18); panel->print("NO SAMPLE GAMES"); return; }
  if(layout==2) {
    const uint16_t colors[3][2]={{panel->color565(0,140,149),panel->color565(134,155,190)},
      {panel->color565(227,24,55),panel->color565(0,92,230)}, {panel->color565(0,134,201),panel->color565(255,182,18)}};
    panel->drawRect(0,10,47,28,colors[game][0]); panel->drawRect(49,10,47,28,colors[game][1]);
  }
  for(int side=0;side<2;side++) {
    int x=side*49; panel->setTextSize(1); panel->setTextColor(white);
    panel->setCursor(x+13,12); panel->print(teams[game][side]);
    panel->setTextSize(2); panel->setCursor(x+11,22); panel->print(points[game][side]);
  }
  panel->setTextSize(1); panel->setTextColor(mint);
  if(layout!=1) { panel->setCursor(24,40); panel->print(clocks[game]); }
}
bool authorized() {
  if(server.header("X-Matrix-Key")!=pairKey) { server.send(401,"application/json","{\"error\":\"Pairing key required\"}"); return false; }
  return true;
}
String stateJson() {
  return String("{\"device\":\"matrix-remote\",\"api\":1,\"sample\":true,\"ready\":")+(ready?"true":"false")+
    ",\"on\":"+(enabled?"true":"false")+",\"brightness\":"+brightness+",\"game\":"+game+
    ",\"layout\":"+layout+",\"mode\":"+mode+",\"interval\":"+intervalSeconds+
    ",\"games\":"+gamesMask+",\"favorites\":\""+favorites+"\"}";
}
bool numberArg(const char* name,int low,int high,int &value) {
  if(!server.hasArg(name)) return false;
  String raw=server.arg(name); if(raw.length()==0 || raw.length()>3) return false;
  for(unsigned int i=0;i<raw.length();i++) if(!isDigit(raw[i])) return false;
  value=raw.toInt(); return value>=low && value<=high;
}
void applySettings() {
  if(!authorized()) return;
  int on,b,g,l,m,t,mask;
  bool valid=numberArg("on",0,1,on) && numberArg("brightness",0,100,b) && numberArg("game",0,2,g) &&
    numberArg("layout",0,2,l) && numberArg("mode",0,2,m) && numberArg("interval",10,60,t) && numberArg("games",0,7,mask);
  valid=valid && (t==10 || t==20 || t==30 || t==60) && server.hasArg("favorites");
  String fav=server.arg("favorites"); if(fav.length()>127) valid=false;
  int start=0;
  while(valid && start<(int)fav.length()) {
    int end=fav.indexOf(',',start); if(end<0) end=fav.length();
    if(!member(allTeams,fav.substring(start,end))) valid=false;
    start=end+1;
  }
  if(!valid) { server.send(400,"application/json","{\"error\":\"Invalid settings\"}"); return; }
  enabled=on; brightness=b; game=g; layout=l; mode=m; intervalSeconds=t; gamesMask=mask; favorites=fav;
  chooseGame(false); saveSettings(); lastRotate=millis(); dirty=true;
  server.send(200,"application/json",stateJson());
}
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
  enabled=prefs.getBool("on",false); brightness=prefs.getInt("bright",8); game=prefs.getInt("game",0);
  layout=prefs.getInt("layout",0); mode=prefs.getInt("mode",0); intervalSeconds=prefs.getInt("interval",10);
  gamesMask=prefs.getInt("games",7); favorites=prefs.getString("favorites","PHI"); chooseGame(false);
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
  setupRoutes(); Serial.printf("PAIR KEY: %s\nMatrix ready: %s\n",pairKey.c_str(),ready?"yes":"no");
}
void loop() {
  server.handleClient();
  if(Serial.available()) {
    String command=Serial.readStringUntil('\n'); command.trim();
    if(command=="INFO") {
      Serial.printf("SETUP WIFI: %s\nPAIR KEY: %s\nMATRIX READY: %s\n",apName.c_str(),pairKey.c_str(),ready?"yes":"no");
      Serial.print("HOME IP: "); Serial.println(WiFi.localIP());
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
  if(enabled && mode!=0 && millis()-lastRotate>=(unsigned long)intervalSeconds*1000) {
    lastRotate=millis(); chooseGame(true); dirty=true;
  }
  if(dirty) { dirty=false; drawBoard(); }
  delay(2);
}
