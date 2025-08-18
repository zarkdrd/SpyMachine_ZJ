/*************************************************************************
    > File Name: Scan.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#ifndef _SCAN_H_
#define _SCAN_H_

#include <time.h>
#include <sys/time.h>
#include <iostream>

#include <QJsonObject>
#include <QThread>

#include <string>
//#include "serialportcommunication.h"
#include "tcp.h"
#include "Serial.h"
//#include "Remote.h"
using namespace std;

class Scan : public Serial
{
    Q_OBJECT
	public:
        Scan(string str) : name(str){};
        ~Scan();
        void ScanInit();

		bool setInit(const char *path, speed_t speed);
		bool setStart(void);
		bool setStop(void);
		bool setExit(void);
		double Run_Timecnt(struct timeval *t_start, struct timeval *t_end);


signals:
        void dataToSend(QByteArray data);

protected:
    void run() override;

	public:
		string ScanPath;
    private:
        string name;

};

void *ScanUpThread(void *arg);
void *ScanDownThread(void *arg);

#endif //_SCAN_H_
