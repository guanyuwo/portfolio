#include "circle.h"




/*************************************************************************************
 * @brief  环岛积分距离
 * @param  无
 * @return 无
 * @bug 修改out_flag的大小
 ************************************************************************************/
void int_circle_distance(void)
{
    if(int_circle_disflag)
    {
        circle_distance += current_front_speed;
    }
    if(circle_in_flag)
    {
        circle_in_distance += current_front_speed;
    }
    if(out_flag == true)
    {
        out_distance += current_front_speed;
    }
    if(circle_distance >= 30000)
    {
        int_circle_disflag = false;
        circle_distance = 0;
    }
    if(out_distance >= 20000)
    {
        out_flag = false;
        out_distance = 0;
    }
    if(circle_in_distance >= 3000)
    {
        circle_in_flag = 0 ;
        circle_in_distance = 0;
    }
}
/*

1.删了int_circle_disflag好像没有影响，试试，改成out_flag

*/
void circle_process(void)
{
    //ips200_show_int(8*0,16*3,circle_type,2);
	if (cross_type == CROSS_NONE && circle_type == CIRCLE_NONE && Lleft_found && Lleft_point < 20 && !Lright_found && is_rightstraight && out_flag == false && int_cross_disflag == false && box_w <= 200 && int_box2_flag == false) 
    {
        circle_type = CIRCLE_LEFT_BEGIN;
    }
    else if (cross_type == CROSS_NONE && circle_type == CIRCLE_NONE && !Lleft_found && Lright_point < 20 && Lright_found && is_leftstraight && out_flag == false && int_cross_disflag == false && box_w <= 200 && int_box2_flag == false) 
    {
        circle_type = CIRCLE_RIGHT_BEGIN;
    }

    if(circle_type == CIRCLE_LEFT_BEGIN) 
    {
        track_type = TRACK_RIGHT;
        if(Lleft_found && Lright_found)
        {
            circle_type = CIRCLE_NONE;
            int_circle_disflag = true;
        }
        //先丢左线后有线
        if (sleftline_num < 2) { none_left_line++; }
        if (none_left_line > 6) 
        {

                circle_type = CIRCLE_LEFT_IN;
                none_left_line = 0;
				int_circle_disflag = true;
                circle_yaw = yaw -110;
                angle_strict(&circle_yaw);
        }
    } 
    else if(circle_type == CIRCLE_LEFT_IN)
    {
            float minyaw = circle_yaw-10;
			float maxyaw = circle_yaw+10;
			if(minyaw < 0 || maxyaw > 360)
			{
				angle_strict(&minyaw);
				angle_strict(&maxyaw);
				if((sleftline_num > 5 || srightline_num > 5)  && (yaw <= maxyaw || yaw >= minyaw) && (!Lleft_found  && !Lright_found))
				{
                    circle_type = CIRCLE_LEFT_RUNNING;
                    aim_distance = 30;
				}
			}
			else
			{
				if((sleftline_num > 5 || srightline_num > 5)  && (yaw <= maxyaw && yaw >= minyaw)&& (!Lleft_found  && !Lright_found))
				{
                    circle_type = CIRCLE_LEFT_RUNNING;
                    aim_distance = 30;
				}
			}
    }
    else if(circle_type == CIRCLE_LEFT_RUNNING)
    {
        if (Lleft_found && box_w <= 400 && int_circle_disflag == false) 
		{
            
            aim_distance = clip(Nmidline_num-40,40,Nmidline_num-40);
            circle_type = CIRCLE_LEFT_OUT;
        }
    }
	else if(circle_type == CIRCLE_LEFT_OUT)
	{
        track_type = TRACK_LEFT;
        if(sleftline_num > 1)
		    track_type = TRACK_LEFT;
        else if(srightline_num > 40)
		    track_type = TRACK_RIGHT;

		if (!Lleft_found  && !Lright_found && (sleftline_num > 30 && srightline_num > 30))
        {
            circle_type = CIRCLE_NONE;
            out_flag = true;
            aim_distance = AIMDIS;
        }	
	}


    if(circle_type == CIRCLE_RIGHT_BEGIN) 
    {
        track_type = TRACK_LEFT;
        if(Lleft_found && Lright_found)
        {
            circle_type = CIRCLE_NONE;
            int_circle_disflag = true;
        }
        //先丢右线后有线
        if (srightline_num < 2) { none_left_line++; }
        if (none_left_line > 6) 
        {
                circle_type = CIRCLE_RIGHT_IN;
                none_left_line = 0;
				int_circle_disflag = true;
                circle_yaw = yaw + 110;
                angle_strict(&circle_yaw);
        }
    } 
    else if(circle_type == CIRCLE_RIGHT_IN)
    {
            float minyaw = circle_yaw-10;
			float maxyaw = circle_yaw+10;
			if(minyaw < 0 || maxyaw > 360)
			{
				angle_strict(&minyaw);
				angle_strict(&maxyaw);
				if((sleftline_num > 5 || srightline_num > 5)  && (yaw <= maxyaw || yaw >= minyaw)&& (!Lleft_found  && !Lright_found))
				{
                    circle_type = CIRCLE_RIGHT_RUNNING;
                    aim_distance = 30;
				}
			}
			else
			{
				if((sleftline_num > 5 || srightline_num > 5)  && (yaw <= maxyaw && yaw >= minyaw)&& (!Lleft_found  && !Lright_found))
				{
                    circle_type = CIRCLE_RIGHT_RUNNING;
                    aim_distance = 30;
				}
			}
    }
    else if(circle_type == CIRCLE_RIGHT_RUNNING)
    {
        if (Lright_found && box_w <= 400 && int_circle_disflag == false) 
		{
            
            aim_distance = clip(Nmidline_num-40,40,Nmidline_num-40);
            circle_type = CIRCLE_RIGHT_OUT;
        }
    }
	else if(circle_type == CIRCLE_RIGHT_OUT)
	{
        track_type = TRACK_RIGHT;
        if(srightline_num>1)
		    track_type = TRACK_RIGHT;
        else if(sleftline_num>40)
            track_type = TRACK_LEFT;
		if (!Lleft_found  && !Lright_found &&(sleftline_num > 30 && srightline_num > 30))
        {
            circle_type = CIRCLE_NONE;
            out_flag = true;
            aim_distance = AIMDIS;
        }	
	}
}

