#include "tcp.h"

Tcp::Tcp(QObject *parent) : QObject(parent)
{
    socket_Scan = nullptr;
    tcpserver = new QTcpServer(this);
    connect(tcpserver, &QTcpServer::newConnection, this, &Tcp::onNewConnection);

    if(!tcpserver->listen(QHostAddress::Any, 9806))
    {
        log_try_append(ERROR, 1, __FILE__, __LINE__, __FUNCTION__, "Server could not start");
    }
    else
    {
        log_try_append(INFO, 1, __FILE__, __LINE__, __FUNCTION__, "Server listening on port 9806");
    }

}

void Tcp::onNewConnection()
{
    QTcpSocket *clientSocket =  tcpserver->nextPendingConnection();
    connect(clientSocket, &QTcpSocket::readyRead, this, &Tcp::onReadyRead);
    connect(clientSocket, &QTcpSocket::disconnected, clientSocket, &QTcpSocket::deleteLater);

    //提示一下有新的连接连上了
    log_try_append(INFO, 1, __FILE__, __LINE__, __FUNCTION__, "Have a new Connection");
}

//void Tcp::onReadyRead()
//{
//    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
//    socket_Scan = socket;
//    if(socket)
//    {
//        QByteArray dataAll = socket->readAll();
//        hex_try_append(INFO, 1, "接收到的数据： ", (unsigned char *)dataAll.data(), dataAll.length());
//        onDealMsg(dataAll, dataAll.size(), socket);
//    }

//}


void Tcp::onReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    socket_Scan = socket;
    if (socket)
    {
        // 持续读取所有可用数据
        QByteArray dataAll;
        while (socket->bytesAvailable())  // 如果有数据可以读取
        {
            dataAll.append(socket->read(socket->bytesAvailable()));  // 读取所有可用数据
        }

        if (!dataAll.isEmpty())  // 只有接收到的数据非空时才处理
        {
            hex_try_append(INFO, 1, "接收到的数据： ", (unsigned char *)dataAll.data(), dataAll.length());
            onDealMsg(dataAll, dataAll.size(), socket);
        }
    }

}

int Tcp::onDealMsg(QByteArray &strRecv, int nLen, QTcpSocket *socket)
{
    int nRes = 0;
    bool bFindStart = false;
    bool bFindEnd = false;
    int nFindStart = -1;
    //int nFindEnd = -1;
    int count = 0;
    int len = 0;

    m_strRecvData.append(strRecv);
    //log_message(INFO, "m_strRecvData: ", m_strRecvData.data());
    QByteArray strCMD = "";
    if (nLen > 4)
    {
        do
        {
            if (!bFindStart)
            {
                //nFindStart = m_strRecvData.find(start_back, nFindStart);//nFindStart + 1是为了找到一个FF的时候，要跳过它
                nFindStart = findFFFF(m_strRecvData);
                //log_message(INFO, "nFindStart= ", nFindStart, (char)0xFF);
                if (nFindStart >= 0)
                {

                    //log_message(INFO, "nFindStart= ", nFindStart, (char)0xFF);
                    //if(m_strRecvData[nFindStart + 1] == (char)0xFF){
                    //nFindStart = -2;
                    bFindStart = true;
                    log_message(INFO, "bFindStart ", bFindStart);
                    //}
                }
                else
                {
                    break;
                    bFindStart = false;
                    m_strRecvData = "";
                }
            }
            count++;
            if (bFindStart)
            {
                bFindStart = true;
                if (!bFindEnd)
                {
                    //                    nFindEnd = m_strRecvData.find((char)0xFF, nFindStart + 2);//要从nFindStart+2的位置开始找，因为nFindStart的位置是开头FF FF
                    //                    if (nFindEnd != std::string::npos)
                    //                    {
                    //                        if (nFindStart + 2 != nFindEnd)//排除前面找到的帧头其实是帧尾的异常接收情况
                    //                        {
                    //                            strCMD = m_strRecvData.substr(nFindStart, nFindEnd - nFindStart + 1);
                    //                            if (nFindEnd + 1 < m_strRecvData.size())
                    //                                m_strRecvData = m_strRecvData.substr(nFindEnd + 1);
                    //                            else
                    //                                m_strRecvData = "";
                    //                            bFindEnd = true;
                    //                        }
                    //                        else
                    //                        {
                    //                            log_message(ERROR, "把包尾的FF，当成包头的FF了");
                    //                            bFindStart = false;
                    //                            nFindStart++;
                    //                        }
                    //                    }

                    len = getQByeArrayLen(m_strRecvData, nFindStart + 6, 2);
                    strCMD = m_strRecvData.mid(nFindStart, len + 10);
                    m_strRecvData = m_strRecvData.mid(nFindStart + len + 10);
                    if(testStatus)
                    {
                        qDebug() << "nFindStart=" << nFindStart;
                        qDebug() << "len=" << len;
                        qDebug() << "len + 8=" << len + 8;
                        qDebug() << "strCMD=" << strCMD;
                        printfQByteArray("strCMD=", strCMD);
                    }

                    if(checkcalcCrc16(&strCMD))
                    {
                        //校验通过，发送数据
                        bFindEnd = true;
                        if(testStatus) qDebug() << "校验成功";

                    }
                    else
                    {
                        //校验失败，丢掉数据，并且不发送
                        bFindEnd = false;
                        bFindStart = false;
                        if(testStatus) qDebug() << "校验失败";
                        log_message(ERROR, "校验码校验失败！");
                    }

                }
            }

            if (bFindEnd)
            {
                bFindStart = false;
                bFindEnd = false;
                //nRes = splitAndAnalyseRecvData(strCMD);
                //hex_message(INFO, "to CommunicationAnalysis`s Data: ", (char *)strCMD.c_str());
                //qDebug() << "to CommunicationAnalysis`s Data:" << strCMD.c_str();
                CommunicationAnalysis(strCMD, socket);
            }

            if (!m_strRecvData.isEmpty())
            {
                if (bFindStart && !bFindEnd)
                {
                    log_message(ERROR, "找到包头，但是没找到包尾");
                    break;
                }

            }
            else
                break;

        } while (count < nLen);//count < nLen防止卡死，其实改成true也可以
        m_strRecvData = "";
    }
    else
    {
        bFindStart = false;
        bFindEnd = false;
    }

    return nRes;
}

