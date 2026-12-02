import seekfree, pyb
import sensor, image, time, tf, gc

sensor.reset()                      # Reset and initialize the sensor.
sensor.set_pixformat(sensor.RGB565) # Set pixel format to RGB565 (or GRAYSCALE)
sensor.set_framesize(sensor.QVGA)   # Set frame size to QVGA (320x240)
sensor.skip_frames(time = 2000)     # Wait for settings take effect.
sensor.set_brightness(500)
clock = time.clock()                # Create a clock object to track the FPS.
#ROI = (80, 60, 160, 120)  # (x, y, w, h)
# 设置模型路径
face_detect = '/sd/yolo3_iou_smartcar_final_with_post_processing.tflite'
# 载入检测模型
net_1det = tf.load(face_detect)
# 加载个位和十位分类模型
net_path_gewei = "quant_model3.tflite"  # 个位模型路径
net_path_shiwei = "shitest1finalquantized_model_int8_4.tflite"  # 十位模型路径
labels = [line.rstrip() for line in open("/sd/09label.txt")]  # 加载标签
# 分别加载个位和十位模型
net_gewei = tf.load(net_path_gewei, load_to_fb=True)
net_shiwei = tf.load(net_path_shiwei, load_to_fb=True)
print(f"success4")
# 分类阈值
net_threshold = 0.9

def tf_classify(img, net):
    """对图像使用指定模型进行分类"""
    for obj in tf.classify(net, img, min_scale=1.0, scale_mul=0.5, x_overlap=0.0, y_overlap=0.0):
        sorted_list = sorted(zip(labels, obj.output()), key=lambda x: x[1], reverse=True)
        current_label, current_confidence = sorted_list[0]  # 获取当前最高置信度的标签和分数
        if current_confidence > net_threshold:
            print(f"\n分类标签: {current_label}\n置信度: {current_confidence:.3f}\n")
            return (current_confidence, current_label)  # 返回置信度和标签
    return (0, None)  # 低于阈值或无结果返回 (0, None)

def combine_digits(shiwei, gewei):
    """组合十位和个位数字为完整数值"""
    if shiwei is None and gewei is None:
        return None
    elif shiwei is None:
        return int(gewei)
    elif gewei is None:
        return int(shiwei) * 10
    else:
        return int(shiwei) * 10 + int(gewei)

while(True):
    clock.tick()
    img = sensor.snapshot()
    img1 = img.copy(0.75, 1)
    # 使用检测模型进行识别
    for obj in tf.detect(net_1det, img1):
        x1, y1, x2, y2, label, scores = obj

        if scores > 0.70:
            # 计算边界框实际坐标
            w = x2 - x1
            h = y2 - y1
            x1 = int(x1 * img.width())
            y1 = int(y1 * img.height())
            w = int(w * img.width())
            h = int(h * img.height())

            # 绘制检测框
            img.draw_rectangle((x1, y1, w, h), thickness=2)

            # 提取检测区域
            img2 = img.copy(roi=(x1, y1, w, h))

            # 分别使用十位和个位模型进行分类（修正：传入模型对象而非路径）
            shiwei_conf, shiwei_label = tf_classify(img2, net_shiwei)
            gewei_conf, gewei_label = tf_classify(img2, net_gewei)

            # 组合数字
            combined_number = combine_digits(shiwei_label, gewei_label)
            print(f"FPS: {clock.fps()}")
            # 显示分类结果
            result_text = ""
            if combined_number is not None:
                result_text = f"识别结果: {combined_number}"
                # 在图像上绘制识别结果
                img.draw_string(x1, y1 - 15, result_text, color=(255, 0, 0), scale=5.5, mono_space=False)
                # 输出详细分类信息
                print(f"十位: {shiwei_label} ({shiwei_conf:.3f})")
                print(f"个位: {gewei_label} ({gewei_conf:.3f})")
                print(f"组合结果: {combined_number}\n")
            else:
                print("识别失败: 置信度不足")

    # 输出帧率
    print(f"FPS: {clock.fps()}")
