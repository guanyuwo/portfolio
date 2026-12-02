#include "imagefunction.h"
/*************************************************************************************
 * @brief  获取镜像索引
 * @param  index: 输入索引
 * @param  num: 数组大小
 * @return 镜像索引
 ************************************************************************************/
int get_mirrored_index(int index, int num) 
{
    if (index < 0) 
    {
        return -index - 1;
    } 
    else if (index >= num) 
    {
        return 2 * num - index - 1;
    }
    return index;
}
/*************************************************************************************
 * @brief  限制数值范围
 * @param  
 * @return 范围内的数值
 ************************************************************************************/
int clip(int x, int low, int up) 
{
    return x > up ? up : x < low ? low : x;
}
/*************************************************************************************
 * @brief  限制数值范围
 * @param  
 * @return 范围内的数值
 ************************************************************************************/
float fclip(float x, float low, float up) 
{
    return x > up ? up : x < low ? low : x;
}
/*************************************************************************************
 * @brief  分块Otsu算法二值化处理
 * @param  image: 输入图像数据
 * @param  startx: 起始x坐标
 * @param  starty: 起始y坐标
 * @param  endx: 结束x坐标
 * @param  endy: 结束y坐标
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void BlockotsuThreshold(uint8 *image, uint16 startx, uint16 starty, uint16 endx, uint16 endy))
{
    #define GrayScale 256
    int pixelCount[GrayScale] = {0};//每个灰度值所占像素个数
    float pixelPro[GrayScale] = {0};//每个灰度值所占总像素比例
    int i,j;   
    int Sumpix = (endx - startx)  * (endy - starty);   //总像素点
    uint8 threshold = 0;
    uint8* data = image;  //指向像素数据的指针


    //统计灰度级中每个像素在整幅图像中的个数  
    for (i = starty; i < endy; i++)
    {
        for (j = startx; j < endx; j++)
        {
            pixelCount[(int)data[i * MT9V03X_W + j]]++;  //将像素值作为计数数组的下标
        }
    }
    float u = 0;  
    for (i = 0; i < GrayScale; i++)
    {
        pixelPro[i] = (float)pixelCount[i] / Sumpix;   //计算每个像素在整幅图像中的比例  
        u += i * pixelPro[i];  //总平均灰度
    }

      
    float maxVariance=0.0;  //最大类间方差
    float w0 = 0, avgValue  = 0;  //w0 前景比例 ，avgValue 前景平均灰度
    for(int i = 0; i < 256; i++)     //每一次循环都是一次完整类间方差计算 (两个for叠加为1个)
    {  
        w0 += pixelPro[i];  //假设当前灰度i为阈值, 0~i 灰度像素所占整幅图像的比例即前景比例
        avgValue  += i * pixelPro[i];        
        
        float variance = pow((avgValue/w0 - u), 2) * w0 /(1 - w0);    //类间方差   
        if(variance > maxVariance) 
        {  
            maxVariance = variance;  
            threshold = i;  
        }  
    } 
    for (i = 0; i < 120; i++)
    {
        for (j = 0; j < 188; j++)
            if(*(image + i * MT9V03X_W + j) > threshold)
            {
                binary_image[i][j] = 255;
            }
            else
            {
                binary_image[i][j] = 0;
            }
        }
}
/*************************************************************************************
 * @brief  逆透视图像处理
 * @param  source_image: 输入图像数据
 * @param  target_image: 输出图像数据
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void Get_Inverse_Perspective_Image(uint8(*source_image)[MT9V03X_W], uint8 (*target_image)[MT9V03X_W]))          // 透视变换
{
    uint8 i = 0, j = 0;
    for(j = 0; j < MT9V03X_H; j ++)
    {
        for(i = 0; i < MT9V03X_W; i ++)
        {
              target_image[j][i] = source_image[(int)map_y[j][i]][(int)map_x[j][i]];
        }
    }
}
// /*************************************************************************************
//  * @brief  寻找单最长白列
//  * @param  image: 输入图像数据
//  * @return 无
//  ************************************************************************************/  
// AT_ITCM_SECTION_INIT(void search_ref_col(uint8 *image))
// {
//     int16 col, row;
//     int16 current_point = 0;
//     int16 next_point = 0;
// 	int16 min_distance = MT9V03X_H - 1;
//     int16 min_distance1 = MT9V03X_H - 1;
//     // 初始化 remote_distance 数组，设置每列的初始距离为图像高度减1
//     for(col = 0; col < MT9V03X_W; col += OFFSET)
//     {
//         remote_distance[col] = MT9V03X_H - 1;
//         //remote_distance1[col] = MT9V03X_H - 1;
//     }
//     // 遍历图像的每一列
//     for(col = 0; col < MT9V03X_W; col += OFFSET)
//     {
//         // 从底部向上遍历每一行
//         for(row = MT9V03X_H-1; row > 0; row -= OFFSET)
//         {
//             // 获取当前像素点的值
//             current_point = *(image + row * MT9V03X_W + col);
//             if(current_point == 255)
//             {
//                 continue;
//             }
//             if(current_point == 0 || row == STOPROW)
//             {
//                 remote_distance[col] = row;
//                 break;
//             }        
//         }
//         // 更新最小距离和对应的列
//         if(remote_distance[col] < min_distance)
//         {
//             min_distance = remote_distance[col];
//             longest_col = col; 
//         }
//     }

