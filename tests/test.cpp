#include "graphics.h"
#include <array>
#include <algorithm>

// Provide a synthetic file and a separate in-memory output for the save command.
constexpr int GENERIC_READ = 1, GENERIC_WRITE = 2, OPEN_EXISTING = 3;
constexpr int CREATE_ALWAYS = 4, FILE_ATTRIBUTE_NORMAL = 5;
constexpr auto INVALID_HANDLE_VALUE = nullptr;
std::array<unsigned char, 262144> source, saved;
unsigned size = source.size();
bool shortRead;
int openFiles;
void *CreateFile(const char *, int mode, int, void *, int, int, void *) {
    ++openFiles;
    return mode == GENERIC_READ ? source.data() : saved.data();
}
unsigned GetFileSize(void *, void *) { return size; }
void CloseHandle(void *) { --openFiles; }
bool ReadFile(void *file, void *dst, unsigned n, unsigned long *count, void *) {
    *count = shortRead ? n - 1 : n;
    std::memcpy(dst, file, *count);
    return true;
}
bool WriteFile(void *file, void *src, unsigned n, unsigned long *count, void *) {
    *count = n;
    std::memcpy(file, src, n);
    return true;
}

#include "../m2class.h"
using WORD = unsigned short;
enum TShiftState { noShift };
struct TEditForm : TForm {
    TMet2View *Met2Viewer = nullptr;
    void FormKeyDown(TObject *, WORD &, TShiftState);
    void FormPaint(TObject *);
};
#include "../build/methods.inc"

int main() {
    TEditForm form;
    auto press = [&](WORD key) { form.FormKeyDown(nullptr, key, noShift); };
    press(39);
    form.FormPaint(nullptr);
    assert(!paints);

    TMet2View viewer(&form);
    form.Met2Viewer = &viewer;
    assert(!viewer.GetRoomPointer());
    source[0x24001] = 0x42;
    source[0x24200] = 1;
    source[0x21284] = 0x80;
    source[0x1D800] = 0x90;
    source[0x1D801] = 0x50;
    viewer.LoadFromFile("sample");
    assert(viewer.GetRoomPointer() == viewer.ROMData + 0x24200);
    viewer.DrawRoom();
    assert(pixels[0] == 1 && pixels[1] == 2 && pixels[2] == 0 && pixels[3] == 3);
    assert(pixels[8] == 0 && pixels[8 * 256] == 0 && paints == 1);
    press(37);
    press(38);
    assert(!viewer.MapPosX && !viewer.MapPosY && paints == 1);
    press(39);
    press(40);
    assert(viewer.MapPosX == 1 && viewer.MapPosY == 1 && paints == 3);
    viewer.MapPosX = viewer.MapPosY = 15;
    press(39);
    press(40);
    assert(viewer.MapPosX == 15 && viewer.MapPosY == 15 && paints == 3);
    viewer.Area = 7;
    assert(!viewer.GetRoomPointer());

    auto *previous = viewer.ROMData;
    for (int i = 0; i < 2; ++i) {
        size = i ? source.size() : 42;
        shortRead = i;
        try {
            viewer.LoadFromFile("incomplete");
            assert(false);
        } catch (const Exception &) {}
        assert(!openFiles && viewer.ROMData == previous);
    }
    viewer.ROMData[0x14e] = 0xab;
    viewer.ROMData[0x14f] = 0xcd;
    viewer.SaveToFile("output");
    unsigned sum = 0;
    for (unsigned char byte : source) sum += byte;
    assert(saved[0x14e] == ((sum >> 8) & 255) && saved[0x14f] == (sum & 255));
    assert(saved[0x24200] == 1 && !contexts && !openFiles);
}
