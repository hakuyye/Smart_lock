#include "PN532_debug.h"
#include "PN532.h"
#include <stdbool.h>
#include "i2c.h"
#include <string.h>

uint8_t pn532_packetbuffer[64];
#define PN532_I2C_ADDRESS       (0x48)
uint8_t pn532ack[] = {0x00, 0x00, 0xFF,0x00, 0xFF, 0x00};
uint8_t pn532response_firmwarevers[] = { 0x00, 0x00, 0xFF,0x06, 0xFA, 0xD5};


bool isready() {  
      // I2C ready check via reading RDY byte
      uint8_t rdy[1];
      
      HAL_I2C_Master_Receive(&hi2c1, PN532_I2C_ADDRESS, rdy, 1, 1000);
    //   i2c_dev->read(rdy, 1);
    
      return rdy[0] == PN532_I2C_READY;
      
    return false;
  }
/**
 * 
*/
void writecommand(uint8_t *cmd, uint8_t cmdlen) {

      // I2C or Serial command write.
      uint8_t packet[8 + cmdlen];
      uint8_t LEN = cmdlen + 1;
  
      packet[0] = PN532_PREAMBLE;
      packet[1] = PN532_STARTCODE1;
      packet[2] = PN532_STARTCODE2;
      packet[3] = LEN;
      packet[4] = ~LEN + 1;
      packet[5] = PN532_HOSTTOPN532;
      uint8_t sum = 0;
      for (uint8_t i = 0; i < cmdlen; i++) {
        packet[6 + i] = cmd[i];
        sum += cmd[i];
      }
      packet[6 + cmdlen] = ~(PN532_HOSTTOPN532 + sum) + 1;
      packet[7 + cmdlen] = PN532_POSTAMBLE;
  
      HAL_I2C_Master_Transmit(&hi2c1, PN532_I2C_ADDRESS, packet, 8 + cmdlen, 1000);
    //   if (i2c_dev) {
    //     i2c_dev->write(packet, 8 + cmdlen);
    //   } 
    }
/**
 * 
*/
bool waitready(uint16_t timeout) {
    uint16_t timer = 0;
    
    while (!isready()) {
        if (timeout != 0) {
        timer += 10;
        if (timer > timeout) {
            return false;
        }
        }
        HAL_Delay(10);
    }
    
    return true;
}


/**
 * 
 */
void readdata(uint8_t *buff, uint8_t n) {
    // I2C read
    uint8_t rbuff[n + 1]; // +1 for leading RDY byte
    HAL_I2C_Master_Receive(&hi2c1, PN532_I2C_ADDRESS, rbuff, n + 1, 1000);
//   i2c_dev->read(rbuff, n + 1);
    for (uint8_t i = 0; i < n; i++) {
    buff[i] = rbuff[i + 1];
    }
} 
  /**
 * 
*/
bool readack() {
    uint8_t ackbuff[6];

      readdata(ackbuff, 6);

    return (0 == memcmp((char *)ackbuff, (char *)pn532ack, 6));
  }
/**
 * 
 * 
*/
bool sendCommandCheckAck(uint8_t *cmd, uint8_t cmdlen,uint16_t timeout) {
uint8_t SLOWDOWN = 1;

writecommand(cmd, cmdlen);//===============
HAL_Delay(SLOWDOWN);

// Wait for chip to say its ready!
if (!waitready(timeout)) {//==============
return false;
}

// read acknowledgement
if (!readack()) {//==========

return false;
}

// I2C TUNING
HAL_Delay(SLOWDOWN);

// Wait for chip to say its ready!
if (!waitready(timeout)) {
return false;
}

return true; // ack'd command
}

/**
 * 
 * */ 
uint32_t getFirmwareVersion(void) {
    uint32_t response;
  
    pn532_packetbuffer[0] = PN532_COMMAND_GETFIRMWAREVERSION;
    
    if (!sendCommandCheckAck(pn532_packetbuffer, 1,100)) {//==========
      return 0;
    }
    
    // read data packet
    readdata(pn532_packetbuffer, 13);//========
  
    // check some basic stuff
    if (0 != memcmp((char *)pn532_packetbuffer,
                    (char *)pn532response_firmwarevers, 6)) {
      return 0;
    }
  
    int offset = 7;
    response = pn532_packetbuffer[offset++];
    response <<= 8;
    response |= pn532_packetbuffer[offset++];
    response <<= 8;
    response |= pn532_packetbuffer[offset++];
    response <<= 8;
    response |= pn532_packetbuffer[offset++];
  
    return response;
  }

//========================================================================================================================================================
bool SAMConfig(void) {
    pn532_packetbuffer[0] = PN532_COMMAND_SAMCONFIGURATION;
    pn532_packetbuffer[1] = 0x01; // normal mode;
    pn532_packetbuffer[2] = 0x14; // timeout 50ms * 20 = 1 second
    pn532_packetbuffer[3] = 0x01; // use IRQ pin!
  
    if (!sendCommandCheckAck(pn532_packetbuffer, 4,100))
      return false;
  
    // read data packet
    readdata(pn532_packetbuffer, 9);
  
    int offset = 6;
    return (pn532_packetbuffer[offset] == 0x15);
  }

//==============================================================================================================================================

bool readDetectedPassiveTargetID(uint8_t *uid,uint8_t *uidLength) {

readdata(pn532_packetbuffer, 20);
if (pn532_packetbuffer[7] != 1)return 0;

uint16_t sens_res = pn532_packetbuffer[9];
sens_res <<= 8;
sens_res |= pn532_packetbuffer[10];

/* Card appears to be Mifare Classic */
*uidLength = pn532_packetbuffer[12];

for (uint8_t i = 0; i < pn532_packetbuffer[12]; i++) {
uid[i] = pn532_packetbuffer[13 + i];
}
return 1;
}

bool readPassiveTargetID(uint8_t cardbaudrate, uint8_t *uid, uint8_t *uidLength, uint16_t timeout) {
pn532_packetbuffer[0] = PN532_COMMAND_INLISTPASSIVETARGET;
pn532_packetbuffer[1] = 1; // max 1 cards at once (we can set this to 2 later)
pn532_packetbuffer[2] = cardbaudrate;

if (!sendCommandCheckAck(pn532_packetbuffer, 3, timeout)) {

return 0x0; // no cards read
}

return readDetectedPassiveTargetID(uid, uidLength);
}



void PrintHex(const uint8_t *data, const uint32_t numBytes)
{

    for (uint8_t i = 0; i < numBytes; i++) {
        DMSG(" %2X\r\n", data[i]);
    }

}