int Tcp::findFFFF(const QByteArray &array)
{
    for (int i = 0; i < array.size() - 1; ++i)
    { // 减去1是为了确保不会越界
        if (array.at(i) == (char)0xff && array.at(i + 1) == (char)0xff)
        {
            return i; // 返回第一个0xff的位置（因为序列由两个0xff组成）
        }
    }
    return -1; // 如果没有找到，返回-1
}  

Tcp &Tcp::GetInstance()
{
    static Tcp instance;
    return instance;
}

bool Tcp::Init(void)
{

    //语音模块初始化
    return CreatASpeakerThread();
}

//语音模块初始化
bool Tcp::CreatASpeakerThread(void)
{
    A = new ASpeakerThread();
    A->Init();
    A->start();

    sleep(1);
    A->SpeechText("程序启动完毕，开始接收指令");

    return true;
}

void Tcp::CommunicationAnalysis(QByteArray qbarr, QTcpSocket *socket)
{
    int cmd = qbarr[10];
    qDebug() << "cmd(hex) = " << hex << cmd << dec;
    switch (cmd)
    {
    case 0x6A: tcpHandle_0x6A(socket, qbarr);
        log_message(INFO,"接收到初始化信息帧。");
        break;
    case 0x6B: tcpHandle_0x6B(socket, qbarr);
        log_message(INFO,"接收到扫码头开关信息帧。");
        break;
    case 0x6C:
        log_message(INFO,"接收到扫码枪信息回复帧。");
        break;
    case 0x6D: tcpHandle_0x6D(socket, qbarr);
        log_message(INFO,"接收到语音播报信息帧。");
        break;
    case 0x6F: tcpHandle_0x6F(socket, qbarr);
        log_message(INFO,"接收到心跳信息帧。");
        break;
    default:
        log_message(ERROR,"数据帧错误，找不到可执行的命令帧。");
        break;
    }
}

