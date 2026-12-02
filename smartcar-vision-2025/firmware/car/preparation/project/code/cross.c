#include "cross.h"
/*************************************************************************************
 * @brief  十字积分距离
 * @param  无
 * @return 无
 ************************************************************************************/
void int_cross_distance(void)
{
    if(int_cross_disflag)
    {
        cross_distance += current_front_speed;
    }
    if(cross_distance >= 30000)
    {
        int_cross_disflag = false;
        cross_distance = 0;
    }
}
/*************************************************************************************
 * @brief  十字远线赛道边线处理
 * @param  image: 输入图像数据
 * @bug    改了找起始点的办法，改了找远线搜线的最远距离0--》20
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void find_far_line(void))
{
    bool white_found = false;
    int far_x1 = clip(cross_cornerL_x,15,cross_cornerL_x),far_y1 = 70;//15,MT9V03X_H-60
    int far_x2 = clip(cross_cornerR_x,cross_cornerR_x,172),far_y2 = 70;//172,MT9V03X_H-60;

    if(binary_image[far_y1][far_x1] == 255)
    {
        for (; far_y1 > 20; far_y1--) //STOPLINE
        {
            if (binary_image[far_y1][far_x1] == 255) { white_found = true;}
            if ((binary_image[far_y1][far_x1] == 0 && (white_found)))
            {
                break;
            }
        }
        white_found = false;
        if(binary_image[far_y1+1][far_x1] == 255)
        {
            lefthand_search_line(binary_image,far_x1,far_y1+1,Fleftline,&Fleftline_num,20);
            if(Fleftline_num>120) Fleftline_num = 120;
        }
        else
            Fleftline_num = 0;
    }
    else
    {
        Fleftline_num = 0;
    }

    if(binary_image[far_y2][far_x2] == 255)
    {
        for (; far_y2 > 20; far_y2--) 
        {
            if (binary_image[far_y2][far_x2] == 255) { white_found = true; }
            if (binary_image[far_y2][far_x2] == 0 && (white_found) )
            {
                break;
            }
        }
        white_found = false;
        if(binary_image[far_y2+1][far_x2] == 255)
        {
            righthand_search_line(binary_image,far_x2,far_y2+1,Frightline,&Frightline_num,20);
            if(Frightline_num>120) Frightline_num = 120;
        }
        else
            Frightline_num = 0;
    }
    else
    {
        Frightline_num = 0;
    }
    /* 以下代码的坐标点数量都是Fline_num */
    // uint8 x1 = 0,y1 = 0;
    // uint8 x2 = 0,y2 = 0;
    
    // Find_Start_Point(binary_image,MT9V03X_H-50,&x1,&y1,&x2,&y2);

    // if(L_Is_Found)// 找到起始点
    //     lefthand_search_line(binary_image,x1,y1,Fleftline,&Fleftline_num,STOPLINE);// 左手法找左边线   
    // else
    //     Fleftline_num = 0;
    // if(R_Is_Found)
    //     righthand_search_line(binary_image,x2,y2,Frightline,&Frightline_num,STOPLINE);// 右手法找右边线
    // else
    //     Frightline_num = 0;

    EdgePerspectiveTransform(Fleftline,Fileftline,Fleftline_num);// 左边线透视变换
    EdgePerspectiveTransform(Frightline,Firightline,Frightline_num);// 右边线透视变换

    kernel_filter(Fileftline,Ffleftline,Fleftline_num,WINDOWSIZE);// 左边线滤波
    kernel_filter(Firightline,Ffrightline,Frightline_num,WINDOWSIZE);// 右边线滤波

    /* 以下代码的坐标点数量都是Fsline_num */
    resample_line(Ffleftline,Fsleftline,Fleftline_num,&Fsleftline_num,pixel_per_cm*resample_distance);// 左边线等距采样
    resample_line(Ffrightline,Fsrightline,Frightline_num,&Fsrightline_num,pixel_per_cm*resample_distance);// 右边线等距采样



}
/*************************************************************************************
 * @brief  十字远线赛道角点处理
 * @param  无
 * @return 无
 ************************************************************************************/
AT_ITCM_SECTION_INIT(void find_far_corner(void))
{
    /* 找角点 */
    FLleft_found = FLright_found = false;
    FLleftout_found = FLrightout_found = false;
    cal_angles_rate(Fsleftline,Fsleftline_num,Fleftangle,WINDOWSIZE*2);// 左边线角度变化率
    cal_angles_rate(Fsrightline,Fsrightline_num,Frightangle,WINDOWSIZE*2);// 右边线角度变化率

    non_maximum_suppression(Fleftangle,Ffleftangle,Fsleftline_num,WINDOWSIZE);// 左边线非极大值抑制
    non_maximum_suppression(Frightangle,Ffrightangle,Fsrightline_num,WINDOWSIZE);// 右边线非极大值抑制

    for(int i=0;i<Fsleftline_num;i++)
    {
        if(Ffleftangle[i]==0) continue;
        float lastL = Ffleftangle[clip(i - WINDOWSIZE,0,Fsleftline_num-1)];
        float nextL = Ffleftangle[clip(i + WINDOWSIZE,0,Fsleftline_num-1)];
        float conf  = Ffleftangle[i];

        if(FLleftout_found == false && conf > 60. / 180. * PI  && conf < 170. / 180. * PI )
        {
            FLleftout_found = true;
            FLleftout_point = i;
        }
        if(FLleft_found == false && -70. / 180. * PI > conf && conf > -140. / 180. * PI && i < 20)
        {
            FLleft_point = i;// clip(i+WINDOWSIZE,0,Fsleftline_num-1)
            FLleft_found = true;
        }

        
    }

    for(int i=0;i<Fsrightline_num;i++)
    {
        if(Ffrightangle[i]==0) continue;
        float lastR = Ffrightangle[clip(i - WINDOWSIZE,0,Fsrightline_num-1)];
        float nextR = Ffrightangle[clip(i + WINDOWSIZE,0,Fsrightline_num-1)];
        float conf  = Ffrightangle[i];
        if(FLrightout_found == false && conf < - 60. / 180. * PI  && conf > -170. / 180. * PI )
        {
            FLrightout_found = true;
            FLrightout_point = i;
        }
        if(FLright_found == false && 70. / 180. * PI < conf && conf < 140. / 180. * PI && i < 20)
        {
            FLright_point = i;
            FLright_found = true;
        }
    }
}

