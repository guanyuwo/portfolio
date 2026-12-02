import sensor, image, time
from machine import UART
from pyb import LED

uart = UART(2, baudrate=115200)

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QQVGA)
sensor.set_framerate(60)
sensor.set_auto_whitebal(False)
sensor.set_brightness(300)##louxia250 loushang
sensor.skip_frames(time = 2000)
#sensor.set_brightness(300)
clock = time.clock()

# 红色色块阈值
thresholds = [(0, 100, 14, 127, -12, 127)]#(43, 69, 89, 29, -6, 52)#QvgaQ(48, 86, 84, 25, -33, 39)
last_area = 0
last_x = 0
last_y = 0
white = LED(4)
white.on()
while True:
    clock.tick()
    img = sensor.snapshot()
    blobs = img.find_blobs(thresholds, pixels_threshold=50, area_threshold=50, merge=False)#100 100 true  #25 50 #50 50

    if blobs:
        largest_blob = max(blobs, key=lambda b: b.pixels())
        x, y = largest_blob.cx(), largest_blob.cy()
        area = largest_blob.pixels()
        last_x = x
        last_y = y
        # 绘图
        img.draw_rectangle(largest_blob.rect(), color=(255, 0, 0))
        img.draw_cross(x, y, color=(0, 255, 0))
        img.draw_string(x, y, "({},{})".format(x, y), color=(255,255,0))

        # 构造 6 字节数据
        tx_buf = bytearray(6)
        tx_buf[0] = (x >> 8) & 0xFF
        tx_buf[1] = x & 0xFF
        tx_buf[2] = (y >> 8) & 0xFF
        tx_buf[3] = y & 0xFF
        tx_buf[4] = (area >> 8) & 0xFF
        tx_buf[5] = area & 0xFF

        uart.write(tx_buf)  # 发送 6 字节
        print("Send -> X:{}, Y:{}, Area:{}".format(x, y, area))
        print("tx_buf (dec):", list(tx_buf))  # 输出：[1, 64, 0, 240, 3, 232]
    else:
        x = last_x
        y = last_y
        area = 0
        print("No blob found -> X:{}, Y:{}, Area:{}".format(x, y, area))

    # 构造 6 字节数据（无论有无色块都使用当前计算出的x、y、area）
        tx_buf = bytearray(6)
        tx_buf[0] = (x >> 8) & 0xFF
        tx_buf[1] = x & 0xFF
        tx_buf[2] = (y >> 8) & 0xFF
        tx_buf[3] = y & 0xFF
        tx_buf[4] = (area >> 8) & 0xFF
        tx_buf[5] = area & 0xFF
        uart.write(tx_buf)  # 发送 6 字节
    print("FPS:", clock.fps())
