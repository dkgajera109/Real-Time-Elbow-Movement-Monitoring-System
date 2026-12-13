from framebuf import FrameBuffer, MONO_VLSB


class SSD1306_I2C:

    def __init__(self, width, height, i2c, addr=0x3C):

        self.width = width
        self.height = height
        self.i2c = i2c
        self.addr = addr

        self.buffer = bytearray(
            width * height // 8
        )

        self.framebuf = FrameBuffer(
            self.buffer,
            width,
            height,
            MONO_VLSB
        )

        self.init_display()


    def write_cmd(self, cmd):

        self.i2c.writeto(
            self.addr,
            bytes([0x80, cmd])
        )


    def write_data(self, data):

        self.i2c.writeto(
            self.addr,
            bytes([0x40]) + data
        )


    def init_display(self):

        commands = [
            0xAE,
            0x20, 0x00,
            0x40,
            0xA1,
            0xC8,
            0x81, 0x7F,
            0xA6,
            0xA8, 0x3F,
            0xD3, 0x00,
            0xD5, 0x80,
            0xD9, 0xF1,
            0xDA, 0x12,
            0xDB, 0x20,
            0x8D, 0x14,
            0xAF
        ]

        for command in commands:
            self.write_cmd(command)

        self.fill(0)
        self.show()


    def fill(self, color):

        self.framebuf.fill(color)


    def text(self, string, x, y):

        self.framebuf.text(
            string,
            x,
            y,
            1
        )


    def show(self):

        for page in range(8):

            self.write_cmd(0xB0 + page)
            self.write_cmd(0x00)
            self.write_cmd(0x10)

            start = page * 128
            end = start + 128

            self.write_data(
                self.buffer[start:end]
            )
