#ifndef PN532_I2C_H
#define PN532_I2C_H

#include "PN532Interface.h"
#include <string.h>
#include "main.h"

int8_t writeCommand(const uint8_t *header, uint8_t hlen, const uint8_t *body, uint8_t blen);
int16_t readResponse(uint8_t buf[], uint8_t len, uint16_t timeout);
int8_t readAckFrame();
int16_t getResponseLength(uint8_t buf[], uint8_t len, uint16_t timeout);

#endif