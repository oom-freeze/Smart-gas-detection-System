PROJECT: Smart Gas Leakage Detection System
COURSE: 23CSE201 – Procedural Programming using C
TEAM: Hari Preeth Rajan (BL.SC.U4CSE25212), Jaswin V (BL.SC.U4CSE25217), S Sachin Pranov (BL.SC.U4CSE25248)
BOARD: Arduino UNO R4 Minima

FILES:
GasLeakDetector.ino – Main sketch containing setup() and loop().
gas_monitor.h – Pin definitions, thresholds, environmental limits, data types, and function prototypes.
gas_monitor.cpp – Sensor acquisition, environmental validation, OLED display, LED, buzzer, and Serial Monitor implementations.

LIBRARIES:
Wire, Adafruit GFX Library, Adafruit SSD1306, and DHT sensor library.

RUN:
Open GasLeakDetector.ino in Arduino IDE. Install the Arduino UNO R4 board package and the listed libraries. Select Arduino UNO R4 Minima and the corresponding serial port, connect the board, compile, and upload. Open Serial Monitor at 9600 baud. Allow the MQ-5 sensor to complete its 30-second warm-up and the system automatically continues monitoring using LEDs, buzzer, and Serial Monitor.
