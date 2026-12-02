#include "UI.h"

#define ROWS 2

#define ENCODERA                 (C2)
#define ENCODERB                 (C24)

#define KEY1                    (C14)                                           // 使用的外部中断输入引脚 如果修改 需要同步对应修改外部中断编号与 isr.c 中的调用
#define KEY2                    (C15)                                           // 使用的外部中断输入引脚 如果修改 需要同步对应修改外部中断编号与 isr.c 中的调用
#define KEY3                    (C30)                                           // 使用的外部中断输入引脚 如果修改 需要同步对应修改外部中断编号与 isr.c 中的调用
#define KEY4                    (C13)                                           // 使用的外部中断输入引脚 如果修改 需要同步对应修改外部中断编号与 isr.c 中的调用

/*测试按键用*/
int test;
/*--------------分割---------------*/
uint64_t key_tick = 0;
int8 encoder_val = 0;
int8 B_level;
int cnt = 0;
/*--------------分割---------------*/
/* 环形缓冲器，请忽略 */
void circle_buf_init(p_circle_buf pCircleBuf,uint32_t len,uint8_t *buf)
{
    pCircleBuf->r = pCircleBuf->w = 0;
    pCircleBuf->len = len;
    pCircleBuf->buf = buf;
}
int circle_buf_read(p_circle_buf pCircleBuf,uint8_t *pVal)
{
    if(pCircleBuf -> r == pCircleBuf -> w)
        return -1;
    else
    {
        *pVal = pCircleBuf -> buf[pCircleBuf -> r++];
        if(pCircleBuf -> r == pCircleBuf -> len)
            pCircleBuf -> r = 0;
        return 0;
    }
}
int circle_buf_write(p_circle_buf pCircleBuf,uint8_t val)
{
    uint32_t next_w = pCircleBuf -> w + 1;
    if(next_w == pCircleBuf -> len)
        next_w = 0;

    if(next_w == pCircleBuf -> r)
        return -1;
    else
    {
        pCircleBuf -> buf[pCircleBuf -> w] = val;
        pCircleBuf -> w = next_w;
        return 0;
    }
}
/*--------------分割---------------*/


/*-----------------------------------*/
/*-----------------------------------*/
/*--------------分割---------------*/
/*菜单相关*/
/*-----------------------------------*/
/*-----------------------------------*/
/*-----------------------------------*/




/**
 * @brief   增加子菜单步骤
 * step1 -> 选择想要添加的主菜单修改其子菜单的最大数
 * step2 -> 在Menu_Attribute_Init()函数中配置增加子菜单项属性
 * 
 * 
 * 
 * tips : 如果是新增主菜单单元需要格外进行链表连接以及后续配置操作，这里略
 * 
 * 
 * 
 */

#define MOUSE_LOOK '>'
#define STR_LEN_MAX 20   //菜单单元名最长长度                                            
#define MAIN_NUM 4
#define SUB_NUM0 4  //监视的参数
#define SUB_NUM1 8	//修改的参数
#define SUB_NUM2 3  //开关某功能
#define SUB_NUM3 2	//执行某函数


typedef enum TYPE_VALUE
{
	TYPE_FLOAT=1,
	TYPE_INT
}type_value;

typedef enum UNIT_TYPE
{
	USE_FUN=1,
	NORMAL_PAR,
	MONITOR_PAR,
	SWITCH_PAR
}unit_type;



/**
 * @brief   用于设置参数的属性
 */
typedef struct PARAM_SET
{
	void* 				p_par;			/*! 指向待修改参数的指针 */
	type_value 		    par_type;		/*! 待修改参数的类型 */
	float 				step;			/*! 修改的步长大小 */
}param_set;

/**
 * @brief   菜单单元结构体
 */
typedef struct MENU_UNIT
{	
	struct MENU_UNIT* up;		/*! 上一个菜单单元 */
	struct MENU_UNIT* down;		/*! 下一个菜单单元 */
	struct MENU_UNIT* enter;	/*! 进入子菜单单元 */
	struct MENU_UNIT* back;		/*! 返回上一级菜单单元 */
	param_set* par_set;			/*! 参数设置结构体指针 */
	void (*current_operation)();/*! 当前菜单单元的操作 */
	uint8 *SwitchFlag;			/*! 菜单单元开关标志 */
	char  name[STR_LEN_MAX];	/*! 菜单单元名称,最大长度为20 */
	uint8 main_index;           /*! 主菜单单元中的索引 */
	uint8 sub_index;            /*! 子菜单单元中的索引 */
	unit_type 		type_t;	    /*! 菜单单元类型 */	
}menu_unit;






