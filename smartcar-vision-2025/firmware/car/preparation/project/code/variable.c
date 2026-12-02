#include "variable.h"

/* 找起始点 */
uint8 L_Is_Found = 0, R_Is_Found = 0;   //找到起点时挂出对应标志位
uint8 FarL_Is_Found = 0, FarR_Is_Found = 0; 
int cross_cornerL_x;
int cross_cornerR_x;

/*  最长列 */
int longest_col = 0;
int remote_distance[MT9V03X_W];

int longest_col1 = 0;
int remote_distance1[MT9V03X_W];



/* cur line */
int leftline_num = 0;
int rightline_num = 0;

int sleftline_num = 0;
int srightline_num = 0;

int midlineL_num = 0;
int midlineR_num = 0;

int leftangle_num = 0;
int rightangle_num = 0;

bool Lleft_found, Lright_found;

bool Lleftout_found,Lrightout_found;

bool FLleftout_found;
bool FLrightout_found;

int Lleftout_point;
int Lrightout_point;

int FLleftout_point;
int FLrightout_point;

int Lleft_point;
int Lright_point;
/*-----------------------------*/
/* far line*/

int far_x11 = 20,far_y11 = MT9V03X_H-50;
int far_x22 = 167,far_y22 = MT9V03X_H-50;

int Fleftline_num = 0;
int Frightline_num = 0;

int Fsleftline_num = 0;
int Fsrightline_num = 0;

int FmidlineL_num = 0;
int FmidlineR_num = 0;

int Fleftangle_num = 0;
int Frightangle_num = 0;
/////////////////////////////////
/* 补线*/
int pleftline_num = 0;
int prightline_num = 0;

int spleftline_num = 0;
int sprightline_num = 0;

int pmidlineL_num = 0;
int pmidlineR_num = 0;
/*------------十字------------------*/
bool FLleft_found, FLright_found;

int FLleft_point;
int FLright_point;

int not_have_line = 0;
int cross_dis = 0;

bool int_cross_disflag = false;
float cross_distance = 0;
/*----------纯跟踪-------------------*/
int aim_idx;
float aim_distance = AIMDIS;//35  25 28 2
float R = 0;
float wc = 0;
/*------------推箱子------------------*/
uint8 uart_get_data[64];                                                        // 串口接收数据缓冲区
uint8 fifo_get_data[64];                                                        // fifo 输出读出缓冲区

uint8 get_data = 0;                                                             // 接收数据变量
uint32 fifo_data_count = 0;                                                     // fifo 数据个数

fifo_struct uart_data_fifo;
int classify_flag = 1;
int classify_finish_flag = 0;
uint16_t box_x = 0, box_y = 0, box_w = 0;
float box_sqrtw;
int uart_flag = 0;
float curyaw;
int isout;
int box_cnt = 0;
int keep_cnt;
int push_cnt;
int box_move_flag;
int box_push_flag;
bool int_box_disflag;//积分距离标志
bool int_findway_disflag;
float box_distance;//积分距离

bool stop_flag = false;
bool pos_correct_flag = false; //位置修正标志
bool classifyopen_flag = false; //分类打开标志
bool classifyfinish_flag = false;
bool keep_cnt_flag = false;
bool push_dis_flag = false;
bool isout_allow_flag = false; 
bool push_cnt_flag = false;
float push_dis = 0;
bool int_box2_flag = false;
int beep_cnt;


/*------------环岛------------------*/
bool out_flag;
float out_distance;
bool int_circle_disflag = false;
float circle_distance = 0;
int none_left_line; 
int none_right_line;
int have_left_line;
int have_right_line;
float circle_yaw;
int circle_in_flag;
float circle_in_distance;
/* 分类 */
fifo_struct classify_data_fifo;
uint8 classify_data[64]; // 分类数据缓冲区
int show_classify_flag = 0;

int8 chinese_index[] = {0, 2, 5, 8, 10, 13, 15, 18, 21, 24, 26, 28, 30, 35, 38};
int8 chinese_num[] = {2, 3, 3, 2, 3, 2, 3, 3, 3, 2, 2, 2, 5, 3, 2};

int8 classify_index = 0;

circle_buf  classify_buf; // 定义一个循环缓冲区用于存储分类数据
uint32_t lenth = classifynum_max;
uint8_t classify_store[classifynum_max] = {0};
uint8_t show_classify_page = 1;

enum track_type_e track_type = TRACK_LEFT; // 0:左边线 1:右边线
enum cross_type_e cross_type = CROSS_NONE; // 0:非十字 1:十字开始 2:十字内部
enum box_type_e box_type = BOX_NONE;
enum circle_type_e circle_type =CIRCLE_NONE;


