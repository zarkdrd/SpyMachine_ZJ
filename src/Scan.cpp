/*************************************************************************
    > File Name: Scan.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#include "Scan.h"
#include "SpyMachine.h"
#include "Log_Message.h"


Scan::~Scan()
{
    return;
}

void Scan::ScanInit()
{
    if (!myTcp)
    {
        log_message(ERROR,"初始化扫码枪失败，未能获得已经初始化的SpyMachine指针");
        return;
    }
    //this->moveToThread(this);
    connect(this, SIGNAL(dataToSend(QByteArray)), myTcp, SLOT(packageAndSend_slot(QByteArray)));
}

bool Scan::setInit(const char *path, speed_t speed)
{
	if(!openSerial(path)){
		log_message(ERROR, "打开扫码枪串口号失败");
		return false;
	}

	if(!setSerial(speed)){
		log_message(ERROR, "设置扫码枪串口波特率出错");
		return false;
	}

	log_message(INFO, "Open %s success", path);
	return true;
}

bool Scan::setStart(void)
{
	unsigned char buf[32] = {0};
	buf[0] = 0x1A;
	buf[1] = 0x54;
	buf[2] = 0x0D;

	if(!writeData(buf, 3)){
		log_message(ERROR, "打开扫码枪失败");
		return false;
	}

	return true;
}

bool Scan::setStop(void)
{
	unsigned char buf[32];
	buf[0] = 0x1A;
	buf[1] = 0x55;
	buf[2] = 0x0D;

	if(!writeData(buf, 3)){
		log_message(ERROR, "关闭扫码枪失败");
		return false;
	}

	return true;
}

bool Scan::setExit(void){
	closeSerial();
    return true;
}

void Scan::run()
{
    int DataLen = 0;
    while(1){
        QByteArray send;
        char ScanData[256] = {0};
        memset(ScanData, 0, sizeof(ScanData));
        DataLen = readData(ScanData, sizeof(ScanData), 1, 0);
        if(DataLen < 0){
            log_message(ERROR, "获取扫码枪数据失败");
            break;
        }else if(DataLen > 0){
            log_message(INFO, "%s扫码枪获取数据: %s,长度：%d", name.c_str(), ScanData, DataLen);
            // 去除尾部的0D（回车符），如果存在
            if (ScanData[DataLen - 1] == 0x0D) {
                DataLen--;  // 去除最后一个0D字符
            }
            myTcp->qrCode = ScanData;
            //myHttp->ScanStatus = true;
            if(myTcp->socket_Scan != nullptr){
                // 生成4个随机字节作为消息号
                for (int i = 0; i < 4; ++i)
                {
                   send.append(qrand() % 256);  // 生成 0 到 255 之间的随机数
                }
                send.append(0x6C);
                // 添加数据长度（两字节，大端序）
                send.append(static_cast<uint8_t>((DataLen >> 8) & 0xFF)); // 高位字节
                send.append(static_cast<uint8_t>(DataLen & 0xFF));        // 低位字节
                send.append(ScanData);  // ScanData 是读取到的数据
                send.chop(1);
                //myTcp->socket_Scan->write(send);
                   emit dataToSend(send);
            }else {
                log_message(ERROR, "myTcp->socket_Scan 为 nullptr");
            }

        }
    }
}

//void Scan::run()
//{
//    int DataLen = 0;
//    int DataLenTotal = 0;
//    char ScanData[256] = {0};
//    QByteArray send;
//    QByteArray buffer; // 用于缓存扫码枪数据
//    while(1){
//        memset(ScanData, DataLen, sizeof(ScanData));
//        DataLen = readData(ScanData, sizeof(ScanData), 1, 0);
//        DataLenTotal = DataLenTotal + DataLen;
//        if(DataLen < 0){
//            log_message(ERROR, "获取扫码枪数据失败");
//            break;
//        }else if(DataLen > 0){
//            log_message(INFO, "%s扫码枪获取数据: %s,长度：%d", name.c_str(), ScanData, DataLen);
//            myTcp->qrCode = ScanData;
//            //myHttp->ScanStatus = true;
//            if(myTcp->socket_Scan != nullptr){
//                // 生成4个随机字节作为消息号
//                for (int i = 0; i < 4; ++i)
//                {
//                   send.append(qrand() % 256);  // 生成 0 到 255 之间的随机数
//                }
//                send.append(0x6C);

//                // 添加数据长度（两字节，大端序）
//                send.append(static_cast<uint8_t>((DataLenTotal >> 8) & 0xFF)); // 高位字节
//                send.append(static_cast<uint8_t>(DataLenTotal & 0xFF));        // 低位字节
//                send.append(ScanData, DataLenTotal);  // ScanData 是读取到的数据
//                //myTcp->socket_Scan->write(send);
//                if(DataLenTotal==18){
//                   emit dataToSend(send);
//                }

//            }else {
//                log_message(ERROR, "myTcp->socket_Scan 为 nullptr");
//            }
//        }
//    }

//    return;
//}
//void Scan::dataToSend(QByteArray data){
//    return;
//}



void* ScanUpThread(void *)
{
    log_message(INFO,"Now upper scan thread is running...");
	int DataLen;
    char ScanData[256] = {0};
    QJsonObject sendjsondata;
    sendjsondata["Type"] = "GetCode2R";

    log_message(INFO, "创建上工位扫码枪线程成功");
    while(1){
        memset(ScanData, 0, sizeof(ScanData));
        DataLen = myTcp->UpScan->readData(ScanData, 64, 30, 0);
		if(DataLen < 0){
			log_message(ERROR, "获取扫码枪数据失败");
            sendjsondata["Code2R"] = "";
            sendjsondata["Result"] = "false";
            //QByteArray senData =  Tcp::GetInstance().getTcpSendData(0x02, sendjsondata);
            //Tcp::GetInstance().person_WriteByte_fd(*(myHttp->fd), senData);
            break;

		}else if(DataLen > 0){

			log_message(INFO, "上工位扫码枪获取数据: %s", ScanData);
            myTcp->qrCode = ScanData;
            //myHttp->ScanStatus = true;
            sendjsondata["Code2R"] = ScanData;
            sendjsondata["Result"] = "true";
            //QByteArray senData =  Tcp::GetInstance().getTcpSendData(0x02, sendjsondata);
            //Tcp::GetInstance().person_WriteByte_fd(*(myHttp->fd), senData);
		}
    }


	return NULL;
}

void* ScanDownThread(void *)
{
    log_message(INFO,"Now lower scan thread is running...");
	int DataLen;
	char ScanData[256] = {0};
    QJsonObject sendjsondata;
    sendjsondata["Type"] = "GetCode2R";

	log_message(INFO, "创建下工位扫码枪线程成功");
    while(1){
        memset(ScanData, 0, sizeof(ScanData));
        DataLen = myTcp->DownScan->readData(ScanData, 64, 30, 0);
        if(DataLen < 0){
            log_message(ERROR, "获取扫码枪数据失败");
            sendjsondata["Code2R"] = "";
            sendjsondata["Result"] = "false";
            //QByteArray senData =  Tcp::GetInstance().getTcpSendData(0x02, sendjsondata);

            //Tcp::GetInstance().person_WriteByte_fd(*(myHttp->fd), senData);
            break;
        }else if(DataLen > 0){
            //log_message(INFO, "下工位扫码枪获取数据的长度: %s", DataLen);
            log_message(INFO, "下工位扫码枪获取数据: %s", ScanData);
            myTcp->qrCode = ScanData;
            //myHttp->ScanStatus = true;
            sendjsondata["Code2R"] = ScanData;
            sendjsondata["Result"] = "true";
            printf("myHttp->fd = %d\n", *(myTcp->fd));
            //QByteArray senData =  Tcp::GetInstance().getTcpSendData(0x02, sendjsondata);
            //Tcp::GetInstance().person_WriteByte_fd(*(myHttp->fd), senData);
        }

	}

	return NULL;
}

void SpyMachine::ScanStart(void)
{
	DownScan->setStart();
	log_message(INFO, "打开下工位扫码枪");
	if(ScanNum != 1){
		UpScan->setStart();
		log_message(INFO, "打开上工位扫码枪");
	}
	gettimeofday(&Scant_start, NULL);
	ScanStatus = true;
}

void SpyMachine::ScanStop(void)
{
	DownScan->setStop();
	log_message(INFO, "关闭下工位扫码枪");
	if(ScanNum != 1){
		UpScan->setStop();
		log_message(INFO, "关闭上工位扫码枪");
	}
	ScanStatus = false;
}

int SpyMachine::ScanRemoteControl(char *ScanData, int DataLen)
{
	ScanStop();
    qDebug() << "Datalen" << DataLen;
	if(DataLen > 0){
		log_message(INFO, "获取到扫码枪数据为 %s", ScanData);
        qDebug() << "ScanData__________";
        myTcp->qrCode = ScanData;
//		payMethod = "2";
//		payResult = "0";
        myTcp->PayStatus = true;
	}else{
        //myHttp->qrCode = "";
//		payMethod = "2";
//		payResult = "-1";
		log_message(ERROR, "扫码枪超时未获取数据");
	}
    //
    //PostRequest008(myICReader);
    //qrCode = ScanData;
	return 0;
}

