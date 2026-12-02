#include "image.h"

void draw_point(float x,float y,const uint16 color)
{
    if(x < MT9V03X_W - 1)  
    {
        ips200_draw_point(x+1,y,color);
        if(y < MT9V03X_H - 1)
            ips200_draw_point(x+1,y+1,color);
        if(y > 0)
            ips200_draw_point(x+1,y-1,color);
    }
    if(x > 0)
    {
        ips200_draw_point(x-1,y,color);
        if(y < MT9V03X_H - 1)
            ips200_draw_point(x-1,y+1,color);
        if(y > 0)
            ips200_draw_point(x-1,y-1,color);
    }
    ips200_draw_point(x,y,color);
    if(y < MT9V03X_H - 1)
        ips200_draw_point(x,y+1,color);
    if(y > 0)
        ips200_draw_point(x,y-1,color);
}
void draw_line(int x,int y, float image[][2],int num, uint16 color)
{
    for(int i = 0; i < num; i++)
    {
        draw_point(x+image[i][0],y+image[i][1],color);
    }
}

void show_val(void)
{

    // sprintf(string,"%d  %d             ",longest_col,longest_col1);
	// ips200_show_string(8*0,16*0,string);
    // sprintf(string,"%d  %d             ",leftline_num,rightline_num);
	// ips200_show_string(8*0,16*1,string);
    // sprintf(string,"%d  %d             ",leftline_num,rightline_num);
	// ips200_show_string(8*0,16*2,string);
 


    // if(FLleft_found)
    //     ips200_show_int(0,16*18,1,1);
    // else
    //     ips200_show_int(0,16*18,0,1);
    
    // if(FLright_found)
    //     ips200_show_int(8*2,16*18,1,1);
    // else
    //     ips200_show_int(8*2,16*18,0,1);

    // ips200_show_int(8*4,16*19,FLleft_point,3);
    // ips200_show_int(8*8,16*19,FLright_point,3);

    
    // ips200_show_int(8*12,16*8,sleftline_num,3);
    // ips200_show_int(8*16,16*8,srightline_num,3);

    // ips200_show_int(8*12,16*8,far_y1,3);
    // ips200_show_int(8*16,16*8,far_y2,3);
    //ips200_show_int(0,16*9,midlineL_num,3);
    ips200_show_int(0,16*0,wc,3);
    ips200_show_int(8*0,16*19,circle_type,5);
    ips200_show_int(8*8,16*18,sleftline_num,3);
    ips200_show_int(8*12,16*18,srightline_num,3);
    //ips200_show_int(8*8,16*19,Fsleftline_num,3);
    //ips200_show_int(8*12,16*19,Fsrightline_num,3);
    if(track_type == TRACK_LEFT)
    ips200_show_int(8*12,16*8,0,1);
    if(track_type == TRACK_RIGHT)
    ips200_show_int(8*12,16*8,1,1);

}


