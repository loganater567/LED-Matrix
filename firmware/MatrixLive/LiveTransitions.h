#pragma once

// The HUB75 DMA refresh continues while each step reveals part of the next frame.
constexpr int PANEL_WIDTH = 96, PANEL_HEIGHT = 48;
constexpr int TRANSITION_STEPS = 32;
constexpr unsigned long STEP_MS = 35;
enum class Transition {
  SpinSwipe, RightSwipe, FallingBlocks, DiagonalSweep,
  CenterSplit, HorizontalBlinds, Checkerboard, TileDissolve, Count
};
constexpr int TRANSITION_COUNT = static_cast<int>(Transition::Count);

int scaleReveal(int position, int lastPosition) {
  return position * (TRANSITION_STEPS - 1) / lastPosition;
}

int revealStep(Transition effect, int x, int y) {
  switch (effect) {
    case Transition::SpinSwipe: {
      constexpr float fullTurn = 6.2831853f;
      float angle = atan2f(x - 47.5f, 23.5f - y);
      if (angle < 0) angle += fullTurn;
      return std::min(TRANSITION_STEPS - 1, int(angle * TRANSITION_STEPS / fullTurn));
    }
    case Transition::RightSwipe:
      return scaleReveal(x, PANEL_WIDTH - 1);
    case Transition::FallingBlocks: {
      constexpr uint8_t columnDelay[] = {0, 3, 1, 5, 2, 6, 4, 1, 5, 3, 7, 2};
      return scaleReveal(y / 6 + columnDelay[x / 8], 14);
    }
    case Transition::DiagonalSweep:
      return scaleReveal(x + 2 * (PANEL_HEIGHT - 1 - y), PANEL_WIDTH - 1 + 2 * (PANEL_HEIGHT - 1));
    case Transition::CenterSplit:
      return scaleReveal(x < PANEL_WIDTH / 2 ? PANEL_WIDTH / 2 - 1 - x : x - PANEL_WIDTH / 2, PANEL_WIDTH / 2 - 1);
    case Transition::HorizontalBlinds:
      return scaleReveal(y % 12, 11);
    case Transition::Checkerboard: {
      const int tileX = x / 12, tileY = y / 8;
      const int diagonal = (x % 12) + (y % 8);
      const int phaseOffset = ((tileX + tileY) % 2) ? 19 : 0;
      return scaleReveal(diagonal + phaseOffset, 37);
    }
    case Transition::TileDissolve: {
      // Hash each 4 × 4 tile so its reveal timing stays fixed for the whole transition.
      constexpr int tiles = (PANEL_WIDTH / 4) * (PANEL_HEIGHT / 4);
      const int tile = (y / 4) * (PANEL_WIDTH / 4) + x / 4;
      const uint32_t mixed = (uint32_t(tile) ^ 0x9E3779B9u) * 0x85EBCA6Bu;
      return scaleReveal((mixed ^ (mixed >> 16)) % tiles, tiles - 1);
    }
    case Transition::Count:
      break;
  }
  return 0;
}

GFXcanvas16 incomingFrame(PANEL_WIDTH, PANEL_HEIGHT);
uint8_t revealOrder[PANEL_WIDTH * PANEL_HEIGHT];
String displayedMatchup, pendingMatchup;
unsigned long transitionStarted = 0;
int shownStep = -1;
int nextEffect = 0;
bool transitioning = false;
bool refreshAfterTransition = false;

void drawBoard() {
  if (!ready) return;
  panel->setBrightness8(enabled ? brightness * 255 / 100 : 0);
  const String matchup = enabled && brightness > 0 && game >= 0 ? liveFeed.games[game].id : String();
  if (transitioning && layout == 3 && !matchup.isEmpty() && matchup == pendingMatchup) {
    // Finish the original reveal, then redraw any score or clock change.
    refreshAfterTransition = true;
    return;
  }
  transitioning = false;
  refreshAfterTransition = false;
  if (layout == 3 && !matchup.isEmpty() && !displayedMatchup.isEmpty() &&
      matchup != displayedMatchup && incomingFrame.getBuffer()) {
    renderBoard(incomingFrame);
    const auto effect = static_cast<Transition>(nextEffect);
    nextEffect = (nextEffect + 1) % TRANSITION_COUNT;
    for (int y = 0; y < PANEL_HEIGHT; ++y)
      for (int x = 0; x < PANEL_WIDTH; ++x)
        revealOrder[y * PANEL_WIDTH + x] = revealStep(effect, x, y);
    pendingMatchup = matchup;
    shownStep = -1;
    transitionStarted = millis();
    transitioning = true;
    return;
  }
  renderBoard(*panel);
  displayedMatchup = matchup;
}

void advanceTransition() {
  if (!transitioning) return;
  const int step = std::min(TRANSITION_STEPS - 1, int((millis() - transitionStarted) / STEP_MS));
  if (step <= shownStep) return;
  const uint16_t *pixels = incomingFrame.getBuffer();
  for (int y = 0; y < PANEL_HEIGHT; ++y) {
    for (int x = 0; x < PANEL_WIDTH; ++x) {
      const int index = y * PANEL_WIDTH + x;
      const int reveal = revealOrder[index];
      if (reveal > shownStep && reveal <= step) panel->drawPixel(x, y, pixels[index]);
    }
  }
  shownStep = step;
  if (step == TRANSITION_STEPS - 1) {
    displayedMatchup = pendingMatchup;
    transitioning = false;
    if (refreshAfterTransition) dirty = true;
  }
}
