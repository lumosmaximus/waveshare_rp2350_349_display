# RP2350-Touch-LCD-3.49 — Pin Map & Bring-up Notes

Source: Waveshare schematic `RP2350TouchLCD3.49.pdf` (single sheet).
Wiki: https://www.waveshare.com/wiki/RP2350-Touch-LCD-3.49
Zephyr target: `rp2350_touch_lcd_3_49/rp2350b/m33` (out-of-tree board, BOARD_ROOT = this folder).

## Silicon (confirmed from schematic)

- MCU: **RP2350B** (U9, 80-pin, 48 GPIOs) — NOT the 30-GPIO RP2350A used by rp2350_zero
- QSPI flash: **PY25Q128HA-SUH-IR** (U6) = 128 Mbit = **16 MB**, mapped at 0x10000000
- Crystal: 12 MHz (Y2)
- USB: RP2350B dedicated pins 67/66 (USB_DP/USB_DM) -> 27R (R8/R17) -> U_P/U_N -> Type-C J2.
  USB is NOT on GPIO. (Contrast the ESP32-S3 board where USB shares IO19/IO20.)
- Zephyr support present in tree: soc rp2350b (cpuclusters m33 + hazard3),
  `dts/vendor/raspberrypi/rpi_pico/rp2350b.dtsi`,
  `include/zephyr/dt-bindings/pinctrl/rpi-pico-rp2350b-pinctrl.h`.
  Closest reference board: `zephyr/boards/waveshare/rp2350_zero` (same vendor, RP2350A).

## GPIO map (from the schematic's RP2350 table)

| GPIO | Function | Header |
|------|----------|--------|
| GPIO0  | NS_MODE (audio) | — |
| GPIO1  | I2S_DSDIN | — |
| GPIO2  | I2S_DSOUT | — |
| GPIO3  | I2S_MCLK | — |
| GPIO4  | I2S_SCLK | — |
| GPIO5  | I2S_LRCK | — |
| GPIO6  | SDA (shared I2C: IMU + RTC + codec) | J3-7 |
| GPIO7  | SCL (shared I2C) | J3-8 |
| GPIO8  | IMU_INT1 | — |
| GPIO9  | IMU_INT2 | — |
| GPIO10 | RTC_INT | — |
| GPIO11 | TP_INT (touch) | — |
| GPIO12 | free | **J6-1  <- led0** |
| GPIO13 | free | **J6-2  <- led1** |
| GPIO14 | free | J6-3 |
| GPIO15 | free | J6-4 |
| GPIO16 | free | J6-5 |
| GPIO17 | free | J6-6 |
| GPIO18 | see USB note | J6-8 (net U_P) |
| GPIO19 | see USB note | J6-7 (net U_N) |
| GPIO20 | LCD_SCL | — |
| GPIO21 | LCD_D0 | — |
| GPIO22 | LCD_D1 | — |
| GPIO23 | LCD_D2 | — |
| GPIO24 | LCD_D3 | — |
| GPIO25 | LCD_CS | — |
| GPIO26 | SD_SCLK | — |
| GPIO27 | SD_MOSI | — |
| GPIO28 | SD_MISO | — |
| GPIO29 | SD_D1 | — |
| GPIO30 | SD_D2 | — |
| GPIO31 | SD_CS | — |
| GPIO32 | TP_SDA | — |
| GPIO33 | TP_SCL | — |
| GPIO34 | LCD_RST | — |
| GPIO35 | LCD_TE | — |
| GPIO36 | LCD_BL | — |
| GPIO37 | BL_EN | — |
| GPIO38 | SYS_OUT (power latch — do not repurpose) | — |
| GPIO39 | SYS_EN  (power latch — do not repurpose) | — |
| GPIO40 | BAT_ADC | — |
| GPIO41 | free (labelled RXD — see UART note) | J3-6 |
| GPIO42 | free (labelled TXD — see UART note) | J3-5 |
| GPIO43 | free | J3-4 |
| GPIO44 | free | J3-3 |
| GPIO45 | free | J3-2 |
| GPIO46 | free | J3-1 |
| GPIO47 | free ("Other" column) | — |

## Headers

- J3: 1=GPIO46, 2=GPIO45, 3=GPIO44, 4=GPIO43, 5=GPIO42(TXD), 6=GPIO41(RXD), 7=GPIO6(SDA), 8=GPIO7(SCL), 9=GND, 10=3V3, 11=VBAT
- J6: 1=GPIO12, 2=GPIO13, 3=GPIO14, 4=GPIO15, 5=GPIO16, 6=GPIO17, 7=U_N, 8=U_P, 9=GND, 10=3V3, 11=VBUS

LED test wiring: J6-1 (GPIO12) -> ~330R -> LED -> J6-9 (GND); same for J6-2 (GPIO13).

## !! UART note — schematic labels do not match the RP2350B pin mux !!

The schematic marks GPIO42 = TXD and GPIO41 = RXD, but per
`rpi-pico-rp2350b-pinctrl.h` those pins belong to DIFFERENT UART instances:

    UART0_TX_P40   UART0_RX_P41   UART1_TX_P42   UART1_RX_P43
    UART0_TX_P44   UART0_RX_P45   UART1_TX_P46   UART1_RX_P47

GPIO41 is UART0 RX; GPIO42 is UART1 TX. They cannot form a pair.
(GPIO40, the other UART0 TX option, is taken by BAT_ADC.)

