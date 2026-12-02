#include "Motor.h"
/*电机引脚宏定义*/
#define MOTORB_DIR               (D2 )
#define MOTORB_PWM               (PWM2_MODULE3_CHB_D3)   //后轮
#define MOTORR_DIR               (C10 )
#define MOTORR_PWM               (PWM2_MODULE2_CHB_C11)  //右轮
// #define MOTORL_DIR               (C9 )
// #define MOTORL_PWM               (PWM2_MODULE1_CHA_C8)   //左轮

#define MOTORL_DIR               (C7)
#define MOTORL_PWM               (PWM2_MODULE0_CHA_C6)   //左轮
/*编码器引脚宏定义*/
#define ENCODER_3                       (QTIMER2_ENCODER1)
#define ENCODER_3_LSB                   (QTIMER2_ENCODER1_CH1_C3)
#define ENCODER_3_DIR                   (QTIMER2_ENCODER1_CH2_C4) //后轮
                                        
#define ENCODER_4                       (QTIMER2_ENCODER2)
#define ENCODER_4_LSB                   (QTIMER2_ENCODER2_CH1_C5)
#define ENCODER_4_DIR                   (QTIMER2_ENCODER2_CH2_C25) //右轮

#define ENCODER_1					   (QTIMER1_ENCODER1)//左轮
#define ENCODER_1_LSB				   (QTIMER1_ENCODER1_CH1_C0)
#define ENCODER_1_DIR				   (QTIMER1_ENCODER1_CH2_C1)




int encoder_left = 0;
int encoder_right = 0;
int encoder_back = 0;
int SetSpeed = 260;//20   260 25
int nor_speed = 260;
float current_front_speed = 0;
int pwmL,pwmR,pwmB;
float box_xoutput;
float box_youtput;

void Motor_Init(void)
{
	gpio_init(MOTORB_DIR, GPO, GPIO_HIGH, GPO_PUSH_PULL);                            // GPIO 初始化为输出 默认上拉输出高
    pwm_init(MOTORB_PWM, 17000, 0);                                                  // PWM 通道初始化频率 17KHz 占空比初始为 0

    gpio_init(MOTORR_DIR, GPO, GPIO_HIGH, GPO_PUSH_PULL);                            // GPIO 初始化为输出 默认上拉输出高
    pwm_init(MOTORR_PWM, 17000, 0);                                                  // PWM 通道初始化频率 17KHz 占空比初始为 0

	gpio_init(MOTORL_DIR, GPO, GPIO_HIGH, GPO_PUSH_PULL);                            // GPIO 初始化为输出 默认上拉输出高
	pwm_init(MOTORL_PWM, 17000, 0);                                                  // PWM 通道初始化频率 17KHz 占空比初始为 0

	// gpio_init(C7,GPO, GPIO_HIGH, GPO_PUSH_PULL);
	// pwm_init(PWM2_MODULE0_CHA_C6,17000,1000);
}

void Motorspeed_Control(int dutyL,int dutyR,int dutyB)
{
	if(dutyL >= 0)                                                           // 左轮正转
	{
		gpio_set_level(MOTORL_DIR, GPIO_LOW);                                         // DIR输出高电平
		pwm_set_duty(MOTORL_PWM, dutyL);                      
	}
	else                                                                    // 左轮反转
	{
		gpio_set_level(MOTORL_DIR, GPIO_HIGH);                                          // DIR输出低电平
		pwm_set_duty(MOTORL_PWM, (-dutyL));                		
	} 
	if(dutyR >= 0)															// 右轮正转
	{
		gpio_set_level(MOTORR_DIR, GPIO_LOW);                                         // DIR输出高电平
        pwm_set_duty(MOTORR_PWM, dutyR);                   
	}
	else
	{
		gpio_set_level(MOTORR_DIR, GPIO_HIGH);                                          // DIR输出低电平
		pwm_set_duty(MOTORR_PWM, (-dutyR));                
	}
	if(dutyB >= 0)															// 后轮正转
	{
		gpio_set_level(MOTORB_DIR, GPIO_LOW);                                         // DIR输出高电平
		pwm_set_duty(MOTORB_PWM, dutyB);                   
	}
	else
	{
		gpio_set_level(MOTORB_DIR, GPIO_HIGH);                                          // DIR输出低电平
		pwm_set_duty(MOTORB_PWM, (-dutyB));                
	}
}