//     // // 遍历图像的每一列
//     // for(col = 90; col < MT9V03X_W; col += OFFSET)
//     // {
//     //     // 从底部向上遍历每一行
//     //     for(row = MT9V03X_H-1; row > 0; row -= OFFSET)
//     //     {
//     //         // 获取当前像素点的值
//     //         current_point = *(image + row * MT9V03X_W + col);
//     //         if(current_point == 255)
//     //         {
//     //             continue;
//     //         }
//     //         if(current_point == 0 || row == STOPROW)
//     //         {
//     //             remote_distance1[col] = row;
//     //             break;
//     //         }        
//     //     }
//     //     // 更新最小距离和对应的列
//     //     if(remote_distance1[col] < min_distance1)
//     //     {
//     //         min_distance1 = remote_distance1[col];
//     //         longest_col1 = col; 
//     //     }
//     // }
// }
/*************************************************************************************
 * @brief  寻找左右最长白列
 * @param  image: 输入图像数据
 * @return 无
 ************************************************************************************/  
AT_ITCM_SECTION_INIT(void search_ref_col(uint8 *image))
{
     int16 col, row;
    int16 current_point = 0;
    int16 next_point = 0;
	int16 min_distance = MT9V03X_H - 1;
    int16 min_distance1 = MT9V03X_H - 1;
    // 初始化 remote_distance 数组，设置每列的初始距离为图像高度减1
    for(col = 0; col < MT9V03X_W; col += OFFSET)
    {
        remote_distance[col] = MT9V03X_H - 1;
        remote_distance1[col] = MT9V03X_H - 1;
    }
    // 遍历图像的每一列
    for(col = 90; col > 0; col -= OFFSET)
    {
        // 从底部向上遍历每一行
        for(row = MT9V03X_H-1; row > 0; row -= OFFSET)
        {
            // 获取当前像素点的值
            current_point = *(image + row * MT9V03X_W + col);
            if(current_point == 255)
            {
                continue;
            }
            if(current_point == 0 || row == STOPROW)
            {
                remote_distance[col] = row;
                break;
            }        
        }
        // 更新最小距离和对应的列
        if(remote_distance[col] < min_distance)
        {
            min_distance = remote_distance[col];
            longest_col = col; 
        }
    }

    // 遍历图像的每一列
    for(col = 90; col < MT9V03X_W; col += OFFSET)
    {
        // 从底部向上遍历每一行
        for(row = MT9V03X_H-1; row > 0; row -= OFFSET)
        {
            // 获取当前像素点的值
            current_point = *(image + row * MT9V03X_W + col);
            if(current_point == 255)
            {
                continue;
            }
            if(current_point == 0 || row == STOPROW)
            {
                remote_distance1[col] = row;
                break;
            }        
        }
        // 更新最小距离和对应的列
        if(remote_distance1[col] < min_distance1)
        {
            min_distance1 = remote_distance1[col];
            longest_col1 = col; 
        }
    }
    if(cross_type == CROSS_IN)
    {
        if(Lright_found && (sleftline_num < srightline_num)) 
        {               
                        longest_col1 = longest_col;
                        min_distance1 = min_distance;
        }
        else if(Lleft_found && (srightline_num < sleftline_num)) 
        {               
                        longest_col = longest_col1;
                        min_distance = min_distance1;
        }
    }
    if(min_distance < min_distance1 - 40)
    {
        longest_col1 = longest_col;
        min_distance1 = min_distance;
    }
    else if(min_distance1 < min_distance - 40)
    {
        longest_col = longest_col1;
        min_distance = min_distance1;
    }
}
/*************************************************************************************
 * @brief  从左右最长白列往两边找黑白交界点作为爬线起始点
 * @param  image: 输入图像数据
 * @param  Starty: 起始行
 * @param  LeftStartPointx: 左起始点x坐标
 * @param  LeftStartPointy: 左起始点y坐标
 * @param  RightStartPointx: 右起始点x坐标
 * @param  RightStartPointy: 右起始点y坐标
 * @return 左右起始点是否同时找到
 ************************************************************************************/