// void circle_process(void)
// {
//     //ips200_show_int(8*0,16*3,circle_type,2);
// 	if (circle_type == CIRCLE_NONE && Lleft_found  && !Lright_found && is_rightstraight && int_circle_disflag==false && int_cross_disflag == false) 
//     {
//         circle_type = CIRCLE_LEFT_BEGIN;
//         int_circle_disflag = true;
       
//         aim_distance = Nmidline_num-1;
//     }
//     else if (circle_type == CIRCLE_NONE && !Lleft_found && Lright_found && is_leftstraight && int_circle_disflag==false && int_cross_disflag == false) 
//     {
//         circle_type = CIRCLE_RIGHT_BEGIN;
//         int_circle_disflag = true;
//         aim_distance = Nmidline_num-1;
//     }

//     if(circle_type == CIRCLE_LEFT_BEGIN) 
//     {
//          track_type = TRACK_LEFT;
//          if(Lleft_found && Lright_found)
//         {
//             circle_type = CIRCLE_NONE;
//             int_circle_disflag = true;
//             aim_distance = AIMDIS;
//         }
//         else if (!Lleft_found  && !Lright_found && (sleftline_num > 20 || srightline_num > 20) && int_circle_disflag==false) 
//         {            
//             aim_distance = AIMDIS;
//             circle_type = CIRCLE_LEFT_RUNNING; 
//         } 
//         // else if(Lleft_found  && Lright_found)
//         // {
//         //      aim_distance = AIMDIS;
//         //      circle_type = CIRCLE_NONE; 
//         // }
//     }
// 	else if(circle_type == CIRCLE_LEFT_RUNNING)
// 	{
//          if (sleftline_num < srightline_num / 2 && sleftline_num < 20) 
//             track_type = TRACK_RIGHT;

