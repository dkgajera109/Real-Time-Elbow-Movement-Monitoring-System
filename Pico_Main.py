from machine import Pin, I2C, PWM
from time import sleep
from math import atan2, sqrt, pi, fabs

from mpu6050 import MPU6050
from ssd1306 import SSD1306_I2C


# I2C
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)

# MPU6050
mpu1 = MPU6050(i2c, 0x68)
mpu2 = MPU6050(i2c, 0x69)

# OLED
oled = SSD1306_I2C(128, 64, i2c, addr=0x3C)

# Servo
servo = PWM(Pin(15))
servo.freq(50)


def get_angle(mpu):

    ax, ay, az = mpu.get_accel()

    angle = atan2(
        ay,
        sqrt(ax * ax + az * az)
    ) * 180 / pi

    angle = fabs(angle)

    if angle > 120:
        angle = 120

    return angle


def move_servo(angle):

    pulse_us = 500 + (angle * 2000 / 180)

    duty = int(
        pulse_us * 65535 / 20000
    )

    servo.duty_u16(duty)


while True:

    # Read upper-arm angle
    angle1 = get_angle(mpu1)

    # Read forearm angle
    angle2 = get_angle(mpu2)

    # Calculate elbow angle
    elbow = fabs(angle2 - angle1)

    if elbow > 120:
        elbow = 120

    # Move servo
    move_servo(elbow)

    # Serial output
    print("MPU1 :", round(angle1, 1), "deg")
    print("MPU2 :", round(angle2, 1), "deg")
    print("ELBOW:", round(elbow, 1), "deg")
    print("--------------------")

    # OLED
    oled.fill(0)

    oled.text(
        "MPU1: {:.0f} deg".format(angle1),
        0,
        0
    )

    oled.text(
        "MPU2: {:.0f} deg".format(angle2),
        0,
        16
    )

    oled.text(
        "ELBOW: {:.0f} deg".format(elbow),
        0,
        32
    )

    oled.show()

    sleep(0.3)
