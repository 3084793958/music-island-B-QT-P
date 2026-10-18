#ifndef QNETWORK_LOADER_H
#define QNETWORK_LOADER_H

#include <QObject>
#include <QUrl>
#include <QByteArray>
#include <QString>
#include <QMap>
#include <functional>
#include <atomic>
#include <mutex>

#include "interfaces/loader/qnetwork_loader_interface.h"

class QNetwork_Loader : public QObject, public QNetwork_Loader_Interface
{
    Q_OBJECT
public:
    static QNetwork_Loader *instance();
    static void cleanup();
    QNetwork_Loader(const QNetwork_Loader &) = delete;
    QNetwork_Loader &operator=(const QNetwork_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    //发起GET请求,完成后调用callback(data, errorString)
    void get(const QUrl &url, std::function<void(const QByteArray &data, const QString &errorString)> callback) override;

private slots:
    void handleReplyFinished();

private:
    explicit QNetwork_Loader(QObject *parent = nullptr);
    ~QNetwork_Loader() override;

    typedef void  (*NetworkManagerConstructor)(void *instance, void *parent);
    typedef void  (*NetworkManagerDestructor)(void *manager);
    typedef void* (*NetworkManagerGet)(void *manager, const void *request);//返回QNetworkReply*
    typedef void  (*NetworkRequestConstructor)(void *request, const QUrl &url);
    typedef void  (*NetworkRequestDestructor)(void *request);
    typedef int   (*NetworkReplyErrorFunc)(const void *reply);

    NetworkManagerConstructor m_networkManagerConstructor = nullptr;
    NetworkManagerDestructor m_networkManagerDestructor = nullptr;
    NetworkManagerGet m_networkManagerGet = nullptr;
    NetworkRequestConstructor m_networkRequestConstructor = nullptr;
    NetworkRequestDestructor m_networkRequestDestructor = nullptr;
    NetworkReplyErrorFunc m_networkReplyError = nullptr;

    void *m_manager = nullptr; //QNetworkAccessManager *
    QMap<void*, std::function<void(const QByteArray&, const QString&)>> m_callbacks;

    static std::atomic<QNetwork_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // QNETWORK_LOADER_H
