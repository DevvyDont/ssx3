// pc/tracks/thumbs.h: the Track Packs courses' thumbnails (round TH; docs/tracks/THUMBNAILS.md). Host build only.
//
// A course's thumbnail is a 256 x 256 picture in the look of SSX 3's own course pictures (DATA/UI/COURSPIC.BIG: a
// shot from above the course, its name at the top right after a white line, a black frame with stepped corners),
// made on the player's machine from the player's own disc: either rendered in the game from the course's thumbnail
// camera (an eye, a target and a vertical angle: numbers only; the 20 imported courses' are in thumbs.cpp) or, for a
// custom track, composed from its author's own picture. It is kept beside the converted pack (<mount>/THUMBS/), out of
// the track's content hash, and read by the online track browser (pc/ui) and the Track Packs menu.
#ifndef PC_TRACKS_THUMBS_H
#define PC_TRACKS_THUMBS_H
#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPcThumbSize = 256,         /**< the thumbnail: square, as SSX 3's course pictures */
    kPcThumbWebW = 1280,        /**< the website's picture (the camera's 16:9 view) */
    kPcThumbWebH = 720
};

/** A thumbnail camera: where the shot is taken from, what it looks at, its lens and what it keeps. */
typedef struct PcThumbCamera {
    float eye[3];               /**< the camera's position (world units: cm; z is up) */
    float at[3];                /**< the point at the picture's centre */
    float fov;                  /**< the vertical angle, degrees (every picture shape keeps it: Hor+) */
    float farClip;              /**< the far plane (0: the course's own draw distance) */
    char world;                 /**< the world it is taken in: 'R' race, 'F' free ride, 'S' slopestyle (0: R, else F) */
    char snow;                  /**< 1: the course's snowfall stays in the shot (0: hidden, as the riders are) */
} PcThumbCamera;

/** A glyph of the front end's font (cFont's tGlyph), in its texture's texels. */
typedef struct PcThumbGlyph {
    int u, v, w, h;
    int advance, xoffset, yoffset;
} PcThumbGlyph;

// ---- thumbs.cpp ------------------------------------------------------------------------------------------------

/**
 * The thumbnail camera of the course whose engine name is @p engine: the developer's own (the save folder's
 * thumbcams.txt, written by `thumbcam save`), else the track's JSON's "thumbnail" (pc/tracks/packs.cpp), else the
 * built-in one (the 20 imported courses). @return 1 with @p out, 0 when the course has none
 */
int PcThumbCameraOf(const char* engine, PcThumbCamera* out);
/**
 * The file of @p engine's thumbnail in @p out: <the folder of the mount serving its JSON>/THUMBS/<engine>.PNG.
 * @return 1, or 0 when no mount serves the track
 */
int PcThumbPath(const char* engine, char* out, int size);
/**
 * Course @p engine's thumbnail as RGBA (malloc'd; the caller frees), kPcThumbSize square, when its file is there
 * and was made from the course's current camera and files (else 0: the menus keep the disc's loading picture).
 */
unsigned char* PcThumbLoad(const char* engine);
/** Round R5A: an 8-bit, non-interlaced grey / RGB / RGBA / grey-alpha PNG of @p n bytes as RGBA (malloc'd; the
 *  caller frees), its size in @p w, @p h; 0 when it isn't one (pc/ui's own art, pc/ui/uiart.inc). */
unsigned char* PcThumbDecodePng(const unsigned char* d, unsigned int n, int* w, int* h);
/** 1 when @p engine's thumbnail file is missing or stale (another camera, another conversion) and it has a camera. */
int PcThumbStale(const char* engine);
/** The console command `thumbcam` (host/plat/cheats.cpp's table). */
void PcThumbCommand(int argc, char** argv);
/**
 * Each frame's end (host/plat/cheats.cpp PlatCheatsFrame, the game thread): a shot being taken (the frames the
 * stream and the levels of detail take to settle, the capture, the picture's files), the preview's time, and the
 * thumbnail run (SSX3_THUMBS: every course of the mounts loaded in turn, shot and left; then the process exits);
 * SSX3_THUMBS_SPAWN=1 (tests): the background run the Track Packs menu and the online browser start (PcPackmanThumbs),
 * without opening either.
 */
void PcThumbsFrame(void);
/** The preview of the last shot (pc/ui, at the picture's top right, for a few seconds after `thumbcam shot`). */
void PcThumbsDrawPreview(void);
/**
 * Round FCAM: the preview's parts, for a pc/ui list of the caller's (pc/ui replaces a frame's first list with its
 * second): Ready gives the picture's atlas coordinates while it shows (@return 1), Draw adds it between PcUiBegin and
 * PcUiEnd.
 */
int PcThumbsPreviewReady(float uv[4]);
void PcThumbsPreviewDraw(const float uv[4]);
/**
 * Round FCAM (pc/freecam.cpp's preview): `thumbcam shot` of the imported course being ridden from camera @p cam (its
 * world the course's), previewed as the console's is; the free camera's view comes back after it.
 * @return 1 started, 0 no imported course is loaded, -1 a shot is under way
 */
int PcThumbFreeShot(const PcThumbCamera* cam);
/**
 * Round FCAM (pc/freecam.cpp's save): `thumbcam save` of camera @p cam for the imported course being ridden (its
 * engine name in @p engine). @return 1 saved, 0 no imported course is loaded, -1 not written
 */
int PcThumbFreeSave(const PcThumbCamera* cam, char* engine, int size);
/** Round FCAM: 1 while a shot is being taken (its camera stands in; the free camera holds still). */
int PcThumbShooting(void);
/** Round FCAM: 1 while the console's `thumbcam` holds a camera (it stands in for the free camera's). */
int PcThumbConsoleHeld(void);
/** Round FCAM: `thumbcam off` without its line (the free camera turning on: its view, not a held one). */
void PcThumbRelease(void);

// ---- thumbcam.cpp (the game side) ----------------------------------------------------------------------------------

/** Holds @p cam as the camera every frame is drawn from (0: the game's own again). */
void PcThumbHold(const PcThumbCamera* cam);
/** Frames drawn with the held camera since PcThumbHold (-1: none held). */
int PcThumbHeldFrames(void);
/** The game's camera now (view 0) as a thumbnail camera (its target 10 m down the view). @return 1, or 0 */
int PcThumbGameCamera(PcThumbCamera* out);
/** The imported course location 22 holds: its engine name and the world ridden ('F', 'R', 'S'). @return 1, or 0 */
int PcThumbCourse(char* engine, int size, char* world);
/** Hooks game_render_views / game_render_top (pc/net/prerace.cpp): the held camera stands in for this frame. */
void PcThumbCamRender(struct cGame* game);
void PcThumbCamRestore(struct cGame* game);
/** The front end's font: its texture and its line height (pixels). @return 1, or 0 before the game loaded it */
int PcThumbFontInfo(int* texture, int* line);
/** Glyph @p code of the front end's font. @return 1, or 0 when the font lacks it */
int PcThumbFontGlyph(int code, PcThumbGlyph* out);
/** Course @p engine's thumbnail as a texture of the game's (the front end's menus). @return its id, or -1 */
int PcThumbTexture(const char* engine);
/** Frees PcThumbTexture's texture @p texture (-1: nothing). */
void PcThumbTextureFree(int texture);

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_THUMBS_H */
