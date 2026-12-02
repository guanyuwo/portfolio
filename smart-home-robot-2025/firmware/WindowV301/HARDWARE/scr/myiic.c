#include "stm32f10x.h"  								//包含需要的头文件
#include "myiic.h"
#include "delay.h"

void IIC1_Init ( void ) {
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd ( RCC_APB2Periph_GPIOB, ENABLE );
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init ( GPIOB, &GPIO_InitStructure );
    IIC_SCL = 1;
    IIC_SDA = 1;
}

void IIC1_Start ( void ) {
    SDA_OUT();
    IIC_SDA = 1;
    IIC_SCL = 1;
    Delay_Us ( 4 );
    IIC_SDA = 0;
    Delay_Us ( 4 );
    IIC_SCL = 0;
}

void IIC1_Stop ( void ) {
    SDA_OUT();
    IIC_SCL = 0;
    IIC_SDA = 0;
    Delay_Us ( 4 );
    IIC_SCL = 1;
    IIC_SDA = 1;
    Delay_Us ( 4 );
}

u8 IIC1_Wait_Ack ( void ) {
    u8 ucErrTime = 0;
    SDA_IN();
    IIC_SDA = 1;
    Delay_Us ( 1 );
    IIC_SCL = 1;
    Delay_Us ( 1 );

    while ( READ_SDA ) {
        ucErrTime++;

        if ( ucErrTime > 250 ) {
            IIC1_Stop();
            return 1;
        }
    }

    IIC_SCL = 0;
    return 0;
}

void IIC1_Ack ( void ) {
    IIC_SCL = 0;
    SDA_OUT();
    IIC_SDA = 0;
    Delay_Us ( 2 );
    IIC_SCL = 1;
    Delay_Us ( 2 );
    IIC_SCL = 0;
}

void IIC1_NAck ( void ) {
    IIC_SCL = 0;
    SDA_OUT();
    IIC_SDA = 1;
    Delay_Us ( 2 );
    IIC_SCL = 1;
    Delay_Us ( 2 );
    IIC_SCL = 0;
}

void IIC1_Send_Byte ( u8 txd ) {
    u8 t;
    SDA_OUT();
    IIC_SCL = 0;

    for ( t = 0; t < 8; t++ ) {
        IIC_SDA = ( txd & 0x80 ) >> 7;
        txd <<= 1;
        Delay_Us ( 2 );
        IIC_SCL = 1;
        Delay_Us ( 2 );
        IIC_SCL = 0;
        Delay_Us ( 2 );
    }
}

u8 IIC1_Read_Byte ( unsigned char ack ) {
    unsigned char i, receive = 0;
    SDA_IN();

    for ( i = 0; i < 8; i++ ) {
        IIC_SCL = 0;
        Delay_Us ( 2 );
        IIC_SCL = 1;
        receive <<= 1;

        if ( READ_SDA ) {
            receive++;
        }

        Delay_Us ( 1 );
    }

    return receive;
}
