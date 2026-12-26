#ifndef INPUT_INPUTPARSETEXT_H
#define INPUT_INPUTPARSETEXT_H

// The messages of the input map's parser and preprocessor. They are the game's texts, so only their names stand here.
extern char str_malformed_pre_processor_line[];
extern char str_Operator_plus_plus_not_defined[];
extern char str_Identifer_exceeds_64_characters[];
extern char str_Constant_exceeds_64_characters[];
extern char str_Malformed_floating_point_constant[];
extern char str_Unexpected_character_in_input_pct_c[];
extern char str_Expected_identifier_in_statement[];
extern char str_Button_name_used_as_identifier_pct_s[];
extern char str_Config_name_used_as_identifier_pct_s[];
extern char str_Duplicate_identifier_name_pct_s[];
extern char str_Expected_in_statement[]; // '='
extern char str_Expected_to_end_statement[]; // ';'
extern char str_Expected_in_expression_d[]; // ':'
extern char str_Expected_modifier_after_button[];
extern char str_Illegal_modifier_on_button_pct_s[];
extern char str_Recursive_identifier_definition[];
extern char str_Illegal_modifier_on_reference_pct_s[];
extern char str_Unexpected_identifier_pct_s[];
extern char str_Expected_in_expression[]; // ')'
extern char str_Expected_term_in_expression[];
extern char str_Expected_in_expression_b[]; // '('
extern char str_Expected_in_expression_c[]; // ','
extern char str_unknown_identifier_pct_s[];
extern char str_opcode_buffer_overflow[];
extern char str_failed_to_allocate_temporary_register[];
extern char str_branch_offset_overflow[];
extern char str_unexpected_EOF_in_comment[];

#endif /* INPUT_INPUTPARSETEXT_H */
