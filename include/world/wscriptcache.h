#ifndef WORLD_WSCRIPTCACHE_H
#define WORLD_WSCRIPTCACHE_H

// world/wscriptcache.cpp: its functions and data outside a class.

extern int kNullNameField_world;
extern int kNullNameField_world_word1;

extern "C" void flushWorldLightCache();
extern "C" void func_003AD290(int init, int prio);
extern "C" void* getGame();
extern "C" void* getOcclusionMan();
float getHaloRadius(int type) __asm__("getHaloRadius__FPv");

#endif // WORLD_WSCRIPTCACHE_H
