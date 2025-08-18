/**************************************************
     >Author: zarkdrd
     >Date: 2024-12-04 08:56:56
     >LastEditTime: 2024-12-20 10:08:53
     >LastEditors: zarkdrd
     >Description: 此部分控制串口转IO信号的Modbus通讯
     >FilePath: /ZJ_SpyMachine_button_V2/src/Modbus.cpp
**************************************************/

#include "Modbus.h"
#include "Log_Message.h"
#include "DataCheck.h"
#include "TcpServer.h"
#include "Button.h"
#include "Get_Inifiles.h"

Modbus::Modbus()
{
}

Modbus::~Modbus()
{
     Close();
}
bool Modbus::Open(string port, int baudRate, int IONum)
{
     IOStatus = 0;
     _port = port;
     _baudRate = baudRate;
     _IONum = IONum;
     Init();

     return true;
}
bool Modbus::Init()
{

     IniFile::getInstance()->Load("Config.ini");
     TcpPort = IniFile::getInstance()->GetIntValue("Socket", "TcpPort", 9800);

     Tcp = new TcpServer(TcpPort);
     Tcp->Open();
     tcpServerThread = std::thread(TcpServerThread, this);

     serial = new Serial;
     serial->openSerial(_port.c_str());
     serial->setSerial(_baudRate);

     log_message(INFO, "打开转换器 [%s : %d] 成功", _port.c_str(), _baudRate);
     statusRequestThread = std::thread(StatusRequestThread, this);
     // statusRecieveThread = std::thread(StatusRecieveThread, this);
     log_message(INFO, "已经开启了串口转换监视线程");

     return true;
}

bool Modbus::Close()
{
     delete Tcp;
     delete serial;
     statusRequestThread.join();
     tcpServerThread.join();
     return true;
}

// 服务器线程
void TcpServerThread(class Modbus *myModbus)
{
     log_message(INFO, "TCP服务器线程已启动,开始监视并上报IO状态...");
     while (1)
     {
          if (myModbus->Tcp->isOpen == false)
          {
               usleep(100 * 1000); // 这里防止主线程退出
               continue;
          }
          myModbus->RecieveFrame();
     }
}

// 请求转换器的IO状态线程，一直给转换器发送请求指令
void StatusRequestThread(class Modbus *myModbus)
{
     int DataLen = 0;
     log_message(INFO, "开始IO状态查询。");
     // 状态查询帧，查询8个IO信号不要校验
     unsigned char statusRequest[] = {0x01, 0x02, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00};
     while (1)
     {
          unsigned char RecvData[256] = {0};
          // 写入状态查询帧
          if (myModbus->serial->writeData(statusRequest, 8) == false)
          {
               // log_message(WARN, "与串口的通讯失败，数据发送未成功");
               continue;
          }

          usleep(200 * 1000); // 等待数据返回

          // 读取状态数据
          DataLen = myModbus->serial->readData(RecvData, sizeof(RecvData), 1, 0);

          if (DataLen > 0)
          {
               if (RecvData[3] != 0)
               {
                    log_message(INFO, "司机按了求助按钮, IO状态发生变化, 上传报告指令");
                    if (myModbus->Tcp->isOpen == true)
                    {
                         myModbus->StatusReport();
                         sleep(1);
                    }
                    else
                    {
                         continue;
                    }
               }
               else
               {
                    continue;
               }
          }
     }
}

// IO状态报告数据帧
int Modbus::StatusReport()
{
     unsigned char reportdata[1024] = {};
     unsigned char crc[2] = {};
     int datalen = 0;

     reportdata[datalen++] = 0xFF; // 帧开始标志,2字节
     reportdata[datalen++] = 0xFF;

     reportdata[datalen++] = 0x00; // 版本信息号,1字节

     if (SEQ = 0x09)
     {
          reportdata[datalen++] = 0x01; // 帧序列号,1字节
     }
     else
     {
          reportdata[datalen++] = SEQ; // 帧序列号,1字节
     }

     reportdata[datalen++] = 0x00; // 帧长度,4字节
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x07;

     for (int i = 0; i < 4; ++i)
     {
          reportdata[datalen++] = rand() % 256; // 生成 0 到 255 之间的随机数
     }

     reportdata[datalen++] = 0x7C; // 数据域具体内容,3字节
     reportdata[datalen++] = 0x0D;
     reportdata[datalen++] = 0x00;

     calcCrc16(&reportdata[2], datalen - 2, &crc[0]); // CRC16校验
     memcpy(&reportdata[datalen], &crc[0], 2);
     datalen += 2;

     Tcp->WriteByte(&reportdata[0], datalen);
     hex_message(INFO, "发出IO状态报告数据帧:", &reportdata[0], datalen);

     return 0;
}

