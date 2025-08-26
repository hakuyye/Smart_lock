#ifndef __DEBUG_H__
#define __DEBUG_H__

//#define DEBUG

// #include "Arduino.h"
#include "usart.h"




#define DMSG(args...)       printf(args)
#define DMSG_STR(str)       printf("%s\r\n", str)
#define DMSG_HEX(num)       printf("0x%02X ", (unsigned int)(num))
#define DMSG_INT(num)       printf(" %d\r\n", num)


#endif
