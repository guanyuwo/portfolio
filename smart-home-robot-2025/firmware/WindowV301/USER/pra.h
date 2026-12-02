#ifndef __PRA_H
#define __PRA_H


#include "stm32f10x.h"  								//包含需要的头文件



typedef struct                   						//设置参数信息
{
	uint16_t store;                   					//数据有效标志位，0x55AA说明写入数据了
	uint16_t Set_Temp;               					//设置的温度阈值
	uint16_t Set_Smoke;               					//设置的烟雾阈值
	uint16_t Set_Light;              					//设置的光照阈值
	uint8_t Control_Mode;                				//控制模式，true为自动,false为手动
}Sys_Config;


#endif
