#pragma once

constexpr unsigned long CELEBRATION_MS = 4500;
constexpr unsigned long FLIGHT_MS = 900;
bool celebrating = false;
unsigned long celebrationStarted = 0;
int celebrationFrame = -1;
String celebrationTeam;
int celebrationPoints = 0;
uint16_t celebrationColor = 0;
uint16_t celebrationAccent = 0;
int celebrationEffect = 0, nextScoreEffect = 0;
bool celebrationDemo = false;
bool opponentScore = false;
constexpr int OPPONENT_EFFECT_COUNT = 12;
int nextOpponentEffect = 0, opponentEffect = 0;
struct ScoreNotice { String gameId, team; int points; uint32_t primary, alternate; bool opponent; };
ScoreNotice scoreQueue[16];
int scoreQueueHead = 0, scoreQueueSize = 0;

bool opponentScored(const String &team, int modeValue, const String &selected) {
  return modeValue == 1 && !member(selected, team);
}

struct DemoTeam { const char *name; uint32_t primary, alternate; };
const DemoTeam DEMO_TEAMS[] = {
  {"ARI",0x97233F,0xFFFFFF},{"ATL",0xA71930,0xA5ACAF},{"BAL",0x6133A5,0xD0B240},{"BUF",0x003DA5,0xC60C30},
  {"CAR",0x0085CA,0xBFC0BF},{"CHI",0xC83803,0xFFFFFF},{"CIN",0xFB4F14,0xFFFFFF},{"CLE",0xFF3C00,0xFFFFFF},
  {"DAL",0x4169A1,0xB0B7BC},{"DEN",0xFB4F14,0xFFFFFF},{"DET",0x0076B6,0xB0B7BC},{"GB",0x217A44,0xFFB612},
  {"HOU",0x4276CC,0xA71930},{"IND",0x205FA8,0xFFFFFF},{"JAX",0x006778,0xD7A22A},{"KC",0xE31837,0xFFB81C},
  {"LAC",0x0080C6,0xFFC20E},{"LAR",0x003DA5,0xFFA300},{"LV",0x6F767A,0xFFFFFF},{"MIA",0x008E97,0xFC4C02},
  {"MIN",0x4F2683,0xFFC62F},{"NE",0x466B9E,0xC60C30},{"NO",0xA58A56,0xFFFFFF},{"NYG",0x0B55A0,0xA71930},
  {"NYJ",0x168E5B,0xFFFFFF},{"PHI",0x004C54,0xA5ACAF},{"PIT",0xEAAA00,0xFFFFFF},{"SEA",0x416B9E,0x69BE28},
  {"SF",0xAA0000,0xB3995D},{"TB",0xD50A0A,0xFF7900},{"TEN",0x4B92DB,0xC8102E},{"WAS",0x773141,0xFFB612}
};

int selectedScoreEffect(int mask, int start) {
  for (int offset = 0; offset < SCORE_EFFECT_COUNT; ++offset) {
    const int effect = (start + offset) % SCORE_EFFECT_COUNT;
    if (mask & (1 << effect)) return effect;
  }
  return -1;
}

int scoreIncrease(const String &before, const String &after) {
  if (before.isEmpty() || after.isEmpty()) return 0;
  for (char c : before) if (!isDigit(c)) return 0;
  for (char c : after) if (!isDigit(c)) return 0;
  return std::max(0, int(after.toInt() - before.toInt()));
}

uint16_t visibleTeamColor(uint32_t rgb) {
  int r=(rgb >> 16) & 255, g=(rgb >> 8) & 255, b=rgb & 255;
  int peak=std::max(r,std::max(g,b));
  if (peak < 70) return panel->color565(100,100,100);
  return panel->color565(r,g,b);
}

