#ifndef XPOINTER_LOADER_H
#define XPOINTER_LOADER_H

#include <QPoint>

// XQueryPointer 运行时封装。
// 走 Global_Loader，loadName = "X11Core"，只 resolve 4 个符号：
//   XOpenDisplay / XCloseDisplay / XDefaultRootWindow / XQueryPointer
// 与 Easy_Desktop 的 X11_Loader（loadName = "X11"）不冲突。
class XPointer_Loader
{
public:
    static XPointer_Loader *instance();

    // 首次调用时加载 libX11 并打开 Display。
    // 之后调用只是返回缓存状态。
    bool ensureLoaded();

    // 查询当前鼠标按键 mask。
    // mask 的位定义与 X11 一致：
    //   Button1Mask = 1 << 8   (左键)
    //   Button2Mask = 1 << 9   (中键)
    //   Button3Mask = 1 << 10  (右键)
    bool queryMask(unsigned int *outMask);

    // 查询左键是否按下，可选返回鼠标位置（来自 QCursor::pos）。
    bool queryLeftButtonDown(bool *outDown, QPoint *outPos = nullptr);

private:
    XPointer_Loader() = default;
    ~XPointer_Loader() = default;
    XPointer_Loader(const XPointer_Loader &) = delete;
    XPointer_Loader &operator=(const XPointer_Loader &) = delete;

    typedef void *(*XOpenDisplayFunc)(const char *);
    typedef int (*XCloseDisplayFunc)(void *);
    typedef unsigned long (*XDefaultRootWindowFunc)(void *);
    typedef int (*XQueryPointerFunc)(void *, unsigned long, unsigned long *, unsigned long *,
                                     int *, int *, int *, int *, unsigned int *);

    XOpenDisplayFunc m_open = nullptr;
    XCloseDisplayFunc m_close = nullptr;
    XDefaultRootWindowFunc m_root = nullptr;
    XQueryPointerFunc m_query = nullptr;
    void *m_dpy = nullptr;
    unsigned long m_rootWin = 0;
};

#endif