/*************************************************************************************
 * @brief  十字状态处理
 * @param  无
 * @return 无
 ************************************************************************************/

AT_ITCM_SECTION_INIT(void cross_process(void))
{   
    bool Xfound = Lleft_found && Lright_found;
    if( cross_type == CROSS_NONE && circle_type == CIRCLE_NONE && int_cross_disflag == false && int_circle_disflag==false  && out_flag == false && int_box2_flag == false)
    {
        FarL_Is_Found = 0;
        FarR_Is_Found = 0;
        if(Xfound)
        {
            cross_type = CROSS_BEGIN;
        }
        else if(Lleft_found && srightline_num<5 && Lleft_point<30)
        {
            cross_type = CROSS_BEGIN_ONE_LEFT;
        }
        else if(Lright_found && sleftline_num<5 && Lright_point<30)
        {
            cross_type = CROSS_BEGIN_ONE_RIGHT;
        }
    }


    if(cross_type == CROSS_BEGIN)
    {
        /** 找到十字，近点截断处理 */
        if(Lleft_found) midlineL_num = sleftline_num = Lleft_point;
        if(Lright_found) midlineR_num = srightline_num = Lright_point;  
        /** 入十字 */
        if (Xfound && (Lright_point<=10 && Lleft_point<=10))
        {
            FarL_Is_Found = 1;
            FarR_Is_Found = 1;
            cross_cornerL_x = map_x[(int)round(sleftline[Lleft_point][1])][(int)round(sleftline[Lleft_point][0])];
            cross_cornerR_x = map_x[(int)round(srightline[Lright_point][1])][(int)round(srightline[Lright_point][0])];
            cross_type = CROSS_IN;
            int_cross_disflag = true;
        }
        else if(Lleft_found && srightline_num<5 && Lleft_point<30)
            cross_type = CROSS_BEGIN_ONE_LEFT;
        else if(Lright_found && sleftline_num<5 && Lright_point<30)
            cross_type = CROSS_BEGIN_ONE_RIGHT;
    }

    else if(cross_type == CROSS_IN)
    {
        aim_distance = 30;
        find_far_line();
        find_far_corner();
        if ((sleftline_num < 1 && srightline_num < 1)) { not_have_line++;}
        if (not_have_line>2 && ((sleftline_num > 10 && srightline_num > 10) || sleftline_num > 30 || srightline_num > 30))      //20--10  
        {
            aim_distance = AIMDIS;
            cross_type = CROSS_NONE;
            not_have_line = 0;
        } 
        if(FarR_Is_Found && FarL_Is_Found)
        {
            if (Fsleftline_num < Fsrightline_num / 2 && Fsleftline_num < 40) 
            track_type = TRACK_RIGHT;

            else if (Fsrightline_num < Fsleftline_num / 2 && Fsrightline_num < 40) 
                        track_type = TRACK_LEFT;

                else if (Fsleftline_num < 20 && Fsrightline_num > Fsleftline_num) 
                        track_type = TRACK_RIGHT;

                    else if (Fsrightline_num < 20 && Fsleftline_num > Fsrightline_num) 
                                track_type = TRACK_LEFT;
        }
        else if(FarL_Is_Found && !FarR_Is_Found)
        {
            track_type = TRACK_LEFT;
        }
        else if(!FarL_Is_Found && FarR_Is_Found)
        {
            track_type = TRACK_RIGHT;
        }
    }
    else if(cross_type == CROSS_BEGIN_ONE_LEFT)
    {

            if(Lleft_found) midlineL_num = sleftline_num = Lleft_point;
            if(Lright_found) midlineR_num = srightline_num = Lright_point;  
            if (Lleft_point<=10)//2--5--10
            {
                 FarL_Is_Found = 1;
                cross_cornerL_x = map_x[(int)round(sleftline[Lleft_point][1])][(int)round(sleftline[Lleft_point][0])] + 10;
                //cross_cornerR_x = map_x[(int)round(srightline[Lright_point][1])][(int)round(srightline[Lright_point][0])];
                cross_type = CROSS_IN;
                int_cross_disflag = true;
            }
    }
    else if(cross_type == CROSS_BEGIN_ONE_RIGHT)
    {

            if(Lright_found) midlineR_num = srightline_num = Lright_point;  
            if(Lleft_found) midlineL_num = sleftline_num = Lleft_point;
            if (Lright_point<=10)
            {
                FarR_Is_Found = 1;
                //cross_cornerL_x = map_x[(int)round(sleftline[Lleft_point][1])][(int)round(sleftline[Lleft_point][0])];
                cross_cornerR_x = map_x[(int)round(srightline[Lright_point][1])][(int)round(srightline[Lright_point][0])] - 10;
                cross_type = CROSS_IN;
                int_cross_disflag = true;
            }
    }
    
}




