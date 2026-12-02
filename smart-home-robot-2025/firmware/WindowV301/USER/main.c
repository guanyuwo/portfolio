
#include "main.h"                                       //包含需要的头文件

#define  VERSION   "V301"


extern uint8_t buf[];

void GPIO_Setup(void)                                   //IO口初始化
{
	GPIO_InitTypeDef GPIO_InitStructure;                //定义一个设置GPIO的变量
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE); 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);//使能GPIOA端口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);//使能GPIOB端口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);//使能GPIOB端口时钟
	
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);//使用SWD模式，其他引脚做IO口

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   	//输入上拉方式
	GPIO_Init(GPIOA, &GPIO_InitStructure);            	//设置
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   	//输入上拉方式
	GPIO_Init(GPIOB, &GPIO_InitStructure);            	//设置
    
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   //IO速率50Mhz
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   	//推挽输出方式
	GPIO_Init(GPIOA, &GPIO_InitStructure);            	//设置
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   //IO速率50Mhz
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   	//推挽输出方式
	GPIO_Init(GPIOB, &GPIO_InitStructure);            	//设置
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   //IO速率50Mhz
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   	//推挽输出方式
	GPIO_Init(GPIOC, &GPIO_InitStructure);            	//设置

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6; // PB1
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; // ????(??????)
GPIO_Init(GPIOA, &GPIO_InitStructure);




    Led_Off();
	Beep_Off();
	Stop();                                       		//停止
}


void Led_On(void)                               		//照明打开
{
	GPIO_SetBits(GPIOB, GPIO_Pin_1);					//高电平打开，低电平关闭
	Led_State = true;
	u1_printf("Led on!\n");
}


void Led_Off (void)										//照明关闭
{
	GPIO_ResetBits(GPIOB, GPIO_Pin_1);
	Led_State = false;
	u1_printf("Led off!\n");
}


void Beep_On (void)										//蜂鸣器叫
{
	GPIO_SetBits(GPIOB, GPIO_Pin_0);					//高电平停，低电平叫
	Beep_State = true;
	u1_printf("Beep on!\n");
}


void Beep_Off (void)									//蜂鸣器停
{
	GPIO_ResetBits(GPIOB, GPIO_Pin_0);
	Beep_State = false;
	u1_printf("Beep off!\n");
}


void Window_On (void)                          			//窗户打开
{
	Step_Num = 2048;                            		//要走的步数
	Window_State = true;
	u1_printf("Window on!");
}


void Window_Off (void)                         			//窗户关闭
{
	Step_Num = -2048;                            		//要走的步数
	Window_State = false;
	u1_printf("Window off!");
}


void Stepper_Step (uint8_t type)                  		//0，全低，1AB高，2BC高，3CD高，4DA高
{
  switch(type){
    case 0:
      GPIO_ResetBits(GPIOB, GPIO_Pin_5);
      GPIO_ResetBits(GPIOB, GPIO_Pin_4);
      GPIO_ResetBits(GPIOB, GPIO_Pin_3);
      GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      break;
    case 1:                                     		//28BYJ48
      GPIO_SetBits(GPIOB, GPIO_Pin_5);
      GPIO_SetBits(GPIOB, GPIO_Pin_4);
      GPIO_ResetBits(GPIOB, GPIO_Pin_3);
      GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      break;
    case 2:
      GPIO_ResetBits(GPIOB, GPIO_Pin_5);
      GPIO_SetBits(GPIOB, GPIO_Pin_4);
      GPIO_SetBits(GPIOB, GPIO_Pin_3);
      GPIO_ResetBits(GPIOA, GPIO_Pin_15);
      break;
    case 3:
      GPIO_ResetBits(GPIOB, GPIO_Pin_5);
      GPIO_ResetBits(GPIOB, GPIO_Pin_4);
      GPIO_SetBits(GPIOB, GPIO_Pin_3);
      GPIO_SetBits(GPIOA, GPIO_Pin_15);
      break;
    case 4:
      GPIO_SetBits(GPIOB, GPIO_Pin_5);
      GPIO_ResetBits(GPIOB, GPIO_Pin_4);
      GPIO_ResetBits(GPIOB, GPIO_Pin_3);
      GPIO_SetBits(GPIOA, GPIO_Pin_15);
      break;
  }
}


void Forward(void)                              		//正转
{
	Step_Count ++;
	if (Step_Count >= 5){
		Step_Count = 1;
	}
	Stepper_Step (Step_Count);
}


