#ifndef XEX_DASHBOARD_TEST_XTL_H
#define XEX_DASHBOARD_TEST_XTL_H

// Host-only declarations used to syntax-check the Xbox adapter. This is not an
// XDK replacement and is never included by an Xbox build.

#include <cstdarg>
#include <cstring>

#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
#ifndef WINAPI
#define WINAPI
#endif
#ifndef APIENTRY
#define APIENTRY
#endif

typedef void VOID;
typedef int BOOL;
typedef int BOOLEAN;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef long HRESULT;
typedef unsigned long D3DCOLOR;
typedef void* HANDLE;
typedef HANDLE HMODULE;
typedef void* FARPROC;
typedef unsigned long long ULONGLONG;
typedef wchar_t WCHAR;
typedef WCHAR* PWCHAR;

#define TRUE 1
#define FALSE 0
#define ERROR_SUCCESS 0
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_HIDDEN 0x02
#define FILE_ATTRIBUTE_SYSTEM 0x04
#define DLL_PROCESS_DETACH 0
#define DLL_PROCESS_ATTACH 1
#define CREATE_SUSPENDED 0x00000004
#define SUCCEEDED(value) ((HRESULT)(value) >= 0)
#define ZeroMemory(destination, length) std::memset((destination), 0, (length))

#define D3D_SDK_VERSION 32
#define D3DFMT_A8R8G8B8 1
#define D3DMULTISAMPLE_NONE 0
#define D3DSWAPEFFECT_DISCARD 1
#define D3DDEVTYPE_HAL 1
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x40
#define D3DPRESENT_INTERVAL_ONE 1
#define D3DCLEAR_TARGET 1
#define D3DCOLOR_ARGB(a, r, g, b) ((D3DCOLOR)((((DWORD)(a) & 0xff) << 24) | (((DWORD)(r) & 0xff) << 16) | (((DWORD)(g) & 0xff) << 8) | ((DWORD)(b) & 0xff)))

struct D3DRECT {
    long x1;
    long y1;
    long x2;
    long y2;
};

struct D3DPRESENT_PARAMETERS {
    unsigned int BackBufferWidth;
    unsigned int BackBufferHeight;
    int BackBufferFormat;
    unsigned int BackBufferCount;
    int MultiSampleType;
    unsigned long MultiSampleQuality;
    int SwapEffect;
    void* hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    int AutoDepthStencilFormat;
    unsigned long Flags;
    unsigned int FullScreen_RefreshRateInHz;
    unsigned int PresentationInterval;
};

class D3DDevice {
public:
    HRESULT Clear(DWORD, const D3DRECT*, DWORD, D3DCOLOR, float, DWORD);
    HRESULT Present(const void*, const void*, void*, const void*);
    unsigned long Release();
};

class IDirect3D9 {
public:
    HRESULT CreateDevice(unsigned int, int, void*, DWORD, D3DPRESENT_PARAMETERS*, D3DDevice**);
    unsigned long Release();
};

typedef IDirect3D9* LPDIRECT3D9;
LPDIRECT3D9 Direct3DCreate9(unsigned int);

struct XVIDEO_MODE {
    DWORD dwDisplayWidth;
    DWORD dwDisplayHeight;
};

VOID XGetVideoMode(XVIDEO_MODE*);

struct WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    char cFileName[260];
};

struct SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
};

DWORD GetFileAttributesA(const char*);
DWORD GetLastError();
VOID SetLastError(DWORD);
HANDLE FindFirstFileA(const char*, WIN32_FIND_DATAA*);
BOOL FindNextFileA(HANDLE, WIN32_FIND_DATAA*);
BOOL FindClose(HANDLE);
int _stricmp(const char*, const char*);
int _strnicmp(const char*, const char*, unsigned long);
HMODULE GetModuleHandle(const char*);
FARPROC GetProcAddress(HMODULE, const char*);
HANDLE CreateThread(void*, DWORD, DWORD (WINAPI*)(void*), void*, DWORD, DWORD*);
BOOL CloseHandle(HANDLE);
DWORD WaitForSingleObject(HANDLE, DWORD);
DWORD XSetThreadProcessor(HANDLE, DWORD);
DWORD ResumeThread(HANDLE);
extern "C" DWORD __stdcall XexLoadImage(const char*, DWORD, DWORD, HANDLE*);
extern "C" DWORD __stdcall XexLoadImageFromMemory(void*, DWORD, const char*, DWORD, DWORD, HANDLE*);
extern "C" void __stdcall XexUnloadImage(HANDLE);

struct XINPUT_GAMEPAD {
    WORD wButtons;
    BYTE bLeftTrigger;
    BYTE bRightTrigger;
    short sThumbLX;
    short sThumbLY;
    short sThumbRX;
    short sThumbRY;
};

struct XINPUT_STATE {
    DWORD dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
};

#define XINPUT_GAMEPAD_DPAD_UP 0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN 0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT 0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x0008
#define XINPUT_GAMEPAD_START 0x0010
#define XINPUT_GAMEPAD_BACK 0x0020
#define XINPUT_GAMEPAD_LEFT_SHOULDER 0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_A 0x1000
#define XINPUT_GAMEPAD_B 0x2000
#define XINPUT_GAMEPAD_X 0x4000
#define XINPUT_GAMEPAD_Y 0x8000

DWORD XInputGetState(DWORD, XINPUT_STATE*);
VOID XLaunchNewImage(const char*, const void*);
DWORD XContentLaunchImageFromFile(const char*, const char*);
DWORD GetTickCount();
VOID GetLocalTime(SYSTEMTIME*);
VOID Sleep(DWORD);
VOID OutputDebugStringA(const char*);
int wsprintfA(char*, const char*, ...);
int _snprintf(char*, unsigned long, const char*, ...);

#define XLAUNCH_KEYWORD_DEFAULT_APP ((const char*)0)

#endif
