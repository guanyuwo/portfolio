/*-------------------------------------------------*/
/*                                                 */
/*              实现DHT11功能的头文件              */
/*                                                 */
/*-------------------------------------------------*/

#ifndef __DHT11_H
#define __DHT11_H

#include "sys.h"
#include "stdlib.h"	 
#include "delay.h"

//-----------------DHT11端口定义----------------  	
#define DHT11_CLK     	RCC_APB2Periph_GPIOA
#define DHT11_PORT 		GPIOA
#define DHT11_DAT 		GPIO_Pin_7	 

#define DHT11_DATA_SET()	GPIO_SetBits(DHT11_PORT,DHT11_DAT)		//置高
#define DHT11_DATA_RESET()	GPIO_ResetBits(DHT11_PORT,DHT11_DAT)	//置低
					
//读取引脚的电平
#define  DHT11_DATA_IN()	 GPIO_ReadInputDataBit(DHT11_PORT,DHT11_DAT)

void DHT11_Init(void);
static void DHT11_Mode_IPU(void);
static void DHT11_Mode_Out_PP(void);
static u8 Read_Byte(void);
u8 Read_DHT11(int16_t *temp, uint8_t *humi);


#endif
















