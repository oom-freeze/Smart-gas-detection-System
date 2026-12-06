#include "gas_monitor.h"

SensorData data = {0, 0.0, 0.0, false, LEVEL_SAFE};
unsigned long lastSerialPrint = 0;
GasLevel previousLevel = LEVEL_SAFE;

void setup() {
  Serial.begin(9600);
  initHardware();

  if (!initDisplay()) {
    // Display failed: blink red LED forever so the problem is visible
    while (true) {
      digitalWrite(RED_LED, !digitalRead(RED_LED));
      delay(300);
    }
  }

  warmUpSensor();
  Serial.println("Gas Leakage Detection System started.");
}

void loop() {
  data.gasValue = readGasSensor();
  readDHT(&data);
  data.level = classifyGasLevel(data.gasValue);

  updateLeds(data.level);
  updateBuzzer(data.level);
  updateDisplay(&data);

  if (millis() - lastSerialPrint >= 1000 || data.level != previousLevel) {
    lastSerialPrint = millis();
    previousLevel = data.level;
    printSerialStatus(&data);
  }

  delay(50);
}