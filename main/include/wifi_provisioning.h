#pragma once

// Starts BLE-based Wi-Fi provisioning and returns once credentials are stored.
// Returns true if credentials were received and saved to NVS.
bool runWiFiProvisioningBLE();

// Returns true if Wi-Fi credentials are already provisioned in NVS.
bool isWiFiProvisioned();