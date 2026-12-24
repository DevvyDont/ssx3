#ifndef VISUALFX_FXLOADER_H
#define VISUALFX_FXLOADER_H

// cFXLoader: loads the effects' textures into the graphics manager's effect texture map for as long as it lives. The
// front end needs the particles' only. No members ([R] both owners allocate one byte).
struct cFXLoader {
    cFXLoader(bool particlesOnly) __asm__("cFXLoader_cFXLoader");
};

// Its destructor: retail's symbol is not the one g++ gives a real one. Flags: g++'s, 3 deletes.
extern "C" void cFXLoader__cFXLoader(cFXLoader* self, int flags);

#endif // VISUALFX_FXLOADER_H
