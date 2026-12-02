#include "zebra.h"


// 判断某一行跳变次数（黑白交替次数）
static int calc_row_jump_count(uint8_t binary_image[][MT9V03X_W], int row,int* startx, int* endx)
{
    int count = 0;
    int temp = 0;
    int last_temp = 0;
    for (int x = 1; x < MT9V03X_W; x++)
    {
        if (binary_image[row][x] != binary_image[row][x - 1])
        {
            count++;
            last_temp = temp;
            temp = x;  // 记录跳变位置
            
        }
        if (count == 2)  // 记录第一次跳变位置
        {
            *startx = x  ;  // 跳变前的像素位置
        }
    }
    if ( count > 0)  // 记录最后一次跳变位置
    {
        *endx = last_temp;  // 跳变后的像素位置
    }
    return count;
}

// 斑马线识别函数，返回是否检测到，输出 y 区间
bool detect_zebra_area(uint8_t binary_image[][MT9V03X_W], int* y_start, int* y_end, int* x_start, int* x_end)
{
    const int jump_threshold = 10;
    const int zebra_min_height = 5;
    bool in_zebra = false;
    int start = -1;
    bool x_initialized = false;
    int first_startx = 0;
    int last_endx = 0;
    int startx = 0;
    int endx = 0;

    for (int y = 30; y < MT9V03X_H; y++)
    {
        int jump = calc_row_jump_count(binary_image, y, &startx, &endx);
        if (jump > jump_threshold)
        {
            // if (!x_initialized)
            // {
            //     first_startx = startx;
            //     last_endx = endx;
            //     x_initialized = true;
            // }
            // else
            // {
            //     if (startx < first_startx) first_startx = startx;
            //     if (endx > last_endx)      last_endx = endx;
            // }

            if (!in_zebra)
            {
                start = y;
                in_zebra = true;
            }
        }
        else
        {
            if (in_zebra)
            {
                in_zebra = false;
                if (y - start >= zebra_min_height)
                {
                    *y_start = start;
                    *y_end = y;
                    // *x_start = clip(first_startx, 0, MT9V03X_W - 1);
                    // *x_end   = clip(last_endx,   0, MT9V03X_W - 1);
                    return true;
                }
                
            }
        }
    }
    if (in_zebra && (MT9V03X_H - start >= zebra_min_height)) 
    {
        *y_start = start;
        *y_end = MT9V03X_H - 1;
        // *x_start = clip(first_startx, 0, MT9V03X_W - 1);
        // *x_end   = clip(last_endx,   0, MT9V03X_W - 1);
        return true;
    }

    return false;
}

void mask_zebra_area(uint8_t binary_image[][MT9V03X_W], int y_start, int y_end, int x_start, int x_end)
{
    for (int y = y_start; y <= y_end; y++)
        for (int x = x_start; x <= x_end; x++)
            binary_image[y][x] = 255;  // 设置为背景
}