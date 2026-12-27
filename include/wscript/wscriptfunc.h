#ifndef WSCRIPT_WSCRIPTFUNC_H
#define WSCRIPT_WSCRIPTFUNC_H

// wscript/wscriptfunc.cpp: its functions and data outside a class.

struct tInstanceRecord;
struct tMakeDeadData;

// The race setup's value (be/beintnewrace.h) for each of the scripts' game paths, modes and events.
extern const int isGamePath_map[4];
extern const int isGameMode_map[8];
extern const int isGameEvent_map[15];

extern "C" bool isGameEvent(unsigned int i);
extern "C" bool isGameMode(unsigned int i);
extern "C" bool isGamePath(unsigned int i);
extern "C" int checkActiveNode(void* node, int type, void* buf);
extern "C" void makeDead(tInstanceRecord* inst, const tMakeDeadData* data);
extern "C" void setGamePath(int path);

#endif // WSCRIPT_WSCRIPTFUNC_H