AT_ITCM_SECTION_INIT(uint8 Find_Start_Point(uint8(*image)[MT9V03X_W], uint8 Starty,
                                            uint8 *LeftStartPointx, uint8 *LeftStartPointy,
                                            uint8 *RightStartPointx, uint8 *RightStartPointy))
{
    uint8 i = 0, j = 0;
    int searchnum = 30;
    uint8 Startx = 0;
    uint8 StartyL = Starty;
    uint8 StartyR = Starty;

    L_Is_Found = 0;
    R_Is_Found = 0;

    int black_count = 0;
     if (box_type == BOX_FIND)
    {
        searchnum = 50;
    }
     else if(cross_type == CROSS_IN)
    {
        searchnum = 30;
    }
    else // 默认模式
    {
        
    }
   for (j = 0; j < searchnum; j++)
        {
            black_count = 0;
            for (Startx = longest_col; Startx > 1; Startx--)
            {
                if (image[StartyL][Startx - 1] == 0)
                {
                    black_count++;
                    if (black_count >= 2)
                    {
                        *LeftStartPointx = Startx;
                        *LeftStartPointy = StartyL;
                        L_Is_Found = 1;
                        break;
                    }
                }
                else
                    black_count = 0;
            }
            if (L_Is_Found) break;
            StartyL--;
        }

        for (j = 0; j < searchnum; j++)
        {
            black_count = 0;
            for (Startx = longest_col1; Startx < MT9V03X_W - 2; Startx++)
            {
                if (image[StartyR][Startx + 1] == 0)
                {
                    black_count++;
                    if (black_count >= 2)
                    {
                        *RightStartPointx = Startx;
                        *RightStartPointy = StartyR;
                        R_Is_Found = 1;
                        break;
                    }
                }
                else
                    black_count = 0;
            }
            if (R_Is_Found) break;
            StartyR--;
        }
    return (L_Is_Found && R_Is_Found) ? 1 : 0;
}

// AT_ITCM_SECTION_INIT(uint8 Find_Start_Point(uint8(*image)[MT9V03X_W],uint8 Starty,uint8 *LeftStartPointx,uint8 *LeftStartPointy,uint8 *RightStartPointx,uint8 *RightStartPointy))
// {
//     uint8 i = 0, j = 0;
    
// 	int searchnum = 50;
// 	// int searchnum0 = 30;
//     // int searchnum1 = 30;
//     uint8 Startx  = 0;            //起始点取最长一列
//     uint8 StartyL  = Starty;
//     uint8 StartyR  = Starty;
	
	
//     float temp1,temp2;
    
//     L_Is_Found = 0;
//     R_Is_Found = 0;
// 	if(circle_type == CIRCLE_LEFT_RUNNING)
// 	{
// 		searchnum = 60;
//          for(j = 0; j < searchnum; j++)                 // 找起始点,连续找10行，找到为止
//         {
        
//             for(Startx = longest_col ; Startx > 0; Startx--)
//             {
//                 if(image[StartyL][Startx-1] == 0)
//                 {
//                     *LeftStartPointx = Startx;
//                     *LeftStartPointy = StartyL;
//                     L_Is_Found = 1;
//                     break;
//                 }           
//             }
//             if(L_Is_Found) 
//                 break;
//             else
//             {
//                 StartyL--;
//             }
//         }
//         for(j = 0; j < searchnum; j++)                 // 找起始点,连续找10行，找到为止
//         {
//             for(Startx = longest_col ;Startx < MT9V03X_W - 1;Startx++)
//             {
//                 if(image[StartyR][Startx+1] == 0)
//                 {
//                     *RightStartPointx = Startx;
//                     *RightStartPointy = StartyR;
//                     R_Is_Found = 1;
//                     break;
//                 }
//             }
//             if(R_Is_Found)
//                 break;
//             else
//             {
//                 StartyR--;
//             }
//         }
// 	}
//     if(circle_type == CIRCLE_RIGHT_RUNNING)
//     {
//         searchnum = 60;
//           for(j = 0; j < searchnum; j++)                 // 找起始点,连续找10行，找到为止
//         {
        
