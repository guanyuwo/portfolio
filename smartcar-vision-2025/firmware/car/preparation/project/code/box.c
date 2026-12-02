#include "box.h"
#define MAXW 2125 // 2600
#define MINW 1925 // 2400


void int_box_distance(void)
{
    if(int_box_disflag || int_findway_disflag)
    {
        box_distance += current_front_speed;
    }
    if(box_distance >= 2000)//3000
    {
		int_box2_flag = false;
		if(box_distance >= 20000)
		{
			int_box_disflag = false;
			box_distance = 0;
		}
    }
	if(box_distance <= -3000)
	{
		 int_findway_disflag = false;
		 box_distance = 0;
	}
}
float angle = 0;

float calculate_variance(float arr[], int n) 
{
    float sum = 0.0, mean, variance = 0.0;
    
    // Step 1: calculate mean
    for (int i = 0; i < n; i++) {
        sum += arr[i];
    }
    mean = sum / n;

    // Step 2: calculate variance
    for (int i = 0; i < n; i++) {
        variance += (arr[i] - mean) * (arr[i] - mean);
    }

    return variance / n;  // population variance; use (n-1) for sample variance
}
void cal_angle(void)
{
	// float x1 = Nmidline[5][0];
	// 	float y1 = Nmidline[5][1];
	// 	float x2 = Nmidline[clip(15,15,Nmidline_num)][0];
	// 	float y2 = Nmidline[clip(15,15,Nmidline_num)][1];
	// 	float dx = x2 - x1;
	// 	float dy = y1 - y2;
	// 	angle = atan2f(dy, dx) * 180 / PI; // 计算角度
	double var0 = 0;
	double var1 = 0;
	if(sleftline_num == 0 && srightline_num>4)
	{
		float x1 = srightline[2][0];
		float y1 = srightline[2][1];
		float x2 = srightline[clip(20,20,srightline_num)][0];
		float y2 = srightline[clip(20,20,srightline_num)][1];
		float dx = x2 - x1;
		float dy = y1 - y2;
		angle = atan2f(dy, dx) * 180 / PI; // 计算角度
	}
	else if(srightline_num==0 && sleftline_num>4)
	{
			float x1 = sleftline[2][0];
			float y1 = sleftline[2][1];
			float x2 = sleftline[clip(20,20,sleftline_num)][0];
			float y2 = sleftline[clip(20,20,sleftline_num)][1];
			float dx = x2 - x1;
			float dy = y1 - y2;
			angle = atan2f(dy, dx) * 180 / PI; // 计算角度
	}
	else if(srightline_num == 0 && sleftline_num == 0)
	{
		angle = 90;
	}
	else
	{
		cal_angles_rate(sleftline,sleftline_num,leftangle,WINDOWSIZE*2);// 左边线角度变化率
		cal_angles_rate(srightline,srightline_num,rightangle,WINDOWSIZE*2);// 右边线角度变化率
		var0 = calculate_variance(leftangle,sleftline_num);
		var1 = calculate_variance(rightangle,srightline_num);
		if(var0 <= var1)
		{
			float x1 = sleftline[2][0];
			float y1 = sleftline[2][1];
			float x2 = sleftline[clip(20,20,sleftline_num)][0];
			float y2 = sleftline[clip(20,20,sleftline_num)][1];
			float dx = x2 - x1;
			float dy = y1 - y2;
			angle = atan2f(dy, dx) * 180 / PI; // 计算角度
		}
		else
		{
			float x1 = srightline[2][0];
			float y1 = srightline[2][1];
			float x2 = srightline[clip(20,20,srightline_num)][0];
			float y2 = srightline[clip(20,20,srightline_num)][1];
			float dx = x2 - x1;
			float dy = y1 - y2;
			angle = atan2f(dy, dx) * 180 / PI; // 计算角度
		}
	}
	//angle = 90; 
	// if(classify_flag == 0)
	// {
	// 	curyaw = yaw+angle;
	// }
	// else if(classify_flag == 1)
	// {
	// 	curyaw = yaw-(180-angle);
	// }
}

