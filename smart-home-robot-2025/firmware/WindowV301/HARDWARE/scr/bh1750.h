#ifndef __BH1750_H
#define __BH1750_H

#include "stm32f10x.h"


#define uchar unsigned char
#define uint unsigned int

typedef unsigned short WORD;

#define SlaveAddress 0x46

void BH1750_Start ( void );
void BH1750_Stop ( void );
void BH1750_SendACK ( uint8_t ack );
uint8_t BH1750_RecvACK ( void );
void BH1750_Senduint8_t ( uint8_t dat );
uint8_t BH1750_Recvuint8_t ( void );
void Single_Write_BH1750 ( uchar REG_Address );
void Init_BH1750 ( void );
void Multiple_read_BH1750 ( void );

#endif
