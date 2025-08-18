/*************************************************************************
    > File Name: include/SpyMachine.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-11
 ************************************************************************/

#ifndef _INCLUDE_SPYMACHINE_H_
#define _INCLUDE_SPYMACHINE_H_

#include <iostream>
#include <fstream>
#include <pthread.h>

#include "Scan.h"
//#include "ICReader.h"
//#include "HttpServer.h"
//#include "serialportcommunication.h"
#include "Remote.h"
//#include "aspeakerthread.h"
//#include "widget.h"
#include "tcp.h"
#include "Log_Message.h"

extern class SpyMachine *myTcp;


using namespace std;

class SpyMachine : public Remote , public Tcp
{
	public:
		SpyMachine();
		~SpyMachine();
        //void readCfg(void);
		void SpyMachineInit(void);
		double Run_Timecnt(struct timeval *t_start, struct timeval *t_end);
		bool PayStatus;
	public:
		int ScanNum;
		bool ScanStatus;
        bool TcpIntrruptScanStatus;

		pthread_mutex_t PayMutex;
		struct timeval Scant_start, Scant_end;

        string UpScanPath;
		string DownScanPath;
		class Scan *UpScan;
		class Scan *DownScan;

		void ScanStart(void);
		void ScanStop(void);
        int ScanRemoteControl( char *ScanData, int DataLen);
		bool ScanCreatThread(void);
	public:
        //int   ICReaderNum;
        //bool  ICReaderStatus;	/**读卡器操作0-空闲 1-读卡 2-支付 3-重取TAC 4-清入口信息**/
        //class ICReader *UpICReader;
        //class ICReader *DownICReader;
        bool CreateICReaderThread(void);
        //bool CreatASpeakerThread(void);
    public:
        //class ASpeakerThread  *A;


	public:
        //void TcpInit();
	public:
        //QTcpSocket *client_Socket;
        int *fd;
	public:
        // Widget *ui;
        //Tcp *t;
};

void SpyMachineInit(void);

#endif //_INCLUDE_SPYMACHINE_H_
