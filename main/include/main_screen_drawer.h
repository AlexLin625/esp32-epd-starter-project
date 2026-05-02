#pragma once

#include "display_config.h"
#include "Adafruit_GFX.h"
#include "GxEPD2.h"
#include <epd/GxEPD2_290_T94_V2.h>
#include <Fonts/FreeSerif9pt7b.h>

class MainScreenDrawer {
public:
    MainScreenDrawer();
    
    // Draw content to the display
    void draw(const char* text);
    
    // Get the bitmap buffer for the display
    uint8_t* getBitmap();

private:
    GFXcanvas1 canvas;
};