bool startCelebration(const String &team, int points, uint32_t rgb, int effect = -1, uint32_t alternate = 0xFFFFFF) {
  if (!ready || !enabled || brightness == 0 || celebrating || points <= 0) return false;
  opponentScore = false;
  celebrationDemo = effect >= 0;
  if (!celebrationDemo) {
    effect = selectedScoreEffect(scoreEffects, nextScoreEffect);
    if (effect < 0) return false;
    nextScoreEffect = (effect + 1) % SCORE_EFFECT_COUNT;
  }
  celebrationEffect = effect;
  celebrationTeam = team;
  celebrationPoints = points;
  if (celebrationDemo) {
    const DemoTeam &sample = DEMO_TEAMS[esp_random() % (sizeof(DEMO_TEAMS) / sizeof(DEMO_TEAMS[0]))];
    celebrationTeam = sample.name;
    rgb = sample.primary;
    alternate = sample.alternate;
  }
  celebrationColor = visibleTeamColor(rgb);
  celebrationAccent = visibleTeamColor(alternate);
  celebrationStarted = millis();
  celebrationFrame = -1;
  transitioning = false;
  celebrating = true;
  return true;
}

void drawScoreBackdrop(Adafruit_GFX &surface, int frame, uint16_t gold) {
  const int phase = frame % 24;
  switch (celebrationEffect) {
    case 1: // End-zone dive
      for (int x = 0; x < 96; x += 12) surface.drawLine(x, 32, x + 10, 47, celebrationColor);
      surface.drawFastHLine(0, 32, 96, gold);
      break;
    case 2: // Logo reveal
      for (int j = 0; j < 5; ++j) {
        const int inset = (phase + j * 6) % 31;
        surface.drawRect(inset, inset / 2, 96 - 2 * inset, 48 - inset, celebrationColor);
      }
      break;
    case 3: // Stadium wave
      for (int x = 3; x < 96; x += 5) {
        const int height = 2 + int(6 * (1 + sinf(x * 0.17f - frame * 0.35f)));
        surface.drawFastVLine(x, 47 - height, height, celebrationColor);
        surface.drawPixel(x, 45 - height, gold);
      }
      break;
    case 4: { // Team-color bands flow steadily around the score card.
      const int offset = (frame / 2) % 16;
      for (int x = -16 + offset; x < 96; x += 16) {
        surface.fillRect(x, 4, 8, 4, celebrationColor);
        surface.fillRect(95 - x - 8, 40, 8, 4, gold);
      }
      break;
    }
    case 5: { // Fireworks
      for (int burst = 0; burst < 2; ++burst) {
        const int tick = frame + burst * 13;
        const int cycle = tick / 24, radius = 1 + tick % 24;
        const int x = 12 + (cycle * 31 + burst * 53) % 72;
        const int y = 6 + (cycle * 17 + burst * 13) % 35;
        for (int ray = 0; ray < 8; ++ray) {
          const float angle = ray * 0.785398f;
          const int px = x + int(cosf(angle) * radius);
          const int py = y + int(sinf(angle) * radius / 2);
          surface.fillRect(px, py, 2, 2, (ray + burst) % 2 ? gold : celebrationColor);
        }
      }
      break;
    }
    case 6: // Goalpost kick
      for (int x : {5, 89}) surface.drawFastVLine(x, 4, 24, gold);
      surface.drawFastHLine(5, 27, 85, gold);
      surface.drawFastVLine(47, 27, 20, gold);
      break;
    case 7: // Victory flag
      for (int x = 0; x < 96; ++x) {
        const int wave = 5 + int(3 * sinf(x * 0.22f - frame * 0.35f));
        surface.drawFastVLine(x, wave, 5, celebrationColor);
        surface.drawPixel(x, wave + 5, gold);
      }
      break;
    case 8: // Score wheel
      for (int y = -8 + frame % 8; y < 48; y += 8) {
        surface.drawFastHLine(2, y, 9, gold);
        surface.drawFastHLine(85, y, 9, gold);
      }
      break;
    case 9: { // Star trail orbits the score at an even speed.
      const float angle = frame * 0.065f;
      for (int star = 0; star < 4; ++star) {
        const float position = angle - star * 0.18f;
        const int x = 48 + int(45 * cosf(position));
        const int y = 24 + int(21 * sinf(position));
        surface.fillCircle(x, y, star == 0 ? 2 : 1, star % 2 ? gold : celebrationColor);
      }
      break;
    }
    case 10: { // Two spotlights sweep across the field and cross behind the score.
      const int sweep = int(18 * sinf(frame * 0.08f));
      const int leftEnd = 48 + sweep;
      const int rightEnd = 47 - sweep;
      surface.drawLine(5, 4, leftEnd - 8, 46, celebrationColor);
      surface.drawLine(5, 4, leftEnd + 8, 46, celebrationColor);
      surface.drawLine(90, 4, rightEnd - 8, 46, gold);
      surface.drawLine(90, 4, rightEnd + 8, 46, gold);
      surface.drawLine(5, 4, leftEnd, 46, celebrationColor);
      surface.drawLine(90, 4, rightEnd, 46, gold);
      surface.fillRect(2, 2, 7, 4, 0xFFFF);
      surface.fillRect(87, 2, 7, 4, 0xFFFF);
      for (int x = 0; x < 96; x += 8) {
        const int glow = (frame / 4 + x / 8) % 4;
        surface.fillRect(x, 45 - (glow == 0), 3, 2, glow == 0 ? gold : celebrationColor);
      }
      break;
    }
    case 11: // Rocket trail
      for (int i = 0; i < 15; ++i) {
        const int x = (frame * 5 + i * 11) % 96;
        const int y = 47 - ((frame * 2 + i * 7) % 48);
        surface.drawLine(x, y, x - 5, y + 3, i % 2 ? celebrationColor : gold);
        for (int particle = 1; particle <= 3; ++particle) {
          const int spread = (frame + i * 3 + particle * 5) % 7 - 3;
          surface.fillRect(x - particle * 3, y + particle * 2 + spread, particle == 1 ? 2 : 1, 1,
                           particle % 2 ? celebrationColor : gold);
        }
      }
      break;
    default: // Confetti
      for (int i = 0; i < 30; ++i) {
        const int x = (96 + (i * 37 + frame * ((i % 5) - 2)) % 96) % 96;
        const int y = (i * 23 + frame * (1 + i % 3)) % 48;
        surface.fillRect(x, y, 1 + i % 3, 1 + i % 2, i % 3 ? celebrationColor : gold);
      }
  }
}

