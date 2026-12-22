# ELRS Dongle Firmware

The firmware converts CRSF RC data from an ExpressLRS receiver into a native
USB HID joystick on an ESP32-S3 with the EdgeTX Classic layout.

## Repository layout

| Path | Purpose |
|---|---|
| `ELRS_Dongle.ino` | ESP32-S3 hardware setup and main loop. |
| `ELRSProtocol.h/.cpp` | Testable CRSF parser, channel decoder, scaling, and failsafe state. |
| `tests/test_elrs_protocol.cpp` | Host-side protocol and behavior regression tests. |
| `.github/workflows/firmware.yml` | Native tests and an ESP32 Arduino 3.3.4 build. |
| `Body.stl`, `Top.stl`, `Dongle Case-*.3mf` | Printable enclosure files. |

## Data flow

1. UART1 reads the receiver at 420000 baud.
2. `CrsfParser` collects a frame, rejects invalid lengths and CRCs, and resets
   a stalled partial frame after 2 ms.
3. Valid type `0x16` payloads are unpacked into sixteen 11-bit channels.
4. Channels 1–8 become eight USB axes. Channels 9–16 become buttons 1–8.
5. If no valid RC frame arrives for 1000 ms after the link has been active, a
   safe report centers the other axes, lowers throttle, and releases all buttons. A rejected USB
   send is retried every 20 ms until delivery succeeds.

## Wiring

| Receiver signal | ESP32-S3 | Notes |
|---|---|---|
| TX | GPIO 3 | Required CRSF data connection. |
| RX | GPIO 4 | Reserved for future telemetry; currently unused. |
| Power and ground | Board-appropriate supply and GND | Verify the receiver voltage before wiring. |

Change `kCrsfRxPin` and `kCrsfTxPin` in `ELRS_Dongle.ino` for a different
board layout.

## Arduino configuration

- Install ESP32 Arduino core 3.3.4.
- Select an ESP32-S3 board with native USB.
- Set **USB Mode** to **USB-OTG (TinyUSB)**. `ARDUINO_USB_MODE=0` is the
  TinyUSB/OTG mode used by `USBHID`; Hardware CDC and JTAG mode cannot
  provide this HID interface.
- Compile and upload `ELRS_Dongle.ino` together with `ELRSProtocol.h` and
  `ELRSProtocol.cpp` in a folder named `ELRS_Dongle`.

The sketch deliberately stops at compile time when native USB is unavailable
or the incompatible hardware CDC/JTAG mode is selected.

## USB controls and calibration

| CRSF channel | HID control |
|---|---|
| CH1 | X / roll |
| CH2 | Y / pitch |
| CH3 | Z / throttle |
| CH4 | X Rotation (Rx) |
| CH5 | Y Rotation (Ry) |
| CH6 | Z Rotation (Rz) |
| CH7 | Slider HID usage (listed as Dial in the EdgeTX Windows guide) |
| CH8 | Dial HID usage (listed as Slider in the EdgeTX Windows guide) |
| CH9–16 | Buttons 1–8, respectively |

The CRSF calibration constants are minimum `172`, center `992`, and maximum
`1811`. The eight axes map those values to `0`, `1024`, and `2047`.
Inputs outside the calibrated range are clamped.

Each button is pressed above channel center and released at or below center.
Buttons 9–24 are always released. The USB product string is
**RadioMaster Wireless Joystick**, using the dongle's existing USB vendor
and product IDs. Windows or the simulator may require recalibration or remapping.

Set your radio model's outputs for all 16 channels and use a compatible
[ExpressLRS 16ch Rate/2 mode](https://www.expresslrs.org/software/switch-config/#full-resolution-switch-configuration-modes).
USB can only report channel values that the receiver supplies over CRSF.

## Link-loss behavior

CRSF receivers can stop transmitting RC channel frames during failsafe. The
firmware records each valid CRC-checked RC frame. Once a working stream has
been seen, a 1000 ms gap requests a safe USB report with centered directional
axes, minimum throttle, and no buttons. Delivery is confirmed
only when the HID API accepts the report; a temporarily busy USB interface is
retried every 20 ms. A later valid frame automatically resumes normal reports
and rearms the timeout.

Change `kRcFailsafeTimeoutMs` if a different delay is required. Do not set it
below the expected radio update interval.

## Tests

On Windows with `g++` available:

```powershell
./tests/run_tests.ps1
```

The suite checks a hand-derived packed-channel fixture, CRC rejection,
the Classic report layout, all eight button bits, link failsafe, and
parser recovery after an inter-byte timeout. GitHub Actions runs the same
tests and compiles the sketch for ESP32-S3 against core 3.3.4.

## Troubleshooting

- **No USB gamepad:** confirm the cable carries data and USB Mode is USB-OTG,
  then check that the native USB connector is being used.
- **No axis movement:** confirm the receiver is bound, set to CRSF output, and
  its TX pad is connected to GPIO 3 with a common ground.
- **Axes reversed:** reverse the corresponding transmitter output or negate
  that axis when constructing the HID report.
- **Reduced travel:** first verify transmitter output limits, then calibrate
  the controller in the simulator.
