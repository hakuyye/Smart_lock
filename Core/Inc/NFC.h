#ifndef __NFC_H
#define __NFC_H

#include  <stdbool.h>
#include "main.h"
extern uint8_t uid[6];

void NFC_Init();
bool NFC_ReadCard();
#endif
