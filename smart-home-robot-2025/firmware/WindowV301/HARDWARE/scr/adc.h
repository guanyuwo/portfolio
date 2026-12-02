#ifndef __ADC_H
#define __ADC_H
#include "sys.h"

#define AD_CHAN_MAX 	4								//AD通道个数，n个
#define AD_NUM_MAX		20								//采集的次数

extern __IO uint16_t ADC_ValTab[AD_NUM_MAX][AD_CHAN_MAX];//每个通道20个数据，n个通道，

void ADC_Setup (void);

#endif
