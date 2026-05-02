#include "sync_time.h"

const char *tag = "sntp_time_sync";

bool sntpSyncTime() {
  // Check if Wi-Fi is provisioned
  if (!isWiFiProvisioned()) {
    ESP_LOGW(tag, "Credential is not config");
    return false;
  }

  connectWiFiFromNVS(10000);
  ESP_LOGI(tag, "Connected to Wi-Fi, starting SNTP time sync");

  // set sntp config
  esp_sntp_config_t config =
      ESP_NETIF_SNTP_DEFAULT_CONFIG("cn.pool.ntp.org");
  config.smooth_sync = false;
  config.start = true;

  auto start_mills = millis();

  esp_netif_sntp_init(&config);
  auto ret = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(60000));
  esp_sntp_stop();

  ESP_LOGI(tag, "Time sync took %u ms", millis() - start_mills);

  disconnectWiFi();
  ESP_LOGI(tag, "Disconnected from Wi-Fi after time sync");
  return ret == ESP_OK || ret == ESP_ERR_NOT_FINISHED; // <-- synced, but in smooth sync progress
}