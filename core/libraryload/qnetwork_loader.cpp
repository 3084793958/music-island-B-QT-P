#include "qnetwork_loader.h"
#include "global_loader.h"
#include <QIODevice>
#include <QCoreApplication>
#include <cstring>
#include <new>

std::atomic<QNetwork_Loader *> QNetwork_Loader::m_instance{nullptr};
std::mutex QNetwork_Loader::m_mutex;

QNetwork_Loader *QNetwork_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new QNetwork_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void QNetwork_Loader::cleanup()
{
    QNetwork_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

QNetwork_Loader::QNetwork_Loader(QObject *parent)
    : QObject(parent)
{
    loadLibrary();
    // [patch:harden_loaders]
    if (isLoaded() && m_networkManagerConstructor && m_networkManagerDestructor)
    {
        // 手动分配 QNetworkAccessManager 并构造
        void *rawMemory = ::operator new(Global_Loader::size_QNetworkAccessManager);
        m_networkManagerConstructor(rawMemory, nullptr);
        m_manager = rawMemory;
    }
}

QNetwork_Loader::~QNetwork_Loader()
{
    m_callbacks.clear();

    if (m_manager)
    {
        m_networkManagerDestructor(m_manager);
        ::operator delete(m_manager);
        m_manager = nullptr;
    }
}

int QNetwork_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_Qt5Network, "libQt5Network.so.5", "libQt5Network.so", "Qt5Network",
#ifdef USE_PLATFORM_WIN32
                "Qt5Network.dll",
#endif
                },
                {
                    {reinterpret_cast<void**>(&m_networkManagerConstructor), {"_ZN21QNetworkAccessManagerC1EP7QObject", "_ZN21QNetworkAccessManagerC2EP7QObject"}},
                    {reinterpret_cast<void**>(&m_networkManagerDestructor),  {"_ZN21QNetworkAccessManagerD1Ev", "_ZN21QNetworkAccessManagerD2Ev"}},
                    {reinterpret_cast<void**>(&m_networkManagerGet),         {"_ZN21QNetworkAccessManager3getERK15QNetworkRequest"}},
                    {reinterpret_cast<void**>(&m_networkRequestConstructor), {"_ZN15QNetworkRequestC1ERK4QUrl", "_ZN15QNetworkRequestC2ERK4QUrl"}},
                    {reinterpret_cast<void**>(&m_networkRequestDestructor),  {"_ZN15QNetworkRequestD1Ev", "_ZN15QNetworkRequestD2Ev"}},
                    {reinterpret_cast<void**>(&m_networkReplyError),         {"_ZNK13QNetworkReply5errorEv"}}
                },
                "Qt5Network",
                force);
}
bool QNetwork_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("Qt5Network");
}
P_Version QNetwork_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
void QNetwork_Loader::get(const QUrl &url, std::function<void(const QByteArray &data, const QString &errorString)> callback)
{
    if (!isLoaded() || !m_manager || !m_networkManagerGet || !m_networkRequestConstructor || !m_networkRequestDestructor)
    {
        if (callback)
        {
            callback(QByteArray(), "QNetWork动态库未加载");
        }
        return;
    }

    //手动构造QNetworkRequest
    void *reqBuffer = ::operator new(Global_Loader::size_QNetworkRequest);
    m_networkRequestConstructor(reqBuffer, url);

    //调用 QNetworkAccessManager::get，返回 QNetworkReply*
    void *replyPtr = m_networkManagerGet(m_manager, reqBuffer);

    //析构临时请求对象
    m_networkRequestDestructor(reqBuffer);
    ::operator delete(reqBuffer);

    if (!replyPtr)
    {
        if (callback)
            callback(QByteArray(), "启动失败");
        return;
    }

    m_callbacks.insert(replyPtr, callback);

    QObject *replyObj = static_cast<QObject*>(replyPtr);
    connect(replyObj, SIGNAL(finished()), this, SLOT(handleReplyFinished()));
}

void QNetwork_Loader::handleReplyFinished()
{
    QObject *obj = sender();
    if (!obj)
        return;

    void *replyPtr = static_cast<void*>(obj);
    auto it = m_callbacks.find(replyPtr);
    if (it == m_callbacks.end())
    {
        obj->deleteLater();
        return;
    }

    auto callback = it.value();
    m_callbacks.erase(it);

    QByteArray data;
    QString errorString;

    QIODevice *io = static_cast<QIODevice*>(obj);
    int errorCode = m_networkReplyError(replyPtr);
    if (errorCode != 0) //QNetworkReply::NoError == 0
    {
        errorString = io->errorString();
    }
    else
    {
        data = io->readAll();
    }

    if (callback)
        callback(data, errorString);

    obj->deleteLater();
}
