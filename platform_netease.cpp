#include "platform_netease.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>

NetEasePlatform *NetEasePlatform::instance()
{
    static NetEasePlatform s;
    return &s;
}
QString NetEasePlatform::id() const
{
    return QStringLiteral("netease");
}
QString NetEasePlatform::displayName() const
{
    return QStringLiteral("网易云");
}
bool NetEasePlatform::supportsLyric() const
{
    return true;
}
QUrl NetEasePlatform::searchUrl(const QString &keyword, int page) const
{
    QString url = QStringLiteral("http://music.163.com/api/search/get/web?csrf_token=hlpretag=&hlposttag=&s=%1&type=1&offset=%2&total=true&limit=10")
        .arg(QString::fromUtf8(QUrl::toPercentEncoding(keyword)))
        .arg(page * 10);
    return QUrl(url);
}
QList<MusicTrack> NetEasePlatform::parseSearch(const QByteArray &data, int page) const
{
    Q_UNUSED(page);
    QList<MusicTrack> result;
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError)
    {
        return result;
    }
    QJsonObject root = doc.object();
    if (!root.contains("result"))
    {
        return result;
    }
    QJsonObject resultObj = root.value("result").toObject();
    if (!resultObj.contains("songs"))
    {
        return result;
    }
    QJsonArray songs = resultObj.value("songs").toArray();
    for (const QJsonValue v : songs)
    {
        QJsonObject song = v.toObject();
        if (song.contains("fee") && song.value("fee").toInt() == 1)
        {
            continue;
        }
        qint64 id = static_cast<qint64>(song.value("id").toDouble());
        QString title = song.value("name").toString();
        QStringList artists;
        if (song.contains("artists"))
        {
            QJsonArray arr = song.value("artists").toArray();
            for (const QJsonValue a : arr)
            {
                artists << a.toObject().value("name").toString();
            }
        }
        QString artistText = artists.join("&");
        MusicTrack t;
        t.displayText = QString("%1--%2--%3")
            .arg(title, artistText, QString::number(id))
            .replace("'", "")
            .replace("\"", "")
            .replace("/", "");
        t.fileName = QString("%1--%2")
            .arg(title, artistText)
            .replace("'", "")
            .replace("\"", "")
            .replace("/", "");
        t.platformData["trackId"] = id;
        t.downloadEntry = QUrl("http://music.163.com/song/media/outer/url?id=" + QString::number(id));
        t.lyricUrl = QUrl("http://music.163.com/api/song/media?id=" + QString::number(id) + "&lv=1&kv=1&tv=-1");
        result.append(t);
    }
    return result;
}
QUrl NetEasePlatform::lyricUrl(const MusicTrack &track) const
{
    return track.lyricUrl;
}
QString NetEasePlatform::parseLyric(const QByteArray &data) const
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError)
    {
        return QString();
    }
    QJsonObject obj = doc.object();
    return obj.value("lyric").toString();
}
QUrl NetEasePlatform::downloadEntryUrl(const MusicTrack &track) const
{
    return track.downloadEntry;
}
