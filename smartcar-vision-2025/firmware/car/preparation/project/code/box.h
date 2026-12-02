#ifndef _BOX_H_
#define _BOX_H_
#include "zf_common_headfile.h"

void box_process(void);
void int_box_distance(void);
void parse_uart_frame_simple(void);
void show_classify_data(void);
float calculate_variance(float arr[], int n) ;
void get_box_data(void);
#endif