void checkForScore(const FeedSnapshot &next) {
  if (layout != 3 || !enabled || brightness == 0 || isStale() ||
      !next.error.isEmpty() || next.updated < liveFeed.updated) return;
  for (int oldIndex = 0; oldIndex < liveFeed.count; ++oldIndex) {
    const NflGame &oldGame = liveFeed.games[oldIndex];
    if (!basicEligible(oldIndex) || oldGame.state != "in") continue;
    const NflGame *match = nullptr;
    for (int i = 0; i < next.count; ++i) if (next.games[i].id == oldGame.id) { match = &next.games[i]; break; }
    if (!match) continue;
    const NflGame &newGame = *match;
    if (newGame.state != "in" && newGame.state != "post") continue;
    const int away = scoreIncrease(oldGame.awayScore, newGame.awayScore);
    const int home = scoreIncrease(oldGame.homeScore, newGame.homeScore);
    // A score correction, or two teams scoring between polls, has no single clear scorer.
    if ((away > 0) == (home > 0) || newGame.awayScore.toInt() < oldGame.awayScore.toInt() ||
        newGame.homeScore.toInt() < oldGame.homeScore.toInt()) continue;
    const String &team = away ? newGame.away : newGame.home;
    const bool opponent = opponentScored(team, mode, favorites);
    if (!opponent && scoreEffects == 0) continue;
    if (scoreQueueSize >= 16) continue;
    ScoreNotice &notice = scoreQueue[(scoreQueueHead + scoreQueueSize) % 16];
    notice = {newGame.id, team, away ? away : home, away ? newGame.awayColor : newGame.homeColor,
              away ? newGame.awayAlternate : newGame.homeAlternate, opponent};
    ++scoreQueueSize;
  }
}

