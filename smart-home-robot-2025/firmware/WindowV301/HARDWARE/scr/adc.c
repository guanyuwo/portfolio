#include "stm32f10x.h"  								//包含需要的头文件
#include "adc.h"
#include "delay.h"


__IO uint16_t ADC_ValTab[AD_NUM_MAX][AD_CHAN_MAX];		//每个通道20个数据，n个通道，


//ADC初始化,使用规则通道
void ADC_Setup (void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	ADC_InitTypeDef ADC_InitStructure;
	DMA_InitTypeDef DMA_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);//AFIO时钟使能
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);//GPIO时钟使能
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);					//设置ADC分频因子6 72M/6=12,ADC最大时间不能超过14M
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);	//使能时钟

	//PA输入: PA0-1 AD采集
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		//AD输入
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	//DMA1通道1配置
	DMA_DeInit(DMA1_Channel1);   
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;  //外设基址
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)ADC_ValTab;//存储器基址
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;  //传输方向，外设是源地址
	DMA_InitStructure.DMA_BufferSize = AD_NUM_MAX * AD_CHAN_MAX;//缓冲区大小
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;//外设地址增加禁止
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;//存取器地址增加使能
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;//数据宽度为16位	
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;//数据宽度为16位  
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular; 	//工作在循环缓存模式  
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;	//优先级
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  		//没有内存到内存传输
	DMA_Init(DMA1_Channel1, &DMA_InitStructure);		//DMA初始化	
	DMA_Cmd(DMA1_Channel1, ENABLE);						//DMA1通道1使能

	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;	//独立模式
	ADC_InitStructure.ADC_ScanConvMode = ENABLE;		//扫描模式打开，工作在多通道模式
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;	//连续转换打开
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;//软件来触发
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;//右对齐
	ADC_InitStructure.ADC_NbrOfChannel = AD_CHAN_MAX;	//顺序进行规则转换的ADC通道的数目
	ADC_Init(ADC1, &ADC_InitStructure);
	
	ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_239Cycles5);//通道配置ADC_SampleTime_13Cycles5
	ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 2, ADC_SampleTime_239Cycles5);//通道配置ADC_SampleTime_13Cycles5

	//ADC_ITConfig(ADC1, ADC_IT_EOC, ENABLE);				//使能规则通道中断，ADC_IT_JEOC为注入通道中断
	ADC_DMACmd(ADC1, ENABLE);							//开启ADC的DMA支持
	ADC_Cmd(ADC1, ENABLE);								//ADC使能

	ADC_ResetCalibration(ADC1);							//使能复位校准
	while(ADC_GetResetCalibrationStatus(ADC1));			//等待复位完成
	ADC_StartCalibration(ADC1);							//开始校准
	while(ADC_GetCalibrationStatus(ADC1));				//等待校准完成
		
	/*NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);		// 优先级分组
	NVIC_InitStructure.NVIC_IRQChannel = ADC1_2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure); 					//设置中断优先级并使能中断*/

	ADC_SoftwareStartConvCmd(ADC1, ENABLE);  			//开始转换
}