void Tcp::tcpHandle_0x6A(QTcpSocket *socket, QByteArray qbarr)
{
    int len = 0;
    QByteArray receiveData_QByteArray;
    QByteArray time_QByteArray;
    QByteArray Msg;
    struct timeval tv;
    int32_t time_sec;
    len= getQByeArrayLen(qbarr, 4, 2);
    QByteArray byteData = qbarr.mid(1,1);
    NowSEQ = static_cast<uint8_t>(byteData[0]);
    Msg=qbarr.mid(6,4);
    qDebug() << "6Alen = " << len;
    receiveData_QByteArray = qbarr.mid(6, len);
    //提取时间
    qDebug() << "receiveData_QByteArray=" << receiveData_QByteArray;
    time_QByteArray = receiveData_QByteArray.mid(5, 4);
    time_sec = qByteArrayToInt32BE(time_QByteArray);
    qDebug() << "time_sec = " << time_sec;
    tv.tv_sec = time_sec;
    tv.tv_usec = 0;
    setSystemTime(tv);

    //组装回应包
    QByteArray sendData_QByteArray;

    sendData_QByteArray[0] = Msg[0];
    sendData_QByteArray[1] = Msg[1];
    sendData_QByteArray[2] = Msg[2];
    sendData_QByteArray[3] = Msg[3];

    sendData_QByteArray[4] = receiveData_QByteArray[4];
    sendData_QByteArray[5] = 0x00;
    sendData_QByteArray[6] = 0x15;//后面的数据长度 rlen
    //设备信息rinfo
    //设备厂家代码
    sendData_QByteArray[7] = 0x01;
    //设备厂家名称
    sendData_QByteArray[8] = 0xB0;
    sendData_QByteArray[9] = 0xA3;
    sendData_QByteArray[10] = 0xCC;
    sendData_QByteArray[11] = 0xD8;
    sendData_QByteArray[12] = 0xCB;
    sendData_QByteArray[13] = 0xB9;
    sendData_QByteArray[14] = 0x00;
    sendData_QByteArray[15] = 0x00;
    //设备型号
    sendData_QByteArray[16] = 0xB0;
    sendData_QByteArray[17] = 0xA3;
    sendData_QByteArray[18] = 0xCC;
    sendData_QByteArray[19] = 0xD8;
    sendData_QByteArray[20] = 0xCB;
    sendData_QByteArray[21] = 0xB9;
    sendData_QByteArray[22] = 0x00;
    sendData_QByteArray[23] = 0x00;
    //设备内软件版本号
    sendData_QByteArray[24] = 0x00;
    sendData_QByteArray[25] = 0x01;
    sendData_QByteArray[26] = 0x00;
    sendData_QByteArray[27] = 0x00;

    packageAndSend(socket, sendData_QByteArray);
}

void Tcp::tcpHandle_0x6B(QTcpSocket *socket, QByteArray qbarr)
{
    int len = 0;
    char status = 0;
    QByteArray receiveData_QByteArray;
    QByteArray sendData_QByteArray;//用来组装回应包
    QByteArray Msg;
    len= getQByeArrayLen(qbarr, 4, 2);
    QByteArray byteData = qbarr.mid(1,1);
    NowSEQ = static_cast<uint8_t>(byteData[0]);
    Msg=qbarr.mid(6,4);
    qDebug() << "len = " << len;
    receiveData_QByteArray = qbarr.mid(6, len);

    if(receiveData_QByteArray.at(5) == 1)
    {
        //打开扫码头
        status = 0;//操作扫成功 0表示成功 1表示失败

        ScanStart();
        log_try_append(INFO, 1, __FILE__, __LINE__, __FUNCTION__, "打开扫码头");
    }
    else if(receiveData_QByteArray.at(5) == 0)
    {
        //关闭扫码头
        status = 0;//操作扫成功 0表示成功 1表示失败

        ScanStop();
        log_try_append(INFO, 1, __FILE__, __LINE__, __FUNCTION__, "关闭扫码头");
    }

    //组装回应包
    sendData_QByteArray[0] = Msg[0];
    sendData_QByteArray[1] = Msg[1];
    sendData_QByteArray[2] = Msg[2];
    sendData_QByteArray[3] = Msg[3];

    sendData_QByteArray[4] = receiveData_QByteArray[4];
    sendData_QByteArray[5] = status;

    packageAndSend(socket, sendData_QByteArray);
}

