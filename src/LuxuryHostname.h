#ifndef LUXURY_HOSTNAME_H
#define LUXURY_HOSTNAME_H

// Rotating DHCP hostname and MAC address for WiFi client connections.
// Each call to next() picks the next luxury device name from the list (plus
// an optional "-XXXX" suffix), applies it with WiFi.setHostname() and, with
// LUXURY_HOSTNAME_MAC, gives the station that entry's own MAC address, so
// the router's client list shows a different device on every connect.
// Each entry's suffix and MAC are derived from this watch's factory MAC, so
// they are stable: the router sees at most one device per name.
// Call it right before WiFi.begin() (it restarts the station itself).
//
// Configure via config.h (or -D build flags): LUXURY_HOSTNAME_ENABLED,
// LUXURY_HOSTNAME_SUFFIX, LUXURY_HOSTNAME_MAC.

#include <Arduino.h>
#include "config.h"

namespace LuxuryHostname {
// Max hostname length including '\0' (ESP-IDF netif limit is 32 chars).
constexpr size_t MAX_LEN = 33;

// Advance to the next name, apply it to the WiFi station and return it.
// The rotation index survives deep sleep; after a reset it starts at a
// random entry.
const char *next();

// The hostname most recently applied ("" before the first next()).
const char *current();

// The station MAC most recently applied (6 bytes; zeros before next(), or
// when LUXURY_HOSTNAME_MAC is off).
const uint8_t *currentMac();
} // namespace LuxuryHostname

#endif