// 		else if (srightline_num < sleftline_num / 2 && srightline_num < 40) 
// 					track_type = TRACK_LEFT;

// 			 else if (sleftline_num < 10 && srightline_num > sleftline_num) 
// 					 track_type = TRACK_RIGHT;

// 				  else if (srightline_num < 30 && sleftline_num > srightline_num) 
// 							track_type = TRACK_LEFT;
//         if (Lleft_found && box_w <= 200) 
// 		{
            
//             aim_distance = Nmidline_num-1;
//             circle_type = CIRCLE_LEFT_OUT;
//         }
// 	}
// 	else if(circle_type == CIRCLE_LEFT_OUT)
// 	{
// 		track_type = TRACK_LEFT;
// 		if (!Lleft_found  && !Lright_found && (sleftline_num > 20 && srightline_num > 20))
//         {
//             circle_type = CIRCLE_NONE;
//             int_circle_disflag = true;
//             aim_distance = AIMDIS;
//         }	
// 	}
	


//     if(circle_type == CIRCLE_RIGHT_BEGIN)
//     {
//         track_type = TRACK_RIGHT;
//         //先丢右线后有线
//         if(Lleft_found && Lright_found)
//         {
//             circle_type = CIRCLE_NONE;
//             int_circle_disflag = true;
//             aim_distance = AIMDIS;
//         }
//       else if (!Lleft_found  && !Lright_found && int_circle_disflag==false && (sleftline_num > 20 || srightline_num > 20))
//         {
//             circle_type = CIRCLE_RIGHT_RUNNING;
//             aim_distance = AIMDIS;
//         }
//     }
//     else if(circle_type == CIRCLE_RIGHT_RUNNING )
//     {
//         if (sleftline_num < srightline_num / 2 && sleftline_num < 40) 
//         track_type = TRACK_RIGHT;

// 		else if (srightline_num < sleftline_num / 2 && srightline_num < 20) 
// 					track_type = TRACK_LEFT;

// 			 else if (sleftline_num < 30 && srightline_num > sleftline_num) 
// 					 track_type = TRACK_RIGHT;

// 				  else if (srightline_num < 10 && sleftline_num > srightline_num) 
// 							track_type = TRACK_LEFT;
//     //         if (Fsrightline_num>0)
//     //      track_type = TRACK_RIGHT;
//     //    else
//     //      track_type = TRACK_LEFT;
//         if (Lright_found && box_w <= 200)
//         {
//              track_type = TRACK_RIGHT;
//             aim_distance = Nmidline_num-1;
//             circle_type = CIRCLE_RIGHT_OUT;
//         }
//     }
//     else if(circle_type == CIRCLE_RIGHT_OUT)
//     {
       
//         if (!Lleft_found  && !Lright_found && (sleftline_num > 20 && srightline_num > 20))	
//         {
//             circle_type = CIRCLE_NONE;
//             int_circle_disflag = true;
//             aim_distance = AIMDIS;
//         }
//     } 
// }
// void circle_process(void)
// {
// 	if (cross_type == CROSS_NONE && circle_type == CIRCLE_NONE && Lleft_found  && !Lright_found && is_rightstraight && int_circle_disflag==false && int_cross_disflag == false) 
//     {
//         circle_type = CIRCLE_LEFT_BEGIN;
//     }
//     else if (cross_type == CROSS_NONE && circle_type == CIRCLE_NONE && !Lleft_found && Lright_found && is_leftstraight && int_circle_disflag==false && int_cross_disflag == false) 
//     {
//         circle_type = CIRCLE_RIGHT_BEGIN;
//     }

