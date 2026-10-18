#include "xpointer_loader.h"
#include "core/libraryload/global_loader.h"

#include <QCursor>

XPointer_Loader *XPointer_Loader::instance()
{
    static XPointer_Loader s;
    return &s;
}
bool XPointer_Loader::ensureLoaded()
{
    if (m_dpy)
    {
        return true;
    }
    int ret = Global_Loader::instance()->loadLibrary(
        {Global_Loader::defaultPath_X11, "libX11.so.6", "libX11.so"},
        {
            {reinterpret_cast<void **>(&m_open), {"XOpenDisplay"}},
            {reinterpret_cast<void **>(&m_close), {"XCloseDisplay"}},
            {reinterpret_cast<void **>(&m_root), {"XDefaultRootWindow"}},
            {reinterpret_cast<void **>(&m_query), {"XQueryPointer"}}
        },
        "X11Core",
        false);
    if (ret < 0 || !m_open || !m_close || !m_root || !m_query)
    {
        return false;
    }
    m_dpy = m_open(nullptr);
    if (!m_dpy)
    {
        return false;
    }
    m_rootWin = m_root(m_dpy);
    return true;
}
bool XPointer_Loader::queryMask(unsigned int *outMask)
{
    if (!ensureLoaded())
    {
        return false;
    }
    unsigned long rootRet = 0;
    unsigned long childRet = 0;
    int rootX = 0;
    int rootY = 0;
    int winX = 0;
    int winY = 0;
    unsigned int mask = 0;
    if (!m_query(m_dpy, m_rootWin, &rootRet, &childRet, &rootX, &rootY, &winX, &winY, &mask))
    {
        return false;
    }
    if (outMask)
    {
        *outMask = mask;
    }
    return true;
}
bool XPointer_Loader::queryLeftButtonDown(bool *outDown, QPoint *outPos)
{
    unsigned int mask = 0;
    if (!queryMask(&mask))
    {
        return false;
    }
    if (outDown)
    {
        *outDown = (mask & (1u << 8)) != 0;
    }
    if (outPos)
    {
        *outPos = QCursor::pos();
    }
    return true;
}
