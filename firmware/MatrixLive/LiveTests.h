#pragma once
// On-device tests exercise the actual parser and rotation selection. No NVS writes.
void runLiveTests() {
  int passed=0,failed=0;
  auto check=[&](bool ok,const char* name){ if(ok) passed++; else { failed++; Serial.printf("FAIL: %s\n",name); } };
  const char* fixture=R"json({"events":[{"id":"100","date":"2026-12-04T01:15Z","status":{"period":3,"displayClock":"08:42","type":{"state":"in","name":"STATUS_IN_PROGRESS"}},"competitions":[{"competitors":[{"homeAway":"home","team":{"abbreviation":"DAL","color":"003594"},"score":"14"},{"homeAway":"away","team":{"abbreviation":"PHI","color":"004c54"},"score":"27"}]}]}]})json";
  JsonDocument doc; deserializeJson(doc,fixture); auto parsed=new FeedSnapshot(); String error;
  check(parseEvents(doc,*parsed,error),"valid game");
  check(parsed->count==1 && parsed->games[0].away=="PHI" && parsed->games[0].homeScore=="14","home/away order");
  check(parsed->games[0].awayScore=="27" && gameDetail(parsed->games[0])=="Q3 08:42","score and clock");
  check(utcTime("1970-01-01T00:00Z")==0 && utcTime("2026-12-04T01:15Z")==1796346900,"UTC conversion");
  doc["events"][0]["status"]["type"]["state"]="pre";
  check(parseEvents(doc,*parsed,error) && parsed->games[0].awayScore=="-","pregame score hidden");
  doc["events"][0]["status"]["type"]["name"]="STATUS_POSTPONED";
  check(parseEvents(doc,*parsed,error) && gameDetail(parsed->games[0])=="POSTPONED","postponed label");
  deserializeJson(doc,"{\"events\":[]}"); check(parseEvents(doc,*parsed,error) && parsed->count==0,"empty schedule");
  deserializeJson(doc,"{}"); check(!parseEvents(doc,*parsed,error),"missing events rejected");
  deserializeJson(doc,fixture); doc["events"][0]["competitions"][0]["competitors"].as<JsonArray>().remove(0);
  check(!parseEvents(doc,*parsed,error),"incomplete matchup rejected");
  deserializeJson(doc,fixture); doc["events"][0]["status"]["type"]["state"]="unknown";
  check(!parseEvents(doc,*parsed,error),"unknown status rejected");
  auto saved=new FeedSnapshot(liveFeed); int savedMode=mode,savedGame=game; String savedFav=favorites,savedId=selectedId,savedIds=selectedIds;
  deserializeJson(doc,fixture); parseEvents(doc,liveFeed,error);
  favorites="PHI,DAL"; mode=1; game=-1; chooseGame(false);
  check(game==0 && eligible(0),"both favorites one matchup");
  favorites="BUF"; chooseGame(false); check(game==-1,"unmatched favorites");
  favorites=""; check(!eligible(0),"empty favorites");
  mode=0; selectedId="100"; chooseGame(false); check(game==0,"stable single event ID");
  selectedId="999"; chooseGame(false); check(game==-1,"missing ID is not replaced");
  mode=2; selectedIds="100"; chooseGame(true); check(game==0,"manual rotation by ID");
  liveFeed=*saved; mode=savedMode;game=savedGame;favorites=savedFav;selectedId=savedId;selectedIds=savedIds;
  delete saved; delete parsed;
  Serial.printf("LIVE TESTS: %d passed, %d failed\n",passed,failed);
}
