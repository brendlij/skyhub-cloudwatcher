# ESP32-P4-ETH OTA Base

A small ESP-IDF 5.5.5 base template for the Waveshare ESP32-P4-ETH. It brings
up the board Ethernet interface with DHCP, serves a status page, and supports
safe browser-based OTA updates using ESP-IDF OTA APIs.

## Hardware

- Waveshare ESP32-P4-ETH
- ESP32-P4 v1.x, including v1.3
- 16 MB flash and 32 MB PSRAM
- 100 Mbps Ethernet with DHCP

The verified board configuration is stored in `sdkconfig.defaults`:

- pre-v3 ESP32-P4 support: `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y`
- IP101 PHY at address `1`
- MDC GPIO `31`, MDIO GPIO `52`, and PHY reset GPIO `51`
- custom partition table at offset `0x10000`

These values were preserved from the known-working Waveshare project. Do not
change them without validating against the board hardware.

## Requirements

- ESP-IDF 5.5.5
- ESP32-P4 v1.x compatible configuration
- A DHCP-enabled Ethernet network

## Build

```bash
idf.py set-target esp32p4
idf.py build
```

## First Flash

The initial firmware installation uses USB/serial:

```bash
idf.py -p COM4 flash monitor
```

## Web UI

After Ethernet obtains a DHCP address, open:

```text
http://<ESP32-IP>/
```

The page displays Ethernet link state, IP address, MAC address, gateway,
uptime, free heap, free PSRAM, and firmware version. The same data is available
as JSON at `GET /api/status`.

## OTA

The partition table contains two application slots: `ota_0` and `ota_1`.
The running firmware selects the other slot with
`esp_ota_get_next_update_partition()`, receives the uploaded `.bin` through
`POST /api/update`, validates it with `esp_ota_end()`, makes it bootable with
`esp_ota_set_boot_partition()`, responds to the browser, and then reboots.

After the first serial installation, upload
`build/esp32-p4-eth-ota-base.bin` through the Web UI to update over Ethernet.

## Project Layout

```text
main/                         Application entry point
components/ethernet/          Tested Waveshare EMAC/IP101 configuration and DHCP
components/webui/             HTTP UI and status API
components/ota/               ESP-IDF OTA upload implementation
partitions.csv                ota_0/ota_1 partition layout
sdkconfig.defaults            ESP32-P4 v1.x and board defaults
```
