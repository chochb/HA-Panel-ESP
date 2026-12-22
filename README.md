# HA Panel ESP

ESPHome/LVGL firmware that turns ESP32 touch displays into HA Panel displays.
The [HA Panel integration](https://github.com/chochb/HA-Panel-Integration) translates a Home Assistant
dashboard into a layout and sends it to the display at runtime – no rebuild when the dashboard changes.

> Status: early development. Only the virtual display is tested so far; no hardware board file yet.

## How it works
- `components/hapanel_display` – builds pages and tiles at runtime from layout JSON
  (API action `layout`), shows states (API action `state`), sends taps as event `esphome.hapanel_esp_action`.
- `common/hapanel.yaml` – shared part of every board (fonts, LVGL, API actions, "Layout" diagnostic sensor).
- `boards/` – one file per display. `host-480.yaml` = virtual 480×480 display (ESPHome `host` + SDL).
- The ESPHome device needs "Allow the device to perform Home Assistant actions" enabled.

## Virtual display
`virtual/` holds a Docker image (ESPHome + SDL + Xvfb) that compiles `boards/host-480.yaml` and runs it.
Add it to Home Assistant as an ESPHome device (host of the container, port 6053).
`tools/send_layout.py` sends a test layout (`test/layout.json`) without Home Assistant.

## License
MIT
