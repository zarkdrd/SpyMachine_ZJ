/**************************************************
     >Author: zarkdrd
     >Date: 2024-12-04 08:57:27
     >LastEditTime: 2024-12-19 17:36:18
     >LastEditors: zarkdrd
     >Description: 此部分控制按钮对接车道软件的通讯
     >FilePath: /ZJ_SpyMachine_button_V2/src/Button.cpp
**************************************************/
#include "Button.h"
#include "Log_Message.h"
#include "Modbus.h"
#include "Get_Inifiles.h"
#include "TcpServer.h"
#include "DataCheck.h"

Button::Button()
{
}

Button::~Button()
{

}

// 初始化按钮
bool Button::Init()
{
     log_message(INFO, "正在开始初始化求助按钮...");
     IniFile::getInstance()->Load("Config.ini");
     ReadConfig("Config.ini");

     myModbus = new Modbus;
     myModbus->Open(modbusPort, modbusBaudRate, modbusIONum);

     log_message(INFO, "求助按钮初始化完成");
     return true;
}

// 读取配置文件
bool Button::ReadConfig(const string &fname)
{
     try
     {
          log_message(INFO, "获取配置文件信息...");

          modbusPort = IniFile::getInstance()->GetStringValue("Modbus", "ButtonPort", "/dev/ttyS8");
          modbusBaudRate = IniFile::getInstance()->GetIntValue("Modbus", "ButtonBaudRate", 9600);
          modbusIONum = IniFile::getInstance()->GetIntValue("Modbus", "ButtonIONum", 1);
     }
     catch (...)
     {
          log_message(ERROR, "未知错误");
          return false;
     }
     return true;
}



