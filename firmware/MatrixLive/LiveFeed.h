#pragma once
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <time.h>
#include <atomic>

constexpr int MAX_GAMES=64;
struct NflGame {
  String id, away, home, awayScore, homeScore, state, status, clock, kickoff;
  uint32_t awayColor=0x65E0AA, homeColor=0x869BBE;
  uint32_t awayAlternate=0xFFFFFF, homeAlternate=0xFFFFFF;
  time_t starts=0;
  time_t finalSeen=0;
  bool clockRunning=false;
  int period=0;
};
struct FeedSnapshot { NflGame games[MAX_GAMES]; int count=0; time_t updated=0; String error="Waiting for Wi-Fi and time"; };
FeedSnapshot incomingFeed, liveFeed;
SemaphoreHandle_t feedMutex;
bool feedPending=false;
std::atomic<uint32_t> pollIntervalMs{300000};

// Convert provider UTC timestamp without depending on the device's display timezone.
time_t utcTime(const String &iso) {
  int y,m,d,h,n;
  if(sscanf(iso.c_str(),"%d-%d-%dT%d:%d",&y,&m,&d,&h,&n)!=5 || y<2020 || m<1 || m>12 || d<1 || d>31 || h>23 || n>59) return 0;
  y-=m<=2; int era=y/400; unsigned yo=y-era*400;
  unsigned day=(153*(m+(m>2?-3:9))+2)/5+d-1;
  long days=era*146097L+(yo*365+yo/4-yo/100+day)-719468;
  return (time_t)days*86400+h*3600+n*60;
}
String normalizeTeam(String team) { if(team=="WSH") return "WAS"; if(team=="LA") return "LAR"; return team; }
bool validTeam(const String &team) {
  return String(",ARI,ATL,BAL,BUF,CAR,CHI,CIN,CLE,DAL,DEN,DET,GB,HOU,IND,JAX,KC,LAC,LAR,LV,MIA,MIN,NE,NO,NYG,NYJ,PHI,PIT,SEA,SF,TB,TEN,WAS,").indexOf(","+team+",")>=0;
}
String cleanScore(JsonVariantConst value) {
  String score=value.as<String>();
  if(score.isEmpty() || score.length()>3) return "-";
  for(char c:score) if(!isDigit(c)) return "-";
  return score;
}
uint32_t teamColor(JsonVariantConst value) {
  String color=value.as<String>(); if(color.length()!=6) return 0x65E0AA;
  for(char c:color) if(!isxdigit(c)) return 0x65E0AA;
  return strtoul(color.c_str(),nullptr,16);
}
bool parseEvents(JsonDocument &doc,FeedSnapshot &out,String &error) {
  if(!doc["events"].is<JsonArray>()) { error="Missing events array"; return false; }
  JsonArray events=doc["events"].as<JsonArray>();
  if(events.size()>MAX_GAMES) { error="Schedule exceeds capacity"; return false; }
  int count=0;
  for(JsonObject event:events) {
    NflGame row; row.id=event["id"].as<String>(); row.kickoff=event["date"].as<String>(); row.starts=utcTime(row.kickoff);
    if(row.id.isEmpty() || row.id.length()>20 || row.starts==0) { error="Invalid event identity/date"; return false; }
    for(char c:row.id) if(!isDigit(c)) { error="Invalid event ID"; return false; }
    bool duplicate=false; for(int j=0;j<count;j++) if(out.games[j].id==row.id) duplicate=true;
    if(duplicate) continue;
    JsonObject status=event["status"]; if(status.isNull()) status=event["competitions"][0]["status"];
    row.state=status["type"]["state"].as<String>(); row.status=status["type"]["name"].as<String>();
    row.period=status["period"]|0; row.clock=status["displayClock"].as<String>();
    if(row.state!="pre" && row.state!="in" && row.state!="post") { error="Unknown game state"; return false; }
    bool away=false,home=false;
    for(JsonObject competitor:event["competitions"][0]["competitors"].as<JsonArray>()) {
      String team=normalizeTeam(competitor["team"]["abbreviation"].as<String>());
      if(!validTeam(team)) { error="Unknown team"; return false; }
      if(competitor["homeAway"]=="away") { away=true; row.away=team; row.awayScore=cleanScore(competitor["score"]); row.awayColor=teamColor(competitor["team"]["color"]); row.awayAlternate=teamColor(competitor["team"]["alternateColor"]); }
      if(competitor["homeAway"]=="home") { home=true; row.home=team; row.homeScore=cleanScore(competitor["score"]); row.homeColor=teamColor(competitor["team"]["color"]); row.homeAlternate=teamColor(competitor["team"]["alternateColor"]); }
    }
    if(!away || !home || row.away==row.home) { error="Incomplete matchup"; return false; }
    if(row.state=="pre") row.awayScore=row.homeScore="-";
    out.games[count++]=row;
  }
  // Stable ordering; selections use IDs, never these array positions.
  for(int i=1;i<count;i++) for(int j=i;j>0 && out.games[j].starts<out.games[j-1].starts;j--) std::swap(out.games[j],out.games[j-1]);
  out.count=count; error=""; return true;
}
class FeedBody : public Stream {
public:
  static constexpr size_t capacity=1500000;
  char *data=static_cast<char*>(ps_malloc(capacity));
  size_t length=0;
  ~FeedBody() override { free(data); }
  size_t write(uint8_t byte) override { return write(&byte,1); }
  size_t write(const uint8_t *bytes,size_t count) override {
    if (!data || count>capacity-length) return 0;
    memcpy(data+length,bytes,count);
    length+=count;
    return count;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
};
void feedFilter(JsonDocument &filter) {
  auto event=filter["events"][0]; event["id"]=true; event["date"]=true; event["status"]=true;
  auto competition=event["competitions"][0]; competition["status"]=true;
  auto team=competition["competitors"][0]; team["homeAway"]=true; team["score"]=true;
  team["team"]["abbreviation"]=true; team["team"]["color"]=true; team["team"]["alternateColor"]=true;
}

bool fetchWeek(const String &query, JsonDocument &doc, String &error) {
  NetworkClientSecure tls;
  tls.useBuiltinCACertBundle();
  tls.setHandshakeTimeout(10);
  HTTPClient http;
  http.setReuse(false);
  http.setConnectTimeout(6000);
  http.setTimeout(6000);
  const String url = "https://site.api.espn.com/apis/site/v2/sports/football/nfl/scoreboard?limit=100" + query;
  if (!http.begin(tls, url)) {
    error = "HTTPS initialization failed";
    return false;
  }
  int status = http.GET();
  if (status != 200) {
    error = "Score feed HTTP " + String(status);
    return false;
  }
  JsonDocument filter;
  feedFilter(filter);
  filter["week"]["number"] = true;
  filter["season"]["type"] = true;
  filter["season"]["year"] = true;
  FeedBody body;
  if (!body.data) {
    error = "Feed buffer allocation failed";
    return false;
  }
  int received = http.writeToStream(&body);
  if (received < 0) {
    error = "Score feed transfer: " + HTTPClient::errorToString(received);
    return false;
  }
  auto failure = deserializeJson(doc, static_cast<const char*>(body.data), body.length, DeserializationOption::Filter(filter), DeserializationOption::NestingLimit(32));
  if (failure) {
    error = String("Score feed JSON: ") + failure.c_str() + String(" (") + body.length + " bytes)";
    return false;
  }
  return true;
}

void fetchNfl(void*) {
  auto candidate = new FeedSnapshot();
  auto future = new FeedSnapshot();
  String futureQuery;
  unsigned long futureChecked = 0;
  for (;;) {
    String error;
    bool success = false;
    if (WiFi.status() != WL_CONNECTED) error = "Wi-Fi offline";
    else if (time(nullptr) < 1700000000) error = "Waiting for internet time";
    else {
      JsonDocument doc;
      success = fetchWeek("", doc, error) && parseEvents(doc, *candidate, error);
      if (success) {
        int week = doc["week"]["number"] | 0;
        int season = doc["season"]["type"] | 0;
        int year = doc["season"]["year"] | 0;
        String query;
        if (year >= 2020 && week > 0 && season == 2) {
          query = "&dates=" + String(year) + "&seasontype=" + String(week >= 18 ? 3 : 2) + "&week=" + String(week >= 18 ? 1 : week + 1);
        } else if (year >= 2020 && week > 0 && week < 5 && season == 3) {
          query = "&dates=" + String(year) + "&seasontype=3&week=" + String(week + 1);
        }
        if (query != futureQuery) {
          future->count = 0;
          futureQuery = query;
          futureChecked = 0;
        }
        if (!query.isEmpty() && (!futureChecked || millis() - futureChecked >= 300000)) {
          futureChecked = millis();
          String scheduleError;
          if (fetchWeek(query, doc, scheduleError)) {
            // Parse separately so a malformed response cannot replace the cached schedule.
            auto next = new FeedSnapshot();
            if (parseEvents(doc, *next, scheduleError)) std::swap(future, next);
            delete next;
          }
          if (!scheduleError.isEmpty()) Serial.printf("NFL upcoming: %s\n", scheduleError.c_str());
        }
        for (int i = 0; i < future->count && candidate->count < MAX_GAMES; ++i) {
          const NflGame &item = future->games[i];
          bool duplicate = false;
          for (int j = 0; j < candidate->count; ++j) if (candidate->games[j].id == item.id) duplicate = true;
          if (!duplicate && item.state == "pre" && item.starts <= time(nullptr) + 14 * 86400)
            candidate->games[candidate->count++] = item;
        }
      }
    }
    xSemaphoreTake(feedMutex,portMAX_DELAY);
    if (success) {
      incomingFeed = *candidate;
      incomingFeed.updated = time(nullptr);
      incomingFeed.error = "";
    } else incomingFeed.error = error;
    feedPending = true;
    xSemaphoreGive(feedMutex);
    Serial.printf("NFL fetch: %s (%d games)\n", success ? "OK" : error.c_str(), success ? candidate->count : 0);
    unsigned long waitedFrom = millis();
    do { vTaskDelay(pdMS_TO_TICKS(1000)); }
    while (millis() - waitedFrom < (success ? pollIntervalMs.load() : 30000));
  }
}