void get_box_data(void)
{
	fifo_data_count = fifo_used(&uart_data_fifo);                           // 查看 fifo 是否有数据
	// box_w = 0;
	if(fifo_data_count == 6)                                                // 读取到数据了
	{
		fifo_read_buffer(&uart_data_fifo, fifo_get_data, &fifo_data_count, FIFO_READ_AND_CLEAN);    // 将 fifo 中数据读出并清空 fifo 挂载的缓冲
		box_x = (uint16_t)fifo_get_data[0]<<8 | (uint16_t)fifo_get_data[1];
		
		box_y = (uint16_t)fifo_get_data[2]<<8 | (uint16_t)fifo_get_data[3];
		
		box_w = (uint16_t)fifo_get_data[4]<<8 | (uint16_t)fifo_get_data[5];	
		
		uart_flag = 1;

	}
	box_sqrtw = sqrt(box_w);
}



void box_process(void)
{
	// ips200_show_int(8*0,16*0,box_x,3);
    // ips200_show_int(8*0,16*1,box_y,3);
    //ips200_show_int(8*0,16*16,box_w,5);
	// // ips200_show_float(8*0,16*3,curyaw,3,1);
	// // ips200_show_float(8*0,16*4,yaw,3,1);
	// ips200_show_int(8*0,16*5,box_type,1);
	// ips200_show_int(8*0,16*6,isout,1);
	// ips200_show_float(8*0,16*7,angle,3,1);
	switch(box_type)
	{
		case BOX_NONE://   (box_x > 5 && box_x < 155) &&
			if(  cross_type == CROSS_NONE && (circle_type == CIRCLE_NONE  || circle_type == CIRCLE_LEFT_RUNNING || circle_type == CIRCLE_RIGHT_RUNNING) && int_box_disflag == false)
			{
				if(is_leftstraight && is_rightstraight)
				{
					if((box_w >= 350))  //
					{
						box_type = BOX_FIND;
						pwmL = 0;
						pwmR = 0;
						pwmB = 0;
						gyro_pid.e = 0;
						gyro_pid.output = 0;
						pidL.e = 0;
						pidL.output = 0;
						pidB.e = 0;
						pidB.output = 0;
						pidR.e = 0;
						pidR.output = 0;
					}
				}
				else if((box_w >= 450))//700
				{
					box_type = BOX_FIND;
					pwmL = 0;
					pwmR = 0;
					pwmB = 0;
					gyro_pid.e = 0;
					gyro_pid.output = 0;
					pidL.e = 0;
					pidL.output = 0;
					pidB.e = 0;
					pidB.output = 0;
					pidR.e = 0;
					pidR.output = 0;
				}
				//aim_distance = 30;
			}
			break;
		case BOX_FIND:
			//if((encoder_left>50-10 && encoder_left<50+10) && (encoder_right>-50-10 && encoder_right<-50+10) && (encoder_back>-10 && encoder_back<10) && stop_flag == false)//&& stop_cnt>200
			if((box_w < MAXW && box_w > MINW)&& (wc<10&&wc>-10) && stop_flag == false)//5 
			{
				stop_flag = true;
			}
			if(stop_flag == true)
			{
				if((box_x < 85 && box_x > 75) && (box_w < MAXW && box_w > MINW)  && keep_cnt_flag == false && classifyopen_flag == false)
				{
					keep_cnt_flag = true;
				}
				if(keep_cnt>=3)
				{
					keep_cnt = 0;
					keep_cnt_flag = false;
					classifyopen_flag = true;
					//gpio_set_level(D0,0);
				}
					
			}
			
			if(classify_finish_flag == true)
			{
				//gpio_set_level(D0,1);
				classifyopen_flag = false;
				classify_finish_flag =false;
				SetSpeed = 0;
				stop_flag = false;
				box_type = BOX_MOVE;
				cal_angle();
				if(classify_flag == 0)
				{
					curyaw = yaw+(180 - angle);
				}
				else if(classify_flag == 1) //从右边往左推
				{
					curyaw = yaw-angle;
				}
				angle_strict(&curyaw);
			}
			else
				curyaw = yaw;
			break;
		case BOX_MOVE:
		{
			float minyaw = curyaw-5;
			float maxyaw = curyaw+5;
			if(minyaw < 0 || maxyaw > 360)
			{
				angle_strict(&minyaw);
				angle_strict(&maxyaw);//38.7
				if((box_x < 90 && box_x > 70) && (yaw <= maxyaw || yaw >= minyaw))
				{
					box_type = BOX_PUSH;
					SetSpeed = 70;
					push_dis_flag = true;
				}
			}
			else
			{
				if((box_x < 90 && box_x > 70) && (yaw <= maxyaw && yaw >= minyaw))
				{
					box_type = BOX_PUSH;
					SetSpeed = 70;
					push_dis_flag = true;
				}
			}
			break;
		}
		case BOX_PUSH:
			
			// if(gpio_get_level(D27) && box_w >= 7000)//修正为在外面多少秒后
			// 	isout = 1;
			
			if(gpio_get_level(D27) && !isout && isout_allow_flag == true && push_cnt_flag == false)
				push_cnt_flag = true;
			if(push_cnt >= 3)
			{
				push_cnt_flag = false;
				isout_allow_flag = false;
				isout = 1;
				push_cnt = 0;
			}
			if(isout)
			{
				SetSpeed = 70;
				if(classify_flag == 0)
					curyaw = yaw-(180 - angle);
				else
					curyaw = yaw+angle;
				angle_strict(&curyaw);
				box_type = BOX_FINDWAY1;
				isout = 0;
				int_findway_disflag = true;
			}
			break;
		case BOX_FINDWAY1:
				if(int_findway_disflag == false)
				{
					SetSpeed = 0;
					box_type = BOX_FINDWAY2;
				}
			break;	
		case BOX_FINDWAY2:
		{
				bx_pid.e = 0;
				bx_pid.output = 0;
				by_pid.e = 0;
				by_pid.output = 0;
				float minyaw = curyaw-10;
				float maxyaw = curyaw+10;
			if(minyaw < 0 || maxyaw > 360)
			{
				angle_strict(&minyaw);
				angle_strict(&maxyaw);
				if((yaw <= maxyaw || yaw >= minyaw))
				{
					SetSpeed = nor_speed;
					pos_pid.e = 0;
					pos_pid.output = 0;
					pidL.e = 0;
					pidL.output = 0;
					pidB.e = 0;
					pidB.output = 0;
					pidR.e = 0;
					pidR.output = 0;
					box_type = BOX_NONE;
					int_box_disflag = true;
					int_box2_flag = true;
					//aim_distance = AIMDIS;
					//show_classify_data();
				}
			}
			else
			{
				if((yaw <= maxyaw && yaw >= minyaw))
				{
					SetSpeed = nor_speed;
					pos_pid.e = 0;
					pos_pid.output = 0;
					pidL.e = 0;
					pidL.output = 0;
					pidB.e = 0;
					pidB.output = 0;
					pidR.e = 0;
					pidR.output = 0;
					box_type = BOX_NONE;
					int_box_disflag = true;
					int_box2_flag = true;
					//aim_distance = AIMDIS;
					//show_classify_data();
				}
			}			
			break;	
		}
			
	}	
}