Valid pairs that are fully broken out on J3:
- **UART1: TX=GPIO42 (J3-5), RX=GPIO43 (J3-4)**  <- keeps the silkscreen TX pin
- UART0: TX=GPIO44 (J3-3), RX=GPIO45 (J3-2)

Likely a copy/paste carry-over from the ESP32-S3 version of this board, where
IO43/IO44 really are UART0 TX/RX. Verify against the silkscreen before wiring.

## USB note

J6-7 / J6-8 are labelled both "GPIO19 / GPIO18" and "U_N / U_P" in the schematic,
but the RP2350B routes USB on dedicated pins 67/66, not GPIO. The U_N/U_P nets on
that header are the USB differential pair. Treat GPIO18/GPIO19 as ambiguous and
avoid them until confirmed on hardware.

## Bring-up roadmap

- [x] 0. Workspace check: rp2350b SoC + pinctrl header + hal rpi_pico present
- [ ] 1. LEDs on GPIO12/GPIO13 + UART console  <- CURRENT
- [ ] 2. BOOT/user buttons (Key1/Key2 on the schematic)
- [ ] 3. I2C bus GPIO6/GPIO7 (IMU + RTC + codec)
- [ ] 4. TF card (SPI, GPIO26-31)
- [ ] 5. Display (QSPI GPIO20-25, RST GPIO34, BL GPIO36/37) + touch (GPIO32/33)
- [ ] 6. Audio (I2S GPIO1-5 + codec)
- [ ] 7. Battery ADC (GPIO40), USB device stack

## IMU — QST QMI8658 (U4)

- Zephyr driver: `drivers/sensor/qst/qmi8658a`, binding `qst,qmi8658a`
  (auto-enabled by `DT_HAS_QST_QMI8658A_ENABLED`; needs CONFIG_SENSOR + CONFIG_I2C).
  Board part is marked QMI8658; the driver targets QMI8658A and checks chip id 0x05.
- `CS` tied to 3V3  -> I2C mode (not SPI)
- `SDO/SAO` tied to GND -> **I2C address 0x6B** (SA0 low = 0x6B; confirmed by bus scan on the ESP32 board, same wiring here)
- Bus: GPIO6 = SDA, GPIO7 = SCL -> **I2C1** on RP2350B
  (`I2C1_SDA_P6` / `I2C1_SCL_P7`, from rpi-pico-pinctrl-common.h via the
  rp2350b header). Shared with RTC + ES8311 audio codec.
- I2C pull-ups: NOT located on the schematic sections examined so far. R19 (10K)
  near the codec is the ES8311 CE pull-down, not a bus pull-up. Added
  `bias-pull-up` to the pinctrl group as insurance; if the bus misbehaves,
  look again or fit external 4.7K resistors.
- INT1 -> GPIO8, INT2 -> GPIO9, wired **directly to the SoC** (unlike the
  ESP32-S3 board, where they go via the IO expander). So `int-gpios` +
  `int-pin = <2>` are possible here for data-ready triggers.
- Channels the driver exposes: ACCEL_XYZ, GYRO_XYZ, DIE_TEMP.

## Pinctrl header chain (RP2350B)

    rpi-pico-rp2350b-pinctrl.h   (P30-P47: UART/I2C/SPI/PWM on the extra pins)
      -> rpi-pico-rp2350-pinctrl-common.h   (function numbering)
        -> rpi-pico-pinctrl-common.h        (P0-P29, shared with RP2040)

Including only the rp2350b header is enough; it pulls in the other two.

## Gotcha: CONFIG_SENSOR pulls in the RP2350 die-temp driver

`rp2350.dtsi` ships `die_temp: dietemp { compatible = "raspberrypi,pico-temp"; status = "okay"; }`
unconditionally, while `adc` ships `status = "disabled"`. Chain:

    CONFIG_SENSOR=y
      -> RPI_PICO_TEMP  (default y, depends on DT_HAS_RASPBERRYPI_PICO_TEMP_ENABLED)
        -> select ADC   (the Zephyr subsystem)
    but PICOSDK_USE_ADC is selected only by ADC_RPI_PICO, which needs the
    `adc` DT node enabled -> the pico-sdk hardware_adc include dir is never
    added -> `fatal error: hardware/adc.h: No such file or directory`

Upstream boards (rpi_pico2, rp2350_zero) never hit this because they enable `&adc`.

Two fixes:
 (a) minimal, used now: `&die_temp { status = "disabled"; };`
     Our app reads DIE_TEMP from the QMI8658, not from the RP2350 core sensor.
 (b) proper, for the battery-ADC step: enable the ADC. Note the pico ADC driver
     calls PINCTRL_DT_INST_DEFINE unconditionally, so `pinctrl-0` is mandatory:

         /* pinctrl dtsi */
         adc_default: adc_default {
             group1 {
                 pinmux = <ADC_CH0_P40>;   /* GPIO40 = BAT_ADC */
                 input-enable;
             };
         };

         /* dts */
         &adc {
             status = "okay";
             pinctrl-0 = <&adc_default>;
             pinctrl-names = "default";
         };

     RP2350B ADC channels: ADC_CH0_P40 .. ADC_CH7_P47.

## I2C address correction

The ESP32-S3 board (identical QMI8658 wiring: SDO/SAO to GND, CS to 3V3) scans as:

    18  20  40  51  6b   -> IMU answers at 0x6B

So this board's IMU node must also use `reg = <0x6b>` / `qmi8658a@6b`.
The 0x6A figure earlier in this file was wrong (SA0 polarity assumed backwards).
Verify with `i2c scan i2c@40098000` once the RP2350 build runs.
