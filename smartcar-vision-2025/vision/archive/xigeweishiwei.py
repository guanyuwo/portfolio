# 导入必要的模块
import seekfree, pyb
import sensor, image, time, math
import os, tf,gc
from machine import UART

# 初始化串口，波特率为115200，TX是B12，RX是B13
uart = UART(2, baudrate=115200)

sensor.reset()                       # 重置摄像头
sensor.set_pixformat(sensor.RGB565)  # 设置像素格式为RGB565
sensor.set_framesize(sensor.QVGA)    # 设置摄像头分辨率为QVGA
sensor.set_brightness(700)           # 设置摄像头亮度
sensor.skip_frames(time = 200)       # 跳过前200帧，让摄像头稳定
clock = time.clock()                 # 初始化时钟模块，用于测量帧率
#lcd = seekfree.IPS200(3)
#lcd.full()  # 将背景颜色显示到整个屏幕

#设置模型路径
face_detect = 'yolo3_iou_smartcar_final_with_post_processing.tflite'
#载入模型
net_detect = tf.load(face_detect)

net_path_pic_num = "test10epoch3.tflite"                                    # 模型路径
labels_pic_num = [line.rstrip() for line in open("/sd/labels_wang.txt")]     # 加载标签文件
net1 = tf.load(net_path_pic_num, load_to_fb=True)                           # 加载模型到帧缓冲区

net_path_shiwei = "shiwei.tflite"                            # 模型路径
labels_shiwei = [line.rstrip() for line in open("/sd/labels_shiwei.txt")]    # 加载标签文件
net2 = tf.load(net_path_shiwei, load_to_fb=True)                             # 加载模型到帧缓冲区

net_path_gewei = "gewei.tflite"                              # 模型路径
labels_gewei = [line.rstrip() for line in open("/sd/labels_gewei.txt")]     # 加载标签文件
net3 = tf.load(net_path_gewei, load_to_fb=True)                             # 加载模型到帧缓冲区

card_class_record = []       # 前三次记录的卡片类别
pic_num_find_card = 0
shiwei_find_card = 0
gewei_find_card = 0
detected_numbers = []
pic_num_sorted_list = []
number_sorted_list = []
shiwei_sorted_list = []
gewei_sorted_list = []
uart_data= '0'  # 串口接收到的数据# 初始化变量
flag = 0

# 前几次类别记录
def class_record(card_class):
    global card_class_record
    if len(card_class_record) >= 3:
        card_class_record.pop(0)             # 移除最旧的记录
    card_class_record.append(card_class)     # 添加最新的记录
    return len(set(card_class_record)) == 1  # 判断前三次类别是否相同

def face_detect(img):
    img2=(80,25,160,160)
    img1 = img.copy(0.75, 1)
    for obj in tf.detect(net_detect,img1):
        x1,y1,x2,y2,label,scores = obj

        if(scores >= 0.96):
            # 转换坐标到像素值
            w = int((x2 - x1) * img.width())
            h = int((y2 - y1) * img.height())
            x1 = int(x1 * img.width())
            y1 = int(y1 * img.height())

            # 绘制原始检测框
            #img.draw_rectangle((x1, y1, w, h), thickness=2)
            # 计算中心点
            x_center = x1 + w // 2
            y_center = y1 + h // 2

            # 计算正方形区域坐标
            square_size = 160
            half_size = square_size // 2

            # 计算并约束坐标范围
            square_x = max(0, min(x_center - half_size, img.width() - square_size))
            square_y = max(0, min(y_center - half_size, img.height() - square_size))

            # 截取正方形区域
            img2 = (square_x, square_y, square_size, square_size)
            #cropped_img = img.copy(roi=cropped_roi)

            # 在原始图像上绘制正方形区域（绿色框）
            #img.draw_rectangle(cropped_roi, color=(0, 255, 0), thickness=2)
    return img2

def pic_num_classify(img):
    global pic_num_find_card,pic_num_sorted_list
    for obj in tf.classify(net1, img, min_scale=1.0, scale_mul=0.5, x_overlap=0.0, y_overlap=0.0):# 分类
        pic_num_sorted_list = sorted(zip(labels_pic_num, obj.output()), key = lambda x: x[1], reverse = True)# 排序分类结果
        pic_num_find_card += 1                        # 检测到卡片，计数加1

def shiwei_classify(img):
    global shiwei_find_card,shiwei_sorted_list
    for obj in tf.classify(net2, img, min_scale=1.0, scale_mul=0.5, x_overlap=0.0, y_overlap=0.0):# 分类
        shiwei_sorted_list = sorted(zip(labels_shiwei, obj.output()), key = lambda x: x[1], reverse = True)# 排序分类结果
        shiwei_find_card += 1                        # 检测到卡片，计数加1

def gewei_classify(img):
    global gewei_find_card,gewei_sorted_list
    for obj in tf.classify(net3, img, min_scale=1.0, scale_mul=0.5, x_overlap=0.0, y_overlap=0.0):# 分类
        gewei_sorted_list = sorted(zip(labels_gewei, obj.output()), key = lambda x: x[1], reverse = True)# 排序分类结果
        gewei_find_card += 1                        # 检测到卡片，计数加1

def shu_zhi_chu_li(img):
    global shiwei_sorted_list, gewei_sorted_list  # 添加全局声明
    shiwei = 0
    gewei = 0
    shiwei_classify(img)
    shiwei = int(shiwei_sorted_list[0][0])
    gewei_classify(img)
    gewei = int(gewei_sorted_list[0][0])
    return shiwei*10 + gewei


while(True):

    while uart.any():# 检查串口是否有数据
       uart_data = uart.read(1).decode() # 读取串口数据

    #global pic_num_find_card
    number_find_card = 0
    pic_num_find_card = 0
    shiwei_find_card = 0
    gewei_find_card = 0
    shuzhi = 0

    img = sensor.snapshot()    #捕获一帧图像
    #lcd.show_image(img, 320, 240, zoom=0)
    #img.draw_rectangle((60, 20, 168, 168),thickness=1)
    cropped_roi = face_detect(img)
    img1=img.copy(1,1,roi=cropped_roi)
    pic_num_classify(img1)         # 调用分类函数
    if pic_num_sorted_list:       # 如果有分类结果
        if((pic_num_find_card>0) and class_record(pic_num_sorted_list[0][0])): # 检测到卡片且前几次类别一致
            pic_num_label = int(pic_num_sorted_list[0][0])

            if pic_num_label == 99:
                shuzhi = shu_zhi_chu_li(img1)
                uart.write("Y%dZ" %(shuzhi))

            if not(pic_num_label == 99):
                uart.write("Y%dZ" %(int(pic_num_sorted_list[0][0])))



