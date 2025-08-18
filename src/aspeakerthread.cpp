
#include "aspeakerthread.h"
//#include "amylog.h"
#include <errno.h>
#include "qtts.h"
#include "msp_cmn.h"
#include "msp_errors.h"
#include <QApplication>
#include <QSound>
#include <QAudioDeviceInfo>

#include <QDebug>

 /* 默认wav音频头部数据 */
/*wave_pcm_hdr default_wav_hdr =
{
    { 'R', 'I', 'F', 'F' },
    0,
    {'W', 'A', 'V', 'E'},
    {'f', 'm', 't', ' '},
    16,
    1,
    1,
    22050,
    44100,
    2,
    16,
    {'d', 'a', 't', 'a'},
    0
};*/


wave_pcm_hdr default_wav_hdr =
{
    { 'R', 'I', 'F', 'F' },
    0,
    {'W', 'A', 'V', 'E'},
    {'f', 'm', 't', ' '},
    16,
    1,
    1,
    16000,
    32000,
    2,
    16,
    {'d', 'a', 't', 'a'},
    0
};
//const char* login_params         = "appid = 25d5578b, work_dir = /root/linux/stdACM/";//登录参数,appid与msc库绑定,请勿随意改动
//const char* login_params         = "appid = 25d5578b, work_dir = ./";//登录参数,appid与msc库绑定,请勿随意改动
//const char* session_begin_params = "engine_type = local,voice_name=xiaoyan, text_encoding = UTF8, tts_res_path = fo|res/tts/xiaoyan.jet;fo|res/tts/common.jet, sample_rate = 22050, speed = 52, volume = 50, pitch = 54, rdn = 3";
const char* session_begin_params = "engine_type = local,voice_name=xiaoyan, text_encoding = UTF8, tts_res_path = fo|res/tts/xiaoyan.jet;fo|res/tts/common.jet, sample_rate = 16000, speed = 50, volume = 100, pitch = 50, rdn = 3";
//const char* filename             = "tts_sample.wav"; //合成的语音文件名称

/* 文本合成 */
int text_to_speech(const char* src_text, const char* des_path, const char* params)
{
    int          ret          = -1;
    FILE*        fp           = NULL;
    const char*  sessionID    = NULL;
    unsigned int audio_len    = 0;
    wave_pcm_hdr wav_hdr      = default_wav_hdr;
    int          synth_status = MSP_TTS_FLAG_STILL_HAVE_DATA;

    if (NULL == src_text || NULL == des_path)
    {
        log_message(ERROR ,"params is error!\n");
        qDebug() << "params is error!\n";
        return ret;
    }
    fp = fopen(des_path, "wb");
    if (NULL == fp)
    {
        log_message(ERROR, "open %s error.\n", des_path);
        qDebug() << "params is error!\n";
        return ret;
    }
    /* 开始合成 */
    sessionID = QTTSSessionBegin(params, &ret);
    if (MSP_SUCCESS != ret)
    {
        log_message(ERROR, "QTTSSessionBegin failed, error code: %d.\n", ret);
        fclose(fp);
        return ret;
    }
    ret = QTTSTextPut(sessionID, src_text, (unsigned int)strlen(src_text), NULL);
    if (MSP_SUCCESS != ret)
    {
        log_message(ERROR, "QTTSTextPut failed, error code: %d.\n",ret);
        QTTSSessionEnd(sessionID, "TextPutError");
        fclose(fp);
        return ret;
    }
    log_message(INFO ,"正在合成 ...\n");

    fwrite(&wav_hdr, sizeof(wav_hdr) ,1, fp); //添加wav音频头，使用采样率为16000
    while (1)
    {
        /* 获取合成音频 */
        const void* data = QTTSAudioGet(sessionID, &audio_len, &synth_status, &ret);
        if (MSP_SUCCESS != ret)
            break;
        if (NULL != data)
        {
            fwrite(data, audio_len, 1, fp);
            wav_hdr.data_size += audio_len; //计算data_size大小
        }
        if (MSP_TTS_FLAG_DATA_END == synth_status)
            break;
    }
    if (MSP_SUCCESS != ret)
    {
        log_message(ERROR, "QTTSAudioGet failed, error code: %d.\n",ret);
        qDebug() << "QTTSAudioGet failed, error code: %d.\n";
        QTTSSessionEnd(sessionID, "AudioGetError");
        fclose(fp);
        return ret;
    }
    /* 修正wav文件头数据的大小 */
    wav_hdr.size_8 += wav_hdr.data_size + (sizeof(wav_hdr) - 8);

    /* 将修正过的数据写回文件头部,音频文件为wav格式 */
    fseek(fp, 4, 0);
    fwrite(&wav_hdr.size_8,sizeof(wav_hdr.size_8), 1, fp); //写入size_8的值
    fseek(fp, 40, 0); //将文件指针偏移到存储data_size值的位置
    fwrite(&wav_hdr.data_size,sizeof(wav_hdr.data_size), 1, fp); //写入data_size的值
    fclose(fp);
    fp = NULL;
    /* 合成完毕 */
    ret = QTTSSessionEnd(sessionID, "Normal");
    if (MSP_SUCCESS != ret)
    {
        log_message(ERROR, "QTTSSessionEnd failed, error code: %d.\n",ret);
        qDebug() << "QTTSSessionEnd failed, error code: %d.\n";
    }
    log_message(INFO, "合成完成\n");
    return ret;
}

