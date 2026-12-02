import os
from PIL import Image
import torchvision.transforms as transforms
import torchvision.transforms.functional as F

# ============================ 用户需修改的配置参数 ============================#
input_dir = "E:\shujuji\ceshi"  # 输入图像目录（需替换）
output_dir = "E:\shujuji\shuchu"  # 输出保存目录（需替换）

 #增广参数配置
brightness_factor1 = 1.5  # 固定亮度增强因子（1.0为原始亮度）
brightness_factor2 = 0.5  # 固定亮度增强因子（1.0为原始亮度）
jitter_brightness = (0.5, 1.5)  # 随机亮度范围（最小值, 最大值）
jitter_contrast = (0.5, 1.5)  # 随机对比度范围（最小值, 最大值）
rotation_degrees = 45  # 随机旋转角度范围（-N到+N度）
fixed_rot_angles = [30, 45, 60]  # 固定旋转角度列表（可添加其他角度）
white_fill = (255, 255, 255)  # 旋转填充颜色（白色RGB值）

# 文件格式支持（可添加其他格式）
valid_extensions = ('.png', '.jpg', '.jpeg', '.bmp')
# =============================================================================#

# 创建输出目录（如果不存在）
os.makedirs(output_dir, exist_ok=True)

# 定义基础增广操作
augmentations = [
    ("_fliph", transforms.RandomHorizontalFlip(p=1)),  # 水平翻转
    ("_flipv", transforms.RandomVerticalFlip(p=1)),  # 垂直翻转
    ("_bright1", transforms.Lambda(lambda x: F.adjust_brightness(x, brightness_factor1))),  # 固定亮度
    ("_bright2", transforms.Lambda(lambda x: F.adjust_brightness(x, brightness_factor2))),  # 固定亮度
    ("_jitter", transforms.ColorJitter(brightness=jitter_brightness, contrast=jitter_contrast)),  # 随机亮度+对比度
    ("_rot_random", transforms.RandomRotation(degrees=rotation_degrees, fill=white_fill)),  # 随机旋转
]

# 添加固定角度旋转（修正括号错误）
for angle in fixed_rot_angles:
  augmentations.append(  # 此处修正括号闭合问题
       (f"_rot{angle}", transforms.Lambda(
           lambda x, a=angle: F.rotate(x, a, fill=white_fill)
      ))
   )

# 处理图像
for filename in os.listdir(input_dir):
    if filename.lower().endswith(valid_extensions):
        input_path = os.path.join(input_dir, filename)
        try:
            with Image.open(input_path) as img:
                img = img.convert("RGB")  # 统一转换为RGB格式

                # 应用所有增广操作
                for suffix, transform in augmentations:
                    augmented_img = transform(img)

                    # 生成输出文件名
                    base_name = os.path.splitext(filename)[0]
                    ext = os.path.splitext(filename)[1]
                    output_filename = f"{base_name}{suffix}{ext}"
                    output_path = os.path.join(output_dir, output_filename)

                    # 保存图像
                    augmented_img.save(output_path)

        except Exception as e:
            print(f"处理文件 {filename} 时发生错误: {str(e)}")