uint8 frame_buffer[64];
uint8 frame_index = 0;
uint8 in_frame = 0;
extern circle_buf  classify_buf; // 定义一个循环缓冲区用于存储分类数据

int temp_cnt;
int cnt_flag = 0;
void parse_uart_frame_simple(void)
{
	
    uint8 byte;
	static uint8 data;
	static uint8 pre_data;
	static uint8 pre_data1;
	uint32 count = 1;
	//static uint8 judge_cnt = 0;
    if(fifo_used(&classify_data_fifo)) 
	{          
        fifo_read_buffer(&classify_data_fifo, &byte, &count, FIFO_READ_AND_CLEAN);    // 将 fifo 中数据读出并清空 fifo 挂载的缓冲
        if (!in_frame) 
		{
            if (byte == 120) 
			{
				in_frame = 1;
                frame_index = 0;
            }
        } 
		else 
		{
            if (byte == 130) 
			{
                // 帧尾到了，一帧接收完成，处理数据
				// pre_data1 = pre_data;
				// pre_data = data;
				// data = frame_buffer[0];
				if(frame_buffer[0]>=0 && frame_buffer[0]<= 115)
				{
					classify_store[classify_index] = frame_buffer[0]; // 将分类数据存入循环缓冲区
					classify_index++;
					if(frame_buffer[0] < 100)
					{
						if(frame_buffer[0]%2 == 0)
						{
							classify_flag = 0; // 0偶数往右推
						}
						else
						{
							classify_flag = 1; // 1奇数往左推
						}
					}
					else if(frame_buffer[0] <= 108)
					{
						classify_flag = 0;//常用工具右推
					}
					else
					{
						classify_flag = 1;//电子外设左推
					}
					//show_classify_data();
					if(classify_index >= 40) // 如果分类数据超过20个，清空循环缓冲区
					{
						classify_index = 40;
					}
					classify_finish_flag = 1;
						// switch (classify_index)
						// {
							// case 1:
							// 		classify_flag = 0;
							// 	break;
							// case 2:
							// 		classify_flag = 1;
							// 	break;
							// case 3:
							// 		classify_flag = 0;
							// 	break;
							// case 4:
							// 		classify_flag = 1;
							// 	break;
							// case 5:
							// 		classify_flag = 0;
							// 	break;
							// case 6:
							// 		classify_flag = 1;
							// 	break;
							// case 7:
							// 		classify_flag = 0;
							// 	break;
							// case 8:
							// 		classify_flag = 1;
							// 	break;
							// case 9:
							// 		classify_flag = 0;
							// 	break;
							// case 10:
							// 		classify_flag = 1;
							// 	break;
							// case 11:
							// 		classify_flag = 0;
							// 	break;
							// case 12:
							// 		classify_flag = 1;
							// 	break;
							// case 13:
							// 		classify_flag = 0;
							// 	break;
							// case 14:
							// 		classify_flag = 1;
							// 	break;
							// case 15:
							// 		classify_flag = 0;
							// 	break;
							// case 16:
							// 		classify_flag = 1;
							// 	break;
							// case 17:
							// 		classify_flag = 0;
							// 	break;
							// case 18:
							// 		classify_flag = 1;
							// 	break;
							// case 19:
							// 		classify_flag = 0;
							// 	break;
							// case 20:
							// 		classify_flag = 1;
							// 	break;
							// case 21:
							// 		classify_flag = 0;
							// 	break;
							// case 22:
							// 		classify_flag = 1;
							// 	break;
							// case 23:
							// 		classify_flag = 0;
							// 	break;
							// case 24:
							// 		classify_flag = 1;
							// 	break;
							// default:
							// 	break;
						// }
				}

				// if(frame_buffer[0]>=101 && frame_buffer[0]<=115)
				// {
				// 	switch (frame_buffer[0])
				// 	{
				// 		case 101: ips200_show_chinese(8*0, 16*0, 16, font_16x16[0], 2, RGB565_RED); break;//扳手
				// 		case 102: ips200_show_chinese(8*0, 16*0, 16, font_16x16[2], 3, RGB565_RED); break;//电烙铁
				// 		case 103: ips200_show_chinese(8*0, 16*0, 16, font_16x16[5], 3, RGB565_RED); break;//手电钻
				// 		case 104: ips200_show_chinese(8*0, 16*0, 16, font_16x16[8], 2, RGB565_RED); break;//卷尺
				// 		case 105: ips200_show_chinese(8*0, 16*0, 16, font_16x16[10], 3, RGB565_RED); break;//螺丝刀
				// 		case 106: ips200_show_chinese(8*0, 16*0, 16, font_16x16[13], 2, RGB565_RED); break;//钳子
				// 		case 107: ips200_show_chinese(8*0, 16*0, 16, font_16x16[15], 3, RGB565_RED); break;//示波器
				// 		case 108: ips200_show_chinese(8*0, 16*0, 16, font_16x16[18], 3, RGB565_RED); break;//万用表
				// 		case 109: ips200_show_chinese(8*0, 16*0, 16, font_16x16[21], 3, RGB565_RED); break;//打印机
				// 		case 110: ips200_show_chinese(8*0, 16*0, 16, font_16x16[24], 2, RGB565_RED); break;//键盘
				// 		case 111: ips200_show_chinese(8*0, 16*0, 16, font_16x16[26], 2, RGB565_RED); break;//手机
				// 		case 112: ips200_show_chinese(8*0, 16*0, 16, font_16x16[28], 2, RGB565_RED); break;//鼠标
				// 		case 113: ips200_show_chinese(8*0, 16*0, 16, font_16x16[30], 5, RGB565_RED); break;//头戴式耳机
				// 		case 114: ips200_show_chinese(8*0, 16*0, 16, font_16x16[35], 3, RGB565_RED); break;//显示器
				// 		case 115: ips200_show_chinese(8*0, 16*0, 16, font_16x16[38], 2, RGB565_RED); break;//音响
				// 		default: break;
				// 	}
				// }
				// else
				// 	ips200_show_int(8*0, 16*1, frame_buffer[0],2);
				//ips200_show_char(8*0, 16*1, frame_buffer[0]);
				
                in_frame = 0;
			}	
			else 
			{
                if (frame_index < 64) 
				{
                    frame_buffer[frame_index++] = byte;
                } 
				else 
				{
                    // 数据太长，丢弃本帧
                    in_frame = 0;
                }
            }
        }
    }
}

