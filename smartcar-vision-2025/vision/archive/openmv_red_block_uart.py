import sensor, image, time
from pyb import UART

# 初始化串口（默认 UART3，TX=P4, RX=P5）
#uart = UART(3, 115200)

# 初始化摄像头
sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)  # 320x240
sensor.skip_frames(time = 2000)
clock = time.clock()

# 红色在 LAB 色域中的阈值（可使用 OpenMV IDE 工具微调）
red_threshold = (45, 100, 43, 127, 18, 127)

while(True):
    clock.tick()
    img = sensor.snapshot()

    # 找到所有红色色块
    blobs = img.find_blobs([red_threshold], pixels_threshold=200, area_threshold=200, merge=True)

    for blob in blobs:
        x, y = blob.cx(), blob.cy()
        img.draw_rectangle(blob.rect(), color=(0,255,0))
        img.draw_cross(x, y, color=(255,0,0))
        print("Red block at:", x, y)

        # 发送坐标：格式为 "X123Y045Z\r\n"
        #uart.write("X{:03d}Y{:03d}Z".format(x, y))

    # 显示帧率
    img.draw_string(2, 2, "FPS: %.2f" % clock.fps(), color=(255,255,255))
