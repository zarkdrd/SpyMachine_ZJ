/**************************************************
	 >Author: zarkdrd
	 >Date: 2024-12-04 09:00:44
     >LastEditTime: 2024-12-19 13:41:29
     >LastEditors: zarkdrd
	 >Description:
     >FilePath: /ZJ_SpyMachine_button_V1/src/main.cpp
**************************************************/
#include "Button.h"
#include <signal.h>
#include <iostream>
#include "Log_Message.h"

static void handler(int sig)
{
	if (sig == 2)
	{
		log_message(INFO, "退出当前进程");
	}
	else
	{
		log_message(ERROR, "进程崩溃");
	}

	sleep(2);
	exit(-1);
}
static void Exit(void)
{
	sleep(2);
	exit(0);
}

int main(void)
{
	signal(SIGINT, handler);
	signal(SIGSEGV, handler);

	class Button *myButton;
	myButton = new Button();
	if (myButton->Init() == false)
	{
		delete myButton;
		Exit();
	}
	while (1)
	{
		sleep(100);
	}

	return 0;
}