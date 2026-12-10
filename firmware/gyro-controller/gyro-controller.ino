// MPU6050 tilt controller: sends "roll,pitch,button" over USB ~50 times a second
// Same output format as the joystick, so the Chennai Flight game works unchanged.
// Wiring (all on the ESP32's left side): VCC->D25, GND->GND, SCL->D26, SDA->D27
#include <Wire.h>

const int PIN_PWR = 25, PIN_SCL = 26, PIN_SDA = 27;
const uint8_t MPU = 0x68;      // MPU6050 I2C address (AD0 pin left unconnected = 0x68)
const float ALPHA = 0.98f;     // complementary filter: 98% gyro, 2% accelerometer
const float LIMIT = 45.0f;     // output range -45..45, same as the joystick
float gbx = 0, gby = 0;        // gyro bias, measured at startup
float roll = 0, pitch = 0;
uint32_t last;
bool found = false;

bool readRaw(int16_t v[7]) {   // accel X Y Z, temperature, gyro X Y Z
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU, 14) != 14) return false;
  for (int i = 0; i < 7; i++) {
    int hi = Wire.read();
    int lo = Wire.read();
    v[i] = (int16_t)((hi << 8) | lo);
  }
  return true;
}

bool wake() {                  // wake up: write 0 to power register 0x6B
  Wire.beginTransmission(MPU);
  Wire.write(0x6B);
  Wire.write(0);
  return Wire.endTransmission() == 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PWR, OUTPUT);
  digitalWrite(PIN_PWR, HIGH);   // power the sensor from D25
  delay(150);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  found = wake();
  if (!found) return;
  delay(100);

  // keep the sensor still for 1 second while we measure the gyro's bias
  int16_t v[7];
  long sx = 0, sy = 0;
  int n = 0;
  for (int i = 0; i < 200; i++) {
    if (readRaw(v)) { sx += v[4]; sy += v[5]; n++; }
    delay(5);
  }
  if (n) { gbx = sx / (float)n / 131.0f; gby = sy / (float)n / 131.0f; }
  if (readRaw(v)) {              // start from the accelerometer's angle
    float ax = v[0] / 16384.0f, ay = v[1] / 16384.0f, az = v[2] / 16384.0f;
    roll = atan2f(ay, az) * RAD_TO_DEG;
    pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;
  }
  last = micros();
}

void loop() {
  if (!found) {
    Serial.println("MPU6050 not found - check VCC, GND, SCL, SDA wires");
    delay(1000);
    return;
  }
  int16_t v[7];
  static int16_t pv[7];
  static int same = 0;
  if (!readRaw(v)) {             // sensor stopped answering (loose wire?): restart I2C and wake it
    Serial.println("# sensor lost - reconnecting");
    Wire.end();
    Wire.begin(PIN_SDA, PIN_SCL, 400000);
    wake();
    delay(20);
    return;
  }
  // a real sensor always jitters; 10 identical readings = it lost power and restarted asleep
  same = memcmp(v, pv, sizeof v) == 0 ? same + 1 : 0;
  memcpy(pv, v, sizeof v);
  if (same >= 10) { Serial.println("# sensor froze - woke it up"); wake(); same = 0; }

  uint32_t now = micros();
  float dt = (now - last) / 1e6f;
  last = now;

  float ax = v[0] / 16384.0f, ay = v[1] / 16384.0f, az = v[2] / 16384.0f;  // g
  float gx = v[4] / 131.0f - gbx, gy = v[5] / 131.0f - gby;                // deg/s
  float accRoll = atan2f(ay, az) * RAD_TO_DEG;
  float accPitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;

  roll = ALPHA * (roll + gx * dt) + (1 - ALPHA) * accRoll;
  pitch = ALPHA * (pitch + gy * dt) + (1 - ALPHA) * accPitch;

  float r = roll > LIMIT ? LIMIT : (roll < -LIMIT ? -LIMIT : roll);
  float p = pitch > LIMIT ? LIMIT : (pitch < -LIMIT ? -LIMIT : pitch);
  Serial.printf("%.1f,%.1f,0\n", r, p);
  delay(10);   // ~100 readings a second
}