void Reversal(void)                             		//反转
{
	Step_Count --;
	if (Step_Count == 0){
		Step_Count = 4;
	}
	Stepper_Step (Step_Count);
}


void Stop(void)                                 		//停止
{
	Stepper_Step (0);
}


void Stepper_Deal (void)                                //步进电机动作处理
{
	if (Step_Num > 0){                            		//正转
		Step_Num --;
		Forward();
	}
	else if (Step_Num < 0){                       		//反转
		Step_Num ++;
		Reversal();
	}
	else if (Step_Num == 0){                      		//停止
		Stop();
	}
}


void Control_Deal(void)                         		//控制处理
{
	uint8_t num = 0;									//1表示窗户打开，0表示窗户关闭
	
	if (Set_Pra.Control_Mode == false){           		//手动控制的话，退出不处理
		Alarm_State = false;
		return;
	}

	if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == Bit_RESET) { // ??????
        if (Window_State == true) { // ?????????
            Window_Off(); // ????
           // u1_printf("Object detected! Window closed.\n");
        }
    }
	
	
	if (rtemp > (Set_Pra.Set_Temp * 10)){			    //温度超标，打开窗户
		num = 1;
    }
	
	if (Smoke_Val > Set_Pra.Set_Smoke){					//烟雾超标，打开窗户
		num = 1;
		Alarm_State = true;
	}
	else{
		Alarm_State = false;
	}

	if (((uint16_t)(Light_Val) > Set_Pra.Set_Light)){   //光照足够，打开窗户
        num = 1;
    }

	if (Rain_AD < 2500){                          		//有雨，关闭窗户
		num = 0;
		Rain_State = true;
	}
	else{
		Rain_State = false;
	}

	if (Alarm_State == true){                    		//烟雾超标，一定要打开
		if (Window_State == false){                		//在关闭状态的话才打开
			Window_On();
		}
	}
	else if (num == 0){           						//没有烟雾的时候才能关闭窗户
		if (Window_State == true){                 		//在打开状态的话才关闭
			Window_Off();
		}
		
	}
	else if (num == 1){                    				//要打开
		if (Window_State == false){                		//在关闭状态的话才打开
			Window_On();
		}
	}
}


