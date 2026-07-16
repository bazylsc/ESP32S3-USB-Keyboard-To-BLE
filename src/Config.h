/**
 * @file Config.h
 * @brief Global configuration constants for the USB-to-BLE Bridge.
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// CONFIGURATION - Edit these to customize behavior
// ============================================================================

/** @brief Device names for each slot (will show up in Bluetooth settings) */
#define DEVICE_NAME_1 "USB-BLE Dev 1"
#define DEVICE_NAME_2 "USB-BLE Dev 2"
#define DEVICE_NAME_3 "USB-BLE Dev 3"
#define DEVICE_NAME_4 "USB-BLE Dev 4"
#define DEVICE_NAME_5 "USB-BLE Dev 5"
#define DEVICE_NAME_6 "USB-BLE Dev 6"

/** @brief Manufacturer name reported over BLE */
#define DEVICE_MANUFACTURER "ESP32-S3"

/** @brief Battery level reported over BLE (0-100) */
#define BATTERY_LEVEL 100

/** @brief Number of available device slots */
#define NUM_DEVICE_SLOTS 6

/** @brief Key combo for device switching: Scroll Lock + number key */
#define ENABLE_DEVICE_SWITCHING true

/** @brief Enable periodic mouse movement after inactivity timeout. */
#define ENABLE_IDLE_MOUSE_SIM true

/** @brief Idle time before simulated mouse movement starts (seconds). */
#define IDLE_MOUSE_SIM_INACTIVITY_SECONDS 60

/** @brief Interval between simulated mouse movements (milliseconds). */
#define IDLE_MOUSE_SIM_INTERVAL_MS 500

// ============================================================================
// DEBUG LOGGING CONFIGURATION
// ============================================================================

/** @brief Master switch for all application debug logging. */
#ifndef ENABLE_DEBUG_LOGS
#define ENABLE_DEBUG_LOGS 1
#endif

/** @brief USB connect/disconnect/transfer event logs. */
#ifndef DEBUG_USB_EVENTS
#define DEBUG_USB_EVENTS 1
#endif

/** @brief BLE init/status logs. */
#ifndef DEBUG_BLE_STATUS
#define DEBUG_BLE_STATUS 1
#endif

/** @brief Slot switching and combo detection logs. */
#ifndef DEBUG_DEVICE_SWITCHING
#define DEBUG_DEVICE_SWITCHING 1
#endif

/** @brief Per-report keyboard logs (high frequency). */
#ifndef DEBUG_KEYBOARD_REPORTS
#define DEBUG_KEYBOARD_REPORTS 1
#endif

/** @brief Per-report mouse logs (very high frequency). */
#ifndef DEBUG_MOUSE_REPORTS
#define DEBUG_MOUSE_REPORTS 0
#endif

/** @brief NVS bond load/save logs. */
#ifndef DEBUG_NVS_OPERATIONS
#define DEBUG_NVS_OPERATIONS 0
#endif

/** @brief Optional keyboard USB->BLE path latency measurement logs. */
#ifndef ENABLE_LATENCY_TRACKING
#define ENABLE_LATENCY_TRACKING 0
#endif

/** @brief Log every Nth mouse report when DEBUG_MOUSE_REPORTS is enabled. */
#ifndef MOUSE_REPORT_LOG_SAMPLING
#define MOUSE_REPORT_LOG_SAMPLING 1
#endif

/**
 * @brief LED feedback pin (blinks to show current slot)      
 * Set to -1 to disable, or use your board's built-in LED pin
 */
#define LED_FEEDBACK_PIN 2

#endif // CONFIG_H