void Encoder_Init(void)
{
    encoder_dir_init(ENCODER_3, ENCODER_3_LSB, ENCODER_3_DIR);                  // 初始化编码器模块与引脚 方向编码器模式
    encoder_dir_init(ENCODER_4, ENCODER_4_LSB, ENCODER_4_DIR);                  // 初始化编码器模块与引脚 方向编码器模式
	encoder_dir_init(ENCODER_1, ENCODER_1_LSB, ENCODER_1_DIR);                  // 初始化编码器模块与引脚 方向编码器模式
}

void Encoder_Read(void)
{
    encoder_right = encoder_get_count(ENCODER_3);                              // 获取编码器计数
    encoder_clear_count(ENCODER_3);                                             // 清空编码器计数

    encoder_left = encoder_get_count(ENCODER_4);                              // 获取编码器计数
    encoder_clear_count(ENCODER_4);                                             // 清空编码器计数

		encoder_back = encoder_get_count(ENCODER_1);                              // 获取编码器计数
		encoder_clear_count(ENCODER_1);                                             // 清空编码器计数

		current_front_speed = encoder_left*cos(PI/6) + encoder_right*cos(PI*5/6) + encoder_back*cos(PI*3/2);
}
extern float yaw;

//	int vl = (int)(2.0/3*(speed)*cos(PI/6-angle_rad) + z );
//	int vr = (int)(2.0/3*(speed)*cos(PI*5/6-angle_rad) + z );
//	int vb = (int)(2.0/3*(speed)*cos(PI*3/2-angle_rad) + z );
int go_count = 0;
bool go_flag = false;
/**
 * @brief   orentation是地球坐标系下角度，上电时以小车正方向为y轴，右手为x轴，之后坐标轴方位不变
 * @brief   angle是陀螺仪坐标系下角度，上电时也是以小车正方向为y轴，右手为x轴，但坐标系随着小车移动，始终以小车正方向为y轴
 */
void motor_control(float angle,float speed,float orientation)
{
	// float angle_rad = angle*3.1415926/180;
	// int16 vl = (int)(1.0/3*speed*sin(angle_rad) + sqrt(3)/3.0*speed*cos(angle_rad) + 1.0/3*speed);
	// int16 vr = (int)(1.0/3*speed*sin(angle_rad) - sqrt(3)/3.0*speed*cos(angle_rad) + 1.0/3*speed);
	// int16 vb = (int)(-2.0/3*speed*sin(angle_rad) + 1.0/3*speed);
	float angle_rad = angle*3.1415926/180;
	float z = Position_pid(&pos_pid,orientation,yaw);
	//float z = 0;
	int vl = (int)(2.0/3*(speed)*cos(PI/6-angle_rad) + z );
	int vr = (int)(2.0/3*(speed)*cos(PI*5/6-angle_rad) + z );
	int vb = (int)(2.0/3*(speed)*cos(PI*3/2-angle_rad) + z );

	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
}
     //int16 vl = (int)(2.0/3*(SetSpeed)*cos(PI/6) + wc*3.5 + gyro_yaw*0.15);
	// int16 vr = (int)(2.0/3*(SetSpeed)*cos(PI*5/6) + wc*3.5 + gyro_yaw*0.15);
//	// int16 vb = (int)(2.0/3*(SetSpeed)*cos(PI*3/2) + wc*3.5 + gyro_yaw*0.15);
// void PatrolTheLine(void)
// {
// 		if(is_start_track && !go_flag && go_count++ >= 100)
// 			go_flag = true;

// 		if(is_leftstraight && is_rightstraight)
// 			SetSpeed = 100;
// 		else
// 			SetSpeed = 100;
// 		if(go_flag)
// 		{
// 			float vl = ((SetSpeed) - Gyro_pid(&gyro_pid,0,wc));
// 			float vr = ((-SetSpeed) - Gyro_pid(&gyro_pid,0,wc));
// 			float vb = (- Gyro_pid(&gyro_pid,0,wc)); 

// 			pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
// 			pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
// 			pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
// 			Motorspeed_Control(pwmL,pwmR,pwmB);
// 		}
// }