void Tcp::tcpHandle_0x6D(QTcpSocket *socket, QByteArray qbarr)
{
    int len = 0;
    char status = 0;
    QByteArray receiveData_QByteArray;
    QByteArray sendData_QByteArray;//用来组装回应包
    QByteArray Msg;
    len= getQByeArrayLen(qbarr, 4, 2);
    QByteArray byteData = qbarr.mid(1,1);
    NowSEQ = static_cast<uint8_t>(byteData[0]);
    Msg=qbarr.mid(6,4);
    qDebug() << "len = " << len;
    if(len <= 3)
    {
        status = 1;
        log_try_append(INFO, 1, __FILE__, __LINE__, __FUNCTION__, "长度小于等于3");
    }
    //获取package的data部分
    receiveData_QByteArray = qbarr.mid(6, len);

    //提取协议data的len长度
    len= getQByeArrayLen(receiveData_QByteArray, 5, 2);

    //根据长度提取data的data
    QByteArray Data_receiveData_QByteArray = receiveData_QByteArray.mid(7, len);

    // 获取处理GBK编码的QTextCodec实例
    QTextCodec *codec = QTextCodec::codecForName("GBK");
    if (!codec)
    {
        // 处理错误，例如编码不支持
        qWarning() << "GBK codec not found!";
        log_try_append(ERROR, 2, __FILE__, __LINE__, __FUNCTION__, "GBK codec not found!");
        status = 2;
        //组装回应包
        // 生成4个随机字节作为消息号
        for (int i = 0; i < 4; ++i)
        {
            sendData_QByteArray[i] = qrand() % 256;  // 生成 0 到 255 之间的随机数
        }
        sendData_QByteArray[4] = receiveData_QByteArray[4];
        sendData_QByteArray[5] = status;
        packageAndSend(socket, sendData_QByteArray);
        return;
    }
    // 使用QTextCodec将QByteArray转换为QString
    QString string = codec->toUnicode(Data_receiveData_QByteArray);

    //播放语言 ......
    if(!status)
    {
        qDebug() << "string: " << string;
        printf("string.toStdString().c_str() = %s\n", string.toStdString().c_str());
        log_try_append(INFO, 1, __FILE__, __LINE__, __FUNCTION__, "播放语音，内容为： %s", string.toStdString().c_str());
        A->SpeechText(string);
    }

    //组装回应包
    sendData_QByteArray[0] = Msg[0];
    sendData_QByteArray[1] = Msg[1];
    sendData_QByteArray[2] = Msg[2];
    sendData_QByteArray[3] = Msg[3];

    sendData_QByteArray[4] = receiveData_QByteArray[4];
    sendData_QByteArray[5] = status;

    packageAndSend(socket, sendData_QByteArray);
}

void Tcp::tcpHandle_0x6F(QTcpSocket *socket, QByteArray qbarr)
{
    int len = 0;
    QByteArray receiveData_QByteArray;
    QByteArray time_QByteArray;
    QByteArray Msg;
    struct timeval tv;
    int32_t time_sec;
    len= getQByeArrayLen(qbarr, 4, 2);
    QByteArray byteData = qbarr.mid(1,1);
    NowSEQ = static_cast<uint8_t>(byteData[0]);
    Msg=qbarr.mid(6,4);
    qDebug() << "6Flen = " << len;
    receiveData_QByteArray = qbarr.mid(6, len);
    //提取时间
    qDebug() << "receiveData_QByteArray=" << receiveData_QByteArray;
    time_QByteArray = receiveData_QByteArray.mid(5, 4);
    time_sec = qByteArrayToInt32BE(time_QByteArray);
    qDebug() << "time_sec = " << time_sec;
    tv.tv_sec = time_sec;
    tv.tv_usec = 0;
    setSystemTime(tv);


    //组装回应包
    QByteArray sendData_QByteArray;
    sendData_QByteArray[0] = Msg[0];
    sendData_QByteArray[1] = Msg[1];
    sendData_QByteArray[2] = Msg[2];
    sendData_QByteArray[3] = Msg[3];

    sendData_QByteArray[4] = receiveData_QByteArray[4];//FrameType
    sendData_QByteArray[5] = 0x00;//Status
    //获取当前时间
    QDateTime currentDateTime = QDateTime::currentDateTime();
    time_sec = currentDateTime.toSecsSinceEpoch();
    QByteArray timeByteArray(sizeof(int), Qt::Uninitialized);
    //使用QDataStream将数据写入到byteArray中
    QDataStream stream(&timeByteArray, QIODevice::WriteOnly);
    stream << time_sec;
    //确保数据写入
    stream.device()->seek(0);
    //timeByteArray
    qDebug() << "timeByteArray" << timeByteArray.toHex();

    //拼接
    sendData_QByteArray.append(timeByteArray);

    sendData_QByteArray[10] = 0x00;
    sendData_QByteArray[11] = 0x00;

    packageAndSend(socket, sendData_QByteArray);
}

