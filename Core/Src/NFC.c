#include "NFC.h"
#include "i2c.h"
#include "PN532.h"
#include "OLED.h"

#include "PN532_debug.h"
#include "stdbool.h"
//创建对象
uint8_t uid[6]={0,0,0,0,0,0};

void NFC_Init(){
    
    uint32_t version =getFirmwareVersion();
    if(!version){
        DMSG("NFC init failed!\r\n");
        while(1);
    }
    SAMConfig();
    DMSG("NFC init success!\r\n");
}

bool NFC_ReadCard(){
    // OLED_ShowString(3,1,"read card...");
    // uint8_t uid[]={0,0,0,0,0,0,0};
    uint8_t uidLength;
    uint8_t success = readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength,500);
    // OLED_ShowString(4,1,"read success");
    DMSG("read card Function:\r\n");
    DMSG("success:%d\r\n",success);
    
    if(success){
        DMSG("Found card:\r\n");
        for(uint8_t i=0;i<uidLength;i++){
            DMSG_HEX(uid[i]);
            DMSG(" ");
        }
        DMSG("\r\n");
        return  true;
    }
    DMSG("No card found!\r\n");
    return false;

}