/*为菜单单元指针初始化内存空间*/
menu_unit MainStore[MAIN_NUM];
menu_unit SubStore0[SUB_NUM0];
menu_unit SubStore1[SUB_NUM1];
menu_unit SubStore2[SUB_NUM2];
menu_unit SubStore3[SUB_NUM3];
/*为参数设置指针初始化内存空间*/
param_set ParSetStore0[SUB_NUM0];
param_set ParSetStore1[SUB_NUM1];
param_set ParSetStore2[SUB_NUM2];
param_set ParSetStore3[SUB_NUM3];
/*初始化菜单单元指针*/
menu_unit * main_menu[MAIN_NUM] = {NULL};
menu_unit * sub_menu0[SUB_NUM0] = {NULL};
menu_unit * sub_menu1[SUB_NUM1] = {NULL};
menu_unit * sub_menu2[SUB_NUM2] = {NULL};
menu_unit * sub_menu3[SUB_NUM3] = {NULL};

menu_unit * pCurrentUint = NULL;//标记当前菜单等级,初始为主菜单单元0（在Menu_Connect函数内初始化），进入子菜单则为子菜单单元0，之后通过+index进行菜单内索引
int8 index = 0;//位置索引
uint8 MouseIndexMax = MAIN_NUM;//当前界面菜单索引数的最大值

/*初始化开关标志位*/
uint8 GreyImageFlag = 0;
uint8 BinaryImageFlag = 0;
uint8 MenuFlag = 1;
uint8 StartCarFlag = 0;//优先级最高，使用单独按键控制，也可在函数功能内启动


/*初始化执行功能函数*/
void NULL_FUN(void)
{
	
}

void Show_Image(void)
{
   ips200_displayimage03x(0, 0, (const uint8 *)mt9v03x_image, 188, 120);
}

void Start_Car(void)
{
	ips200_clear();
	/* 目前只有子菜单2有开关设置，故只初始化子菜单2的开关标志 */
	for(int i = 0;i<SUB_NUM2;i++)
	{
		*sub_menu2[i]->SwitchFlag = 0;
	}
	StartCarFlag = 1;
}

void Save_Data(void)
{
	if(flash_check(FLASH_SECTION_INDEX, FLASH_PAGE_INDEX))                      // 判断是否有数据
    {
        flash_erase_page(FLASH_SECTION_INDEX, FLASH_PAGE_INDEX);                // 擦除这一页
    }
	flash_buffer_clear();
    flash_union_buffer[0].int16_type = SetSpeed;
    flash_union_buffer[1].float_type = pidL.ki;
    flash_union_buffer[2].float_type = pidL.kp;
    flash_union_buffer[3].float_type = pidL.ki;
    flash_union_buffer[4].float_type = pidL.kp; 
    flash_union_buffer[5].float_type = pidL.ki;
    flash_union_buffer[6].float_type = pidL.kp;
	flash_union_buffer[7].float_type = gyro_pid.kp;
	flash_union_buffer[8].float_type = gyro_pid.kd;
	flash_union_buffer[9].float_type = kp2;
	flash_union_buffer[10].float_type = gkd;
    flash_write_page_from_buffer(FLASH_SECTION_INDEX, FLASH_PAGE_INDEX);        // 向指定 Flash 扇区的页码写入缓冲区数据
    flash_buffer_clear();
}

void (*CurrentMoveFunction)(void) = NULL_FUN;


