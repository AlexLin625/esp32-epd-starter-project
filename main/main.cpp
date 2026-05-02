#include "wifi_provisioning.h"
#include "sync_time.h"
#include "display_config.h"
#include "main_screen_drawer.h"
#include "Adafruit_GFX.h"
#include "GxEPD2.h"
#include <epd/GxEPD2_290_T94_V2.h>
#include <Arduino.h>
#include <SPI.h>
#include <ctime>

constexpr uint32_t kEpdSpiFreqHz = 40 * 1000 * 1000;

// Bind e-paper SPI to the selected host (SPI2 by default, override with
// -DEPD_SPI_HOST=SPI3_HOST)
static SPIClass epdSPI(FSPI);

static GxEPD2_290_T94_V2 epd(/*CS=*/5, /*DC=*/17,
                             /*RST=*/16,
                             /*BUSY=*/4);

enum class RefreshMode { Full, Partial };

static void pushFrame(const uint8_t *buffer, RefreshMode mode) {
  if (mode == RefreshMode::Full) {
    epd.writeImageForFullRefresh(buffer, 0, 0, kEpdWidth, kEpdHeight);
    epd.refresh(false);
    if (epd.hasFastPartialUpdate) {
      epd.writeImageAgain(buffer, 0, 0, kEpdWidth, kEpdHeight);
    }
    epd.powerOff();
    return;
  }

  epd.writeImage(buffer, 0, 0, kEpdWidth, kEpdHeight);
  epd.refresh(0, 0, kEpdWidth, kEpdHeight);
  if (epd.hasFastPartialUpdate) {
    epd.writeImageAgain(buffer, 0, 0, kEpdWidth, kEpdHeight);
  }
}

void setup() {
  Serial.begin(115200);
  initArduino();
  
  // Initialize display
  epd.selectSPI(epdSPI, SPISettings(kEpdSpiFreqHz, MSBFIRST, SPI_MODE0));
  epd.init(kEpdSpiFreqHz, true, 2, false);

  // Check if already provisioned
  if (!isWiFiProvisioned()) {
    Serial.println("Starting Wi-Fi provisioning...");
    
    // Run Wi-Fi provisioning
    if (runWiFiProvisioningBLE()) {
      Serial.println("Wi-Fi provisioning successful");
    } else {
      Serial.println("Wi-Fi provisioning failed");
      return;
    }
  } else {
    Serial.println("Already provisioned");
  }

  // Connect to Wi-Fi and sync time
  if (sntpSyncTime()) {
    Serial.println("Time synchronized successfully");
  } else {
    Serial.println("Time synchronization failed");
    return;
  }

  // Display a message
  MainScreenDrawer drawer;
  drawer.draw("Hello, World!");
  pushFrame(drawer.getBitmap(), RefreshMode::Full);
  
  Serial.println("Setup complete");
}

void loop() {
  // Nothing to do here
  delay(1000);
}