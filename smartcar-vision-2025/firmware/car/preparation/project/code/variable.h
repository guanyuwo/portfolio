#ifndef _VARIABLE_H_
#define _VARIABLE_H_
/* 头文件声明 */
#include "zf_common_headfile.h"
/* 常量声明 */

#define UART_INDEX              (UART_4   )                           
#define UART_BAUDRATE           (115200)                           // 默认 115200
#define UART_TX_PIN             (UART4_TX_C16  )                           // 默认 UART1_TX_A9
#define UART_RX_PIN             (UART4_RX_C17  )                           // 默认 UART1_RX_A10

#define UART_PRIORITY           (LPUART4_IRQn)                                  // 对应串口中断的中断编号 在 MIMXRT1064.h 头文件中查看 IRQn_Type 枚举体
#define OPENART_PRIORITY		(LPUART1_IRQn)

#define LINENUM 255 // 边线点的最大数量
#define STOPLINE 12 // 爬线的最远行
#define pixel_per_cm 0.66 // 对应到实际赛道上每厘米的像素点数
#define resample_distance 1.6 // 等距采样的距离，单位cm
#define ROADWIDTH 45   // 赛道宽度，单位cm
#define WINDOWSIZE 5

#define OFFSET 1
#define STOPROW 0
#define ips200_displayboundaryimage(x,y,pImage,leftline,rightline,midline,leftline_num,rightline_num,midline_num)   ips200_show_boundary_image((x), (y), (pImage), 188, 120, (leftline), (rightline), (midline),(leftline_num),(rightline_num),(midline_num),0);
#define nomral_speed  270
#define AIMDIS 35
#define AIMDIS1 50
/*---变量声明---*/
/*图像数据*/
extern uint8 binary_image[MT9V03X_H][MT9V03X_W]; //二值化图像数据
extern uint8 inverse_image[MT9V03X_H][MT9V03X_W]; //透视变换图像数据

/*起始点*/

extern uint8 L_Is_Found;
extern uint8 R_Is_Found;

extern uint8 FarL_Is_Found;
extern uint8 FarR_Is_Found;

extern int cross_cornerL_x;
extern int cross_cornerR_x;

/*最长白列*/
extern int longest_col;
extern int remote_distance[MT9V03X_W];
extern int longest_col1;
extern int remote_distance1[MT9V03X_W];

/*找边线提取起始点*/

/*角点提取*/
extern bool Lleft_found;
extern bool Lright_found;
extern int Lleft_point;
extern int Lright_point;

extern bool Lleftout_found;
extern bool Lrightout_found;

extern bool FLleftout_found;
extern bool FLrightout_found;

extern int Lleftout_point;
extern int Lrightout_point;

extern int FLleftout_point;
extern int FLrightout_point;

extern bool FLleft_found;
extern bool FLright_found;
extern int FLleft_point;
extern int FLright_point;

extern int far_x11;
extern int far_x22;
extern int far_y11;
extern int far_y22;

/*元素判断*/
enum track_type_e
{
    TRACK_LEFT,
    TRACK_RIGHT,
};
enum cross_type_e 
{
    CROSS_NONE = 0,     // 非十字模式
    CROSS_BEGIN,        // 找到左右两个L角点
    CROSS_IN,           // 两个L角点很近，即进入十字内部(此时切换远线控制)
    CROSS_BEGIN_ONE_LEFT,
    CROSS_BEGIN_ONE_RIGHT, // 只找到一个L角点，另一侧没有边线
};

enum box_type_e
{
	BOX_NONE = 0,
	BOX_FIND,
	BOX_MOVE,
	BOX_PUSH,
	BOX_FINDWAY1,
	BOX_FINDWAY2

};

enum circle_type_e 
{
    CIRCLE_NONE = 0,                            // 非圆环模式
    CIRCLE_LEFT_BEGIN, CIRCLE_RIGHT_BEGIN,      // 圆环开始，识别到单侧L角点另一侧长直道。
    CIRCLE_LEFT_IN, CIRCLE_RIGHT_IN,            // 圆环进入，即走到一侧直道，一侧圆环的位置。
    CIRCLE_LEFT_RUNNING, CIRCLE_RIGHT_RUNNING,  // 圆环内部。
    CIRCLE_LEFT_OUT, CIRCLE_RIGHT_OUT,          // 准备出圆环，即识别到出环处的L角点。
    CIRCLE_LEFT_END, CIRCLE_RIGHT_END,          // 圆环结束，即再次走到单侧直道的位置。
    CIRCLE_NUM,                                 
}; // 圆环类型

extern enum track_type_e track_type;
extern enum cross_type_e cross_type;
extern enum box_type_e box_type;
extern enum circle_type_e circle_type;

extern bool is_leftstraight;
extern bool is_rightstraight;
extern bool is_leftturn;
extern bool is_rightturn;

/*迷宫法*/
extern const int dir_front[4][2];
extern const int dir_frontleft[4][2];
extern const int dir_frontright[4][2];

/*纯跟踪*/
extern int aim_idx;
extern float aim_distance; 
extern float R;
extern float wc;

