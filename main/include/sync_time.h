#pragma once

#include "esp32-hal.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "wifi_connection.h"
#include "wifi_provisioning.h"

// Synchronize time using SNTP
// Returns true if time was successfully synchronized
bool sntpSyncTime();