// 初始化回复帧
int Modbus::InitReport()
{
     unsigned char reportdata[1024] = {};
     unsigned char crc[2] = {};
     int datalen = 0;

     reportdata[datalen++] = 0xFF; // 帧开始标志,2字节
     reportdata[datalen++] = 0xFF;

     reportdata[datalen++] = 0x00; // 版本信息号,1字节

     reportdata[datalen++] = SEQ; // 帧序列号,1字节

     reportdata[datalen++] = 0x00; // 帧长度,4字节
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x1C;

     reportdata[datalen++] = Msg[0];
     reportdata[datalen++] = Msg[1];
     reportdata[datalen++] = Msg[2];
     reportdata[datalen++] = Msg[3];

     reportdata[datalen++] = 0x7A;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x15; // 后面的数据长度 rlen
     // 设备信息rinfo
     // 设备厂家代码
     reportdata[datalen++] = 0x01;
     // 设备厂家名称
     reportdata[datalen++] = 0xB0;
     reportdata[datalen++] = 0xA3;
     reportdata[datalen++] = 0xCC;
     reportdata[datalen++] = 0xD8;
     reportdata[datalen++] = 0xCB;
     reportdata[datalen++] = 0xB9;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     // 设备型号
     reportdata[datalen++] = 0xB0;
     reportdata[datalen++] = 0xA3;
     reportdata[datalen++] = 0xCC;
     reportdata[datalen++] = 0xD8;
     reportdata[datalen++] = 0xCB;
     reportdata[datalen++] = 0xB9;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     // 设备内软件版本号
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x01;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;

     calcCrc16(&reportdata[2], datalen - 2, &crc[0]); // CRC16校验
     memcpy(&reportdata[datalen], &crc[0], 2);
     datalen += 2;

     Tcp->WriteByte(&reportdata[0], datalen);
     hex_message(INFO, "发出初始化报告数据帧:", &reportdata[0], datalen);

     return 0;
}

int Modbus::HeartBeat()
{
     unsigned char reportdata[1024] = {};
     unsigned char crc[2] = {};
     int datalen = 0;

     reportdata[datalen++] = 0xFF; // 帧开始标志,2字节
     reportdata[datalen++] = 0xFF;

     reportdata[datalen++] = 0x00; // 版本信息号,1字节

     reportdata[datalen++] = SEQ; // 帧序列号,1字节

     reportdata[datalen++] = 0x00; // 帧长度,4字节
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x09;

     reportdata[datalen++] = Msg[0];
     reportdata[datalen++] = Msg[1];
     reportdata[datalen++] = Msg[2];
     reportdata[datalen++] = Msg[3];

     reportdata[datalen++] = 0x7F;
     // 获取当前的 Unix 时间戳
     std::time_t timestamp = std::time(nullptr); // 获取当前时间戳

     // 将时间戳转换为大端字节序（高位在前）
     unsigned char timestampBytes[4];

     // 将 4 字节的时间戳拆分为大端字节序
     timestampBytes[0] = (timestamp >> 24) & 0xFF; // 最高字节
     timestampBytes[1] = (timestamp >> 16) & 0xFF;
     timestampBytes[2] = (timestamp >> 8) & 0xFF;
     timestampBytes[3] = timestamp & 0xFF; // 最低字节

     // 插入 4 字节时间戳
     for (int i = 0; i < 4; ++i)
     {
          reportdata[datalen++] = timestampBytes[i];
     }

     calcCrc16(&reportdata[2], datalen - 2, &crc[0]); // CRC16校验
     memcpy(&reportdata[datalen], &crc[0], 2);
     datalen += 2;

     Tcp->WriteByte(&reportdata[0], datalen);
     hex_message(INFO, "发出心跳数据帧:", &reportdata[0], datalen);

     return 0;
}

