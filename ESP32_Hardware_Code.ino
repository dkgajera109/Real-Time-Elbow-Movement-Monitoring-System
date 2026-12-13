
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <math.h>

#define MPU1 0x68
#define MPU2 0x69

#define SDA_PIN 21
#define SCL_PIN 22
#define SERVO_PIN 18

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo elbowServo;

float angle1 = 0;
float angle2 = 0;
float elbowAngle = 0;

void initializeMPU(byte address) {
  Wire.beginTransmission(address);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  Wire.beginTransmission(address);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission(true);
}

bool readMPU(byte address, float &ax, float &ay, float &az) {
  Wire.beginTransmission(address);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(address, (uint8_t)6, (uint8_t)true) != 6) {
    return false;
  }

  int16_t rawAX = Wire.read() << 8 | Wire.read();
  int16_t rawAY = Wire.read() << 8 | Wire.read();
  int16_t rawAZ = Wire.read() << 8 | Wire.read();

  ax = rawAX / 16384.0;
  ay = rawAY / 16384.0;
  az = rawAZ / 16384.0;

  return true;
}

float calculateAngle(byte address) {
  float ax, ay, az;

  if (!readMPU(address, ax, ay, az)) {
    return -1;
  }

  float angle = atan2(ay, sqrt(ax * ax + az * az)) * 180.0 / PI;

  return fabs(angle);
}

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  initializeMPU(MPU1);
  initializeMPU(MPU2);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED initialization failed");
    while (true);
  }

  elbowServo.setPeriodHertz(50);
  elbowServo.attach(SERVO_PIN, 500, 2500);
  elbowServo.write(0);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Elbow Monitoring");
  display.println("System Starting...");
  display.display();

  delay(1500);
}

void loop() {
  angle1 = calculateAngle(MPU1);
  angle2 = calculateAngle(MPU2);

  if (angle1 < 0 || angle2 < 0) {
    Serial.println("MPU6050 reading error");

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Sensor Error!");
    display.display();

    delay(500);
    return;
  }

  elbowAngle = fabs(angle2 - angle1);

  if (elbowAngle > 120) {
    elbowAngle = 120;
  }

  elbowServo.write((int)elbowAngle);

  Serial.print("Upper Arm Angle: ");
  Serial.print(angle1);
  Serial.println(" deg");

  Serial.print("Forearm Angle: ");
  Serial.print(angle2);
  Serial.println(" deg");

  Serial.print("Elbow Angle: ");
  Serial.print(elbowAngle);
  Serial.println(" deg");

  Serial.println("----------------------");

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("ELBOW MONITORING");

  display.setCursor(0, 16);
  display.print("MPU1: ");
  display.print(angle1, 1);
  display.println(" deg");

  display.setCursor(0, 30);
  display.print("MPU2: ");
  display.print(angle2, 1);
  display.println(" deg");

  display.setCursor(0, 46);
  display.print("ELBOW: ");
  display.print(elbowAngle, 1);
  display.println(" deg");

  display.display();

  delay(300);
}