void Menu_Connect(void)
{
	int i=0;
	/*为菜单单元指针初始化内存空间*/
	for(i=0;i<MAIN_NUM;i++)
	{
		main_menu[i] = &MainStore[i];
		main_menu[i]->par_set = NULL;
	}
	for(i=0;i<SUB_NUM0;i++)
	{
		sub_menu0[i] = &SubStore0[i];
		sub_menu0[i]->par_set = &ParSetStore0[i];
	}
	for(i=0;i<SUB_NUM1;i++)
	{
		sub_menu1[i] = &SubStore1[i];
		sub_menu1[i]->par_set = &ParSetStore1[i];
	}
	for(i=0;i<SUB_NUM2;i++)
	{
		sub_menu2[i] = &SubStore2[i];
		sub_menu2[i]->par_set = &ParSetStore2[i];
	}
	for(i=0;i<SUB_NUM3;i++)
	{
		sub_menu3[i] = &SubStore3[i];
		sub_menu3[i]->par_set = &ParSetStore3[i];
	}

	pCurrentUint = main_menu[0];//当前菜单单元指针指向主菜单单元0
	/* 连接主菜单单元 */
	for(i=0;i<MAIN_NUM;i++)
	{
		main_menu[i]->down = main_menu[(i+1)%MAIN_NUM];
		main_menu[i]->up = main_menu[(i+MAIN_NUM-1)%MAIN_NUM];
		main_menu[i]->back = main_menu[i];
	}
	/* 连接主菜单单元0的子菜单单元 */
	for(i=0;i<SUB_NUM0;i++)
	{
		sub_menu0[i]->down = sub_menu0[(i+1)%SUB_NUM0];
		sub_menu0[i]->up = sub_menu0[(i+SUB_NUM0-1)%SUB_NUM0];
		sub_menu0[i]->back = main_menu[0];
		sub_menu0[i]->enter = sub_menu0[i];
	}
	/* 连接主菜单单元1的子菜单单元 */
	for(i=0;i<SUB_NUM1;i++)
	{
		sub_menu1[i]->down = sub_menu1[(i+1)%SUB_NUM1];
		sub_menu1[i]->up = sub_menu1[(i+SUB_NUM1-1)%SUB_NUM1];
		sub_menu1[i]->back = main_menu[1];
		sub_menu1[i]->enter = sub_menu1[i];
	}
	/* 连接主菜单单元2的子菜单单元 */
	for(i=0;i<SUB_NUM2;i++)
	{
		sub_menu2[i]->down = sub_menu2[(i+1)%SUB_NUM2];
		sub_menu2[i]->up = sub_menu2[(i+SUB_NUM2-1)%SUB_NUM2];
		sub_menu2[i]->back = main_menu[2];
		sub_menu2[i]->enter = sub_menu2[i];
	}
	/* 连接主菜单单元3的子菜单单元 */
	for(i=0;i<SUB_NUM3;i++)
	{
		sub_menu3[i]->down = sub_menu3[(i+1)%SUB_NUM3];
		sub_menu3[i]->up = sub_menu3[(i+SUB_NUM3-1)%SUB_NUM3];
		sub_menu3[i]->back = main_menu[3];
		sub_menu3[i]->enter = sub_menu3[i];
	}
	/* 连接主菜单和子菜单 */
	main_menu[0]->enter = sub_menu0[0];
	main_menu[1]->enter = sub_menu1[0];
	main_menu[2]->enter = sub_menu2[0];
	main_menu[3]->enter = sub_menu3[0];
}

void Parameter_Init(menu_unit * menu,void* pPraram,type_value type,float delta)
{
	if(menu->type_t == NORMAL_PAR)
	{
		menu->par_set->p_par = pPraram;
		menu->par_set->par_type = type;
		menu->par_set->step = delta;
	}
	else if(menu->type_t == MONITOR_PAR)
	{
		menu->par_set->p_par = pPraram;
		menu->par_set->par_type = type;
		menu->par_set->step = 0;

	}
}


