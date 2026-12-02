#ifndef _MOTOR_H_
#define _MOTOR_H_

#include "zf_common_headfile.h"

void Motor_Init(void);
void Motorspeed_Control(int dutyL,int dutyR,int dutyB);
void Encoder_Init(void);
void Encoder_Read(void);
void motor_control(float angle,float speed, float orientation);
void PatrolTheLine(void);
void BoxfindControl(void);
void BoxmoveControl(void);
void car_run(void);
extern int encoder_left;
extern int encoder_right;
extern int encoder_back;
extern int pwmL;
extern int pwmR;
extern int pwmB;
extern int SetSpeed;
extern int nor_speed;
extern float current_front_speed;
#endif