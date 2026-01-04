#ifndef MAIN_H
#define MAIN_H

#include <Arduino.h>
#include <EEPROM.h>
#include <AM2320_asukiaaa.h>
#include <Adafruit_NeoPixel.h>


/**************************************************/
/****************** CONSTANTS *********************/
/**************************************************/

// MySensors Configuration
// #define MY_DEBUG
#define MY_SPLASH_SCREEN_DISABLED
// #define MY_TRANSPORT_UPLINK_CHECK_DISABLED
// #define MY_PARENT_NODE_IS_STATIC
// #define MY_PARENT_NODE_ID 0
#define MY_RADIO_RF24
#define MY_NODE_ID 5
#include <MySensors.h> // must be included after MySensors defines or will get redefined errors
#define CHILD_ID_TEMP 0
#define CHILD_ID_HUM 1
#define CHILD_ID_MIN_TEMP 2
#define CHILD_ID_MAX_TEMP 3

// Update intervals
static const uint64_t UPDATE_INTERVAL = 5000;
static const uint8_t FORCE_UPDATE_N_READS = 10;

// Pin definitions
#define RELAY1_PIN 3
#define RELAY2_PIN 4
#define LED_PIN 6

// EEPROM addresses for storing temperature thresholds
#define EEPROM_MIN_TEMP_ADDR 0
#define EEPROM_MAX_TEMP_ADDR 4
#define EEPROM_INIT_FLAG_ADDR 8

// Default temperature values
#define DEFAULT_MIN_TEMP 24.0f
#define DEFAULT_MAX_TEMP 26.0f

// LED Colors
#define COLOR_OFF 0x000000
#define COLOR_RED 0x0A0000
#define COLOR_GREEN 0x000A00
#define COLOR_BLUE 0x00000A
#define COLOR_YELLOW 0x0A0A00

/**************************************************/
/****************** ENUMS *************************/
/**************************************************/

// Parameter save modes
enum ParameterSaveMode {
  SAVE_MIN,
  SAVE_MAX,
  SAVE_BOTH
};

/**************************************************/
/****************** Forward declarations **********/
/**************************************************/

void SendTemperatureSensor();
void ShowLeds();
void LoadTemperatureLimits();
void SaveTemperatureLimits(ParameterSaveMode mode);
void ControlTemperature();

#endif // MAIN_H
