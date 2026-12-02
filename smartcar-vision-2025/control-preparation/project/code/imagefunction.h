#ifndef _IMAGEFUNCTION_H_
#define _IMAGEFUNCTION_H_
/* 头文件声明 */
#include "zf_common_headfile.h"

/* 函数声明 */
int get_mirrored_index(int index, int num);
int clip(int x, int low, int up);
float fclip(float x, float low, float up);
void BlockotsuThreshold(uint8 *image, uint16 startx, uint16 starty, uint16 endx, uint16 endy);
void Get_Inverse_Perspective_Image(uint8(*source_image)[MT9V03X_W], uint8 (*target_image)[MT9V03X_W]);
void search_ref_col(uint8 *image);
uint8 Find_Start_Point(uint8(*image)[MT9V03X_W],uint8 Starty,uint8 *LeftStartPointx,uint8 *LeftStartPointy,uint8 *RightStartPointx,uint8 *RightStartPointy);
void lefthand_search_line(uint8(*image)[MT9V03X_W],int x,int y,int line[][2],int *num, int stopline);
void righthand_search_line(uint8(*image)[MT9V03X_W],int x,int y,int line[][2],int *num, int stopline);
void EdgePerspectiveTransform(int line[][2],float inverse_line[][2],int num);
void kernel_filter(float line_in[][2],float line_out[][2],int num,int kernel_size);
void resample_line(float line_in[][2],float line_out[][2],int num1,int *num2,float resample_size);
void cal_angles_rate(float(*line)[2], int num, float angle_out[], int dist);
void non_maximum_suppression(float *angle_in, float *angle_out, int num, int dist);
void track_left_line(float(*line_in)[2],float(*line_out)[2],int num,float dis,int proximity);
void track_right_line(float(*line_in)[2],float(*line_out)[2],int num,float dis,int proximity);
void single_corner_process(void);
//void search_far_ref_col(uint8 *image);
void find_line(uint8(*image)[MT9V03X_W]);
void find_corners(void);


#endif