/*
   智能窗户系统
环境温度：32.3℃
温度阈值：35
环境湿度：45%

烟雾：123ppm 
烟雾阈值：500
光照：200Lux 
光照阈值：800

   智能窗户系统
自动/手动模式 
下雨/无雨
窗户打开/关闭
*/
void Dis_Deal(void)                             		//显示处理
{
	int temp1, humi1;
	temp1 = rtemp; 
	humi1 = rhumi; 

	if (Sys_State > 0){									//阈值设置的时候不处理
		return;
	}
	OLED_Clear();
	
	if (Dis_Count == 0){                          		//显示界面1
		hz[0] = 0;hz[1] = 1;hz[2] = 2;hz[3] = 3;hz[4] = 6;hz[5] = 7;//智能窗户系统
		OLED_ShowHzString(16,0,hz,6);
		
		hz[0] = 31;hz[1] = 32;hz[2] = 28;hz[3] = 29;	//环境温度
		OLED_ShowHzString(0,2,hz,4);
		OLED_ShowString(64,2,":",16);
		OLED_ShowNum(72,2,temp1/10,2,16);
		OLED_ShowString(88,2,".",16);
		OLED_ShowNum(96,2,temp1%10,1,16);
		hz[0] = 14;
		OLED_ShowHzString(104,2,hz,1);
		
		hz[0] = 28;hz[1] = 29;hz[2] = 17;hz[3] = 18;	//温度阈值
		OLED_ShowHzString(0,4,hz,4);
		OLED_ShowString(64,4,":",16);
		OLED_ShowNum(72,4,Set_Pra.Set_Temp,3,16);
		
		hz[0] = 31;hz[1] = 32;hz[2] = 30;hz[3] = 29;	//环境湿度
		OLED_ShowHzString(0,6,hz,4);
		OLED_ShowString(64,6,":",16);
		OLED_ShowNum(72,6,humi1,3,16);	
		OLED_ShowString(96,6,"%",16);
	}
	else if (Dis_Count == 1){                          	//显示界面2
		hz[0] = 37;hz[1] = 38;							//烟雾
		OLED_ShowHzString(0,0,hz,2);
		OLED_ShowString(32,0,":",16);
		OLED_ShowNum(40,0,Smoke_Val,4,16);
		OLED_ShowString(72,0,"ppm",16);
		
		hz[0] = 37;hz[1] = 38;hz[2] = 17;hz[3] = 18;	//烟雾阈值
		OLED_ShowHzString(0,2,hz,4);
		OLED_ShowString(64,2,":",16);
		OLED_ShowNum(72,2,Set_Pra.Set_Smoke,4,16);
		
		hz[0] = 34;hz[1] = 35;							//光照
		OLED_ShowHzString(0,4,hz,2);
		OLED_ShowString(32,4,":",16);
		OLED_ShowNum(40,4,(uint16_t)Light_Val,4,16);
		OLED_ShowString(72,4,"Lux",16);
		
		hz[0] = 34;hz[1] = 35;hz[2] = 17;hz[3] = 18;	//光照阈值
		OLED_ShowHzString(0,6,hz,4);
		OLED_ShowString(32,6,":",16);
		OLED_ShowNum(40,6,Set_Pra.Set_Light,4,16);
	}
	else{                                         		//显示界面3
		hz[0] = 0;hz[1] = 1;hz[2] = 2;hz[3] = 3;hz[4] = 6;hz[5] = 7;//智能窗户系统
		OLED_ShowHzString(16,0,hz,6);
		
		hz[1] = 20;hz[2] = 21;hz[3] = 22;
		if (Set_Pra.Control_Mode == true){				//自动模式
			hz[0] = 19;
		}
		else{											//手动模式
			hz[0] = 23;
		}
        OLED_ShowHzString(0,2,hz,4);
        
		if (Rain_State == true){						//有雨
			hz[0] = 16;hz[1] = 36;
		}
		else{											//无雨
			hz[0] = 33;hz[1] = 36;
		}
		OLED_ShowHzString(0,4,hz,2);

		hz[0] = 41;hz[1] = 42;							//窗户
		if (Window_State == true){						//打开
			hz[2] = 24;hz[3] = 25;
		}
		else{											//关闭
			hz[2] = 26;hz[3] = 27;
		}
        OLED_ShowHzString(0,6,hz,4);
	}
	
	if (Wifi_State == 6){								//配网
		hz[0] = 43;
		hz[1] = 44;
		OLED_ShowHzString(96,4,hz,2);
	}
	else if (Wifi_State == 2){							//路由
		hz[0] = 45;
		hz[1] = 46;
		OLED_ShowHzString(96,4,hz,2);
	}
	else if (Wifi_State == 4){							//服务
		hz[0] = 47;
		hz[1] = 48;
		OLED_ShowHzString(96,4,hz,2);
	}
}


/*********************************************************************************************************
* 函数名称：Temp_Ver_Cal
* 函数功能：实际去掉了最大的2个和最小的2个，然后求平均。队列中存储的是放大10倍的值，最后求平均后要做四舍五入处理。
* 入口参数：chan:		要处理的AD通道
* 出口参数：ret_num:	计算好的实际AD值
* 修改时间：2021-05-06
********************************************************************************************************/
uint16_t Temp_Ver_Cal (uint8_t chan)
{
	uint32_t temp3 = 0;
	uint16_t temp_buff[AD_NUM_MAX];
	uint16_t ret_num = 0, temp2 = 0;
	uint8_t sel_len = AD_NUM_MAX;
	uint8_t i = 0;

	for (i = 0; i < sel_len; i ++){						//数据复制到缓冲区
		temp_buff[i] = ADC_ValTab[i][chan];
	}
	
	for (i = 0; i < (sel_len - 1); i ++){				//取最大的到最右边
		if (temp_buff[i] > temp_buff[i + 1]){
			temp2 = temp_buff[i];
			temp_buff[i] = temp_buff[i + 1];
			temp_buff[i + 1] = temp2;
		}
	}

	for (i = 0; i < (sel_len - 2); i ++){				//取次最大的到最右边倒第2位
		if (temp_buff[i] > temp_buff[i + 1]){
			temp2 = temp_buff[i];
			temp_buff[i] = temp_buff[i + 1];
			temp_buff[i + 1] = temp2;
		}
	}

	for (i = 0; i < (sel_len - 3); i ++){				//取最小的到最右边的倒第3位
		if (temp_buff[i] < temp_buff[i + 1]){
			temp2 = temp_buff[i];
			temp_buff[i] = temp_buff[i + 1];
			temp_buff[i + 1] = temp2;
		}
	}
	
	for (i = 0; i < (sel_len - 4); i ++){				//取次最小的到最右边的倒第4位
		if (temp_buff[i] < temp_buff[i + 1]){
			temp2 = temp_buff[i];
			temp_buff[i] = temp_buff[i + 1];
			temp_buff[i + 1] = temp2;
		}
	}

	for (i = 0; i < (sel_len - 4); i ++){				//去2最大2最小求平均值
		temp3 += temp_buff[i];
	}
	temp3 = temp3 / (sel_len - 4);
	ret_num = temp3;

	return ret_num; 
}


