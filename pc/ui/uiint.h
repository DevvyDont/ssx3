// pc/ui/uiint.h: pc/ui's own parts shared between its files (round H8; pc/ui/ui.h). Host build only.
#ifndef PC_UI_UIINT_H
#define PC_UI_UIINT_H

struct sGfxUiQuad;
struct sGfxUiText;

/** A new quad of shape @p shape (uipass.h eGfxUiShape) at the end of this frame's list, zeroed; 0 when it is full. */
sGfxUiQuad* PcUiQuadNew(int shape);
/** The last quad of this frame's list, or 0 (a text run joins the one before it: uitext.cpp). */
sGfxUiQuad* PcUiQuadLast(void);

/** uitext.cpp: a frame starts (its text is emptied). */
void PcUiTextBegin(void);
/** uitext.cpp: the frame's text for GfxUiSubmit, its alpha times @p opacity (PcUiSetOpacity). */
const sGfxUiText* PcUiTextEnd(float opacity);
/** Round LS: the text vertices drawn so far this frame (PcUiMark). */
int PcUiTextVertices(void);
/** Round LS: the text vertices from @p first on at @p alpha of their opacity (PcUiFadeSince). */
void PcUiTextFadeFrom(int first, float alpha);

#endif /* PC_UI_UIINT_H */