//             for(Startx = longest_col1 ; Startx > 0; Startx--)
//             {
//                 if(image[StartyL][Startx-1] == 0)
//                 {
//                     *LeftStartPointx = Startx;
//                     *LeftStartPointy = StartyL;
//                     L_Is_Found = 1;
//                     break;
//                 }           
//             }
//             if(L_Is_Found) 
//                 break;
//             else
//             {
//                 StartyL--;
//             }
//         }
//         for(j = 0; j < searchnum; j++)                 // 找起始点,连续找10行，找到为止
//         {
//             for(Startx = longest_col1 ;Startx < MT9V03X_W - 1;Startx++)
//             {
//                 if(image[StartyR][Startx+1] == 0)
//                 {
//                     *RightStartPointx = Startx;
//                     *RightStartPointy = StartyR;
//                     R_Is_Found = 1;
//                     break;
//                 }
//             }
//             if(R_Is_Found)
//                 break;
//             else
//             {
//                 StartyR--;
//             }
//         }
//     }
//     else
//     {
//         for(j = 0; j < searchnum; j++)                 // 找起始点,连续找10行，找到为止
//         {
        
//             for(Startx = longest_col ; Startx > 0; Startx--)
//             {
//                 if(image[StartyL][Startx-1] == 0)
//                 {
//                     *LeftStartPointx = Startx;
//                     *LeftStartPointy = StartyL;
//                     L_Is_Found = 1;
//                     break;
//                 }           
//             }
//             if(L_Is_Found) 
//                 break;
//             else
//             {
//                 StartyL--;
//             }
//         }
//         for(j = 0; j < searchnum; j++)                 // 找起始点,连续找10行，找到为止
//         {
//             for(Startx = longest_col1 ;Startx < MT9V03X_W - 1;Startx++)
//             {
//                 if(image[StartyR][Startx+1] == 0)
//                 {
//                     *RightStartPointx = Startx;
//                     *RightStartPointy = StartyR;
//                     R_Is_Found = 1;
//                     break;
//                 }
//             }
//             if(R_Is_Found)
//                 break;
//             else
//             {
//                 StartyR--;
//             }
//         }
//     }

