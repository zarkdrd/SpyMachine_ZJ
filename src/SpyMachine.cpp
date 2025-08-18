/*************************************************************************
    > File Name: src/SpyMachine.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-11
 ************************************************************************/

#include "SpyMachine.h"
#include "Get_Inifiles.h"
#include <QTimer>

class SpyMachine *myTcp;

SpyMachine::SpyMachine()
{
    IniFile::getInstance()->Load("Config.ini");
    UpScan = new class Scan("上工位");
    DownScan = new class Scan("下工位");

    PayStatus = false;
    ScanStatus = false;
    TcpIntrruptScanStatus = false;
    DownScanPath = IniFile::getInstance()->GetStringValue("Scan","ScanDown","/dev/ttyS9");
    UpScanPath = IniFile::getInstance()->GetStringValue("Scan","ScanUp","/dev/ttyS6");;

	PayMutex = PTHREAD_MUTEX_INITIALIZER;
}
SpyMachine::~SpyMachine()
{
	delete UpScan;
	delete DownScan;
}

double SpyMachine::Run_Timecnt(struct timeval *t_start, struct timeval *t_end)
{
	long int time_consumed_sec = 0;//单位秒
	long int time_consumed_usec = 0;//单位微秒
	double time_consumed;//单位毫秒

	time_consumed_sec = (t_end->tv_sec - t_start->tv_sec);
	time_consumed_usec = t_end->tv_usec - t_start->tv_usec;
	time_consumed = (double)(time_consumed_sec + (time_consumed_usec * 0.000001));

	return time_consumed * 1000;
}

bool SpyMachine::ScanCreatThread(void)
{
    //pthread_t ID1, ID2;

    if(DownScan->setInit(DownScanPath.c_str(), 0010002) == false)
    {
		log_message(ERROR, "初始化是下工位扫码枪失败");
		return false;
	}
	DownScan->setStop();

	log_message(INFO, "初始化下工位扫码枪成功");
    //pthread_create(&ID1, NULL, ScanDownThread, NULL);
    //改成QT的线程

    DownScan->start();
    log_message(INFO, "创建下工位扫码枪线程成功");

    if(ScanNum != 1)
    {
        if(UpScan->setInit(UpScanPath.c_str(), 0010002) == false)
        {//0010002 B115200
            log_message(ERROR, "初始化是上工位扫码枪失败, 将扫码枪数量减为1");
            ScanNum = 1;
            return false;
        }
        UpScan->setStop();
        log_message(INFO, "初始化是上工位扫码枪成功");
        //pthread_create(&ID2, NULL, ScanUpThread, NULL);
        UpScan->start();
        log_message(INFO, "创建上工位扫码枪线程成功");
    }
    return true;
}

void SpyMachine::SpyMachineInit(void)
{
    Init();//tcp.cpp的初始化

    UpScan->ScanInit();
    DownScan->ScanInit();
    ScanCreatThread();

    //语音模块初始化
    //CreatASpeakerThread();

}
