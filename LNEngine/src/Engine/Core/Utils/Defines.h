#pragma once

#if defined(LNE_DEBUG) && defined(LNE_PLATFORM_WINDOWS)
#define lnnew   new( _NORMAL_BLOCK, __FILE__, __LINE__)
#else
#define lnnew   new
#endif

using u8 = uint8_t;
using s8 = int8_t;
using u16 = uint16_t;
using s16 = int16_t;
using u32 = uint32_t;
using s32 = int32_t;
using u64 = uint64_t;
using s64 = int64_t;
using SizeT = std::size_t;

#define MOVABLE_ONLY(T) \
    T(const T&) = delete; \
    T& operator=(const T&) = delete;

#define COPYABLE_ONLY(T) \
    T(T&&) = delete; \
    T& operator=(T&&) = delete;

#define NON_COPYABLE_AND_MOVABLE(T) \
    T(const T&) = delete; \
    T& operator=(const T&) = delete; \
    T(T&&) = delete; \
    T& operator=(T&&) = delete;

#define                     ToKiB(numKiB) numKiB * 1024
#define                     ToMiB(numMiB) numMiB * 1024 * 1024
#define                     ToGiB(numGiB) numGiB * 1024 * 1024 * 1024
