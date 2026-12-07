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

/**
 * Round K3 (the Controls page's binding rows; notes/port/INPUT.md "The Controls page"): whether family @p family has
 * an icon for one physical input. @p input is an SDL scancode for kGfxPromptKeyboard, else a gamepad input
 * (ePlatPadInput, plat/input.h; the face buttons by their label on @p device, an ePlatDevice). Family ps2 shows the
 * button page's picture of it, the others their atlas cell. @return 1 when it can be drawn (the PC renderer runs and
 * the picture or cell is there), 0 when the caller shows the input's name instead (a key with no cell of its own,
 * Guide, a paddle, the touchpad, the d-pad, a family whose atlas is missing)
 */
int GfxPromptHasInput(int family, int device, int input);

/**
 * Draws that icon (GfxPromptHasInput) in the box @p box (left, top, right, bottom in the current 2D view's units: the
 * UI's 640 x 480), fitted to its shape and centred, untinted at @p alpha (0..1), on draw layer @p layer (a UI thing's,
 * cUIThing::getDrawLayer). It goes through RenderTriStrip as a strip of the button page that the swap draws with this
 * family and input instead of its own choice: family ps2 the game's picture whole (round P2; no larger than the help
 * bar draws the face buttons), the others the atlas cell at the swap's level and half-pixel move. @return 1 when drawn
 */
int GfxPromptDrawInput(int family, int device, int input, const float box[4], float alpha, int layer);
/**
 * Round UX2 (pc/ui's prompt bar): family @p family's icon atlas (pc/assets/prompts/prompts_<family>.png, as the swap
 * draws it: cells of width / 4 for the pads, 16 a row for the keyboard) as RGBA8, @p width x @p height; the caller
 * deletes it (delete[]). @return 0 for family ps2 (the game's page) or when it cannot be read (the Linux host)
 */
unsigned char* GfxPromptLoadAtlas(int family, int* width, int* height);
/**
 * Round H7 (pc/ui's prompts draw what the swap draws): the keyboard atlas's cell (prompts_keyboard.png, 16 a row) for
 * pad value @p value (plat/input.h's 24): the cell of the first key bound to it, else the blank key's, as
 * cPCGraphicsMan::promptStrip picks it. @p blank (may be 0): 1 when that is the blank key (the caller may write the
 * key's name on it). @return the cell, or -1 when there is no key list (the Linux host)
 */
int GfxPromptKeyCell(int value, int* blank);

#ifdef __cplusplus
extern "C" {
#endif
/**
 * pc/prompts.cpp: the family the prompts show for @p player (-1: whoever used a device last) and in @p device the
 * plat/input device whose face labels they follow (ePlatDevice). @return an eGfxPromptFamily
 */
int PcPromptFamily(int player, int* device);
/** pc/prompts.cpp, round K3: the family the prompts show for input device @p device (ePlatDevice), as auto picks it. */
int PcPromptDeviceFamily(int device);
/** pc/prompts.cpp: 1 when family ps2 draws the game's pictures whole (their last texel column and row); 0: classic. */
int PcPromptWholePictures(void);
#ifdef __cplusplus
}
#endif

#endif /* HOST_GFX_PROMPTS_H */
