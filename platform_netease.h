#ifndef PLATFORM_NETEASE_H
#define PLATFORM_NETEASE_H

#include "musicplatform.h"

class NetEasePlatform : public MusicPlatform
{
public:
    static NetEasePlatform *instance();
    QString id() const override;
    QString displayName() const override;
    bool supportsLyric() const override;
    QUrl searchUrl(const QString &keyword, int page) const override;
    QList<MusicTrack> parseSearch(const QByteArray &data, int page) const override;
    QUrl lyricUrl(const MusicTrack &track) const override;
    QString parseLyric(const QByteArray &data) const override;
    QUrl downloadEntryUrl(const MusicTrack &track) const override;
private:
    NetEasePlatform() = default;
};

#endif
