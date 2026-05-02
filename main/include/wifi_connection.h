#pragma once

#include <cstdint>

// Connects to Wi-Fi using credentials stored in NVS
// Returns true if successfully connected within timeout_ms
bool connectWiFiFromNVS(uint32_t timeout_ms);

// Disconnects from Wi-Fi and cleans up resources
void disconnectWiFi();