/*增添菜单在此处要进行修改*/
void Menu_Attribute_Init(void)
{
	int i=0;
	/* 配置菜单名 */
/*------------检测参数--------------------*/
	strcpy(main_menu[0]->name,"value");
		strcpy(sub_menu0[0]->name,"cross_type  = ");
		strcpy(sub_menu0[1]->name,"circle_type = ");
		strcpy(sub_menu0[2]->name,"box_type    = ");
		strcpy(sub_menu0[3]->name,"yaw = ");
/*------------变量修改---------------------*/
	strcpy(main_menu[1]->name,"revise");
		strcpy(sub_menu1[0]->name,"setspeed = ");
		strcpy(sub_menu1[1]->name,"speedki =  ");
		strcpy(sub_menu1[2]->name,"speedkp =  ");
		strcpy(sub_menu1[3]->name,"poskp =    ");
		strcpy(sub_menu1[4]->name,"poskd =    ");
		strcpy(sub_menu1[5]->name,"kp2 =      ");
		strcpy(sub_menu1[6]->name,"gkd =      ");
		strcpy(sub_menu1[7]->name,"save       ");
/*------------功能开关----------------------*/
	strcpy(main_menu[2]->name,"switch");
		strcpy(sub_menu2[0]->name,"grey");
		strcpy(sub_menu2[1]->name,"binary");
		strcpy(sub_menu2[2]->name,"Menu");
/*------------函数执行---------------------*/
	strcpy(main_menu[3]->name,"func");
		strcpy(sub_menu3[0]->name,"startcar");
		strcpy(sub_menu3[1]->name,"full");
	
	/* 配置菜单索引和类型，主菜单默认为函数类型，返回空函数 */
	/* 这里如果一个菜单都是一种类型的可以用for循环 */
	for(i=0;i<MAIN_NUM;i++)
	{
		main_menu[i]->main_index = i;
		main_menu[i]->sub_index = 255;
		main_menu[i]->type_t = USE_FUN;
		main_menu[i]->current_operation = NULL_FUN;
	}
	 
	for(i=0;i<SUB_NUM0;i++)
	{
		sub_menu0[i]->main_index = 0;
		sub_menu0[i]->sub_index = i;
		sub_menu0[i]->type_t = MONITOR_PAR;
	}

	for(i=0;i<SUB_NUM1;i++)
	{
		sub_menu1[i]->main_index = 1;
		sub_menu1[i]->sub_index = i;
		sub_menu1[i]->type_t = NORMAL_PAR;
		if(i == 7)
			sub_menu1[i]->type_t = USE_FUN;
	}

	for(i=0;i<SUB_NUM2;i++)
	{
		sub_menu2[i]->main_index = 2;
		sub_menu2[i]->sub_index = i;
		sub_menu2[i]->type_t = SWITCH_PAR;
	}

	for(i=0;i<SUB_NUM3;i++)
	{
		sub_menu3[i]->main_index = 3;
		sub_menu3[i]->sub_index = i;
		sub_menu3[i]->type_t = USE_FUN;
	}



	/* 配置菜单 */
/*----------------------------------------------------------*/
	/* 主菜单单元0的子菜单 */
	Parameter_Init(sub_menu0[0],&cross_type,TYPE_INT,0);
	Parameter_Init(sub_menu0[1],&circle_type,TYPE_INT,0);
	// Parameter_Init(sub_menu0[2],&encoder_back,TYPE_INT,0);
	Parameter_Init(sub_menu0[2],&box_type,TYPE_INT,0);
	Parameter_Init(sub_menu0[3],&pidR.ki,TYPE_FLOAT,0);
/*----------------------------------------------------------*/
	/* 主菜单单元1的子菜单 */
	Parameter_Init(sub_menu1[0],&SetSpeed,TYPE_INT,2);
	Parameter_Init(sub_menu1[1],&pidL.ki,TYPE_FLOAT,0.1);
	Parameter_Init(sub_menu1[2],&pidL.kp,TYPE_FLOAT,2);
	Parameter_Init(sub_menu1[3],&gyro_pid.kp,TYPE_FLOAT,0.1);
	Parameter_Init(sub_menu1[4],&gyro_pid.kd,TYPE_FLOAT,2);
	Parameter_Init(sub_menu1[5],&kp2,TYPE_FLOAT,0.005);
	Parameter_Init(sub_menu1[6],&gkd,TYPE_FLOAT,0.5);
	sub_menu1[7]->current_operation = &Save_Data;
/*----------------------------------------------------------*/
	/* 主菜单单元2的子菜单 */
	sub_menu2[0]->SwitchFlag = &GreyImageFlag;
	sub_menu2[1]->SwitchFlag = &BinaryImageFlag;
	sub_menu2[2]->SwitchFlag = &MenuFlag;
/*----------------------------------------------------------*/
	/* 主菜单单元3的子菜单 */
	sub_menu3[0]->current_operation = &Start_Car;
	sub_menu3[1]->current_operation = &NULL_FUN;
	
}





