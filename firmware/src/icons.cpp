#include "icons.h"

#include <cmath>

namespace {

constexpr float kPi = 3.14159265358979323846f;

int imax(int a, int b) { return a > b ? a : b; }

// Pillow's ellipse/line "width=" draws a solid, non-antialiased stroke.
// TFT_eSPI's drawWideLine anti-aliases (alpha-blends fg/bg), which doesn't
// have a well-defined result on the E1001's 1-bit monochrome buffer,  so
// thick strokes here are filled solid quads (two triangles) instead.
void fillThickLine(EPaper &gfx, float x1, float y1, float x2, float y2, float width, uint32_t color) {
  float dx = x2 - x1, dy = y2 - y1;
  float len = sqrtf(dx * dx + dy * dy);
  if (len < 0.001f) return;
  float ux = -dy / len * (width / 2.0f);
  float uy = dx / len * (width / 2.0f);
  gfx.fillTriangle((int)(x1 + ux), (int)(y1 + uy), (int)(x1 - ux), (int)(y1 - uy), (int)(x2 + ux), (int)(y2 + uy),
                    color);
  gfx.fillTriangle((int)(x1 - ux), (int)(y1 - uy), (int)(x2 + ux), (int)(y2 + uy), (int)(x2 - ux), (int)(y2 - uy),
                    color);
}

}  // namespace

void vehicleBadge(EPaper &gfx, const Rect &rect, int radius) {
  gfx.fillRoundRect(rect.x, rect.y, rect.w, rect.h, radius, TFT_BLACK);

  float padX = rect.w * 0.22f;
  float padTop = rect.h * 0.22f;
  float padBottom = rect.h * 0.30f;
  float bx0 = rect.x + padX;
  float by0 = rect.y + padTop;
  float bx1 = rect.right() - padX;
  float by1 = rect.bottom() - padBottom;
  gfx.fillRoundRect((int)bx0, (int)by0, (int)(bx1 - bx0), (int)(by1 - by0), (int)(rect.w * 0.12f), TFT_WHITE);

  float divX = bx0 + (bx1 - bx0) * 0.32f;
  fillThickLine(gfx, divX, by0 + 2, divX, by1 - 2, 2, TFT_BLACK);

  float wheelR = rect.w * 0.09f;
  float wheelY = by1;
  float fracs[2] = {0.28f, 0.72f};
  for (float frac : fracs) {
    float wx = bx0 + (bx1 - bx0) * frac;
    gfx.fillCircle((int)wx, (int)wheelY, (int)wheelR, TFT_BLACK);
  }
}

void pinIcon(EPaper &gfx, int x, int y, int w, int h) {
  int circleD = w;
  int cx = x + w / 2;
  int circleCy = y + circleD / 2;
  gfx.fillCircle(cx, circleCy, circleD / 2, TFT_BLACK);

  int neckY = y + (int)(circleD * 0.55f);
  gfx.fillTriangle(x, neckY, x + w, neckY, cx, y + h, TFT_BLACK);

  int holeR = (int)(w * 0.22f);
  int holeCy = y + (int)(circleD * 0.42f);
  gfx.fillCircle(cx, holeCy, holeR, TFT_WHITE);
}

void checkCircle(EPaper &gfx, int x, int y, int size) {
  gfx.fillCircle(x + size / 2, y + size / 2, size / 2, TFT_BLACK);
  int stroke = imax(2, (int)roundf(size * 0.13f));
  float x1 = x + size * 0.22f, y1 = y + size * 0.52f;
  float x2 = x + size * 0.42f, y2 = y + size * 0.72f;
  float x3 = x + size * 0.80f, y3 = y + size * 0.28f;
  fillThickLine(gfx, x1, y1, x2, y2, stroke, TFT_WHITE);
  fillThickLine(gfx, x2, y2, x3, y3, stroke, TFT_WHITE);
}

void infoIcon(EPaper &gfx, int x, int y, int size) {
  gfx.fillCircle(x + size / 2, y + size / 2, size / 2, TFT_WHITE);
  int cx = x + size / 2;
  int dotR = imax(1, (int)(size * 0.09f));
  int dotCy = y + (int)(size * 0.22f);
  gfx.fillCircle(cx, dotCy, dotR, TFT_BLACK);
  int stemW = (int)(size * 0.16f);
  int stemY0 = y + (int)(size * 0.40f);
  int stemY1 = y + (int)(size * 0.78f);
  gfx.fillRoundRect(cx - stemW / 2, stemY0, stemW, stemY1 - stemY0, stemW / 2, TFT_BLACK);
}

void sunIcon(EPaper &gfx, int x, int y, int size) {
  float cx = x + size / 2.0f, cy = y + size / 2.0f;
  float r = size * 0.28f;
  int ringWidth = imax(2, (int)roundf(size * 0.08f));
  gfx.fillCircle((int)cx, (int)cy, (int)r, TFT_BLACK);
  float innerR = r - ringWidth;
  if (innerR > 0) {
    gfx.fillCircle((int)cx, (int)cy, (int)innerR, TFT_WHITE);
  }

  float rayInner = r + size * 0.08f;
  float rayOuter = rayInner + size * 0.16f;
  for (int angleDeg = 0; angleDeg < 360; angleDeg += 45) {
    float angle = angleDeg * kPi / 180.0f;
    float lx1 = cx + cosf(angle) * rayInner, ly1 = cy + sinf(angle) * rayInner;
    float lx2 = cx + cosf(angle) * rayOuter, ly2 = cy + sinf(angle) * rayOuter;
    fillThickLine(gfx, lx1, ly1, lx2, ly2, ringWidth, TFT_BLACK);
  }
}
