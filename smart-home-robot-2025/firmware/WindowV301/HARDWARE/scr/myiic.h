#ifndef __MYIIC_H
#define __MYIIC_H

#include "sys.h"

#define SDA_IN()  {GPIOB->CRL &= 0X0FFFFFFF; GPIOB->CRL |= (uint32_t)8 << (4*7);}
#define SDA_OUT() {GPIOB->CRL &= 0X0FFFFFFF; GPIOB->CRL |= (uint32_t)3 << (4*7);}

#define IIC_SCL  PBout(6)
#define IIC_SDA  PBout(7)
#define READ_SDA PBin(7)

void IIC1_Init ( void );
void IIC1_Start ( void );
void IIC1_Stop ( void );
void IIC1_Send_Byte ( u8 txd );
u8 IIC1_Read_Byte ( unsigned char ack );
u8 IIC1_Wait_Ack ( void );
void IIC1_Ack ( void );
void IIC1_NAck ( void );
void IIC1_Write_One_Byte ( u8 daddr, u8 addr, u8 data );
u8 IIC1_Read_One_Byte ( u8 daddr, u8 addr );


#endif
