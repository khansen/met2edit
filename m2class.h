typedef struct {
BITMAPINFOHEADER bmiHeader;
RGBQUAD          bmiColors[256];
} IMAGEINFO123;

typedef struct {
void *bmptr;
void *bmhnd;
IMAGEINFO123 bminfo;
} Image123;

class TMet2View {

private:
unsigned char NameTable[32*32];
void DrawNameTable(void);
void *TilePatterns;
TForm *Form;

public:
TMet2View(TForm *frm);    // Constructor
~TMet2View();       // Destructor
void LoadFromFile(const char *filename);
void SaveToFile(const char *filename);
void DrawRoom(void);
void Paint(void);
unsigned char *GetRoomPointer(void);
Image123 Image;
unsigned int MapPosX;
unsigned int MapPosY;
unsigned int Area;
unsigned char *ROMData;
};

//----------------------------------------------------------------------------

TMet2View::TMet2View(TForm *frm)
{
Form = frm;
ROMData = NULL;

// Allocate memory for bit patterns

TilePatterns = (unsigned char *)GlobalAlloc(GMEM_FIXED, 65536*8);
if (TilePatterns == NULL)
    {
    throw Exception("Unable to allocate memory for bit patterns.");
    }

// Generate all possible bit patterns

int index = 0;
for (int a=0; a<65536; a++)
    for (int bit=7; bit>=0; bit--)
        ((unsigned char *)TilePatterns)[index++] =
            (unsigned char)(((a >> bit) & 1) | (((a >> (bit + 8)) & 1) << 1));

// Set up bitmap header

Image.bminfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
Image.bminfo.bmiHeader.biWidth = 256;
Image.bminfo.bmiHeader.biHeight = -256;
Image.bminfo.bmiHeader.biPlanes = 1;
Image.bminfo.bmiHeader.biBitCount = 8;
Image.bminfo.bmiHeader.biCompression = BI_RGB;
Image.bminfo.bmiHeader.biSizeImage = 0;
Image.bminfo.bmiHeader.biClrUsed = 0;
Image.bminfo.bmiHeader.biClrImportant = 0;

// Create bitmap

HDC dc = GetDC(Form->Handle);
Image.bmhnd = CreateDIBSection(dc,
                                (BITMAPINFO *)&Image.bminfo,
                                DIB_RGB_COLORS,
                                &Image.bmptr,
                                NULL,
                                0);
ReleaseDC(Form->Handle, dc);
if (!Image.bmhnd)
    {
    GlobalFree(TilePatterns);
    throw Exception("Unable to create bitmap.");
    }

// Set up palette

unsigned char gbpal[4*4] = { 0, 0, 0, 0,
                            144, 255, 255, 0,
                            60, 168, 168, 0,
                            36, 112, 112, 0};
memcpy(&Image.bminfo.bmiColors, gbpal, 4*4);

MapPosX = 0;
MapPosY = 0;
Area = 0;
}

//----------------------------------------------------------------------------

TMet2View::~TMet2View()
{
GlobalFree(ROMData);
GlobalFree(TilePatterns);
DeleteObject(Image.bmhnd);
}

//----------------------------------------------------------------------------

void TMet2View::DrawRoom(void)
{
unsigned char *RoomData;
unsigned char *MacroData;
unsigned char Macro;
unsigned int NameTableOfs;

RoomData = GetRoomPointer();
if (!RoomData)
    return;

for (int y=0; y<16; y++)
    {
    for (int x=0; x<16; x++)
        {
        Macro = RoomData[(y << 4) + x];
        MacroData = &ROMData[0x21280 + (Macro << 2)];
        NameTableOfs = (y << 6) + (x << 1);
        NameTable[NameTableOfs+0] = MacroData[0];
        NameTable[NameTableOfs+1] = MacroData[1];
        NameTable[NameTableOfs+32] = MacroData[2];
        NameTable[NameTableOfs+33] = MacroData[3];
        }
    }

DrawNameTable();
Paint();
};

//----------------------------------------------------------------------------

