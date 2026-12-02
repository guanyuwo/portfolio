import os
import numpy as np
import tensorflow as tf
from PIL import Image  # 新增图片处理库

# ================= 路径配置 =================
# 处理包含空格的路径
model_path = r'D:\Smart_car_race\zi_jian_mo_xing\mobilenet_v2\images_shuzhi\shi\modelsave\best_model.hdf5'
dataset_dir = r'D:\Smart_car_race\zi_jian_mo_xing\mobilenet_v2\images_shuzhi\shi\valid_image\0'
dataset_dir = os.path.normpath(dataset_dir)  # 标准化路径
#output_dir = os.path.dirname(model_path)  # 使用h5文件所在目录
output_dir = r'D:\Smart_car_race\zi_jian_mo_xing\mobilenet_v2\images_shuzhi\shi\model_tf'

# ================= 模型加载 =================
model = tf.keras.models.load_model(model_path)

# ================= 数据加载器 =================
def representative_dataset():
    """从MNIST目录加载校准数据"""
    # 遍历数据集目录（假设为图片文件）
    for filename in os.listdir(dataset_dir)[:5000]:
        img_path = os.path.join(dataset_dir, filename)

        #预处理（根据实际数据格式调整）
        img = Image.open(img_path).convert('RGB')
        img = img.resize((128, 128))
        img_array = np.array(img) / 255.0  # 归一化 [4](@ref)

        # 调整维度匹配模型输入 (batch, height, width, channels)
        input_data = img_array.reshape(1, 128, 128, 3).astype(np.float32)
        yield [input_data]

# ================= 转换器配置 =================
converter = tf.lite.TFLiteConverter.from_keras_model(model)
converter.optimizations = [tf.lite.Optimize.DEFAULT]
converter.representative_dataset = representative_dataset
converter.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]

# 设置8位量化IO类型 [2,4](@ref)
converter.inference_input_type = tf.int8
converter.inference_output_type = tf.int8

# ================= 执行转换 =================
tflite_quant_model = converter.convert()

# ================= 保存文件 =================
output_path = os.path.join(output_dir, 'quant_model.tflite')
with open(output_path, 'wb') as f:
    f.write(tflite_quant_model)

print(f'量化完成！模型已保存至: {output_path}')
