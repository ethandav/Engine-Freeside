#include <Windows.h>

extern "C"
{
    __declspec(dllexport)
    extern const UINT D3D12SDKVersion = FS_AGILITY_SDK_VERSION;

    __declspec(dllexport)
    extern const char* D3D12SDKPath = ".\\D3D12\\";
}