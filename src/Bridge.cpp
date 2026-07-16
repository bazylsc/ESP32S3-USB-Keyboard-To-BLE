#include "Bridge.h"
#include "NVSUtils.h"
#include <hid_usage_keyboard.h>

uint8_t Bridge::_currentSlot = 0;
BLEManager Bridge::_bleManager;
Preferences Bridge::_preferences;
bool Bridge::_wasConnected = false;
unsigned long Bridge::_lastActivityMs = 0;
unsigned long Bridge::_lastAutoMoveMs = 0;
bool Bridge::_autoMovePositive = true;

void Bridge::begin() {
  _lastActivityMs = millis();
  _lastAutoMoveMs = 0;

  // 1. Load saved slot
  _preferences.begin("usb-ble", true);
  _currentSlot = _preferences.getUChar("slot", 0);
  if (_currentSlot >= NUM_DEVICE_SLOTS)
    _currentSlot = 0;
  _preferences.end();

#if ENABLE_DEBUG_LOGS && DEBUG_BLE_STATUS
  Serial.printf("[Config] Starting on device slot %d\n", _currentSlot + 1);
#endif

  // 2. Load bonds for this slot
  NVSUtils::loadSlotBonds(_currentSlot);

  // 3. Init BLE
  const char *deviceNames[NUM_DEVICE_SLOTS] = {
      DEVICE_NAME_1, DEVICE_NAME_2, DEVICE_NAME_3,
      DEVICE_NAME_4, DEVICE_NAME_5, DEVICE_NAME_6};
  _bleManager.begin(_currentSlot, deviceNames[_currentSlot]);

  // 4. Init USB
  USBManager::setKeyboardCallback(onKeyboardReport);
  USBManager::setMouseCallback(onMouseReport);
  USBManager::begin();
}

void Bridge::loop() {
  unsigned long now = millis();
  bool connected = _bleManager.isConnected();

  // Persist the current bonds to this slot's backup namespace a short while
  // after a connection is established. This must be delayed so NimBLE has
  // already written the freshly negotiated pairing keys to NVS. Without this
  // backup, a plain reset would wipe the keys and the host would fall into a
  // connect/disconnect loop (encryption fails on reconnect).
  static unsigned long connectedSince = 0;
  static bool bondsBackedUp = false;
  if (connected && !_wasConnected) {
    connectedSince = millis();
    bondsBackedUp = false;
  }
  if (connected && !bondsBackedUp && now - connectedSince > 3000) {
    NVSUtils::saveSlotBonds(_currentSlot);
    bondsBackedUp = true;
  }
  _wasConnected = connected;

#if ENABLE_IDLE_MOUSE_SIM
  const unsigned long idleMouseSimInactivityMs =
      IDLE_MOUSE_SIM_INACTIVITY_SECONDS * 1000UL;
  if (connected && now - _lastActivityMs >= idleMouseSimInactivityMs) {
    if (_lastAutoMoveMs == 0 ||
        now - _lastAutoMoveMs >= IDLE_MOUSE_SIM_INTERVAL_MS) {
      int8_t y = _autoMovePositive ? 5 : -5;
      _bleManager.sendMouseReport(0, 0, y, 0);
      _autoMovePositive = !_autoMovePositive;
      _lastAutoMoveMs = now;
    }
  }
#endif

  static unsigned long lastStatus = 0;
#if ENABLE_DEBUG_LOGS && DEBUG_BLE_STATUS
  if (now - lastStatus > 5000) {
    lastStatus = now;
    Serial.printf("[Status] Slot %d | BLE: %s\n", _currentSlot + 1,
                  connected ? "CONNECTED" : "waiting for pairing...");
  }
#endif
}

