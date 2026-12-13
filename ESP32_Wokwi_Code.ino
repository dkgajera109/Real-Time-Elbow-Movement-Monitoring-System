#include <Wire.h>
#include <math.h>

#define MPU1 0x68
#define MPU2 0x69

#define OLED 0x3C
#define SERVO 18

#define V1_PIN 34
#define V2_PIN 35
#define VE_PIN 32


// ================= MPU =================

void wakeMPU(byte addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission();
}


void readMPU(byte addr, int16_t &ax, int16_t &ay, int16_t &az) {

  Wire.beginTransmission(addr);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(addr, (byte)6);

  if (Wire.available() >= 6) {
    ax = (Wire.read() << 8) | Wire.read();
    ay = (Wire.read() << 8) | Wire.read();
    az = (Wire.read() << 8) | Wire.read();
  }
}


// =============== ANGLE =================

float getAngle(int16_t ax, int16_t ay, int16_t az) {

  float x = ax / 16384.0;
  float y = ay / 16384.0;
  float z = az / 16384.0;

  float angle = atan2(y, sqrt(x * x + z * z))
                * 180.0 / PI;

  // Convert to positive angle
  angle = fabs(angle);

  // Limit to elbow working range
  if (angle > 120)
    angle = 120;

  return angle;
}


// =============== SERVO =================

void moveServo(float angle) {

  int pulse = 500 + angle * 2000 / 180;

  int duty = pulse * 65535L / 20000;

  ledcWrite(SERVO, duty);
}


// =============== OLED ==================

void oledCommand(byte c) {

  Wire.beginTransmission(OLED);
  Wire.write(0x00);
  Wire.write(c);
  Wire.endTransmission();
}


void oledData(byte d) {

  Wire.beginTransmission(OLED);
  Wire.write(0x40);
  Wire.write(d);
  Wire.endTransmission();
}


void oledInit() {

  byte cmd[] = {
    0xAE,
    0xD5, 0x80,
    0xA8, 0x3F,
    0xD3, 0x00,
    0x40,
    0x8D, 0x14,
    0x20, 0x00,
    0xA1,
    0xC8,
    0xDA, 0x12,
    0x81, 0x7F,
    0xD9, 0xF1,
    0xDB, 0x40,
    0xA4,
    0xA6,
    0xAF
  };

  for (int i = 0; i < sizeof(cmd); i++)
    oledCommand(cmd[i]);
}


void oledClear() {

  for (byte page = 0; page < 8; page++) {

    oledCommand(0xB0 + page);
    oledCommand(0x00);
    oledCommand(0x10);

    for (int i = 0; i < 128; i++)
      oledData(0);
  }
}


// =============== SIMPLE FONT ===========

const byte font[10][5] = {

  {0x3E,0x51,0x49,0x45,0x3E},
  {0x00,0x42,0x7F,0x40,0x00},
  {0x42,0x61,0x51,0x49,0x46},
  {0x21,0x41,0x45,0x4B,0x31},
  {0x18,0x14,0x12,0x7F,0x10},
  {0x27,0x45,0x45,0x45,0x39},
  {0x3C,0x4A,0x49,0x49,0x30},
  {0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36},
  {0x06,0x49,0x49,0x29,0x1E}
};


void digit(int n) {

  if (n < 0 || n > 9)
    return;

  for (int i = 0; i < 5; i++)
    oledData(font[n][i]);

  oledData(0);
}


void number(int n, byte page) {

  if (n < 0)
    n = 0;

  if (n > 120)
    n = 120;

  oledCommand(0xB0 + page);
  oledCommand(0x00);
  oledCommand(0x10);

  if (n >= 100) {

    digit(n / 100);
    digit((n / 10) % 10);
    digit(n % 10);

  } else if (n >= 10) {

    digit(n / 10);
    digit(n % 10);

  } else {

    digit(n);
  }
}


// =============== SETUP =================

void setup() {

  Serial.begin(115200);

  Wire.begin(21, 22);

  wakeMPU(MPU1);
  wakeMPU(MPU2);

  oledInit();
  oledClear();

  ledcAttach(SERVO, 50, 16);

  pinMode(V1_PIN, INPUT);
  pinMode(V2_PIN, INPUT);
  pinMode(VE_PIN, INPUT);

  Serial.println("ELBOW SYSTEM READY");
}


// =============== LOOP ==================

void loop() {

  int16_t ax1, ay1, az1;
  int16_t ax2, ay2, az2;

  // Read MPU1
  readMPU(MPU1, ax1, ay1, az1);

  // Read MPU2
  readMPU(MPU2, ax2, ay2, az2);


  // Calculate angles
  float mpu1Angle =
      getAngle(ax1, ay1, az1);

  float mpu2Angle =
      getAngle(ax2, ay2, az2);


  // Elbow angle
  float elbowAngle =
      fabs(mpu2Angle - mpu1Angle);

  if (elbowAngle > 120)
    elbowAngle = 120;


  // Read voltages
  float v1 =
      analogRead(V1_PIN) * 3.3 / 4095.0;

  float v2 =
      analogRead(V2_PIN) * 3.3 / 4095.0;

  float ve =
      analogRead(VE_PIN) * 3.3 / 4095.0;


  // Servo
  moveServo(elbowAngle);


  // ========== SERIAL OUTPUT ==========

  Serial.print("MPU1: ");
  Serial.print(mpu1Angle, 1);
  Serial.print(" deg  ");
  Serial.print(v1, 2);
  Serial.println(" V");

  Serial.print("MPU2: ");
  Serial.print(mpu2Angle, 1);
  Serial.print(" deg  ");
  Serial.print(v2, 2);
  Serial.println(" V");

  Serial.print("ELBOW: ");
  Serial.print(elbowAngle, 1);
  Serial.print(" deg  ");
  Serial.print(ve, 2);
  Serial.println(" V");

  Serial.println("----------------------");


  // ========== OLED ==========

  oledClear();

  // MPU1 angle
  number((int)mpu1Angle, 0);

  // MPU2 angle
  number((int)mpu2Angle, 2);

  // Elbow angle
  number((int)elbowAngle, 4);


  delay(300);
}
