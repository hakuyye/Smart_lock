#ifndef __FLASH_H
#define __FLASH_H

// #include "stdbool.h"
extern uint8_t ID_Dequeue[10][4];//最多只能存放10个卡片的ID
extern uint8_t ID_Length;

void readFlash();
// void Flash_Write();
// void writeFlash();
void Save_ID();
void LOCK_NFCSCAN();
void ID_Delete();
void Face_Recognition();

#endif