/*推箱子*/
extern bool stop_flag;
extern bool pos_correct_flag;
extern bool classifyopen_flag; //分类打开标志
extern bool classifyfinish_flag;
extern bool keep_cnt_flag;
extern bool push_dis_flag;
extern bool isout_allow_flag; 
extern bool push_cnt_flag;
extern float push_dis;



extern int show_classify_flag;
extern int classify_flag;
extern int classify_finish_flag;
extern int uart_flag;
extern uint16_t box_x; //箱子x坐标
extern uint16_t box_y; //箱子y坐标
extern uint16_t box_w; //图像数量
extern float box_sqrtw;
extern bool int_findway_disflag;
extern float curyaw;
extern int isout;
extern int box_cnt;
extern int push_cnt;
extern int box_move_flag;
extern int box_push_flag;
extern int keep_cnt;
extern uint8 uart_get_data[64];                                                    // 串口接收数据缓冲区
extern uint8 fifo_get_data[64];                                                    // fifo 输出读出缓冲区
extern uint8 get_data;                                                             // 接收数据变量
extern uint32 fifo_data_count;                                                     // fifo 数据个数
extern fifo_struct uart_data_fifo;

extern fifo_struct classify_data_fifo;
extern uint8 classify_data[64]; // 分类数据缓冲区

extern int8 chinese_index[];
extern int8 chinese_num[];
#define classifynum_max 40
extern int8 classify_index;
extern uint8_t show_classify_page;

extern uint32_t lenth;
extern uint8_t classify_store[classifynum_max];
/*其他*/
extern int is_start_track; //采集到图像后开始巡线
extern int not_have_line; //十字点未找到计数
extern bool int_cross_disflag; //十字积分距离标志
extern float cross_distance;//十字积分距离
extern bool int_circle_disflag;//环岛积分距离标志
extern float circle_distance;//环岛积分距离
extern bool int_box_disflag;//环岛积分距离标志
extern float box_distance;//环岛积分距离
extern int none_left_line; 
extern int none_right_line;
extern int have_left_line;
extern int have_right_line;
extern float circle_yaw;
extern bool out_flag;
extern float out_distance;
extern int circle_in_flag;
extern float circle_in_distance;
extern int car_stop;
extern bool int_box2_flag;
extern int beep_cnt;
/*---边线提取---*/
/*--近线--*/
//左右边线坐标
extern int leftline[LINENUM][2];
extern int rightline[LINENUM][2];
extern int leftline_num;
extern int rightline_num;

//透视变换后左右边线坐标
extern float ileftline[LINENUM][2];
extern float irightline[LINENUM][2];
extern int ileftline_num;
extern int irightline_num;

//滤波后左右边线坐标
extern float fleftline[LINENUM][2];
extern float frightline[LINENUM][2];
extern int fleftline_num;
extern int frightline_num;

//等距采样后左右边线坐标
extern float sleftline[LINENUM][2];
extern float srightline[LINENUM][2];
extern int sleftline_num;
extern int srightline_num;

//坐标平移后左右边线转中线坐标
extern float midlineL[LINENUM][2];
extern float midlineR[LINENUM][2];
extern int midlineL_num;
extern int midlineR_num;

//左右边线局部角度变化率
extern float leftangle[LINENUM];
extern float rightangle[LINENUM];
extern int leftangle_num;
extern int rightangle_num;

//左右边线非极大值抑制后
extern float fleftangle[LINENUM];
extern float frightangle[LINENUM];

/*--远线--*/
//左右边线坐标
extern int Fleftline[LINENUM][2];
extern int Frightline[LINENUM][2];
extern int Fleftline_num;
extern int Frightline_num;

//透视变换后左右边线坐标
extern float Fileftline[LINENUM][2];
extern float Firightline[LINENUM][2];
extern int Fileftline_num;
extern int Firightline_num;

//滤波后左右边线坐标
extern float Ffleftline[LINENUM][2];
extern float Ffrightline[LINENUM][2];
extern int Ffleftline_num;
extern int Ffrightline_num;

//等距采样后左右边线坐标
extern float Fsleftline[LINENUM][2];
extern float Fsrightline[LINENUM][2];
extern int Fsleftline_num;
extern int Fsrightline_num;

//坐标平移后左右边线转中线坐标
extern float FmidlineL[LINENUM][2];
extern float FmidlineR[LINENUM][2];
extern int FmidlineL_num;
extern int FmidlineR_num;

//左右边线局部角度变化率
extern float Fleftangle[LINENUM];
extern float Frightangle[LINENUM];
extern int Fleftangle_num;
extern int Frightangle_num;

//左右边线非极大值抑制后
extern float Ffleftangle[LINENUM];
extern float Ffrightangle[LINENUM];

//十字补线后左右边线坐标
extern float pleftline[LINENUM][2];
extern float prightline[LINENUM][2];
extern int pleftline_num;
extern int prightline_num;

//补线等距采样
extern float spleftline[LINENUM][2];
extern float sprightline[LINENUM][2];
extern int spleftline_num;
extern int sprightline_num;

//补线中线
extern float pmidlineL[LINENUM][2];
extern float pmidlineR[LINENUM][2];
extern int pmidlineL_num;
extern int pmidlineR_num;
//中线
extern float (*midline)[2];
extern int  midline_num;

//归一化后中线
extern float Nmidline[LINENUM][2];
extern int  Nmidline_num;


#endif