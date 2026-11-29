#include "LuxuryBeacon.h"
#if LUXURY_BEACON_ENABLED

#include <BLEDevice.h>
#include "esp_gap_ble_api.h"
#include "LuxuryIdentity.h"

namespace LuxuryBeacon {

// Generated from luxury_ble_company_ids.csv (company_id, brands).
// Keep the two in sync if you edit either one.
const LuxuryBeaconEntry ENTRIES[] = {
    {0x010E, "Audi"},
    {0x0120, "Porsche"},
    {0x05EB, "BMW / MINI / Rolls-Royce Motor Cars"},
    {0x017C, "Mercedes-Benz / Maybach"},
    {0x1048, "Ferrari"},
    {0x020B, "Jaguar / Land Rover / Range Rover"},
    {0x022B, "Tesla"},
    {0x0941, "Rivian"},
    {0x0B9F, "Lotus"},
    {0x0B48, "NIO"},
    {0x011F, "Volkswagen Group (parent of Bentley / Lamborghini)"},
    {0x0977, "Toyota / Lexus"},
    {0x0826, "Hyundai / Genesis"},
    {0x0915, "Honda / Acura"},
    {0x0BA6, "Nissan / Infiniti"},
    {0x0068, "General Motors / Cadillac"},
    {0x0723, "Ford / Lincoln"},
    {0x0A88, "Peugeot / Citroen / DS"},
    {0x0EDE, "Sony Honda Mobility (Afeela)"},
    {0x0C34, "BYD"},
    {0x10BC, "Harley-Davidson"},
    {0x10DD, "Triumph"},
    {0x0CA1, "Yamaha Motor"},
    {0x0E86, "Mercury Marine"},
    {0x1105, "Cirrus Aircraft"},
    {0x083B, "Piaggio Fast Forward (gita)"},
    {0x0A4F, "VanMoof"},
    {0x05E8, "Cowboy"},
    {0x0B86, "Trek"},
    {0x01AB, "Meta"},
    {0x058E, "Meta (Reality Labs / Quest)"},
    {0x0D53, "Luxottica (Ray-Ban / Oakley)"},
    {0x060C, "Vuzix"},
    {0x03C2, "Snap (Spectacles)"},
    {0x004C, "Apple"},
    {0x0CE7, "TAG Heuer"},
    {0x0A26, "Louis Vuitton"},
    {0x00A2, "Vertu"},
    {0x0D1E, "Festina / Lotus"},
    {0x0B8A, "Seiko"},
    {0x02EE, "Citizen"},
    {0x0178, "Casio"},
    {0x0087, "Garmin"},
    {0x009F, "Suunto"},
    {0x006B, "Polar"},
    {0x0304, "Oura"},
    {0x02B2, "Oura (Finland entity)"},
    {0x0E7B, "Circular"},
    {0x0D4F, "Movano (Evie)"},
    {0x03FF, "Withings"},
    {0x0103, "Bang & Olufsen"},
    {0x0258, "Devialet"},
    {0x014F, "Bowers & Wilkins / Denon / Marantz"},
    {0x0C30, "McIntosh / Sonus faber"},
    {0x0494, "Sennheiser"},
    {0x0F35, "Audeze"},
    {0x05A7, "Sonos"},
    {0x009E, "Bose"},
    {0x00CC, "Beats"},
    {0x065A, "Marshall"},
    {0x0EDF, "Dynaudio"},
    {0x0E59, "Loewe"},
    {0x10A2, "Audio Research"},
    {0x0D7D, "Taiko Audio"},
    {0x07FA, "Klipsch"},
    {0x0057, "Harman (JBL / Harman Kardon / Mark Levinson)"},
    {0x014A, "Tivoli Audio"},
    {0x09C2, "Universal Audio"},
    {0x0225, "Nespresso"},
    {0x0C25, "JURA"},
    {0x0955, "Breville / Sage"},
    {0x0BC1, "Miele"},
    {0x10D9, "Liebherr"},
    {0x0A33, "WMF"},
    {0x086E, "Vorwerk (Thermomix)"},
    {0x03F1, "Hestan Cue"},
    {0x07C5, "June Oven"},
    {0x0650, "Coravin"},
    {0x03C1, "Ember"},
    {0x09C7, "Combustion Inc."},
    {0x037B, "MEATER"},
    {0x0DF2, "Weber"},
    {0x05D0, "Anova"},
    {0x0A12, "Dyson"},
    {0x1142, "Eight Sleep"},
    {0x0768, "Peloton"},
    {0x026D, "Technogym"},
    {0x0594, "Kohler"},
    {0x0F88, "Kohler Ventures"},
    {0x0A8F, "TOTO"},
    {0x04BA, "Crestron"},
    {0x01D9, "Savant"},
    {0x04DE, "Lutron"},
    {0x01D1, "August"},
    {0x0A69, "Happiest Baby (SNOO)"},
    {0x0E9F, "Owlet"},
    {0x078D, "Cybex"},
    {0x10D4, "Hasselblad"},
    {0x051A, "Leica"},
    {0x08AA, "DJI"},
};
const size_t COUNT = sizeof(ENTRIES) / sizeof(ENTRIES[0]);

// Persist rotation and mode across deep sleep.
static RTC_DATA_ATTR uint16_t beaconIndex = 0;
static RTC_DATA_ATTR bool beaconStarted   = false;
static RTC_DATA_ATTR uint8_t beaconMode   = LUXURY_BEACON_DEFAULT_MODE ? MODE_BLE : MODE_OFF;

static const char PAYLOAD[] = LUXURY_BEACON_PAYLOAD;
static const size_t PAYLOAD_LEN = sizeof(PAYLOAD) - 1; // drop the '\0'

// 31-byte legacy advertisement: 3 (flags) + 4 (len, type, company id) +
// payload + 1 (rotation index byte).
static_assert(3 + 4 + PAYLOAD_LEN + 1 <= 31,
              "LUXURY_BEACON_PAYLOAD is too long (max 23 bytes)");

const LuxuryBeaconEntry &current() { return ENTRIES[beaconIndex]; }

// ---- mode / live switch -------------------------------------------------

uint8_t mode() { return beaconMode; }
void setMode(uint8_t m) { beaconMode = m ? MODE_BLE : MODE_OFF; }
bool isOn() { return beaconMode != MODE_OFF; }
uint8_t cycleMode() { // OFF <-> BLE
  beaconMode = isOn() ? MODE_OFF : MODE_BLE;
  return beaconMode;
}
const char *modeName(uint8_t m) { return m ? "ON" : "OFF"; }

// ---- identity helpers -----------------------------------------------------

// Stable identity per (chip, entry): the receiver sees the same brand as
// the same device each time it comes around (see LuxuryIdentity.h).
static void makeBleAddress(uint16_t index, uint16_t companyId, esp_bd_addr_t out) {
  uint64_t h = LuxuryIdentity::hash(index, companyId, 0);
  for (int i = 0; i < 6; i++) {
    out[i] = (h >> (8 * i)) & 0xFF;
  }
  out[0] |= 0xC0; // two most significant bits = 11 -> random static address
}

// ---- BLE ------------------------------------------------------------------

static void startBle(const LuxuryBeaconEntry &e) {
  uint8_t adv[31];
  uint8_t n = 0;
  // Flags: LE general discoverable, BR/EDR not supported
  adv[n++] = 2;
  adv[n++] = ESP_BLE_AD_TYPE_FLAG;
  adv[n++] = ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT;
  // Manufacturer Specific Data: company id (little-endian) + payload + index
  adv[n++] = 1 + 2 + PAYLOAD_LEN + 1;
  adv[n++] = ESP_BLE_AD_MANUFACTURER_SPECIFIC_TYPE;
  adv[n++] = e.companyId & 0xFF;
  adv[n++] = (e.companyId >> 8) & 0xFF;
  memcpy(&adv[n], PAYLOAD, PAYLOAD_LEN);
  n += PAYLOAD_LEN;
  adv[n++] = (uint8_t)beaconIndex;

  esp_bd_addr_t addr;
  makeBleAddress(beaconIndex, e.companyId, addr);

  esp_ble_adv_params_t params = {};
  uint16_t interval = (uint16_t)((LUXURY_BEACON_INTERVAL_MS * 1000UL) / 625UL);
  if (interval < 0x20) {
    interval = 0x20; // 20 ms minimum
  }
  params.adv_int_min       = interval;
  params.adv_int_max       = interval;
  params.adv_type          = ADV_TYPE_NONCONN_IND;
  params.own_addr_type     = BLE_ADDR_TYPE_RANDOM;
  params.channel_map       = ADV_CHNL_ALL;
  params.adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY;

  BLEDevice::init(""); // brings up the Bluedroid stack; no GATT server

  // GAP calls are queued to the BT task in order; short gaps let each one
  // complete before the next.
  esp_ble_gap_set_rand_addr(addr);
  delay(10);
  esp_ble_gap_config_adv_data_raw(adv, n);
  delay(10);
  esp_ble_gap_start_advertising(&params);
}

static void stopBle() {
  esp_ble_gap_stop_advertising();
  delay(10);
}

// ---- burst ----------------------------------------------------------------

void advertiseNext(uint32_t durationMs) {
  if (!isOn()) {
    return;
  }
  if (beaconStarted) {
    beaconIndex = (beaconIndex + 1) % COUNT;
  }
  beaconStarted = true;

  startBle(ENTRIES[beaconIndex]);
  delay(durationMs);
  stopBle();
  // Deep sleep follows and powers the radio down.
}

} // namespace LuxuryBeacon

#endif // LUXURY_BEACON_ENABLED
