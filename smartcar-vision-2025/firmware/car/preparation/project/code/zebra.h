#ifndef _ZEBRA_H_
#define _ZEBRA_H_
#include "zf_common_headfile.h"

void mask_zebra_area(uint8_t binary_image[][MT9V03X_W], int y_start, int y_end, int x_start, int x_end);
bool detect_zebra_area(uint8_t binary_image[][MT9V03X_W], int* y_start, int* y_end, int* x_start, int* x_end);

#endif