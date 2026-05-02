# ESP32 E-Paper Starter Project

This is a starter project for ESP32-based applications that combine Wi-Fi provisioning via BLE, internet time synchronization, and e-paper display functionality. It provides a minimal but functional base for similar projects.

## Features

- Wi-Fi provisioning using Bluetooth Low Energy (BLE)
- Internet connectivity with stored credentials
- Time synchronization via SNTP
- E-paper display driver integration
- Simple text display on e-paper screen

## Hardware Requirements

- ESP32 development board
- 2.9" e-paper display (GxEPD2_290_T94_V2)

## Dependencies

This project uses the following components:

- esp_wifi_provisioning
- esp_netif
- esp_hw_support
- esp_system
- esp_event
- esp_sntp
- Adafruit_GFX
- GxEPD2

These dependencies are managed through ESP-IDF's component manager.

## Setup Instructions

1. Clone this repository
2. Install ESP-IDF if you haven't already
3. Configure your ESP-IDF environment
4. Build and flash the project to your ESP32 board

## Usage

1. After flashing, the ESP32 will start in provisioning mode if no Wi-Fi credentials are stored
2. Use a BLE-capable device (smartphone, tablet) to connect to the ESP32 and provide Wi-Fi credentials
3. Once provisioned, the device will connect to Wi-Fi and synchronize time
4. A "Hello, World!" message will be displayed on the e-paper screen

## Project Structure

```
starter-project/
├── main/
│   ├── CMakeLists.txt
│   ├── idf_component.yml
│   ├── main.cpp                 # Main application entry point
│   ├── include/
│   │   ├── wifi_provisioning.h  # Wi-Fi provisioning declarations
│   │   ├── wifi_connection.h    # Wi-Fi connection declarations
│   │   ├── sync_time.h          # Time synchronization declarations
│   │   ├── display_config.h     # Display configuration
│   │   └── main_screen_drawer.h # Display content drawing
│   └── src/
│       ├── wifi_provisioning.cpp  # Wi-Fi provisioning implementation
│       ├── wifi_connection.cpp    # Wi-Fi connection implementation
│       ├── sync_time.cpp          # Time synchronization implementation
│       ├── main_screen_drawer.cpp # Display content drawing implementation
├── components/
│   ├── Adafruit_BusIO_adapter/
│   ├── Adafruit_GFX_Library_adapter/
│   └── GxEPD2_adapter/
├── CMakeLists.txt
├── partitions.csv
└── sdkconfig
```

## Customization

To customize this starter project for your specific needs:

1. Modify `main.cpp` to change the application flow
2. Update `main_screen_drawer.cpp` to change the display content and layout
3. Adjust pin configurations in `main.cpp` to match your hardware setup
4. Add additional functionality in the respective source files

## License

This project is licensed under the MIT License - see the LICENSE file for details.