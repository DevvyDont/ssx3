#ifndef MAIN_GAMEVIEWMAN_H
#define MAIN_GAMEVIEWMAN_H

// cGameViewMan: a camera for each human player and the views on the picture: one, or two side by side while two players
// ride. docs/classes/gameviewman.md has the evidence.

#include "layout.h"
#include "render/2drender.h"   // tRect (On Tour tRect: X, Y, W, H)
#include "bx/memory.h"

struct cCamera;   // camera/camera.h (0x4B0 bytes)


struct cGameViewMan {
    unsigned int m_uiNumPlayers;               // 0x000  the cameras there are
    cCamera* PlayerCamera[2];                  // 0x004
    int m_GFState;                             // 0x00C  the eGFState the views were last arranged for
    unsigned int m_uiNumView;                  // 0x010
    // m_uiNumView's values, and the views' indices: a player's own (names ours).
    enum { kOneView = 1, kTwoViews = 2 };
    enum { kPlayer1View = 0, kPlayer2View = 1 };
    unsigned int m_uiCurrentView;              // 0x014  the one being drawn
    tRect m_ViewRect[2];                       // 0x018

    cGameViewMan(unsigned int uiNumPlayers) __asm__("cGameViewMan_cGameViewMan");
    ~cGameViewMan();
    static void operator delete(void* p) { operator_delete((int*)p); }

    void setCurrentViewNum(unsigned int id) { m_uiCurrentView = id; }
    unsigned int getNumView() const { return m_uiNumView; }
    int getCurrentViewNum() const { return m_uiCurrentView; }
    cCamera* getCurrentView() const { return PlayerCamera[m_uiCurrentView]; }
    cCamera* getView(unsigned int id) const { return PlayerCamera[id]; }
    const tRect& getViewRect(unsigned int id) const { return m_ViewRect[id]; }

    void updateViewState() __asm__("cGameViewMan_updateViewState");
    void snapAll() __asm__("cGameViewMan_snapAll");
    void updateAll() __asm__("cGameViewMan_updateAll");
    void updateStreamFocus() __asm__("cGameViewMan_updateStreamFocus");
    bool isStreamReady() __asm__("cGameViewMan_isStreamReady");
};
CHECK_OFFSET(cGameViewMan, m_uiNumPlayers, 0x0);
CHECK_OFFSET(cGameViewMan, PlayerCamera, 0x4);
CHECK_OFFSET(cGameViewMan, m_GFState, 0xC);
CHECK_OFFSET(cGameViewMan, m_uiNumView, 0x10);
CHECK_OFFSET(cGameViewMan, m_uiCurrentView, 0x14);
CHECK_OFFSET(cGameViewMan, m_ViewRect, 0x18);
CHECK_SIZE(cGameViewMan, 0x38);

#endif /* MAIN_GAMEVIEWMAN_H */
