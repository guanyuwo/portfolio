#ifndef _UI_H_
#define _UI_H_

#include "zf_common_headfile.h"





#define UP  1
#define DOWN  2
#define ENTER  4
#define ESC  8
#define LEFT  16
#define RIGHT  32


typedef struct circle_buf
{
    uint32_t r;
    uint32_t w;
    uint32_t len;
    uint8_t *buf;
}circle_buf,*p_circle_buf; 

void circle_buf_init(p_circle_buf pCircleBuf,uint32_t len,uint8_t *buf);

int circle_buf_read(p_circle_buf pCircleBuf,uint8_t *pVal);

int circle_buf_write(p_circle_buf pCircleBuf,uint8_t val);

#define KEY_TYPE                    {1, 2, 3, 4}


#define SWITCH1             (C27)
#define SWITCH2             (C26)

#define ENCODERA                 (C2)
#define ENCODERB                 (C24)

#define FLASH_SECTION_INDEX       (127)                                         // 存储数据用的扇区 倒数第一个扇区
#define FLASH_PAGE_INDEX          (FLASH_PAGE_3)                                // 存储数据用的页码 倒数第一个页码



/*------------------------------------------------------*/
/* 					  外部变量声明 						*/
/*======================================================*/


extern uint64_t key_tick;

extern uint8 KeyEnterFlag;
extern uint8 KeyEnterFlag1;
extern uint8 KeyEscFlag;
extern uint8 KeyEscFlag1;
extern uint8 KeyUpFlag;
extern uint8 KeyDownFlag;
extern uint8 KeyAddFlag;
extern uint8 KeyMinusFlag;

extern struct soft_timer keyup_timer;  
extern struct soft_timer keydown_timer;
extern struct soft_timer keyenter_timer;
extern struct soft_timer keyesc_timer;

/// 功能开关 //
extern uint8 BinaryImageFlag;
extern uint8 GreyImageFlag;
extern uint8 MenuFlag;
extern uint8 StartCarFlag;
// 执行函数 //
void Save_Data(void);


void menu_init(void);

void LCD_Init(void);
void keyencoder_init(void);

void check_timer(struct soft_timer *timer);
void keyup_timeout_fuc(void *arg);
void keydown_timeout_fuc(void *arg);
void keyenter_timeout_fuc(void *arg);
void keyesc_timeout_fuc(void *arg);

void EncoderA_Handler(void);
void key1_exti_handler(void);
void key2_exit_handler(void);
void key3_exit_handler(void);
void key4_exit_handler(void);

void Menu_Guide(void);
void Menu_Display(void);
void Menu_Process(void);



#endif



