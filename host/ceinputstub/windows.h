#ifndef CE_INPUT_STUB_H
#define CE_INPUT_STUB_H
#include <stdint.h>
#include <stddef.h>
typedef int HWND, HDC, HANDLE, LRESULT, PAINTSTRUCT, HINSTANCE, MSG, HBRUSH;
typedef int HICON;
typedef unsigned UINT, WPARAM, LPARAM;
typedef uint32_t DWORD;
typedef wchar_t WCHAR, *LPWSTR;
#define CALLBACK
#define WINAPI
#define MAX_PATH 260
typedef struct { DWORD dwFileAttributes; WCHAR cFileName[MAX_PATH]; } WIN32_FIND_DATA;
typedef struct {
	HINSTANCE hInstance;
	LRESULT (*lpfnWndProc)(HWND,UINT,WPARAM,LPARAM);
	LPWSTR lpszClassName;
	HBRUSH hbrBackground;
	HICON hIcon;
} WNDCLASS;
enum { IMAGE_ICON, LR_DEFAULTCOLOR, WM_SETICON, ICON_SMALL };
static int taskIcon, releasedIcon;
#define DestroyIcon(icon) (releasedIcon=(icon))
#define MAKEINTRESOURCE(n) (n)
#define LoadIcon(instance,id) ((id)==1 ? 32 : 0)
#define LoadImage(instance,id,type,w,h,flags) ((id)==1 && (type)==IMAGE_ICON && (w)==16 && (h)==16 ? 16 : 0)
#define SendMessage(hwnd,msg,kind,icon) (taskIcon=((msg)==WM_SETICON && (kind)==ICON_SMALL ? (icon) : 0))
enum { WM_ACTIVATE, WM_SIZE, WM_SETTINGCHANGE, WM_PAINT, WM_LBUTTONDOWN,
	WM_LBUTTONUP, WM_KEYDOWN, WM_KEYUP, WM_TIMER, WM_CLOSE,
	WM_MOUSEMOVE, WM_CANCELMODE, WM_CAPTURECHANGED };
enum { VK_ESCAPE=27, VK_BACK=8, VK_TAB=9, VK_RETURN=13, VK_SPACE=32,
	VK_LEFT=37, VK_UP, VK_RIGHT, VK_DOWN, VK_F1=112, VK_F2, WA_INACTIVE=0 };
#define LOWORD(x) ((x)&65535)
#define HIWORD(x) ((x)>>16)
#define min(a,b) ((a)<(b)?(a):(b))
static DWORD nowMs;
#define GetTickCount() nowMs
#define MoveWindow(w,...) ((void)(w))
#define InvalidateRect(...) ((void)0)
#define INVALID_HANDLE_VALUE (-1)
#define FILE_ATTRIBUTE_DIRECTORY 16
#define FindFirstFile(...) INVALID_HANDLE_VALUE
#define FindNextFile(...) 0
#define FindClose(...) ((void)0)
#define CreateFile(...) INVALID_HANDLE_VALUE
#define ReadFile(...) 0
#define GetFileSize(...) 0
#define CloseHandle(...) ((void)0)
#define PostQuitMessage(...) ((void)0)
#define BeginPaint(w,p) ((void)(p),1)
#define EndPaint(...) ((void)0)
#define DefWindowProc(...) 0
#define GetStockObject(...) 0
#define FindWindow(...) 0
#define SetForegroundWindow(...) ((void)0)
#define RegisterClass(w) ((w)->lpfnWndProc!=NULL)
#define GetModuleFileName(...) 0
#define CreateWindowEx(...) 1
#define SetTimer(...) 1
#define KillTimer(...) ((void)0)
#define GetMessage(m,...) ((void)(m),0)
#define TranslateMessage(...) ((void)0)
#define DispatchMessage(...) ((void)0)
#define MessageBox(...) ((void)0)
#define DestroyWindow(...) ((void)0)
#endif