void playQueuedScore() {
  if (celebrating || !scoreQueueSize) return;
  ScoreNotice notice = scoreQueue[scoreQueueHead];
  scoreQueueHead = (scoreQueueHead + 1) % 16;
  --scoreQueueSize;
  int index = -1;
  for (int i=0; i<liveFeed.count; ++i) if (liveFeed.games[i].id == notice.gameId && basicEligible(i)) index=i;
  if (index < 0 || layout != 3 || !enabled || brightness == 0) return;
  game=index;
  dirty=true;
  int reaction = notice.opponent ? selectedScoreEffect(opponentEffects, nextOpponentEffect) : -1;
  if (notice.opponent && reaction < 0) return;
  bool started;
  if (notice.opponent) {
    // Use the same animation lifecycle without changing the user's enabled positive effects.
    int saved=scoreEffects; scoreEffects=1;
    started=startCelebration(notice.team, notice.points, notice.primary, -1, notice.alternate);
    scoreEffects=saved;
  } else started=startCelebration(notice.team, notice.points, notice.primary, -1, notice.alternate);
  opponentScore=started && notice.opponent;
  if (opponentScore) {
    opponentEffect = reaction;
    nextOpponentEffect = (reaction + 1) % OPPONENT_EFFECT_COUNT;
  }
}

void drawOpponentReaction(Adafruit_GFX &surface, int frame, uint16_t color) {
  const int bob = int(2 * sinf(frame * 0.12f));
  const int x = 79, y = 27 + bob;
  if (opponentEffect == 0) {
    surface.setTextSize(1); surface.setTextColor(color); surface.setCursor(73, 24 + bob); surface.print("BOO!");
  } else if (opponentEffect == 1 || opponentEffect == 2 || opponentEffect == 3 || opponentEffect == 4) {
    surface.drawCircle(x, y, 10, color);
    if (opponentEffect == 2) {
      surface.drawLine(x-7,y-5,x-3,y-3,color); surface.drawLine(x+3,y-3,x+7,y-5,color);
    } else {
      surface.fillCircle(x-4,y-3,1,color); surface.fillCircle(x+4,y-3,1,color);
    }
    if (opponentEffect == 3) {
      surface.drawCircle(x,y+5,2,color);
    } else {
      surface.drawLine(x-5,y+7,x-2,y+4,color); surface.drawLine(x-2,y+4,x+2,y+4,color); surface.drawLine(x+2,y+4,x+5,y+7,color);
    }
    if (opponentEffect == 4) surface.fillRect(x-6,y,2,5,0x07FF);
  } else if (opponentEffect == 5) {
    surface.fillEllipse(x,y+4,11,4,color); surface.drawFastHLine(x-4,y+4,9,0xFFFF);
  } else if (opponentEffect == 6) {
    surface.drawLine(x-8,y-6,x-2,y,color); surface.drawLine(x-2,y,x-7,y+3,color);
    surface.drawLine(x+8,y-6,x+2,y,color); surface.drawLine(x+2,y,x+7,y+3,color);
    surface.drawCircle(x,y+5,3,color);
  } else if (opponentEffect == 7) {
    surface.drawCircle(x,y,10,color); surface.drawLine(x-7,y-7,x+7,y+7,color); surface.drawLine(x+7,y-7,x-7,y+7,color);
  } else if (opponentEffect == 8) {
    surface.drawTriangle(x,y-11,x-11,y+9,x+11,y+9,color); surface.drawFastVLine(x,y-5,8,color); surface.fillCircle(x,y+6,1,color);
  } else if (opponentEffect == 9) {
    for(int i=0;i<4;i++){int drop=(frame*2+i*7)%25; surface.drawLine(69+i*6,y-12+drop,67+i*6,y-9+drop,color);}
  } else if (opponentEffect == 10) {
    surface.drawLine(x-8,y-5,x-2,y+1,color); surface.drawLine(x+8,y-5,x+2,y+1,color);
    surface.drawLine(x-2,y+1,x-7,y+6,color); surface.drawLine(x+2,y+1,x+7,y+6,color);
  } else {
    surface.setTextSize(1); surface.setTextColor(color); surface.setCursor(70,24+bob); surface.print("OH NO");
  }
}

