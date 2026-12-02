import seekfree, pyb
import sensor, image, time, tf, gc

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
sensor.skip_frames(time=2000)
sensor.set_brightness(500)
clock = time.clock()

# 加载模型（不占用帧缓冲）
net_det = tf.load('/sd/yolo3_iou_smartcar_final_with_post_processing.tflite')
net_gewei = tf.load("quant_model3.tflite", load_to_fb=False)
net_shiwei = tf.load("shitest1finalquantized_model_int8_4.tflite", load_to_fb=False)

# 加载标签
labels = [line.rstrip() for line in open("/sd/09label.txt")]
net_threshold = 0.9

# 全局状态
classification_ready = False
classification_roi = None
classify_interval = 3
frame_counter = 0

def tf_classify(img, net):
    for obj in tf.classify(net, img, min_scale=1.0, scale_mul=0.5, x_overlap=0.0, y_overlap=0.0):
        sorted_list = sorted(zip(labels, obj.output()), key=lambda x: x[1], reverse=True)
        label, conf = sorted_list[0]
        if conf > net_threshold:
            return conf, label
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

while True:
    clock.tick()
    gc.collect()  # 手动释放内存碎片
    frame_counter += 1

    img = sensor.snapshot()

    # === 1. 检测阶段 ===
    for obj in tf.detect(net_det, img):
        x1, y1, x2, y2, label, scores = obj

        if scores > 0.70:
            x1 = int(x1 * img.width())
            y1 = int(y1 * img.height())
            x2 = int(x2 * img.width())
            y2 = int(y2 * img.height())
            w, h = x2 - x1, y2 - y1
            cx, cy = x1 + w // 2, y1 + h // 2
            half_size = 84

            rx = max(0, cx - half_size)
            ry = max(0, cy - half_size)
            rw = min(168, img.width() - rx)
            rh = min(168, img.height() - ry)

            img.draw_rectangle(x1, y1, w, h, thickness=2)
            img.draw_rectangle(rx, ry, rw, rh, color=(0, 255, 0), thickness=2)

            # 每 N 帧分类一次
            if frame_counter % classify_interval == 0:
                try:
                    classification_roi = img.copy(roi=(rx, ry, rw, rh)).resize(96, 96)
                    classification_ready = True
                except MemoryError:
                    print("内存不足：分类图像拷贝失败")
                    classification_ready = False

    # === 2. 分类阶段 ===
    if classification_ready:
        shi_conf, shi_label = tf_classify(classification_roi, net_shiwei)
        ge_conf, ge_label = tf_classify(classification_roi, net_gewei)
        number = combine_digits(shi_label, ge_label)

        if number is not None:
            print(f"[识别] 十:{shi_label}({shi_conf:.2f}) 个:{ge_label}({ge_conf:.2f}) => {number}")
        else:
            print("分类失败：置信度不足")

        classification_ready = False

    print("FPS:", clock.fps())
