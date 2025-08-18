/**************************************************
     >Author: zarkdrd
     >Date: 2024-12-04 08:57:06
     >LastEditTime: 2024-12-19 17:06:12
     >LastEditors: zarkdrd
     >Description:
     >FilePath: /ZJ_SpyMachine_button_V2/include/Modbus.h
**************************************************/
#ifndef _INCLUDE_MODBUS_H_
#define _INCLUDE_MODBUS_H_
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <cstdlib>
#include <ctime>
#include <Serial.h>
using namespace std;

class Modbus
{
public:
     Modbus();
     ~Modbus();
     bool Open(string port, int baudRate, int IONum);
     bool Init();
     bool Close();
     int StatusReport();
     int InitReport();
     int HeartBeat();
     int DeviceStart();
     int DeviceStatus();
     int RecieveFrame();

public:
     class Serial *serial;
     class TcpServer *Tcp;

private:
     speed_t SetBottonBaud(int baudRate);

public:
     int IOStatus;
     int TcpPort;
     int SEQ;
     int seqnow = 0;
     unsigned char Msg[4] = {0};

private:
     string _port;
     speed_t _baudRate;
     string _IONum;

private:
     std::thread statusRequestThread;
     // std::thread statusRecieveThread;
     std::thread tcpServerThread;
};
void StatusRequestThread(class Modbus *myModbus);
void TcpServerThread(class Modbus *myModbus);
// void StatusRecieveThread(class Modbus *myModbus);

#endif // !_INCLUDE_MODBUS_H_