void advanceCelebration() {
  if (!celebrating) return;
  const unsigned long elapsed = millis() - celebrationStarted;
  if (!enabled || brightness == 0 || elapsed >= CELEBRATION_MS) {
    celebrating = false;
    displayedMatchup = "";
    lastRotate = millis();
    dirty = true;
    return;
  }
  const int frame = elapsed / 45;
  if (frame == celebrationFrame) return;
  celebrationFrame = frame;
  Adafruit_GFX &surface = incomingFrame.getBuffer() ? static_cast<Adafruit_GFX&>(incomingFrame) : *panel;
  const uint16_t white = 0xFFFF;
  const uint16_t gold = panel->color565(255, 190, 45);
  surface.fillScreen(0);
  surface.drawRect(0, 0, 96, 48, celebrationColor);
  if (opponentScore) {
    const int bar = std::min(96, int(elapsed * 96 / 700));
    surface.fillRect(0, 0, bar, 3, celebrationColor);
    surface.drawFastHLine(0, 44, 96, celebrationAccent);
    surface.setTextWrap(false); surface.setTextSize(1); surface.setTextColor(white);
    surface.setCursor(3, 7); surface.print("OPPONENT SCORES");
    drawTeamLogo(surface, celebrationTeam, 4, 20);
    surface.setCursor(29, 20); surface.print(celebrationTeam);
    surface.setTextSize(2); surface.setCursor(29, 29); surface.print(String("+") + celebrationPoints);
    drawOpponentReaction(surface, frame, celebrationAccent);
  } else if (elapsed < FLIGHT_MS && (celebrationEffect == 0 || celebrationEffect == 6)) {
    // The ball arrives between the uprights and above the crossbar.
    surface.fillRect(61, 7, 2, 23, gold);
    surface.fillRect(89, 7, 2, 23, gold);
    surface.fillRect(61, 28, 30, 2, gold);
    surface.fillRect(75, 30, 2, 14, gold);
    const float progress = float(elapsed) / FLIGHT_MS;
    const int ballX = -9 + int(85 * progress);
    const int ballY = 34 - int(16 * progress + 11 * sinf(progress * 3.14159f));
    for (int j = 1; j <= 3; ++j) surface.drawFastHLine(ballX - 8 - j * 5, ballY + j - 2, 5, celebrationColor);
    surface.fillEllipse(ballX, ballY, 8, 5, panel->color565(208, 101, 44));
    surface.drawFastHLine(ballX - 3, ballY, 7, white);
    for (int x = -2; x <= 2; x += 2) surface.drawFastVLine(ballX + x, ballY - 1, 3, white);
  } else if (elapsed < FLIGHT_MS && celebrationEffect == 1) {
    for (int x = 0; x < 96; x += 12) surface.drawLine(x, 32, x + 10, 47, celebrationColor);
    surface.drawFastVLine(70, 6, 36, gold);
    const int x = 5 + int(elapsed * 74 / FLIGHT_MS);
    const int y = x < 50 ? 27 : 27 - int(8 * sinf((x - 50) * 0.1f));
    surface.fillCircle(x + 7, y - 5, 3, white);
    surface.drawLine(x - 2, y + 3, x + 5, y - 2, celebrationColor);
    surface.drawLine(x + 3, y, x + 12, y - 2, gold);
    const int stride = int(4 * sinf(frame * 0.8f));
    if (x < 50) {
      surface.drawLine(x - 2, y + 3, x - 5 + stride, y + 9, white);
      surface.drawLine(x - 2, y + 3, x + 2 - stride, y + 9, white);
    } else {
      surface.drawLine(x - 2, y + 3, x - 10, y + 6 + stride / 2, white);
      surface.drawLine(x - 2, y + 3, x - 10, y + 1 - stride / 2, white);
    }
  } else {
    drawScoreBackdrop(surface, frame, celebrationAccent);
    surface.fillRect(6, 12, 84, 30, 0);
    surface.drawRect(6, 12, 84, 30, celebrationColor);
    drawTeamLogo(surface, celebrationTeam, 9, 15);
    surface.setTextWrap(false);
    surface.setTextSize(1);
    surface.setTextColor(white);
    surface.setCursor(30, 16);
    surface.print(celebrationTeam + " SCORE!");
    surface.setTextSize(2);
    surface.setTextColor(white);
    surface.setCursor(39, 25);
    surface.print(String("+") + celebrationPoints);
  }
  if (celebrationDemo) {
    surface.fillRect(3, 2, 25, 8, 0);
    surface.setTextSize(1);
    surface.setTextColor(white);
    surface.setCursor(3, 2);
    surface.print("DEMO");
  }
  if (incomingFrame.getBuffer()) panel->drawRGBBitmap(0, 0, incomingFrame.getBuffer(), 96, 48);
}
