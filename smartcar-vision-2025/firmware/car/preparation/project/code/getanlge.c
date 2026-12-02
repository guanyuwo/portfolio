#include "getangle.h"

int gz,gx,gy;
float q0 = 1,q1 = 0,q2 = 0,q3 = 0;
float yaw; 
float gyro_yaw;
float gyro_pitch;
float gyro_roll;   
float kp = 10.5;   
float ki = 0;
float I_ex, I_ey, I_ez;
float vx, vy, vz;
float ex, ey, ez;
float acc_x;
float acc_y;
float acc_z;
float ax;
float ay;
float az;

void angle_strict(float* yaw)
{
	if (*yaw > 360) 
    {      

        *yaw -= 360;

    } 
    else if (*yaw < 0) 
    {

        *yaw += 360;
    }      
}

void Quaternary_to_yaw(void)
{  
     gz = (int)((imu660ra_gyro_z+3)/10)*10;
     gx = (int)((imu660ra_gyro_x+1)/10)*10;
     gy = (int)((imu660ra_gyro_y+1)/10)*10;
     gyro_yaw = gz/16.4/180*3.14159;
     gyro_pitch = gy/16.4/180*3.14159;
     gyro_roll = gx/16.4/180*3.14159;
    //  gyro_pitch = (float)imu660ra_gyro_y/16.4/180*3.14159;
    //  gyro_roll = (float)imu660ra_gyro_x/16.4/180*3.14159;
    //  gyro_yaw = (float)imu660ra_gyro_z/16.4/180*3.14159;
    // gyro_pitch = (float)imu660ra_gyro_x/16.4/180*3.14159;
    // gyro_roll = (float)imu660ra_gyro_y/16.4/180*3.14159;
    acc_x = imu660ra_acc_x/4096.0;
    acc_y = imu660ra_acc_y/4096.0;
    acc_z = imu660ra_acc_z/4096.0;
    ax = acc_x/sqrt(acc_x*acc_x+acc_y*acc_y+acc_z*acc_z);
    ay = acc_y/sqrt(acc_x*acc_x+acc_y*acc_y+acc_z*acc_z);
    az = acc_z/sqrt(acc_x*acc_x+acc_y*acc_y+acc_z*acc_z);

    
    if(q3 != 0 && q2 != 0 && q1 != 0 && q0 != 1)
     {
        vx = 2 * (q1 * q3 - q0 * q2);
        vy = 2 * (q0 * q1 + q2 * q3);
        vz = 1 - 2*(q1 * q1 + q2 * q2);
        ex = (ay * vz - az * vy);
        ey = (az * vx - ax * vz);
        ez = (ax * vy - ay * vx);
        // I_ex += 0.005 * ex;   
        // I_ey += 0.005 * ey;
        // I_ez += 0.005 * ez;
        gyro_roll = gyro_roll + kp * ex;
        gyro_pitch = gyro_pitch + kp * ey;
        //gyro_yaw = gyro_yaw + kp * ez;
     }

    // gyro_roll = gyro_roll;
    // gyro_pitch = gyro_pitch;
    // gyro_yaw = gyro_yaw;
    
    q0 = q0 + (-q1*gyro_roll - q2*gyro_pitch - q3*gyro_yaw)*0.005f*0.5f;
    q1 = q1 + (q0*gyro_roll + q2*gyro_yaw - q3*gyro_pitch)*0.005f*0.5f;
    q2 = q2 + (q0*gyro_pitch - q1*gyro_yaw + q3*gyro_roll)*0.005f*0.5f;
    q3 = q3 + (q0*gyro_yaw + q1*gyro_pitch - q2*gyro_roll)*0.005f*0.5f;

    q0 = q0/sqrt(q0*q0+q1*q1+q2*q2+q3*q3);
    q1 = q1/sqrt(q0*q0+q1*q1+q2*q2+q3*q3);
    q2 = q2/sqrt(q0*q0+q1*q1+q2*q2+q3*q3);
    q3 = q3/sqrt(q0*q0+q1*q1+q2*q2+q3*q3);

    yaw = -atan2f(2*(q0*q3+q1*q2),1-2*(q2*q2+q3*q3))*180/3.14159;
	angle_strict(&yaw);

}