void PatrolTheLine(void)
{
		int speed;
		static int count = 0;
		//float scale = 0.5 + 0.5 * SetSpeed / 300;   // v 越大比例越高，scale ∈ [0.5, 1.0]
		if(is_start_track>=1 && !go_flag && go_count++ >= 100)
			go_flag = true;

		if(is_leftstraight && is_rightstraight)
		{
			speed = SetSpeed;
		}
		else
		{
			speed = SetSpeed;
		}
		if(go_flag)
		{
			if(find_zebra)
			{
				int16 vl = (int)(2.0/3*(speed)*cos(PI/6));
				int16 vr = (int)(2.0/3*(speed)*cos(PI*5/6));
				int16 vb = (int)((2.0/3*(speed)*cos(PI*3/2))); 

				pwmL = (int)(Incremental_pid(&pidL,vl,encoder_left));
				pwmR = (int)(Incremental_pid(&pidR,vr,encoder_right));
				pwmB = (int)(Incremental_pid(&pidB,vb,encoder_back));
				Motorspeed_Control(pwmL,pwmR,pwmB);
			}
			else if(circle_type == CIRCLE_LEFT_BEGIN || circle_type == CIRCLE_RIGHT_BEGIN)
			{
				float vl = (int)(2.0/3*(230)*cos(PI/6)) ;
				float vr = (int)(2.0/3*(230)*cos(PI*5/6)) ;
				float vb = (int)(2.0/3*(230)*cos(PI*3/2)); 
				pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
				pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
				pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
				Motorspeed_Control(pwmL,pwmR,pwmB);
			}
			else if(circle_type == CIRCLE_LEFT_IN || circle_type == CIRCLE_RIGHT_IN)
			{
				float z = Position_pid(&pos_pid,circle_yaw,yaw);
				float vl = (int)(2.0/3*(100)*cos(PI/6) + 0.5*z) ;
				float vr = (int)(2.0/3*(100)*cos(PI*5/6) +  0.5*z) ;
				float vb = (int)(2.0/3*(100)*cos(PI*3/2) +  0.5*z); 
				pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
				pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
				pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
				Motorspeed_Control(pwmL,pwmR,pwmB);
			}
			else	
			{
				int16 vl = (int)(2.0/3*(speed)*cos(PI/6) - Gyro_pid(&gyro_pid,0,wc));
				int16 vr = (int)(2.0/3*(speed)*cos(PI*5/6) - Gyro_pid(&gyro_pid,0,wc));
				int16 vb = (int)((2.0/3*(speed)*cos(PI*3/2) - 0.2* Gyro_pid(&gyro_pid,0,wc))); 

				pwmL = (int)(Incremental_pid(&pidL,vl,encoder_left));
				pwmR = (int)(Incremental_pid(&pidR,vr,encoder_right));
				pwmB = (int)(Incremental_pid(&pidB,vb,encoder_back));
				Motorspeed_Control(pwmL,pwmR,pwmB);
			}
		}
}
// void PatrolTheLine(void)
// {
// 		int speed;
// 		//float scale = 0.5 + 0.5 * SetSpeed / 300;   // v 越大比例越高，scale ∈ [0.5, 1.0]

// 		if(is_leftstraight && is_rightstraight)
// 		{
// 			speed = SetSpeed;
// 		}
// 		else
// 		{
// 			speed = SetSpeed;
// 		}
// 			int16 vl = (int)(2.0/3*(speed)*cos(PI/6));
// 			int16 vr = (int)(2.0/3*(speed)*cos(PI*5/6));
// 			int16 vb = (int)((2.0/3*(speed)*cos(PI*3/2))); 

// 			pwmL = (int)(Incremental_pid(&pidL,vl,encoder_left));
// 			pwmR = (int)(Incremental_pid(&pidR,vr,encoder_right));
// 			pwmB = (int)(Incremental_pid(&pidB,vb,encoder_back));
// 			Motorspeed_Control(pwmL,pwmR,pwmB);
// }
void BoxfindControl(void)
{
	//float z = Position_pid(&pos_pid,curyaw,yaw);
	if(uart_flag == 1)
	{
		uart_flag = 0;
		box_xoutput = box_pid(&bx_pid,80,box_x);
		box_youtput = box_pid(&by_pid,45,box_sqrtw);//50
	}
	// float vl = (box_youtput - box_xoutput  - 0.5*Gyro_pid(&gyro_pid,0,wc)) ;
	// float vr = (-box_youtput - box_xoutput  - 0.5*Gyro_pid(&gyro_pid,0,wc)) ;
	// float vb = (box_xoutput*2.0f  - 0.5*Gyro_pid(&gyro_pid,0,wc) ); 
	float vl = (box_youtput - box_xoutput) ;
	float vr = (-box_youtput - box_xoutput) ;
	float vb = (box_xoutput*2.0f); 
	SetSpeed = 0;
	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
}

