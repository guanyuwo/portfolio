import seekfree, pyb
import sensor, image, time, tf, gc

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
sensor.skip_frames(time=2000)
sensor.set_brightness(500)
clock = time.clock()

# 模型路径
face_detect = '/sd/yolo3_iou_smartcar_final_with_post_processing.tflite'
net_1det = tf.load(face_detect)
net_path_gewei = "quant_model3.tflite"
net_path_shiwei = "shitest1finalquantized_model_int8_4.tflite"

# 加载标签

labels = [line.rstrip() for line in open("/sd/09label.txt")]
net_gewei = tf.load(net_path_gewei, load_to_fb=True)
net_shiwei = tf.load(net_path_shiwei, load_to_fb=True)
print("success4")

net_threshold = 0.9  # 分类阈值

def tf_classify(img, net):
    for obj in tf.classify(net, img, min_scale=1.0, scale_mul=0.5, x_overlap=0.0, y_overlap=0.0):
        sorted_list = sorted(zip(labels, obj.output()), key=lambda x: x[1], reverse=True)
        current_label, current_confidence = sorted_list[0]
        if current_confidence > net_threshold:
            print(f"\n分类标签: {current_label}\n置信度: {current_confidence:.3f}\n")
            return (current_confidence, current_label)
    return (0, None)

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
    img = sensor.snapshot()
    img1 = img.copy(0.75, 1)

    for obj in tf.detect(net_1det, img1):
        x1, y1, x2, y2, label, scores = obj

        if scores > 0.70:
            # 坐标转换为图像尺寸
            x1 = int(x1 * img.width())
            y1 = int(y1 * img.height())
            x2 = int(x2 * img.width())
            y2 = int(y2 * img.height())
            w = x2 - x1
            h = y2 - y1

            # 绘制目标检测框
            img.draw_rectangle((x1, y1, w, h), thickness=2)

            # 计算检测框中心点
            cx = x1 + w // 2
            cy = y1 + h // 2
            half_size = 78  # 168 / 2

            # 计算截取区域 (确保不越界)
            x_start = max(0, cx - half_size)
            y_start = max(0, cy - half_size)
            x_end = min(img.width(), cx + half_size)
            y_end = min(img.height(), cy + half_size)
            roi_w = x_end - x_start
            roi_h = y_end - y_start

            # 提取分类区域图像
            img2 = img.copy(roi=(x_start, y_start, roi_w, roi_h))

            # 画绿色分类区域框
            img.draw_rectangle(x_start, y_start, roi_w, roi_h, color=(0, 255, 0), thickness=2)

            # 分类识别
            shiwei_conf, shiwei_label = tf_classify(img2, net_shiwei)
            gewei_conf, gewei_label = tf_classify(img2, net_gewei)

            combined_number = combine_digits(shiwei_label, gewei_label)

            if combined_number is not None:
                result_text = f"{combined_number}"
                img.draw_string(x1, y1 - 15, result_text, color=(255, 0, 0), scale=5.5, mono_space=False)
                print(f"十位: {shiwei_label} ({shiwei_conf:.3f})")
                print(f"个位: {gewei_label} ({gewei_conf:.3f})")
                print(f"组合结果: {combined_number}\n")
            else:
                print("识别失败: 置信度不足")

    print(f"FPS: {clock.fps()}")
