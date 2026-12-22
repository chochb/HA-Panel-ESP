# HA Panel ESP

ESPHome/LVGL firmware that turns ESP32 touch displays into HA Panel displays.
The [HA Panel integration](https://github.com/chochb/HA-Panel-Integration) translates a Home Assistant
dashboard into a layout and sends it to the display at runtime – no rebuild when the dashboard changes.

> Status: beta (experimental). Tested on the virtual display; the Guition board file builds but is not yet tested on real hardware – reports welcome.

## How it works
- `components/hapanel_display` – builds pages and tiles at runtime from layout JSON
  (API action `layout`), shows states (API action `state`), sends taps as event `esphome.hapanel_esp_action`.
- `common/hapanel.yaml` – shared part of every board (fonts, LVGL, API actions, "Layout" diagnostic sensor).
- `boards/` – one file per display. `host-480.yaml` = virtual 480×480 display (ESPHome `host` + SDL).
- The ESPHome device needs "Allow the device to perform Home Assistant actions" enabled.

## Supported boards
| Board | File | Firmware |
|---|---|---|
| Guition ESP32-S3-4848S040 (4", 480×480, touch) | `boards/guition-4848s040.yaml` | `hapanel-esp-guition-4848s040.factory.bin` |

## Install
1. Download `hapanel-esp-<board>.factory.bin` from the [latest release](https://github.com/chochb/HA-Panel-ESP/releases).
2. Flash it over USB at offset 0x0, e.g. with [ESPHome Web](https://web.esphome.io) (*Install* › choose the file) or
   `esptool.py --chip esp32s3 write_flash 0x0 hapanel-esp-<board>.factory.bin`.
3. Connect the display to your Wi-Fi: right after flashing via ESPHome Web / Improv, or through the access point
   *HA Panel ESP* (captive portal).
4. Home Assistant discovers it as an ESPHome device. Add it and enable *Allow the device to perform Home Assistant actions*.
5. Open *HA Panel › ESP displays* in Home Assistant and choose a dashboard.

Updates come as images over the air (`hapanel-esp-<board>.ota.bin`); the firmware also offers a *Firmware* update entity.

## Build
CI (`.github/workflows/build.yml`) compiles every board with ESPHome; a tag `v*` attaches the images and a
manifest per board to the release. Locally: `esphome compile boards/<board>.yaml`.

## Virtual display
`virtual/` holds a Docker image (ESPHome + SDL + Xvfb) that compiles `boards/host-480.yaml` and runs it.
Add it to Home Assistant as an ESPHome device (host of the container, port 6053).
`tools/send_layout.py` sends a test layout (`test/layout.json`) without Home Assistant.

## License
MIT
