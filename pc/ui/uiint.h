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

/** uiassets.cpp: base64 text @p s as bytes into @p out (room for 3 / 4 of its length). @return the count */
unsigned int PcUiUnbase64(const char* s, unsigned char* out);
/** uiassets.cpp: 1 once the atlas is there (PcUiAssetsLoad). */
int PcUiAtlasReady(void);
/** uirewards.cpp (round ACART): the achievements' art into the atlas @p rgba (the atlas's own build). */
void PcUiRewardsBuild(unsigned char* rgba);
/** uirewards.cpp: PcUiArt's work for that art's sprites. */
int PcUiRewardSprite(const char* id, float size, float uv[4]);
/** uirewards.cpp: a reward frame's id as the art has it, its colours in @p fill, @p line (may be 0); 0: not one. */
const char* PcUiRewardFrame(const char* frame, unsigned int* fill, unsigned int* line);
/** uiartpage.cpp (round ACART; a development build's): SSX3_UI_ART_PAGE=N draws page N of our art over this frame's list. */
void PcUiArtPage(void);
/** ui.cpp: empties this frame's list (PcUiArtPage's). */
void PcUiListClear(void);

#endif /* PC_UI_UIINT_H */
