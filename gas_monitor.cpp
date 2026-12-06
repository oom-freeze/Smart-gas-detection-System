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

bool initDisplay(void) {
  byte addr = findOledAddress();
  if (addr == 0) {
    Serial.println("OLED not found. Check SDA/SCL/VDD/GND wiring.");
    return false;
  }
  if (!display.begin(SSD1306_SWITCHCAPVCC, addr)) {
    Serial.println("SSD1306 init failed.");
    return false;
  }
  display.setTextColor(SSD1306_WHITE);
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 8);
  display.println("Gas Leak");
  display.println("Detector");
  display.display();
  delay(2000);
  return true;
}

void warmUpSensor(void) {
  for (int i = WARMUP_SECONDS; i > 0; i--) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Warming up MQ sensor");
    display.setTextSize(3);
    display.setCursor(0, 28);
    display.print(i);
    display.print("s");
    display.display();

    digitalWrite(GREEN_LED, i % 2);
    digitalWrite(RED_LED, i % 2);
    Serial.print("Warming up... ");
    Serial.print(i);
    Serial.println("s left");
    delay(1000);
  }
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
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

void updateDisplay(const SensorData *d) {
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

  display.setTextSize(2);
  display.setCursor(0, 40);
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
}