
#ifndef ASPEAKERTHREAD_H
#define ASPEAKERTHREAD_H

#include <QThread>
#include <QAudioOutput>
#include <QSoundEffect>
#include <QFile>
#include "Log_Message.h"

typedef struct _wave_pcm_hdr
{
    char            riff[4];                // = "RIFF"
    int				size_8;                 // = FileSize - 8
    char            wave[4];                // = "WAVE"
    char            fmt[4];                 // = "fmt "
    int				fmt_size;				// = 下一个结构体的大小 : 16

    short int       format_tag;             // = PCM : 1
    short int       channels;               // = 通道数 : 1
    int				samples_per_sec;        // = 采样率 : 8000 | 6000 | 11025 | 16000
    int				avg_bytes_per_sec;      // = 每秒字节数 : samples_per_sec * bits_per_sample / 8
    short int       block_align;            // = 每采样点字节数 : wBitsPerSample / 8
    short int       bits_per_sample;        // = 量化比特数: 8 | 16

    char            data[4];                // = "data";
    int				data_size;              // = 纯数据长度 : FileSize - 44
} wave_pcm_hdr;

class ASpeakerThread : public QThread
{
    Q_OBJECT
public:
    explicit ASpeakerThread(QObject* parent=0);
    ~ASpeakerThread();
    void run();

    void initAtBegin();

    void deinitAtEnd();

    void SetpeechSpeed(int nSpeechSpeed);
    void SetpeechPitch(int nSpeechPitch);
    void SetpeechOverlap(int nSpeechOverlap);

    void SpeechText(QString sText);

    void Init();

public slots:
    void sltSpeechText(QString sText);

signals:
    void sigSpeechText(QString sText);

private:
    void initAudioPlayer();

private:
    //QSoundEffect* m_pSoundEffect;
    //QMediaPlayer m_mediaPlayer;

    QFile* m_pAudioFile;
    QAudioOutput* m_pAudioOutput;
    QString m_sFilePath;
    QString m_sLoginParams;
};

#endif // ASPEAKERTHREAD_H

