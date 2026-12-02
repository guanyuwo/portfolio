#ifndef _PID_H_
#define _PID_H_

#include "zf_common_headfile.h"
typedef struct {
    float kp; 
    float ki; 
    float e; 
    float pre_e;  	
	float output;
} Incrementalpid_typedef;


typedef struct {
    float max_kp; 
	float mid_kp;
	float min_kp;
	float kp;
    float kd; 
    float ki;
    float e; 
    float pre_e;  
    float plus_e;
	float max_e;
	float min_e;
	float output;
} Positionpid_typedef;

extern Incrementalpid_typedef pidL;
extern Incrementalpid_typedef pidR;
extern Incrementalpid_typedef pidB;
extern Positionpid_typedef pos_pid;
extern Positionpid_typedef gyro_pid;
extern Positionpid_typedef bx_pid;
extern Positionpid_typedef by_pid;
extern float kp2;//0.05 0.02
extern float gkd;//2.5
void PID_Init(void);
float Incremental_pid(Incrementalpid_typedef *pid,float tar,float cur);
float Position_pid(Positionpid_typedef *pid,float tar,float cur);
float Gyro_pid(Positionpid_typedef *pid,float tar,float cur);
float box_pid(Positionpid_typedef *pid,float tar,float cur);
float calc_wc_blended(float error_deg, float speed, float dx, float dn);
#endif