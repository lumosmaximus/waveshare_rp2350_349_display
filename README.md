# Waveshare RP2350-Touch-LCD-3.49 — Zephyr board support

Out-of-tree Zephyr board definition and applications for the
[Waveshare RP2350-Touch-LCD-3.49](https://www.waveshare.com/wiki/RP2350-Touch-LCD-3.49).

Built and tested against Zephyr **4.4.99** (main) with Zephyr SDK **1.0.1**.

## Hardware (confirmed from the schematic)

| | |
|---|---|
| MCU | RP2350B (QFN-80, 48 GPIOs) — *not* the 30-GPIO RP2350A |
| Flash | PY25Q128HA-SUH-IR — 16 MB QSPI at 0x10000000 |
| Crystal | 12 MHz |
| Console | USB CDC-ACM on the native USB pins (build with `-S cdc-acm-console`) |
| IMU | QST QMI8658, I2C address **0x6B**, on I2C1 (GPIO6/GPIO7) |

Full pin map, header pinouts and bring-up notes: **[PINMAP.md](PINMAP.md)**.

Two schematic traps are documented there: the silkscreen TXD/RXD pins
(GPIO42/GPIO41) belong to *different* UART instances, and `CONFIG_SENSOR=y`
pulls in the RP2350 die-temp driver, which fails to build unless the ADC is
enabled or `die_temp` is disabled.

## Layout

```
boards/waveshare/rp2350_touch_lcd_3_49/    board definition (grows one peripheral at a time)
apps/blinky/                               LEDs + IMU telemetry over the USB console
PINMAP.md                                  schematic-derived pin map + gotchas
```

## Build and flash

This repo is a Zephyr **board root**. Clone it inside (or next to) a west
workspace; the app's `CMakeLists.txt` appends its own `BOARD_ROOT`.

```
west build -b rp2350_touch_lcd_3_49/rp2350b/m33 <path-to-this-repo>/apps/blinky -p always -S cdc-acm-console
```

Flashing uses UF2 (the board has no on-board debug probe). Hold **BOOT (Key2)**,
tap **RESET (Key3)**, release BOOT — a drive named `RP2350` appears — then:

```
west flash
```

`board.cmake` puts the `uf2` runner first, so plain `west flash` does the right
thing. `openocd` and `probe-rs` remain available via `west flash -r <runner>`
if you wire an SWD probe to the P2/P3/P4 pads (SWCLK / GND / SWD).

Monitor with any serial terminal — the baud rate is ignored by USB CDC:

```
python -m serial.tools.miniterm COM7 115200      # exit with Ctrl+]
```

## Status

- [x] LEDs on GPIO12 / GPIO13 (external, header J6)
- [x] Console over USB CDC-ACM
- [x] I2C1 (GPIO6/GPIO7) + QMI8658 IMU, streaming accel/gyro/temp
- [ ] Buttons, RTC, TF card, display + touch, audio, battery ADC

The `apps/blinky` firmware streams CSV telemetry consumed by the companion
host tool (see the `imu_visualizer` repo):

```
I,<n>,<ax>,<ay>,<az>,<gx>,<gy>,<gz>,<temp>      # integers, milli-units
```
