#pragma once

#ifdef LNE_PLATFORM_WINDOWS
#define LNE_DEBUG_BREAK __debugbreak()
#elif defined(LNE_PLATFORM_LINUX)
#include <csignal>
#define LNE_DEBUG_BREAK std::raise(SIGTRAP)
#else
#define LNE_DEBUG_BREAK
#endif

#include "Defines.h"

#if defined(LNE_DEBUG)
#define LNE_ASSERT(x, ...) { if(!(x)) { LNE_ERROR("Assertion Failed: {}", __VA_ARGS__); LNE_DEBUG_BREAK; } }
#else
#define LNE_ASSERT(x, ...) x
#endif
