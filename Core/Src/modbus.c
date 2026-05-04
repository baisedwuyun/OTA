#include "modbus.h"
#include "stdint.h"
#include <stdio.h>
#include "gpio.h"
#include "aht20.h"
#include "ina226.h"
#include "adc.h"
#include "i2c.h"
#include "mb.h"



//定义一个定时器500ms到标志位,刷新各种硬件的状态
__IO  uint8_t TIm1_Timeout_Flag = 0; 
uint8_t SlaveAddress = 1; // 设备的默认地址是1
__IO  uint8_t Modify_SlaveAdress_Flag = 0; // 修改从机地址标志位


uint8_t Write_SlaveAddress(uint8_t addr, uint8_t data)
{
  	// i  是eeprom的内存地址 
		// AT24C02_ADDRESS_WRITE 是24c02的地址
		// 1000 是超时时间 
		HAL_I2C_Mem_Write(&hi2c1, AT24C02_ADDRESS_WRITE,addr,I2C_MEMADD_SIZE_8BIT,&data,1, 1000); 
    return SET;
}

uint8_t Read_SlaveAddress(uint8_t addr, uint8_t *pdata)
{
  	// i  是eeprom的内存地址 
		// AT24C02_ADDRESS_READ 是24c02的地址
		// 1000 是超时时间 
		HAL_I2C_Mem_Read(&hi2c1, AT24C02_ADDRESS_READ,addr,I2C_MEMADD_SIZE_8BIT,pdata,1,1000); 
    //eeprom 刚开始没有被写入过，初始值是0
    if(*pdata == 0)
    {
      *pdata = 1;
    }
    return SET;
}

void Modbus_Init(void)
{
   // 从EEPROM中读取设备地址，如果没有被写入过，默认地址是1
  Read_SlaveAddress(0,&SlaveAddress);
  printf("SlaveAddress= %d\n", SlaveAddress);
  eMBInit(MB_RTU, SlaveAddress, 0, 115200, MB_PAR_NONE);      // 初始化modbus为RTU方式，波特率115200，无校验
  eMBEnable();
}


void Modbus_Parse(void)
{

    if (TIm1_Timeout_Flag) // 500ms 执行一次 
    {
        TIm1_Timeout_Flag = 0; // 刷新各种硬件的状态
        AHT20_Read(); // 读取AHT20的温湿度数据，存储REG_HOLD_BUF中，供Modbus通信使用
        INA226_Read(); // 读取INA226的电压、电流和功率数据，存储REG_HOLD_BUF中，供Modbus通信使用
        ADC_VR_CPU_Read(); // 读取ADC的电压和温度数据，存储REG_HOLD_BUF中，供Modbus通信使用
    } 

    if (Modify_SlaveAdress_Flag) // 如果修改从机地址标志位被置位，说明需要修改从机地址
    {
      Modify_SlaveAdress_Flag = 0; // 修改从机地址标志位清零
      SlaveAddress = REG_HOLD_BUF[9]; // 从寄存器中读取新的从机地址
      //printf("SlaveAddress= %d\n", SlaveAddress);
      Write_SlaveAddress(0, SlaveAddress); // 将新的从机地址写入EEPROM
      HAL_Delay(10); // 等待EEPROM写入完成,eeprom必须延迟10ms以上才能完成写入操作
      eMBDisable(); // 禁止modbus通信
      eMBClose(); // 关闭modbus通信
      Modbus_Init(); // 重新初始化modbus通信，使新的从机地址生效
    }
    


      if (REG_HOLD_BUF[0] & LED1_CMD)
      {
        LED_Control(LED1, ON);
      }
      else
      {
        LED_Control(LED1, OFF);
      }
      //LED2*********************************************/
      if (REG_HOLD_BUF[0] & LED2_CMD)
      {
        LED_Control(LED2, ON);
      }
      else
      {
        LED_Control(LED2, OFF);
      }
    //BEEP*********************************************/
     if (REG_HOLD_BUF[0] & BEEP_CMD)
      {
        BEEP_Control(ON);
      }
      else
      {
        BEEP_Control(OFF);
      }
    //RELAY*********************************************/
      if (REG_HOLD_BUF[0] & RELAY_CMD)
      {
        RELAY_Control(ON);
      }
      else
      {
        RELAY_Control(OFF);
      }
}
