#ifndef __MAIN_H
#define __MAIN_H


#include "stm32f10x.h"  								//包含需要的头文件
#include "delay.h"
#include "usart1.h"
#include "usart2.h"
#include "timer1.h"
#include "timer2.h"
#include "timer3.h"
#include "timer4.h"
#include "dht11.h"
#include "oled.h" 
#include <stdio.h>
#include "bh1750.h"
#include "adc.h"
#include "flash.h"
#include "math.h"
#include "gizwits_product.h" 
#include "pra.h"


#ifndef true
	#define true    1
#endif

#ifndef false
	#define false 	0
#endif  

#ifndef ON
	#define ON      1
#endif

#ifndef OFF
	#define OFF 	0
#endif 


#define TIMER_100MS   	(25)							//100MS
#define TIMER_1S    	(250)							//1S
#define RESET_IO(x)    GPIO_WriteBit(GPIOA, GPIO_Pin_4, (BitAction)x)  //PA4控制WiFi的复位

#define CAL_PPM  10                                     //mq校准环境中PPM值
#define RL	     10                                     //RL阻值
#define R0	     26                                     //R0阻值


//*********************************************变量定义***************************************************
uint32_t T2_Count0 = 6 * TIMER_1S;						//用于定时读取传感器时间
uint32_t T2_Count1 = 0;									//用于
uint32_t T2_Count2 = 0;									//用于报警声音控制
uint32_t T2_Count3 = 0;									//用于
uint32_t T2_Count4 = 0;									//用于按键定时扫描
uint32_t T2_Count5 = 0;									//用于定时切换显示

int16_t  rtemp = 0;                                    	//dht11变量,温度放大10倍，湿度只有整数
uint8_t  rhumi = 0;
uint16_t Smoke_AD = 0;              					//烟雾AD值
uint16_t Smoke_Val = 0;             					//烟雾值ppm
uint8_t  Light_Read_State = 0;							//定时读取光照传感器数据标志位，1发送起始数据，2发送读命令
float Light_Val = 0; 									//光照值lux
uint16_t Light_Dat = 0; 								//从传感器中读取的数据

uint8_t Window_State = false;         					//窗户状态，true为打开,false为关闭
uint8_t Led_State = false;             				    //照明状态，true为打开,false为关闭
uint8_t	Beep_State = false;            					//蜂鸣器状态，true为打开,false为
uint8_t Alarm_State = false;           					//报警状态，true为报警,false为正常
uint8_t Rain_State = false;            					//下雨状态，true为下雨,false为无雨
uint16_t Rain_AD = 0;               					//雨滴AD值

const int STEPS_PER_ROTOR_REV = 32; 					//电机内部输出轴旋转一周步数
const int GEAR_REDUCTION = 64;      					//减速比
const float STEPS_PER_OUT_REV = STEPS_PER_ROTOR_REV * GEAR_REDUCTION;//电机外部输出轴旋转一周步数 （2048）
uint8_t Step_Count = 0;             					//换步计数
int32_t Step_Num = 0;               					//要走的步数

#define  KEY_MODE		0xF7							//模式
#define  KEY_UP			0xFD							//上翻
#define  KEY_DOWN		0xFB							//下翻
#define  KEY_SET		0xFE							//设置

uint16_t Key_Down_Time = 0;								//按键次数
uint8_t  Key_Buff[2] = {0xFF, 0xFF};					//按键扫描缓冲区
uint8_t	 Key_Scan_Flag = false;							//按键扫描标志位，为true表示在进行按键扫描处理
uint8_t  Sys_State = 0;                  				//系统状态
//0为空闲状态，1为温度阈值设置状态，2为烟雾设置状态，3为光照阈值设置状态，
uint16_t Set_Val[3];									//设置数据

Sys_Config Set_Pra;

uint8_t hz[8];											//显示汉字的字号存放数组
uint8_t Read_Flag = false;								//定时读取传感器数据标志位
uint8_t Turn_Flag = false;								//定时切换显示

extern dataPoint_t currentDataPoint;
uint16_t Set_State = 0;									//云平台设置数据标志位，每个bit对应一个设置数据
uint8_t Wifi_State = 0;									//WIFI连接状态，2为连接上路由器，4为连接上服务器，6为配网状态
uint8_t Dis_Count = 0;                  				//显示界面计数
	
	
//*********************************************函数声明***************************************************
void GPIO_Setup(void);
void Led_On(void);
void Led_Off (void);
void Beep_On (void);
void Beep_Off (void);
void Window_On (void);
void Window_Off (void);
void Stepper_Step (uint8_t type);
void Forward(void);
void Reversal(void) ;
void Stop(void);
void Stepper_Deal (void);
void Control_Deal(void);
void Dis_Deal(void);
uint16_t Temp_Ver_Cal (uint8_t chan);
void AD_Deal (void);
void DataSet_Deal (uint8_t bit);
void RecvData_Deal (void);	
void Pra_Read(void);                             		//读取数据
void Pra_Write(void);                            		//保存数据
void Key_Deal (uint8_t Key_Num);


#endif