void BoxmoveControl(void)
{   
	float z = Position_pid(&pos_pid,curyaw,yaw);
//	float z = Position_pid(&pos_pid,90,yaw);
	if(uart_flag == 1)
	{
		uart_flag = 0;
		 box_xoutput = box_pid(&bx_pid,80,box_x);
		 box_youtput = box_pid(&by_pid,45,box_sqrtw);//50
	}
	float vl = (box_youtput - box_xoutput );
	float vr = (-box_youtput - box_xoutput );
	float vb = (box_xoutput*2.0f + 1.7*z); 
	// float vl = ( - box_xoutput + 0.5*z);
	// float vr = ( - box_xoutput + 0.5*z);
	// float vb = (box_xoutput*2.0f + z); 
	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
}

void BoxpushControl(void)
{
	float z = Position_pid(&pos_pid,curyaw,yaw);
	if(uart_flag == 1)
	{
		uart_flag = 0;
		 box_xoutput = box_pid(&bx_pid,80,box_x);
	}
	float vl = (SetSpeed  - box_xoutput + z);
	float vr = (-SetSpeed - box_xoutput + z);
	float vb = (box_xoutput*2.0f + z); 
	// float vl = (SetSpeed   + z);
	// float vr = (-SetSpeed + z);
	// float vb = ( + z); 
	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
	
}

void Boxfindway1Control(void)
{
	float vl = (-SetSpeed);
	float vr = (SetSpeed);
	float vb = 0; 
	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
	
}

void Boxfindway2Control(void)
{
	float z = Position_pid(&pos_pid,curyaw,yaw);
	float vl = (-SetSpeed + z - 0.1*Gyro_pid(&gyro_pid,0,wc));
	float vr = (SetSpeed + z -  0.1*Gyro_pid(&gyro_pid,0,wc));
	float vb = (z -  0.1*Gyro_pid(&gyro_pid,0,wc)); 
	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
	
}

void stop_control(void)
{
	pwmL = (int)Incremental_pid(&pidL,0,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,0,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,0,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
}

void pos_correct_control(void)
{
	// float vl = (30  - 1*Gyro_pid(&gyro_pid,0,wc)) ;
	// float vr = (-30 - box_xoutput  - 1*Gyro_pid(&gyro_pid,0,wc)) ;//20
	// float vb = (0 - 1*Gyro_pid(&gyro_pid,0,wc) ); 
	// SetSpeed = 0;
	// pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	// pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	// pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	// Motorspeed_Control(pwmL,pwmR,pwmB);
	if(uart_flag == 1)
	{
		uart_flag = 0;
		 box_xoutput = box_pid(&bx_pid,80,box_x);
		 box_youtput = box_pid(&by_pid,45,box_sqrtw);//50
	}
	float vl = (box_youtput - 1.0*box_xoutput  - 1.0*Gyro_pid(&gyro_pid,0,wc)) ;
	float vr = (-box_youtput - 1.0*box_xoutput  - 1.0*Gyro_pid(&gyro_pid,0,wc)) ;
	float vb = (1.0*box_xoutput*2.0f  - 1.0*Gyro_pid(&gyro_pid,0,wc) ); 
	pwmL = (int)Incremental_pid(&pidL,vl,encoder_left);
	pwmR = (int)Incremental_pid(&pidR,vr,encoder_right);
	pwmB = (int)Incremental_pid(&pidB,vb,encoder_back);
	Motorspeed_Control(pwmL,pwmR,pwmB);
}


void car_run(void)
{
	if(box_type == BOX_NONE)
	{
		PatrolTheLine();

	}
	else if(box_type == BOX_FIND)
	{	
		if(stop_flag == false)
		{
			//BoxfindControl();
			pos_correct_control();
		}
		else
		{
			if(classifyopen_flag == false)
				BoxfindControl();
			if(keep_cnt_flag == true)
			{
				keep_cnt++;
			}
			if(classifyopen_flag == true)
			{
				stop_control();
			}
		}
	}
	else if(box_type == BOX_MOVE)
	{	
		
			BoxmoveControl();
	}
	else if(box_type == BOX_PUSH)
	{
		if(push_dis_flag == true)
			push_dis += current_front_speed;
		if(push_dis >= 10000) //10000
			{
				push_dis = 0;
				push_dis_flag = false;
				isout_allow_flag = true;
			}
		if(push_cnt_flag == true)
			push_cnt++;
		else
			push_cnt = 0;
		BoxpushControl();
	}
	else if(box_type == BOX_FINDWAY1)
	{
		Boxfindway1Control();
	}
	else if(box_type == BOX_FINDWAY2)
	{
		Boxfindway2Control();
	}
}