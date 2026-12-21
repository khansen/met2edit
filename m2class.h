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
void LoadFromFile(char *filename);
void SaveToFile(char *filename);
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

// Allocate memory for bit patterns

TilePatterns = (unsigned char *)GlobalAlloc(GMEM_FIXED, 65536*8);
if (TilePatterns == NULL)
    {
    Application->MessageBox("Fatal error: Unable to allocate memory for bit patterns.", "Error message", MB_OK);
    }

// Generate all possible bit patterns

char bp1;
char bp2;
int index = 0;

for (int a=0; a<65536; a++)
    {
    bp1 = (char)(a & 0xFF);
    bp2 = (char)(a >> 8);
    bp2 = _rotl(bp2, 1);
    for (int b=0; b<8; b++)
        {
        bp1 = _rotl(bp1, 1);
        bp2 = _rotl(bp2, 1);
        ((char *)TilePatterns)[index++] = (char)((bp1 & 1) | (bp2 & 2));
        }
    }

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

Image.bmhnd = CreateDIBSection(GetDC(Form->Handle),
                                (BITMAPINFO *)&Image.bminfo,
                                DIB_RGB_COLORS,
                                &Image.bmptr,
                                NULL,
                                NULL);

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
}

//----------------------------------------------------------------------------

void TMet2View::DrawRoom(void)
{
unsigned char *RoomData;
unsigned char *MacroData;
unsigned char Macro;
unsigned int NameTableOfs;

RoomData = GetRoomPointer();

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
void *p;

AreaOfs = (Area << 14) + 0x24000;
MapIndex = (MapPosY << 5) + (MapPosX << 1);
p = &ROMData[AreaOfs + MapIndex];
RoomOfs = (*(unsigned short *)p & 0x3FFF) + AreaOfs;
return &ROMData[RoomOfs];
};

//----------------------------------------------------------------------------

void TMet2View::LoadFromFile(char *filename)
{
void *filehandle;
unsigned int filesize;
unsigned long numbytes;

filehandle = CreateFile(filename,
                        GENERIC_READ,
                        NULL,
                        NULL,
                        OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL,
                        NULL);

if (filehandle == INVALID_HANDLE_VALUE)
    {
    Application->MessageBox("Could not open the specified file.", "Error message", MB_OK);
    Application->Terminate();
    }

filesize = GetFileSize(filehandle, NULL);
if (filesize != 262144)
    {
    Application->MessageBox("The Metroid 2 ROM must be 262,144 bytes in size.", "Error message", MB_OK);
    Application->Terminate();
    }

ROMData = (unsigned char *)GlobalAlloc(GMEM_FIXED,
                                       262144);
ReadFile(filehandle,
         ROMData,
         262144,
         &numbytes,
         NULL);

CloseHandle(filehandle);
};

//----------------------------------------------------------------------------

void TMet2View::SaveToFile(char *filename)
{
void *filehandle;
unsigned long numbytes;
unsigned int checksum = 0;

// recalculate checksum

for (unsigned int i=0; i<(262144 & 0xFFF8000); i++)
    checksum += ROMData[i];
checksum -= ROMData[0x14E] + ROMData[0x14F];
ROMData[0x14E] = (unsigned char)((checksum >> 8) & 0xFF);
ROMData[0x14F] = (unsigned char)(checksum & 0xFF);

// create file, open for writing

filehandle = CreateFile(filename,
                        GENERIC_WRITE,
                        NULL,
                        NULL,
                        CREATE_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL,
                        NULL);

// write ROM data to file

WriteFile(filehandle,
        ROMData,
        262144,
        &numbytes,
        NULL);
CloseHandle(filehandle);
};
