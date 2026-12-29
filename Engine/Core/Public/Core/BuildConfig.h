#pragma once

#if !defined(FS_BUILD_DEBUG) || \
    !defined(FS_BUILD_DEVELOPMENT) || \
    !defined(FS_BUILD_PROFILE) || \
    !defined(FS_BUILD_SHIPPING)

    #error "Freeside build configuration is missing."

#endif

#if (FS_BUILD_DEBUG + FS_BUILD_DEVELOPMENT + \
     FS_BUILD_PROFILE + FS_BUILD_SHIPPING) != 1

    #error "Exactly one Freeside build configuration must be active."

#endif

#define FS_ENABLE_ASSERTS \
    (FS_BUILD_DEBUG || FS_BUILD_DEVELOPMENT)

#define FS_ENABLE_DEV_TOOLS \
    (FS_BUILD_DEBUG || FS_BUILD_DEVELOPMENT)

#define FS_ENABLE_PROFILING \
    (FS_BUILD_DEBUG || FS_BUILD_DEVELOPMENT || FS_BUILD_PROFILE)

#define FS_ENABLE_GPU_VALIDATION \
    (!FS_BUILD_SHIPPING)

#if defined(__has_feature)

    #if __has_feature(address_sanitizer)
        #define FS_ASAN_ENABLED 1
    #else
        #define FS_ASAN_ENABLED 0
    #endif

#else

    #define FS_ASAN_ENABLED 0

#endif