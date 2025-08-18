#include <QCoreApplication>
#include "SpyMachine.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // 初始化 SpyMachine
    myTcp = new SpyMachine();
    myTcp->SpyMachineInit();
    myTcp->Tcp_UpScan = myTcp->UpScan;
    myTcp->Tcp_DownScan = myTcp->DownScan;

    qDebug() << "SpyMachine has been initialized and is running.";

    // 返回事件循环
    return a.exec();
}