void Menu_Guide(void)
{
	/* 当在主菜单和子菜单之间切换时，鼠标的显示位置需要更新 */
	if(( pCurrentUint->back != pCurrentUint && KeyEscFlag ) || ( pCurrentUint->enter != pCurrentUint && KeyEnterFlag ))
	{
		ips200_clear_area(8*0,16*10,239,319);//清屏
		if(KeyEnterFlag)
			pCurrentUint = (main_menu[0]+index)->enter;
		if(KeyEscFlag)
			pCurrentUint = (pCurrentUint)->back;
		KeyEnterFlag = 0;
		KeyEscFlag = 0;
		if(pCurrentUint->sub_index == 255)//说明是主菜单
		{
			index = pCurrentUint->main_index;
			MouseIndexMax = MAIN_NUM;
			ips200_show_char(8*0,16*(10+(index)%MouseIndexMax),(const char)MOUSE_LOOK);
		}
		else//说明是子菜单
		{
			index = 0;
			switch(pCurrentUint->main_index)//哪一个子菜单
			{
				case 0:
					MouseIndexMax = SUB_NUM0;
					break;
				case 1:
					MouseIndexMax = SUB_NUM1;
					break;
				case 2:
					MouseIndexMax = SUB_NUM2;
					break;
				case 3:
					MouseIndexMax = SUB_NUM3;
					break;
			}
			ips200_show_char(8*0,16*(10+(index)%MouseIndexMax),(const char)MOUSE_LOOK);
		}
	}
	else
	{
		KeyEnterFlag = 0;
		KeyEscFlag = 0;
	}
	
	/* 指引箭头向下移动 */
	/* 这里在index=0的时候，index-1求余为-1，而不是原来的最后一行索引，要特殊处理 */
	if(KeyDownFlag)
	{
		KeyDownFlag = 0;
		index = (index+1)%MouseIndexMax;
		if(!index)
			ips200_show_char(8*0,16*(10+MouseIndexMax-1),(const char)' ');
		else
			ips200_show_char(8*0,16*(10+(index-1)%MouseIndexMax),(const char)' ');
		ips200_show_char(8*0,16*(10+(index)%MouseIndexMax),(const char)MOUSE_LOOK);
	}

	/* 指引箭头向上移动 */
	/* 这里在index=0的时候，index-1求余为-1，而不是原来的最后一行索引，要特殊处理*/
	if(KeyUpFlag)
	{
		KeyUpFlag = 0;
		if(!index)	
			index = MouseIndexMax - 1;
		else	
			index = (index-1)%MouseIndexMax;
		ips200_show_char(8*0,16*(10+(index+1)%MouseIndexMax),(const char)' ');
		ips200_show_char(8*0,16*(10+(index)%MouseIndexMax),(const char)MOUSE_LOOK);
	}	

	
}


