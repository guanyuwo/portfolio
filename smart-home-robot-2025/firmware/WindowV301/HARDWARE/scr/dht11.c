/*-------------------------------------------------*/
/*                                                 */
/*              实现DHT11功能的源文件              */
/*                                                 */
/*-------------------------------------------------*/

#include "stm32f10x.h"  //包含需要的头文件
#include "dht11.h"      //包含需要的头文件
#include "delay.h" 	    //包含需要的头文件


 /**************************************************************************************
 * 描  述 : 初始化DHT11信号引脚为输出
 * 入  参 : 无
 * 返回值 : 无
 **************************************************************************************/
void DHT11_Init(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(DHT11_CLK, ENABLE); 

	GPIO_InitStructure.GPIO_Pin = DHT11_DAT;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);		  

	GPIO_SetBits(DHT11_PORT, DHT11_DAT);	 
}

 /**************************************************************************************
 * 描  述 : 初始化DHT11信号引脚为上拉输入模式
 * 入  参 : 无
 * 返回值 : 无
 **************************************************************************************/
static void DHT11_Mode_IPU(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	GPIO_InitStructure.GPIO_Pin = DHT11_DAT;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU ;    //上拉输入
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);	 
}

 /**************************************************************************************
 * 描  述 : 使DHT11-DATA引脚变为推挽输出模式
 * 入  参 : 无
 * 返回值 : 无
 **************************************************************************************/
static void DHT11_Mode_Out_PP(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	GPIO_InitStructure.GPIO_Pin = DHT11_DAT;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;    //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);	 	 
}

 /**************************************************************************************
 * 描  述 : 从DHT11读取一个字节，MSB先行
 * 入  参 : 无
 * 返回值 : u8
 **************************************************************************************/
static u8 Read_Byte(void) 
{
	u8 i, temp=0;

	for(i=0;i<8;i++)    
	{	   
		while(DHT11_DATA_IN()==Bit_RESET);  //每bit以50us低电平标置开始，轮询直到从机发出 的50us 低电平 结束

		/*DHT11 以26~28us的高电平表示“0”，以70us高电平表示“1”  */
		Delay_Us(40); //延时40us,这个延时需要大于数据0持续的时间即可	   	  

		if(DHT11_DATA_IN()==Bit_SET)  //  40us后仍为高电平表示数据“1”
		{
			while(DHT11_DATA_IN()==Bit_SET);  //等待数据1的高电平结束
			temp|=(u8)(0x01<<(7-i));  //把第7-i位置1，MSB先行 
		}
		else	 // 40us后为低电平表示数据“0”
		{			   
			temp&=(u8)~(0x01<<(7-i)); //把第7-i位置0，MSB先行
		}
	}
	return temp;
}

 /**************************************************************************************
 * 描  述 : 一次完整的数据传输为40bit，高位先出
 * 入  参 : 8bit 湿度整数 + 8bit 湿度小数 + 8bit 温度整数 + 8bit 温度小数 + 8bit 校验和 
 * 返回值 : u8
 **************************************************************************************/
u8 Read_DHT11(int16_t *temp, uint8_t *humi)//返回温度放大10倍，湿度只有整数部分
{  	
	int8_t Buf[5];
	uint8_t i;
	
	DHT11_Mode_Out_PP();   			//输出模式
	
	DHT11_DATA_RESET();   			//主机拉低
	Delay_Ms(18);     				//延时18ms

	DHT11_DATA_SET();   			//总线拉高 主机延时30us
	Delay_Us(30);   				//延时30us

	DHT11_Mode_IPU();   			//主机设为输入 判断从机响应信号
   
	if(DHT11_DATA_IN()==Bit_RESET){ //判断从机是否有低电平响应信号 如不响应则跳出，响应则向下运行   
		while(DHT11_DATA_IN()==Bit_RESET);  //轮询直到从机发出 的80us 低电平 响应信号结束
		while(DHT11_DATA_IN()==Bit_SET);    //轮询直到从机发出的 80us 高电平 标置信号结束

		for (i = 0; i < 5; i++){	//接收数据
			Buf[i] = Read_Byte();;
		}
		*temp = (int16_t)Buf[2] * 10 + Buf[3];
		*humi = (uint8_t)Buf[0];

		DHT11_Mode_Out_PP();   		//读取结束，引脚改为输出模式
		DHT11_DATA_SET();   		//主机拉高

		
		if(Buf[4] == Buf[0] + Buf[1] + Buf[2] + Buf[3])//检查读取的数据是否正确
			return SUCCESS;
		else 
			return ERROR;
	}
	else{		
		return ERROR;
	}   
}

