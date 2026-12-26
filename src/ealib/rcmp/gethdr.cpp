#include "common.h"
#include "ai/player.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/ealib.h"
#include "ealib/filesys.h"
#include "ealib/mpeg2.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", Get_Hdr);
#ifdef SKIP_ASM
// Reads MPEG headers up to the next picture header or the end of the sequence.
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
// The body's C name (it takes no arguments; the bit reader is the global mpeg2_ld).

// Advances the MPEG bit reader to the next start code (00 00 01).
void next_start_code(void)
{
    Flush_Buffer(mpeg2_ld->Incnt & 7);
    while (Show_Bits(0x18) != START_CODE_PREFIX) {
        Flush_Buffer(8);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_header);
#ifdef SKIP_ASM
extern char str_sequence_header[];
unsigned int marker_bit(void* self);

// mpeg2decode's struct layer_data: ealib/ps2sonycodec.h; the unit declares `mpeg2_ld` (mpeg2_ld).

// Parses an MPEG sequence header and loads its quantiser matrices.
// MPEG2_sequence_header (mpeg2decode getheader.c sequence_header()).
extern "C" void sequence_header(void)
{
    int i;
    int pos;

    pos = mpeg2_ld->Bitcnt;  // mpeg2decode reads it unconditionally; only its VERBOSE trace uses pos
    mpeg2_horizontal_size = Get_Bits(0xC);
    mpeg2_vertical_size = Get_Bits(0xC);
    mpeg2_aspect_ratio_information = Get_Bits(4);
    mpeg2_frame_rate_code = Get_Bits(4);
    mpeg2_bit_rate_value = Get_Bits(18);
    marker_bit(str_sequence_header);
    mpeg2_vbv_buffer_size = Get_Bits(10);
    mpeg2_constrained_parameters_flag = Get_Bits(1);
    if ((mpeg2_ld->load_intra_quantizer_matrix = Get_Bits(1)) != 0) {
        for (i = 0; i < 64; i++)
            mpeg2_ld->intra_quantizer_matrix[mpeg2_scan[i]] = Get_Bits(8);
    } else {
        for (i = 0; i < 64; i++)
            mpeg2_ld->intra_quantizer_matrix[i] = mpeg2_default_intra_quantizer_matrix[i];
    }
    if ((mpeg2_ld->load_non_intra_quantizer_matrix = Get_Bits(1)) != 0) {
        for (i = 0; i < 64; i++)
            mpeg2_ld->non_intra_quantizer_matrix[mpeg2_scan[i]] = Get_Bits(8);
    } else {
        for (i = 0; i < 64; i++)
            mpeg2_ld->non_intra_quantizer_matrix[i] = 16;
    }
    for (i = 0; i < 64; i++) {
        mpeg2_ld->chroma_intra_quantizer_matrix[i] = mpeg2_ld->intra_quantizer_matrix[i];
        mpeg2_ld->chroma_non_intra_quantizer_matrix[i] = mpeg2_ld->non_intra_quantizer_matrix[i];
    }
    extension_and_user_data();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", group_of_pictures_header);
#ifdef SKIP_ASM
extern char str_group_of_pictures_header[];

// Parses an MPEG-2 group-of-pictures header from the bitstream (mpeg2decode's getheader.c).
extern "C" void group_of_pictures_header(void)
{
    if (mpeg2_ld == &mpeg2_base) {
        Temporal_Reference_Base[0] = True_Framenum_max + 1;
        Temporal_Reference_GOP_Reset[0] = 1;
    }
    mpeg2_drop_flag = Get_Bits(1);
    mpeg2_hour = Get_Bits(5);
    mpeg2_minute = Get_Bits(6);
    marker_bit(str_group_of_pictures_header);
    mpeg2_sec = Get_Bits(6);
    mpeg2_frame = Get_Bits(6);
    mpeg2_closed_gop = Get_Bits(1);
    mpeg2_broken_link = Get_Bits(1);
    extension_and_user_data();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_header);
#ifdef SKIP_ASM
// Parses an MPEG picture header.
extern "C" void picture_header(void)
{
    mpeg2_ld->pict_scal = 0;
    mpeg2_temporal_reference = Get_Bits(10);
    mpeg2_picture_coding_type = Get_Bits(3);
    mpeg2_vbv_delay = Get_Bits(0x10);
    if (mpeg2_picture_coding_type == P_TYPE || mpeg2_picture_coding_type == B_TYPE) {
        mpeg2_full_pel_forward_vector = Get_Bits(1);
        mpeg2_forward_f_code = Get_Bits(3);
    }
    if (mpeg2_picture_coding_type == B_TYPE) {
        mpeg2_full_pel_backward_vector = Get_Bits(1);
        mpeg2_backward_f_code = Get_Bits(3);
    }
    extra_bit_information();
    extension_and_user_data();
    Update_Temporal_Reference_Tacking_Data();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", slice_header);
#ifdef SKIP_ASM
// Parses an MPEG slice header.
extern "C" int slice_header(void)
{
    int verticalExtension;
    int v;
    int quantizerScaleCode;

    if (mpeg2_ld->MPEG2_Flag != 0) {
        verticalExtension = 0;
        if (mpeg2_vertical_size >= 2801) {
            verticalExtension = Get_Bits(3);
        }
    } else {
        verticalExtension = 0;
    }
    if (mpeg2_ld->scalable_mode == SC_DP) {
        mpeg2_ld->priority_breakpoint = Get_Bits(7);
    }
    quantizerScaleCode = Get_Bits(5);
    {
        layer_data* layer = mpeg2_ld;
        layer->quantizer_scale = layer->MPEG2_Flag != 0
            ? (layer->q_scale_type != 0 ? (int)Non_Linear_quantizer_scale[quantizerScaleCode] : quantizerScaleCode * 2)
            : quantizerScaleCode;
    }
    if (Get_Bits(1) != 0) {
        mpeg2_ld->intra_slice = Get_Bits(1);
        Get_Bits(1);
        Get_Bits(6);
        extra_bit_information();
    } else {
        mpeg2_ld->intra_slice = 0;
    }
    return verticalExtension;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", extension_and_user_data);
#ifdef SKIP_ASM

// Parses the MPEG extension and user-data blocks that follow a header.
extern "C" void extension_and_user_data(void)
{
    unsigned int tok;
    next_start_code();
    while ((tok = Show_Bits(0x20)) == EXTENSION_START_CODE || tok == USER_DATA_START_CODE) {
        if (tok == EXTENSION_START_CODE) {
            Flush_Buffer32();
            switch (Get_Bits(4)) {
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
extern char str_sequence_extension[];

// Parses an MPEG-2 sequence extension and computes the frame rate.
// Parse an MPEG-2 sequence extension.
extern "C" void sequence_extension(void)
{
    layer_data* layer = mpeg2_ld;
    layer->MPEG2_Flag = 1;
    layer->scalable_mode = 0;
    mpeg2_layer_id = 0;
    mpeg2_profile_and_level_indication = Get_Bits(8);
    mpeg2_progressive_sequence = Get_Bits(1);
    mpeg2_chroma_format = Get_Bits(2);
    int hext = Get_Bits(2);
    int vext = Get_Bits(2);
    int brext = Get_Bits(0xC);
    marker_bit(str_sequence_extension);
    int vbvext = Get_Bits(8);
    mpeg2_low_delay = Get_Bits(1);
    mpeg2_frame_rate_extension_n = Get_Bits(2);
    mpeg2_frame_rate_extension_d = Get_Bits(5);
    frame_rate = mpeg2_frame_rate_Table[mpeg2_frame_rate_code]
            * ((float)(mpeg2_frame_rate_extension_n + 1) / (float)(mpeg2_frame_rate_extension_d + 1));
    if ((mpeg2_profile_and_level_indication >> 7) & 1) {
        if ((mpeg2_profile_and_level_indication & 0xF) == 5) {
            mpeg2_profile = 133;
            mpeg2_level = 8;
        }
    } else {
        mpeg2_profile = mpeg2_profile_and_level_indication >> 4;
        mpeg2_level = mpeg2_profile_and_level_indication & 0xF;
    }
    mpeg2_horizontal_size = (hext << 12) | (mpeg2_horizontal_size & 0xFFF);
    mpeg2_vertical_size = (vext << 12) | (mpeg2_vertical_size & 0xFFF);
    mpeg2_bit_rate_value = mpeg2_bit_rate_value + (brext << 18);
    mpeg2_bit_rate = mpeg2_bit_rate_value * 400.0f;
    mpeg2_vbv_buffer_size = mpeg2_vbv_buffer_size + (vbvext << 10);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_display_extension);
#ifdef SKIP_ASM
extern char str_sequence_display_extension[];

// Parses an MPEG-2 sequence display extension.
extern "C" void sequence_display_extension(void)
{
    mpeg2_video_format = Get_Bits(3);
    mpeg2_color_description = Get_Bits(1);
    if (mpeg2_color_description != 0) {
        mpeg2_color_primaries = Get_Bits(8);
        mpeg2_transfer_characteristics = Get_Bits(8);
        mpeg2_matrix_coefficients = Get_Bits(8);
    }
    mpeg2_display_horizontal_size = Get_Bits(0xE);
    marker_bit(str_sequence_display_extension);
    mpeg2_display_vertical_size = Get_Bits(0xE);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", quant_matrix_extension);
#ifdef SKIP_ASM
// Parses an MPEG-2 quant matrix extension.
extern "C" void quant_matrix_extension(void)
{
    layer_data** gd = &mpeg2_ld;
    {
        unsigned int loadFlag = Get_Bits(1);
        (*gd)->load_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = mpeg2_ld;
                layer->intra_quantizer_matrix[k] = quantValue;
                layer->chroma_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        mpeg2_ld->load_non_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = mpeg2_ld;
                layer->non_intra_quantizer_matrix[k] = quantValue;
                layer->chroma_non_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        mpeg2_ld->load_chroma_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = mpeg2_ld;
                layer->chroma_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
    {
        unsigned int loadFlag = Get_Bits(1);
        mpeg2_ld->load_chroma_non_intra_quantizer_matrix = loadFlag;
        if (loadFlag != 0) {
            int i;
            for (i = 0; i < 64; i++) {
                unsigned int quantValue = Get_Bits(8);
                int k = mpeg2_scan[i];
                layer_data* layer = mpeg2_ld;
                layer->chroma_non_intra_quantizer_matrix[k] = quantValue;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", sequence_scalable_extension);
#ifdef SKIP_ASM
extern char str_sequence_scalable_extension[];
extern char str_temporal_scalability_not_implemented[];
void Error(void* self);

// Parses an MPEG-2 sequence scalable extension from the bitstream (mpeg2decode's getheader.c).
extern "C" void sequence_scalable_extension(void)
{
    int pos;

    pos = mpeg2_ld->Bitcnt;  // mpeg2decode reads it unconditionally; only its VERBOSE trace uses pos

    /* values (without the +1 offset) of scalable_mode are defined in Table 6-10 of ISO/IEC 13818-2 */
    mpeg2_ld->scalable_mode = Get_Bits(2) + 1; /* add 1 to make SC_DP != SC_NONE */

    mpeg2_layer_id = Get_Bits(4);

    if (mpeg2_ld->scalable_mode == SC_SPAT) {
        mpeg2_lower_layer_prediction_horizontal_size = Get_Bits(14);
        marker_bit(str_sequence_scalable_extension);
        mpeg2_lower_layer_prediction_vertical_size = Get_Bits(14);
        mpeg2_horizontal_subsampling_factor_m = Get_Bits(5);
        mpeg2_horizontal_subsampling_factor_n = Get_Bits(5);
        mpeg2_vertical_subsampling_factor_m = Get_Bits(5);
        mpeg2_vertical_subsampling_factor_n = Get_Bits(5);
    }

    if (mpeg2_ld->scalable_mode == SC_TEMP)
        Error(str_temporal_scalability_not_implemented);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_display_extension);
#ifdef SKIP_ASM
extern char str_picture_display_extension_first_marker_b[];
extern char str_picture_display_extension_second_marker[];

// Parses an MPEG-2 picture display extension (frame centre offsets).
extern "C" void picture_display_extension(void)
{
    int n;
    int i;
    if (mpeg2_progressive_sequence != 0) {
        if (mpeg2_repeat_first_field == 0) {
            n = 1;
        } else {
            n = mpeg2_top_field_first != 0 ? 3 : 2;
        }
    } else if (mpeg2_picture_structure != FRAME_PICTURE) {
        n = 1;
    } else {
        n = mpeg2_repeat_first_field != 0 ? 3 : 2;
    }
    for (i = 0; i < n; i++) {
        mpeg2_frame_center_horizontal_offset[i] = Get_Bits(0x10);
        marker_bit(str_picture_display_extension_first_marker_b);
        mpeg2_frame_center_vertical_offset[i] = Get_Bits(0x10);
        marker_bit(str_picture_display_extension_second_marker);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_coding_extension);
#ifdef SKIP_ASM
// Parses an MPEG-2 picture coding extension.
extern "C" void picture_coding_extension(void)
{
    mpeg2_f_code[0] = Get_Bits(4);
    mpeg2_f_code[1] = Get_Bits(4);
    mpeg2_f_code[2] = Get_Bits(4);
    mpeg2_f_code[3] = Get_Bits(4);
    mpeg2_intra_dc_precision = Get_Bits(2);
    mpeg2_picture_structure = Get_Bits(2);
    mpeg2_top_field_first = Get_Bits(1);
    mpeg2_frame_pred_frame_dct = Get_Bits(1);
    mpeg2_concealment_motion_vectors = Get_Bits(1);
    mpeg2_ld->q_scale_type = Get_Bits(1);
    mpeg2_intra_vlc_format = Get_Bits(1);
    mpeg2_ld->alternate_scan = Get_Bits(1);
    mpeg2_repeat_first_field = Get_Bits(1);
    mpeg2_chroma_420_type = Get_Bits(1);
    mpeg2_progressive_frame = Get_Bits(1);
    mpeg2_composite_display_flag = Get_Bits(1);
    if (mpeg2_composite_display_flag != 0) {
        mpeg2_v_axis = Get_Bits(1);
        mpeg2_field_sequence = Get_Bits(3);
        mpeg2_sub_carrier = Get_Bits(1);
        mpeg2_burst_amplitude = Get_Bits(7);
        mpeg2_sub_carrier_phase = Get_Bits(8);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", picture_spatial_scalable_extension);
#ifdef SKIP_ASM
extern char str_picture_spatial_scalable_extension_first[];
extern char str_picture_spatial_scalable_extension_secon[];

// Reads an MPEG-2 picture spatial scalable extension header (as in the reference mpeg2decode's gethdr.c).
extern "C" void picture_spatial_scalable_extension(void)
{
    mpeg2_ld->pict_scal = 1;
    mpeg2_lower_layer_temporal_reference = Get_Bits(10);
    marker_bit(str_picture_spatial_scalable_extension_first);
    mpeg2_lower_layer_horizontal_offset = Get_Bits(0xF);
    if (mpeg2_lower_layer_horizontal_offset >= 0x4000) {
        mpeg2_lower_layer_horizontal_offset -= 0x8000;
    }
    marker_bit(str_picture_spatial_scalable_extension_secon);
    mpeg2_lower_layer_vertical_offset = Get_Bits(0xF);
    if (mpeg2_lower_layer_vertical_offset >= 0x4000) {
        mpeg2_lower_layer_vertical_offset -= 0x8000;
    }
    mpeg2_spatial_temporal_weight_code_table_index = Get_Bits(2);
    mpeg2_lower_layer_progressive_frame = Get_Bits(1);
    mpeg2_lower_layer_deinterlaced_field_select = Get_Bits(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", picture_temporal_scalable_extension);
#ifdef SKIP_ASM
extern int str_temporal_scalability_not_supported[];

// Reports that temporal scalability is unsupported (does nothing else).
extern "C" void picture_temporal_scalable_extension(void)
{
    Error(str_temporal_scalability_not_supported);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/gethdr", extra_bit_information);
#ifdef SKIP_ASM
// The parameter that our name for the symbol gives Get_Bits1 is not there: nothing passes it.
unsigned int Get_Bits1() __asm__("Get_Bits1__FPv");

// Skips the extra information bytes after a header and counts them.
extern "C" int extra_bit_information(void)
{
    int n = 0;
    while (Get_Bits1() != 0) {
        Flush_Buffer(8);
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", marker_bit__FPv);
#ifdef SKIP_ASM
// Reads one marker bit; the text naming it (the argument) is not used.
unsigned int marker_bit(void* self)
{
    return Get_Bits(1);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", user_data__FPv);
#ifdef SKIP_ASM
// Retail's symbol is mangled with a pointer argument, but neither this body nor next_start_code reads it.
// Skips MPEG user data by moving to the next start code.
void user_data(void)
{
    next_start_code();
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", copyright_extension);
#ifdef SKIP_ASM
extern char str_copyright_extension_first_marker_bit[];
extern char str_copyright_extension_second_marker_bit[];
extern char str_copyright_extension_third_marker_bit[];

// Reads an MPEG-2 copyright extension header into globals (as in the reference mpeg2decode's gethdr.c).
extern "C" void copyright_extension(void)
{
    mpeg2_copyright_flag = Get_Bits(1);
    mpeg2_copyright_identifier = Get_Bits(8);
    mpeg2_original_or_copy = Get_Bits(1);
    Get_Bits(7);
    marker_bit(str_copyright_extension_first_marker_bit);
    mpeg2_copyright_number_1 = Get_Bits(20);
    marker_bit(str_copyright_extension_second_marker_bit);
    mpeg2_copyright_number_2 = Get_Bits(22);
    marker_bit(str_copyright_extension_third_marker_bit);
    mpeg2_copyright_number_3 = Get_Bits(22);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/gethdr", Update_Temporal_Reference_Tacking_Data);
#ifdef SKIP_ASM
// Updates the true frame number from the picture's temporal reference, handling wraps.
extern "C" void Update_Temporal_Reference_Tacking_Data(void)
{
    if (mpeg2_ld != &mpeg2_base) {
        return;
    }
    int last;
    if (mpeg2_picture_coding_type != B_TYPE && mpeg2_temporal_reference != (last = mpeg2_temporal_reference_old)) {
        if (mpeg2_temporal_reference_wrap != 0) {
            mpeg2_temporal_reference_wrap = 0;
            Temporal_Reference_Base[0] += 0x400;
        }
        if (mpeg2_temporal_reference < last && Temporal_Reference_GOP_Reset[0] == 0) {
            mpeg2_temporal_reference_wrap = 1;
        }
        Temporal_Reference_GOP_Reset[0] = 0;
        mpeg2_temporal_reference_old = mpeg2_temporal_reference;
    }
    True_Framenum = Temporal_Reference_Base[0] + mpeg2_temporal_reference;
    if (mpeg2_temporal_reference_wrap != 0 && mpeg2_temporal_reference_old >= mpeg2_temporal_reference) {
        True_Framenum += 0x400;
    }
    True_Framenum_max = (True_Framenum_max < True_Framenum) ? True_Framenum : True_Framenum_max;
}
#endif