//     if(L_Is_Found && R_Is_Found)
//         return 1;
//     else
//         return 0;
// }
/*************************************************************************************
 * @brief  左手法寻线
 * @param  image: 输入图像数据
 * @param  x: 起始点x坐标
 * @param  y: 起始点y坐标
 * @param  line: 存储线段坐标的数组
 * @param  num: 存储线段数量的指针
 * @param  stopline: 停止行
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void lefthand_search_line(uint8(*image)[MT9V03X_W],int x,int y,int line[][2],int *num, int stopline))
{
    int dir = 0;//方向
    int turn = 0;//转弯次数
    int step = 0;//步数

    while(step < LINENUM && 0 < x && x < MT9V03X_W - 1 && 0 < y && y < MT9V03X_H - 1 && turn < 4 && y > stopline) 
    {

        int current_val = image[y][x];
        int front_val = image[y+dir_front[dir][1]][x+dir_front[dir][0]];
        int frontleft_val = image[y+dir_frontleft[dir][1]][x+dir_frontleft[dir][0]];

        if(front_val == 0)
        {
            dir = (dir + 1) % 4;
            turn++;
        }
        else if (frontleft_val  == 0)
        {
            x += dir_front[dir][0];
            y += dir_front[dir][1];
            line[step][0] = x;
            line[step][1] = y;
            step++;
            turn = 0;
        }
        else
        {
            x += dir_front[dir][0];
            y += dir_front[dir][1];
            dir = (dir + 3) % 4;
            line[step][0] = x;
            line[step][1] = y;
            step++;
            turn = 0;
        }
        if(step>2 && x==line[step-2][0] && y==line[step-2][1])//找了一圈找回来了
        {
            step--;
            break;
        }         
    }
    *num = step; 
}
/*************************************************************************************
 * @brief  右手法寻线
 * @param  image: 输入图像数据
 * @param  x: 起始点x坐标
 * @param  y: 起始点y坐标
 * @param  line: 存储线段坐标的数组
 * @param  num: 存储线段数量的指针
 * @param  stopline: 停止行
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void righthand_search_line(uint8(*image)[MT9V03X_W],int x,int y,int line[][2],int *num, int stopline))
{
     int dir = 0; // 方向
     int turn = 0; // 转弯次数
     int step = 0; // 步数
    while(step < LINENUM && 0 < x && x < MT9V03X_W - 1 && 0 < y && y < MT9V03X_H - 1 && turn < 4 && y > stopline)
    {

        int current_val = image[y][x];
        int front_val = image[y+dir_front[dir][1]][x+dir_front[dir][0]];
        int frontright_val = image[y+dir_frontright[dir][1]][x+dir_frontright[dir][0]];
        if(front_val == 0)
        {
            dir = (dir + 3) % 4;
            turn++;
        }
        else if (frontright_val  == 0)
        {
            x += dir_front[dir][0];
            y += dir_front[dir][1];
            line[step][0] = x;
            line[step][1] = y;
            step++;
            turn = 0;
        }
        else
        {
            x += dir_front[dir][0];
            y += dir_front[dir][1];
            dir = (dir + 1) % 4;
            line[step][0] = x;
            line[step][1] = y;
            step++;
            turn = 0;
        }
        if(step>2 && x==line[step-2][0] && y==line[step-2][1])//找了一圈找回来了
        {
            step--;
            break;
        }     
    }
    *num = step; 
 }
 /*************************************************************************************
 * @brief  边线透视变换,将迷宫法找到的线段坐标转换为透视变换后的坐标
 * @param  line: 输入线段坐标
 * @param  inverse_line: 输出透视变换后的线段坐标
 * @param  num: 输入线段数量
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void EdgePerspectiveTransform(int line[][2],float inverse_line[][2],int num))
{
    for(int i = 0; i < num; i++)
    {
        inverse_line[i][1] = map_y_direct[line[i][1]][line[i][0]];
        inverse_line[i][0] = map_x_direct[line[i][1]][line[i][0]];
    }
}
/*************************************************************************************
 * @brief  窗口滑动滤波
 * @param  line_in 输入线段坐标
 * @param  line_out 输出线段坐标
 * @param  num 输入线段数量
 * @param  kernel_size 滤波窗口大小
 * @return 无
 ************************************************************************************/
 AT_ITCM_SECTION_INIT(void kernel_filter(float line_in[][2],float line_out[][2],int num,int kernel_size))
{
    int half_kernel_size = kernel_size / 2;
    for (int i = 0; i < num; i++)
    {
        float sum_x = 0;
        float sum_y = 0;
        for (int j = -half_kernel_size; j <= half_kernel_size; j++)
        {
            int index = clip(i + j, 0, num - 1);
            sum_x += line_in[index][0];
            sum_y += line_in[index][1];
        }
        line_out[i][0] = (sum_x / kernel_size);
        line_out[i][1] = (sum_y / kernel_size);
    }
}
/*************************************************************************************
 * @brief  线性插值等距采样,超过距离两点内补点，不足距离拉长2点的距离
 * @param  line_in 输入线段坐标
 * @param  line_out 输出线段坐标
 * @param  num1 输入线段数量
 * @param  num2 输出线段数量指针
 * @param  resample_size 采样间隔
 * @return 无
 ************************************************************************************/
 AT_ITCM_SECTION_INIT(void resample_line(float line_in[][2],float line_out[][2],int num1,int *num2,float resample_size))
{
    float remain = 0.0f;
    int len = 0;
    
    for(int i=0; i < num1-1 && len < LINENUM; i++) // 因为dx是i和i+1的差值，所以只需到num1-1
    {
        float x0 = line_in[i][0];
        float y0 = line_in[i][1];
        float dx = line_in[i+1][0] - x0;
        float dy = line_in[i+1][1] - y0;
        float dn = sqrtf(dx*dx + dy*dy);
             
        dx /= dn;
        dy /= dn;

        while(remain < dn && len < LINENUM)
        {
            float step = fminf(remain, dn);
            x0 += dx * step;
            y0 += dy * step;
            
            line_out[len][0] = x0; // 四舍五入
            line_out[len][1] = y0;
            
            len++;
            dn -= step;
            remain = resample_size;
        }
        remain -= dn;
    }
    *num2 = len;
}
/*************************************************************************************
 * @brief  计算前这个点到前一个点与这个点到后一个点的角度相对变化（2条线段的角度变化）
 * @param  num: 输入线段数量
 * @param  angle_out: 输出角度变化数组
 * @param  dist: 点之间的间隔
 * @return 限制后的索引
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void cal_angles_rate(float(*line)[2], int num, float angle_out[], int dist))
{
    for (int i = 0; i < num; i++) 
    {
        if (i <= 0 || i >= num - 1) 
        {
            angle_out[i] = 0;
            continue;
        }
        float dx1 = line[i][0] - line[clip(i - dist, 0, num - 1)][0];
        float dy1 = line[i][1] - line[clip(i - dist, 0, num - 1)][1];
        float dn1 = sqrtf(dx1 * dx1 + dy1 * dy1);
        float dx2 = line[clip(i + dist, 0, num - 1)][0] - line[i][0];
        float dy2 = line[clip(i + dist, 0, num - 1)][1] - line[i][1];
        float dn2 = sqrtf(dx2 * dx2 + dy2 * dy2);
        float c1 = dx1 / dn1;
        float s1 = dy1 / dn1;
        float c2 = dx2 / dn2;
        float s2 = dy2 / dn2;
        angle_out[i] = atan2f(c1 * s2 - c2 * s1, c2 * c1 + s2 * s1);
    }
}
/*************************************************************************************
 * @brief  非极大值抑制
 * @param  angle_in: 输入角度数组
 * @param  angle_out: 输出角度数组
 * @param  num: 输入线段数量
 * @param  window_size: 窗口大小
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void non_maximum_suppression(float angle_in[], float angle_out[],int num, int window_size))
{
    for (int i = 0; i < num; i++) 
    {
        angle_out[i] = angle_in[i];
        for (int j = -window_size; j <= window_size; j++) 
        {
            if (fabs(angle_in[clip(i + j, 0, num - 1)]) > fabs(angle_out[i])) 
            {
                angle_out[i] = 0;
                break;
            }
        }
    }
}
/*************************************************************************************
 * @brief  左中线平移
 * @param  line_in: 输入线段坐标
 * @param  line_out: 输出线段坐标
 * @param  num: 输入线段数量
 * @param  dis: 中线距离
 * @param  proximity: 临近点距离
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void track_left_line(float(*line_in)[2],float(*line_out)[2],int num,float dis,int proximity))
{
    for (int i = 0; i < num; i++) 
    {
        float dx = line_in[clip(i + proximity, 0, num - 1)][0] - line_in[clip(i - proximity, 0, num - 1)][0];
        float dy = line_in[clip(i + proximity, 0, num - 1)][1] - line_in[clip(i - proximity, 0, num - 1)][1];
        float dn = sqrtf(dx * dx + dy * dy);
        dx /= dn;
        dy /= dn;
        line_out[i][0] = line_in[i][0] - dy * dis;
        line_out[i][1] = line_in[i][1] + dx * dis;
    }
}
/*************************************************************************************
 * @brief  右中线平移
 * @param  line_in: 输入线段坐标
 * @param  line_out: 输出线段坐标
 * @param  num: 输入线段数量
 * @param  dis: 中线距离
 * @param  proximity: 临近点距离
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void track_right_line(float(*line_in)[2],float(*line_out)[2],int num,float dis,int proximity))
{
    for (int i = 0; i < num; i++) 
    {
        float dx = line_in[clip(i + proximity, 0, num - 1)][0] - line_in[clip(i - proximity, 0, num - 1)][0];
        float dy = line_in[clip(i + proximity, 0, num - 1)][1] - line_in[clip(i - proximity, 0, num - 1)][1];
        float dn = sqrtf(dx * dx + dy * dy);
        dx /= dn;
        dy /= dn;
        line_out[i][0] = line_in[i][0] + dy * dis;
        line_out[i][1] = line_in[i][1] - dx * dis;
    }
}
/*************************************************************************************
 * @brief  赛道边线处理
 * @param  image: 输入图像数据
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void find_line(uint8(*image)[MT9V03X_W]))
{
    uint8 x1 = 0,y1 = 0;
    uint8 x2 = 0,y2 = 0;

    search_ref_col((uint8 *)image);// 找到左右最长白列
    Find_Start_Point(image,MT9V03X_H-10,&x1,&y1,&x2,&y2);
    // ips200_show_int(8*0,16*3,x1,3);
    // ips200_show_int(8*4,16*3,y1,3);
    // ips200_show_int(8*8,16*3,x2,3);
    // ips200_show_int(8*12,16*3,y2,3);
    if(L_Is_Found)// 找到起始点
        /* 以下代码的坐标点数量都是line_num */
        lefthand_search_line(image,x1,y1,leftline,&leftline_num,STOPLINE);// 左手法找左边线   
    else
        leftline_num = 0;
    if(R_Is_Found)
        righthand_search_line(image,x2,y2,rightline,&rightline_num,STOPLINE);// 右手法找右边线
    else
        rightline_num = 0;

        EdgePerspectiveTransform(leftline,ileftline,leftline_num);// 左边线透视变换
        EdgePerspectiveTransform(rightline,irightline,rightline_num);// 右边线透视变换

        kernel_filter(ileftline,fleftline,leftline_num,WINDOWSIZE);// 左边线滤波
        kernel_filter(irightline,frightline,rightline_num,WINDOWSIZE);// 右边线滤波

        /* 以下代码的坐标点数量都是sline_num */
        resample_line(fleftline,sleftline,leftline_num,&sleftline_num,pixel_per_cm*resample_distance);// 左边线等距采样
        resample_line(frightline,srightline,rightline_num,&srightline_num,pixel_per_cm*resample_distance);// 右边线等距采样

        track_left_line(sleftline,midlineL,sleftline_num,pixel_per_cm*(ROADWIDTH/2+2),3);// 左边线平移
        track_right_line(srightline,midlineR,srightline_num,pixel_per_cm*(ROADWIDTH/2-2),3);// 右边线平移


    //sprintf(string,"L:%d,%d,R:%d,%d    ",x1,y1,x2,y2);
	//ips200_show_string(8*0,16*3,string);
}

