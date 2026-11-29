#include "LuxuryHostname.h"
#if LUXURY_HOSTNAME_ENABLED

#include <WiFi.h>
#include <esp_wifi.h>
#include "LuxuryIdentity.h"

// Base names: devices that plausibly sit on a home network, written the way
// device hostnames usually are (letters, digits, hyphens; no spaces).
// Kept <= 26 chars so the "-XXXX" suffix still fits the 32-char limit.
static const char *const NAMES[] = {
    // Connected cars (join home WiFi for updates)
    "Tesla-Model-S", "Tesla-Model-X", "Porsche-Taycan", "Mercedes-EQS",
    "BMW-i7", "Lucid-Air", "Rivian-R1S", "Range-Rover", "Bentley-Bentayga",
    "Cadillac-Escalade",
    // Kitchen and appliances
    "Sub-Zero-Fridge", "Wolf-Oven", "Miele-Dishwasher", "Gaggenau-Oven",
    "Thermador-Range", "La-Marzocco-Linea",
    // Audio / video
    "BeoSound-Stage", "Beovision-Harmony", "Kaleidescape-Strato",
    "Devialet-Phantom", "Meridian-218", "McIntosh-MA9000",
    // Home automation
    "Savant-Host", "Crestron-CP4", "Control4-EA5", "Lutron-RA3",
    // Fitness / lifestyle
    "Peloton-Bike-Plus", "Tonal-Gym", "Eight-Sleep-Pod", "Leica-M11",
};
static constexpr size_t COUNT = sizeof(NAMES) / sizeof(NAMES[0]);

// Survive deep sleep. Index -1 = not started since reset.
static RTC_DATA_ATTR int16_t rtcIndex = -1;
static RTC_DATA_ATTR char rtcHostname[LuxuryHostname::MAX_LEN] = "";
static RTC_DATA_ATTR uint8_t rtcMac[6] = {0};

namespace LuxuryHostname {

const char *next() {
  // Sequential rotation from a random start: never the same name twice in a
  // row. The suffix and MAC are fixed per name (LuxuryIdentity), so the
  // router sees at most COUNT devices instead of an ever-growing list that
  // would eventually exhaust its DHCP pool.
  rtcIndex = (rtcIndex < 0 || rtcIndex >= (int16_t)COUNT)
                 ? (int16_t)(esp_random() % COUNT)
                 : (int16_t)((rtcIndex + 1) % COUNT);

#if LUXURY_HOSTNAME_SUFFIX
  snprintf(rtcHostname, MAX_LEN, "%s-%04X", NAMES[rtcIndex],
           (unsigned)(LuxuryIdentity::hash(rtcIndex, 0, 4) & 0xFFFF));
#else
  snprintf(rtcHostname, MAX_LEN, "%s", NAMES[rtcIndex]);
#endif

  // Order matters: the hostname is applied when the station interface
  // starts, and the MAC must be set after the station is initialised but
  // before it associates.
  WiFi.mode(WIFI_OFF);
  WiFi.setHostname(rtcHostname);
#if LUXURY_HOSTNAME_MAC
  WiFi.mode(WIFI_STA);
  LuxuryIdentity::wifiMac(LuxuryIdentity::hash(rtcIndex, 0, 3), rtcMac);
  if (esp_wifi_set_mac(WIFI_IF_STA, rtcMac) != ESP_OK) {
    esp_wifi_get_mac(WIFI_IF_STA, rtcMac); // report what is really in use
  }
#endif
  return rtcHostname;
}

const char *current() { return rtcHostname; }

const uint8_t *currentMac() { return rtcMac; }

} // namespace LuxuryHostname

#endif // LUXURY_HOSTNAME_ENABLED
