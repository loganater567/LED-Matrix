// Logan's single Waveshare 96x48 V2 (24S-A1) perfboard test.
// Uses the bundled Waveshare driver, not a separate HUB75 library.
#include "ESP32-HUB75-MatrixPanel-I2S-DMA.h"

MatrixPanel_I2S_DMA *display = nullptr;
bool ready = false;
constexpr uint8_t BRIGHTNESS = 20; // 0..255: start dim.

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("96x48 V2 / SM5368 hardware test");
  HUB75_I2S_CFG cfg(96, 48, 1);
  // Swap logical R/B to match the observed V2 panel color order.
  // Physical perfboard wiring stays unchanged.
  cfg.gpio.r1 = 6;
  cfg.gpio.g1 = 5;
  cfg.gpio.b1 = 4;
  cfg.gpio.r2 = 9;
  cfg.gpio.g2 = 8;
  cfg.gpio.b2 = 7;
  cfg.gpio.a = 10;
  cfg.gpio.b = 11;
  cfg.gpio.c = 12;
  cfg.gpio.d = -1; // V2 uses ABC only. J1 pin 12 left open.
  cfg.gpio.e = -1; // J1 pin 8 left open.
  cfg.gpio.clk = 15;
  cfg.gpio.lat = 16;
  cfg.gpio.oe = 17;
  cfg.driver = HUB75_I2S_CFG::SHIFTREG;
  cfg.line_decoder = HUB75_I2S_CFG::SM5368;
  cfg.i2sspeed = HUB75_I2S_CFG::HZ_16M;
  cfg.clkphase = false;
  cfg.min_refresh_rate = 240;
  display = new MatrixPanel_I2S_DMA(cfg);
  if (!display->begin()) {
    Serial.println("ERROR: matrix initialization failed.");
    return;
  }
  display->setBrightness8(BRIGHTNESS);
  display->clearScreen();
  display->setTextWrap(false);
  display->setTextSize(1);
  ready = true;
}

void loop() {
  if (!ready) { delay(1000); return; }
  const uint16_t red = display->color565(255,0,0);
  const uint16_t green = display->color565(0,255,0);
  const uint16_t blue = display->color565(0,0,255);
  const uint16_t white = display->color565(255,255,255);
  const uint16_t colors[] = {red, green, blue};
  const char *names[] = {"RED", "GREEN", "BLUE"};
  for (int i=0;i<3;i++) {
    Serial.println(names[i]);
    display->fillScreen(colors[i]);
    display->setTextColor(0);
    display->setCursor(3,3);
    display->print(names[i]);
    delay(2000);
  }
  // Border and corner labels reveal missing rows and orientation errors.
  display->clearScreen();
  display->drawRect(0,0,96,48,white);
  display->setTextColor(white);
  display->setCursor(2,2); display->print("TL");
  display->setCursor(82,2); display->print("TR");
  display->setCursor(2,38); display->print("BL");
  display->setCursor(82,38); display->print("BR");
  display->setCursor(27,13); display->print("96 x 48");
  display->setCursor(18,25); display->print("V2 SM5368");
  Serial.println("Border and corner labels");
  delay(4000);
  // Exactly one illuminated row walks from top to bottom.
  Serial.println("Row scan: 0 through 47");
  for (int y=0;y<48;y++) {
    display->clearScreen();
    display->drawFastHLine(0,y,96,green);
    delay(100);
  }
}
