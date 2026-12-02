import seekfree, pyb
import sensor, image, time, tf, gc
from machine import UART
from pyb import LED

# 初始化串口，波特率为115200，TX是B12，RX是B13
uart = UART(12, baudrate=115200)

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
sensor.skip_frames(time=2000)
sensor.set_brightness(650)#350  650
clock = time.clock()

# ---------------- 模型加载 ----------------

# 目标检测模型（YOLO）
det_model_path = '/sd/yolo3_iou_smartcar_final_with_post_processing.tflite'
net_detect = tf.load(det_model_path)

# 初步分类模型（判断是否为 object）
cls_model_path = 'C_obj_num.tflite'
net_classify = tf.load(cls_model_path, load_to_fb=True)

# 十位和个位数字分类模型
net_path_gewei = "ge_me_one.tflite"
net_path_shiwei = "shi.tflite"
labels_cls = [line.rstrip() for line in open("/sd/wansai116.txt")]         # 第一次分类使用
labels_digits = [line.rstrip() for line in open("/sd/09label.txt")]    # 第二次十位/个位使用

net_gewei = tf.load(net_path_gewei, load_to_fb=True)
net_shiwei = tf.load(net_path_shiwei, load_to_fb=True)

# ---------------- 串口发送函数 ----------------

def send_int_frame(value):
    if isinstance(value, str):
        try:
            value = int(value)
        except ValueError:
            return
    elif not isinstance(value, int):
        return
    if 0 <= value <= 255:
        uart.write(bytearray([120, value, 130]))

# ---------------- 分类函数 ----------------

net_threshold = 0.9

cls_record = []
shiwei_record = []
gewei_record = []

def record_and_check(record_list, new_value):
    if len(record_list) >= 1:
        record_list.pop(0)
    record_list.append(new_value)
    return len(set(record_list)) == 1 and len(record_list) == 1

def record_and_checkobj(record_list, new_value):
    if len(record_list) >= 2:
        record_list.pop(0)
    record_list.append(new_value)
    return len(set(record_list)) == 1 and len(record_list) == 2

def tf_classify(img, net, labels):
    for obj in tf.classify(net, img, min_scale=1.0, scale_mul=0.5,
                           x_overlap=0.0, y_overlap=0.0):
        sorted_list = sorted(zip(labels, obj.output()), key=lambda x: x[1], reverse=True)
        label, confidence = sorted_list[0]
        if confidence > net_threshold:
            return confidence, label
    return 0, None

def combine_digits(shiwei, gewei):
    if shiwei is None and gewei is None:
        return None
    elif shiwei is None:
        return int(gewei)
    elif gewei is None:
        return int(shiwei) * 10
    else:
        return int(shiwei) * 10 + int(gewei)

# ---------------- 主循环 ----------------

frame_counter = 0
gc_interval = 3
white = LED(4)
#white.on()
while True:
    clock.tick()
    img = sensor.snapshot()
    img1 = img.copy(0.75, 1)

    for obj in tf.detect(net_detect, img1):
        x1, y1, x2, y2, label, scores = obj
        if scores > 0.70:
            x1 = int(x1 * img.width())
            y1 = int(y1 * img.height())
            x2 = int(x2 * img.width())
            y2 = int(y2 * img.height())
            w = x2 - x1
            h = y2 - y1

            #img.draw_rectangle((x1, y1, w, h), thickness=2)

            cx = x1 + w // 2
            cy = y1 + h // 2
            half_size = 78

            x_start = max(0, cx - half_size)
            y_start = max(0, cy - half_size)
            x_end = min(img.width(), cx + half_size)
            y_end = min(img.height(), cy + half_size)
            roi_w = x_end - x_start
            roi_h = y_end - y_start

            roi_img = img.copy(roi=(x_start, y_start, roi_w, roi_h))
            #img.draw_rectangle(x_start, y_start, roi_w, roi_h, color=(0, 255, 0), thickness=2)

            cls_conf, cls_label = tf_classify(roi_img, net_classify, labels_cls)
            #img.draw_string(x1, y1 - 25, str(cls_label), color=(0, 0, 255), scale=3)

            if record_and_checkobj(cls_record, cls_label):
                if cls_label == "116":
                    shiwei_conf, shiwei_label = tf_classify(roi_img, net_shiwei, labels_digits)
                    gewei_conf, gewei_label = tf_classify(roi_img, net_gewei, labels_digits)

                    if shiwei_label is not None and record_and_check(shiwei_record, shiwei_label):
                        if gewei_label is not None and record_and_check(gewei_record, gewei_label):
                            combined_number = combine_digits(shiwei_label, gewei_label)

                            if combined_number is not None:
                                text_width = 8 * len(str(combined_number)) * 2
                                text_x = x1 + (w - text_width) // 2
                                text_y = y1 + h + 5
                                img.draw_string(text_x, text_y, str(combined_number), color=(255, 0, 0), scale=3)
                                send_int_frame(combined_number)
                else:
                    if cls_label is not None:
                        send_int_frame(cls_label)
    frame_counter += 1
    if frame_counter % gc_interval == 0:
        gc.collect()
