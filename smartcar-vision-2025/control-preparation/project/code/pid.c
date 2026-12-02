#include "pid.h"

Incrementalpid_typedef pidL;
Incrementalpid_typedef pidR;
Incrementalpid_typedef pidB;

Positionpid_typedef pos_pid;
Positionpid_typedef gyro_pid;
Positionpid_typedef bx_pid;
Positionpid_typedef by_pid;

	float kp2 = 0.025;//0.05 0.02
	float gkd = 3.0;//2.5
void PID_Init(void) 
{
	pidL.ki = 2.45f;//1.8 30  3.8 40   2.5 35  2.35 35 2.75 25   2.35 32
	pidL.kp = 22.0f;
	pidL.e  = 0;
	pidL.pre_e = 0;
	pidL.output = 0;
		
	pidR.ki = 2.45f;
	pidR.kp = 22.0f;
	pidR.e = 0;
	pidR.pre_e = 0;
	pidR.output = 0;
	
	pidB.ki = 2.45f;
	pidB.kp = 22.0f;
	pidB.e = 0;
	pidB.pre_e = 0;
	pidB.output = 0;

	pos_pid.kp = 3.0; //2.0
	pos_pid.kd = 35.0;//30
	pos_pid.ki = 0.0015;//0.0015
	pos_pid.e = 0;
	pos_pid.pre_e = 0;
	pos_pid.output = 0;

	gyro_pid.kp = 4.5;//5.0 4.0        3.8  3.5  3.5  2.0
	
	gyro_pid.kd = 30.0;//50 40 35      35   50   35     30
	gyro_pid.e = 0;
	gyro_pid.pre_e = 0;
	gyro_pid.output = 0;


	//bx_pid.ki = 0.0010;
	bx_pid.max_kp = 5;
	bx_pid.mid_kp = 0.35;
	bx_pid.min_kp = 0.1;
	bx_pid.max_e = 5;
	bx_pid.min_e = 10;


	bx_pid.kp = 0.35;  // 0.35
	bx_pid.kd = 0.175; //0.175
	bx_pid.e = 0;
	bx_pid.pre_e = 0;
	bx_pid.output = 0;


	// by_pid.kp = 0.35; //0.01
	// //by_pid.ki = 0.0015;
	// by_pid.max_kp = 1.2;
	// by_pid.mid_kp = 0.8;
	// by_pid.min_kp = 0.5;
	// by_pid.max_e = 10;
	// by_pid.min_e = 5;
	// by_pid.kd = 0.175; //0.01
	// by_pid.e = 0;
	// by_pid.pre_e = 0;
	// by_pid.output = 0;
	

	//by_pid.ki = 0.0015;
	by_pid.max_kp = 1.2;
	by_pid.mid_kp = 0.8;
	by_pid.min_kp = 0.5;
	by_pid.max_e = 500;
	by_pid.min_e = 5;
	by_pid.kp = 1.5; //0.015
	by_pid.kd = 3; //0.015
	by_pid.e = 0;
	by_pid.pre_e = 0;
	by_pid.output = 0;
	
}


#define KP_ANGLE   0.2f
#define KD_ANGLE   0.05f
#define WC_LIMIT   100.0f

#define BLEND_SPEED_MIN   50.0f    // 起始混合速度
#define BLEND_SPEED_MAX   250.0f   // 最大混合速度（全权给曲率控制）

float calc_wc_blended(float error_deg, float speed, float dx, float dn)
{
    // ---------- 1. 角度误差控制部分 ----------
    static float prev_error = 0.0f;
    float error_d = error_deg - prev_error;
    prev_error = error_deg;

    float wc_angle = -(KP_ANGLE * error_deg + KD_ANGLE * error_d);

    // ---------- 2. 纯跟踪曲率控制部分 ----------
    float wc_curvature = 0.0f;
    if (fabsf(dx) > 1e-3f) 
	{
        float R = dn * dn / (2.0f * dx);
        wc_curvature = speed / R;
    }

    // ---------- 3. 速度融合因子 ----------
    float alpha = (speed - BLEND_SPEED_MIN) / (BLEND_SPEED_MAX - BLEND_SPEED_MIN);
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    // ---------- 4. 加权融合 ----------
    float wc = (1.0f - alpha) * wc_angle + alpha * wc_curvature;

    // ---------- 5. 限幅 ----------
    if (wc > WC_LIMIT)  wc = WC_LIMIT;
    if (wc < -WC_LIMIT) wc = -WC_LIMIT;

    return wc;
}

