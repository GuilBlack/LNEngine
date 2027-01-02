#pragma once
#include <concepts>
#include "Engine/GlobalUtils.h"

namespace lne
{
void*                       OSAllocVPages(std::size_t size, const char* file, int line);
void                        OSFreeVPages(void* ptr, std::size_t size);

void                        CheckForVLeaks();

std::size_t                 VPageSize();

inline std::size_t          RoundUpToVPages(std::size_t bytes)
{
    return GlobalUtils::AlignmentRoundUp(bytes, VPageSize());
}

template<typename T>
concept AllocatorConstraint = requires(T& allocator, void* block)
{
    { allocator.Allocate() }        -> std::same_as<void*>;
    { allocator.Deallocate(block) } -> std::same_as<void>;
};
}

#define LneVirtualAlloc(size)       lne::OSAllocVPages(size, __FILE__, __LINE__)
#define LneVirtualFree(ptr, size)   lne::OSFreeVPages(ptr, size)
