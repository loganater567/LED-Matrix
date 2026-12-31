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
  for (int index = 0; index < TRANSITION_COUNT; ++index) {
    const auto effect = static_cast<Transition>(index);
    bool valid = true;
    int first = TRANSITION_STEPS, last = -1;
    for (int y = 0; y < PANEL_HEIGHT; ++y) for (int x = 0; x < PANEL_WIDTH; ++x) {
      const int step = revealStep(effect, x, y);
      valid &= step >= 0 && step < TRANSITION_STEPS;
      first = std::min(first, step);
      last = std::max(last, step);
    }
    check(valid, "transition reveals every pixel by the final frame");
    check(first <= 2 && last >= TRANSITION_STEPS - 3, "transition spans the planned duration");
  }
  check(revealStep(Transition::RightSwipe, 0, 0) < revealStep(Transition::RightSwipe, 95, 0), "right swipe direction");
  check(revealStep(Transition::FallingBlocks, 0, 0) < revealStep(Transition::FallingBlocks, 0, 47), "falling blocks direction");
  check(scoreIncrease("14", "20") == 6, "score increase");
  check(scoreIncrease("20", "20") == 0, "repeated score");
  check(scoreIncrease("20", "17") == 0, "downward correction");
  check(scoreIncrease("-", "7") == 0, "no prior score");
  check(opponentScored("DAL", 1, "PHI"), "opponent scoring");
  check(!opponentScored("DAL", 1, "PHI,DAL"), "both teams selected");
  check(!opponentScored("DAL", 0, "PHI"), "single game is neutral");
  auto priorFeed = new FeedSnapshot(liveFeed);
  const String priorFavorites = favorites;
  const int priorMode = mode, priorGame = game;
  liveFeed.count = 3;
  liveFeed.games[0].away="PHI"; liveFeed.games[0].home="DAL"; liveFeed.games[0].state="in"; liveFeed.games[0].status="STATUS_IN_PROGRESS";
  liveFeed.games[1].away="BUF"; liveFeed.games[1].home="KC"; liveFeed.games[1].state="in"; liveFeed.games[1].status="STATUS_IN_PROGRESS";
  liveFeed.games[2].away="DET"; liveFeed.games[2].home="GB"; liveFeed.games[2].state="pre"; liveFeed.games[2].status="STATUS_SCHEDULED"; liveFeed.games[2].starts=1800000000;
  mode=1; favorites="PHI,BUF,DET"; game=-1;
  check(eligible(0) && eligible(1) && !eligible(2), "live games take priority over upcoming");
  chooseGame(false); const int firstGame=game; chooseGame(true);
  check(firstGame != game && eligible(game), "multiple live games rotate");
  liveFeed.games[0].state="post"; liveFeed.games[1].state="post";
  check(eligible(2) && !eligible(0) && !eligible(1), "upcoming games take priority when no live games");
  liveFeed=*priorFeed; delete priorFeed; favorites=priorFavorites; mode=priorMode; game=priorGame;
  check(selectedScoreEffect(0, 0) == -1, "no celebrations enabled");
  check(selectedScoreEffect((1 << 1) | (1 << 9), 2) == 9, "skip unchecked celebrations");
  check(selectedScoreEffect(1 << 1, 11) == 1, "wrap enabled celebrations");
  Serial.printf("LIVE TESTS: %d passed, %d failed\n",passed,failed);
}
