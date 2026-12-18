
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>


// ---------- Pins ----------
const uint8_t SENSOR_PIN = 2;      // Sensor OUT pin

const uint8_t DF_RX_PIN_ARD = 10;  // Arduino TX  -> DFPlayer RX (via 1k / 10k divider)
const uint8_t DF_TX_PIN_ARD = 11;  // Arduino RX  <- DFPlayer TX

// ---------- Tracks ----------
const uint8_t TRACK_AMBIENT = 2;   // 001.mp3
const uint8_t TRACK_SENSOR  = 1;   // 002.mp3

// Time to stay on track 2 after trigger (ms)
const unsigned long SENSOR_DURATION_MS = 40000;  // 40 seconds

// Volume 0..30
const uint8_t VOLUME = 25;
 
// Sensor active level (for TCRT5000 modules, usually LOW when object detected)
const int ACTIVE_STATE = LOW;

SoftwareSerial mp3Serial(DF_TX_PIN_ARD, DF_RX_PIN_ARD); // RX, TX
DFRobotDFPlayerMini mp3;

// Simple mode state
enum Mode {
  MODE_AMBIENT,
  MODE_SENSOR
};

Mode currentMode = MODE_AMBIENT;
int  lastSensorState = !ACTIVE_STATE;
unsigned long sensorModeStartMs = 0;

// ----- Helper functions -----

void startAmbient() {
  mp3.loop(TRACK_AMBIENT);     // Loop track 1 continuously
  currentMode = MODE_AMBIENT;
}

void startSensorMode() {
  mp3.loop(TRACK_SENSOR);      // Loop track 2 while in sensor mode
  sensorModeStartMs = millis();
  currentMode = MODE_SENSOR;
}

void setup() {
  // Sensor pin setup
  if (ACTIVE_STATE == LOW) {
    // For sensors that pull output LOW when triggered, use INPUT_PULLUP
    pinMode(SENSOR_PIN, INPUT_PULLUP);
  } else {
    pinMode(SENSOR_PIN, INPUT);
  }

  Serial.begin(9600);
  mp3Serial.begin(9600);

  Serial.println(F("Initialising DFPlayer..."));
  if (!mp3.begin(mp3Serial)) {
    Serial.println(F("DFPlayer not responding. Check wiring & SD card."));
    while (true) { delay(1000); }
  }

  mp3.volume(VOLUME);   // Set volume
  startAmbient();       // Begin with ambient track looping
}

void loop() {
  // ---- Read sensor and detect rising edge to ACTIVE_STATE ----
  int sensorState = digitalRead(SENSOR_PIN);

  if (currentMode == MODE_AMBIENT) {
    // Only care about triggers while in ambient mode
    if (sensorState == ACTIVE_STATE && lastSensorState != ACTIVE_STATE) {
      // Edge to active -> switch to sensor mode
      startSensorMode();
    }
  } else if (currentMode == MODE_SENSOR) {
    // Check if sensor-mode time has expired
    unsigned long now = millis();
    if (now - sensorModeStartMs >= SENSOR_DURATION_MS) {
      startAmbient();   // Go back to looping track 1
    }
  }

  lastSensorState = sensorState;

  // ----- Optional serial controls while testing -----
  if (Serial.available()) {
    char c = Serial.read();

    if (c == '1') startAmbient();               // Manually go to track 1
    if (c == '2') startSensorMode();            // Manually go to track 2 mode
    if (c == '+') {                             // Volume up
      uint8_t v = mp3.readVolume();
      if (v < 30) mp3.volume(v + 1);
    }
    if (c == '-') {                             // Volume down
      uint8_t v = mp3.readVolume();
      if (v > 0) mp3.volume(v - 1);
    }
  }
}