// 长直道
bool is_leftstraight, is_rightstraight;

// 弯道
bool is_leftturn, is_rihgtturn;

//采集到图像后开始巡线
int is_start_track = 0;

int car_stop = 0;
//迷宫法
/* 前进方向定义：
 *   0
 * 3   1
 *   2
 */
AT_DTCM_SECTION_ALIGN_INIT(const int dir_front[4][2], 8) = {{0,  -1},
                                                            {1,  0},
                                                            {0,  1},
                                                            {-1, 0}};
AT_DTCM_SECTION_ALIGN_INIT(const int dir_frontleft[4][2], 8) = {{-1, -1},
                                                                {1,  -1},
                                                                {1,  1},
                                                                {-1, 1}};
AT_DTCM_SECTION_ALIGN_INIT(const int dir_frontright[4][2], 8) = {{1,  -1},
                                                                 {1,  1},
                                                                 {-1, 1},
                                                                 {-1, -1}};


AT_DTCM_SECTION_ALIGN(uint8 binary_image[MT9V03X_H][MT9V03X_W], 64);
AT_DTCM_SECTION_ALIGN(uint8 inverse_image[MT9V03X_H][MT9V03X_W], 64);

//左右边线坐标
AT_DTCM_SECTION_ALIGN(int leftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(int rightline[LINENUM][2], 64);//稍大于MT9V03X_H，避免回弯采集丢失，不过这里采集开始点比较靠后，就不用太大了
//透视后左右边线坐标
AT_DTCM_SECTION_ALIGN(float ileftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float irightline[LINENUM][2], 64);
//滤波后左右边线坐标
AT_DTCM_SECTION_ALIGN(float fleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float frightline[LINENUM][2], 64);
//等距采样后左右边线坐标
AT_DTCM_SECTION_ALIGN(float sleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float srightline[LINENUM][2], 64);
//中线坐标
AT_DTCM_SECTION_ALIGN(float midlineL[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float midlineR[LINENUM][2], 64);
// 左右边线局部角度变化率
AT_DTCM_SECTION_ALIGN(float leftangle[LINENUM], 64);
AT_DTCM_SECTION_ALIGN(float rightangle[LINENUM], 64);
// 左右边线非极大值抑制后
AT_DTCM_SECTION_ALIGN(float fleftangle[LINENUM], 64);
AT_DTCM_SECTION_ALIGN(float frightangle[LINENUM], 64);


/* far line */
//左右边线坐标
AT_DTCM_SECTION_ALIGN(int Fleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(int Frightline[LINENUM][2], 64);//稍大于MT9V03X_H，避免回弯采集丢失，不过这里采集开始点比较靠后，就不用太大了
//透视后左右边线坐标
AT_DTCM_SECTION_ALIGN(float Fileftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float Firightline[LINENUM][2], 64);
//滤波后左右边线坐标
AT_DTCM_SECTION_ALIGN(float Ffleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float Ffrightline[LINENUM][2], 64);
//等距采样后左右边线坐标
AT_DTCM_SECTION_ALIGN(float Fsleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float Fsrightline[LINENUM][2], 64);
//中线坐标
AT_DTCM_SECTION_ALIGN(float FmidlineL[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float FmidlineR[LINENUM][2], 64);
// 左右边线局部角度变化率
AT_DTCM_SECTION_ALIGN(float Fleftangle[LINENUM], 64);
AT_DTCM_SECTION_ALIGN(float Frightangle[LINENUM], 64);
// 左右边线非极大值抑制后
AT_DTCM_SECTION_ALIGN(float Ffleftangle[LINENUM], 64);
AT_DTCM_SECTION_ALIGN(float Ffrightangle[LINENUM], 64);


//十字补线后左右边线坐标
AT_DTCM_SECTION_ALIGN(float pleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float prightline[LINENUM][2], 64);

//补线后等距采样左右边线坐标
AT_DTCM_SECTION_ALIGN(float spleftline[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float sprightline[LINENUM][2], 64);

//中线坐标
AT_DTCM_SECTION_ALIGN(float pmidlineL[LINENUM][2], 64);
AT_DTCM_SECTION_ALIGN(float pmidlineR[LINENUM][2], 64);



float(*midline)[2];
int  midline_num;
// 归一化后中线
AT_DTCM_SECTION_ALIGN(float Nmidline[LINENUM][2], 64);
int  Nmidline_num;