void Tcp::packageAndSend(QTcpSocket *socket, QByteArray qbarr)
{
    unsigned char crc[2] = {0};
    int size = qbarr.size();
    int high = (size >> 8) & 0xFF;
    int low = size & 0xFF;
    unsigned char myseq = NowSEQ >> 4;

    unsigned char data[] = {0xFF, 0xFF, 0x00, (unsigned char)myseq, 0x00, 0x00, (unsigned char)high, (unsigned char)low};
    QByteArray package_QByteArray(reinterpret_cast<const  char*>(data), sizeof(data));
    //拼接
    package_QByteArray.append(qbarr);

    // 去掉帧头计算校验码
    QByteArray payload = package_QByteArray.mid(2); // 创建新的 QByteArray，不包括前两个字节

    //添加校验码
    calcCrc16(&payload, payload.size(), crc);
    package_QByteArray.append(crc[0]).append(crc[1]);

    socket->write(package_QByteArray);
    hex_try_append(INFO, 1, "回复的数据： ", (unsigned char *)package_QByteArray.data(), package_QByteArray.length());
}

void Tcp::packageAndSend_slot(QByteArray qbarr)
{
    unsigned char crc[2] = {0};
    int size = qbarr.size();
    int high = (size >> 8) & 0xFF;
    int low = size & 0xFF;
    unsigned char myseq = NowSEQ;
    if(NowSEQ < 0x09)
    {
        NowSEQ += 1;
        myseq = NowSEQ;
    }
    else
    {
        NowSEQ = 0x01;
        myseq = 0x01;
    }
    unsigned char data[] = {0xFF, 0xFF, 0x00, (unsigned char)myseq, 0x00, 0x00, (unsigned char)high, (unsigned char)low};
    QByteArray package_QByteArray(reinterpret_cast<const  char*>(&data), sizeof(data));
    //拼接
    package_QByteArray.append(qbarr);

    // 去掉帧头计算校验码
    QByteArray payload = package_QByteArray.mid(2); // 创建新的 QByteArray，不包括前两个字节

    //添加校验码
    calcCrc16(&payload, payload.size(), crc);
    package_QByteArray.append(crc[0]).append(crc[1]);

    socket_Scan->write(package_QByteArray);
    hex_try_append(INFO, 1, "回复的数据： ", (unsigned char *)package_QByteArray.data(), package_QByteArray.length());
}

bool Tcp::setSystemTime(const struct timeval &tv)
{
    if (settimeofday(&tv, nullptr) == 0)
    {
        return true;
    }
    else
    {
        perror("settimeofday");
        log_try_append(ERROR, 1, "tcp.cpp", 9, "setSystemTime", "set time of day error");
        return false;
    }
}

int Tcp::getQByeArrayLen(QByteArray qbarr, int start, int len)
{
    QByteArray subArray = qbarr.mid(start, len);

    QDataStream stream(&subArray, QIODevice::ReadOnly);

    stream.setByteOrder(QDataStream::BigEndian);

    quint16 value;
    stream >> value;
    int intValue = static_cast<int>(value);

    return intValue;
}

int32_t Tcp::qByteArrayToInt32BE(const QByteArray &ba)
{
    if (ba.size() != 4)
    {
        qWarning() << "QByteArray size is not 4";
        log_try_append(ERROR, 2, "tcp.cpp", 101, "qByteArrayToInt32BE", "QByteArray size is not 4");
        return 0; // 或抛出异常，或采取其他错误处理措施
    }

    // 假设QByteArray是大端序的
    int32_t value = 0;
    value |= static_cast<uint8_t>(ba[3]) << 0; // 注意这里是从ba[3]开始的
    value |= static_cast<uint8_t>(ba[2]) << 8;
    value |= static_cast<uint8_t>(ba[1]) << 16;
    value |= static_cast<uint8_t>(ba[0]) << 24;

    return value;
}

