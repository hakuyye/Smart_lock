#include "spi.h"
#include "Flash.h"
#include "PN532_debug.h"
#include "NFC.h"
#include "stdbool.h"

uint8_t ID_Dequeue[10][4]={0};
uint8_t ID_Length=0x00;



void Flash_Init(){
    //擦除扇区
  uint8_t writeEnableCmd[]={0x06};
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1,writeEnableCmd,1,HAL_MAX_DELAY);
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
  uint8_t sectorErase[]={0x20,0x00,0x00,0x00};//24位扇区地址
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1,sectorErase,4,HAL_MAX_DELAY);
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
  HAL_Delay(100);
  //擦除完成
}

void Flash_Write(){
    Flash_Init();
    HAL_Delay(100);
    //写使能
    uint8_t writeEnableCmd[]={0x06};
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1,writeEnableCmd,1,HAL_MAX_DELAY);
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    DMSG("Write Enable\r\n");
   
}

/**
 * @brief  比对是否出现重复卡片
 * @param  mode 0:检查卡，1:删除卡 2：添加卡
*/
bool compareID(uint8_t mode){
    for(int i=0;i<ID_Length;i++){
        if(uid[0]==ID_Dequeue[i][0]&&uid[1]==ID_Dequeue[i][1]&&uid[2]==ID_Dequeue[i][2]&&uid[3]==ID_Dequeue[i][3]){
            if(ID_Length==1&&mode==1){
                return true;
            }
            DMSG("Repeat Card!\r\n");
            if(mode==1&&ID_Length>1){//删除卡片
                for(int j=i;j<ID_Length-1;j++){
                    ID_Dequeue[j][0]=ID_Dequeue[j+1][0];
                    ID_Dequeue[j][1]=ID_Dequeue[j+1][1];
                    ID_Dequeue[j][2]=ID_Dequeue[j+1][2];
                    ID_Dequeue[j][3]=ID_Dequeue[j+1][3];
                }
                ID_Length--;
                DMSG("Delete Card cmd\r\n");
            }
            return false;//重复

        }
    }
    if(mode==2){//添加卡片
        for(int i=0;i<4;i++){
            ID_Dequeue[ID_Length][i]=uid[i];
        }
        ID_Length++;
        DMSG("Add Card cmd\r\n");
    }
    return true;//不存在重复
}

/**
 * @brief  上电读卡
*/
void readFlash(){
    uint8_t readDataCmd[]={0x03,0x00,0x00,0x00};
    uint8_t IDCmd[5];

    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1,readDataCmd,4,HAL_MAX_DELAY);

    HAL_SPI_Receive(&hspi1,&ID_Length,1,HAL_MAX_DELAY);
    if(ID_Length>0x0A)ID_Length=0x00;
    DMSG("ID_Length:");DMSG_HEX(ID_Length);DMSG("\r\n");
    
    DMSG("ID_Dequeue:\r\n");
    for(int i=0;i<ID_Length;i++){
        HAL_SPI_Receive(&hspi1,IDCmd,4,HAL_MAX_DELAY);
        ID_Dequeue[i][0]=IDCmd[0];
        ID_Dequeue[i][1]=IDCmd[1];
        ID_Dequeue[i][2]=IDCmd[2];
        ID_Dequeue[i][3]=IDCmd[3];
        DMSG_HEX(IDCmd[0]);DMSG(" ");
        DMSG_HEX(IDCmd[1]);DMSG(" ");
        DMSG_HEX(IDCmd[2]);DMSG(" ");
        DMSG_HEX(IDCmd[3]);DMSG("\r\n");
    }   
    
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
}

/**
 * @brief  添加卡，验证
 * 
*/
bool Verify_AddCard(){
    DMSG("Verify Card...\r\n");
   
    uint32_t time=HAL_MAX_DELAY;
    while(NFC_ReadCard()==false){
        OLED_Clear();
        OLED_ShowString(2,1,"Verifying Card..",12);
        time--;
        HAL_Delay(100);
        if(time==0){
            DMSG("\r\n time out,no card!\r\n");
            OLED_Clear();
            OLED_ShowString(2,1,"time out!!",12);
            return false;
        }
    }

    if(compareID(0)==false){
        DMSG("Permission granted!\r\n");
        OLED_Clear();
        OLED_ShowString(2,1,"Permission!! ",12);
        return true;
    }
    else{
        DMSG("No Permission!\r\n");
        OLED_Clear();
        OLED_ShowString(2,1,"No Permission!",12);
        return false;
    }
}

