#ifndef WSCRIPT_WSCRIPTFUNC_H
#define WSCRIPT_WSCRIPTFUNC_H

// wscript/wscriptfunc.cpp: its functions and data outside a class.

struct tInstanceRecord;
struct tMakeDeadData;

extern "C" bool isGameMode(unsigned int i);
extern "C" bool isGamePath(unsigned int i);
extern "C" int checkActiveNode(void* node, int type, void* buf);
extern "C" void makeDead(tInstanceRecord* self, const tMakeDeadData* data);
extern "C" void setGamePath();

#endif // WSCRIPT_WSCRIPTFUNC_H
