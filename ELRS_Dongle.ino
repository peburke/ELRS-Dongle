/*
 * CRSF to EdgeTX Classic-compatible USB joystick bridge for ESP32-S3.
 *
 * Connect the ELRS receiver TX pad to GPIO 3. GPIO 4 is reserved for
 * future CRSF telemetry and is not used by this receive-only firmware.
 */

#include <Arduino.h>

#ifndef ARDUINO_USB_MODE
#error "This firmware requires an ESP32 with native USB support."
#elif ARDUINO_USB_MODE == 1
#error "Select USB-OTG (TinyUSB), not Hardware CDC and JTAG, for USB HID."
#endif

#include <HardwareSerial.h>
#include "USB.h"
#include "USBHID.h"
#include <cstring>

#include "ELRSProtocol.h"

namespace {

constexpr uint32_t kCrsfBaud = 420000;
constexpr uint8_t kCrsfUartNumber = 1;
constexpr int8_t kCrsfRxPin = 3;
constexpr int8_t kCrsfTxPin = 4;
constexpr uint32_t kParserInterByteTimeoutUs = 2000;
constexpr uint32_t kRcFailsafeTimeoutMs = 1000;
constexpr uint32_t kFailsafeRetryIntervalMs = 20;

// Match the GX10 Classic HID layout: three button bytes, then eight 16-bit axes.
constexpr uint8_t kClassicDescriptor[] = {
    0x05, 0x01,  // Generic Desktop
    0x09, 0x05,  // Game Pad (EdgeTX Classic application usage)
    0xA1, 0x01,  // Application collection
    0x09, 0x00,  // Undefined usage for the physical collection
    0xA1, 0x00,  // Physical collection
    0x05, 0x09,  // Button page
    0x19, 0x01, 0x29, 0x18,  // Buttons 1–24
    0x15, 0x00, 0x25, 0x01,  // Logical range 0–1
    0x75, 0x01, 0x95, 0x18,  // 24 fields of one bit
    0x81, 0x02,  // Data, variable, absolute
    0x05, 0x01,  // Generic Desktop
    0x09, 0x30, 0x09, 0x31, 0x09, 0x32,  // X, Y, Z
    0x09, 0x33, 0x09, 0x34, 0x09, 0x35,  // Rx, Ry, Rz
    0x09, 0x36, 0x09, 0x37,  // Slider, Dial
    0x15, 0x00, 0x26, 0xFF, 0x07,  // Logical range 0–2047
    0x75, 0x10, 0x95, 0x08,  // Eight 16-bit fields
    0x81, 0x02,  // Data, variable, absolute
    0xC0,        // End physical collection
    0xC0,        // End application collection
};

class ClassicJoystick : public USBHIDDevice {
 public:
  ClassicJoystick() { hid_.addDevice(this, sizeof(kClassicDescriptor)); }

  void begin() { hid_.begin(); }

  bool send(const elrs::HidReport &report) {
    return hid_.SendReport(HID_REPORT_ID_NONE, &report, sizeof(report));
  }

  uint16_t _onGetDescriptor(uint8_t *buffer) override {
    std::memcpy(buffer, kClassicDescriptor, sizeof(kClassicDescriptor));
    return sizeof(kClassicDescriptor);
  }

 private:
  USBHID hid_;
};

ClassicJoystick joystick;
HardwareSerial crsfSerial(kCrsfUartNumber);
elrs::CrsfParser crsfParser(kParserInterByteTimeoutUs);
elrs::RcLinkState rcLink(kRcFailsafeTimeoutMs, kFailsafeRetryIntervalMs);

uint32_t hidSendFailures = 0;

bool sendHidReport(const elrs::HidReport &report) {
  if (!joystick.send(report)) {
    ++hidSendFailures;
    return false;
  }
  return true;
}

}  // namespace

void setup() {
  crsfSerial.begin(kCrsfBaud, SERIAL_8N1, kCrsfRxPin, kCrsfTxPin);

  USB.manufacturerName("ELRS Dongle");
  USB.productName("RadioMaster Wireless Joystick");
  joystick.begin();
  USB.begin();
}

void loop() {
  elrs::RcChannels channels{};

  while (crsfSerial.available() > 0) {
    const uint8_t byte = static_cast<uint8_t>(crsfSerial.read());
    if (crsfParser.push(byte, micros(), channels)) {
      rcLink.noteFrame(millis());
      sendHidReport(elrs::makeHidReport(channels));
    }
  }

  if (rcLink.shouldSendFailsafe(millis()) &&
      sendHidReport(elrs::makeFailsafeReport())) {
    rcLink.confirmFailsafeSent();
  }
}