/********************************************************************************************************
* 函数名称：AD_Deal
* 函数功能：AD采集到的值计算处理
* 入口参数：无
* 出口参数：无
* 修改时间：2021-05-06
********************************************************************************************************/
void AD_Deal (void)
{
	float Vol;
    float RS;
	
	Smoke_AD = Temp_Ver_Cal (0);           				//AD值，烟雾，去掉2最大2最小求平均值
	Vol = (float)Smoke_AD / 4096.0 * 3.3; 				//计算出电压值
    RS = (3.3f - Vol) / Vol * RL;
	Smoke_Val = 98.322f * pow(RS/R0, -1.458f);
	u1_printf("Smoke_AD: %d, Smoke_Val: %d\n", Smoke_AD, Smoke_Val);
	
	Rain_AD = Temp_Ver_Cal (1);             			//AD值，雨滴
	u1_printf("Rain_AD: %d\n", Rain_AD);
}

/********************************************************************************************************
* 函数名称：DataSet_Deal
* 函数功能：接收到的数据进行处理
* 入口参数：bit:		要处理的对应的位
* 出口参数：无
* 修改时间：2025-02-11
********************************************************************************************************/
void DataSet_Deal (uint8_t bit)
{
	uint8_t num;
	
	switch(bit){										//要处理的位
		case 0:											//模式设置
			u1_printf("Control_Mode1:%d\n", currentDataPoint.valueSet_Mode);
			Set_Pra.Control_Mode = currentDataPoint.valueSet_Mode;
			Pra_Write();                            	//保存数据
			Dis_Count = 2;
			Dis_Deal();                            		//显示处理
			Control_Deal();                             //控制处理
            break;
        case 1:											//窗户控制
			num = currentDataPoint.valueWindow;
			if (num == 1){                          	//打开
				if ((Window_State == false) && (Set_Pra.Control_Mode == false)){//手动控制
					Window_On();
				}
			}
			else{                                   	//关闭
				if ((Window_State == true) && (Set_Pra.Control_Mode == false)){//手动控制
					Window_Off();
				}
			}
			Dis_Count = 2;
			Dis_Deal();                             	//显示处理
            break;
		case 2:											//温度阈值设置
            u1_printf("Set_Temp:%d\n", currentDataPoint.valueSet_Temp);
			Set_Pra.Set_Temp = currentDataPoint.valueSet_Temp;
			Pra_Write();                            	//保存数据
			Dis_Count = 0;
			Dis_Deal();                            		//显示处理
			Control_Deal();                             //控制处理
            break;
		case 3:											//烟雾阈值设置
            u1_printf("Set_Smoke:%d\n", currentDataPoint.valueSet_Smoke);
			Set_Pra.Set_Smoke = currentDataPoint.valueSet_Smoke;
			Pra_Write();                            	//保存数据
			Dis_Count = 1;
			Dis_Deal();                            		//显示处理
			Control_Deal();                             //控制处理
            break;
		case 4:											//光照阈值设置
            u1_printf("Set_Light:%d\n", currentDataPoint.valueSet_Light);
			Set_Pra.Set_Light = currentDataPoint.valueSet_Light;
			Pra_Write();                            	//保存数据
			Dis_Count = 1;
			Dis_Deal();                            		//显示处理
			Control_Deal();                             //控制处理
            break;
        default:
            break;
    }
}


/********************************************************************************************************
* 函数名称：RecvData_Deal
* 函数功能：接收到的数据进行处理
* 入口参数：无
* 出口参数：无
* 修改时间：2025-02-11
********************************************************************************************************/
void RecvData_Deal (void)								//接收到平台数据处理
{
	uint8_t i;
	
	if (Set_State == 0){								//没收到数据不处理
		return;
	}

    for (i = 0; i < 5; i ++) {							//遍历16位数据的每一位，看是否有控制数据
        if (Set_State & (1 << i)) {						//对应位为1的话要进行处理
            DataSet_Deal(i);
			Set_State &= ~(1 << i);						//处理完对应位清零
        }
    }
}


