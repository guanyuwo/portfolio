#include "zf_common_headfile.h"
void All_Init(void);
void LCD_Show(void);
// #define WIFI_SSID_TEST          "OPPOVWO50"
#define WIFI_SSID_TEST          "huaweiaa"
#define WIFI_PASSWORD_TEST      "qwerasdf1234zxcv"
//#define WIFI_PASSWORD_TEST      "zgliu188"

uint8 image_copy[MT9V03X_H][MT9V03X_W];


seekfree_assistant_oscilloscope_struct oscilloscope_data;


char string[30];
char send_str[32] = {0};

int sendflag;

// 边界的点数量远大于图像高度，便于保存回弯的情况
#define BOUNDARY_NUM            (LINENUM)

// X Y边界都是单独指定的
uint8 x1_boundary[BOUNDARY_NUM], x2_boundary[BOUNDARY_NUM], x3_boundary[BOUNDARY_NUM];
uint8 y1_boundary[BOUNDARY_NUM], y2_boundary[BOUNDARY_NUM], y3_boundary[BOUNDARY_NUM];



void seekfree_assistant_oscilloscope_init(void)// 波形传送初始化
{
    
    oscilloscope_data.data[0] = encoder_left;
    oscilloscope_data.data[1] = encoder_right;
    oscilloscope_data.data[2] = 90;
		oscilloscope_data.data[3] = yaw;
    oscilloscope_data.channel_num = 4;
}
void seekfree_assistant_oscilloscope_use(void)// 波形显示
{
    seekfree_assistant_oscilloscope_send(&oscilloscope_data);
    oscilloscope_data.data[0] = encoder_left;
    oscilloscope_data.data[1] = encoder_right;
    oscilloscope_data.data[2] = 90;
	oscilloscope_data.data[3] = yaw;
}
void seekfree_assistant_parametr_set(void) // 串口调参
{
    for(uint8_t i = 0; i < SEEKFREE_ASSISTANT_SET_PARAMETR_COUNT; i++)
    {
        // 更新标志位
        if(seekfree_assistant_parameter_update_flag[i])
        {
            seekfree_assistant_parameter_update_flag[i] = 0;

            // 通过无线转串口发送信息
            
            sprintf(send_str,"receive data channel : %d ", i);
            wireless_uart_send_buffer((uint8 *)send_str,strlen(send_str));
            sprintf(send_str,"data : %.2f \r\n", seekfree_assistant_parameter[i]);
            wireless_uart_send_buffer((uint8 *)send_str,strlen(send_str));
        }
    }
}






int temp = 0;

extern int cnt1;
extern uint8 dat;
extern int cnt_flag;

