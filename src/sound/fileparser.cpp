#include "vtable.h"
#include "common.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/fileparser.h"
#include "sound/ssxaudio.h"
#include "be/beintoption.h"
#include "be/beintnewrace.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int FileParser_IsEOF(FileParser* self);
extern "C" bool FileParser_AssignString(FileParser* self, const char* name, char* out);
extern "C" bool FileParser_AssignFloat(FileParser* self, const char* name, float* out);
#endif

//100%
INCLUDE_ASM("sound/fileparser", __10FileParserPCci);
#ifdef SKIP_ASM
extern "C" int FILE_loadat(const char* name, void* buf, int size);
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.


/**
 * Loads a whole file into memory for parsing, with a terminating 0 after it.
 *
 * Takes the size (BXFILE_size); when nonzero, allocates size + 1 bytes tagged with the file name, loads the file
 * there (FILE_loadat) and points mPtr at its start. An empty or missing file leaves mBasePtr and mPtr 0.
 *
 * @param name  the file (On Tour Filename)
 * @param flags  the allocation flags (On Tour int MemType)
 */
FileParser::FileParser(const char* name, int flags)
{
    mBasePtr = 0;
    mPtr = 0;
    mFileSize = BXFILE_size(name);
    if (mFileSize != 0) {
        mBasePtr = (char*)operator_new(mFileSize + 1, name, flags, 0);
        FILE_loadat(name, mBasePtr, mFileSize + 1);
        mPtr = mBasePtr;
        mBasePtr[mFileSize] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/fileparser", _$_10FileParser);
#ifdef SKIP_ASM
/**
 * Destroys a file parser: frees the loaded file (mBasePtr), then the object when bit 0 of g++'s delete flag is set.
 */
FileParser::~FileParser()
{
    void* basePtr = mBasePtr;
    if (basePtr != 0) {
        cMemMan_free(basePtr);
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it
 * (cSpeechInstance::ReadConfig, the cMusicSys constructor and cSSXAudio's .inf readers).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void FileParser__FileParser(FileParser* self, int flags) __asm__("_$_10FileParser");
extern "C" void FileParser__FileParser(FileParser* self, int flags)
{
    self->FileParser::~FileParser();
    if (flags & 1) {
        FileParser::operator delete(self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("sound/fileparser", FileParser_GetChar__FPv);
#ifdef SKIP_ASM
/**
 * Returns the character at mPtr and advances mPtr (On Tour GetChar).
 *
 * @return the character read
 */
signed char FileParser::GetChar()
{
    return *mPtr++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_SkipSpace);
#ifdef SKIP_ASM
extern "C" bool FileParser_SkipComment(FileParser* self);

/**
 * Skips whitespace and comments (On Tour SkipSpace).
 *
 * Stops at the first other character; '#' and ';' comments are skipped to the end of the line (SkipComment).
 *
 * @return 1 when the data ends or the next character is '[' (a section header), else 0
 */
int FileParser::SkipSpace()
{
    while (*(signed char*)mPtr != 0) {
        if (SkipComment() == true) return 1;
        signed char curChar = *(signed char*)mPtr;
        if (curChar != ' ' && curChar != '\t' && curChar != '\n' && curChar != '\r') {
            int atSection = 0;
            if (curChar == '[') atSection = 1;
            return atSection;
        }
        GetChar();
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/fileparser", FileParser_SkipComment);
#ifdef SKIP_ASM
extern "C" bool FileParser_FindEOL(FileParser* self);

/**
 * Skips a '#' or ';' comment up to (not past) the end of its line (FindEOL).
 *
 * @return true at the end of the data, else false
 */
bool FileParser::SkipComment()
{
    signed char curChar = *(signed char*)mPtr;
    if (curChar != 0) {
        if (curChar == '#' || curChar == ';') {
            int atEnd = FindEOL();
            if (atEnd != 0) {
                return true;
            }
        }
        return false;
    }
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_SkipSectionNames);
#ifdef SKIP_ASM
extern "C" char* FileParser_FindNextSection(FileParser*);

/**
 * Skips any section headers ("[...]") at the parse position along with the whitespace around them, then calls IsEOF.
 *
 * Declared void, but On Tour's SkipSectionNames returns int: the IsEOF result is left in $v0.
 */
void FileParser::SkipSectionNames()
{
    this->SkipSpace();
    while (*(signed char*)mPtr == '[') {
        FindNextSection();
        this->SkipSpace();
    }
    IsEOF();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_FindEOL);
#ifdef SKIP_ASM
/**
 * Advances mPtr to the next '\r' or '\n' without consuming it.
 *
 * @return false at the end of a line, true at the end of the data
 */
bool FileParser::FindEOL()
{
    while (*(signed char*)mPtr != 0) {
        signed char curChar = *(signed char*)mPtr;
        if (curChar == '\r') {
            return false;
        }
        if (curChar == '\n') {
            return false;
        }
        this->GetChar();
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/fileparser", FileParser_FindNextSection);
#ifdef SKIP_ASM
extern "C" int FileParser_ExpectToken(FileParser* self, const char* s);

/**
 * Advances to the next section header "[name]" and returns its name (On Tour FindNextSection).
 *
 * Skips comments, reads characters until a '[', copies the name into mTempStr up to ']' and consumes the ']'
 * (ExpectToken). The copy has no length limit for the 2048-byte mTempStr and does not stop at the end of the data, so
 * a '[' without ']' runs past the buffer.
 *
 * @return mTempStr holding the name, or 0 when no further section exists
 */
char* FileParser::FindNextSection()
{
    while (*(signed char*)mPtr != 0) {
        SkipComment();
        if (this->GetChar() == '[') {
            int n = 0;
            if (*(signed char*)mPtr != ']') {
                do {
                    char* dst = (char*)&mTempStr;
                    dst[n] = this->GetChar();
                    n++;
                } while (*(signed char*)mPtr != ']');
            }
            if (ExpectToken("]") == 0) {
                char* buf = (char*)&mTempStr;
                buf[n] = 0;
                return buf;
            }
            break;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/fileparser", FileParser_FindSection);
#ifdef SKIP_ASM
/**
 * Advances to the section whose name equals @p name, ignoring case (strcasecmp).
 *
 * @param name  the section name (On Tour Section)
 * @return true when found, false at the end of the data
 */
bool FileParser::FindSection(const char* name)
{
    char* curName;
    while (*(signed char*)mPtr != 0 && (curName = FindNextSection()) != 0) {
        if (strcasecmp(curName, name) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/fileparser", FileParser_FindPartialSection);
#ifdef SKIP_ASM
extern "C" char* strstr(const char* s, const char* sub);

/**
 * Advances to the first section whose name and @p name match as prefixes either way (one starts with the other, via
 * strstr).
 *
 * @param name  the section name to match (On Tour Section)
 * @return true when found, false at the end of the data
 */
bool FileParser::FindPartialSection(char* name)
{
    char* tok;
    while (*mPtr != 0 && (tok = FindNextSection()) != 0) {
        if (strstr(name, tok) == name || strstr(tok, name) == tok) {
            return true;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_GetString);
#ifdef SKIP_ASM
/**
 * Reads a quoted string: skips whitespace, consumes the opening '"', copies characters into mTempStr up to the
 * closing '"' and consumes it. Neither ExpectToken result is checked, and the copy has no length or end-of-data
 * limit.
 *
 * @return mTempStr holding the string
 */
char* FileParser::GetString()
{
    int n = 0;
    SkipSpace();
    ExpectToken("\"");
    if (*(signed char*)mPtr != '"') {
        char* dst = (char*)&mTempStr;
        do {
            dst[n] = this->GetChar();
            n++;
        } while (*(signed char*)mPtr != '"');
    }
    ExpectToken("\"");
    char* buf = (char*)&mTempStr;
    buf[n] = 0;
    return buf;
}
#endif

//100%
INCLUDE_ASM("sound/fileparser", FileParser_GetName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Reads a bare token: skips whitespace and comments, then copies characters into mTempStr up to whitespace or the end
 * of the data.
 *
 * @return mTempStr holding the token
 */
char* FileParser::GetName()
{
    int n = 0;
    SkipSpace();
    while (*(signed char*)mPtr != 0 && *(signed char*)mPtr != ' ' &&
           *(signed char*)mPtr != '\t' && *(signed char*)mPtr != '\n' &&
           *(signed char*)mPtr != '\r') {
        char* dst = mTempStr;
        dst[n] = GetChar();
        n++;
    }
    char* buf = mTempStr;
    buf[n] = 0;
    return buf;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_GetFloat);
#ifdef SKIP_ASM
extern "C" int sscanf(const char* s, const char* fmt, ...);

/**
 * Reads a token (GetName) and converts it with sscanf("%f"). The value is left uninitialised when the conversion
 * fails.
 *
 * @return the number read
 */
float FileParser::GetFloat()
{
    float value;
    SkipSpace();
    GetName();
    sscanf((char*)&mTempStr, "%f", &value);
    return value;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_GetInt);
#ifdef SKIP_ASM
/**
 * Reads a token (GetName) and converts it with sscanf("%d"). The value is left uninitialised when the conversion
 * fails.
 *
 * @return the number read
 */
int FileParser::GetInt()
{
    int value;
    SkipSpace();
    GetName();
    sscanf((char*)&mTempStr, "%d", &value);
    return value;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_ExpectToken);
#ifdef SKIP_ASM
/**
 * Skips whitespace and comments, then consumes characters while they match @p name.
 *
 * @param name  the expected token (On Tour Token)
 * @return 0 when the whole token matched; 1 on a mismatch; the next expected character when the data ended first
 */
int FileParser::ExpectToken(const char* name)
{
    int i = 0;
    this->SkipSpace();
    while (*mPtr != 0 && name[i] != 0) {
        if (this->GetChar() != name[i]) {
            return 1;
        }
        i++;
    }
    return name[i];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_IsEOF);
#ifdef SKIP_ASM
/**
 * Tells whether the current section is finished: true at the end of the file (mPtr - mBasePtr >= mFileSize) or when,
 * after whitespace and comments, the data ends or a new section ('[') starts.
 *
 * @return 1 when finished, else 0
 */
int FileParser::IsEOF()
{
    if (mPtr - mBasePtr >= mFileSize) {
        return 1;
    }
    this->SkipSpace();
    signed char nextChar = *(signed char*)mPtr;
    int finished = 0;
    if (nextChar == 0 || nextChar == '[') {
        finished = 1;
    }
    return finished;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_AssignString);
#ifdef SKIP_ASM
/**
 * Reads "= \"value\"" into @p out when the key last read (mTempStr) equals @p name, ignoring case.
 *
 * @param name  the key to accept (On Tour ID)
 * @param out  receives the string (On Tour Dest); unbounded strcpy
 * @return true when assigned, false when the key differs or no '=' follows
 */
bool FileParser::AssignString(const char* name, char* out)
{
    if (strcasecmp((char*)&mTempStr, name) != 0) {
        return false;
    }
    if (ExpectToken("=") != 0) {
        return false;
    }
    char* str = GetString();
    if (str == 0) {
        return false;
    }
    strcpy(out, str);
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_AssignFloat);
#ifdef SKIP_ASM
/**
 * Reads "= value" as a float into @p out when the key last read (mTempStr) equals @p name, ignoring case.
 *
 * @param name  the key to accept (On Tour ID)
 * @param out  receives the value (On Tour Dest)
 * @return true when assigned, false when the key differs or no '=' follows
 */
bool FileParser::AssignFloat(const char* name, float* out)
{
    if (strcasecmp((char*)&mTempStr, name) != 0) {
        return false;
    }
    if (ExpectToken("=") != 0) {
        return false;
    }
    *out = GetFloat();
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/fileparser", FileParser_AssignInt);
#ifdef SKIP_ASM
/**
 * Reads "= value" as an int into @p out when the key last read (mTempStr) equals @p name, ignoring case.
 *
 * @param name  the key to accept (On Tour ID)
 * @param out  receives the value (On Tour Dest)
 * @return true when assigned, false when the key differs or no '=' follows
 */
bool FileParser::AssignInt(const char* name, int* out)
{
    if (strcasecmp((char*)&mTempStr, name) != 0) {
        return false;
    }
    if (ExpectToken("=") != 0) {
        return false;
    }
    *out = GetInt();
    return true;
}
#endif