/********************************************************************************************************
* 函数名称：Pra_Read
* 函数功能：EEPROM设置参数读取
* 入口参数：无
* 出口参数：无
* 修改时间：2016-10-08
********************************************************************************************************/
void Pra_Read(void)                             		//读取数据
{
	uint16_t i;
	uint8_t buff[40];
	uint8_t *p = (uint8_t*)(&Set_Pra);            		//配置结构体指针

	for (i = 0; i < 40; i ++){
		buff[i] = 0xFF;
	}

	FLASH_ReadNByte (EE_FLASH_ADD, buff, 40);			//读出参数区域的内容，低字节对应低地址数据

	for(i = 0; i < sizeof(Sys_Config); i ++){
		p[i] = buff[i];                      			//读数据
	}
	if (Set_Pra.store != 0xAA55) {                		//没有写入过数据的话，采用默认参数
		Set_Pra.Set_Temp = 40;
		Set_Pra.Set_Smoke = 50;
		Set_Pra.Set_Light = 800;
		Set_Pra.Control_Mode = true;
	}

	u1_printf("Set_Temp: %d\n", Set_Pra.Set_Temp);
	u1_printf("Set_Smoke: %d\n", Set_Pra.Set_Smoke);
	u1_printf("Set_Light: %d\n", Set_Pra.Set_Light);
	u1_printf("Control_Mode: %d\n", Set_Pra.Control_Mode);
}


/********************************************************************************************************
* 函数名称：Pra_Write
* 函数功能：保存数据。
* 入口参数：无
* 出口参数：无
* 修改时间：2016-10-08
********************************************************************************************************/
void Pra_Write(void)                            		//保存数据
{
	uint8_t i;
	uint8_t *p = (uint8_t*)(&Set_Pra);            		//配置结构体指针
	uint8_t buff[40];
	uint16_t buff1[20];

	Set_Pra.store = 0xAA55;                       		//置标志位
	for(i = 0; i < sizeof(Sys_Config); i ++){
		buff[i] = p[i];                      			//读数据
	}
	
	for (i = 0; i < 20; i ++){							//转换成半字,低字节对应低地址数据
		buff1[i] = ((uint16_t)buff[2 * i + 1] << 8) | buff[2 * i];
	}
	FLASH_Write (0, buff1, 20);
}


//IWDG初始化，看门狗的时钟源为40K，4095 / (40000 / 128) = 13.1S
void IWDG_Setup (void)
{
	IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
	IWDG_SetPrescaler(IWDG_Prescaler_128);
	IWDG_SetReload(4095);
	IWDG_ReloadCounter();
	IWDG_Enable();
}


/*
   XXXX阈值

    XXXX
*/
void Set_Deal(void)                             		//显示处理
{
	OLED_Clear();
	
	if (Sys_State == 1){                          		//温度阈值
		hz[0] = 28;hz[1] = 29;hz[2] = 17;hz[3] = 18;
		OLED_ShowHzString(32,2,hz,4);
		OLED_ShowNum(48,6,Set_Val[Sys_State - 1],3,16);
	}
	else if (Sys_State == 2){                          	//烟雾阈值
		hz[0] = 37;hz[1] = 38;hz[2] = 17;hz[3] = 18;
		OLED_ShowHzString(32,2,hz,4);
		OLED_ShowNum(48,6,Set_Val[Sys_State - 1],4,16);
	}
	else if (Sys_State == 3){                          	//光照阈值
		hz[0] = 34;hz[1] = 35;hz[2] = 17;hz[3] = 18;
		OLED_ShowHzString(32,2,hz,4);
		OLED_ShowNum(48,6,Set_Val[Sys_State - 1],4,16);
	}
}


/*********************************************************************************************************
* 函数名称：Key_Num_Ini
* 函数功能：键值初始化
* 入口参数：无	
* 出口参数：无
* 修改时间：2013-11-01
********************************************************************************************************/
void Key_Num_Init (void)
{
	Key_Down_Time = 0;
	Key_Buff[0] = 0xFF;
	Key_Buff[1] = 0xFF;
}