/*************************************************************************************
 * @brief  角点寻找和直线判断
 * @param  无
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void find_corners(void))
{
    int i;
    int cornner0_num = 0;
    int cornner1_num = 0;
    Lleft_found = Lright_found = false;
    Lleftout_found = Lrightout_found = false;
    is_leftstraight = (sleftline_num >= 70);
    is_rightstraight = (srightline_num >= 70);

    cal_angles_rate(sleftline,sleftline_num,leftangle,WINDOWSIZE*2);// 左边线角度变化率
    cal_angles_rate(srightline,srightline_num,rightangle,WINDOWSIZE*2);// 右边线角度变化率

    non_maximum_suppression(leftangle,fleftangle,sleftline_num,WINDOWSIZE);// 左边线非极大值抑制
    non_maximum_suppression(rightangle,frightangle,srightline_num,WINDOWSIZE);// 右边线非极大值抑制

    for(i=0;i<sleftline_num;i++)
    {
        if(fleftangle[i]==0) continue;
        float lastL = fleftangle[clip(i - WINDOWSIZE,0,sleftline_num-1)];
        float nextL = fleftangle[clip(i + WINDOWSIZE,0,sleftline_num-1)];
        float conf  = fleftangle[i];//相当于一个平滑的滤波，提高特殊角点的识别度

        if( Lleftout_found == false && conf > 60. / 180. * PI  && conf < 170. / 180. * PI )
        {
            Lleftout_found = true;
            Lleftout_point = i;
        }
        if(Lleftout_found == false && Lleft_found == false && conf < -70. / 180. * PI  && conf > -140. / 180. * PI )
        {
                if(circle_type == CIRCLE_LEFT_OUT)
                {
                    if(i<=50)
                    {
                        Lleft_point = i;
                        Lleft_found = true;
                    }
                }
                else
                {
                    if(i<=45)
                    {
                        Lleft_point = i;
                        Lleft_found = true;
                    }
                }
        }
        
        if(conf > 5. / 180. * PI && i < 60) is_leftstraight = false;
    }

    for(i=0;i<srightline_num;i++)
    {
        if(frightangle[i]==0) continue;
        float lastR = frightangle[clip(i - WINDOWSIZE,0,srightline_num-1)];
        float nextR = frightangle[clip(i + WINDOWSIZE,0,srightline_num-1)];
        float conf  = frightangle[i];

        if( Lrightout_found == false && conf < - 60. / 180. * PI  && conf > -170. / 180. * PI )
        {
            Lrightout_found = true;
            Lrightout_point = i;
        }
       if(Lrightout_found == false && Lright_found == false && conf > 70. / 180. * PI  && conf < 140. / 180. * PI )
        {
                if(circle_type == CIRCLE_RIGHT_OUT)
                {
                    if(i<=50)
                    {
                        Lright_point = i;
                        Lright_found = true;
                    }
                }
                else
                {
                    if(i<=45)
                    {
                        Lright_point = i;
                        Lright_found = true;
                    }
                }
        }
        if(conf > 5. / 180. * PI && i < 60) is_rightstraight = false;
    }
    // ips200_show_int(8*0,16*3,Lleft_found,2);
    // ips200_show_int(8*10,16*3,Lright_found,2);
}



/*************************************************************************************
 * @brief  单边角点处理
 * @param  无
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void single_corner_process(void))
{

    int i = 0;
    // 左角点处理
    if (Lleft_found) 
    {
        int L0_pty = map_y[(int)round(sleftline[Lleft_point][1])][(int)round(sleftline[Lleft_point][0])] - 20;
        int L0_ptx = map_x[(int)round(sleftline[Lleft_point][1])][(int)round(sleftline[Lleft_point][0])] - 20;
        draw_point(L0_ptx,L0_pty+16*8,RGB565_BLUE);
        L0_pty = clip(L0_pty, 0, MT9V03X_H - 1);
        L0_ptx = clip(L0_ptx, 0, MT9V03X_W - 1);
        bool white_found = false;  
        if(binary_image[L0_pty][L0_ptx] == 255)
        {
            for (; L0_pty > 0; L0_pty--) 
            {
                if (binary_image[L0_pty][L0_ptx] == 255) { white_found = true;}
                if ((binary_image[L0_pty][L0_ptx] == 0 && (white_found)))
                {
                    break;
                }
            }
            white_found = false;
            if(binary_image[L0_pty+1][L0_ptx] == 255)
                lefthand_search_line(binary_image,L0_ptx,L0_pty+1,Fleftline,&Fleftline_num,STOPLINE);
            else
                Fleftline_num = 0;
        }
        else
        {
            Fleftline_num = 0;
        }
        EdgePerspectiveTransform(Fleftline,Fileftline,Fleftline_num);// 左边线透视变换
        kernel_filter(Fileftline,Ffleftline,Fleftline_num,WINDOWSIZE);// 左边线滤波
        resample_line(Ffleftline,Fsleftline,Fleftline_num,&Fsleftline_num,pixel_per_cm*resample_distance);// 左边线等距采样
        FLleft_found = false;
        cal_angles_rate(Fsleftline,Fsleftline_num,Fleftangle,WINDOWSIZE*2);// 左边线角度变化率
        non_maximum_suppression(Fleftangle,Ffleftangle,Fsleftline_num,WINDOWSIZE);// 左边线非极大值抑制
        for(int i=0;i<Fsleftline_num;i++)
        {
            if(Ffleftangle[i]==0) continue;
            float lastL = Ffleftangle[clip(i - WINDOWSIZE,0,Fsleftline_num-1)];
            float nextL = Ffleftangle[clip(i + WINDOWSIZE,0,Fsleftline_num-1)];
            float conf  = fabs(Ffleftangle[i]);
    
            if(FLleft_found == false && 80. / 180. * PI < conf && conf < 100. / 180. * PI && i < 40)
            {
                FLleft_point = i;
                FLleft_found = true;
            }
        }
    }
    //右角点处理
    if(Lright_found)
    {
        int L1_pty = map_y[(int)round(srightline[Lright_point][1])][(int)round(srightline[Lright_point][0])] - 20;
        int L1_ptx = map_x[(int)round(srightline[Lright_point][1])][(int)round(srightline[Lright_point][0])] + 20;
        draw_point(L1_ptx,L1_pty+16*8,RGB565_BLUE);
        L1_pty = clip(L1_pty, 0, MT9V03X_H - 1);
        L1_ptx = clip(L1_ptx, 0, MT9V03X_W - 1);
        bool white_found = false;
        if(binary_image[L1_pty][L1_ptx] == 255)
        {
            for (; L1_pty > 0; L1_pty--) 
            {
                if (binary_image[L1_pty][L1_ptx] == 255) { white_found = true;}
                if ((binary_image[L1_pty][L1_ptx] == 0 && (white_found)))
                {
                    break;
                }
            }
            white_found = false;
            if(binary_image[L1_pty+1][L1_ptx] == 255)
                righthand_search_line(binary_image,L1_ptx,L1_pty+1,Frightline,&Frightline_num,STOPLINE);
            else
                Frightline_num = 0;
        }
        else
        {
            Frightline_num = 0;
        }
        EdgePerspectiveTransform(Frightline,Firightline,Frightline_num);// 右边线透视变换
        kernel_filter(Firightline,Ffrightline,Frightline_num,WINDOWSIZE);// 右边线滤波
        resample_line(Ffrightline,Fsrightline,Frightline_num,&Fsrightline_num,pixel_per_cm*resample_distance);// 右边线等距采样
        FLright_found = false;
        cal_angles_rate(Fsrightline,Fsrightline_num,Frightangle,WINDOWSIZE*2);// 右边线角度变化率
        non_maximum_suppression(Frightangle,Ffrightangle,Fsrightline_num,WINDOWSIZE);// 右边线非极大值抑制
        for(int i=0;i<Fsrightline_num;i++)
        {
            if(Ffrightangle[i]==0) continue;
            float lastR = Ffrightangle[clip(i - WINDOWSIZE,0,Fsrightline_num-1)];
            float nextR = Ffrightangle[clip(i + WINDOWSIZE,0,Fsrightline_num-1)];
            float conf  = fabs(Ffrightangle[i]);
    
            if(FLright_found == false && 80. / 180. * PI < conf && conf < 100. / 180. * PI && i < 40)
            {
                FLright_point = i;
                FLright_found = true;
            }
        }
    }
}

