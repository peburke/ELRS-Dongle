# ELRS Dongle

An inexpensive wireless USB gamepad adapter for FPV simulators. It connects an
EdgeTX radio through an ExpressLRS transmitter and receiver to an ESP32-S3,
which presents all 16 CRSF channels to a PC using the EdgeTX Classic joystick
layout. Channels 1–8 are axes and channels 9–16 are buttons.

## Radio compatibility

**Any EdgeTX radio with a compatible internal or external ExpressLRS module should work wirelessly.** The dongle reads CRSF channels from the receiver, so the radio's brand and USB joystick name do not matter. The RadioMaster GX10 is one tested example. Other models have not been individually verified.

Use a transmitter and receiver on the same frequency band with compatible firmware and matching regulatory domains. [Bind the receiver](https://www.expresslrs.org/quick-start/binding/) and configure it for CRSF output.

The dongle has been tested with Velocidrone and Liftoff. The hardware uses an
ESP32-S3-Mini and a BetaFPV ELRS Lite receiver; printable enclosure files are
included in this repository.

![ELRS Dongle](https://github.com/user-attachments/assets/eb5f7429-112b-47e9-9832-870cd60de492)

See [Firmware.md](Firmware.md) for wiring, Arduino settings, calibration,
failsafe behavior, testing, and troubleshooting.

## FPV Navigator

[FPV Navigator](https://github.com/peburke/FPV-Navigator) lets you use the dongle
and your radio to fly a virtual FPV quad through FreeCAD models and Blender
scenes. It supports Acro controls, gravity and collision detection.

For wireless flight, set CH1–4 to throttle, aileron, elevator and rudder (TAER). Use CH5 for speed and pause, and CH6 for camera angle and reset. Some [ExpressLRS switch configurations](https://www.expresslrs.org/software/switch-config/) transmit only two positions on CH5. In that case, normal speed and pause work, but the middle position for precision mode is unavailable.

For [direct USB flight](https://github.com/peburke/FPV-Navigator#direct-usb-with-edgetx), FPV Navigator supports EdgeTX radios using the standard Classic Joystick format. The RadioMaster GX10 and Boxer have been tested. See the [flight guide](https://github.com/peburke/FPV-Navigator/blob/main/docs/FLYING.md) for setup.

| FreeCAD | Blender |
| --- | --- |
| ![Banking around a curved CAD part in FreeCAD](https://raw.githubusercontent.com/peburke/FPV-Navigator/main/docs/images/freecad-flight.gif) | ![Flying around a motorcycle model in Blender](https://raw.githubusercontent.com/peburke/FPV-Navigator/main/docs/images/blender-flight.gif) |
