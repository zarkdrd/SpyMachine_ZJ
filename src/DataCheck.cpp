/**************************************************
     >Author: zarkdrd
     >Date: 2024-12-04 13:51:43
     >LastEditTime: 2024-12-05 09:59:18
     >LastEditors: zarkdrd
     >Description:
     >FilePath: /ZJ_SpyMachine_button/src/DataCheck.cpp
**************************************************/
#include "DataCheck.h"

uint16_t ModbusCRCCalc(unsigned char *pbuf, unsigned char nlen)
{
     unsigned int index;
     unsigned char crch = 0xFF; // 高CRC字节
     unsigned char crcl = 0xFF; // 低CRC字节

     while (nlen--) // 计算指定长度的CRC
     {
          index = crch ^ *pbuf++;
          crch = crcl ^ TabH[index];
          crcl = TabL[index];
     }

     return ((crch << 8) | crcl);
}

int calcCrc16(const unsigned char *byFrame, int nFrameLen, unsigned char *byCrc16)
{
     if (byFrame == nullptr || byCrc16 == nullptr)
     {
          return 0;
     }
     unsigned short crc = 0xffff, cnt, k;
     for (cnt = 0; cnt < nFrameLen; ++cnt)
     {
          crc ^= byFrame[cnt];
          for (k = 0; k < 8; ++k)
          {
               if (crc & 0x1)
               {
                    crc = (crc >> 1) ^ 0x8408;
               }
               else
               {
                    crc = (crc >> 1);
               }
          }
     }
     crc = (~crc) & 0xffff;
     byCrc16[0] = ((crc >> 8) & 0xff);
     byCrc16[1] = crc & 0xff;
     return 0;
}