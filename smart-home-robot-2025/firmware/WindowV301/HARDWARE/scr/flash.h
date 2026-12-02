#ifndef __FLASH_H
#define __FLASH_H
#include "sys.h"


//内部FALSH最后一页当做EEPROM用来保存数据
#define STM_SECTOR_SIZE  	1024 						//字节，一页1024个字节，一共64页
#define EE_FLASH_ADD  		0x0800FC00					//当做EEPROM用的FLASH的起始地址，FLASH最后1页的起始地址


uint8_t FLASH_ReadByte (uint32_t add);
void FLASH_ReadNByte (uint32_t addr, uint8_t *buf, uint16_t len)  ;
uint16_t FLASH_ReadHalfWord (uint32_t add);
void FLASH_Read (uint32_t addr, uint16_t *buf, uint16_t len) ;
void FLASH_Write_NoCheck (uint32_t add, uint16_t *buf, uint16_t len) ;
void FLASH_Write (uint32_t add, uint16_t *buf, uint16_t len) ;


#endif
