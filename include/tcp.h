#ifndef TCP_H
#define TCP_H
#include <sys/time.h>
#include <unistd.h>
#include <cstdio>
#include <string.h>
#include <iostream>

#include <QTcpServer>  
#include <QTcpSocket>
#include <QObject>
#include <QDataStream>
#include <QDateTime>
//#include <QByteArray>
//#include <QString>
#include <QTextCodec>
#include "Scan.h"
#include "Log_Message.h"
#include "aspeakerthread.h"
//#include "SpyMachine.h"

using namespace std;
//extern class SpyMachine *myTcp;
class Tcp : public QObject
{
    Q_OBJECT
public:
    Tcp(QObject *parent = nullptr);
    static Tcp& GetInstance();
public:
    void tcpHandle_0x6A(QTcpSocket *socket, QByteArray qbarr);
    void tcpHandle_0x6B(QTcpSocket *socket, QByteArray qbarr);
//    void tcpHandle_0x6C(QTcpSocket *socket, QByteArray qbarr);
    void tcpHandle_0x6D(QTcpSocket *socket, QByteArray qbarr);
    void tcpHandle_0x6F(QTcpSocket *socket, QByteArray qbarr);

    void packageAndSend(QTcpSocket *socket, QByteArray qbarr);


public slots:
    void onNewConnection();
    void onReadyRead();
    void packageAndSend_slot(QByteArray qbarr);

public:
    bool Init();
    bool CreatASpeakerThread(void);
    void CommunicationAnalysis(QByteArray qbarr, QTcpSocket *socket);
public://工具函数
    bool setSystemTime(const struct timeval &tv);
    int getQByeArrayLen(QByteArray qbarr, int start, int len);
    int32_t qByteArrayToInt32BE(const QByteArray &ba);
    //void calcCrc16(const unsigned char *byFrame, int nFrameLen, unsigned char*byCrc16);
    void calcCrc16(QByteArray *byFrame, int nFrameLen, unsigned char*byCrc16);
    bool checkcalcCrc16(QByteArray *byFrame);
    int onDealMsg(QByteArray &strRecv, int nLen, QTcpSocket *socket);
    int findFFFF(const QByteArray &array);
    void printfQByteArray(QString hexByteAll, QByteArray qbarr);
public://扫码头的相关声明
    void ScanStart(void);
    void ScanStop(void);
    class Scan *Tcp_UpScan;
    class Scan *Tcp_DownScan;
    int Tcp_ScanNum = 2;
    unsigned char NowSEQ = 0x00;
public:
    QTcpSocket *socket_Scan;
    bool testStatus = true;

private:
    QTcpServer *tcpserver;
    ASpeakerThread  *A;
    QByteArray m_strRecvData;

};
#endif // TCP_H
