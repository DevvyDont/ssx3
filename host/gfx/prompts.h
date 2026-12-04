// Host platform layer: plat/gfx, the button prompts (round K1; notes/port/INPUT.md "Button prompts"). Never compiled
// by the PS2 build.
//
// Every PS2 button picture the game shows is a sub-rectangle of one texture page, "helpbutton_ps2" (256 x 256), which
// DATA/UI/FE_1, OV_1, SU_1 and GL_1.SSH each carry with the same 16 elements in their .LUI texture tables: the four
// face buttons, Select, Start, the sticks, the d-pad, L1 / R1 / L2 / R2 and the DualShock picture of Controller
// Settings. The fonts have no button glyphs: texts leave a gap for an icon widget, and the HUD writes "@name"
// pictures (cOVStateHUD1P's gTextPictDB). Every user draws through RenderTriStrip with that page bound
// (cTextureElement::render, c2DRender::drawRect, drawTextPictLine), so the swap is one choke point there:
// cPCGraphicsMan::promptStrip redraws a strip whose UVs are one of the elements with the family's icon from
// pc/assets/prompts (tools/port/prompt_atlas.py), fitted into the element's box. The page texture is not sampled, so
// the icons win over a texture pack's replacement of it; family ps2 (and classic) draws the game's own. Round P2:
// the elements' rects end on their last texel's centre, so the GS never shows the pictures' last column and row;
// outside classic, ps2 draws them whole, and the icons fill the picture's extent with the GS's half-pixel offset.
#ifndef HOST_GFX_PROMPTS_H
#define HOST_GFX_PROMPTS_H

/** The prompt families (the setting button_prompts; PcPromptFamily). */
enum eGfxPromptFamily {
    kGfxPromptPS2 = 0,              ///< the game's own pictures
    kGfxPromptXbox,
    kGfxPromptPS4,
    kGfxPromptPS5,
    kGfxPromptSwitch,
    kGfxPromptKeyboard,
    kGfxPromptFamilies
};

/** Texture @p id was made (or remade) from SHAPE record @p shape: notes whether it is the button page. */
void GfxPromptNoteTexture(int id, const void* shape);

/** Texture @p id was removed. */
void GfxPromptForgetTexture(int id);

/** 1 when texture @p id is a button page (the game's helpbutton_ps2). */
int GfxPromptIsPage(int id);

#ifdef __cplusplus
extern "C" {
#endif
/**
 * pc/prompts.cpp: the family the prompts show for @p player (-1: whoever used a device last) and in @p device the
 * plat/input device whose face labels they follow (ePlatDevice). @return an eGfxPromptFamily
 */
int PcPromptFamily(int player, int* device);
/** pc/prompts.cpp: 1 when family ps2 draws the game's pictures whole (their last texel column and row); 0: classic. */
int PcPromptWholePictures(void);
#ifdef __cplusplus
}
#endif

#endif /* HOST_GFX_PROMPTS_H */
