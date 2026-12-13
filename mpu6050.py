class MPU6050:

    def __init__(self, i2c, address=0x68):

        self.i2c = i2c
        self.address = address

        # Wake up MPU6050
        self.i2c.writeto_mem(
            self.address,
            0x6B,
            b'\x00'
        )

        # Accelerometer range = +/-2g
        self.i2c.writeto_mem(
            self.address,
            0x1C,
            b'\x00'
        )


    def get_accel(self):

        data = self.i2c.readfrom_mem(
            self.address,
            0x3B,
            6
        )

        ax = self.convert(data[0], data[1])
        ay = self.convert(data[2], data[3])
        az = self.convert(data[4], data[5])

        ax = ax / 16384
        ay = ay / 16384
        az = az / 16384

        return ax, ay, az


    def convert(self, high, low):

        value = (high << 8) | low

        if value & 0x8000:
            value -= 65536

        return value