int main(void)
{
    All_Init();
    interrupt_global_enable(0);
    while(1)
    {
			//seekfree_assistant_oscilloscope_use();
            //box_process();
            //
            //LCD_Show();
        //gpio_set_level(D16,1);
        // if(gpio_get_level(D17) && !car_stop)
        //     car_stop = 1;
		//ips200_show_int(8*0,16*16,car_stop,1);
        if(MenuFlag) 
            Menu_Process();    
        else 
        { 
            //LCD_Show();
            if(show_classify_flag)
            {
                if(KeyUpFlag)
                {
                    KeyUpFlag = 0;
                    ips200_clear();
                    show_classify_page = 1;
                }
                if(KeyDownFlag)
                {
                    KeyDownFlag = 0;
                    ips200_clear();
                    show_classify_page = 2;
                }
                show_classify_data();
            }
        }
        // if(show_classify_flag)
        // {
        //     show_classify_data();
        // }
        // // // if(cnt_flag == 0)
        // // // {
        // if(classify_index<30 && show_classify_flag == 0)
        // {
		//     parse_uart_frame_simple(); // 解析串
        //     ips200_show_int(0,0,classify_index,2);
        // }
        // else
        // {
        //     show_classify_flag = 1;
        // }
        //show_classify_data();
        // }
        // sprintf(string," %d ",circle_type);
        // ips200_show_string(8*0,16*19,string);
    // sprintf(string,"right = %d ",encoder_right);
    // ips200_show_string(8*0,16*1,string);
        //seekfree_assistant_oscilloscope_use();
		

        if(mt9v03x_finish_flag && !show_classify_flag)
        { 
            //ips200_displayimage03x((const uint8 *)mt9v03x_image, 188, 120);
            // ips200_show_gray_image(0,160, (const uint8 *)inverse_image, MT9V03X_W, MT9V03X_H, (188), (120), 0);
            //memcpy(image_copy[0], mt9v03x_image[0], MT9V03X_IMAGE_SIZE);
            // memcpy(image_copy[0], inverse_image[0], MT9V03X_IMAGE_SIZE);
            // seekfree_assistant_camera_send();
			image_process();
            
            // for(int i = 0; i < sleftline_num; i++)
            // {
            //     x1_boundary[i] = sleftline[i][0];       
                
            // }
            // for(int i = 0; i < srightline_num; i++)
            // {
            //     x2_boundary[i] = srightline[i][0];
                
            // }
            // for(int i = 0; i < Nmidline_num; i++)
            // {
            //     x3_boundary[i] = Nmidline[i][0];
                
            // }
           
            // for(int i = 0; i < sleftline_num; i++)
            // { 
            //     y1_boundary[i] = sleftline[i][1];
            // }
            // for(int i = 0; i < srightline_num; i++)
            // { 
            //     y2_boundary[i] = srightline[i][1];
            // }
            // for(int i = 0; i < Nmidline_num; i++)
            // { 
            //     y3_boundary[i] = Nmidline[i][1];
            // }


            // for(int i = 0; i < BOUNDARY_NUM; i++)
            // {
            //     x1_boundary[i] = leftline[i][0];
            //     x2_boundary[i] = rightline[i][0];
               
            // }
           
            // for(int i = 0;i < BOUNDARY_NUM; i++)
            // {
                 
            //     y1_boundary[i] = leftline[i][1];
            //     y2_boundary[i] = rightline[i][1];
            // }
            mt9v03x_finish_flag = 0;
        }              
        //if(!MenuFlag)
        //LCD_Show();            
    }
}



void LCD_Show(void)
{
    sprintf(string,"Lnum = %d      ",sleftline_num);
	ips200_show_string(8*0,16*8,string);
    sprintf(string,"Rnum = %d      ",srightline_num);
    ips200_show_string(8*0,16*9,string);
    // sprintf(string,"Lout = %d      ",Lleftout_found);
	// ips200_show_string(8*0,16*10,string);
    // sprintf(string,"Rout = %d      ",Lrightout_found);
    // ips200_show_string(8*0,16*11,string);
    sprintf(string,"L = %d         ",Lleft_found);
	ips200_show_string(8*0,16*10,string);
    sprintf(string,"R = %d         ",Lright_found);
    ips200_show_string(8*0,16*11,string);
    sprintf(string,"trac = %d      ",track_type);
	ips200_show_string(8*0,16*12,string);
    sprintf(string,"cir  = %d      ",circle_type);
	ips200_show_string(8*0,16*13,string);
    sprintf(string,"cro  = %d      ",cross_type);
	ips200_show_string(8*0,16*14,string);
    sprintf(string,"box  = %d      ",box_type);
	ips200_show_string(8*0,16*15,string);
    sprintf(string,"boxw = %d      ",box_w);
	ips200_show_string(8*0,16*16,string);
    // sprintf(string,"%f    ",q0);
	// ips200_show_string(8*0,16*4,string);
    // sprintf(string,"%f    ",q1);
	// ips200_show_string(8*0,16*5,string);
    // sprintf(string,"%f    ",q2);
	// ips200_show_string(8*0,16*6,string);
    // sprintf(string,"%f    ",q3);
	// ips200_show_string(8*0,16*7,string);
    // sprintf(string,"%f    ",ex);
	// ips200_show_string(8*0,16*8,string);
    // sprintf(string,"%.1f   ",yaw);
	// ips200_show_string(8*0,16*10,string);
	// sprintf(string,"left = %d ",encoder_left);
	// ips200_show_string(8*0,16*0,string);
    // sprintf(string,"right = %d ",encoder_right);
    // ips200_show_string(8*0,16*1,string);
    // sprintf(string,"back = %d ",encoder_back);
    // ips200_show_string(8*0,16*2,string);

	// sprintf(string,"gyro_yaw = %.1f      ",gyro_yaw);
	// ips200_show_string(8*0,16*1,string);
	//sprintf(string,"abc");
	//ips200_show_string(8*0,16*10,string);
}
void WIFI_SPI_Init(void)
{
    
    wifi_spi_init(WIFI_SSID_TEST, WIFI_PASSWORD_TEST);
    wifi_spi_socket_connect(                                          // 向指定目标 IP 的端口建立 TCP 连接
        "TCP",                                                              // 指定使用TCP方式通讯
        WIFI_SPI_TARGET_IP,                                                 // 指定远端的IP地址，填写上位机的IP地址
        WIFI_SPI_TARGET_PORT,                                               // 指定远端的端口号，填写上位机的端口号，通常上位机默认是8080
        WIFI_SPI_LOCAL_PORT);
        seekfree_assistant_interface_init(SEEKFREE_ASSISTANT_WIFI_SPI);        
    
        seekfree_assistant_camera_information_config(SEEKFREE_ASSISTANT_MT9V03X, image_copy[0], MT9V03X_W, MT9V03X_H);
        //seekfree_assistant_camera_boundary_config(XY_BOUNDARY, BOUNDARY_NUM, x1_boundary, x2_boundary, NULL, y1_boundary, y2_boundary ,NULL);
        //seekfree_assistant_camera_boundary_config(XY_BOUNDARY, BOUNDARY_NUM, x1_boundary, x2_boundary, x3_boundary, y1_boundary, y2_boundary ,y3_boundary);
 
}

