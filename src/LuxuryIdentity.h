#ifndef LUXURY_IDENTITY_H
#define LUXURY_IDENTITY_H

// Shared helpers for the luxury beacon and hostname features: stable,
// per-watch identities derived from the factory MAC, so a given entry always
// looks like the same device and two watches never collide.

#include <Arduino.h>
#if __has_include(<esp_random.h>) // ESP-IDF 5: esp_random() moved here
#include <esp_random.h>
#else
#include <esp_system.h>
#endif

namespace LuxuryIdentity {

// FNV-1a over (factory MAC, a, b, salt). Use a distinct salt per purpose.
// Salts in use: 0 BLE address (LuxuryBeacon);
//               3 STA MAC, 4 hostname suffix (LuxuryHostname).
//               (1 and 2 were the retired WiFi beacon's BSSID / SSID tag.)
static inline uint64_t hash(uint32_t a, uint32_t b, uint32_t salt) {
  uint64_t h = 0xcbf29ce484222325ULL ^ ESP.getEfuseMac();
  const uint32_t parts[3] = {a, b, salt};
  for (uint32_t p : parts) {
    for (int i = 0; i < 4; i++) {
      h ^= (p >> (8 * i)) & 0xFF;
      h *= 0x100000001b3ULL;
    }
  }
  return h;
}

// Locally administered, unicast WiFi MAC from a hash.
static inline void wifiMac(uint64_t h, uint8_t out[6]) {
  for (int i = 0; i < 6; i++) {
    out[i] = (h >> (8 * i)) & 0xFF;
  }
  out[0] = (out[0] & 0xFC) | 0x02;
}

} // namespace LuxuryIdentity

#endif
