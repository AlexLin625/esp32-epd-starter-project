#include "wifi_provisioning.h"

#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>

#include <cstdio>

#include <esp_event.h>
#include <esp_log.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <nvs_flash.h>

#include <wifi_provisioning/manager.h>
#include <wifi_provisioning/scheme_ble.h>

static const char *TAG = "wifi_prov";

static EventGroupHandle_t s_prov_event_group = nullptr;
static bool s_creds_received = false;

constexpr EventBits_t kProvDoneBit = BIT0;

static void stop_wifi_if_running() {
  esp_wifi_disconnect();
  esp_wifi_stop();
  esp_wifi_set_mode(WIFI_MODE_NULL);
}

static void prov_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data) {
  (void)arg;
  (void)event_data;

  if (event_base == WIFI_PROV_EVENT) {
    switch (event_id) {
    case WIFI_PROV_START:
      ESP_LOGI(TAG, "Provisioning started");
      break;
    case WIFI_PROV_CRED_RECV: {
      s_creds_received = true;
      ESP_LOGI(TAG, "Credentials received; stopping Wi-Fi and provisioning");
      stop_wifi_if_running();
      wifi_prov_mgr_stop_provisioning();
      break;
    }
    case WIFI_PROV_CRED_FAIL:
      s_creds_received = false;
      ESP_LOGE(TAG, "Provisioning failed");
      break;
    case WIFI_PROV_CRED_SUCCESS:
      ESP_LOGI(TAG, "Provisioning successful");
      break;
    case WIFI_PROV_END:
      if (s_prov_event_group != nullptr) {
        xEventGroupSetBits(s_prov_event_group, kProvDoneBit);
      }
      break;
    default:
      break;
    }
    return;
  }

  if (event_base == PROTOCOMM_TRANSPORT_BLE_EVENT) {
    switch (event_id) {
    case PROTOCOMM_TRANSPORT_BLE_CONNECTED:
      ESP_LOGI(TAG, "BLE transport connected");
      break;
    case PROTOCOMM_TRANSPORT_BLE_DISCONNECTED:
      ESP_LOGI(TAG, "BLE transport disconnected");
      break;
    default:
      break;
    }
  }
}

static void get_device_service_name(char *service_name, size_t max_len) {
  uint8_t mac[6] = {0};
  const char *prefix = "PROV_";
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(service_name, max_len, "%s%02X%02X%02X", prefix, mac[3], mac[4], mac[5]);
}

bool isWiFiProvisioned() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_LOGW(TAG, "NVS requires erase; reporting not provisioned");
    return false;
  }
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "nvs_flash_init failed: %d", err);
    return false;
  }

  err = esp_netif_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "esp_netif_init failed: %d", err);
    return false;
  }

  bool event_loop_created = false;
  err = esp_event_loop_create_default();
  if (err == ESP_OK) {
    event_loop_created = true;
  } else if (err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "event loop init failed: %d", err);
    return false;
  }

  bool created_sta_netif = false;
  esp_netif_t *sta_netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (sta_netif == nullptr) {
    sta_netif = esp_netif_create_default_wifi_sta();
    if (sta_netif == nullptr) {
      ESP_LOGE(TAG, "Failed to create default Wi-Fi STA netif");
      if (event_loop_created) {
        esp_event_loop_delete_default();
      }
      return false;
    }
    created_sta_netif = true;
  }

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));

  wifi_prov_mgr_config_t prov_config = {
      .scheme = wifi_prov_scheme_ble,
      .scheme_event_handler = WIFI_PROV_SCHEME_BLE_EVENT_HANDLER_FREE_BTDM,
  };
  ESP_ERROR_CHECK(wifi_prov_mgr_init(prov_config));

  bool provisioned = false;
  ESP_ERROR_CHECK(wifi_prov_mgr_is_provisioned(&provisioned));

  wifi_prov_mgr_deinit();
  esp_wifi_deinit();

  if (created_sta_netif && sta_netif != nullptr) {
    esp_netif_destroy_default_wifi(sta_netif);
    sta_netif = nullptr;
  }

  if (event_loop_created) {
    esp_event_loop_delete_default();
  }

  return provisioned;
}

