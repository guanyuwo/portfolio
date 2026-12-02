import time
from pyb import LED #导入LED
from machine import Pin # 从pyb导入Pin

print('Start test LED\r\n') # 通过串口3输出提示信息 C8为TX C9为RX
red = LED(1)    # 定义一个LED1   红灯
green = LED(2)  # 定义一个LED2   绿灯
blue = LED(3)   # 定义一个LED3   蓝灯
white = LED(4)  # 定义一个LED4   照明灯
key = Pin("C7", Pin.IN)
key_val = 1

while(True):
    if key.value():
        key_val = 1
    else:
        key_val = 0

    if key_val:
        white.off()        # 打开红灯
    else:
        white.on()       # 关闭红灯