int Modbus::DeviceStart()
{
     unsigned char reportdata[1024] = {};
     unsigned char crc[2] = {};
     int datalen = 0;

     reportdata[datalen++] = 0xFF; // 帧开始标志,2字节
     reportdata[datalen++] = 0xFF;

     reportdata[datalen++] = 0x00; // 版本信息号,1字节

     // if (SEQ < 0x09)
     // {
     //      SEQ += 1;
     //      seqnow = SEQ;
     // }
     // else
     // {
     //      SEQ = 0x01;
     //      seqnow = SEQ;
     // }
     reportdata[datalen++] = SEQ; // 帧序列号,1字节

     reportdata[datalen++] = 0x00; // 帧长度,4字节
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x06;

     reportdata[datalen++] = Msg[0];
     reportdata[datalen++] = Msg[1];
     reportdata[datalen++] = Msg[2];
     reportdata[datalen++] = Msg[3];

     reportdata[datalen++] = 0x7B;
     reportdata[datalen++] = 0x00;

     calcCrc16(&reportdata[2], datalen - 2, &crc[0]); // CRC16校验
     memcpy(&reportdata[datalen], &crc[0], 2);
     datalen += 2;

     Tcp->WriteByte(&reportdata[0], datalen);
     hex_message(INFO, "发出心跳数据帧:", &reportdata[0], datalen);

     return 0;
}

int Modbus::DeviceStatus()
{
     unsigned char reportdata[1024] = {};
     unsigned char crc[2] = {};
     int datalen = 0;

     reportdata[datalen++] = 0xFF; // 帧开始标志,2字节
     reportdata[datalen++] = 0xFF;

     reportdata[datalen++] = 0x00; // 版本信息号,1字节

     reportdata[datalen++] = SEQ; // 帧序列号,1字节

     reportdata[datalen++] = 0x00; // 帧长度,4字节
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x00;
     reportdata[datalen++] = 0x06;

     reportdata[datalen++] = Msg[0];
     reportdata[datalen++] = Msg[1];
     reportdata[datalen++] = Msg[2];
     reportdata[datalen++] = Msg[3];

     reportdata[datalen++] = 0x7D;
     reportdata[datalen++] = 0x00;

     calcCrc16(&reportdata[2], datalen - 2, &crc[0]); // CRC16校验
     memcpy(&reportdata[datalen], &crc[0], 2);
     datalen += 2;

     Tcp->WriteByte(&reportdata[0], datalen);
     hex_message(INFO, "发出心跳数据帧:", &reportdata[0], datalen);

     return 0;
}

