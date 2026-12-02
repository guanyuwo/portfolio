#include "color_tracer.h"
#include <math.h>

#if (FRAME_SIZE == SCC8660_QVGA)
__attribute__((section (".binary_image"))) volatile uint32_t binary_image[320 * 240 / 2]; __attribute__ ((aligned (32)))
#elif (FRAME_SIZE == SCC8660_QQVGA)
__attribute__((section (".binary_image"))) volatile uint32_t binary_image[160 * 120 / 2]; __attribute__ ((aligned (32)))
#endif


//150-255
//70-160
// 红色阈值（YCrCb）
#define CR_MIN 140
#define CR_MAX 255     // 放宽至最大
#define CB_MIN 80
#define CB_MAX 150
#define Y_MIN 5
#define Y_MAX 250  
#define REGION_SIZE 3
#define MAX_CANDIDATES 20000  // 匹配点缓存上限
const int AREA_THRESHOLD = 10;
const uint8_t weight[3][3] = {
    {1, 2, 1},
    {2, 4, 2},
    {1, 2, 1}
};
const int total_weight = 16;


// 二值图像在 .binary_image 段定义（已在 color_tracer.h 中声明）
result_struct target_pos_out = {0};

// RGB565 → RGB888 解码
#define SWAPBYTE(h) ((((uint16_t)h << 8)&0xFF00) | ((uint16_t)h >> 8))
void readcolor(unsigned int x, unsigned int y, color_rgb_struct* rgb)
{
    unsigned short c16;
    c16 = SWAPBYTE(*((uint16*)g_camera_buffer + y * SCC8660_W + x));
    rgb->red   = (unsigned char)((c16 & 0xf800) >> 8);
		rgb->red 	 = rgb->red | (rgb->red&0x38)>>3; 
    rgb->green = (unsigned char)((c16 & 0x07e0) >> 3);
		rgb->green = rgb->green | (rgb->green&0x0c)>>2;
    rgb->blue  = (unsigned char)((c16 & 0x001f) << 3);
        rgb->blue  = rgb->blue | (rgb->blue&0x38)>>3;
}

// RGB → YCrCb（整数算法）
void rgbtoYCrCb(color_rgb_struct* rgb, int* Y, int* Cr, int* Cb)
{
    int R = rgb->red;
    int G = rgb->green;
    int B = rgb->blue;

    *Y  = (299 * R + 587 * G + 114 * B) / 1000;
    *Cr = ((R - *Y) * 713) / 1000 + 128;
    *Cb = ((B - *Y) * 564) / 1000 + 128;

    if (*Cr < 0) *Cr = 0;
    if (*Cr > 255) *Cr = 255;
    if (*Cb < 0) *Cb = 0;
    if (*Cb > 255) *Cb = 255;
}



typedef struct {
    int x, y;
} point_t;

#define STACK_SIZE 8192

typedef struct {
    uint16_t x, y;
} stack_node_t;

static stack_node_t stack[STACK_SIZE];
static int max_block_area = 0;
static result_struct max_block = {0};


void flood_fill(int sx, int sy)
{
    int head = 0, tail = 0;
    int xmin = sx, xmax = sx, ymin = sy, ymax = sy;
    int area = 0;

    stack[tail++] = (stack_node_t){sx, sy};
    ((uint16_t*)binary_image)[sy * SCC8660_W + sx] = RGB565_BLACK;

    while (head < tail && tail < STACK_SIZE)
    {
        int x = stack[head].x;
        int y = stack[head].y;
        head++;
        area++;

        // 更新边界框
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;

        // 遍历四邻域
        const int dx[4] = {-1, 1, 0, 0};
        const int dy[4] = {0, 0, -1, 1};

        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (nx >= 0 && nx < IMG_W && ny >= 0 && ny < IMG_H) {
                uint16_t* pix = (uint16_t*)binary_image + ny * SCC8660_W + nx;
                if (*pix == RGB565_WHITE) {
                    *pix = RGB565_BLACK;
                    stack[tail++] = (stack_node_t){nx, ny};
                }
            }
        }
    }

    // 如果比当前最大连通块还大，更新记录
    if (area > max_block_area) 
	{
        max_block_area = area;
        max_block.x = (xmin + xmax) / 2;
        max_block.y = (ymin + ymax) / 2;
        max_block.w = xmax - xmin;
        max_block.h = ymax - ymin;
        max_block.n = area;
	
    }
	
}

