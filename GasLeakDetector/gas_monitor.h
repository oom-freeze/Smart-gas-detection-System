#ifndef GAS_MONITOR_H
#define GAS_MONITOR_H

#include <Arduino.h>

// ---------- Pin definitions ----------
#define MQ_PIN      A0
#define DHT_PIN     2
#define GREEN_LED   8
#define RED_LED     9
#define BUZZER_PIN  10

// ---------- Thresholds (set from your clean-air baseline) ----------
#define GAS_WARNING_THRESHOLD  300
#define GAS_DANGER_THRESHOLD   400

// ---------- Timing settings ----------
#define WARMUP_SECONDS     30
#define DHT_INTERVAL_MS    2000
#define BLINK_INTERVAL_MS  150
#define GAS_SAMPLES        5

// ---------- Environmental validation limits (check against MQ-5 datasheet) ----------
#define ENV_TEMP_MIN  0.0
#define ENV_TEMP_MAX  50.0
#define ENV_HUM_MIN   20.0
#define ENV_HUM_MAX   90.0

typedef enum {
  LEVEL_SAFE = 0,
  LEVEL_WARNING,
  LEVEL_DANGER
} GasLevel;

typedef enum {
  ENV_OK = 0,
  ENV_TEMP_LOW,
  ENV_TEMP_HIGH,
  ENV_HUM_LOW,
  ENV_HUM_HIGH,
  ENV_MULTIPLE,
  ENV_UNKNOWN
} EnvStatus;

typedef struct {
  int       gasValue;
  float     temperature;
  float     humidity;
  bool      dhtOk;
  GasLevel  level;
  EnvStatus envStatus;
} SensorData;

// ---------- Function declarations ----------
void        initHardware(void);
bool        initDisplay(void);
void        warmUpSensor(void);
int         readGasSensor(void);
void        readDHT(SensorData *d);
GasLevel    classifyGasLevel(int gasValue);
const char *levelToText(GasLevel level);
EnvStatus   checkEnvironment(const SensorData *d);
const char *envToText(EnvStatus status);
void        updateLeds(GasLevel level);
void        updateBuzzer(GasLevel level);
void        updateDisplay(const SensorData *d);
void        printSerialStatus(const SensorData *d);

#endif