void TMet2View::Paint(void)
{
HDC WinHDC = GetDC(Form->Handle);
StretchDIBits(WinHDC,
                0,
                0,
                256,
                256,
                0,
                0,
                256,
                256,
                Image.bmptr,
                (BITMAPINFO *) &Image.bminfo,
                DIB_RGB_COLORS,
                SRCCOPY);
ReleaseDC(Form->Handle, WinHDC);
};

//----------------------------------------------------------------------------

void TMet2View::DrawNameTable(void)
{
unsigned int BitMapPos;
unsigned int BitIndex;
unsigned char *TilePtr;
unsigned char Tile;

for (int y=0; y<32; y++)
    {
    for (int x=0; x<32; x++)
        {
        BitMapPos = (y << 9) + (x << 1);
        Tile = NameTable[(y << 5) + x];
        Tile ^= 0x80;
        TilePtr = &ROMData[0x1D800 + (Tile << 4)];
        for (int a=0; a<16; a+=2) // Do eight lines
            {
            BitIndex = TilePtr[a] + (TilePtr[a+1] << 8);
            ((int *)Image.bmptr)[BitMapPos] = ((int *)TilePatterns)[BitIndex << 1];
            ((int *)Image.bmptr)[BitMapPos+1] = ((int *)TilePatterns)[(BitIndex << 1) + 1];
            BitMapPos += 256/4;
            }
        }
    }
};

//----------------------------------------------------------------------------

unsigned char *TMet2View::GetRoomPointer(void)
{
unsigned int AreaOfs;
unsigned int MapIndex;
unsigned int RoomOfs;
if (!ROMData || Area >= 7 || MapPosX >= 16 || MapPosY >= 16)
    return NULL;

AreaOfs = (Area << 14) + 0x24000;
MapIndex = (MapPosY << 5) + (MapPosX << 1);
const unsigned char *p = &ROMData[AreaOfs + MapIndex];
RoomOfs = ((p[0] | (p[1] << 8)) & 0x3FFF) + AreaOfs;
if (RoomOfs > 262144 - 256)
    return NULL;
return &ROMData[RoomOfs];
};

//----------------------------------------------------------------------------

void TMet2View::LoadFromFile(const char *filename)
{
void *filehandle;
unsigned int filesize;
unsigned long numbytes;

filehandle = CreateFile(filename,
                        GENERIC_READ,
                        0,
                        NULL,
                        OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL,
                        NULL);

if (filehandle == INVALID_HANDLE_VALUE)
    {
    throw Exception("Could not open the specified file.");
    }

filesize = GetFileSize(filehandle, NULL);
if (filesize != 262144)
    {
    CloseHandle(filehandle);
    throw Exception("Expected a 262,144-byte ROM.");
    }

unsigned char *data = (unsigned char *)GlobalAlloc(GMEM_FIXED, 262144);
if (!data || !ReadFile(filehandle, data, 262144, &numbytes, NULL) || numbytes != 262144)
    {
    CloseHandle(filehandle);
    if (data) GlobalFree(data);
    throw Exception("Could not read the entire ROM.");
    }
CloseHandle(filehandle);
if (ROMData) GlobalFree(ROMData);
ROMData = data;
};

//----------------------------------------------------------------------------

void TMet2View::SaveToFile(const char *filename)
{
void *filehandle;
unsigned long numbytes;
unsigned int checksum = 0;

if (!ROMData)
    return;

// recalculate checksum

for (unsigned int i=0; i<262144; i++)
    checksum += ROMData[i];
checksum -= ROMData[0x14E] + ROMData[0x14F];
ROMData[0x14E] = (unsigned char)((checksum >> 8) & 0xFF);
ROMData[0x14F] = (unsigned char)(checksum & 0xFF);

// create file, open for writing

filehandle = CreateFile(filename,
                        GENERIC_WRITE,
                        0,
                        NULL,
                        CREATE_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL,
                        NULL);

// write ROM data to file

if (filehandle == INVALID_HANDLE_VALUE)
    throw Exception("Could not open the output file.");
if (!WriteFile(filehandle, ROMData, 262144, &numbytes, NULL) || numbytes != 262144)
    {
    CloseHandle(filehandle);
    throw Exception("Could not write the entire ROM.");
    }
CloseHandle(filehandle);
};
