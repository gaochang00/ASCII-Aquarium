# ASCII Aquarium Web Control V1

This branch adds a local-network control panel to the CYD v2.39 firmware.

## What is included

- A responsive browser dashboard served directly by the ESP32.
- Control of fish and bubble counts, manual feeding, and fish respawn.
- Visitor frequency controls for octopus, seahorse, snail, and jellyfish.
- Background style, gradient colour, rainbow and Auto Sky controls.
- Seaweed sway, length, and variation controls.
- Clock visibility, 12/24-hour display, style, and timezone selection.
- LCD brightness, RGB ambient light, ambient colour, rainbow mode, and saved light schedule.
- A live preview sampled from the actual TFT render sprite. The preview is 160 x 120 RGB565 and is refreshed approximately every 250 ms by the browser; actual update rate depends on Wi-Fi and render performance.

## Hardware and network

- Target board: ESP32 CYD / CYD2USB 2.8-inch board supported by the v2.39 sketch.
- The ESP32 must be connected to a trusted 2.4 GHz Wi-Fi network.
- The existing on-screen Wi-Fi panel is still used to enable Wi-Fi, scan for the network, and enter credentials.
- Once Wi-Fi connects, the firmware starts its HTTP server on port 80 and prints the device address to Serial:
  `[WEB] Control panel: http://<device-ip>/`
- Open that address from a phone or computer connected to the same local network.

## Build

1. Use Arduino IDE with the ESP32 board package already used for the v2.39 firmware.
2. Keep the repository's CYD TFT_eSPI setup files selected as documented in the main README.
3. Install/use the same dependencies as the original v2.39 sketch: TFT_eSPI and XPT2046_Touchscreen. `WebServer.h` is provided by the ESP32 Arduino core.
4. Open `ASCII_Aquarium_CYD/ASCII_Aquarium_CYD_2.39.ino`. Keep `WebControl.h` in the same sketch folder.
5. Compile for the standard CYD / CYD2USB target and upload over USB.
6. After boot, enable Wi-Fi from the touchscreen Wi-Fi panel. The web server becomes available after the device connects.

## API

- `GET /` — browser control panel
- `GET /api/status` — current control state as JSON
- `POST /api/control` — update one or more settings as form-urlencoded values
- `POST /api/action?action=feed` — start the existing feeding animation
- `POST /api/action?action=respawn` — randomize fish positions using the existing population logic
- `GET /api/frame` — latest 160 x 120 RGB565 preview frame; response includes `X-Frame-Id`

## Notes and limitations

- This is a local-LAN feature, not an Internet remote-access service. V1 has no login or password protection: anyone on the same reachable local network can open the page and control the aquarium. Use it only on a trusted private network, keep guest devices isolated, and do not expose port 80 to the public Internet.
- The current preview is sampled from the firmware's render buffer, not a camera or a separately generated browser animation. It is a reduced-resolution live preview rather than a full-resolution video stream.
- HTTP handling is synchronous in the Arduino WebServer loop. If preview polling affects animation smoothness on a particular board/network, reduce preview polling frequency in the page script or increase the frame-capture interval.
- The current V1 page controls the primary requested settings. Fine-grained Auto Sky colour slots, clock text colour/font/position, and individual light-schedule times remain available from the original touchscreen menus.
- Compile and test on the physical board before replacing the currently installed firmware. The repository branch is not a precompiled firmware release.
