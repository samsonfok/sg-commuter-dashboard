#include <Arduino.h>
#include <TFT_eSPI.h>

EPaper epaper;

void setup() {
  epaper.begin();
  epaper.fillScreen(TFT_WHITE);
  epaper.setTextColor(TFT_BLACK, TFT_WHITE);

  epaper.drawRect(0, 0, epaper.width(), epaper.height(), TFT_BLACK);

  epaper.setTextSize(3);
  epaper.drawString("SG COMMUTER", 20, 20);

  epaper.setTextSize(2);
  epaper.drawString("Initializing...", 20, 80);

  epaper.update();
}

void loop() {
}
