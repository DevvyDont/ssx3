#ifndef FE_BXLOADINDICATOR_H
#define FE_BXLOADINDICATOR_H

// cBXLoadIndicator: the in-game loading indicator (cGame::LoadIndicator, main/game.h): its text, the active indicator
// bits, the animation frame and the font it draws with. Methods in fe/bxloadindicator.
//
// Size 0x10 (On Tour's; retail's methods reach mpFont at size - 4). Member names, order and offsets are EA's, from SSX
// On Tour's PSP DWARF ([O]), and every retail access through `this` falls on a member start
// (tools/gen/self_offsets.py).

#include "layout.h"

struct cFont;

struct cBXLoadIndicator {
    // What the game waits for: Show's and Hide's bits. [O]
    enum eLoadIndicator {
        keLoadIndicator_Section = 0, keLoadIndicator_NIS = 1, keLoadIndicator_Event = 2, keLoadIndicator_NextHeat = 3,
        keLoadIndicator_FinishLine = 4
    };

    unsigned short* mpLoadText;     // 0x000 [O]
    unsigned int mLoadIndicators;   // 0x004 [O]
    float mAnimFrame;               // 0x008 [O]
    cFont* mpFont;                  // 0x00C [O]

    void Init();
    void Update();
    void Render();
    void Show(int bit);
    void Hide(int bit);
    void DeInit();

    cBXLoadIndicator();
};

CHECK_OFFSET(cBXLoadIndicator, mpLoadText, 0x000);
CHECK_OFFSET(cBXLoadIndicator, mLoadIndicators, 0x004);
CHECK_OFFSET(cBXLoadIndicator, mAnimFrame, 0x008);
CHECK_OFFSET(cBXLoadIndicator, mpFont, 0x00C);
CHECK_SIZE(cBXLoadIndicator, 0x10);

#endif
