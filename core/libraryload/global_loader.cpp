#include "global_loader.h"

#include <QLibrary>


#ifdef USE_PLATFORM_WIN32
QString Global_Loader::defaultPath_Qt5Network             = "Qt5Network.dll";
QString Global_Loader::defaultPath_Qt5Pdf                 = "Qt5Pdf.dll";
QString Global_Loader::defaultPath_Qt5Svg                 = "Qt5Svg.dll";
QString Global_Loader::defaultPath_KF5WindowSystem        = "KF5WindowSystem.dll";
QString Global_Loader::defaultPath_libpulse               = "libpulse-0.dll";
QString Global_Loader::defaultPath_libpulse_simple        = "libpulse-simple-0.dll";
QString Global_Loader::defaultPath_libasound              = "libasound-2.dll";
QString Global_Loader::defaultPath_libcairo               = "libcairo-2.dll";
QString Global_Loader::defaultPath_libarchive             = "archive-13.dll";
QString Global_Loader::defaultPath_librsvg                = "librsvg-2-2.dll";
QString Global_Loader::defaultPath_libglib                = "libglib-2.0-0.dll";
QString Global_Loader::defaultPath_dbus1                  = "libdbus-1-3.dll";
QString Global_Loader::defaultPath_X11                    = "libX11-6.dll";
QString Global_Loader::defaultPath_Xext                   = "libXext-6.dll";
QString Global_Loader::defaultPath_Poppler                = "poppler-cpp.dll";
QString Global_Loader::defaultPath_libavformat            = "avformat-60.dll";
QString Global_Loader::defaultPath_libavcodec             = "avcodec-60.dll";
QString Global_Loader::defaultPath_libavutil              = "avutil-58.dll";
QString Global_Loader::defaultPath_libswscale             = "swscale-7.dll";
QString Global_Loader::defaultPath_libswresample          = "swresample-4.dll";
QString Global_Loader::defaultPath_libavfilter            = "avfilter-9.dll";
QString Global_Loader::defaultPath_wayland_client         = "libwayland-client-0.dll";
#else
QString Global_Loader::defaultPath_Qt5Network             = "libQt5Network.so.5";
QString Global_Loader::defaultPath_Qt5Pdf                 = "libQt5Pdf.so.5";
QString Global_Loader::defaultPath_Qt5Svg                 = "libQt5Svg.so.5";
QString Global_Loader::defaultPath_KF5WindowSystem        = "KF5WindowSystem";
QString Global_Loader::defaultPath_libpulse               = "libpulse.so.0.20.3";
QString Global_Loader::defaultPath_libpulse_simple        = "libpulse-simple.so.0";
QString Global_Loader::defaultPath_libasound              = "libasound.so.2.0.0";
QString Global_Loader::defaultPath_libcairo               = "libcairo.so.2.11600.0";
QString Global_Loader::defaultPath_libarchive             = "libarchive.so.13.1.0";
QString Global_Loader::defaultPath_librsvg                = "librsvg-2.so.2.40.0";
QString Global_Loader::defaultPath_libglib                = "libglib-2.0.so.0.7400.0";
QString Global_Loader::defaultPath_dbus1                  = "libdbus-1.so.3";
QString Global_Loader::defaultPath_X11                    = "libX11.so.6";
QString Global_Loader::defaultPath_Xext                   = "libXext.so.6";
QString Global_Loader::defaultPath_Poppler                = "libpoppler-cpp.so.0";
QString Global_Loader::defaultPath_libavformat            = "libavformat.so";
QString Global_Loader::defaultPath_libavcodec             = "libavcodec.so";
QString Global_Loader::defaultPath_libavutil              = "libavutil.so";
QString Global_Loader::defaultPath_libswscale             = "libswscale.so";
QString Global_Loader::defaultPath_libswresample          = "libswresample.so";
QString Global_Loader::defaultPath_libavfilter            = "libavfilter.so";
QString Global_Loader::defaultPath_wayland_client         = "libwayland-client.so.0";
#endif
// [patch:fix_arch]
// 默认值按 ABI 分支,依据 layout_32.txt / layout_64.txt / layout_arm.txt 实测:
//   LP64  (x86_64 / aarch64 / riscv64): 与实测一致
//   ILP32 (i386 / arm32)              : 用 32 位实测值;QtPdf 两项因无官方 32 位包,
//                                        是死代码,沿用 LP64 保守值
#if defined(__LP64__) || defined(_LP64) || defined(_WIN64)
size_t  Global_Loader::size_QNetworkAccessManager         = 16;
size_t  Global_Loader::size_QNetworkRequest               = 8;
size_t  Global_Loader::size_QPdfDocument                  = 24;
size_t  Global_Loader::size_QPdfPageNavigation            = 16;
size_t  Global_Loader::size_QSvgRenderer                  = 16;
size_t  Global_Loader::size_poppler_image                 = 8;
size_t  Global_Loader::size_poppler_page_renderer         = 8;
#else
size_t  Global_Loader::size_QNetworkAccessManager         = 8;
size_t  Global_Loader::size_QNetworkRequest               = 4;
size_t  Global_Loader::size_QPdfDocument                  = 24;   // 保守,32 位下大概率用不到
size_t  Global_Loader::size_QPdfPageNavigation            = 16;   // 保守,同上
size_t  Global_Loader::size_QSvgRenderer                  = 8;
size_t  Global_Loader::size_poppler_image                 = 4;
size_t  Global_Loader::size_poppler_page_renderer         = 4;
#endif


