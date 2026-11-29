#ifndef LUXURY_BEACON_H
#define LUXURY_BEACON_H

// BLE transmitter for receivers that classify nearby devices by brand.
// On every call it takes the next entry from luxury_ble_company_ids.csv and
// broadcasts it as BLE Manufacturer Specific Data with the Bluetooth SIG
// company ID, from a per-entry random static address.
// Watchy::init() calls it once per minute (RTC tick), so the advertised
// identity rotates once a minute.
// (WiFi identity is handled separately by LuxuryHostname.)
//
// Configure via config.h (or -D build flags): LUXURY_BEACON_ENABLED (compile
// the feature in), LUXURY_BEACON_DEFAULT_MODE (on/off after reset),
// LUXURY_BEACON_DURATION_MS, LUXURY_BEACON_INTERVAL_MS, LUXURY_BEACON_PAYLOAD.
// At runtime it is switched on/off from the "Luxury Beacon" menu item.

#include <Arduino.h>
#include "config.h"

struct LuxuryBeaconEntry {
  uint16_t companyId;
  const char *brand;
};

namespace LuxuryBeacon {
constexpr uint8_t MODE_OFF = 0;
constexpr uint8_t MODE_BLE = 1;

extern const LuxuryBeaconEntry ENTRIES[];
extern const size_t COUNT;

// Advance to the next entry and advertise it for durationMs (blocking), then
// stop. Does nothing when the mode is OFF. The rotation index survives deep
// sleep.
void advertiseNext(uint32_t durationMs = LUXURY_BEACON_DURATION_MS);

// The entry most recently broadcast (or the first one before any call).
// Handy for showing the current identity on a watch face.
const LuxuryBeaconEntry &current();

// Live switch. Survives deep sleep; resets to LUXURY_BEACON_DEFAULT_MODE on
// power-up or reset.
uint8_t mode();
void setMode(uint8_t m);
bool isOn();
uint8_t cycleMode(); // OFF <-> BLE; returns new mode
const char *modeName(uint8_t m);
} // namespace LuxuryBeacon

#endif
