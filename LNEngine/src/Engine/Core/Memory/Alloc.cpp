#include "Alloc.h"
#include "Engine/Core/Utils/_Defines.h"
#include <cstdio>
#include <stdexcept>

#ifdef LNE_DEBUG
#include "Engine/Core/DataStructures/FlatHashClasses.h"
#include "Engine/Core/Utils/Log.h"
#include <mutex>
#endif

#if defined(LNE_PLATFORM_WINDOWS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace lne
{
#ifdef LNE_DEBUG
struct VirtualAllocInfo
{
    std::size_t     Size;
    const char*     FileName;
    int             Line;
};

static std::mutex                           g_VAMutex;
static FlatHashMap<void*, VirtualAllocInfo> g_VirtualAllocs;
#endif

static bool ReleaseVPages(void* ptr, std::size_t size)
{
#if defined(LNE_PLATFORM_WINDOWS)
    const bool success = VirtualFree(ptr, 0, MEM_RELEASE) != 0;
#else
    const bool success = munmap(ptr, size) == 0;
#endif
    LNE_ASSERT(success, std::format("Failed to release {} bytes of virtual memory at {}\n", size, ptr));

    return success;
}

void* OSAllocVPages(std::size_t size, const char* file, int line)
{
    if (size == 0)
        return nullptr;

#if defined(LNE_PLATFORM_WINDOWS)
    void* ptr = VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (ptr == nullptr)
        return nullptr;
#else
    void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED)
        return nullptr;
#endif

#ifdef LNE_DEBUG
    try
    {
        std::lock_guard lock(g_VAMutex);
        g_VirtualAllocs.emplace(ptr, VirtualAllocInfo{ size, file, line });
    }
    catch (...)
    {
        ReleaseVPages(ptr, size);
        LNE_ASSERT(false, "Failed to record virtual allocation");
    }
#endif

    return ptr;
}

void OSFreeVPages(void* ptr, std::size_t size)
{
    if (ptr == nullptr)
        return;

#ifdef LNE_DEBUG
    std::lock_guard lock(g_VAMutex);
    auto it = g_VirtualAllocs.find(ptr);
    LNE_ASSERT(it != g_VirtualAllocs.end() && it->second.Size == size, "Unknown virtual allocation or incorrect release size");

    if (ReleaseVPages(ptr, size))
        g_VirtualAllocs.erase(it);
#else
    ReleaseVPages(ptr, size);
#endif
}

void CheckForVLeaks()
{
#ifdef LNE_DEBUG
    std::lock_guard lock(g_VAMutex);
    for (const auto& [ptr, info] : g_VirtualAllocs)
    {
        // In case the test env doesn't have a logger, print to stderr instead.
        if (Log::s_EngineLogger)
            LNE_ERROR("Leaked virtual memory at {} ({} bytes) {}:{}", ptr, info.Size, info.FileName, info.Line);
        else
        {
            std::fprintf(stderr, "Leaked virtual memory at %p (%zu bytes) %s:%d\n",
                ptr, info.Size, info.FileName, info.Line);
        }
    }
#endif
}

std::size_t VPageSize()
{
    static const std::size_t pageSize = []() -> std::size_t
    {
#if defined(LNE_PLATFORM_WINDOWS)
        SYSTEM_INFO info{};
        GetSystemInfo(&info);
        return info.dwPageSize;
#else
        long size = sysconf(_SC_PAGESIZE);
        LNE_ASSERT(size > 0, "Failed to query the system page size");

        return static_cast<std::size_t>(size);
#endif
    }();
    return pageSize;
}
}