std::atomic<Global_Loader *> Global_Loader::m_instance{nullptr};
std::mutex Global_Loader::m_mutex;

static const QString kLibraryPinPrefix = QStringLiteral("@");

int Global_Loader::mergeLoadResults(std::initializer_list<int> results)
{
    bool hasMinus2 = false;
    bool hasMinus1 = false;
    bool allZero = true;

    for (int r : results)
    {
        if (r == -2)
        {
            hasMinus2 = true;
        }
        if (r == -1)
        {
            hasMinus1 = true;
        }
        if (r != 0)
        {
            allZero = false;
        }
    }

    if (hasMinus2)
    {
        return -2;
    }
    if (hasMinus1)
    {
        return -1;
    }
    if (allZero)
    {
        return 0;
    }
    return 1;
}

Global_Loader *Global_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Global_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Global_Loader::cleanup()
{
    Global_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

Global_Loader::~Global_Loader()
{
    qDeleteAll(m_libs);
    m_libs.clear();
    m_symbols.clear();
}
int Global_Loader::loadLibrary(const QStringList &fileNames,
                               const QList<QPair<void**, QStringList>> &symbolGroups,
                               const QString &loadName,
                               bool forceReload)
{
    if (forceReload && m_libs.contains(loadName))
    {
        QLibrary *oldLib = m_libs[loadName];
        oldLib->unload();
        delete oldLib;
        m_libs.remove(loadName);
        m_symbols.remove(loadName);
    }

    //尝试加载新库
    bool wasLoaded = m_libs.contains(loadName);
    QLibrary *oldLib = wasLoaded ? m_libs[loadName] : nullptr;
    QLibrary *newLib = nullptr;
    bool loadOk = false;

    //若未加载或强制重载后,必须加载新库
    if (!wasLoaded)
    {
        for (const QString &fn : fileNames)
        {
            bool force_stop = fn.startsWith(kLibraryPinPrefix);
            const QString realFn = force_stop ? fn.mid(kLibraryPinPrefix.size()) : fn;
            QLibrary *temp = new QLibrary(realFn);
            if (temp->load())
            {
                newLib = temp;
                loadOk = true;
                break;
            }
            delete temp;
            if (force_stop)
            {
                break;
            }
        }
        if (loadOk)
        {
            m_libs[loadName] = newLib;
        }
    }
    else
    {
        //非强制重载且库已存在,尝试加载新库,不卸载旧库
        for (const QString &fn : fileNames)
        {
            bool force_stop = fn.startsWith(kLibraryPinPrefix);
            const QString realFn = force_stop ? fn.mid(kLibraryPinPrefix.size()) : fn;
            QLibrary *temp = new QLibrary(realFn);
            if (temp->load())
            {
                newLib = temp;
                loadOk = true;
                break;
            }
            delete temp;
            if (force_stop)
            {
                break;
            }
        }
        if (loadOk)
        {
            //新库加载成功,替换旧库
            oldLib->unload();
            delete oldLib;
            m_libs[loadName] = newLib;
            m_symbols[loadName].clear();//旧符号失效
        }
        else
        {
            //新库加载失败,保留旧库,返回 -2
            return -2;
        }
    }

    if (!loadOk)
    {
        for (const auto &group : symbolGroups)
        {
            if (group.first)
            {
                *(group.first) = nullptr;
            }
        }
        return -1;
    }

    //新库已就绪,解析符号
    QHash<QString, void*> &symMap = m_symbols[loadName];
    int totalGroups = symbolGroups.size();
    int validGroups = 0;

    for (const auto &group : symbolGroups)
    {
        void **outPtr = group.first;
        const QStringList syms = group.second;

        if (!outPtr)
        {
            if (outPtr)
            {
                *outPtr = nullptr;
            }
            continue;
        }

        bool found = false;
        for (const QString &sym : syms)
        {
            void *addr = nullptr;
            auto it = symMap.find(sym);
            if (it != symMap.end())
            {
                addr = it.value();
            }
            else
            {
                addr = reinterpret_cast<void*>(newLib->resolve(sym.toUtf8().constData()));
                if (addr)
                {
                    symMap[sym] = addr;
                }
            }
            if (addr)
            {
                *outPtr = addr;
                found = true;
                validGroups++;
                break;
            }
        }
        if (!found)
        {
            *outPtr = nullptr;
        }
    }

    if (validGroups == totalGroups)
    {
        return 0;//全部有效
    }

    else if (validGroups > 0)
    {
        return 1;//部分有效
    }
    else
    {
        //全部无效:卸载库,清空记录,返回 -1
        newLib->unload();
        delete newLib;
        m_libs.remove(loadName);
        m_symbols.remove(loadName);
        return -1;
    }
}
void *Global_Loader::resolve(const QString &loadName, const QString &symbol) const
{
    auto it = m_symbols.constFind(loadName);
    if (it == m_symbols.constEnd())
    {
        return nullptr;
    }
    return it.value().value(symbol, nullptr);
}

bool Global_Loader::isLoaded(const QString &loadName) const
{
    return m_libs.contains(loadName);
}
P_Version Global_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
const QHash<QString, QHash<QString, void *> > &Global_Loader::getSymbolsHash()
{
    return m_symbols;
}
