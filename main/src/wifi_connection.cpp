#include "wifi_connection.h"

#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>

#include <esp_event.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <nvs_flash.h>

static const char *TAG = "wifi_conn";

static EventGroupHandle_t s_wifi_event_group = nullptr;
static esp_event_handler_instance_t s_instance_any_id;
static esp_event_handler_instance_t s_instance_got_ip;
static bool s_event_loop_created = false;
static bool s_wifi_inited = false;
static esp_netif_t *s_sta_netif = nullptr;
static int s_retry_num = 0;

constexpr EventBits_t kWifiConnectedBit = BIT0;
constexpr EventBits_t kWifiFailBit = BIT1;
constexpr int kMaxRetries = 5;

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data) {
  (void)arg;
  (void)event_data;

  if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
    esp_wifi_connect();
  } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
    if (s_retry_num < kMaxRetries) {
      s_retry_num++;
      ESP_LOGI(TAG, "Retrying Wi-Fi connection (%d/%d)", s_retry_num, kMaxRetries);
      esp_wifi_connect();
    } else if (s_wifi_event_group != nullptr) {
      xEventGroupSetBits(s_wifi_event_group, kWifiFailBit);
    }
  } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    ip_event_got_ip_t *event = static_cast<ip_event_got_ip_t *>(event_data);
    ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
    s_retry_num = 0;
    if (s_wifi_event_group != nullptr) {
      xEventGroupSetBits(s_wifi_event_group, kWifiConnectedBit);
    }
  }
}

static bool load_sta_config_from_nvs() {
  wifi_config_t cfg = {};
  esp_err_t err = esp_wifi_get_config(WIFI_IF_STA, &cfg);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "esp_wifi_get_config failed: %d", err);
    return false;
  }
  if (cfg.sta.ssid[0] == '\0') {
    ESP_LOGW(TAG, "No Wi-Fi credentials in NVS");
    return false;
  }
  return true;
}

bool connectWiFiFromNVS(uint32_t timeout_ms) {
  if (s_wifi_inited) {
    ESP_LOGI(TAG, "Wi-Fi already initialized");
    return true;
  }

  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_LOGW(TAG, "NVS needs erase; Wi-Fi credentials unavailable");
    return false;
  }
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "nvs_flash_init failed: %d", err);
    return false;
  }

  err = esp_netif_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "esp_netif_init failed: %d", err);
    return false;
  }

  err = esp_event_loop_create_default();
  if (err == ESP_OK) {
    s_event_loop_created = true;
  } else if (err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "event loop init failed: %d", err);
    return false;
  }

  if (s_wifi_event_group == nullptr) {
    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == nullptr) {
      ESP_LOGE(TAG, "Failed to create event group");
      return false;
    }
  }

  ESP_ERROR_CHECK(esp_event_handler_instance_register(
      WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, nullptr, &s_instance_any_id));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(
      IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, nullptr, &s_instance_got_ip));

  if (s_sta_net  if == nullptr) {
    s_sta_netif = esp_netif_create_default_wifi_sta();
  }

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));
  s_wifi_inited = true;

  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

  if (!load_sta_config_from_nvs()) {
    disconnectWiFi();
    return false;
  }

  s_retry_num = 0;
  ESP_ERROR_CHECK(esp_wifi_start());

  EventBits_t bits = xEventGroupWaitBits(
      s_wifi_event_group, kWifiConnectedBit | kWifiFailBit, pdTRUE, pdFALSE,
      pdMS_TO_TICKS(timeout_ms));

  if (bits & kWifiConnectedBit) {
    return true;
  }

  ESP_LOGW(TAG, "Wi-Fi connect timeout or failed");
  return false;
}

void disconnectWiFi() {
  if (!s_wifi_inited) {
    return;
  }

  esp_wifi_disconnect();
  esp_wifi_stop();
  esp_wifi_deinit();
  s_wifi_inited = false;

  esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, s_instance_any_id);
  esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, s_instance_got_ip);

  if (s_wifi_event_group != nullptr) {
    vEventGroupDelete(s_wifi_event_group);
    s_wifi_event_group = nullptr;
  }

  if (s_sta_netif != nullptr) {
    esp_netif_destroy_default_wifi(s_sta_netif);
    s_sta_netif = nullptr;
  }

  if (s_event_loop_created) {
    esp_event_loop_delete_default();
    s_event_loop_created = false;
  }
}