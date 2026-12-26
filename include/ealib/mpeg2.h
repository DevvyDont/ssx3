#ifndef EALIB_MPEG2_H
#define EALIB_MPEG2_H

// The MPEG-2 header parser of the movies' codec: mpeg2decode (MPEG Software Simulation Group), gethdr.c and getbits.c.

#ifdef __cplusplus
extern "C" {
#endif
// mpeg2decode's globals, for the headers of a stream (the pictures are Sony's decoder's work). The library was built
// without small data, the units that see this with it: hence the section.
#define MPEG2_GLOBAL(type, name) extern type name __attribute__((section(".bss")))
struct layer_data;
MPEG2_GLOBAL(struct layer_data*, mpeg2_ld);   // the layer that is read: the base layer, or the enhancement's
MPEG2_GLOBAL(int, Chroma_Height);
MPEG2_GLOBAL(int, Chroma_Width);
MPEG2_GLOBAL(int, Coded_Picture_Height);
MPEG2_GLOBAL(int, Coded_Picture_Width);
MPEG2_GLOBAL(int, True_Framenum);
MPEG2_GLOBAL(int, True_Framenum_max);
MPEG2_GLOBAL(float, frame_rate);
MPEG2_GLOBAL(int, mpeg2_aspect_ratio_information);
MPEG2_GLOBAL(int, mpeg2_backward_f_code);
MPEG2_GLOBAL(float, mpeg2_bit_rate);
MPEG2_GLOBAL(int, mpeg2_bit_rate_value);
MPEG2_GLOBAL(int, mpeg2_broken_link);
MPEG2_GLOBAL(int, mpeg2_burst_amplitude);
MPEG2_GLOBAL(int, mpeg2_chroma_420_type);
MPEG2_GLOBAL(int, mpeg2_chroma_format);
MPEG2_GLOBAL(int, mpeg2_closed_gop);
MPEG2_GLOBAL(int, mpeg2_color_description);
MPEG2_GLOBAL(int, mpeg2_color_primaries);
MPEG2_GLOBAL(int, mpeg2_composite_display_flag);
MPEG2_GLOBAL(int, mpeg2_concealment_motion_vectors);
MPEG2_GLOBAL(int, mpeg2_constrained_parameters_flag);
MPEG2_GLOBAL(int, mpeg2_copyright_flag);
MPEG2_GLOBAL(int, mpeg2_copyright_identifier);
MPEG2_GLOBAL(int, mpeg2_copyright_number_1);
MPEG2_GLOBAL(int, mpeg2_copyright_number_2);
MPEG2_GLOBAL(int, mpeg2_copyright_number_3);
MPEG2_GLOBAL(int, mpeg2_display_horizontal_size);
MPEG2_GLOBAL(int, mpeg2_display_vertical_size);
MPEG2_GLOBAL(int, mpeg2_drop_flag);
MPEG2_GLOBAL(int, mpeg2_field_sequence);
MPEG2_GLOBAL(int, mpeg2_forward_f_code);
MPEG2_GLOBAL(int, mpeg2_frame);
MPEG2_GLOBAL(int, mpeg2_frame_pred_frame_dct);
MPEG2_GLOBAL(int, mpeg2_frame_rate_code);
MPEG2_GLOBAL(int, mpeg2_frame_rate_extension_d);
MPEG2_GLOBAL(int, mpeg2_frame_rate_extension_n);
MPEG2_GLOBAL(int, mpeg2_full_pel_backward_vector);
MPEG2_GLOBAL(int, mpeg2_full_pel_forward_vector);
MPEG2_GLOBAL(int, mpeg2_horizontal_size);
MPEG2_GLOBAL(int, mpeg2_horizontal_subsampling_factor_m);
MPEG2_GLOBAL(int, mpeg2_horizontal_subsampling_factor_n);
MPEG2_GLOBAL(int, mpeg2_hour);
MPEG2_GLOBAL(int, mpeg2_intra_dc_precision);
MPEG2_GLOBAL(int, mpeg2_intra_vlc_format);
MPEG2_GLOBAL(int, mpeg2_layer_id);
MPEG2_GLOBAL(int, mpeg2_level);
MPEG2_GLOBAL(int, mpeg2_low_delay);
MPEG2_GLOBAL(int, mpeg2_lower_layer_deinterlaced_field_select);
MPEG2_GLOBAL(int, mpeg2_lower_layer_horizontal_offset);
MPEG2_GLOBAL(int, mpeg2_lower_layer_prediction_horizontal_size);
MPEG2_GLOBAL(int, mpeg2_lower_layer_prediction_vertical_size);
MPEG2_GLOBAL(int, mpeg2_lower_layer_progressive_frame);
MPEG2_GLOBAL(int, mpeg2_lower_layer_temporal_reference);
MPEG2_GLOBAL(int, mpeg2_lower_layer_vertical_offset);
MPEG2_GLOBAL(int, mpeg2_matrix_coefficients);
MPEG2_GLOBAL(int, mpeg2_mb_height);
MPEG2_GLOBAL(int, mpeg2_mb_width);
MPEG2_GLOBAL(int, mpeg2_minute);
MPEG2_GLOBAL(int, mpeg2_original_or_copy);
MPEG2_GLOBAL(int, mpeg2_picture_coding_type);
MPEG2_GLOBAL(int, mpeg2_picture_structure);
MPEG2_GLOBAL(int, mpeg2_profile);
MPEG2_GLOBAL(int, mpeg2_profile_and_level_indication);
MPEG2_GLOBAL(int, mpeg2_progressive_frame);
MPEG2_GLOBAL(int, mpeg2_progressive_sequence);
MPEG2_GLOBAL(int, mpeg2_repeat_first_field);
MPEG2_GLOBAL(int, mpeg2_sec);
MPEG2_GLOBAL(int, mpeg2_spatial_temporal_weight_code_table_index);
MPEG2_GLOBAL(int, mpeg2_sub_carrier);
MPEG2_GLOBAL(int, mpeg2_sub_carrier_phase);
MPEG2_GLOBAL(int, mpeg2_temporal_reference);
MPEG2_GLOBAL(int, mpeg2_temporal_reference_old);
MPEG2_GLOBAL(int, mpeg2_temporal_reference_wrap);
MPEG2_GLOBAL(int, mpeg2_top_field_first);
MPEG2_GLOBAL(int, mpeg2_transfer_characteristics);
MPEG2_GLOBAL(int, mpeg2_v_axis);
MPEG2_GLOBAL(int, mpeg2_vbv_buffer_size);
MPEG2_GLOBAL(int, mpeg2_vbv_delay);
MPEG2_GLOBAL(int, mpeg2_vertical_size);
MPEG2_GLOBAL(int, mpeg2_vertical_subsampling_factor_m);
MPEG2_GLOBAL(int, mpeg2_vertical_subsampling_factor_n);
MPEG2_GLOBAL(int, mpeg2_video_format);
extern unsigned char Non_Linear_quantizer_scale[];
extern unsigned char mpeg2_default_intra_quantizer_matrix[];
extern int mpeg2_f_code[];
extern int mpeg2_frame_center_horizontal_offset[];
extern int mpeg2_frame_center_vertical_offset[];
extern float mpeg2_frame_rate_Table[];
extern unsigned char mpeg2_scan[];

int Get_Bits(int numBits);
unsigned int Get_Bits32();
void sequence_scalable_extension();
int extra_bit_information();
int MyStrCmpi(const char* lhs, const char* rhs);
unsigned int Show_Bits(int numBits);
void copyright_extension();
void extension_and_user_data();
void Flush_Buffer(int n);
void Flush_Buffer32();
void group_of_pictures_header();
void Initialize_Buffer(void* data);
void next_start_code();
void picture_coding_extension();
void picture_display_extension();
void picture_header();
void picture_spatial_scalable_extension();
void picture_temporal_scalable_extension();
void quant_matrix_extension();
void sequence_display_extension();
void sequence_extension();
void sequence_header();
void SkipWhiteSpace(char** pp, unsigned int* plen);
void Update_Temporal_Reference_Tacking_Data();
void user_data() __asm__("user_data__FPv");
#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
extern "C" bool Get_Hdr();
unsigned int Get_Bits1(void* self) __asm__("Get_Bits1__FPv");
#endif

#endif // EALIB_MPEG2_H
