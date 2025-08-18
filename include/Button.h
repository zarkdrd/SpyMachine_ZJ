/**************************************************
     >Author: zarkdrd
     >Date: 2024-12-04 08:57:35
     >LastEditTime: 2024-12-19 17:28:04
     >LastEditors: zarkdrd
     >Description:
     >FilePath: /ZJ_SpyMachine_button_V2/include/Button.h
**************************************************/
#ifndef _INCLUDE_BUTTON_H_
#define _INCLUDE_BUTTON_H_

#include <thread>
#include <string>
using namespace std;

class Button
{
public:
     Button();
     ~Button();
     bool Init();
     bool ReadConfig(const string &fname);
     int StatusReport();

public:
     string modbusPort;
     int modbusBaudRate;
     int modbusIONum;
public:
     int tempIOStatus;


public:
     class Modbus *myModbus;
};
#endif