//void mask_zebra_area(uint8_t binary_image[][MT9V03X_W], int y_start, int y_end, int x_start, int x_end);
//bool detect_zebra_area(uint8_t binary_image[][MT9V03X_W], int* y_start, int* y_end, int* x_start, int* x_end);
int find_zebra = 0;
int zebra_cnt = 0;
float zebra_distance = 0;
void  int_zerbra(void)
{
    if(find_zebra)
        zebra_distance += current_front_speed;
    if(zebra_distance >= 15000)
    {
        zebra_distance = 0;
        find_zebra = 0;
        zebra_cnt++;
    }
}
AT_ITCM_SECTION_INIT(void image_process(void))
{
     int zebra_y_start, zebra_y_end;
     int zebra_x_start, zebra_x_end;
     int test = 0;
    /** 二值化 */
    BlockotsuThreshold((uint8 *)mt9v03x_image, 0, 0, MT9V03X_W, 110);
    // BlockotsuThreshold((uint8 *)mt9v03x_image, 0, 0, MT9V03X_W, 40);
    // BlockotsuThreshold((uint8 *)mt9v03x_image, 0, 40, MT9V03X_W, 80);
    // BlockotsuThreshold((uint8 *)mt9v03x_image, 0, 80, MT9V03X_W, 120);
       /* 屏蔽斑马线*/
    if(box_type == BOX_NONE)    
    if (detect_zebra_area(binary_image, &zebra_y_start, &zebra_y_end, &zebra_x_start, &zebra_x_end))
    {
        //mask_zebra_area(binary_image, zebra_y_start, zebra_y_end, zebra_x_start, zebra_x_end);
        find_zebra = 1;
        //test = 1;
    }
    //ips200_show_int(8*0,16*17,zebra_cnt,1);
    // ips200_show_int(8*0,16*19,find_zebra,1);
    /** 逆透视 */
    if(BinaryImageFlag)
    Get_Inverse_Perspective_Image(binary_image, inverse_image);


    /** 找边线 */
    find_line(binary_image);
    /** 找角点 */
    find_corners();
    box_process();
    // /** 巡线判断 */
    if(box_w < 250)
    {
        if (sleftline_num < srightline_num / 2 && sleftline_num < 40) 
        track_type = TRACK_RIGHT;

        else if (srightline_num < sleftline_num / 2 && srightline_num < 40) 
                    track_type = TRACK_LEFT;

            else if (sleftline_num < 20 && srightline_num > sleftline_num) 
                    track_type = TRACK_RIGHT;

                else if (srightline_num < 20 && sleftline_num > srightline_num) 
                            track_type = TRACK_LEFT;
    }
    else
    {
          
            if(Lleftout_found)
            track_type = TRACK_RIGHT;
            else if(Lrightout_found)
            track_type = TRACK_LEFT;
            else if(sleftline_num > 40 && srightline_num > 40)
            {
                  double var0 = 0;
                    double var1 = 0;
                    cal_angles_rate(sleftline,sleftline_num,leftangle,WINDOWSIZE*2);// 左边线角度变化率
                    cal_angles_rate(srightline,srightline_num,rightangle,WINDOWSIZE*2);// 右边线角度变化率
                    var0 = calculate_variance(leftangle,sleftline_num);
                    var1 = calculate_variance(rightangle,srightline_num);
                    if(var0 <= var1)
                    {
                        track_type = TRACK_LEFT;
                    }
                    else
                    {
                        track_type = TRACK_RIGHT;
                    }
            }
            else
            {
                  if (sleftline_num < srightline_num / 2 && sleftline_num < 40) 
                    track_type = TRACK_RIGHT;

                    else if (srightline_num < sleftline_num / 2 && srightline_num < 40) 
                                track_type = TRACK_LEFT;

                        else if (sleftline_num < 20 && srightline_num > sleftline_num) 
                                track_type = TRACK_RIGHT;

                            else if (srightline_num < 20 && sleftline_num > srightline_num) 
                                        track_type = TRACK_LEFT;
            }
    }
    if(Lleftout_found) midlineL_num = sleftline_num = Lleftout_point;
    if(Lrightout_found) midlineR_num = srightline_num = Lrightout_point;  
	if(box_type == BOX_NONE && find_zebra == 0)
	{
		/** 十字判断 */
		cross_process();
		/** 环岛判断 */
		circle_process();
	}

    // ips200_show_int(0,0,Lleftout_found,1);
    // ips200_show_int(0,16,Lrightout_found,1);
    /** 中线 */
    if(cross_type != CROSS_IN)
    {

		if(track_type == TRACK_LEFT)
		{
			midline = midlineL;
			midline_num = sleftline_num;
		}
		else if(track_type == TRACK_RIGHT)
		{
			midline = midlineR;
			midline_num = srightline_num;
		}
    }

    else
    {
		if(cross_type == CROSS_IN) 
		{
            if(FLleftout_found) FmidlineL_num = Fsleftline_num = FLleftout_point;
            if(FLrightout_found) FmidlineR_num = Fsrightline_num = FLrightout_point;  
			if(track_type == TRACK_LEFT)
			{
			   
					track_left_line(Fsleftline + FLleft_point,FmidlineL,Fsleftline_num - FLleft_point,pixel_per_cm*(ROADWIDTH/2),3);
					midline = FmidlineL;
					midline_num = Fsleftline_num - FLleft_point;
			}

			else if(track_type == TRACK_RIGHT)
			{
				track_right_line(Fsrightline + FLright_point,FmidlineR,Fsrightline_num - FLright_point,pixel_per_cm*(ROADWIDTH/2),3);
				midline = FmidlineR;
				midline_num = Fsrightline_num - FLright_point;
			}
		}
    }
	


    /** 纯跟踪 **/
    float cx = map_x_direct[MT9V03X_H - 5 ][MT9V03X_W  / 2 ];
    float cy = map_y_direct[MT9V03X_H - 5 ][MT9V03X_W  / 2 ]; 
    
    float min_dist = 1e10;
    int begin_id = -1;
    for (int i = 0; i < midline_num; i++) 
    {
        float dx = midline[i][0] - cx;
        float dy = midline[i][1] - cy;
        float dist = sqrt(dx * dx + dy * dy);
        if (dist < min_dist) 
        {
            min_dist = dist;
            begin_id = i;
        }
    }
    // 有点
    if (begin_id >= 0 && midline_num - begin_id >= 3) 
    {
        // 中线归一化
        midline[begin_id][0] = cx;
        midline[begin_id][1] = cy;
        Nmidline_num = sizeof(Nmidline) / sizeof(Nmidline[0]);
        resample_line(midline + begin_id, Nmidline, midline_num - begin_id, &Nmidline_num, pixel_per_cm*resample_distance);

     
    
                   // 预锚点
        
        // if(circle_type == CIRCLE_LEFT_BEGIN || circle_type == CIRCLE_RIGHT_BEGIN || circle_type == CIRCLE_LEFT_OUT || circle_type == CIRCLE_RIGHT_OUT)
        //     aim_idx = clip(aim_distance, 0, Nmidline_num - 1);
        // else
        // {
        aim_idx = clip(aim_distance, 0, Nmidline_num - 1);
        //}

        float dx = Nmidline[aim_idx][0] - cx;
        float dy = cy - Nmidline[aim_idx][1];
        float dn = sqrt(dx * dx + dy * dy);
        float error = -atan2f(dx, dy) * 180 / PI;
        float angle_abs = fabs(error);  // error 已经是目标角度偏差
       

        zf_assert(!isnan(error));
        //ips200_show_float(8*0,16*18,error,3,1);
        if(dx == 0)
            wc = 0;
        else
            {
               wc = calc_wc_blended(error, SetSpeed, dx, dn);
            }
			if(is_start_track<100)
				is_start_track ++;
    }
    else 
    {
        wc = 0;
        Nmidline_num = 0;
    }  
    
    //show_val();
    if(GreyImageFlag)
    {
        ips200_displayimage03x(0, 0, (const uint8 *)mt9v03x_image, 188, 120);
    }
    if(BinaryImageFlag)
    {
        ips200_displayimage03x(0, 0, (const uint8 *)inverse_image, 188, 120);
    //    ips200_displayimage03x(0, 160, (const uint8 *)mt9v03x_image, 188, 120);
        // // ips200_displayimage03x(0, 0, (const uint8 *)binary_image, 188, 120);//16*8
        // // draw_line(0,0,(float(*)[2])leftline,leftline_num,RGB565_BLUE);
        // // draw_line(0,0,(float(*)[2])rightline,rightline_num,RGB565_RED);
        if(cross_type != CROSS_IN)
        {
            draw_line(0,0,sleftline,sleftline_num,RGB565_BLUE);
            draw_line(0,0,srightline,srightline_num,RGB565_RED);
        }
        else if(cross_type == CROSS_IN)
        {
            draw_line(0,0,Fsleftline,Fsleftline_num,RGB565_CYAN);
            draw_line(0,0,Fsrightline,Fsrightline_num,RGB565_YELLOW);
        }

        draw_line(0,0,Nmidline,Nmidline_num,RGB565_GREEN);
        // draw_point(map_x_direct[far_y11][far_x11],map_y_direct[far_y11][far_x11],RGB565_RED);
        // draw_point(map_x_direct[far_y22][far_x22],map_y_direct[far_y22][far_x22],RGB565_RED);
        draw_point(cx,cy,RGB565_RED);
        draw_point(Nmidline[aim_idx][0],Nmidline[aim_idx][1],RGB565_BLUE);
    }
       // ips200_show_int(8*0,16*18,cross_type,1);
        // ips200_displayimage03x(0, 0, (const uint8 *)binary_image, 188, 120);
        // for(int i = 0; i < MT9V03X_H; i++)
        // {
        //     draw_point(longest_col,i,RGB565_RED);
        // }
        // for(int i = 0; i < MT9V03X_H; i++)
        // {
        //     draw_point(longest_col1,i,RGB565_BLUE);
        // }
        // draw_line(0,0,(float(*)[2])leftline,leftline_num,RGB565_CYAN);
        // draw_line(0,0,(float(*)[2])rightline,rightline_num,RGB565_YELLOW);

        // ips200_show_int(8*5,16*18,track_type,1);

        // ips200_show_int(8*10,16*18,leftline_num,3);
        // ips200_show_int(8*14,16*18,rightline_num,3);

        //  ips200_show_int(8*10,16*19,sleftline_num,3);
        //  ips200_show_int(8*14,16*19,srightline_num,3); 
        //  ips200_displayimage03x(0, 160, (const uint8 *)inverse_image, 188, 120);
        //   if(cross_type != CROSS_IN)
        // {
        //     draw_line(0,160,sleftline,sleftline_num,RGB565_BLUE);
        //     draw_line(0,160,srightline,srightline_num,RGB565_RED);
        // }
        // else if(cross_type == CROSS_IN)
        // {
        //     draw_line(0,160,Fsleftline,Fsleftline_num,RGB565_CYAN);
        //     draw_line(0,160,Fsrightline,Fsrightline_num,RGB565_YELLOW);
        // }

        // draw_line(0,160,Nmidline,Nmidline_num,RGB565_GREEN);

    // draw_point(Fsleftline[FLleft_point][0],Fsleftline[FLleft_point][1],RGB565_BLUE);
    // draw_point(Fsrightline[FLright_point][0],Fsrightline[FLright_point][1],RGB565_BLUE);
    
    
}