void Bridge::switchToSlot(uint8_t slot) {
  if (slot >= NUM_DEVICE_SLOTS)
    return;

  if (slot == _currentSlot) {
#if ENABLE_DEBUG_LOGS && DEBUG_DEVICE_SWITCHING
    Serial.printf("[BLE] Already on slot %d\n", slot + 1);
#endif
    if (LED_FEEDBACK_PIN >= 0) {
      for (int i = 0; i <= slot; i++) {
        digitalWrite(LED_FEEDBACK_PIN, HIGH);
        delay(150);
        digitalWrite(LED_FEEDBACK_PIN, LOW);
        delay(150);
      }
    }
    return;
  }

#if ENABLE_DEBUG_LOGS && DEBUG_DEVICE_SWITCHING
  Serial.printf("[BLE] Switching from slot %d to slot %d\n", _currentSlot + 1,
                slot + 1);
#endif

  // 1. Save current BLE bonds
  NVSUtils::saveSlotBonds(_currentSlot);

  // 2. Save new slot index
  _preferences.begin("usb-ble", false);
  _preferences.putUChar("slot", slot);
  _preferences.end();

  // 3. LED feedback
  if (LED_FEEDBACK_PIN >= 0) {
    for (int i = 0; i <= slot; i++) {
      digitalWrite(LED_FEEDBACK_PIN, HIGH);
      delay(150);
      digitalWrite(LED_FEEDBACK_PIN, LOW);
      delay(150);
    }
  }

  // 4. Cleanup USB
  usb_host_device_free_all();

#if ENABLE_DEBUG_LOGS && DEBUG_DEVICE_SWITCHING
  Serial.println("[System] Restarting to apply new slot settings...");
#endif
  delay(500);
  ESP.restart();
}

void Bridge::onKeyboardReport(const uint8_t *data, size_t length) {
  _lastActivityMs = millis();
  _lastAutoMoveMs = 0;

  if (length < sizeof(hid_keyboard_input_report_boot_t))
    return;

  hid_keyboard_input_report_boot_t *kb_report =
      (hid_keyboard_input_report_boot_t *)data;

  // Check for device switching combo
  if (checkDeviceSwitchCombo(kb_report->key)) {
    return;
  }

#if ENABLE_LATENCY_TRACKING
  unsigned long pathStartUs = micros();
#endif

#if ENABLE_DEBUG_LOGS && DEBUG_KEYBOARD_REPORTS
  Serial.printf("[KB] mod:0x%02X keys:[%02X %02X %02X %02X %02X %02X]\n",
                kb_report->modifier.val, kb_report->key[0], kb_report->key[1],
                kb_report->key[2], kb_report->key[3], kb_report->key[4],
                kb_report->key[5]);
#endif

  // Forward to BLE
  _bleManager.sendKeyboardReport(kb_report->key, kb_report->modifier.val);

#if ENABLE_DEBUG_LOGS && ENABLE_LATENCY_TRACKING
  Serial.printf("[Perf] KB USB->BLE path: %lu us\n", micros() - pathStartUs);
#endif
}

void Bridge::onMouseReport(const uint8_t *data, size_t length) {
  _lastActivityMs = millis();
  _lastAutoMoveMs = 0;

  // USB boot mouse report layout:
  //   byte 0: buttons (bit0=left, bit1=right, bit2=middle)
  //   byte 1: X displacement (signed)
  //   byte 2: Y displacement (signed)
  //   byte 3: wheel (signed, optional)
  if (length < 3)
    return;

  uint8_t buttons = data[0];
  int8_t x = (int8_t)data[1];
  int8_t y = (int8_t)data[2];
  int8_t wheel = (length >= 4) ? (int8_t)data[3] : 0;

#if ENABLE_DEBUG_LOGS && DEBUG_MOUSE_REPORTS
  static uint32_t mouseReportCounter = 0;
  mouseReportCounter++;
  if (MOUSE_REPORT_LOG_SAMPLING <= 1 ||
      (mouseReportCounter % MOUSE_REPORT_LOG_SAMPLING) == 0) {
    Serial.printf("[Mouse] btn:0x%02X x:%d y:%d wheel:%d\n", buttons, x, y,
                  wheel);
  }
#endif

  _bleManager.sendMouseReport(buttons, x, y, wheel);
}

bool Bridge::checkDeviceSwitchCombo(const uint8_t *keys) {
  if (!ENABLE_DEVICE_SWITCHING)
    return false;

  bool hasScrollLock = false;
  uint8_t numberKey = 0;

  for (int i = 0; i < 6; i++) {
    if (keys[i] == HID_KEY_SCROLL_LOCK)
      hasScrollLock = true;
    if (keys[i] >= HID_KEY_1 && keys[i] <= HID_KEY_6) {
      numberKey = keys[i] - HID_KEY_1 + 1;
    }
  }

  if (hasScrollLock && numberKey > 0 && numberKey <= NUM_DEVICE_SLOTS) {
#if ENABLE_DEBUG_LOGS && DEBUG_DEVICE_SWITCHING
    Serial.printf("[Switch] Scroll Lock + %d detected\n", numberKey);
#endif
    switchToSlot(numberKey - 1);
    return true;
  }

  return false;
}
