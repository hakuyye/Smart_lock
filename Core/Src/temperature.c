#include "temperature.h"
#include "i2c.h"
#include "PN532_debug.h"

void temperature_init(){
    uint8_t readBuf[6];
    uint8_t writeBuf[2] = {0xE1};
    uint8_t writeBuf2[4] = {0xAC,0x33,0x00};
    HAL_I2C_Master_Transmit(&hi2c1, AHT10_ADDRESS,writeBuf, 1,HAL_MAX_DELAY);
    HAL_I2C_Master_Transmit(&hi2c1, AHT10_ADDRESS,writeBuf2, 3,HAL_MAX_DELAY);
    // write(AHT10_ADDRESS);
    // write(0xE1);
    // translate();
    // write(AHT10_ADDRESS);
    // write(0xAC);
    // write(0x33);
    // write(0x00);
    // translate();
    HAL_Delay(75);
    // read(AHT10_ADDRESS,6);
    HAL_I2C_Master_Receive(&hi2c1, AHT10_ADDRESS,readBuf, 6,HAL_MAX_DELAY);
    uint32_t humi = ((uint32_t)readBuf[1]<<12) + ((uint32_t)readBuf[2]<<4)+((uint32_t)readBuf[3]>>4);
    uint32_t temp = ((uint32_t)readBuf[3]&0x0F)<<16 | ((uint32_t)readBuf[4]<<8) | (uint32_t)readBuf[5];
    int temperature = (temp * 200 / (1 << 20)) - 50;
    int humidity = (humi * 100 / (1 << 20));



    DMSG("Temperature: %d\n",temperature);
    DMSG("Humidity: %d\n",humidity);
}
