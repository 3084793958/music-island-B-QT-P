#ifndef FFMPEG_AUDIO_DECODER_H
#define FFMPEG_AUDIO_DECODER_H

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QAtomicInteger>
#include <functional>
#include <atomic>
#include <thread>

class Ffmpeg_Audio_Decoder : public QObject
{
public:
    explicit Ffmpeg_Audio_Decoder(QObject *parent = nullptr);
    ~Ffmpeg_Audio_Decoder();

    QString fileName;
    std::thread thread;
    std::atomic<bool> abort{false};
    QAtomicInteger<quint64> generation{0};

    std::function<void(const QByteArray &, int, int, int, int)> bufferReadyCb;
    std::function<void()> finishedCb;
};

#endif // FFMPEG_AUDIO_DECODER_H

Ffmpeg_Audio_Decoder::Ffmpeg_Audio_Decoder(QObject *parent)
    : QObject(parent)
{}
Ffmpeg_Audio_Decoder::~Ffmpeg_Audio_Decoder()
{}
