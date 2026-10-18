#ifndef GLOBAL_LOADER_H
#define GLOBAL_LOADER_H

#include <QHash>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

#include <atomic>
#include <mutex>
#include <stddef.h>

#include "interfaces/loader/global_loader_interface.h"

class QLibrary;

class Global_Loader : public Global_Loader_Interface
{
public:
    static Global_Loader *instance();
    static void cleanup();
    Global_Loader(const Global_Loader &) = delete;
    Global_Loader &operator=(const Global_Loader &) = delete;

    //返回:0-全部符号有效,1-部分符号有效,-1-加载失败且指针清空,-2-加载失败但保留旧指针
    int loadLibrary(const QStringList &fileNames,
                    const QList<QPair<void**, QStringList>> &symbolGroups,
                    const QString &loadName,
                    bool forceReload = false) override;

    void *resolve(const QString &loadName, const QString &symbol) const override;
    bool isLoaded(const QString &loadName) const override;
    P_Version loader_version() override;
    const QHash<QString, QHash<QString, void *>> &getSymbolsHash() override;
    static int mergeLoadResults(std::initializer_list<int> results);

private:
    Global_Loader() = default;
    ~Global_Loader() override;

    QHash<QString, QLibrary *> m_libs;//loadName -> QLibrary*
    QHash<QString, QHash<QString, void *>> m_symbols;//loadName -> (符号名称 -> ptr)

    static std::atomic<Global_Loader *> m_instance;
    static std::mutex m_mutex;

public:
    //静态变量(各库自定义路径)
    static QString defaultPath_Qt5Network;
    static QString defaultPath_Qt5Pdf;
    static QString defaultPath_Qt5Svg;
    static QString defaultPath_KF5WindowSystem;
    static QString defaultPath_libpulse;
    static QString defaultPath_libpulse_simple;
    static QString defaultPath_libasound;
    static QString defaultPath_libcairo;
    static QString defaultPath_libarchive;
    static QString defaultPath_librsvg;
    static QString defaultPath_libglib;
    static QString defaultPath_dbus1;
    static QString defaultPath_X11;
    static QString defaultPath_Xext;
    static QString defaultPath_Poppler;
    static QString defaultPath_libavformat;
    static QString defaultPath_libavcodec;
    static QString defaultPath_libavutil;
    static QString defaultPath_libswscale;
    static QString defaultPath_libswresample;
    static QString defaultPath_libavfilter;
    static QString defaultPath_wayland_client;

    //静态变量(类大小)
    static size_t size_QNetworkAccessManager;
    static size_t size_QNetworkRequest;
    static size_t size_QPdfDocument;
    static size_t size_QPdfPageNavigation;
    static size_t size_QSvgRenderer;
    static size_t size_poppler_image;
    static size_t size_poppler_page_renderer;
};

#endif // GLOBAL_LOADER_H
