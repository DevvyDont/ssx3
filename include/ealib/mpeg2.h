#ifndef EALIB_MPEG2_H
#define EALIB_MPEG2_H

// EA's library code around mpeg2.

#ifdef __cplusplus
extern "C" {
#endif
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
