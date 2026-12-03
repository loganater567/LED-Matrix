#pragma once
#include "LiveFeed.h"
#include "TeamLogos.h"
MatrixPanel_I2S_DMA *panel;
WebServer server(80);
Preferences prefs;
bool ready=false, enabled=false, apActive=false, dirty=true;
int brightness=8, game=-1, layout=0, mode=1, intervalSeconds=10;
String favorites="PHI", selectedId, selectedIds, pairKey, ssid, password, apName;
unsigned long lastRotate=0, lastRetry=0, connectAt=0, lastPaint=0;
const char* allTeams="ARI,ATL,BAL,BUF,CAR,CHI,CIN,CLE,DAL,DEN,DET,GB,HOU,IND,JAX,KC,LAC,LAR,LV,MIA,MIN,NE,NO,NYG,NYJ,PHI,PIT,SEA,SF,TB,TEN,WAS";
bool member(String csv,String item) { return !item.isEmpty() && (","+csv+",").indexOf(","+item+",")>=0; }
bool basicEligible(int index) {
  const NflGame &g=liveFeed.games[index];
  if(mode==0) return g.id==selectedId;
  if(mode==2) return member(selectedIds,g.id);
  return member(favorites,g.away) || member(favorites,g.home);
}
int tier(const NflGame &g) {
  if(g.status=="STATUS_CANCELED" || g.status=="STATUS_POSTPONED") return 3;
  if(g.state=="in") return 0;
  if(g.state=="pre") return 1;
  return 2;
}
bool eligible(int index) {
  if(!basicEligible(index)) return false;
  if(mode!=1) return true;
  int best=4; for(int i=0;i<liveFeed.count;i++) if(basicEligible(i)) best=min(best,tier(liveFeed.games[i]));
  if(tier(liveFeed.games[index])!=best) return false;
  if(best!=1) return true;
  const NflGame &g=liveFeed.games[index];
  for(String team:{g.away,g.home}) {
    if(!member(favorites,team)) continue;
    bool earlier=false;
    for(int i=0;i<liveFeed.count;i++) {
      const NflGame &other=liveFeed.games[i];
      if(tier(other)==1 && (other.away==team || other.home==team) && other.starts<g.starts) earlier=true;
    }
    if(!earlier) return true;
  }
  return false;
}
void chooseGame(bool advance) {
  if(!advance && game>=0 && game<liveFeed.count && eligible(game)) return;
  for(int n=1;n<=liveFeed.count;n++) { int candidate=(max(game,-1)+n)%liveFeed.count; if(eligible(candidate)) { game=candidate; return; } }
  game=-1;
}
void saveSettings() {
  prefs.putBool("on",enabled); prefs.putInt("bright",brightness);
  prefs.putInt("layout",layout); prefs.putInt("mode",mode); prefs.putInt("interval",intervalSeconds);
  prefs.putString("eventId",selectedId); prefs.putString("eventIds",selectedIds); prefs.putString("favorites",favorites); prefs.putInt("liveSchema",2);
}
bool isStale() {
  const auto maxAge = std::max<uint32_t>(90, pollIntervalMs.load() / 1000 + 60);
  return !liveFeed.updated || !liveFeed.error.isEmpty() || time(nullptr) - liveFeed.updated > maxAge;
}
String gameDetail(const NflGame &g) {
  if(g.status=="STATUS_POSTPONED") return "POSTPONED";
  if(g.status=="STATUS_CANCELED") return "CANCELED";
  if(g.status=="STATUS_DELAYED") return "DELAYED";
  if(g.status=="STATUS_HALFTIME") return "HALFTIME";
  if(g.state=="post") return g.period>4?"FINAL/OT":"FINAL";
  if(g.state=="in") return (g.period>4?String("OT"):String("Q")+g.period)+" "+g.clock;
  struct tm local; localtime_r(&g.starts,&local); char label[24]; strftime(label,sizeof(label),"%m/%d %I:%M%p ET",&local); return label;
}
void drawTeamLogo(const String &team, int x, int y) {
  for (const auto &logo : TEAM_LOGOS) {
    if (team != logo.team) continue;
    for (int row = 0; row < LOGO_HEIGHT; ++row) {
      for (int col = 0; col < LOGO_WIDTH; ++col) {
        const uint16_t color = pgm_read_word(logo.pixels + row * LOGO_WIDTH + col);
        if (color) panel->drawPixel(x + col, y + row, color);
      }
    }
    return;
  }
}
void drawBoard() {
  if(!ready) return;
  panel->clearScreen(); panel->setBrightness8(enabled ? brightness*255/100 : 0);
  if(!enabled || brightness==0) return;
  uint16_t white=panel->color565(255,255,255), mint=panel->color565(101,224,170);
  panel->setTextSize(1); panel->setTextColor(mint); panel->setCursor(0,0);
  if(!liveFeed.updated) { panel->print("WAITING FOR DATA"); panel->setCursor(0,18); panel->print(WiFi.status()==WL_CONNECTED?"FETCHING NFL":"WI-FI OFFLINE"); return; }
  if(game<0) { panel->print(isStale()?"STALE":"NFL"); panel->setCursor(0,15); panel->print("NO MATCHING GAME"); panel->setCursor(0,28); panel->print("NEXT 14 DAYS"); return; }
  const NflGame &g=liveFeed.games[game];
  panel->print(isStale()?"STALE":g.state=="in"?"LIVE":g.state=="post"?"FINAL":"UPCOMING");
  if(layout==2) {
    uint32_t colors[]={g.awayColor,g.homeColor};
    for(int side=0;side<2;side++) { uint32_t c=colors[side]; panel->drawRect(side*49,9,47,29,panel->color565(c>>16,(c>>8)&255,c&255)); }
  }
  for(int side=0;side<2;side++) {
    const int x = side * 49;
    const String &team = side ? g.home : g.away;
    const String &score = side ? g.homeScore : g.awayScore;
    const bool spotlight = layout == 2;
    if (spotlight) drawTeamLogo(team, x + 2, 12);
    const int center = spotlight ? 34 : 23;
    panel->setTextSize(1);
    panel->setTextColor(white);
    panel->setCursor(x + center - team.length() * 3, 12);
    panel->print(team);
    const int scoreSize = spotlight && score.length() > 2 ? 1 : 2;
    // Center the visible glyphs. GFX leaves one blank column after each glyph.
    const int scoreWidth = (score.length() * 6 - 1) * scoreSize;
    panel->setTextSize(scoreSize);
    panel->setCursor(x + center - scoreWidth / 2, scoreSize == 2 ? 22 : 26);
    panel->print(score);
  }
  panel->setTextSize(1); panel->setTextColor(mint); panel->setCursor(0,40); panel->print(gameDetail(g).substring(0,16));
}
bool authorized() {
  if(server.header("X-Matrix-Key")!=pairKey) { server.send(401,"application/json","{\"error\":\"Pairing key required\"}"); return false; }
  return true;
}
String stateJson() {
  JsonDocument doc;
  doc["device"]="matrix-remote"; doc["api"]=2; doc["sample"]=false; doc["ready"]=ready;
  doc["on"]=enabled; doc["brightness"]=brightness; doc["layout"]=layout; doc["mode"]=mode; doc["interval"]=intervalSeconds;
  doc["eventId"]=selectedId; doc["eventIds"]=selectedIds; doc["favorites"]=favorites;
  doc["currentId"]=game>=0?liveFeed.games[game].id:String("");
  doc["updated"]=liveFeed.updated; doc["stale"]=isStale(); doc["feedError"]=liveFeed.error; doc["timezone"]="America/New_York"; doc["pollSeconds"]=pollIntervalMs.load()/1000;
  JsonArray events=doc["events"].to<JsonArray>();
  for(int i=0;i<liveFeed.count;i++) {
    const NflGame &g=liveFeed.games[i]; JsonObject row=events.add<JsonObject>();
    row["id"]=g.id; row["away"]=g.away; row["home"]=g.home; row["awayScore"]=g.awayScore; row["homeScore"]=g.homeScore;
    row["awayColor"]=g.awayColor; row["homeColor"]=g.homeColor; row["state"]=g.state; row["status"]=g.status;
    row["detail"]=gameDetail(g); row["kickoff"]=g.kickoff; row["starts"]=g.starts; row["eligible"]=eligible(i);
  }
  String json; serializeJson(doc,json); return json;
}
bool numberArg(const char* name,int low,int high,int &value) {
  if(!server.hasArg(name)) return false;
  String raw=server.arg(name); if(raw.length()==0 || raw.length()>3) return false;
  for(char c:raw) if(!isDigit(c)) return false;
  value=raw.toInt(); return value>=low && value<=high;
}
bool validIds(String csv,bool many) {
  if(csv.length()>(many?1400:20)) return false;
  if(csv.isEmpty()) return true;
  int length=0;
  for(char c:csv) { if(c==',' && many) { if(length==0 || length>20) return false; length=0; } else if(isDigit(c)) length++; else return false; }
  return length>0 && length<=20;
}
void applySettings() {
  if(!authorized()) return;
  int on,b,l,m,t;
  bool valid=numberArg("on",0,1,on) && numberArg("brightness",0,100,b) && numberArg("layout",0,2,l) && numberArg("mode",0,2,m) && numberArg("interval",10,60,t);
  valid=valid && (t==10 || t==20 || t==30 || t==60) && server.hasArg("favorites") && server.hasArg("eventId") && server.hasArg("eventIds");
  String fav=server.arg("favorites"),id=server.arg("eventId"),ids=server.arg("eventIds");
  if(fav.length()>127 || !validIds(id,false) || !validIds(ids,true)) valid=false;
  if(!fav.isEmpty()) {
    int start=0;
    while(valid && start<(int)fav.length()) { int end=fav.indexOf(',',start); if(end<0) end=fav.length(); if(!member(allTeams,fav.substring(start,end))) valid=false; start=end+1; }
    if(fav.endsWith(",")) valid=false;
  }
  if(!valid) { server.send(400,"application/json","{\"error\":\"Invalid settings; live API v2 required\"}"); return; }
  enabled=on; brightness=b; layout=l; mode=m; intervalSeconds=t; favorites=fav; selectedId=id; selectedIds=ids;
  game=-1; chooseGame(false); saveSettings(); lastRotate=millis(); dirty=true; server.send(200,"application/json",stateJson());
}