int show_data_flag;
void show_classify_data(void)
{
	uint8_t data = 131;
	if(classify_index > 0)
	{
		if(classify_index<20)
		{
			for(int i = 0;i < classify_index; i++)
			{
				data = classify_store[i]; // 从循环缓冲区读取分类数据
				ips200_show_int(8*0, 16*i, i+1, 2);
				if(data >= 101 && data <= 115)
				{
					uint8_t index = data - 101; // 将字符转换为索引
					ips200_show_chinese(8*6, 16*i, 16, font_16x16[chinese_index[index]], chinese_num[index], RGB565_RED);
					if(chinese_num[index] == 2) // 如果是两个字
					{
						ips200_show_string(8*6 + 32, 16*i, "      ");
					}
					else if(chinese_num[index] == 3) // 如果是三个字
					{
						ips200_show_string(8*6 + 48, 16*i, "    ");
					}
				}
				else if(data >= 0 && data <= 99) // 如果是数字
				{
					ips200_show_int(8*6, 16*i, data, 2); // 显示数字
					if(data < 10) // 如果是个位数
					{
						ips200_show_string(8*6 + 8, 16*i, "        "); // 显示两个空格
					}
					else // 如果是两位数
					{
						ips200_show_string(8*6 + 16, 16*i, "      "); // 显示一个空格
					}
				}

			}
		}
		else
		{
			if(show_classify_page == 1)
			{
				for(int i = 0;i < 20; i++)
				{
					data = classify_store[i]; // 从循环缓冲区读取分类数据
					ips200_show_int(8*0, 16*i, i+1, 2);
					if(data >= 101 && data <= 115)
					{
						uint8_t index = data - 101; // 将字符转换为索引
						ips200_show_chinese(8*6, 16*i, 16, font_16x16[chinese_index[index]], chinese_num[index], RGB565_RED);
						if(chinese_num[index] == 2) // 如果是两个字
						{
							ips200_show_string(8*6 + 32, 16*i, "      ");
						}
						else if(chinese_num[index] == 3) // 如果是三个字
						{
							ips200_show_string(8*6 + 48, 16*i, "    ");
						}
					}
					else if(data >= 0 && data <= 99) // 如果是数字
					{
						ips200_show_int(8*6, 16*i, data, 2); // 显示数字
						if(data < 10) // 如果是个位数
						{
							ips200_show_string(8*6 + 8, 16*i, "        "); // 显示两个空格
						}
						else // 如果是两位数
						{
							ips200_show_string(8*6 + 16, 16*i, "      "); // 显示一个空格
						}
					}

				}
			}
			else if(show_classify_page == 2)
			{
				for(int i = 20;i < classify_index; i++)
				{
					int a = i - 20;
					data = classify_store[i]; // 从循环缓冲区读取分类数据
					ips200_show_int(8*0, 16*a, i+1, 2);
					if(data >= 101 && data <= 115)
					{
						uint8_t index = data - 101; // 将字符转换为索引
						ips200_show_chinese(8*6, 16*a, 16, font_16x16[chinese_index[index]], chinese_num[index], RGB565_RED);
						if(chinese_num[index] == 2) // 如果是两个字
						{
							ips200_show_string(8*6 + 32, 16*a, "      ");
						}
						else if(chinese_num[index] == 3) // 如果是三个字
						{
							ips200_show_string(8*6 + 48, 16*a, "    ");
						}
					}
					else if(data >= 0 && data <= 99) // 如果是数字
					{
						ips200_show_int(8*6, 16*a, data, 2); // 显示数字
						if(data < 10) // 如果是个位数
						{
							ips200_show_string(8*6 + 8, 16*a, "        "); // 显示两个空格
						}
						else // 如果是两位数
						{
							ips200_show_string(8*6 + 16, 16*a, "      "); // 显示一个空格
						}
					}

				}
			}
		}
	}
}


void uart_rx_interrupt_handler (void)
{ 
    uart_query_byte(UART_INDEX, &get_data);                                     // 接收数据 查询式 有数据会返回 TRUE 没有数据会返回 FALSE
    fifo_write_buffer(&uart_data_fifo, &get_data, 1);                           // 将数据写入 fifo 中
	get_box_data();
}