/*********************************************************************************************************
* 函数名称：Key_Scan
* 函数功能：按键扫描程序。单键处理，必须按下键延迟20ms后，抬起才有效
* 入口参数：无	
* 出口参数：无
* 修改时间：2024-01-05
********************************************************************************************************/
void Key_Scan (void)
{
	uint8_t push = 0xFF;		//定义一个变量，用于存储按键状态
	uint8_t keytemp_buff = 0xFF;	//定义一个变量，用于存储按键临时状态
	uint8_t data_temp = 0xFF;	//定义一个变量，用于存储按键数据
	uint16_t keytimetmp_down = 0;	//定义一个变量，用于存储按键按下时间

	push = (GPIO_ReadInputData(GPIOA) >> 5) & 0x08;		//PA8
	push |= ((GPIO_ReadInputData(GPIOB) >> 13) & 0x07) | 0xF0;//PB15-PB13
	if (push == 0xFF){									//这时候无按键按下，进行按键处理
		keytemp_buff = Key_Buff[0];
		keytimetmp_down = Key_Down_Time;
		Key_Down_Time = 0;
		Key_Num_Init ();

		if((keytimetmp_down<1)||(keytimetmp_down>(42 * TIMER_100MS))){ //已经处理过的不理睬
			return; 									//按键延迟时间小于40ms则认为误操作
		}
		
		Key_Deal(keytemp_buff); 						//按键处理
		return; 										//其它的不理睬
	}
	else{												//有按键按下处理
		//*****************************************下面为有键按下时处理*****************************************
		Key_Buff[0] = Key_Buff[1];
		Key_Buff[1] = push;
		if (Key_Buff[0] == Key_Buff[1]){ 				//确认有键按下
			Key_Down_Time ++;
			if (Key_Down_Time < (40 * TIMER_100MS)){
				Key_Down_Time ++;						//按键次数，若低于2秒的，只响应单键，高于2秒的，可响应单键
			}
		}
		else{
			if (Key_Down_Time != (45 * TIMER_100MS)){	//不是之前的两个按键按下的话才处理，防止两个按键不同时松开误动作
				Key_Down_Time = 0;						//按键次数=0
			}
		}
		if (Key_Down_Time != (20 * TIMER_100MS)){ 		//用来判断长按单功能
			return; 									//4s中只有一次2秒判断
		}
		
		data_temp = Key_Buff[0];						//单键长按处理
        if ((Sys_State == 0) && (data_temp == KEY_MODE)){ //空闲模式的KEY1长时间按下处理，切换自动手动模式
		    Key_Down_Time = (44 * TIMER_100MS);

			if (Sys_State == 0){
				if (Set_Pra.Control_Mode == false){
					Set_Pra.Control_Mode = true;
				}
				else{
					Set_Pra.Control_Mode = false;
				}
				u1_printf("Control_Mode:%d\n", Set_Pra.Control_Mode);
				Pra_Write();                       	    //保存数据
				Dis_Count = 2;
				Dis_Deal();                             //显示处理
			}
			return;
        }
		if ((Sys_State == 0) && (data_temp == KEY_SET)){ //空闲模式的KEY4长时间按下处理，进入阈值设置
		    Key_Down_Time = (44 * TIMER_100MS);

			if (Sys_State == 0){
				Sys_State = 1;							//温度阈值设置状态
				Set_Val[0] = Set_Pra.Set_Temp;
				Set_Val[1] = Set_Pra.Set_Smoke;
				Set_Val[2] = Set_Pra.Set_Light;
				Set_Deal();
			}
			return;
        }
		if ((Sys_State == 0) && (data_temp == (KEY_MODE & KEY_SET))){ //空闲模式的KEY1,KEY4长时间按下处理，进入配网设置
		    Key_Down_Time = (44 * TIMER_100MS);

			gizwitsSetMode(WIFI_SOFTAP_MODE);			//WIFI模块配网
			Wifi_State = 6;
			return;
        }
	}
}


