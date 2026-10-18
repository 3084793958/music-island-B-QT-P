#ifndef MUSICPLATFORM_H
#define MUSICPLATFORM_H

#include <QString>
#include <QUrl>
#include <QList>
#include <QVariantMap>

struct MusicTrack
{
    QString displayText;
    QString fileName;
    QUrl downloadEntry;
    QUrl lyricUrl;
    QVariantMap platformData;
};

class MusicPlatform
{
public:
    virtual ~MusicPlatform() = default;
    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual bool supportsLyric() const = 0;
    virtual QUrl searchUrl(const QString &keyword, int page) const = 0;
    virtual QList<MusicTrack> parseSearch(const QByteArray &data, int page) const = 0;
    virtual QUrl lyricUrl(const MusicTrack &track) const = 0;
    virtual QString parseLyric(const QByteArray &data) const = 0;
    virtual QUrl downloadEntryUrl(const MusicTrack &track) const = 0;
    virtual bool needsResolveBeforeDownload() const
    {
        return false;
    }
    virtual QUrl resolveDownloadUrl(const QByteArray &apiResponse) const
    {
        Q_UNUSED(apiResponse);
        return QUrl();
    }
};

#endif
