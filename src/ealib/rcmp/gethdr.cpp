#include "common.h"
#include "ai/player.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/ealib.h"
#include "ealib/filesys.h"
#include "ealib/mpeg2.h"

#ifdef SKIP_ASM
struct layer_data;
extern layer_data* ld __asm__("D_0050A088") __attribute__((section(".bss")));
#endif
// padded past the 8-byte gp-relative threshold so the compiler emits
// absolute lui/lo addressing like the target, instead of assuming small data
struct sD_00509508 { float value; int pad[2]; };

extern sD_00509508 frame_rate;
#ifdef SKIP_ASM
extern "C" unsigned int Show_Bits(int numBits);
#endif
extern "C" unsigned int Get_Bits(int);
#ifdef SKIP_ASM
// Reads the next byte into the bit buffer; taking the reader by reference matches the target's register copy.
static inline void FillByte_1290(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

extern "C" void Flush_Buffer(int n);
// Reads the next byte into the bit buffer; taking the reader by reference matches the target's register copy.
static inline void FillByte_1340(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

extern "C" void Flush_Buffer32(void);
extern "C" unsigned int Get_Bits32(void);
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", Get_Hdr);
#ifdef SKIP_ASM
/**
 * Reads MPEG headers up to the next picture header or the end of the sequence.
 *
 * Loops: aligns to the next start code (next_start_code) and reads it (Get_Bits32); 0x1B3 parses a sequence header
 * (sequence_header), 0x1B8 a group of pictures (group_of_pictures_header), 0x100 a picture header (picture_header, then
 * returns 1), 0x1B7 (sequence end) returns 0; other codes are skipped. Called by the Sony codec's Init.
 *
 * @return true after a picture header, false at the sequence end
 */
extern "C" bool Get_Hdr(void)
{
    for (;;) {
        next_start_code();
        switch ((int)Get_Bits32()) {
        case SEQUENCE_HEADER_CODE:
            sequence_header();
            break;
        case GROUP_START_CODE:
            group_of_pictures_header();
            break;
        case SEQUENCE_END_CODE:
            return false;
        case PICTURE_START_CODE:
            picture_header();
            return true;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", next_start_code);
#ifdef SKIP_ASM
// The body's C name (it takes no arguments; the bit reader is the global ld).

/**
 * Advances the MPEG bit reader to the next start code (00 00 01).
 *
 * Drops bits up to a byte boundary (Incnt & 7) then whole bytes until the next 24 bits are 0x000001. Has no end check.
 */
void next_start_code(void)
{
    Flush_Buffer(ld->Incnt & 7);
    while (Show_Bits(0x18) != START_CODE_PREFIX) {
        Flush_Buffer(8);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_header);
#ifdef SKIP_ASM
extern int D_005094F4[];
extern int D_005094F8[];
extern int D_0050950C[];
extern int D_00509510[];
extern int D_00509514[];
extern int D_00509518[];
extern int D_0050951C[];
extern unsigned char D_0044C298[];
extern char str_sequence_header[];
unsigned int marker_bit(void* self);

// mpeg2decode's struct layer_data: ealib/ps2sonycodec.h; the unit declares `ld` (D_0050A088).

/**
 * Parses an MPEG sequence header and loads its quantiser matrices.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * horizontal and vertical size (12 bits each, D_005094F4, D_005094F8), aspect ratio and frame-rate codes (4 each),
 * bit-rate value (18), a marker bit (marker_bit with "sequence_header"), VBV buffer size (10) and the constrained
 * flag. The intra matrix is read in zigzag order (mpeg2_scan) when its load flag is set, else copied from the default
 * D_0044C298; the non-intra matrix is read or set to 16; chroma matrices copy the luma ones. Ends with extension_and_user_data
 * for extensions and user data.
 */
// MPEG2_sequence_header (mpeg2decode getheader.c sequence_header()).
extern "C" void sequence_header(void)
{
    int i;
    int pos;

    pos = ld->Bitcnt;  // mpeg2decode reads it unconditionally; only its VERBOSE trace uses pos
    D_005094F4[0] = Get_Bits(0xC);
    D_005094F8[0] = Get_Bits(0xC);
    D_0050950C[0] = Get_Bits(4);
    D_00509510[0] = Get_Bits(4);
    D_00509514[0] = Get_Bits(18);
    marker_bit(str_sequence_header);
    D_00509518[0] = Get_Bits(10);
    D_0050951C[0] = Get_Bits(1);
    if ((ld->load_intra_quantizer_matrix = Get_Bits(1)) != 0) {
        for (i = 0; i < 64; i++)
            ld->intra_quantizer_matrix[mpeg2_scan[i]] = Get_Bits(8);
    } else {
        for (i = 0; i < 64; i++)
            ld->intra_quantizer_matrix[i] = D_0044C298[i];
    }
    if ((ld->load_non_intra_quantizer_matrix = Get_Bits(1)) != 0) {
        for (i = 0; i < 64; i++)
            ld->non_intra_quantizer_matrix[mpeg2_scan[i]] = Get_Bits(8);
    } else {
        for (i = 0; i < 64; i++)
            ld->non_intra_quantizer_matrix[i] = 16;
    }
    for (i = 0; i < 64; i++) {
        ld->chroma_intra_quantizer_matrix[i] = ld->intra_quantizer_matrix[i];
        ld->chroma_non_intra_quantizer_matrix[i] = ld->non_intra_quantizer_matrix[i];
    }
    extension_and_user_data();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", group_of_pictures_header);
#ifdef SKIP_ASM
extern int D_0044C37C[];
extern int D_00509628[];
extern int D_0050962C[];
extern int D_00509630[];
extern int D_00509634[];
extern int D_00509638[];
extern int D_0050963C[];
extern int D_00509640[];
extern char str_group_of_pictures_header[];

/**
 * Parses an MPEG-2 group-of-pictures header from the bitstream (mpeg2decode's getheader.c).
 *
 * On the base layer it first resets the temporal reference base to the last frame number + 1 and flags a GOP
 * reset. Then reads drop_flag, hour, minute, a marker bit, second, frame, closed_gop and broken_link into the
 * decoder's globals (D_00509628-D_00509640), and finishes with the extension and user data (extension_and_user_data).
 */
extern "C" void group_of_pictures_header(void)
{
    if (ld == &mpeg2_base) {
        Temporal_Reference_Base[0] = D_0044C37C[0] + 1;
        Temporal_Reference_GOP_Reset[0] = 1;
    }
    D_00509628[0] = Get_Bits(1);
    D_0050962C[0] = Get_Bits(5);
    D_00509630[0] = Get_Bits(6);
    marker_bit(str_group_of_pictures_header);
    D_00509634[0] = Get_Bits(6);
    D_00509638[0] = Get_Bits(6);
    D_0050963C[0] = Get_Bits(1);
    D_00509640[0] = Get_Bits(1);
    extension_and_user_data();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_header);
#ifdef SKIP_ASM
extern int D_0050955C[];
extern int D_00509560[];
extern int D_00509564[];
extern int D_00509568[];
extern int D_0050956C[];

/**
 * Parses an MPEG picture header.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Clears
 * ld +0x430, reads the temporal reference (10 bits, mpeg2_temporal_reference), picture coding type (3, mpeg2_picture_coding_type) and VBV delay
 * (16); for P and B pictures the full-pel forward vector flag and forward code, for B pictures also the backward ones.
 * Then the extra-bit information (extra_bit_information), extensions (extension_and_user_data) and the temporal reference tracking
 * (Update_Temporal_Reference_Tacking_Data).
 */
extern "C" void picture_header(void)
{
    ld->pict_scal = 0;
    mpeg2_temporal_reference[0] = Get_Bits(10);
    mpeg2_picture_coding_type[0] = Get_Bits(3);
    D_0050955C[0] = Get_Bits(0x10);
    if (mpeg2_picture_coding_type[0] == P_TYPE || mpeg2_picture_coding_type[0] == B_TYPE) {
        D_00509560[0] = Get_Bits(1);
        D_00509564[0] = Get_Bits(3);
    }
    if (mpeg2_picture_coding_type[0] == B_TYPE) {
        D_00509568[0] = Get_Bits(1);
        D_0050956C[0] = Get_Bits(3);
    }
    extra_bit_information();
    extension_and_user_data();
    Update_Temporal_Reference_Tacking_Data();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", slice_header);
#ifdef SKIP_ASM
extern unsigned char D_0044C2D8[];
extern int D_005094F8_B1878[] __asm__("D_005094F8");

/**
 * Parses an MPEG slice header.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * the slice vertical position extension (3 bits, MPEG-2 pictures taller than 2800 lines only), the priority breakpoint
 * for data-partitioned scalable mode (ld +0x424 == 1), the 5-bit quantiser scale code, mapped through D_0044C2D8 or
 * doubled per the q-scale type (ld +0x428) into ld +0x438, and the optional intra-slice flag (ld +0x43C) with its
 * picture id and extra bits. Nothing in the code or data calls it: the IPU decodes slices.
 *
 * @return the slice vertical position extension
 */
extern "C" int slice_header(void)
{
    int verticalExtension;
    int v;
    int quantizerScaleCode;

    if (ld->MPEG2_Flag != 0) {
        verticalExtension = 0;
        if (D_005094F8_B1878[0] >= 2801) {
            verticalExtension = Get_Bits(3);
        }
    } else {
        verticalExtension = 0;
    }
    if (ld->scalable_mode == SC_DP) {
        ld->priority_breakpoint = Get_Bits(7);
    }
    quantizerScaleCode = Get_Bits(5);
    {
        layer_data* layer = ld;
        layer->quantizer_scale = layer->MPEG2_Flag != 0
            ? (layer->q_scale_type != 0 ? (int)D_0044C2D8[quantizerScaleCode] : quantizerScaleCode * 2)
            : quantizerScaleCode;
    }
    if (Get_Bits(1) != 0) {
        ld->intra_slice = Get_Bits(1);
        Get_Bits(1);
        Get_Bits(6);
        extra_bit_information();
    } else {
        ld->intra_slice = 0;
    }
    return verticalExtension;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", extension_and_user_data);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned int Get_Bits_u(int n) __asm__("Get_Bits");
extern "C" void sequence_scalable_extension(void);

/**
 * Parses the MPEG extension and user-data blocks that follow a header.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Aligns
 * to the next start code; while it is 0x1B5 (extension) it consumes it and dispatches on the 4-bit id: 1 sequence, 2
 * sequence display, 3 quant matrix, 4 copyright, 5 sequence scalable, 7 picture display, 8 picture coding, 9 picture
 * spatial scalable, 10 picture temporal scalable; for 0x1B2 (user data) it skips to the next start code. The comment
 * above its body ("script block ... command per 0x1B5 token") is wrong.
 */
extern "C" void extension_and_user_data(void)
{
    unsigned int tok;
    next_start_code();
    while ((tok = Show_Bits(0x20)) == EXTENSION_START_CODE || tok == USER_DATA_START_CODE) {
        if (tok == EXTENSION_START_CODE) {
            Flush_Buffer32();
            switch (Get_Bits_u(4)) {
            case SEQUENCE_EXTENSION_ID: sequence_extension(); break;
            case SEQUENCE_DISPLAY_EXTENSION_ID: sequence_display_extension(); break;
            case QUANT_MATRIX_EXTENSION_ID: quant_matrix_extension(); break;
            case SEQUENCE_SCALABLE_EXTENSION_ID: sequence_scalable_extension(); break;
            case PICTURE_DISPLAY_EXTENSION_ID: picture_display_extension(); break;
            case PICTURE_CODING_EXTENSION_ID: picture_coding_extension(); break;
            case PICTURE_SPATIAL_SCALABLE_EXTENSION_ID: picture_spatial_scalable_extension(); break;
            case PICTURE_TEMPORAL_SCALABLE_EXTENSION_ID: picture_temporal_scalable_extension(); break;
            case COPYRIGHT_EXTENSION_ID: copyright_extension(); break;
            case 6: break;
            }
            next_start_code();
        } else {
            Flush_Buffer32();
            user_data();
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_extension);
#ifdef SKIP_ASM
extern int D_005095DC[];
extern int D_00509520[];
extern int mpeg2_progressive_sequence[];
extern int D_00509528[];
extern int D_0050952C[];
extern int D_00509530[];
extern int D_00509534[];
extern int D_005094EC[];
extern int D_005094F0[];
extern float D_00509504[];
extern float D_0044C388[];
extern char str_sequence_extension[];


/**
 * Parses an MPEG-2 sequence extension and computes the frame rate.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Sets
 * MPEG2_Flag (ld +0x420) and clears scalable mode, reads profile and level (8 bits), progressive sequence, chroma
 * format, size and bit-rate extensions, a marker bit ("sequence_extension"), VBV extension, low delay and the
 * frame-rate extension n/d. Stores the frame rate frame_rate = D_0044C388[frame rate code] * (n + 1) / (d + 1) as
 * floats, splits profile and level (an escape value with low nibble 5 gives profile 133, level 8), and merges the
 * extensions into the size, bit-rate (also kept * 400.0f) and VBV globals.
 */
// Parse an MPEG-2 sequence extension.
extern "C" void sequence_extension(void)
{
    layer_data* layer = ld;
    layer->MPEG2_Flag = 1;
    layer->scalable_mode = 0;
    D_005095DC[0] = 0;
    D_00509520[0] = Get_Bits(8);
    mpeg2_progressive_sequence[0] = Get_Bits(1);
    D_00509528[0] = Get_Bits(2);
    int hext = Get_Bits(2);
    int vext = Get_Bits(2);
    int brext = Get_Bits(0xC);
    marker_bit(str_sequence_extension);
    int vbvext = Get_Bits(8);
    D_0050952C[0] = Get_Bits(1);
    D_00509530[0] = Get_Bits(2);
    D_00509534[0] = Get_Bits(5);
    frame_rate.value = D_0044C388[D_00509510[0]] * ((float)(D_00509530[0] + 1) / (float)(D_00509534[0] + 1));
    if ((D_00509520[0] >> 7) & 1) {
        if ((D_00509520[0] & 0xF) == 5) {
            D_005094EC[0] = 133;
            D_005094F0[0] = 8;
        }
    } else {
        D_005094EC[0] = D_00509520[0] >> 4;
        D_005094F0[0] = D_00509520[0] & 0xF;
    }
    D_005094F4[0] = (hext << 12) | (D_005094F4[0] & 0xFFF);
    D_005094F8[0] = (vext << 12) | (D_005094F8[0] & 0xFFF);
    D_00509514[0] = D_00509514[0] + (brext << 18);
    D_00509504[0] = D_00509514[0] * 400.0f;
    D_00509518[0] = D_00509518[0] + (vbvext << 10);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_display_extension);
#ifdef SKIP_ASM
extern int D_00509538[];
extern int D_0050953C[];
extern int D_00509540[];
extern int D_00509544[];
extern int D_00509548[];
extern int D_0050954C[];
extern int D_00509550[];
extern char str_sequence_display_extension[];

/**
 * Parses an MPEG-2 sequence display extension.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * the video format (3 bits) and, when the colour description flag is set, colour primaries, transfer characteristics
 * and matrix coefficients (8 each), then the display horizontal size (14), a marker bit ("sequence_display_extension")
 * and the display vertical size (14).
 */
extern "C" void sequence_display_extension(void)
{
    D_00509538[0] = Get_Bits(3);
    D_0050953C[0] = Get_Bits(1);
    if (D_0050953C[0] != 0) {
        D_00509540[0] = Get_Bits(8);
        D_00509544[0] = Get_Bits(8);
        D_00509548[0] = Get_Bits(8);
    }
    D_0050954C[0] = Get_Bits(0xE);
    marker_bit(str_sequence_display_extension);
    D_00509550[0] = Get_Bits(0xE);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", quant_matrix_extension);
#ifdef SKIP_ASM
/**
 * Parses an MPEG-2 quant matrix extension.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). For
 * each of the four load flags (intra, non-intra, chroma intra, chroma non-intra; ld +0x410..+0x41C) that is set it
 * reads 64 8-bit values in zigzag order (mpeg2_scan); a luma matrix also replaces its chroma matrix.
 */
extern "C" void quant_matrix_extension(void)
{
    layer_data** gd = &ld;
    {
        unsigned int loadFlag = Get_Bits(1);
        (*gd)->load_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->intra_quantizer_matrix[k] = quantValue;
                layer->chroma_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        ld->load_non_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->non_intra_quantizer_matrix[k] = quantValue;
                layer->chroma_non_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        ld->load_chroma_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->chroma_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        ld->load_chroma_non_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = ld;
                layer->chroma_non_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_scalable_extension);
#ifdef SKIP_ASM
// mpeg2decode global.h: the sequence scalable extension's plain int globals
extern int layer_id __asm__("D_005095DC");
extern int lower_layer_prediction_horizontal_size __asm__("D_005095E0");
extern int lower_layer_prediction_vertical_size __asm__("D_005095E4");
extern int horizontal_subsampling_factor_m __asm__("D_005095E8");
extern int horizontal_subsampling_factor_n __asm__("D_005095EC");
extern int vertical_subsampling_factor_m __asm__("D_005095F0");
extern int vertical_subsampling_factor_n __asm__("D_005095F4");
extern char str_sequence_scalable_extension[];
extern char str_temporal_scalability_not_implemented[];
// Get_Bits returning int: with the unit's void* (or mpeg2decode's unsigned int) declaration GCC keeps the
// globals' %hi parts in s-registers across the calls.
extern "C" int Get_Bits_i(int n) __asm__("Get_Bits");
void Error(void* self);

/**
 * Parses an MPEG-2 sequence scalable extension from the bitstream (mpeg2decode's getheader.c).
 *
 * Reads the scalable mode (stored + 1) and layer ID; spatial scalability also reads the lower layer's
 * prediction size and the subsampling factors. Temporal scalability is reported as unsupported through the
 * error routine (Error).
 */
// mpeg2decode getheader.c sequence_scalable_extension(); Get_Bits = Get_Bits, marker_bit = marker_bit,
// Error = Error.
extern "C" void sequence_scalable_extension(void)
{
    int pos;

    pos = ld->Bitcnt;  // mpeg2decode reads it unconditionally; only its VERBOSE trace uses pos

    /* values (without the +1 offset) of scalable_mode are defined in Table 6-10 of ISO/IEC 13818-2 */
    ld->scalable_mode = Get_Bits_i(2) + 1; /* add 1 to make SC_DP != SC_NONE */

    layer_id = Get_Bits_i(4);

    if (ld->scalable_mode == SC_SPAT) {
        lower_layer_prediction_horizontal_size = Get_Bits_i(14);
        marker_bit(str_sequence_scalable_extension);
        lower_layer_prediction_vertical_size = Get_Bits_i(14);
        horizontal_subsampling_factor_m = Get_Bits_i(5);
        horizontal_subsampling_factor_n = Get_Bits_i(5);
        vertical_subsampling_factor_m = Get_Bits_i(5);
        vertical_subsampling_factor_n = Get_Bits_i(5);
    }

    if (ld->scalable_mode == SC_TEMP)
        Error(str_temporal_scalability_not_implemented);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_display_extension);
#ifdef SKIP_ASM
extern int D_00509598[];
extern int D_005095C0[];
extern int D_005095D0[];
extern char str_picture_display_extension_first_marker_b[];
extern char str_picture_display_extension_second_marker[];

/**
 * Parses an MPEG-2 picture display extension (frame centre offsets).
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). The
 * number of offsets is 1 for progressive sequences unless repeat-first-field (3 with top-field-first, else 2); for
 * interlaced, 1 for field pictures or frames without repeat-first-field, else 3 or 2 the same way. Each offset reads 16
 * bits into D_005095C0[i] and D_005095D0[i], each followed by a marker bit.
 */
extern "C" void picture_display_extension(void)
{
    int n;
    int i;
    if (mpeg2_progressive_sequence[0] != 0) {
        if (D_00509598[0] == 0) {
            n = 1;
        } else {
            n = mpeg2_top_field_first[0] != 0 ? 3 : 2;
        }
    } else if (mpeg2_picture_structure[0] != FRAME_PICTURE) {
        n = 1;
    } else {
        n = D_00509598[0] != 0 ? 3 : 2;
    }
    for (i = 0; i < n; i++) {
        D_005095C0[i] = Get_Bits(0x10);
        marker_bit(str_picture_display_extension_first_marker_b);
        D_005095D0[i] = Get_Bits(0x10);
        marker_bit(str_picture_display_extension_second_marker);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_coding_extension);
#ifdef SKIP_ASM
extern int D_00509570[];
extern int D_00509580[];
extern int D_0050958C[];
extern int D_00509590[];
extern int D_00509594[];
extern int D_0050959C[];
extern int D_005095A0[];
extern int D_005095A4[];
extern int D_005095A8[];
extern int D_005095AC[];
extern int D_005095B0[];
extern int D_005095B4[];
extern int D_005095B8[];

/**
 * Parses an MPEG-2 picture coding extension.
 *
 * Part of the unit's copy of the MSSG mpeg2decode header parser, reading from the bit reader at ld (D_0050A088). Reads
 * the four f_codes (4 bits each, D_00509570), intra DC precision, picture structure, top field first, frame pred frame
 * DCT, concealment vectors, q-scale type (ld +0x428), intra VLC format, alternate scan (ld +0x42C), repeat first field,
 * chroma 420 type, progressive frame and the composite display flag with its fields.
 */
extern "C" void picture_coding_extension(void)
{
    D_00509570[0] = Get_Bits(4);
    D_00509570[1] = Get_Bits(4);
    D_00509570[2] = Get_Bits(4);
    D_00509570[3] = Get_Bits(4);
    D_00509580[0] = Get_Bits(2);
    mpeg2_picture_structure[0] = Get_Bits(2);
    mpeg2_top_field_first[0] = Get_Bits(1);
    D_0050958C[0] = Get_Bits(1);
    D_00509590[0] = Get_Bits(1);
    ld->q_scale_type = Get_Bits(1);
    D_00509594[0] = Get_Bits(1);
    ld->alternate_scan = Get_Bits(1);
    D_00509598[0] = Get_Bits(1);
    D_0050959C[0] = Get_Bits(1);
    D_005095A0[0] = Get_Bits(1);
    D_005095A4[0] = Get_Bits(1);
    if (D_005095A4[0] != 0) {
        D_005095A8[0] = Get_Bits(1);
        D_005095AC[0] = Get_Bits(3);
        D_005095B0[0] = Get_Bits(1);
        D_005095B4[0] = Get_Bits(7);
        D_005095B8[0] = Get_Bits(8);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_spatial_scalable_extension);
#ifdef SKIP_ASM
extern int D_005095F8[];
extern int D_005095FC[];
extern int D_00509600[];
extern int D_00509604[];
extern int D_00509608[];
extern int D_0050960C[];
extern char str_picture_spatial_scalable_extension_first[];
extern char str_picture_spatial_scalable_extension_secon[];

/**
 * Reads an MPEG-2 picture spatial scalable extension header (as in the reference mpeg2decode's gethdr.c).
 *
 * Reads the lower layer's temporal reference, its signed 15-bit horizontal and vertical offsets (each after a
 * checked marker bit), the spatial-temporal weight table index and two lower-layer field flags, and marks the
 * stream as spatially scalable (ld+0x430).
 */
extern "C" void picture_spatial_scalable_extension(void)
{
    ld->pict_scal = 1;
    D_005095F8[0] = Get_Bits(10);
    marker_bit(str_picture_spatial_scalable_extension_first);
    D_005095FC[0] = Get_Bits(0xF);
    if (D_005095FC[0] >= 0x4000) {
        D_005095FC[0] -= 0x8000;
    }
    marker_bit(str_picture_spatial_scalable_extension_secon);
    D_00509600[0] = Get_Bits(0xF);
    if (D_00509600[0] >= 0x4000) {
        D_00509600[0] -= 0x8000;
    }
    D_00509604[0] = Get_Bits(2);
    D_00509608[0] = Get_Bits(1);
    D_0050960C[0] = Get_Bits(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", picture_temporal_scalable_extension);
#ifdef SKIP_ASM
extern int str_temporal_scalability_not_supported[];

/**
 * Reports that temporal scalability is unsupported (does nothing else).
 *
 * Calls Error__FPv with "temporal scalability not supported\n" (str_temporal_scalability_not_supported). Called for extension id 10 by
 * extension_and_user_data.
 */
extern "C" void picture_temporal_scalable_extension(void)
{
    Error(str_temporal_scalability_not_supported);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", extra_bit_information);
#ifdef SKIP_ASM
// PORT: Get_Bits1 takes a void* it never reads; this caller passes nothing, so it binds
// a no-argument declaration to the mangled symbol.
unsigned int Get_Bits1_noarg() __asm__("Get_Bits1__FPv");

/**
 * Skips the extra information bytes after a header and counts them.
 *
 * While the next bit (Get_Bits1) is 1 it drops 8 bits. Called by picture_header and slice_header.
 *
 * @return the number of extra bytes skipped
 */
extern "C" int extra_bit_information(void)
{
    int n = 0;
    while (Get_Bits1_noarg() != 0) {
        Flush_Buffer(8);
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", marker_bit__FPv);
#ifdef SKIP_ASM
/**
 * Reads one marker bit; the text naming it (the argument) is not used.
 *
 * Callers pass texts such as "sequence_header" and "copyright_extension first marker bit".
 *
 * @return the bit (Get_Bits(1))
 */
unsigned int marker_bit(void* self)
{
    return Get_Bits(1);
}
#endif


//100%
INCLUDE_ASM("ealib/rcmp/gethdr", user_data__FPv);
#ifdef SKIP_ASM
// Retail's symbol is mangled with a pointer argument, but neither this body nor next_start_code reads it.
/**
 * Skips MPEG user data by moving to the next start code.
 *
 * Forwards to next_start_code. Called by extension_and_user_data for start code 0x1B2.
 */
void user_data(void)
{
    next_start_code();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", copyright_extension);
#ifdef SKIP_ASM
extern int D_00509610[];
extern int D_00509614[];
extern int D_00509618[];
extern int D_0050961C[];
extern int D_00509620[];
extern int D_00509624[];
extern char str_copyright_extension_first_marker_bit[];
extern char str_copyright_extension_second_marker_bit[];
extern char str_copyright_extension_third_marker_bit[];

/**
 * Reads an MPEG-2 copyright extension header into globals (as in the reference mpeg2decode's gethdr.c).
 *
 * Copyright flag, identifier, original-or-copy flag, 7 reserved bits, then the 20-, 22- and 22-bit copyright
 * number parts, each after a checked marker bit.
 */
extern "C" void copyright_extension(void)
{
    D_00509610[0] = Get_Bits(1);
    D_00509614[0] = Get_Bits(8);
    D_00509618[0] = Get_Bits(1);
    Get_Bits(7);
    marker_bit(str_copyright_extension_first_marker_bit);
    D_0050961C[0] = Get_Bits(20);
    marker_bit(str_copyright_extension_second_marker_bit);
    D_00509620[0] = Get_Bits(22);
    marker_bit(str_copyright_extension_third_marker_bit);
    D_00509624[0] = Get_Bits(22);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", Update_Temporal_Reference_Tacking_Data);
#ifdef SKIP_ASM
extern int D_0044C3C8[];
extern int D_0044C3CC[];
extern int D_0050A098[];

/**
 * Updates the true frame number from the picture's temporal reference, handling wraps.
 *
 * Only for the base layer (ld == mpeg2_base). For a new non-B picture: a pending wrap (D_0044C3C8) adds 1024 to the
 * base (Temporal_Reference_Base); a temporal reference below the last one (D_0044C3CC) without a GOP reset (Temporal_Reference_GOP_Reset) marks a
 * wrap. Then the true frame number D_0050A098 = base + temporal reference (+1024 while a wrap is pending and the
 * reference has not passed the old one), and D_0044C37C keeps the maximum. Called by picture_header.
 */
extern "C" void Update_Temporal_Reference_Tacking_Data(void)
{
    if (ld != &mpeg2_base) {
        return;
    }
    int last;
    if (mpeg2_picture_coding_type[0] != B_TYPE && mpeg2_temporal_reference[0] != (last = D_0044C3CC[0])) {
        if (D_0044C3C8[0] != 0) {
            D_0044C3C8[0] = 0;
            Temporal_Reference_Base[0] += 0x400;
        }
        if (mpeg2_temporal_reference[0] < last && Temporal_Reference_GOP_Reset[0] == 0) {
            D_0044C3C8[0] = 1;
        }
        Temporal_Reference_GOP_Reset[0] = 0;
        D_0044C3CC[0] = mpeg2_temporal_reference[0];
    }
    D_0050A098[0] = Temporal_Reference_Base[0] + mpeg2_temporal_reference[0];
    if (D_0044C3C8[0] != 0 && D_0044C3CC[0] >= mpeg2_temporal_reference[0]) {
        D_0050A098[0] += 0x400;
    }
    D_0044C37C[0] = (D_0044C37C[0] < D_0050A098[0]) ? D_0050A098[0] : D_0044C37C[0];
}
#endif