void Face_Recognition(){
    if(Verify_AddCard()){
        DMSG("...\r\n");
        HAL_UART_Transmit_IT(&huart3,(uint8_t*)"1",1);
        HAL_Delay(1000);
        
    }
    else{
        OLED_Clear();
        OLED_ShowString(2,1,"Failed");
        return;
    }
}
/**
 * @brief  写入Flash
 * @param  mode 1:添加卡，0:删除卡
*/
void writeFlash(){
    uint8_t WriteIDCmd[4];
    uint8_t padeProgCmd[]={0x02,0x00,0x00,0x00};

    //如果没有重复卡片
        Flash_Write();//擦除扇区,写使能

    DMSG("Read ID Cmd:");
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1,padeProgCmd,4,HAL_MAX_DELAY);//写数据命令
    HAL_SPI_Transmit(&hspi1,&ID_Length,1,HAL_MAX_DELAY);//写入ID数量
    for(int i=0;i<ID_Length;i++){
        WriteIDCmd[0]=ID_Dequeue[i][0];
        WriteIDCmd[1]=ID_Dequeue[i][1];
        WriteIDCmd[2]=ID_Dequeue[i][2];
        WriteIDCmd[3]=ID_Dequeue[i][3];
        // DMSG_HEX(WriteIDCmd[0]);DMSG(" ");
        // DMSG_HEX(WriteIDCmd[1]);DMSG(" ");
        // DMSG_HEX(WriteIDCmd[2]);DMSG(" ");
        // DMSG_HEX(WriteIDCmd[3]);DMSG("\r\n");
        HAL_SPI_Transmit(&hspi1,WriteIDCmd,4,HAL_MAX_DELAY);
    }
    DMSG("\r\n");
    readFlash();
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
    //写入矩阵，将矩阵存入Flash

  
}

/**
 * @brief  保存ID
*/
void Save_ID(){
    uint32_t time=10;
    //权限验证
    if(Verify_AddCard()){
        DMSG("...\r\n");
        HAL_Delay(1000);
        
    }
    else{
        OLED_Clear();
        OLED_ShowString(2,1,"Failed");
        return;
    }
    //读卡
    OLED_Clear();
    OLED_ShowString(2,1,"Reading CardID",12);
    DMSG("Reading Card...\r\n");
    while(time--){
    if(NFC_ReadCard()){  
        OLED_Clear();
        OLED_ShowString(2,1,"Read Success!",12);
        DMSG("Read Card Success\r\n");
        // HAL_GPIO_TogglePin(LED_GPIO_Port,LED_Pin);
        
        break;
    }
    HAL_Delay(1000);//1s
    }
    if(time<1){
        DMSG("Read Card Error\r\n");
    OLED_ShowString(2,1,"Read Card Error!",12);
    }
    

    if(compareID(2)){
        DMSG("=====================");
        writeFlash();
    }
}

void LOCK_NFCSCAN(){
    uint32_t time=HAL_MAX_DELAY;
    while(NFC_ReadCard()==false){
        OLED_ShowString(2,1,"Scanning Card...",12);
        time--;
        HAL_Delay(100);
        if(time==0){
            DMSG("\r\n time out,no card!\r\n");
            OLED_ShowString(2,1,"Don't Find Card!",12);
            return;
        }
    }
    if(compareID(0)==false){
        char ble_cmd[12];
        ble_cmd[0]='3';
        ble_cmd[1]='1';
        char m='a';
        char n='A';
        printf("a=%d  A=%d\r\n",m,n);
        for(int i=0,j=2;i<4;i++,j+=2){
            m=uid[i]/16;
            n=uid[i]%16;
            if(m<10){
                ble_cmd[j]=m+'0';
            }else{
                ble_cmd[j]=m-10+'A';
            }
            if(n<10){
                ble_cmd[j+1]=n+'0';
            }else{
                ble_cmd[j+1]=n-10+'A';
            }
        }
        ble_cmd[10]='1';

        //开锁
        OLED_ShowString(2,1,"Open the Lock!",12);
        HAL_GPIO_WritePin(LOCK_GPIO_Port,LOCK_Pin,GPIO_PIN_SET);
        HAL_Delay(2000);
        HAL_GPIO_WritePin(LOCK_GPIO_Port,LOCK_Pin,GPIO_PIN_RESET);
        for(int i=0;i<11;i++){
            DMSG("%c ",ble_cmd[i]);
        }
        HAL_UART_Transmit(&huart1,(uint8_t*)ble_cmd,11,HAL_MAX_DELAY);
        DMSG("open!\r\n");
        

    }
    else{
        //关锁
        DMSG("No Card!\r\n");
        OLED_Clear();
        OLED_ShowString(2,1,"No Card!",12);
    }
    HAL_Delay(1000);
}

void ID_Delete(){

    DMSG("Read Card which want to delete...\r\n");
    OLED_ShowString(2,1,"Delete Card scan",16);

    uint32_t time=HAL_MAX_DELAY;
    while(NFC_ReadCard()==false){
        time--;
        HAL_Delay(100);
        if(time==0){
            OLED_Clear();
            OLED_ShowString(2,1,"Don't Find Card!",12);
            DMSG("\r\n time out,no card!\r\n");
            return;
        }
    }
    time=HAL_MAX_DELAY;
    if(compareID(1)==false){
        // while(time--){
        //     if(KEYNum==1){
        //         writeFlash();
        //         KEYNum=0;
        //         break;
        //     }
        // }
        //  if(time<1){
        //     DMSG("Time out!\r\n");
        //     return;
        //  }
        writeFlash();
        DMSG("Delete Success!\r\n");
        OLED_Clear();
        OLED_ShowString(2,1,"Delete Success!",12);

    }
    else{
        if(ID_Length==1){
            OLED_Clear();
            OLED_ShowString(2,1,"ONLY ONE Card! ",12);
            DMSG("ONLY ONE Card!  cannot delete!\r\n");

        }
        else{
            OLED_Clear();
            OLED_ShowString(2,1,"Don't Find Card!",12);
            DMSG("No Card!\r\n");
        }
        
        return;
    }
    
}