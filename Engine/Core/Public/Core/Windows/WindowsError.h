#pragma once

#include <Windows.h>

#define FS_RETURN_IF_FAILED(expression)              \
    do                                               \
    {                                                \
        const HRESULT fsHr_ = (expression);          \
        if (FAILED(fsHr_))                           \
            return fsHr_;                            \
    } while (false)