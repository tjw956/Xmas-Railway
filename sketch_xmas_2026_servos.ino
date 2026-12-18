// Weaver Christmas Railway Animation Controller V2.1 2026
// FS90R continuous rotation servos, Arduino Mega 2560
// V2.1: disable each servo PWM signal when idle to prevent neutral drift.

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm(0x40);

// SERVO 1 - ADJUSTABLE SETTINGS
const int SENSOR_1 = 22;
const int CHANNEL_1 = 0;
const int RUN_SPEED_1 = 1600;        // Running pulse (microseconds)
const unsigned long RUN_TIME_1 = 20000UL; // Milliseconds

// SERVO 2 - ADJUSTABLE SETTINGS
//const int SENSOR_2 = 23;
// Sensor on Pin D23 on the Mega is not selected - can be use later
const int SENSOR_2 = 22;
const int CHANNEL_2 = 1;
const int RUN_SPEED_2 = 1600;
const unsigned long RUN_TIME_2 = 20000UL;

// Each animation has independent state and timing.
struct Animation {
  int sensor;
  int channel;
  int runPulse;
  unsigned long runTime;
  bool running;
  bool armed;
  unsigned long startTime;
};

Animation servo1 = {
  SENSOR_1, CHANNEL_1, RUN_SPEED_1,
  RUN_TIME_1, false, false, 0
};

Animation servo2 = {
  SENSOR_2, CHANNEL_2, RUN_SPEED_2,
  RUN_TIME_2, false, false, 0
};

void updateAnimation(Animation &a, int servoNumber,
                     unsigned long now);

void setup() {
  Serial.begin(9600);
  pinMode(SENSOR_1, INPUT);
  pinMode(SENSOR_2, INPUT);

  Wire.begin();
  pwm.begin();
  pwm.setPWMFreq(50);
  delay(100);

  // Disable both PWM signals at startup. The servos remain powered.
  pwm.setPWM(CHANNEL_1, 0, 4096);
  pwm.setPWM(CHANNEL_2, 0, 4096);

  Serial.println("Christmas Railway");
  Serial.println("Animation Controller V2.1 - FS90R");
  Serial.println("Waiting for sensor detection");
}

void updateAnimation(Animation &a, int servoNumber,
                     unsigned long now) {
  bool detected = digitalRead(a.sensor) == LOW;

  // Stop when the timer expires; ignore triggers while running.
  if (a.running) {
    if (now - a.startTime >= a.runTime) {
      pwm.setPWM(a.channel, 0, 4096); // Fully OFF until next trigger
      a.running = false;
      Serial.print("Servo ");
      Serial.print(servoNumber);
      Serial.println(" - Stopped");
    }
    return;
  }

  // Rearm only when the sensor is clear while idle.
  if (!detected) {
    a.armed = true;
    return;
  }

  // A new detection starts one timed rotation.
  if (a.armed) {
    a.armed = false;
    a.running = true;
    a.startTime = now;
    pwm.writeMicroseconds(a.channel, a.runPulse);
    Serial.print("Servo ");
    Serial.print(servoNumber);
    Serial.println(" - Rotating");
  }
}

void loop() {
  unsigned long now = millis();
  updateAnimation(servo1, 1, now);
  updateAnimation(servo2, 2, now);
}
