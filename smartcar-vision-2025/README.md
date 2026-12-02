# 智能车智能视觉 2025 · Smart Car Vision

> 第二十届全国大学生智能汽车竞赛（2025）**智能视觉组 全国一等奖（全国第五名）**
> 参赛队伍：山东科技大学 · 银河猫狗

本仓库是竞赛车模的完整工程备份，包含 **OpenMV 视觉感知程序**、**TFLite 模型训练与量化脚本**、**RT1064 整车控制固件** 以及 **硬件设计 / 3D 打印件**。

---

## 一、任务与方案

竞赛任务要求车模在无赛道引导线的场地内自主行驶，实时识别场地中的数字标牌、色块与障碍物，并按识别结果执行对应动作（变道、停车、分类搬运等），对感知实时性与决策鲁棒性要求都很高。

整体方案分三层：

| 层级 | 平台 | 职责 |
|---|---|---|
| 视觉感知 | OpenMV（MicroPython + TensorFlow Lite Micro） | 色块分割、目标检测、数字分类，结果经 UART 下发 |
| 决策控制 | RT1064（逐飞 seekfree 开源库） | 赛道元素判定、舵机/电机闭环、执行机构动作 |
| 离线训练 | PC（Python） | 数据增广、模型训练、TFLite 量化导出 |

### 视觉感知流水线

针对「先找目标、再认数字」的任务特点，设计了两级级联推理，避免单一模型同时承担检测与细分类导致的精度和算力浪费：

1. **第一级 —— YOLOv3-Tiny 目标检测**（`yolo3_iou_smartcar_final_with_post_processing.tflite`）
   在 QVGA 分辨率下定位数字标牌 / 目标物，输出候选框。
2. **第二级 —— 分类网络**（`C_obj_num.tflite`）判定候选区域是否为有效目标，过滤误检。
3. **第三级 —— 十位 / 个位数字分类**（`shi.tflite` / `ge_me_one.tflite`）
   对裁剪出的数字区域分别识别十位与个位，组合成完整数字。

三级模型均以 `load_to_fb=True` 加载至帧缓冲区，配合 `gc` 手动回收，保证在 MCU 内存限制下稳定运行；识别结果通过自定义帧协议经 UART2（115200）发送给主控。

红方块识别则走另一条轻量路径（`vision/red-block`）：LAB 颜色阈值分割 + 面积/质心滤波 + 时序平滑，在 QQVGA@60fps 下运行，用于高速场景的色块追踪。

### 模型训练与量化

- `tools/augmentation/` —— 数据集增广脚本，扩充样本、平衡类别分布。
- `tools/quantization/` —— 训练后动态范围量化，将 Keras 模型转换为 TFLite，显著压缩模型体积、提升 MCU 推理速度。

### 整车控制固件

基于 RT1064（逐飞 seekfree 库），包含摄像头图像采集、赛道元素识别、舵机与电机 PID 闭环、以及和 OpenMV 的串口通信协议解析。工程同时提供 MDK 与 IAR 两套工程文件。

---

## 二、目录结构

```
smartcar-vision-2025/
├── vision/                       # OpenMV 视觉程序（MicroPython）
│   ├── classification/           # 数字识别主程序（三级级联推理）
│   ├── red-block/                # 红方块颜色追踪
│   └── archive/                  # 调试期历史版本脚本（串口协议、颜色阈值、按键测试等）
├── tools/
│   ├── augmentation/             # 数据集增广脚本
│   └── quantization/             # 模型转 TFLite 量化脚本
├── firmware/                     # RT1064 整车控制固件
│   ├── car/preparation/          # 逐飞库 + 工程文件（project/mdk、project/iar）
│   ├── hardware/                 # 主板与驱动板硬件工程
│   └── model/                    # 部署用模型与标签（miniobj / plus / hong）
├── control-preparation/          # 控制程序另一版本（含完整 sdk / zf 驱动库）
└── hardware/                     # 3D 打印结构件（STL）
```

## 三、复现说明

**视觉端**

1. 将 `firmware/model/miniobj/` 下的 `*.tflite` 与 `*.txt` 标签文件拷贝到 OpenMV 的 SD 卡根目录（`/sd/`）。
2. 将 `vision/classification/main.py` 拷入 SD 卡，上电运行。
3. 摄像头与主控通过 UART2（TX=B12，RX=B13，115200）通信。

**控制端**

1. 用 MDK（`firmware/car/preparation/project/mdk`）或 IAR 打开工程，选择 RT1064 目标编译下载。
2. 引脚分配见 `project/RT1064智能车推荐引脚分配.txt`。

**模型重训**

```bash
# 1. 数据增广
python tools/augmentation/zengguangzhumulu.py
# 2. 训练后量化为 TFLite
python tools/quantization/convert2tflite.py
```

## 四、说明

- 本仓库为赛后整理归档，源码中保留了竞赛期间的调试痕迹（GBK 编码注释在 GitHub 上可能显示为乱码，属原工程编码所致）。
- 编译产物（`*.o`、`*.d`、`*.crf`、`Output/`、`Listing/`、`OBJ/` 等）已剔除，克隆后需本地重新编译。
- 逐飞（seekfree）开源库版权归原作者所有，仅作学习与竞赛存档用途。