ASpeakerThread::ASpeakerThread(QObject* parent):QThread(parent)
{
    m_sFilePath = QApplication::applicationDirPath() + "/tts_sample.wav";
    m_sLoginParams = QString::fromLocal8Bit("appid = f6760c2e, work_dir = %1/").arg(QApplication::applicationDirPath());
    //log_message(INFO ,GBK("applicationDirPath:%1").arg(m_sFilePath));


}

void ASpeakerThread::SetpeechSpeed(int nSpeechSpeed)
{

}

void ASpeakerThread::SetpeechPitch(int nSpeechPitch)
{

}

void ASpeakerThread::SetpeechOverlap(int nSpeechOverlap)
{

}

ASpeakerThread::~ASpeakerThread()
{

}

void ASpeakerThread::Init()
{
    this->moveToThread(this);
    connect(this, SIGNAL(sigSpeechText(QString)), this, SLOT(sltSpeechText(QString)));
}

void ASpeakerThread::SpeechText(QString sText)
{
    emit sigSpeechText(sText);
}



void ASpeakerThread::run()
{
    this->setObjectName(QString::fromLocal8Bit("SpeakerThread"));
    initAtBegin();
    exec();
    deinitAtEnd();
}

void ASpeakerThread::initAtBegin()
{
    log_message(INFO, "speech init begin");

    /* 用户登录 */
    int ret = MSPLogin(NULL, NULL, m_sLoginParams.toLocal8Bit().data()); //第一个参数是用户名，第二个参数是密码，第三个参数是登录参数，用户名和密码可在http://www.xfyun.cn注册获取
    if (MSP_SUCCESS != ret)
    {
        log_message(ERROR, "MSPLogin failed, error code: %d.\n", ret);
        return;//登录失败，退出登录
    }


    initAudioPlayer();
}

void ASpeakerThread::initAudioPlayer()
{
    //设置采样格式
    QAudioFormat audioFormat;
    //设置采样率
    audioFormat.setSampleRate(16000);
    //设置通道数
    audioFormat.setChannelCount(1);
    //设置采样大小，一般为8位或16位
    audioFormat.setSampleSize(16);
    //设置编码方式
    audioFormat.setCodec("audio/pcm");
    //设置字节序
    audioFormat.setByteOrder(QAudioFormat::LittleEndian);
    //设置样本数据类型
    audioFormat.setSampleType(QAudioFormat::SignedInt);
    // 获取默认的音频输出设备
    QAudioDeviceInfo defaultDevice = QAudioDeviceInfo::defaultOutputDevice();
    // 输出设备的名称
    qDebug() << "Default output device:" << defaultDevice.deviceName();

    QList<QAudioDeviceInfo> devices = QAudioDeviceInfo::availableDevices(QAudio::AudioOutput);
    if(devices.isEmpty())
    {
        qDebug()<<"No audio output devices available";
    }
    else
    {
        foreach(const QAudioDeviceInfo &device,devices)
        {
            qDebug()<<"Device name:"<<device.deviceName();
        }
    }
        for (const QAudioDeviceInfo &deviceInfo : devices) {
            qDebug() << "Device name: " << deviceInfo.deviceName();

            // 检查设备是否支持指定的音频格式
            if (deviceInfo.isFormatSupported(audioFormat)) {
                qDebug() << "Format is supported by this device.";
            } else {
                qDebug() << "Format is not supported by this device.";
            }
        }
            QAudioDeviceInfo m_defaultDevice;
            for (const QAudioDeviceInfo &deviceInfo : devices) {
             if (deviceInfo.deviceName() == "default") {
                 m_defaultDevice = deviceInfo;
                 break;
             }
            }
            qDebug() << "Default output device:" << m_defaultDevice.deviceName();
    m_pAudioOutput = new QAudioOutput(m_defaultDevice, audioFormat, 0);

    //m_pAudioOutput = new QAudioOutput(QAudioDeviceInfo::defaultOutputDevice(),audioFormat, 0);

    m_pAudioFile = new QFile();
    m_pAudioFile->setFileName(m_sFilePath);

}

void ASpeakerThread::deinitAtEnd()
{
    MSPLogout(); //退出登录
}

void ASpeakerThread::sltSpeechText(QString sText)
{

    //logDebug(GBK("sltSpeechText:%1").arg(sText));
    char cpText[512]={0};

    strncpy(cpText,sText.toUtf8().data(),512);
    /*if(!QFile::remove(m_sFilePath))
    {
        logDebug("delete file faild");
    }*/

    m_pAudioOutput->stop();
    QThread::msleep(10);
    m_pAudioFile->close();
    if(!m_pAudioFile->remove())
    {
        log_message(INFO, "delete file faild");
    }

    int ret = text_to_speech(cpText, m_sFilePath.toLocal8Bit().data(), session_begin_params);
    if (MSP_SUCCESS != ret)
    {
        log_message(ERROR, "text_to_speech failed, error code: %d.\n", ret);
    }
    else
    {
        //logDebug(GBK("QSound play:%1").arg(m_pAudioFile->fileName()));
        m_pAudioFile->open(QIODevice::ReadOnly);
        m_pAudioOutput->stop();
        m_pAudioOutput->reset();
        m_pAudioOutput->start(m_pAudioFile);
        m_pAudioOutput->bytesFree();
        /*QEventLoop loop;
        QTimer::singleShot(5000,&loop,SLOT(quit()));
        loop.exec();

        //----test
        m_pAudioOutput->stop();
        QThread::msleep(10);
        m_pAudioFile->close();
        //QThread::msleep(5000);*/

        //logDebug(GBK("QSound play"));
        //QSound::play(m_sFilePath);
    }
}

