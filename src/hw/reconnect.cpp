#include "reconnect.h"

#include <Arduino.h>
#include <bt/uni_bt_le.h>
#include <btstack.h>

#include "../core/advert.h"

// Set to true to print Bluetooth events to the serial monitor when tracking
// down pairing problems.
static const bool kLog = false;

static btstack_packet_callback_registration_t hciHandler;
static btstack_packet_callback_registration_t smHandler;
static btstack_context_callback_registration_t startRequest;

static bool isPaired(const bd_addr_t addr) {
  for (int i = 0; i < le_device_db_max_count(); i++) {
    int type = BD_ADDR_TYPE_UNKNOWN;
    bd_addr_t saved;
    le_device_db_info(i, &type, saved, NULL);
    if (type != BD_ADDR_TYPE_UNKNOWN && memcmp(saved, addr, sizeof(bd_addr_t)) == 0) return true;
  }
  return false;
}

// Logs each nearby device once, and paired ones at most once a second.
static void logAdvert(const uint8_t* packet, const bd_addr_t addr, bool paired) {
  static bd_addr_t seen[24];
  static uint8_t seenCount = 0, seenNext = 0;
  static uint32_t lastPaired = 0;

  const uint8_t rssi = gap_event_advertising_report_get_rssi(packet);
  if (paired) {
    if (millis() - lastPaired < 1000) return;
    lastPaired = millis();
  } else {
    if (rssi < 256 - 65) return;  // only devices close by
    for (int i = 0; i < seenCount; i++) {
      if (memcmp(seen[i], addr, sizeof(bd_addr_t)) == 0) return;
    }
    memcpy(seen[seenNext], addr, sizeof(bd_addr_t));
    seenNext = (seenNext + 1) % 24;
    if (seenCount < 24) seenCount++;
  }

  Serial.printf("[bt] advert %s paired=%d kind=%u addrtype=%u rssi=%d data=", bd_addr_to_str(addr),
                paired, gap_event_advertising_report_get_advertising_event_type(packet),
                gap_event_advertising_report_get_address_type(packet), (int)rssi - 256);
  const uint8_t* data = gap_event_advertising_report_get_data(packet);
  for (int i = 0; i < gap_event_advertising_report_get_data_length(packet); i++) {
    Serial.printf("%02x", data[i]);
  }
  Serial.println();
}

static void onAdvert(const uint8_t* packet, uint16_t size) {
  bd_addr_t addr;
  gap_event_advertising_report_get_address(packet, addr);
  const bool paired = isPaired(addr);
  if (kLog) logAdvert(packet, addr, paired);
  if (!paired) return;

  uint8_t fixed[kAdvertHeader + 48];
  const size_t fixedSize = addGamepadAppearance(packet, size, fixed, sizeof(fixed));
  if (fixedSize > 0) uni_bt_le_on_gap_event_advertising_report(fixed, fixedSize);
}

static void onHciEvent(uint8_t type, uint16_t, uint8_t* packet, uint16_t size) {
  if (type != HCI_EVENT_PACKET) return;
  switch (hci_event_packet_get_type(packet)) {
    case GAP_EVENT_ADVERTISING_REPORT:
      onAdvert(packet, size);
      break;
    case HCI_EVENT_LE_META:
      if (kLog && hci_event_le_meta_get_subevent_code(packet) == HCI_SUBEVENT_LE_CONNECTION_COMPLETE) {
        Serial.printf("[bt] link up, status=%02x\n",
                      hci_subevent_le_connection_complete_get_status(packet));
      }
      break;
    case HCI_EVENT_DISCONNECTION_COMPLETE:
      if (kLog) {
        Serial.printf("[bt] link down, reason=%02x\n",
                      hci_event_disconnection_complete_get_reason(packet));
      }
      break;
    default:
      break;
  }
}

static void onSmEvent(uint8_t type, uint16_t, uint8_t* packet, uint16_t) {
  if (type != HCI_EVENT_PACKET) return;
  switch (hci_event_packet_get_type(packet)) {
    case SM_EVENT_REENCRYPTION_COMPLETE:
      Serial.printf("[bt] saved pairing used, status=%02x\n",
                    sm_event_reencryption_complete_get_status(packet));
      break;
    case SM_EVENT_PAIRING_COMPLETE:
      Serial.printf("[bt] new pairing, status=%02x reason=%02x\n",
                    sm_event_pairing_complete_get_status(packet),
                    sm_event_pairing_complete_get_reason(packet));
      break;
    default:
      break;
  }
}

// Runs on the Bluetooth task, where BTstack calls are allowed.
static void start(void*) {
  hciHandler.callback = &onHciEvent;
  hci_add_event_handler(&hciHandler);
  if (!kLog) return;

  smHandler.callback = &onSmEvent;
  sm_add_event_handler(&smHandler);
  for (int i = 0; i < le_device_db_max_count(); i++) {
    int type = BD_ADDR_TYPE_UNKNOWN;
    bd_addr_t saved;
    le_device_db_info(i, &type, saved, NULL);
    if (type != BD_ADDR_TYPE_UNKNOWN) {
      Serial.printf("[bt] saved pairing: %s type=%d\n", bd_addr_to_str(saved), type);
    }
  }
  Serial.println("[bt] watching for controllers");
}

void reconnectBegin() {
  startRequest.callback = &start;
  btstack_run_loop_execute_on_main_thread(&startRequest);
}