void Read_Data(void)
{
    flash_buffer_clear();
    flash_read_page_to_buffer(FLASH_SECTION_INDEX, FLASH_PAGE_INDEX);
    SetSpeed = flash_union_buffer[0].int16_type;
    pidL.ki = flash_union_buffer[1].float_type;
    pidL.kp = flash_union_buffer[2].float_type;
    pidR.ki = flash_union_buffer[3].float_type;
    pidR.kp = flash_union_buffer[4].float_type;
    pidB.ki = flash_union_buffer[5].float_type;
    pidB.kp = flash_union_buffer[6].float_type;
    gyro_pid.kp = flash_union_buffer[7].float_type;
    gyro_pid.kd = flash_union_buffer[8].float_type;
    kp2 = flash_union_buffer[9].float_type;
	gkd = flash_union_buffer[10].float_type;
    flash_buffer_clear();
}
extern circle_buf  classify_buf; // 定义一个循环缓冲区用于存储分类数据
void All_Init(void)
{
	clock_init(SYSTEM_CLOCK_600M);  // 不可删除
    debug_init();                   // 调试端口初始化
	system_delay_ms(300);           //等待主板其他外设上电完成
    // 此处编写用户代码 例如外设初始化代码等 
	mt9v03x_init();
    LCD_Init();
    while(imu660ra_init());
    Encoder_Init();
    Motor_Init();
    PID_Init();
	gpio_init(D27,GPI, 0, GPI_FLOATING_IN);
    // gpio_init(D17,GPI, 0, GPI_FLOATING_IN);
    // gpio_init(D0,GPO, 1, GPO_PUSH_PULL);
    flash_init();
    Read_Data();	
    menu_init(); 
    fifo_init(&uart_data_fifo, FIFO_DATA_8BIT, uart_get_data, 64);              // 初始化 fifo 挂载缓冲区
    uart_init(UART_INDEX, UART_BAUDRATE, UART_TX_PIN, UART_RX_PIN);             
    uart_rx_interrupt(UART_INDEX, ZF_ENABLE);                                   // 开启 UART_INDEX 的接收中断
    interrupt_set_priority(UART_PRIORITY, 1);                                   // 设置对应 UART_INDEX 的中断优先级为 1
	interrupt_set_priority(OPENART_PRIORITY, 1);
    
    track_type = TRACK_LEFT;
    nor_speed = SetSpeed;
    //circle_buf_init(&classify_buf, lenth, classify_store); // 初始化循环缓冲区
    //WIFI_SPI_Init();
	//wireless_uart_init();
	   
//    seekfree_assistant_interface_init(SEEKFREE_ASSISTANT_WIRELESS_UART);
//    seekfree_assistant_oscilloscope_init();

    system_delay_ms(300);

    pit_ms_init(PIT_CH1,20);	
	pit_ms_init(PIT_CH0,5);
}