char MenuBuffer[20];
void Menu_Display(void)
{
	for(int i=0;i<MouseIndexMax;i++)
	{
		if(pCurrentUint->sub_index == 255)//说明是主菜单
		{
			ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),main_menu[i]->name);
		}
		else//说明是子菜单
		{
			switch(pCurrentUint->main_index)//哪一个主菜单的子菜单
			{
				case 0:
					
					if(sub_menu0[i]->type_t == NORMAL_PAR || sub_menu0[i]->type_t == MONITOR_PAR)//说明是参数类型单元或监控变量类型单元，需要显示参数
					{
						if(sub_menu0[i]->par_set->par_type == TYPE_FLOAT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%.3f  ", sub_menu0[i]->name, *(float *)(sub_menu0[i]->par_set->p_par));
						else if(sub_menu0[i]->par_set->par_type == TYPE_INT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%d  ", sub_menu0[i]->name, *(int *)(sub_menu0[i]->par_set->p_par));
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax), MenuBuffer);
					}

					if(sub_menu0[i]->type_t == USE_FUN || sub_menu0[i]->type_t == SWITCH_PAR)//说明是函数类型单元或开关变量类型单元，只需要显示函数名
					{
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),sub_menu0[i]->name);
						if(sub_menu0[i]->type_t == SWITCH_PAR)
						{
							if(*(sub_menu0[i]->SwitchFlag))
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"ON ");
							else
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"OFF");
						}
					}

					break;
				case 1:

					if(sub_menu1[i]->type_t == NORMAL_PAR || sub_menu1[i]->type_t == MONITOR_PAR)
					{
						if(sub_menu1[i]->par_set->par_type == TYPE_FLOAT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%.3f  ", sub_menu1[i]->name, *(float *)(sub_menu1[i]->par_set->p_par));
						else if(sub_menu1[i]->par_set->par_type == TYPE_INT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%d  ", sub_menu1[i]->name, *(int *)(sub_menu1[i]->par_set->p_par));
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),MenuBuffer);
					}

					if(sub_menu1[i]->type_t == USE_FUN || sub_menu1[i]->type_t == SWITCH_PAR)
					{
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),sub_menu1[i]->name);
						if(sub_menu1[i]->type_t == SWITCH_PAR)
						{
							if(*(sub_menu1[i]->SwitchFlag))
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"ON ");
							else
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"OFF");
						}
					}

					break;
				case 2:

					if(sub_menu2[i]->type_t == NORMAL_PAR || sub_menu2[i]->type_t == MONITOR_PAR)
					{
						if(sub_menu2[i]->par_set->par_type == TYPE_FLOAT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%.3f  ", sub_menu2[i]->name, *(float *)(sub_menu2[i]->par_set->p_par));
						else if(sub_menu2[i]->par_set->par_type == TYPE_INT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%d  ", sub_menu2[i]->name, *(int *)(sub_menu2[i]->par_set->p_par));
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),MenuBuffer);
					}
					if(sub_menu2[i]->type_t == USE_FUN || sub_menu2[i]->type_t == SWITCH_PAR)
					{
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),sub_menu2[i]->name);
						if(sub_menu2[i]->type_t == SWITCH_PAR)
						{
							if(*(sub_menu2[i]->SwitchFlag))
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"ON ");
							else
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"OFF");
						}
						
					}

					break;
				case 3:
					
					if(sub_menu3[i]->type_t == NORMAL_PAR || sub_menu3[i]->type_t == MONITOR_PAR)
					{
						if(sub_menu3[i]->par_set->par_type == TYPE_FLOAT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%.3f  ", sub_menu3[i]->name, *(float *)(sub_menu3[i]->par_set->p_par));
						else if(sub_menu3[i]->par_set->par_type == TYPE_INT)
							snprintf(MenuBuffer, sizeof(MenuBuffer), "%s%d  ", sub_menu3[i]->name, *(int *)(sub_menu3[i]->par_set->p_par));
					}
					if(sub_menu3[i]->type_t == USE_FUN || sub_menu3[i]->type_t == SWITCH_PAR)
					{
						ips200_show_string(8*2,16*(10+(i)%MouseIndexMax),sub_menu3[i]->name);
						if(sub_menu3[i]->type_t == SWITCH_PAR)
						{
							if(*(sub_menu3[i]->SwitchFlag))
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"ON ");
							else
								ips200_show_string(8*20,16*(10+(i)%MouseIndexMax),"OFF");
						}
					}
					break;
			}
		}
	}
}
void Change_Value(void)
{	
	if((pCurrentUint+index)->type_t == NORMAL_PAR)//由于主菜单单元都默认属于函数类型，故此if条件只属于参数类型子菜单单元,只有参数类型的时候才执行
	{
		int i = (pCurrentUint+index)->sub_index;
		if(KeyAddFlag)
		{
			KeyAddFlag = 0;
			switch((pCurrentUint+index)->main_index)//哪一个主菜单的子菜单
			{
				case 0:
					if(sub_menu0[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu0[i]->par_set->p_par) += sub_menu0[i]->par_set->step;
					else if(sub_menu0[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu0[i]->par_set->p_par) += sub_menu0[i]->par_set->step;
					break;
				case 1:
					if(sub_menu1[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu1[i]->par_set->p_par) += sub_menu1[i]->par_set->step;
					else if(sub_menu1[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu1[i]->par_set->p_par) += sub_menu1[i]->par_set->step;
					break;
				case 2:
					if(sub_menu2[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu2[i]->par_set->p_par) += sub_menu2[i]->par_set->step;
					else if(sub_menu2[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu2[i]->par_set->p_par) += sub_menu2[i]->par_set->step;
					break;
				case 3:
					if(sub_menu3[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu3[i]->par_set->p_par) += sub_menu3[i]->par_set->step;
					else if(sub_menu3[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu3[i]->par_set->p_par) += sub_menu3[i]->par_set->step;
					break;
					
			}
		}
		if(KeyMinusFlag)
		{
			KeyMinusFlag = 0;
			switch((pCurrentUint+index)->main_index)//哪一个主菜单的子菜单
			{
				case 0:
					if(sub_menu0[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu0[i]->par_set->p_par) -= sub_menu0[i]->par_set->step;
					else if(sub_menu0[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu0[i]->par_set->p_par) -= sub_menu0[i]->par_set->step;
					break;
				case 1:
					if(sub_menu1[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu1[i]->par_set->p_par) -= sub_menu1[i]->par_set->step;
					else if(sub_menu1[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu1[i]->par_set->p_par) -= sub_menu1[i]->par_set->step;
					break;
				case 2:
					if(sub_menu2[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu2[i]->par_set->p_par) -= sub_menu2[i]->par_set->step;
					else if(sub_menu2[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu2[i]->par_set->p_par) -= sub_menu2[i]->par_set->step;
					break;
				case 3:
					if(sub_menu3[i]->par_set->par_type == TYPE_FLOAT)
						*(float *)(sub_menu3[i]->par_set->p_par) -= sub_menu3[i]->par_set->step;
					else if(sub_menu3[i]->par_set->par_type == TYPE_INT)
						*(int *)(sub_menu3[i]->par_set->p_par) -= sub_menu3[i]->par_set->step;
					break;
			}

		}
	}
}
void Execute_Switch(void)
{
	if((pCurrentUint+index)->type_t == SWITCH_PAR)//由于主菜单单元都默认属于函数类型，故此if条件只属于开关类型单元
	{
		int i = (pCurrentUint+index)->sub_index;
		if(KeyAddFlag)
		{
			KeyAddFlag = 0;
			switch((pCurrentUint+index)->main_index)//哪一个主菜单的子菜单
			{
				case 0: *sub_menu0[i]->SwitchFlag = 1;
					break;
				case 1: *sub_menu1[i]->SwitchFlag = 1;
					break;
				case 2: *sub_menu2[i]->SwitchFlag = 1;
					break;
				case 3: *sub_menu3[i]->SwitchFlag = 1;
					break;
			}
		}
		if(KeyMinusFlag)
		{
			ips200_clear_area(8*0,16*0,239,16*9);//清屏
			KeyMinusFlag = 0;
			switch((pCurrentUint+index)->main_index)//哪一个主菜单的子菜单
			{
				case 0: *sub_menu0[i]->SwitchFlag = 0;
					break;
				case 1: *sub_menu1[i]->SwitchFlag = 0;
					break;
				case 2: *sub_menu2[i]->SwitchFlag = 0;
					break;
				case 3: *sub_menu3[i]->SwitchFlag = 0;
					break;
			}
		}

	}
}
void Execute_Functions(void)
{
	if((pCurrentUint+index)->type_t == USE_FUN && (pCurrentUint+index)->sub_index != 255)//说明是函数类型单元且不是主菜单单元
	{
		int i = (pCurrentUint+index)->sub_index;
		if(KeyEnterFlag1)
		{
			KeyEnterFlag1 = 0;
			switch((pCurrentUint+index)->main_index)//哪一个主菜单的子菜单
			{
				case 0:
					sub_menu0[i]->current_operation();
					break;
				case 1:
					sub_menu1[i]->current_operation();
					break;
				case 2:
					sub_menu2[i]->current_operation();
					break;
				case 3:
					sub_menu3[i]->current_operation();
					break;
			}
		}
	}
}



void menu_init(void)
{
    //LCD_Init();//初始化LCD
    keyencoder_init();//初始化按键和编码器
	/* 以下函数在增加或删除主菜单或子单元时，需要更改 */
	Menu_Connect();
	Menu_Attribute_Init();
	ips200_show_char(8*0,16*(10+(index)),(const char)MOUSE_LOOK);

}


void Menu_Process(void)
{
	/* 以下函数只在增加或删除主菜单单元时，需要更改 */
	Menu_Guide();
	Change_Value();
	Execute_Functions();
	Execute_Switch();
	Menu_Display();
	if(gpio_get_level(C12) == 0 && StartCarFlag == 0)//如果C12按键被按下且没有启动小车
	{
		StartCarFlag = 1;
		MenuFlag = 0;
		ips200_clear();//清屏
	}
}




/*-----------------------------------*/
/*-----------------------------------*/
/*--------------分割-----------------*/
/*相关*/
/*-----------------------------------*/
/*-----------------------------------*/
/*-----------------------------------*/









/*按键以及编码器的处理*/

struct soft_timer
{
    uint8_t key;
    uint32_t timeout;
    void * arg;
    void (*func)(void *);
};


struct soft_timer keyup_timer = {KEY1,~0,NULL,keyup_timeout_fuc};  
struct soft_timer keydown_timer = {KEY2,~0,NULL,keydown_timeout_fuc};
struct soft_timer keyenter_timer = {KEY3,~0,NULL,keyenter_timeout_fuc};
struct soft_timer keyesc_timer = {KEY4,~0,NULL,keyesc_timeout_fuc};



uint8 KeyEnterFlag = 0;
uint8 KeyEnterFlag1 = 0;
uint8 KeyEscFlag = 0;
uint8 KeyEscFlag1 = 0;
uint8 KeyUpFlag = 0;
uint8 KeyDownFlag = 0;
uint8 KeyAddFlag = 0;
uint8 KeyMinusFlag = 0;

void keyencoder_init(void)
{
    /*旋转编码器初始化*/
    exti_init(ENCODERA, EXTI_TRIGGER_BOTH);// 初始化 一相 为外部中断输入 双边沿触发
    exti_init(KEY1,EXTI_TRIGGER_FALLING);
    exti_init(KEY2,EXTI_TRIGGER_FALLING);
    exti_init(KEY3,EXTI_TRIGGER_RISING);
    exti_init(KEY4,EXTI_TRIGGER_FALLING);
	//exti_init(C12,EXTI_TRIGGER_FALLING);
	gpio_init(C12,GPI, 0, GPI_FLOATING_IN);; // 初始化 C12 为输入模式 上拉
	  // 初始化所有标志位
    KeyEnterFlag = KeyEnterFlag1 = KeyEscFlag = KeyEscFlag1 = 0;
    KeyUpFlag = KeyDownFlag = KeyAddFlag = KeyMinusFlag = 0;
    // 初始化软定时器
    keyup_timer.timeout = key_tick + 1;
    keydown_timer.timeout = key_tick + 1;
    keyenter_timer.timeout = key_tick + 1;
    keyesc_timer.timeout = key_tick + 1;
    // 强制刷新菜单界面
    Menu_Display();
    interrupt_set_priority(GPIO2_Combined_0_15_IRQn, 0);                                      
    /*按键初始化*/

} 

/*对于8*16字体一共可以开0-19行y，可以开0到28列x  -》相当于24y0*320的*/
void LCD_Init(void)
{
	ips200_set_dir(IPS200_PORTAIT);
    ips200_set_font(IPS200_8X16_FONT);
    ips200_set_color(RGB565_RED, RGB565_BLACK);
    ips200_init(IPS200_TYPE_SPI);
}

void mod_timer(struct soft_timer *timer, uint32_t timeout)
{
    timer->timeout = key_tick + timeout;
}

void keyup_timeout_fuc(void *arg)
{
    KeyUpFlag = 1;
	// if(MenuFlag == 0)
	// {
	// 	ips200_clear();
	// 	show_classify_page = 1;
	// }
    keyup_timer.timeout = ~0;
}

void keydown_timeout_fuc(void *arg)
{
    KeyDownFlag = 1;
	// if(MenuFlag == 0)
	// {
	// 	ips200_clear();
	// 	show_classify_page = 2;
	// }
    keydown_timer.timeout = ~0;
}

void keyenter_timeout_fuc(void *arg)
{
	
    KeyEnterFlag = 1;
	if((pCurrentUint+index)->type_t == USE_FUN && (pCurrentUint+index)->sub_index != 255)//说明是函数类型单元且不是主菜单单元
		KeyEnterFlag1 = 1;
    keyenter_timer.timeout = ~0;
}
extern int run;
void keyesc_timeout_fuc(void *arg)
{

    KeyEscFlag = 1;
	KeyEscFlag1 = 1;
    keyesc_timer.timeout = ~0;
}

void check_timer(struct soft_timer *timer)
{
    uint8_t key_state = gpio_get_level(timer->key);

    if(timer->timeout <= key_tick && key_state == 0)
    {
        timer->func(timer->arg);
    }
}

void key1_exti_handler(void)
{
    if(exti_flag_get(KEY1))
    {
        exti_flag_clear(KEY1);// 清除中断标志位
        mod_timer(&keyup_timer, 1);
                                                            // 外部中断触发 标志位置位
    }
    
}

void key2_exit_handler(void)
{
    if(exti_flag_get(KEY2))
    {
        exti_flag_clear(KEY2);// 清除中断标志位
        mod_timer(&keydown_timer, 1);                                                    // 外部中断触发 标志位置位
    }
}

void key3_exit_handler(void)
{
    if(exti_flag_get(KEY3))
    {
        exti_flag_clear(KEY3);// 清除中断标志位
        mod_timer(&keyenter_timer, 1);                                                    // 外部中断触发 标志位置位
                                                            // 外部中断触发 标志位置位
    }
}

void key4_exit_handler(void)
{
    if(exti_flag_get(KEY4))
    {
        exti_flag_clear(KEY4);// 清除中断标志位
        mod_timer(&keyesc_timer, 1);
                                                            // 外部中断触发 标志位置位
    }
}

void EncoderA_Handler(void)
{
    if(exti_flag_get(ENCODERA))
    { 
        exti_flag_clear(ENCODERA);// 清除中断标志位
        if(!gpio_get_level(ENCODERA) && !cnt)
        {
            B_level = 0;
            if(gpio_get_level(ENCODERB))
                B_level = 1;
            cnt = 1;
        }
        if(gpio_get_level(ENCODERA) && cnt)
        {
            if(!gpio_get_level(ENCODERB) && B_level)//右转
            {
				if((pCurrentUint+index)->type_t == NORMAL_PAR || (pCurrentUint+index)->type_t == SWITCH_PAR)//由于主菜单单元都默认属于函数类型，故此if条件只属于参数类型子菜单单元,只有参数类型的时候才执行
               		 KeyAddFlag = 1;  
				//test++;
            }
            if(gpio_get_level(ENCODERB) && !B_level)//左转
            {
				if((pCurrentUint+index)->type_t == NORMAL_PAR || (pCurrentUint+index)->type_t == SWITCH_PAR)//由于主菜单单元都默认属于函数类型，故此if条件只属于参数类型子菜单单元,只有参数类型的时候才执行
                	KeyMinusFlag = 1;
				//test--;
            }
            cnt = 0;
        }      
    }
}