/*********************************************************************************************************
* 函数名称：Key_Deal
* 函数功能：按键处理函数。
* 入口参数：Key_Num:	按键值	
* 出口参数：无
* 修改时间：2022-01-12
********************************************************************************************************/
void Key_Deal (uint8_t Key_Num)
{
	switch (Key_Num){
		case KEY_MODE:									//KEY1设置
			if (Sys_State == 0){
                if (Set_Pra.Control_Mode == false){ 	//手动控制
					if (Window_State == true){      	//在打开状态的话才关闭
						Window_Off();
					}
					else{     							//在关闭状态的话才打开
						Window_On();
					}
					Dis_Count = 2;
					Dis_Deal();                     	//显示处理
				}
            }
            break;

        case KEY_UP:									//KEY2，数值增加
			switch (Sys_State){
				case 0:									//正常状态
					break;
				
				case 1:									//温度阈值设置状态
					Set_Val[Sys_State - 1] += 1;
					if (Set_Val[Sys_State - 1] > 100){
						Set_Val[Sys_State - 1] = 100;
					}
					Set_Deal();
					break;

				case 2:									//烟雾阈值设置状态
				case 3:									//光照阈值设置状态
					Set_Val[Sys_State - 1] += 20;
					if (Set_Val[Sys_State - 1] > 2000){
						Set_Val[Sys_State - 1] = 2000;
					}
					Set_Deal();
					break;

				default:
					break;
			}
			break;
			
		case KEY_DOWN:									//KEY3，数值减小
			switch (Sys_State){
				case 0:									//正常状态
					break;
					
				case 1:									//温度阈值设置状态
					if (Set_Val[Sys_State - 1] > 0){
						Set_Val[Sys_State - 1] -= 1;
					}
					else{
						Set_Val[Sys_State - 1] = 0;
					}
					Set_Deal();
					break;

				case 2:									//烟雾阈值设置状态
				case 3:									//光照阈值设置状态
					if (Set_Val[Sys_State - 1] >= 20){
						Set_Val[Sys_State - 1] -= 20;
					}
					else{
						Set_Val[Sys_State - 1] = 0;
					}
					Set_Deal();
					break;
					
				default:
					break;
			}
			break;
			
		case KEY_SET:									//KEY4设置
			switch (Sys_State){
				case 0:									//正常状态
					break;

				case 1:									//温度阈值设置状态
				case 2:									//烟雾阈值设置状态
					Sys_State ++;
					Set_Deal();
					break;

				case 3:									//光照阈值设置状态
					Sys_State = 0;						//空闲状态
					Set_Pra.Set_Temp = Set_Val[0];
					Set_Pra.Set_Smoke = Set_Val[1];
					Set_Pra.Set_Light = Set_Val[2];
					Pra_Write();                       	//保存数据
					Dis_Deal();                         //显示处理
					break;

				default:
					break;
			}
			break;
			
		default:
			break;
	}
}


/*-------------------------------------------------*/
/*函数名：串口2接收中断函数                        */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void USART2_IRQHandler(void)   
{                      
	u8 Res;
	if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET){//如果USART_IT_RXNE标志置位，表示有数据到了，进入if分支
		USART_ClearITPendingBit(USART2, USART_IT_RXNE); //清除中断标志
		Res = USART2->DR;   							//接收到的数据保存			
		gizPutData(&Res,1);
	}
} 


/*-------------------------------------------------*/
/*函数名：定时器2中断服务函数4ms定时                */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void TIM2_IRQHandler(void)
{	
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET){  //如果TIM_IT_Update置位，表示TIM2溢出中断，进入if	
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);     //清除TIM2溢出中断标志 	
        
		T2_Count0 ++;									//用于定时读取传感器时间
		T2_Count1 ++;									//
		T2_Count2 ++;									//用于报警声音控制
		T2_Count3 ++;									//用于
		T2_Count4 ++;									//用于按键扫描
		T2_Count5 ++;									//用于定时切换显示
        
    Stepper_Deal ();                                //步进电机动作处理
        
		if (T2_Count0 == (10 * TIMER_1S - 45)){			//提前启动180msBH1750然后一起读数据
			Light_Read_State = 1;
		}
		else if (T2_Count0 >= (10 * TIMER_1S)){			//10S
			T2_Count0 = 0;
			Read_Flag = true;
			Light_Read_State = 2;
		}
        
        if (T2_Count4 >= 5){							//20mS
			T2_Count4 = 0;
			if (Key_Scan_Flag == false){				//按键扫描
				Key_Scan_Flag = true;
			}
		}
		
		if (T2_Count5 >= (5 * TIMER_1S)){				//5S
			T2_Count5 = 0;
			Turn_Flag = true;
		}
	}
}

/*-------------------------------------------------*/
/*函数名：定时器4中断服务函数1ms机智云用           */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void TIM4_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET){	//如果TIM_IT_Update置位，表示TIM4溢出中断，进入if	
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);     //清除TIM4溢出中断标志 
		gizTimerMs();		
	}
}


