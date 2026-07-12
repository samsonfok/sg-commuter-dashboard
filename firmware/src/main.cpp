#include <Arduino.h>
#include <TFT_eSPI.h>

#include "dashboard_data.h"
#include "layout.h"
#include "widgets/buses.h"
#include "widgets/clock.h"
#include "widgets/mrt.h"
#include "widgets/weather.h"

EPaper epaper;

void setup() {
  Layout layout = buildLayout(MOCK_STOPS, MOCK_STOPS_COUNT);

  epaper.begin();
  epaper.fillScreen(TFT_WHITE);

  // 2px outer border: two concentric 1px rects, matching Python's
  // BORDER_WIDTH=2 (TFT_eSPI's drawRect has no stroke-width parameter).
  epaper.drawRect(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, TFT_BLACK);
  epaper.drawRect(1, 1, CANVAS_WIDTH - 2, CANVAS_HEIGHT - 2, TFT_BLACK);
  epaper.drawLine(layout.divider.x1, layout.divider.y1, layout.divider.x2, layout.divider.y2, TFT_BLACK);

  renderBuses(epaper, layout);
  renderClock(epaper, layout.clock, layout.date);
  renderMrt(epaper, layout.mrtDividerY, layout.mrtHeader, layout.mrtRows, MOCK_LINES, MOCK_LINES_COUNT);
  renderWeather(epaper, layout.weatherDividerY, layout.weather, MOCK_WEATHER);

  epaper.update();
}

void loop() {
}
