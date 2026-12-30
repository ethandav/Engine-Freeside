fs_add_module(FS_CORE)

target_sources(FS_CORE PRIVATE
    Public/Core/BuildConfig.h
    Public/Core/Windows/UniqueHandle.h
    Private/Windows/UniqueHandle.cpp
    Public/Core/Windows/WindowsError.h
    Public/Core/Logging.h
    Private/Logging.cpp
)

target_compile_definitions(FS_CORE PUBLIC
    FS_BUILD_DEBUG=$<CONFIG:Debug>
    FS_BUILD_DEVELOPMENT=$<CONFIG:Development>
    FS_BUILD_PROFILE=$<CONFIG:Profile>
    FS_BUILD_SHIPPING=$<CONFIG:Shipping>
)

if(WIN32)
    target_compile_definitions(FS_CORE PUBLIC
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        UNICODE
        _UNICODE
    )
endif()

fs_group_sources(FS_CORE)