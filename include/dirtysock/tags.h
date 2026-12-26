#ifndef DIRTYSOCK_TAGS_H
#define DIRTYSOCK_TAGS_H

// EA's library code around tags.

#ifdef __cplusplus
extern "C" {
#endif
extern int cDirtysock_tag_flagBitTable[];
extern signed char cDirtysock_tag_divider;
extern unsigned char cDirtysock_tag_hexHighTable[];
extern unsigned char cDirtysock_tag_hexLowTable[];

int cDirtysock_tag__TagFieldSetupTerm(char* record, int len, char* field);
int cDirtysock_tag_TagFieldDelete(unsigned char* record, char* name);
int cDirtysock_tag_TagFieldDupl(char* dst, int len, const char* src);
int cDirtysock_tag_TagFieldGetBinary(const char* data, void* buffer, int len);
int cDirtysock_tag_TagFieldGetDateTime(
        char* data, int* year, int* month, int* day, int* hour, int* min, int* sec, int offset);
int cDirtysock_tag_TagFieldGetFlags(const char* data, int defval);
int cDirtysock_tag_TagFieldGetFourCC(const char* data, int defval);
int cDirtysock_tag_TagFieldGetNumber(const char* data, int defval);
int cDirtysock_tag_TagFieldGetString(const char* pData, char* pBuffer, int iLength, const char* pDefval);
int cDirtysock_tag_TagFieldGetStructure(const char* data, void* buffer, int len, const char* tmpl);
int cDirtysock_tag_TagFieldMerge(char* record, int len, unsigned char* data);
int cDirtysock_tag_TagFieldSetAddress(char* record, int len, char* name, unsigned int addr);
int cDirtysock_tag_TagFieldSetBinary(char* record, int len, char* name, const void* value, int size);
int cDirtysock_tag_TagFieldSetCrypt(char* record, int len, char* name, const unsigned char* key,
                                    const unsigned char* data);
int cDirtysock_tag_TagFieldSetEpoch(char* record, int len, char* name, unsigned int epoch);
int cDirtysock_tag_TagFieldSetFlags(char* record, int len, char* name, int value);
int cDirtysock_tag_TagFieldSetFourCC(char* record, int len, char* name, int value);
int cDirtysock_tag_TagFieldSetNumber(char* record, int len, char* name, int value);
int cDirtysock_tag_TagFieldSetStructure(
        char* record, int len, char* name, const char* buffer, int size, const char* tmpl);
unsigned int cDirtysock_tag_TagFieldGetAddr(const char* data, unsigned int defval);
unsigned int cDirtysock_tag_TagFieldGetTime(char* data, unsigned int defval);
void* func_0041610C(void* dst, const void* src, unsigned int n);
#ifndef __cplusplus
char* cDirtysock_tag_TagFieldFind(const char* record, const char* name);
int cDirtysock_tag_TagFieldSetString(char* record, int len, const char* name, const char* value);
#endif
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_TAGS_H