int Modbus::RecieveFrame()
{
     int i;
     int ret, Index1 = -1, Index2 = 0, pos = 0;
     int Command_Len, Frame_Data_Len; // 这里用Command_Len表示不同类型数据帧的长度，Frame_Data_Len表示接收到的数据帧长度
     unsigned char Recv_Data_Min[2048];
     unsigned char Recv_Data[2048];
     unsigned char Recv_Data_bak[2048];
     unsigned char crc16[2] = {0};

     while (1)
     {
          ret = Tcp->RecvByte(Recv_Data_Min, sizeof(Recv_Data_Min));
          if (ret <= 0)
          {
               log_message(ERROR, "recv 返回值 [%d] 错误描述 [%s]", ret, strerror(errno));
               log_message(ERROR, "客户端断开连接，等待重连...");
               Tcp->Close();
               return false;
          }
          hex_message(INFO, "接收到数据帧内容为：", Recv_Data_Min, ret);
          /**将获取到的数据进行保存**/
          memcpy(Recv_Data + pos, Recv_Data_Min, ret);

          pos += ret;

          if (pos < 4)
          {
               continue;
          }
     Find_Frame:
          for (i = Index2; i < pos - 1; i++)
          {
               /**找到数据头**/
               if ((Recv_Data[i] == 0xFF) && (Recv_Data[i + 1] == 0xFF))
               {
                    Index1 = i;
                    break;
               }
          }
          if (Index1 < 0)
          {
               // cout << "现在的数据：" << Recv_Data[Index1] << endl;
               /**未找到数据头，清空数据**/
               Index2 = 0;
               pos = 0;
               continue;
          }
          if (pos - Index1 < 7)
          {
               continue;
          }
          else
          {
               /**获取指令长度**/
               Command_Len = Recv_Data[i + 7];
          }
          if (Command_Len > (pos - Index1))
          {
               /**数据帧不完整**/
               continue;
          }
          else if (Command_Len < (pos - Index1))
          {
               /**大于一帧数据**/
               Frame_Data_Len = Command_Len;
               Index2 = Index1 + Frame_Data_Len;
          }
          else
          {
               /**刚好一帧数据**/
               Index2 = 0;
               Frame_Data_Len = Command_Len;
          }
          // printf("Index2 = %d\n", Index2);
          // 调用 CRC 校验函数
          calcCrc16(&Recv_Data[Index1 + 2], ret - 4, crc16);
          printf("crc16[0]=%x\n", crc16[0]);
          printf("crc16[1]=%x\n", crc16[1]);
          printf("Recv_Data[Index1 + ret - 2]=%x\n", Recv_Data[Index1 + ret - 2]);
          printf("Recv_Data[Index1 + ret - 1]=%x\n", Recv_Data[Index1 + ret - 1]);
          if (crc16[0] == Recv_Data[Index1 + ret - 2] && crc16[1] == Recv_Data[Index1 + ret - 1])
          {
               Msg[0] = Recv_Data[Index1 + 8];
               Msg[1] = Recv_Data[Index1 + 9];
               Msg[2] = Recv_Data[Index1 + 10];
               Msg[3] = Recv_Data[Index1 + 11];
               SEQ = Recv_Data[Index1 + 3] >> 4;
               printf("Recv_Data[Index1 + 3]=%x\n", Recv_Data[Index1 + 3]);
               printf("Recv_Data[Index1 + 3] >> 4=%x\n", Recv_Data[Index1 + 3] >> 4);
               log_message(INFO, "校验计算成功");
               switch (Recv_Data[Index1 + 12])
               {
               case 0x7A:
                    log_message(INFO, "收到初始化指令帧");
                    InitReport();
                    break;
               case 0x7B:
                    log_message(INFO, "收到设备开关指令帧");
                    DeviceStart();
                    break;
               case 0x7C:
                    log_message(INFO, "收到设备状态指令帧");
                    DeviceStatus();
                    break;
               case 0x7F:
                    log_message(INFO, "收到设备心跳指令帧");
                    HeartBeat();
                    break;
               default:
                    log_message(ERROR, "未知的指令帧，指令执行错误！");
               }
          }
          else
          {
               log_message(ERROR, "校验失败，继续寻找数据帧。");
               /**说明这个数据帧是错的，找第二个头**/
               // hex_message(ERROR, "Recv Tcp data err:", &Recv_Data[Index1], Frame_Data_Len);
               for (i = Index1 + 1; i < pos - 1; ++i)
               {
                    /**找到数据头**/
                    if (Recv_Data[i] == 0xFF && Recv_Data[i + 1] == 0xFF)
                    {
                         Index1 = -1;
                         Index2 = i;
                         goto Find_Frame;
                    }
               }
               Index2 = 0;
               pos = 0;
               continue;
          }
          if (Index2 == 0)
          {
               /**无拼帧情况**/
               pos = 0;
               Index1 = -1;
               Index2 = 0;
               memset(Recv_Data, 0, sizeof(Recv_Data));
               continue;
          }
          if (Index2 > 0)
          {
               /**有拼帧情况**/
               pos = pos - Index2;
               memcpy(Recv_Data_bak, Recv_Data + Index2, pos);
               memset(Recv_Data, 0, sizeof(Recv_Data));
               memcpy(Recv_Data, Recv_Data_bak, pos);
          }

          if (pos < 4)
          {
               /**不够完整的帧**/
               Index1 = -1;
               Index2 = 0;
               continue;
          }
          /**帧长度充足，再次解析帧**/
          Index1 = -1;
          Index2 = 0;
          goto Find_Frame;
     }
}