bool runWiFiProvisioningBLE() {
  s_creds_received = false;

  ESP_LOGI(TAG, "Erasing NVS before provisioning");
  ESP_ERROR_CHECK(nvs_flash_erase());
  esp_err_t err = nvs_flash_init();
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "nvs_flash_init failed: %d", err);
    return false;
  }

  err = esp_netif_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "esp_netif_init failed: %d", err);
    return false;
  }

  bool event_loop_created = false;
  err = esp_event_loop_create_default();
  if (err == ESP_OK) {
    event_loop_created = true;
  } else if (err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "event loop init failed: %d", err);
    return false;
  }

  s_prov_event_group = xEventGroupCreate();
  if (s_prov_event_group == nullptr) {
    ESP_LOGE(TAG, "Failed to create event group");
    return false;
  }

  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_PROV_EVENT, ESP_EVENT_ANY_ID,
                                             &prov_event_handler, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_register(PROTOCOMM_TRANSPORT_BLE_EVENT,
                                             ESP_EVENT_ANY_ID,
                                             &prov_event_handler, nullptr));

  bool created_sta_netif = false;
  esp_netif_t *sta_netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (sta_netif == nullptr) {
    sta_netif = esp_netif_create_default_wifi_sta();
    if (sta_netif == nullptr) {
      ESP_LOGE(TAG, "Failed to create default Wi-Fi STA netif");
      esp_event_handler_unregister(WIFI_PROV_EVENT, ESP_EVENT_ANY_ID,
                                   &prov_event_handler);
      esp_event_handler_unregister(PROTOCOMM_TRANSPORT_BLE_EVENT,
                                   ESP_EVENT_ANY_ID, &prov_event_handler);
      if (event_loop_created) {
        esp_event_loop_delete_default();
      }
      vEventGroupDelete(s_prov_event_group);
      s_prov_event_group = nullptr;
      return false;
    }
    created_sta_netif = true;
  }

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

  wifi_prov_mgr_config_t prov_config = {
      .scheme = wifi_prov_scheme_ble,
      .scheme_event_handler = WIFI_PROV_SCHEME_BLE_EVENT_HANDLER_FREE_BTDM,
  };
  ESP_ERROR_CHECK(wifi_prov_mgr_init(prov_config));

  bool provisioned = false;
  ESP_ERROR_CHECK(wifi_prov_mgr_is_provisioned(&provisioned));
  if (provisioned) {
    ESP_LOGI(TAG, "Already provisioned");
    wifi_prov_mgr_deinit();
    stop_wifi_if_running();
    esp_wifi_deinit();
    esp_event_handler_unregister(WIFI_PROV_EVENT, ESP_EVENT_ANY_ID,
                                 &prov_event_handler);
    esp_event_handler_unregister(PROTOCOMM_TRANSPORT_BLE_EVENT, ESP_EVENT_ANY_ID,
                                 &prov_event_handler);
    if (event_loop_created) {
      esp_event_loop_delete_default();
    }
    vEventGroupDelete(s_prov_event_group);
    s_prov_event_group = nullptr;
    return true;
  }

  char service_name[16] = {0};
  get_device_service_name(service_name, sizeof(service_name));

  wifi_prov_security_t security = WIFI_PROV_SECURITY_1;
  const char *pop = "abcd1234";
  wifi_prov_security1_params_t *sec_params = (wifi_prov_security1_params_t *)pop;

  ESP_ERROR_CHECK(wifi_prov_mgr_disable_auto_stop(1000));
  ESP_ERROR_CHECK(wifi_prov_mgr_start_provisioning(security, (const void *)sec_params,
                                                   service_name, nullptr));

  ESP_LOGI(TAG, "BLE provisioning started, service name: %s", service_name);

  xEventGroupWaitBits(s_prov_event_group, kProvDoneBit, pdTRUE, pdTRUE,
                      portMAX_DELAY);

  wifi_prov_mgr_deinit();
  stop_wifi_if_running();
  esp_wifi_deinit();

  if (created_sta_netif && sta_netif != nullptr) {
    esp_netif_destroy_default_wifi(sta_netif);
    sta_netif = nullptr;
  }

  esp_event_handler_unregister(WIFI_PROV_EVENT, ESP_EVENT_ANY_ID,
                               &prov_event_handler);
  esp_event_handler_unregister(PROTOCOMM_TRANSPORT_BLE_EVENT, ESP_EVENT_ANY_ID,
                               &prov_event_handler);

  if (event_loop_created) {
    esp_event_loop_delete_default();
  }

  vEventGroupDelete(s_prov_event_group);
  s_prov_event_group = nullptr;

  return s_creds_received;
}