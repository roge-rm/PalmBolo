// Only the DIB memory is needed to test the CE drawing code on the host.
#include <stdint.h>
#include <stdlib.h>
typedef void *HDC, *HBITMAP, *HGDIOBJ;
typedef uint8_t BYTE;
typedef uint32_t DWORD;
typedef struct { BYTE rgbBlue, rgbGreen, rgbRed, reserved; } RGBQUAD;
typedef struct {
	int biSize, biWidth, biHeight, biPlanes, biBitCount, biCompression, biSizeImage;
} BITMAPINFOHEADER;
typedef struct { BITMAPINFOHEADER header; } BITMAPINFO;
#define BI_RGB 0
#define BI_BITFIELDS 3
#define CreateDIBSection(dc,info,fmt,buf,h,pos) (*(buf) = calloc(1, (info)->header.biSizeImage))
#define GetDC(window) ((void *)1)
#define ReleaseDC(window,dc) ((void)0)
#define CreateCompatibleDC(dc) (dc)
static inline HGDIOBJ SelectObject(HDC dc, HGDIOBJ obj) { (void)dc; return obj; }
#define DeleteObject(obj) free(obj)
#define DeleteDC(dc) ((void)0)
#define WHITENESS 1
#define BLACKNESS 0
#define SRCCOPY 2
#define BitBlt(dc,x,y,w,h,src,sx,sy,op) ((void)(op), (void)(dc), (void)(x), (void)(y), (void)(w), (void)(h))
