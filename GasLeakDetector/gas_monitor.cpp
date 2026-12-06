#include "gas_monitor.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64     // change to 32 if your OLED is 128x32
#define DHT_TYPE       DHT11

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
static DHT dht(DHT_PIN, DHT_TYPE);
static unsigned long lastDhtRead = 0;
static bool displayReady = false;   // false = OLED missing/failed, system still runs

static byte findOledAddress(void) {
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      return a;
    }
  }
  return 0;
}

void initHardware(void) {
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  Wire.begin();
  dht.begin();
}

// Starts the OLED and shows "Hello" for 1 second.
// Returns false if the OLED is not available (system keeps running).
bool initDisplay(void) {
  byte addr = findOledAddress();
  if (addr == 0) {
    Serial.println("OLED not found. Check SDA/SCL/VDD/GND wiring.");
    displayReady = false;
    return false;
  }
  if (!display.begin(SSD1306_SWITCHCAPVCC, addr)) {
    Serial.println("SSD1306 init failed.");
    displayReady = false;
    return false;
  }
  displayReady = true;
  display.setTextColor(SSD1306_WHITE);
  display.clearDisplay();
  display.setTextSize(3);
  display.setCursor(10, 20);
  display.print("Hello");
  display.display();
  delay(1000);
  return true;
}

// Short startup warm-up (NOT calibration). Works with or without the OLED.
void warmUpSensor(void) {
  for (int i = WARMUP_SECONDS; i > 0; i--) {
    if (displayReady) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("Sensor warm-up...");
      display.setTextSize(3);
      display.setCursor(0, 28);
      display.print(i);
      display.print("s");
      display.display();
    }

    digitalWrite(GREEN_LED, i % 2);
    digitalWrite(RED_LED, i % 2);
    Serial.print("Sensor warm-up... ");
    Serial.print(i);
    Serial.println("s left");
    delay(1000);
  }
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  Serial.println("Warm-up finished. Readings may still drift until the sensor is fully preheated.");
}

int readGasSensor(void) {
  long total = 0;
  for (int i = 0; i < GAS_SAMPLES; i++) {
    total += analogRead(MQ_PIN);
    delay(2);
  }
  return (int)(total / GAS_SAMPLES);
}

void readDHT(SensorData *d) {
  if (millis() - lastDhtRead < DHT_INTERVAL_MS) {
    return;
  }
  lastDhtRead = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    d->dhtOk = false;
  } else {
    d->temperature = t;
    d->humidity = h;
    d->dhtOk = true;
  }
}

GasLevel classifyGasLevel(int gasValue) {
  if (gasValue > GAS_DANGER_THRESHOLD) {
    return LEVEL_DANGER;
  } else if (gasValue > GAS_WARNING_THRESHOLD) {
    return LEVEL_WARNING;
  }
  return LEVEL_SAFE;
}

const char *levelToText(GasLevel level) {
  if (level == LEVEL_DANGER) {
    return "DANGER!";
  } else if (level == LEVEL_WARNING) {
    return "WARNING";
  }
  return "SAFE";
}

// Checks whether temperature/humidity are inside the range where MQ-5
// readings are considered reliable. This only produces a warning and
// never affects gas alerts.
EnvStatus checkEnvironment(const SensorData *d) {
  if (!d->dhtOk) {
    return ENV_UNKNOWN;
  }

  bool tempLow  = d->temperature < ENV_TEMP_MIN;
  bool tempHigh = d->temperature > ENV_TEMP_MAX;
  bool humLow   = d->humidity < ENV_HUM_MIN;
  bool humHigh  = d->humidity > ENV_HUM_MAX;

  int problems = tempLow + tempHigh + humLow + humHigh;
  if (problems > 1)  return ENV_MULTIPLE;
  if (tempLow)       return ENV_TEMP_LOW;
  if (tempHigh)      return ENV_TEMP_HIGH;
  if (humLow)        return ENV_HUM_LOW;
  if (humHigh)       return ENV_HUM_HIGH;
  return ENV_OK;
}

const char *envToText(EnvStatus status) {
  switch (status) {
    case ENV_TEMP_LOW:  return "ENV: LOW TEMP";
    case ENV_TEMP_HIGH: return "ENV: HIGH TEMP";
    case ENV_HUM_LOW:   return "ENV: LOW HUMIDITY";
    case ENV_HUM_HIGH:  return "ENV: HIGH HUMIDITY";
    case ENV_MULTIPLE:  return "ENV: TEMP+HUMIDITY";
    case ENV_UNKNOWN:   return "ENV: NO DHT DATA";
    default:            return "ENV: OK";
  }
}

// SAFE: green on | WARNING: red steady | DANGER: red fast blink
void updateLeds(GasLevel level) {
  static unsigned long lastToggle = 0;
  static bool redOn = false;

  if (level == LEVEL_SAFE) {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
    redOn = false;
  } else if (level == LEVEL_WARNING) {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
  } else {
    digitalWrite(GREEN_LED, LOW);
    if (millis() - lastToggle >= BLINK_INTERVAL_MS) {
      lastToggle = millis();
      redOn = !redOn;
    }
    digitalWrite(RED_LED, redOn ? HIGH : LOW);
  }
}

// SAFE: silent | WARNING: slow beeps | DANGER: fast beeps
void updateBuzzer(GasLevel level) {
  static unsigned long lastToggle = 0;
  static bool buzzOn = false;

  if (level == LEVEL_SAFE) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzOn = false;
    return;
  }

  unsigned long interval = (level == LEVEL_DANGER) ? 150 : 600;
  if (millis() - lastToggle >= interval) {
    lastToggle = millis();
    buzzOn = !buzzOn;
  }
  digitalWrite(BUZZER_PIN, buzzOn ? HIGH : LOW);
}

// Does nothing if the OLED is unavailable
void updateDisplay(const SensorData *d) {
  if (!displayReady) {
    return;
  }

  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  if (d->dhtOk) {
    display.print("T:");
    display.print(d->temperature, 1);
    display.print("C  H:");
    display.print((int)d->humidity);
    display.print("%");
  } else {
    display.print("DHT11 error (check D2)");
  }

  display.setCursor(0, 16);
  display.print("Gas: ");
  display.print(d->gasValue);

  display.setCursor(0, 28);
  display.print(envToText(d->envStatus));

  display.setTextSize(2);
  display.setCursor(0, 44);
  display.print(levelToText(d->level));

  display.display();
}

void printSerialStatus(const SensorData *d) {
  Serial.print("Gas: ");
  Serial.print(d->gasValue);
  Serial.print(" | Temp: ");
  if (d->dhtOk) {
    Serial.print(d->temperature, 1);
    Serial.print(" C | Humidity: ");
    Serial.print((int)d->humidity);
    Serial.print(" %");
  } else {
    Serial.print("N/A | Humidity: N/A");
  }
  Serial.print(" | Status: ");
  Serial.println(levelToText(d->level));

  if (d->level == LEVEL_DANGER) {
    Serial.println("*** ALERT: GAS LEAK DETECTED! Ventilate the area! ***");
  } else if (d->level == LEVEL_WARNING) {
    Serial.println("Warning: gas level rising.");
  }

  if (d->envStatus != ENV_OK) {
    Serial.print("Environmental warning: ");
    Serial.print(envToText(d->envStatus));
    Serial.println(" - gas readings may be less reliable. Gas alerts remain active.");
  }
}