/*-------------------------------------------------*/
/*函数名：初始化WiFi的复位IO    PA4                */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void WiFi_ResetIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;                //定义一个设置IO端口参数的结构体
	RCC_APB2PeriphClockCmd( RCC_APB2Periph_GPIOA , ENABLE);//使能PA端口时钟
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;           //准备设置PA4
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   //速率50Mhz
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   	//推免输出方式
	GPIO_Init(GPIOA, &GPIO_InitStructure);            	//设置PA4
	RESET_IO(0);                                    	//复位IO拉低电平
	Delay_Ms(500);
	RESET_IO(1);                                        //复位IO拉高电平
}


int main(void) 
{
	Delay_Init();                                       //延时初始化
    Usart1_Init(115200);                                //串口1初始化
	GPIO_Setup();                                       //IO口初始化
	WiFi_ResetIO_Init();            					//初始化WiFi的复位IO PA4
	Usart2_Init(9600);                                	//串口2初始化

	OLED_Init();										//初始化OLED  
	OLED_Clear(); 
	DHT11_Init();										//DHT11初始化
	Init_BH1750();										//BH1750初始化
	ADC_Setup ();										//ADC初始化
	Pra_Read();                                   		//读取EEPROM数据
	
	hz[0] = 0;hz[1] = 1;hz[2] = 2;hz[3] = 3;hz[4] = 4;hz[5] = 5;hz[6] = 6;hz[7] = 7;//智能窗户控制系统
	OLED_ShowHzString(0,2,hz,8);
	
	TIM2_Init(4);										//TIM2初始化，ms
	IWDG_Setup ();										//看门狗初始化
	
	TIM4_Init(1,7200);                                	//TIM4初始化，定时时间 1*7200*1000/72000000 = 1ms
	userInit();											//完成机智云初始赋值
	gizwitsInit();										//开辟一个环形缓冲区
		//gizwitsSetMode(WIFI_SOFTAP_MODE);
		gizwitsSetMode(WIFI_AIRLINK_MODE);
	while(1){  		//主循环


		IWDG_ReloadCounter();  							//喂狗
		if (Key_Scan_Flag == true){						//按键扫描
			Key_Scan ();
			Key_Scan_Flag = false;
		}
    
// if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == Bit_RESET) { // ??????
//        if (Window_State == true) { // ?????????
//            Window_Off(); // ????
//           // u1_printf("Object detected! Window closed.\n");
//        }
//    }


    
		if (Light_Read_State == 1){						//启动BH1750读取
			Light_Read_State = 0;
			Single_Write_BH1750 (0x01); 				//power on 
			Single_Write_BH1750 (0x10); 				//H-resolution mode
		}
		
		if (Read_Flag == true){							//定时读取传感器数据
			Read_Flag = false;
			
			Multiple_read_BH1750(); 					//连续读出数据，存储在BUF中
			Light_Dat = buf[0];
			Light_Dat = (Light_Dat << 8) + buf[1]; 		//合成数据，即光照数据
			Light_Val = ( float ) Light_Dat / 1.2;
			u1_printf ("Light: %d.%d lux\r\n", (uint16_t)Light_Val,(uint16_t)(Light_Val * 10) % 10);
			
			if(Read_DHT11(&rtemp, &rhumi)==SUCCESS){	//读取温湿度数据
				u1_printf("温度: %d.%d℃  湿度: %d％RH\r\n",rtemp / 10,rtemp % 10, rhumi);
			}
			else{
				u1_printf("Read DHT11 ERROR!\r\n");
			}
		
			AD_Deal ();									//读取AD数据
			Control_Deal();                         	//控制处理
		}
		
		if (Alarm_State == true){                     	//超标报警，蜂鸣器叫                           
			if (T2_Count2 >= 5 * TIMER_100MS){          //500ms叫，500ms停
				T2_Count2 = 0;
				if (Beep_State == true){
					Beep_Off();
					Led_Off();
				}
				else{
					Beep_On();
					Led_On();
				}
			}
		}
		else{                                         	//正常状态
			if (Beep_State == true){
				Beep_Off();
				Led_Off();
			}
		}
		
		if (Turn_Flag == true){							//切换显示
			Dis_Deal();                            		//显示处理
			Dis_Count ++;
			if (Dis_Count >= 3){                    	//显示界面切换处理
				Dis_Count = 0;
			}
			Turn_Flag = false;
		}
		
		userHandle();									//赋值传感器数据
        gizwitsHandle((dataPoint_t *)&currentDataPoint);
		RecvData_Deal ();								//接收到平台数据处理
	}
}