float calc_wc_angle_control(float error_deg)
{
    static float prev_error = 0.0f;
    
    // D 项
    float diff = error_deg - prev_error;
    prev_error = error_deg;

    // 角速度计算（单位：rad/s）
    float wc = KP_ANGLE * error_deg + KD_ANGLE * diff;

    // 限幅
    if (wc > WC_LIMIT)  wc = WC_LIMIT;
    if (wc < -WC_LIMIT) wc = -WC_LIMIT;

    return wc;
}
float Incremental_pid(Incrementalpid_typedef *pid,float tar,float cur) 
{
    pid->e = tar - cur;
	
    pid->output += (pid->ki * pid->e + pid->kp * (pid->e - pid->pre_e));
	pid->pre_e = pid->e;
    if (pid->output > 8000)  pid->output = 8000;
	if (pid->output < -8000) pid->output = -8000;
    return pid->output;
}

float Position_pid(Positionpid_typedef *pid,float tar,float cur) 
{
	static float plus;
    pid->e = tar - cur;
	if(pid->e<-180) pid->e += 360;
	if(pid->e>180) pid->e -= 360;
	
    if(pid->e<10 && pid->e>-10)
	{	
	 	plus += pid->e;
	 	pid->output =pid->kp * pid->e + pid->ki * plus + pid->kd * (pid->e - pid->pre_e);
	}
	else
	{
		plus = 0;
		pid->output = pid->kp * pid->e + pid->kd * (pid->e - pid->pre_e);
	}
	pid->pre_e = pid->e;
	if (pid->output > 100)  pid->output = 100;
	if (pid->output < -100) pid->output = -100;
    return pid->output;
}

float gyro[3] = {0};
float Gyro_pid(Positionpid_typedef *pid,float tar,float cur) 
{

	static float plus;
	static float output_old;
	float a = 0;
	
	gyro[2] = gyro[1];
	gyro[1] = gyro[0];
	gyro[0] = gyro_yaw;

	float gyro_yaw_use = 0.8 * gyro[0] + 0.15 * gyro[1] + 0.05 * gyro[2];
	pid->e = tar - cur;
	// if(pid->e<1 && pid->e>-1)
	// {	
	// 	plus += pid->e;
	// 	pid->output =kp2* fabs(pid->e*pid->e) + pid->kp * pid->e + pid->kd * (pid->e - pid->pre_e) - gkd * gyro_yaw ;
	// }
	// else
	// {
	// 	plus = 0;

	pid->output =(1 - a)*(kp2* fabs(pid->e)*pid->e + pid->kp * pid->e + pid->kd * (pid->e - pid->pre_e) - gkd * gyro_yaw_use) + a * output_old;
	output_old = pid->output;
	//}
	pid->pre_e = pid->e;
	if (pid->output > 150)  pid->output = 150;
	if (pid->output < -150) pid->output = -150;
	return pid->output;
}

float box_pid(Positionpid_typedef *pid,float tar,float cur) 
{
	
		static float plus;
		pid->e = tar - cur;
		// if(cur > 3000)
		// if(pid->e<pid->max_e && pid->e>-pid->max_e)
		// {	
		// 	pid->e = 0;
		// 	// plus += pid->e;
		// 	// pid->output =pid->kp * pid->e + pid->ki * plus + pid->kd * (pid->e - pid->pre_e);
		// }
		// else
		// {
		// 	plus = 0;
		pid->output = pid->kp * pid->e + pid->kd * (pid->e - pid->pre_e);
		//}

		pid->pre_e = pid->e;
		if (pid->output > 100)  pid->output = 100;
		if (pid->output < -100) pid->output = -100;
		return pid->output;
}

//	if(pid->e > pid->max_e || pid->e < -pid->max_e)
//		pid->kp = pid->max_kp;
//	else if(pid->e > pid->min_e || pid->e < -pid->min_e)
//		pid->kp = pid->mid_kp;
//	else 
//		pid->kp = pid->min_kp;
//    pid->output = pid->kp * pid->e + pid->kd * (pid->e - pid->pre_e);