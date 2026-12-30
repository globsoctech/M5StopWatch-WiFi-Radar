# Wi-Fi Radar for M5Stack StopWatch

**Find the strongest 2.4 GHz signal on a walk through your home.** Listen for faster beeps as you approach a better spot, then compare download and upload speeds while standing still.

**v1.1 · ESP32-S3 · English / Polski · [globsoctech.com](https://globsoctech.com)**

[Polska instrukcja](README.pl.md) · [Installation](#installation) · [Controls](#controls) · [Privacy](#privacy)

| Signal meter | Walking map | Speed test |
|:---:|:---:|:---:|
| ![Signal in dBm](docs/meter-en.png) | ![Walking map and best tile](docs/map-en.png) | ![Download and upload on the watch](docs/speed-en.png) |

The screenshots come from the firmware renderer with sample data. The firmware has compiled for ESP32-S3. On-device testing of Wi-Fi, audio, motion tracking and speed tests is still needed. This is an independent community project.

## What you can measure

- **Signal strength.** Choose a visible 2.4 GHz network. The meter shows smoothed RSSI in dBm, a changing ring, a trend arrow, recent readings and battery status. A reading of −45 dBm is stronger than −75 dBm.
- **Audio guidance.** The closer the reading gets to −40 dBm, the higher and more frequent the optional beeps become. The arrow indicates change over time.
- **Coverage by location.** The accelerometer and gyroscope estimate steps and turns. Each cell represents roughly one step. Blue marks your estimated position. Gold marks the strongest averaged cell with at least two samples. Empty cells have no measurement.
- **Transfer speed.** Run a short, separate HTTPS test at a chosen spot. It measures what the watch achieves, including protocol and hardware limits. A stronger signal does not guarantee higher throughput.

## Installation

Use the **M5Stack StopWatch C152** with 16 MB flash, 8 MB PSRAM and a USB data cable. Flashing replaces the installed firmware. Keep the watch connected until the operation completes.

1. Download **Code → Download ZIP** and extract it. Open the folder containing `platformio.ini` in VS Code with the PlatformIO IDE extension. Alternatively, install PlatformIO Core and run the commands below from that folder. Git is needed for the pinned M5 libraries.
2. Run `pio device list`. Identify the serial port by unplugging and reconnecting the watch. Close any open serial monitors. Replace `PORT` with the actual port, such as `COM5` or `/dev/cu.usbmodem101`.
3. Back up the full device first. In a Python environment with esptool 5 installed, use a new, private filename **outside the repository**. Run the commands individually and stop if any fails. On Windows the Python command may be `py`.
   
   ```sh
   python -m esptool --chip esp32s3 --port PORT flash-id
   python -m esptool --chip esp32s3 --port PORT read-flash 0 0x1000000 ../watch-backup.bin
   python -m esptool --chip esp32s3 --port PORT verify-flash 0 ../watch-backup.bin
   ```
   
   Confirm the reported flash size is 16 MB before proceeding. Do not use this procedure on encrypted or secure-boot devices. A backup may include private data.
4. Build and upload. The first build downloads the toolchain and library dependencies. The environment name `stopwatch` uses the generic ESP32-S3 build target with a fixed StopWatch board ID.
   
   ```sh
   pio run -e stopwatch
   pio run -e stopwatch -t upload --upload-port PORT
   ```
5. Wait for the network list. Tap **EN** at the bottom for English. The initial language is Polish. You can also change it later in **… → PL / EN**. The selection survives a normal restart.

To restore the original 16 MB image to the same device, run `python -m esptool --chip esp32s3 --port PORT write-flash 0 ../watch-backup.bin`. This overwrites the watch again.

## Controls

| Start | Select a network | Settings |
|:---:|:---:|:---:|
| ![Wi-Fi Radar](docs/scan-en.png) | ![Network list with PL and EN](docs/list-en.png) | ![Language and sound settings](docs/options-en.png) |

| Action | Control |
|---|---|
| Toggle sound | A / yellow button or speaker icon |
| Change volume | … → sound row |
| Switch between map and meter | B / blue button, center button or horizontal swipe |
| Correct a position | Map → Adjust → tap the right cell → Resume. Rotate in 90° increments if needed. |
| Place samples manually | … → Auto step tracking → Manual position. Choose Position on the map. |
| Check internet speed | Meter → Speed test → Enter password → OK → Start test |
| Clear the current map | … → New map → Start over |

## A useful first walk

Choose your own network and hold the screen level and still during calibration. Point the top edge forward and turn the watch with your body. Pause for two or three seconds at each location. Walk back to the starting point to check the drift. Tap **Adjust** if the position has shifted.

The watch estimates a relative track. It cannot detect walls or locate a router. Turning the watch in your hand or missing a step changes the estimated position. The heatmap holds 500 cells in RAM. A reboot, a new map or a network change clears it. With mesh networks the selected channel is sampled until signal loss triggers a rescan. The build starts with the Norway radio country setting (`NO` in `src/main.cpp`). Review the country setting before deploying elsewhere.

## Privacy

Passive signal measurement requires no password. Use it only with your own networks or with permission. The app saves the interface language in device preferences. Wi-Fi credentials are kept in RAM for the session. Opening password entry again, changing network or restarting clears the app's credential buffer. The USB password command is enabled only when the keyboard is open. Use a trusted computer.

Starting a speed test connects to the selected network, synchronizes time over NTP and contacts [Cloudflare Speed Test](https://github.com/cloudflare/speedtest) over HTTPS. It downloads 1 MB and uploads 0.5 MB of synthetic data plus protocol overhead. The service sees your public IP. Neither the map nor the Wi-Fi password is included in the test payload. Captive portals, enterprise authentication and blocked NTP can prevent a result.

## Development and license

The project uses Arduino-ESP32 2.0.17 and PlatformIO Espressif32 6.12.0. See [the source layout and preview test](tests/README.md). The reference build used locally cached versions of the dependencies. A clean online dependency install has not been tested.

Original code by [globsoctech.com](https://globsoctech.com) is available under the [MIT License](LICENSE). Rasterized Lato glyphs in `src/glyphs.h` are covered by [SIL OFL 1.1](OFL.txt). `src/ca.h` contains public TLS root certificates from the Mozilla CA collection via certifi. External libraries retain their own licenses.
