// In-memory substitutes for the bitmap and drawing calls used by the original header.
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#define __fastcall
struct TObject {};
struct TForm { int Handle = 1; };
using Exception = std::runtime_error;
using HDC = int;
constexpr int GMEM_FIXED = 0, BI_RGB = 0, DIB_RGB_COLORS = 0, SRCCOPY = 0;
struct RGBQUAD { unsigned char blue, green, red, reserved; };
struct BITMAPINFOHEADER {
    int biSize, biWidth, biHeight, biPlanes, biBitCount, biCompression;
    int biSizeImage, biClrUsed, biClrImportant;
};
struct BITMAPINFO { BITMAPINFOHEADER header; RGBQUAD colors[256]; };
void *GlobalAlloc(int, size_t n) { return std::malloc(n); }
void GlobalFree(void *p) { std::free(p); }
int contexts, paints;
HDC GetDC(int handle) { ++contexts; return handle; }
void ReleaseDC(int handle, HDC dc) { assert(handle == dc); --contexts; }
unsigned char *pixels;
RGBQUAD palette[16];
void *CreateDIBSection(HDC, BITMAPINFO *info, int, void **out, void *, int) {
    BITMAPINFOHEADER header;
    std::memcpy(&header, info, sizeof(header));
    assert(header.biWidth == 256 && header.biHeight < 0 && header.biBitCount == 8);
    *out = std::calloc(-header.biHeight, header.biWidth);
    return *out;
}
void DeleteObject(void *p) { std::free(p); }
void StretchDIBits(HDC, int, int, int w, int h, int, int, int, int, void *data,
                   BITMAPINFO *info, int, int) {
    assert(w == 256 && (h == 240 || h == 256));
    pixels = static_cast<unsigned char *>(data);
    auto *raw = reinterpret_cast<unsigned char *>(info);
    std::memcpy(palette, raw + sizeof(BITMAPINFOHEADER), sizeof(palette));
    ++paints;
}
