#include "gas_monitor.h"

SensorData data = {0, 0.0, 0.0, false, LEVEL_SAFE, ENV_OK};
unsigned long lastSerialPrint = 0;
GasLevel previousLevel = LEVEL_SAFE;

void setup() {
  Serial.begin(9600);
  initHardware();

  // If the OLED fails, keep going: LEDs, buzzer and Serial still work
  if (!initDisplay()) {
    Serial.println("Continuing WITHOUT display. Monitoring is still active.");
  }

  warmUpSensor();
  Serial.println("Gas Leakage Detection System started.");
}

void loop() {
  data.gasValue = readGasSensor();
  readDHT(&data);
  data.envStatus = checkEnvironment(&data);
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