void inRangeYCrCb_red(void)
{
    color_rgb_struct rgb;
    int y_val, cr_val, cb_val;

    static point_t candidates[MAX_CANDIDATES];
    int count = 0;

    // 清图
    for (int i = 0; i < IMG_W * IMG_H; i++) {
        ((uint16_t*)binary_image)[i] = RGB565_BLACK;
    }

    // Step 1: 收集所有满足 YCrCb 阈值的小块中心点
    for (int y = 0; y < IMG_H - REGION_SIZE; y++) {
        for (int x = 0; x < IMG_W - REGION_SIZE; x++) {

            int sum_cr = 0, sum_cb = 0;

            for (int dy = 0; dy < REGION_SIZE; dy++) {
                for (int dx = 0; dx < REGION_SIZE; dx++) {
                    readcolor(x + dx, y + dy, &rgb);
                    rgbtoYCrCb(&rgb, &y_val, &cr_val, &cb_val);
                    sum_cr += cr_val * weight[dy][dx];
                    sum_cb += cb_val * weight[dy][dx];
                }
            }

            int avg_cr = sum_cr / total_weight;
            int avg_cb = sum_cb / total_weight;

            int cx = x + REGION_SIZE / 2;
            int cy = y + REGION_SIZE / 2;

            if (avg_cr >= CR_MIN && avg_cr <= CR_MAX &&
			avg_cb >= CB_MIN && avg_cb <= CB_MAX &&
			y_val >= Y_MIN && y_val <= Y_MAX &&
			cx < IMG_W && cy < IMG_H)

            {
                if (count < MAX_CANDIDATES) {
                    candidates[count].x = cx;
                    candidates[count].y = cy;
                    count++;
                    ((uint16_t*)binary_image)[cy * SCC8660_W + cx] = RGB565_WHITE;
                }
            }
        }
    }

    // Step 2: 提取最大连通块
	max_block_area = 0;
	for (int y = 0; y < IMG_H; y++) {
		for (int x = 0; x < IMG_W; x++) {
			if (((uint16_t*)binary_image)[y * SCC8660_W + x] == RGB565_WHITE) {
				flood_fill(x, y); // 从每个白点起 flood-fill
			}
		}
	}

	if (max_block_area > AREA_THRESHOLD) {
    target_pos_out = max_block;
    target_pos_out.n -= AREA_THRESHOLD;  // 减去基础干扰面积
} else {
    target_pos_out = (result_struct){0};  // 面积太小视为无目标
}
	


//    color_rgb_struct rgb;
//    int y_val, cr_val, cb_val;
//    double totalx = 0, totaly = 0;
//    float num = 0;

//    // 清空结果图像
//    for (int i = 0; i < IMG_H * IMG_W; i++) {
//        *((uint16_t*)binary_image + i) = RGB565_BLACK;
//    }

//    for (int y = 0; y < IMG_H - REGION_SIZE; y++) {
//        for (int x = 0; x < IMG_W - REGION_SIZE; x++) {
//            int sum_cr = 0, sum_cb = 0;

//            // 加权采样 3x3 区域
//            for (int dy = 0; dy < REGION_SIZE; dy++) {
//                for (int dx = 0; dx < REGION_SIZE; dx++) {
//                    readcolor(x + dx, y + dy, &rgb);
//                    rgbtoYCrCb(&rgb, &y_val, &cr_val, &cb_val);
//                    sum_cr += cr_val * weight[dy][dx];
//                    sum_cb += cb_val * weight[dy][dx];
//                }
//            }

//            int avg_cr = sum_cr / total_weight;
//            int avg_cb = sum_cb / total_weight;

//            // 区域中心坐标
//            int center_x = x + REGION_SIZE / 2;
//            int center_y = y + REGION_SIZE / 2;

//            // 边界保护
//            if (center_x >= IMG_W || center_y >= IMG_H)
//                continue;

//            // 判断是否在红色范围内
//if (avg_cr >= CR_MIN && avg_cr <= CR_MAX &&
//    avg_cb >= CB_MIN && avg_cb <= CB_MAX &&
//    y_val >= Y_MIN && y_val <= Y_MAX &&
//    center_x < IMG_W && center_y < IMG_H)

//            {
//                *((uint16_t*)binary_image + center_y * SCC8660_W + center_x) = RGB565_WHITE;
//                totalx += center_x;
//                totaly += center_y;
//                num++;
//            }
//        }
//    }
//    // 计算重心和大小
//    if (num > 0) {
//        target_pos_out.x = (int)(totalx / num);
//        target_pos_out.y = (int)(totaly / num);
//        target_pos_out.w = target_pos_out.h = sqrt(num);
//        target_pos_out.n = (num > 65535) ? 65535 : (int)num;
//    } else {
//        target_pos_out = (result_struct){0};
//    }
}

// 绘制绿色矩形框线标出红色目标区域
void draw_rectangle(int cx, int cy, int w, int h)
{
    int xmin = cx - w / 2;
    int xmax = cx + w / 2;
    int ymin = cy - h / 2;
    int ymax = cy + h / 2;

    if (xmin < 0) xmin = 0;
    if (xmax >= SCC8660_W) xmax = SCC8660_W - 1;
    if (ymin < 0) ymin = 0;
    if (ymax >= SCC8660_H) ymax = SCC8660_H - 1;

    for (int x = xmin; x <= xmax; x++) {
        *((uint16_t*)binary_image + ymin * SCC8660_W + x) = 0x07E0;
        *((uint16_t*)binary_image + ymax * SCC8660_W + x) = 0x07E0;
    }
    for (int y = ymin; y <= ymax; y++) {
        *((uint16_t*)binary_image + y * SCC8660_W + xmin) = 0x07E0;
        *((uint16_t*)binary_image + y * SCC8660_W + xmax) = 0x07E0;
    }
}

