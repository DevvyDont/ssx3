#include "common.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/avsubtitle.h"
#include "ealib/ps2sonycodec.h"
#include "bx/bxstring.h"
#include "ealib/filesys.h"
#include "ealib/mpeg2.h"
#include "libc.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif

// The movies' subtitles, read from a spreadsheet's text.
// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", AV_SUBTITLE_ARRAY__22RCMP_AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
// Constructs an empty subtitle array (no entries, count 0).
void * RCMP_AV_SUBTITLE_ARRAY::AV_SUBTITLE_ARRAY()
{
    mSubTitle = 0;
    mNumberOfSubtitle = 0;
    return ((void*)this);
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", RCMP_AV_SUBTITLE_ARRAY__AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
inline void RCMP_AV_SUBTITLE::operator delete[](void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }

// Destroys a subtitle array: deletes its entries and clears the count.
extern "C" void RCMP_AV_SUBTITLE_ARRAY__AV_SUBTITLE_ARRAY(RCMP_AV_SUBTITLE_ARRAY* self, int flags)
{
    if (self->mSubTitle) {
        delete[] self->mSubTitle;
        self->mSubTitle = 0;
    }
    self->mNumberOfSubtitle = 0;
    if (flags & 1) RCMP_rcmp_sys.FreeMemFunc(self);
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", Init__22RCMP_AV_SUBTITLE_ARRAYUiiiii);
#ifdef SKIP_ASM
extern "C" void RCMP_AV_SUBTITLE_SetPosX(int* entry, int value);

// g++ 2.95's array-new block for the subtitles: the element count in a 0x10-byte header, then the elements (the
// operator delete[] of RCMP_AV_SUBTITLE reads the count back).
struct RCMP_AV_SUBTITLE_NEWBLOCK {
    unsigned int count;                 // 0x00
    int pad04[3];
    RCMP_AV_SUBTITLE elements[1];       // 0x10
};

// Fills a subtitle array with a number of default subtitles at one position and size.
void RCMP_AV_SUBTITLE_ARRAY::Init(unsigned int count, int posX, int posY, int width, int height)
{
    RCMP_AV_SUBTITLE_NEWBLOCK* raw;
    RCMP_AV_SUBTITLE* arr;
    RCMP_AV_SUBTITLE* subtitle;
    int i;
    unsigned int k;

    i = count - 1;
    raw = (RCMP_AV_SUBTITLE_NEWBLOCK*)RCMP_rcmp_sys.AllocMemFunc("", count * sizeof(RCMP_AV_SUBTITLE) + 0x10,
                                                                 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    arr = raw->elements;
    raw->count = count;
    subtitle = arr;
    if (count != 0) {
        do {
            i--;
            subtitle->AV_SUBTITLE();
            subtitle++;
        } while (i != -1);
    }
    mSubTitle = arr;
    mNumberOfSubtitle = count;
    if (count != 0) {
        arr->SetFrameNumber(0);
    }
    for (k = 0; k < mNumberOfSubtitle; k++) {
        RCMP_AV_SUBTITLE_SetPosX((int*)&mSubTitle[k], posX);
        mSubTitle[k].SetPosY(posY);
        mSubTitle[k].SetWidth(width);
        mSubTitle[k].SetHeight(height);
        mSubTitle[k].SetStrID(k);
    }
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", GetSubtitle__22RCMP_AV_SUBTITLE_ARRAYUi);
#ifdef SKIP_ASM
// Returns a subtitle array's entry by index. EA's slip: the bound test is count < index, so index == count returns
// the address one past the last entry.
RCMP_AV_SUBTITLE* RCMP_AV_SUBTITLE_ARRAY::GetSubtitle(unsigned int i)
{
    if (mNumberOfSubtitle < i) {
        return 0;
    }
    return &mSubTitle[i];
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", FindSubtitle__22RCMP_AV_SUBTITLE_ARRAYUi);
#ifdef SKIP_ASM
// Finds the subtitle shown at a frame: the last entry whose frame number is below it.
RCMP_AV_SUBTITLE* RCMP_AV_SUBTITLE_ARRAY::FindSubtitle(unsigned int key)
{
    if (mNumberOfSubtitle == 0) {
        return 0;
    }
    int hi = mNumberOfSubtitle;
    RCMP_AV_SUBTITLE* arr = mSubTitle;
    int lo = -1;
    while (hi - lo >= 2) {
        int mid = (hi + lo) / 2;
        if (key <= arr[mid].mFrameNumber) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    int i = hi - 1;
    if (i < 0) i = 0;
    i = (i < (int)mNumberOfSubtitle - 1) ? i : (int)mNumberOfSubtitle - 1;
    return &arr[i];
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", GetNumberOfSubtitle__22RCMP_AV_SUBTITLE_ARRAY);
#ifdef SKIP_ASM
// Returns a subtitle array's entry count.
int RCMP_AV_SUBTITLE_ARRAY::GetNumberOfSubtitle()
{
    return ((int)mNumberOfSubtitle);
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SkipWhiteSpace);
#ifdef SKIP_ASM
// Skips leading whitespace in a text span.
extern "C" void SkipWhiteSpace(char** pp, unsigned int* plen)
{
    unsigned int i;
    char* String = *pp;
    for (i = 0; i < *plen && ((_ctype_ + 1)[String[i]] & 8) != 0; i++) {
    }
    *pp = String + i;
    *plen -= i;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", MyStrCmpi);
#ifdef SKIP_ASM
static inline int toLower(int c) { if ((_ctype_ + 1)[c] & 1) return c + 0x20; return c; }
// Compares two strings ignoring case.
extern "C" int MyStrCmpi(const char* lhs, const char* rhs)
{
    int i;
    int diff;
    diff = 0;
    i = 0;
    while (lhs[i] != 0 && rhs[i] != 0) {
        diff += toLower(lhs[i]) - toLower(rhs[i]);
        if (diff != 0) {
            return diff;
        }
        i++;
    }
    return lhs[i] - rhs[i];
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/avsubtitle", FindJust);
#ifdef SKIP_ASM
// The keyword table and its values, copied into locals by value (as an initialised local array would be).
struct sJustifyNames { const char* e[5]; };
struct sJustifyValues { unsigned int e[5]; };
extern const sJustifyNames RCMP_justifyNames;
extern const sJustifyValues RCMP_justifyValues;

// Parses a justification keyword (RIGHT, TOP, CENTER, LEFT, BOTTOM) into its value.
extern "C" unsigned int FindJust(char* text, unsigned int len)
{
    unsigned int i;
    char ch = '\t';
    unsigned int justify;
    unsigned int j;

    for (i = 0; i < len; i++) {
        char curChar = text[i];
        if (curChar == '\t' || curChar == '\r') {
            text[i] = 0;
            ch = curChar;
            break;
        }
    }
    sJustifyNames names = RCMP_justifyNames;
    sJustifyValues vals = RCMP_justifyValues;
    justify = 0xFFFFFFFF;
    for (j = 0; j < 5; j++) {
        if (MyStrCmpi(names.e[j], text) == 0) {
            justify = vals.e[j];
            break;
        }
    }
    if (i != len) {
        text[i] = ch;
    }
    return justify;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", ReadNumber);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" long strtol(unsigned char *s, unsigned char **end, int base);

// Parses a decimal integer from a text span and advances past it.
extern "C" bool ReadNumber(unsigned char **pp, unsigned int *plen, int *out) {
    unsigned int i;
    int ch = 9;
    unsigned char *end;
    long value;

    for (i = 0; i < *plen; i++) {
        unsigned char curChar = (*pp)[i];
        if ((unsigned int)(curChar - 9) < 2U) {
            ch = (signed char)curChar;
            (*pp)[i] = 0;
            break;
        }
    }
    value = strtol(*pp, &end, 10);
    *plen = *plen - (end - *pp);
    if (i != *plen) {
        (*pp)[i] = (unsigned char)ch;
    }
    if (end == *pp) {
        return false;
    }
    *out = (int)value;
    return true;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/avsubtitle", FindFirstCommand);
#ifdef SKIP_ASM
// Finds the first of several keywords in a text span and moves past it.
extern "C" void FindFirstCommand(char** ps, unsigned int* plen, char** words, unsigned int* lens, unsigned int nwords,
                                 unsigned int* outIdx)
{
    char* text = *ps;
    if (text == 0) {
        *ps = 0;
        *plen = 0;
        *outIdx = 0xFFFFFFFF;
        return;
    }
    SkipWhiteSpace(&text, plen);
    for (unsigned int i = 0; i < *plen; i++) {
        for (unsigned int k = 0; k < nwords; k++) {
            unsigned int j;
            for (j = 0; j < lens[k] && i + j < *plen && words[k][j] == text[i + j]; j++) {
            }
            if (j == lens[k]) {
                unsigned int consumed = i + j;
                *ps = text + consumed;
                *plen -= consumed;
                *outIdx = k;
                return;
            }
        }
    }
    *ps = 0;
    *plen = 0;
    *outIdx = 0xFFFFFFFF;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", RCMP_AV_SUBTITLE_ARRAY_parseFile);
#ifdef SKIP_ASM
extern "C" unsigned int strlen(const char* s);

// The 13 column names of a subtitle file (RCMP_subtitleColumns), in the order of the switch below.
struct sSubtitleColumns {
    char* e[13];
};
extern const sSubtitleColumns RCMP_subtitleColumns;

// The row before r, whose values stand in for a column without a value (the first row stands in for itself).
static inline int PrevRow(int r)
{
    return (r - 1 >= 0) ? r - 1 : 0;
}

// FAKEMATCH: the last loop stands in a `do { } while (0)`; plain form 99.04%. It behaves like the plain form.
// Fills a subtitle array from a tab-separated text (a spreadsheet's export).
extern "C" void RCMP_AV_SUBTITLE_ARRAY_parseFile(RCMP_AV_SUBTITLE_ARRAY* self, char* File, unsigned int DataSize)
{
    unsigned int i;
    int FirstRow = -1;
    int MaxRows = 0;
    const char Tab = '\t';
    const char LineFeed = '\n';
    int FrameColumn = -1;
    int StringIDColumn = -1;
    int WidthColumn = -1;
    int HeightColumn = -1;
    int JustifyColumnX = -1;
    int JustifyColumnY = -1;
    int ShapeColumn = -1;
    int XColumn = -1;
    int YColumn = -1;
    int AColumn = -1;
    int RColumn = -1;
    int GColumn = -1;
    int BColumn = -1;
    unsigned int FoundCommandID;
    sSubtitleColumns Commands = RCMP_subtitleColumns;
    unsigned int CommandsStrLen[13];
    bool FirstCol;
    char backup;
    char* s;
    for (i = 0; i < 13; i++) {
        CommandsStrLen[i] = strlen(Commands.e[i]);
    }
    backup = 0;
    FirstCol = true;
    for (i = 0; i < DataSize; i++) {
        if (File[i] == Tab || FirstCol == true) {
            FirstCol = false;
            s = &File[i];
            if (FirstRow == -1) {
                unsigned int DataLeft = DataSize - i;
                char* CurFilePos = s;
                FindFirstCommand(&CurFilePos, &DataLeft, Commands.e, CommandsStrLen, 13, &FoundCommandID);
                if (FoundCommandID != 0xFFFFFFFF) {
                    FirstRow = MaxRows;
                }
            }
        }
        s = &File[i];
        if (*s == LineFeed) {
            MaxRows++;
            FirstCol = true;
        }
    }
    if (FirstRow == -1) {
        self->mSubTitle = 0;
        self->mNumberOfSubtitle = 0;
        return;
    }
    MaxRows = MaxRows - FirstRow - 1;
    {
        RCMP_AV_SUBTITLE_NEWBLOCK* raw = (RCMP_AV_SUBTITLE_NEWBLOCK*)RCMP_rcmp_sys.AllocMemFunc(
            "", MaxRows * sizeof(RCMP_AV_SUBTITLE) + 0x10, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
        int n = MaxRows - 1;
        RCMP_AV_SUBTITLE* arr = raw->elements;
        RCMP_AV_SUBTITLE* p = arr;
        raw->count = MaxRows;
        while (n != -1) {
            p->AV_SUBTITLE();
            p++;
            n--;
        }
        self->mSubTitle = arr;
    }
    self->mNumberOfSubtitle = MaxRows;
    int CurColumn = 0;
    int CurRow = 0;
    for (i = 0; i < DataSize; i++) {
        if (File[i] == LineFeed) {
            CurRow++;
        }
        if (FirstRow == CurRow) {
            break;
        }
    }
    FirstCol = true;
    for (; i < DataSize; i++) {
        if (File[i] == Tab || FirstCol == true) {
            unsigned int DataLeft = DataSize - i;
            char* CurFilePos = &File[i];
            FirstCol = false;
            FindFirstCommand(&CurFilePos, &DataLeft, Commands.e, CommandsStrLen, 13, &FoundCommandID);
            switch (FoundCommandID) {
            case 0: FrameColumn = CurColumn; break;
            case 1: StringIDColumn = CurColumn; break;
            case 2: XColumn = CurColumn; break;
            case 3: YColumn = CurColumn; break;
            case 4: WidthColumn = CurColumn; break;
            case 5: HeightColumn = CurColumn; break;
            case 6: JustifyColumnX = CurColumn; break;
            case 7: JustifyColumnY = CurColumn; break;
            case 8: ShapeColumn = CurColumn; break;
            case 9: AColumn = CurColumn; break;
            case 10: RColumn = CurColumn; break;
            case 11: GColumn = CurColumn; break;
            case 12: BColumn = CurColumn; break;
            }
            CurColumn++;
        }
        if (File[i] == LineFeed) {
            i++;
            FirstCol = true;
            break;
        }
    }
    CurColumn = 0;
    CurRow = 0;
    do {
        while (i < DataSize) {
            if (File[i] == Tab || FirstCol == true) {
                if (FirstCol == false) {
                    i++;
                }
                int j = 0;
                while (i + j < DataSize && !(File[i + j] == '\t' || File[i + j] == '\n')) {
                    j++;
                }
                if (i + j != DataSize) {
                    backup = File[i + j];
                    File[i + j] = 0;
                }
                FirstCol = false;
                if (CurColumn == FrameColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int frame = self->mSubTitle[PrevRow(CurRow)].GetFrameNumber();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &frame);
                    self->mSubTitle[CurRow].SetFrameNumber(frame);
                } else if (CurColumn == StringIDColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int id = self->mSubTitle[PrevRow(CurRow)].GetStrID();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &id);
                    self->mSubTitle[CurRow].SetStrID(id);
                } else if (CurColumn == WidthColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int Width = self->mSubTitle[PrevRow(CurRow)].GetWidth();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &Width);
                    self->mSubTitle[CurRow].SetWidth(Width);
                } else if (CurColumn == HeightColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int Height = self->mSubTitle[PrevRow(CurRow)].GetHeight();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &Height);
                    self->mSubTitle[CurRow].SetHeight(Height);
                } else if (CurColumn == JustifyColumnX) {
                    int Ret = (int)FindJust(&File[i], DataSize - i);
                    if (Ret != -1) {
                        self->mSubTitle[CurRow].SetJustifyX(Ret);
                    } else {
                        self->mSubTitle[CurRow].SetJustifyX(self->mSubTitle[PrevRow(CurRow)].GetJustifyX());
                    }
                } else if (CurColumn == JustifyColumnY) {
                    int Ret = (int)FindJust(&File[i], DataSize - i);
                    if (Ret != -1) {
                        self->mSubTitle[CurRow].SetJustifyY(Ret);
                    } else {
                        self->mSubTitle[CurRow].SetJustifyY(self->mSubTitle[PrevRow(CurRow)].GetJustifyY());
                    }
                } else if (CurColumn == ShapeColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int Index = self->mSubTitle[PrevRow(CurRow)].GetShapeIndex();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &Index);
                    self->mSubTitle[CurRow].SetShapeIndex(Index);
                } else if (CurColumn == XColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int x = self->mSubTitle[PrevRow(CurRow)].GetPosX();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &x);
                    RCMP_AV_SUBTITLE_SetPosX((int*)&self->mSubTitle[CurRow], x);
                } else if (CurColumn == YColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int y = self->mSubTitle[PrevRow(CurRow)].GetPosY();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &y);
                    self->mSubTitle[CurRow].SetPosY(y);
                } else if (CurColumn == AColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int a = self->mSubTitle[PrevRow(CurRow)].GetA();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &a);
                    self->mSubTitle[CurRow].SetA(a);
                } else if (CurColumn == RColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int r = self->mSubTitle[PrevRow(CurRow)].GetR();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &r);
                    self->mSubTitle[CurRow].SetR(r);
                } else if (CurColumn == GColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int g = self->mSubTitle[PrevRow(CurRow)].GetG();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &g);
                    self->mSubTitle[CurRow].SetG(g);
                } else if (CurColumn == BColumn) {
                    unsigned int DataLeft = DataSize - i;
                    char* CurFilePos = &File[i];
                    int b = self->mSubTitle[PrevRow(CurRow)].GetB();
                    ReadNumber((unsigned char**)&CurFilePos, &DataLeft, &b);
                    self->mSubTitle[CurRow].SetB(b);
                }
                CurColumn++;
                if (i + j != DataSize) {
                    File[i + j] = backup;
                }
            } else {
                if (File[i] == LineFeed) {
                    CurColumn = 0;
                    CurRow++;
                    self->mSubTitle[(unsigned int)CurRow < self->mNumberOfSubtitle - 1 ? CurRow
                                                                                       : self->mNumberOfSubtitle - 1] =
                        self->mSubTitle[CurRow - 1];
                    FirstCol = true;
                }
                i++;
            }
        }
    } while (0);
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", AV_SUBTITLE__16RCMP_AV_SUBTITLE);
#ifdef SKIP_ASM
// Constructs a subtitle entry with its defaults.
void * RCMP_AV_SUBTITLE::AV_SUBTITLE()
{
    mPosX = 0x20;
    mPosY = 350;
    mWidth = 600;
    mHeight = 50;
    mStrID = 0xFFFFFFFFu;
    mA = 0xFF;
    mR = 0xFF;
    mG = 0xFF;
    mJustifyX = 2;
    mFrameNumber = 0xFFFFFFFFu;
    mB = 0xFF;
    mJustifyY = 2;
    mShapeIndex = 0;
    mTexturePtr = 0;
    mStringPtr = 0;
    mWrapStringPtr = 0;
    return ((void*)this);
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", RCMP_AV_SUBTITLE_SetPosX);
#ifdef SKIP_ASM
// Sets a subtitle entry's x position.
extern "C" void RCMP_AV_SUBTITLE_SetPosX(int *entry, int value) {
    *entry = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetPosY__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's y position.
void RCMP_AV_SUBTITLE::SetPosY(int value)
{
    mPosY = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetWidth__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's width.
void RCMP_AV_SUBTITLE::SetWidth(int value)
{
    mWidth = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetHeight__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's height.
void RCMP_AV_SUBTITLE::SetHeight(int value)
{
    mHeight = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetStrID__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's string id.
void RCMP_AV_SUBTITLE::SetStrID(int index)
{
    mStrID = index;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetFrameNumber__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's first frame.
void RCMP_AV_SUBTITLE::SetFrameNumber(int value)
{
    mFrameNumber = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetJustifyX__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's horizontal justification.
void RCMP_AV_SUBTITLE::SetJustifyX(int value)
{
    mJustifyX = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetJustifyY__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's vertical justification.
void RCMP_AV_SUBTITLE::SetJustifyY(int value)
{
    mJustifyY = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetShapeIndex__16RCMP_AV_SUBTITLEi);
#ifdef SKIP_ASM
// Sets a subtitle entry's shape index.
void RCMP_AV_SUBTITLE::SetShapeIndex(int value)
{
    mShapeIndex = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetA__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
// Sets a subtitle entry's alpha byte.
void RCMP_AV_SUBTITLE::SetA(unsigned int value)
{
    mA = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetR__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
// Sets a subtitle entry's red byte.
void RCMP_AV_SUBTITLE::SetR(unsigned int value)
{
    mR = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetG__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
// Sets a subtitle entry's green byte.
void RCMP_AV_SUBTITLE::SetG(unsigned int value)
{
    mG = value;
}
#endif
//100%
INCLUDE_ASM("ealib/rcmp/avsubtitle", SetB__16RCMP_AV_SUBTITLEUi);
#ifdef SKIP_ASM
// Sets a subtitle entry's blue byte.
void RCMP_AV_SUBTITLE::SetB(unsigned int value)
{
    mB = value;
}
#endif
