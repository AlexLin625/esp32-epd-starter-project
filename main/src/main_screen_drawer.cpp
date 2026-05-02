#include "main_screen_drawer.h"
#include "display_config.h"
#include "Adafruit_GFX.h"
#include "GxEPD2.h"
#include <epd/GxEPD2_290_T94_V2.h>
#include <Fonts/FreeSerif9pt7b.h>

MainScreenDrawer::MainScreenDrawer() : canvas(kEpdWidth, kEpdHeight) {
  canvas.setRotation(kEpdRotation);
}

void MainScreenDrawer::draw(const char* text) {
  const int canvasW = canvas.width();
  const int canvasH = canvas.height();

  canvas.fillScreen(1);
  canvas.setTextColor(0);
  canvas.setFont(&FreeSerif9pt7b);

  // Calculate text position to center it on the display
  int16_t x1, y1;
  uint16_t textWidth, textHeight;
  canvas.getTextBounds(text, 0, 0, &x1, &y1, &textWidth, &textHeight);
  
  int x = (canvasW - textWidth) / 2;
  int y = (canvasH + textHeight) / 2;
  
  canvas.setCursor(x, y);
  canvas.print(text);
}

uint8_t* MainScreenDrawer::getBitmap() { 
  return canvas.getBuffer(); 
}