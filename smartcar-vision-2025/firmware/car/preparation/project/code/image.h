#ifndef _IMAGE_H_
#define _IMAGE_H_

#include "zf_common_headfile.h"

void image_process(void);
void draw_point(float x,float y,const uint16 color);
void draw_line(int x,int y, float image[][2],int num, uint16 color);
void  int_zerbra(void);
extern int zebra_cnt;
extern int find_zebra;

#endif