//     if(circle_type == CIRCLE_LEFT_BEGIN) 
//     {
//         track_type = TRACK_RIGHT;
//         //先丢左线后有线
//         if (sleftline_num < 5) { none_left_line++; }
//         if (sleftline_num > 20 && none_left_line > 2) 
//         {
//             have_left_line++;
//             if (have_left_line > 1) 
//             {
//                 circle_type = CIRCLE_LEFT_IN;
//                 none_left_line = 0;
//                 have_left_line = 0;
// 				int_circle_disflag = true;
//             }
//         }
//     } 
//    //入环，寻内圆左线
//     else if (circle_type == CIRCLE_LEFT_IN) 
//     {
// 		track_type = TRACK_LEFT;
// 		//编码器打表过1/4圆 
// 		 if (int_circle_disflag == false) 
// 		{ 
// 			circle_type = CIRCLE_LEFT_RUNNING; 
// 		}
// 	}
// 	else if(circle_type == CIRCLE_LEFT_RUNNING)
// 	{
//         track_type = TRACK_RIGHT;
//         if (Lright_found) srightline_num = midlineR_num = Lright_point;
//         //外环拐点(右L点)
//         if (Lright_found && Lright_point < 50) 
// 		{
//             circle_type = CIRCLE_LEFT_OUT;
//         }
// 	}
// 	else if(circle_type == CIRCLE_LEFT_OUT)
// 	{
// 		 track_type = TRACK_LEFT;
// 		if(is_rightstraight)	circle_type = CIRCLE_LEFT_END;
// 	}
// 	else if(circle_type == CIRCLE_LEFT_END)
// 	{
// 		 track_type = TRACK_RIGHT;
//         //先丢左线后有线
//         if (sleftline_num < 5) { none_left_line++; }
//         if (sleftline_num > 20 && none_left_line > 2) 
//         {
//             have_left_line++;
//             if (have_left_line > 1) 
//             {
//                 circle_type = CIRCLE_NONE;
//                 none_left_line = 0;
//                 have_left_line = 0;
// 				int_circle_disflag = true;
//             }
//         }
// 	}
	
//     if(circle_type == CIRCLE_RIGHT_BEGIN)
//     {
//         track_type = TRACK_LEFT;
//         //先丢右线后有线
//         if (srightline_num < 5) { none_right_line++; }
//         if (srightline_num > 20 && none_right_line > 2) 
//         {
//             have_right_line++;
//             if (have_right_line > 1) 
//             {
//                 circle_type = CIRCLE_RIGHT_IN;
//                 none_right_line = 0;
//                 have_right_line = 0;
//                 int_circle_disflag = true;
//             }
//         }     
//     }
//     else if (circle_type == CIRCLE_RIGHT_IN) 
//     {
//         track_type = TRACK_RIGHT;
//         //编码器打表过1/4圆
//         if (int_circle_disflag == false)
//         {
//             circle_type = CIRCLE_RIGHT_RUNNING;
//         }
//     }
//     else if(circle_type == CIRCLE_RIGHT_RUNNING)
//     {
//         track_type = TRACK_LEFT;
//         if (Lleft_found) sleftline_num = midlineL_num = Lleft_point;
//         //外环拐点(左L点)
//         if (Lleft_found && Lleft_point < 50)
//         {
//             circle_type = CIRCLE_RIGHT_OUT;
//         }
//     }
//     else if(circle_type == CIRCLE_RIGHT_OUT)
//     {
//         track_type = TRACK_RIGHT;
//         if(is_leftstraight) circle_type = CIRCLE_RIGHT_END;
//     }
//     else if(circle_type == CIRCLE_RIGHT_END)
//     {
//         track_type = TRACK_LEFT;
//         //先丢右线后有线
//         if (srightline_num < 5) { none_right_line++; }
//         if (srightline_num > 20 && none_right_line > 2) 
//         {
//             have_right_line++;
//             if (have_right_line > 1) 
//             {
//                 circle_type = CIRCLE_NONE;
//                 none_right_line = 0;
//                 have_right_line = 0;
//                 int_circle_disflag = true;
//             }
//         }
//     }
//     ips200_show_int(0,0,circle_type,2);
// }



