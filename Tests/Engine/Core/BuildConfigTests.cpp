#include "Core/BuildConfig.h"

#include <cassert>

#if FS_BUILD_DEBUG
    #if !defined(_DEBUG) || defined(NDEBUG)
        #error "Debug requires the debug CRT and active standard assertions."
    #endif
#else
    #if defined(_DEBUG) || !defined(NDEBUG)
        #error "Development, Profile and Shipping require the release CRT and NDEBUG."
    #endif
#endif

static_assert(
    __cplusplus >= 202002L,
    "Freeside requires C++20 or newer."
);

#if FS_BUILD_DEBUG

static_assert(FS_ENABLE_ASSERTS);
static_assert(FS_ENABLE_DEV_TOOLS);
static_assert(FS_ENABLE_PROFILING);
static_assert(FS_ENABLE_GPU_VALIDATION);

#elif FS_BUILD_DEVELOPMENT

static_assert(FS_ENABLE_ASSERTS);
static_assert(FS_ENABLE_DEV_TOOLS);
static_assert(FS_ENABLE_PROFILING);
static_assert(FS_ENABLE_GPU_VALIDATION);

#elif FS_BUILD_PROFILE

static_assert(!FS_ENABLE_ASSERTS);
static_assert(!FS_ENABLE_DEV_TOOLS);
static_assert(FS_ENABLE_PROFILING);
static_assert(FS_ENABLE_GPU_VALIDATION);

#elif FS_BUILD_SHIPPING

static_assert(!FS_ENABLE_ASSERTS);
static_assert(!FS_ENABLE_DEV_TOOLS);
static_assert(!FS_ENABLE_PROFILING);
static_assert(!FS_ENABLE_GPU_VALIDATION);

#endif

#if defined(FS_ASAN_REQUESTED)

static_assert(FS_BUILD_DEVELOPMENT, "ASan is restricted to Development.");
static_assert(
    FS_ASAN_ENABLED,
    "AddressSanitizer was requested but is not active."
);

#endif
