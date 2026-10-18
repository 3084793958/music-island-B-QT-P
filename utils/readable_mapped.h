#ifndef READABLE_MAPPED_H
#define READABLE_MAPPED_H

#include <cstddef>
#include <cstdint>
#include <sys/mman.h>
#include <unistd.h>

// 检查 [addr, addr+len) 是否落在进程已映射的用户态内存中。
// 逐页 mincore(2)，不实际解引用，因此绝不会触发 SIGSEGV。
// 三层保护：
//   1. 用户态地址范围（x86_64: 0x10000 ~ 0x7fffffffffff；i386: ~0xbfffffff）
//   2. p + len 溢出检查
//   3. 逐页 mincore，任意一页未映射即返回 false
inline bool isReadableMapped(const void *addr, size_t len)
{
    if (!addr || len == 0)
    {
        return false;
    }
    const uintptr_t p = reinterpret_cast<uintptr_t>(addr);
    const uintptr_t userMax = (sizeof(void *) == 4)
        ? static_cast<uintptr_t>(0xBFFFFFFFUL)
        : static_cast<uintptr_t>(0x00007fffffffffffULL);
    if (p < 0x10000 || p > userMax)
    {
        return false;
    }
    if (p + len < p)
    {
        return false;
    }
    const long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0)
    {
        return false;
    }
    const uintptr_t ps = static_cast<uintptr_t>(pageSize);
    const uintptr_t startPage = p & ~(ps - 1);
    const uintptr_t endPage = (p + len + ps - 1) & ~(ps - 1);
    for (uintptr_t cur = startPage; cur < endPage; cur += ps)
    {
        unsigned char vec = 0;
        if (mincore(reinterpret_cast<void *>(cur), static_cast<size_t>(ps), &vec) != 0)
        {
            return false;
        }
    }
    return true;
}

#endif