bool Tcp::checkcalcCrc16(QByteArray *byFrame)
{
    if (!byFrame || byFrame->size() < 6) {
        qDebug() << "Frame data too short for CRC check.";
        return false;
    }

    // 移除帧头
    if (static_cast<unsigned char>(byFrame->at(0)) == 0xFF &&
            static_cast<unsigned char>(byFrame->at(1)) == 0xFF) {
        qDebug() << "Removing frame header: FF FF";
        byFrame->remove(0, 2);
    }

    unsigned char byCrc16[2];
    int index = byFrame->size();

    // 打印数据
    qDebug() << "Data for CRC calculation:" << byFrame->mid(0, index - 2).toHex();

    // 调用 CRC 计算
    calcCrc16(byFrame, index - 2, byCrc16);

    // 输出 CRC 值
    qDebug() << "byCrc16[0] =" << hex << byCrc16[0];
    qDebug() << "byCrc16[1] =" << hex << byCrc16[1];
    qDebug() << "(*byFrame).at(index - 2) =" << hex << static_cast<unsigned char>((*byFrame).at(index - 2));
    qDebug() << "(*byFrame).at(index - 1) =" << hex << static_cast<unsigned char>((*byFrame).at(index - 1));

    // 校验比对
    if (byCrc16[0] == static_cast<unsigned char>((*byFrame).at(index - 2)) &&
            byCrc16[1] == static_cast<unsigned char>((*byFrame).at(index - 1))) {
        return true;
    }

    qDebug() << "CRC check failed!";
    return false;
}


//void Tcp::calcCrc16(QByteArray *byFrame, int nFrameLen, unsigned char* byCrc16)
//{
//    if (byFrame == nullptr || byCrc16 == nullptr)
//    {
//        return;
//    }
//    unsigned short crc = 0xffff, cnt, k;

//    for (cnt = 0; cnt < nFrameLen; ++cnt)
//    {
//        crc ^= (*byFrame)[cnt];
//        //qDebug() << "4444" << "*byFrame[cnt]" << (*byFrame)[cnt] << "crc = " << hex << crc << dec;
//        for (k = 0; k < 8; ++k)
//        {
//            if (crc & 0x1)
//            {
//                crc = (crc >> 1) ^ 0x8408;
//            }
//            else
//            {
//                crc = (crc >> 1);
//            }
//        }
//    }
//    crc = (~crc) & 0xffff;
//    byCrc16[0] = ((crc >> 8) & 0xff);
//    byCrc16[1] = crc & 0xff;
//}
void Tcp::calcCrc16(QByteArray *byFrame, int nFrameLen, unsigned char* byCrc16)
{
    if (byFrame == nullptr || byCrc16 == nullptr)
    {
        return;
    }

    unsigned short crc = 0xffff;  // CRC初始值
    unsigned short cnt, k;

    // 遍历字节数组
    for (cnt = 0; cnt < nFrameLen; ++cnt)
    {
        // 使用QByteArray的at()方法获取每个字节
        unsigned char byte = byFrame->at(cnt);

        // 将当前字节与CRC异或
        crc ^= byte;

        // 进行8次位运算
        for (k = 0; k < 8; ++k)
        {
            if (crc & 0x1)
            {
                crc = (crc >> 1) ^ 0x8408;  // 如果CRC的最低位为1，进行多项式异或
            }
            else
            {
                crc = (crc >> 1);  // 否则，简单右移
            }
        }
    }

    // CRC取反
    crc = (~crc) & 0xffff;

    // 将计算出的CRC值拆分成两个字节并保存
    byCrc16[0] = ((crc >> 8) & 0xff);  // 高字节
    byCrc16[1] = crc & 0xff;           // 低字节
}


void Tcp::printfQByteArray(QString hexByteAll, QByteArray qbarr)
{
    //QString hexByteAll = "打印数据: ";
    for(int i = 0; i < qbarr.size(); ++i)
    {
        QString hexByte = qbarr.mid(i, 1).toHex().toUpper();

        if(qbarr.size() == 1)
        {
            hexByte.prepend('0');
        }
        //qDebug() << "Byte" << i << ":" << hexByte;
        hexByteAll = hexByteAll + " " + hexByte;
    }
    qDebug() << hexByteAll;
}

void Tcp::ScanStart(void)
{
    Tcp_DownScan->setStart();
    log_message(INFO, "打开下工位扫码枪");
    if(Tcp_ScanNum != 1)
    {
        Tcp_UpScan->setStart();
        log_message(INFO, "打开上工位扫码枪");
    }
    //gettimeofday(&Scant_start, NULL);
    //ScanStatus = true;
}

void Tcp::ScanStop(void)
{
    Tcp_DownScan->setStop();
    log_message(INFO, "关闭下工位扫码枪");
    if(Tcp_ScanNum != 1)
    {
        Tcp_UpScan->setStop();
        log_message(INFO, "关闭上工位扫码枪");
    }
    //ScanStatus = false;
}