// 对外主接口：识别 + 框选
void detect_and_draw_redblock(void)
{
    inRangeYCrCb_red();
//    if (target_pos_out.n > 100) {
//        draw_rectangle(target_pos_out.x, target_pos_out.y, target_pos_out.w, target_pos_out.h);
//    }
}




// #define min3v(v1, v2, v3)   ((v1)>(v2)? ((v2)>(v3)?(v3):(v2)):((v1)>(v3)?(v3):(v1)))
// #define max3v(v1, v2, v3)   ((v1)<(v2)? ((v2)<(v3)?(v3):(v2)):((v1)<(v3)?(v3):(v1)))


// result_struct target_pos_out = {0};

// void readcolor(unsigned int x, unsigned int y, color_rgb_struct* rgb)
// {
//     unsigned short c16;
//     c16 = SWAPBYTE(*((uint16*)g_camera_buffer + y * SCC8660_W + x));
//     rgb->red   = (unsigned char)((c16 & 0xf800) >> 8);
// 		rgb->red 	 = rgb->red | (rgb->red&0x38)>>3; 
//     rgb->green = (unsigned char)((c16 & 0x07e0) >> 3);
// 		rgb->green = rgb->green | (rgb->green&0x0c)>>2;
//     rgb->blue  = (unsigned char)((c16 & 0x001f) << 3);
//         rgb->blue  = rgb->blue | (rgb->blue&0x38)>>3;
// }

// void rgbtohsv(color_rgb_struct* rgb, color_hsv_struct* hsv)
// {
//     float h, s, v, maxval, minval, difval;
//     float r  = rgb->red;
//     float g  = rgb->green;
//     float b  = rgb->blue;

//     maxval = max3v(r, g, b);
//     minval = min3v(r, g, b);

//     difval = maxval - minval;

//     //计算亮度
//     v = maxval * 100.0 / 255.0;
//     //计算色调
//     if (difval == 0) 
//     {
//         h = 0; // 无色调
//     } 
//     else 
//     {
//         // 计算色调
//         if (maxval == r)
//             h = 60.0 * (g - b) / difval;
//         else if (maxval == g)
//             h = 60.0 * (b - r) / difval + 120;
//         else if (maxval == b)
//             h = 60.0 * (r - g) / difval + 240;
//     }

//     if(h<0) h = h+360;

//     //计算饱和度
//     if(v == 0)
//     {
//         s = 0;
//     }
//     else
//     {
//         s = (difval) / (maxval) * 100.0;
//     }

//     hsv->h = (int)(((h > 359) ? 359 : ((h < 0) ? 0 : h)));
//     hsv->s= (int)(((s > 100) ? 100 : ((s < 0) ? 0 : s)));
//     hsv->v = (int)(((v > 100) ? 100 : ((v < 0) ? 0 : v)));
// }
// target_condi_struct target_color_condi = {0, 50, 309, 359, 50, 100, 50, 100, 10, 10, 200, 200};
// int colormatch(color_hsv_struct* hsv, target_condi_struct* condition)
// {
//     if (
//         ((hsv->h >= condition->h_mina && hsv->h <= condition->h_maxa) ||
//          (hsv->h >= condition->h_minb && hsv->h <= condition->h_maxb)) &&
//         hsv->s >= condition->s_min &&
//         hsv->s <= condition->s_max &&
//         hsv->v >= condition->v_min &&
//         hsv->v <= condition->v_max
//     )
//     {
//         return 1;
//     }
//     else
//     {
//         return 0;
//     }
// }

// color_rgb_struct rgb;
// color_hsv_struct hsv;
// uint8_t binary[IMG_H][IMG_W]; // 二值化图像


// int midx = 0;
// int midy = 0;


// void inRangeHSV(void) 
// {
//     double totalx = 0;
//     float num = 0;

//     double totaly = 0;

//     for (int y = 0; y < IMG_H ; y++) 
//     {
//         for (int x = 0; x < IMG_W ; x++) 
//         {

//             readcolor(x, y, &rgb);
//             rgbtohsv(&rgb, &hsv);
//             // 检查 H、S、V 各通道是否在阈值范围内
//             if(colormatch(&hsv, &target_color_condi)) 
//             {
//                *((uint16*)binary_image + y * SCC8660_W + x) = RGB565_WHITE; // 符合条件设为白色（255）
//                 //binary[y][x] = 1; // 二值化图像中标记为1
//                 totalx += x;
//                 totaly += y;
//                 num++;
//             } 
//             else 
//             {
//                *((uint16*)binary_image + y * SCC8660_W + x) = RGB565_BLACK;   // 不符合设为黑色（0）
//                // binary[y][x] = 0; // 二值化图像中标记为1
//             }
//         }
//     }
//         midx = (int)totalx / num;
//         midy = (int)totaly / num;
//         target_pos_out.x = midx;
//         target_pos_out.y = midy;
//         target_pos_out.w = sqrt(num);
//         target_pos_out.h = sqrt(num);
// 		if(num>65535)
// 			num = 65535;
// 		target_pos_out.n = num;
// }


