#include <tinypbrt/pch.h>

#include <tinypbrt/detail/parser_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/param_internal.h>

void tpbrt_element_free(tpbrt_element_t* const element) {
		if (element == TPBRT_NULL) { return; }

		switch (element->type) {
		case TPBRT_DIRECTIVE_FILM:
		case TPBRT_DIRECTIVE_CAMERA:
		case TPBRT_DIRECTIVE_SAMPLER:
		case TPBRT_DIRECTIVE_INTEGRATOR:
		case TPBRT_DIRECTIVE_ACCELERATOR:
		case TPBRT_DIRECTIVE_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_AREA_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_PIXEL_FILTER:
		case TPBRT_DIRECTIVE_MATERIAL:
		case TPBRT_DIRECTIVE_SHAPE:				  tpbrt_params_list_free(&element->as.generic_with_params.params); break;
		case TPBRT_DIRECTIVE_MAKE_NAMED_MEDIUM:	  tpbrt_params_list_free(&element->as.named_medium.params); break;
		case TPBRT_DIRECTIVE_ATTRIBUTE:			  tpbrt_params_list_free(&element->as.attribute.params); break;
		case TPBRT_DIRECTIVE_MAKE_NAMED_MATERIAL: tpbrt_params_list_free(&element->as.named_with_params.params); break;
		case TPBRT_DIRECTIVE_TEXTURE:			  tpbrt_params_list_free(&element->as.texture.params); break;
		default:								  break;
		}
}

tpbrt_error_t tpbrt_parser_init(tpbrt_parser_t* const parser, const tpbrt_string_t str) {
		if (parser == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	parser->ignore_unknown_directives = TPBRT_FALSE;
	parser->ignore_unknown_parameters = TPBRT_FALSE;
	return tpbrt_tokenizer_init(&parser->tokenizer, str);
}

/**
 * @brief Reads token.
 * @param parser Parser data.
 * @param out_token Output token.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_token(tpbrt_parser_t* const parser, tpbrt_token_t* const out_token) {
		if (parser == TPBRT_NULL || out_token == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (tpbrt_tokenizer_next(&parser->tokenizer, out_token) == TPBRT_FALSE) { return TPBRT_ERROR_END_OF_FILE; }
		if (tpbrt_token_is_valid(out_token) == TPBRT_FALSE) { return TPBRT_ERROR_INVALID_TOKEN; }
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads string token.
 * @param parser Parser data.
 * @param out_str Output string.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_string_token(tpbrt_parser_t* const parser, tpbrt_string_t* const out_str) {
		if (parser == TPBRT_NULL || out_str == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_token_t token;
	const tpbrt_error_t err = tpbrt_read_token(parser, &token);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_token_is_quoted_string(&token) == TPBRT_FALSE) { return TPBRT_ERROR_INVALID_STRING; }

		if (tpbrt_read_string_value(token.value, out_str) == TPBRT_FALSE) { return TPBRT_ERROR_INVALID_STRING; }
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads single token.
 * @param parser Parser data.
 * @param out_single Output single token value.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_single_token(tpbrt_parser_t* const parser, tpbrt_string_t* const out_single) {
		if (parser == TPBRT_NULL || out_single == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_token_t token;
	const tpbrt_error_t err = tpbrt_read_token(parser, &token);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_token_is_single(&token) == TPBRT_FALSE) { return TPBRT_ERROR_INVALID_TOKEN; }

	*out_single = token.value;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads float token.
 * @param parser Parser data.
 * @param out_f Output float value.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_float_token(tpbrt_parser_t* const parser, tpbrt_float_t* const out_f) {
		if (parser == TPBRT_NULL || out_f == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_string_t value;
	const tpbrt_error_t err = tpbrt_read_single_token(parser, &value);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (!tpbrt_read_float_value(value, out_f)) { return TPBRT_ERROR_PARSE_FLOAT; }
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads point token.
 * @param parser Parser data.
 * @param out_p Output point value.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_point_token(tpbrt_parser_t* const parser, tpbrt_point_t* const out_p) {
		if (parser == TPBRT_NULL || out_p == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		for (tpbrt_uint_t i = 0; i < 3; ++i) {
			const tpbrt_error_t err = tpbrt_read_float_token(parser, &out_p->v[i]);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads matrix token.
 * @param parser Parser data.
 * @param out_m Output matrix value.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_matrix_token(tpbrt_parser_t* const parser, tpbrt_mat4_t* const out_m) {
		if (parser == TPBRT_NULL || out_m == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	// NOLINTNEXTLINE(readability-magic-numbers)
		for (tpbrt_uint_t i = 0; i < 16u; ++i) {
			const tpbrt_error_t err = tpbrt_read_float_token(parser, &out_m->m[i]);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Skips brace token.
 * @param parser Parser data.
 * @param expect_open if TPBRT_TRUE expects open brace else expects close brace.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_UNEXPECTED_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_skip_brace_token(tpbrt_parser_t* const parser, const tpbrt_bool_t expect_open) {
		if (parser == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_token_t token;
	const tpbrt_error_t err = tpbrt_read_token(parser, &token);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (expect_open == TPBRT_TRUE && tpbrt_token_is_open_brace(&token) == TPBRT_FALSE) {
			return TPBRT_ERROR_UNEXPECTED_TOKEN;
		}
		if (expect_open == TPBRT_FALSE && tpbrt_token_is_close_brace(&token) == TPBRT_FALSE) {
			return TPBRT_ERROR_UNEXPECTED_TOKEN;
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads parameter token.
 * @param parser Parser data.
 * @param out_param Output parameter.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_UNEXPECTED_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_param_token(tpbrt_parser_t* const parser, tpbrt_param_t* const out_param) {
		if (parser == TPBRT_NULL || out_param == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_string_t type_and_name;
	tpbrt_error_t err = tpbrt_read_string_token(parser, &type_and_name);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_token_t value_tok;
	err = tpbrt_read_token(parser, &value_tok);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_size_t start_offset;
	tpbrt_size_t end_offset;

	tpbrt_param_value_type_t value_type = TPBRT_PARAM_VALUE_TYPE_SINGLE;

		if (tpbrt_token_is_open_brace(&value_tok) == TPBRT_TRUE) {
			start_offset = parser->tokenizer.offset;

				while (TPBRT_TRUE) {
					tpbrt_token_t inner;
					err = tpbrt_read_token(parser, &inner);
						if (err != TPBRT_ERROR_NONE) { return err; }

						if (tpbrt_token_is_close_brace(&inner) == TPBRT_TRUE) {
							end_offset = (tpbrt_size_t)(inner.value.data - parser->tokenizer.str.data);
							value_type = TPBRT_PARAM_VALUE_TYPE_ARRAY;
							break;
						}
						if (tpbrt_token_is_directive(&inner) == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }
				}
		}
		else {
			start_offset = (tpbrt_size_t)(value_tok.value.data - parser->tokenizer.str.data);
			end_offset	 = start_offset + value_tok.value.size;
		}

	tpbrt_string_t value_str = { .data = parser->tokenizer.str.data + start_offset, .size = end_offset - start_offset };
		if (value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY &&
			(value_str.size >= 2u && value_str.data[0] == '\"' && value_str.data[value_str.size - 1] == '\"')) {
			value_type = TPBRT_PARAM_VALUE_TYPE_STRING;
			value_str  = (tpbrt_string_t) { .data = value_str.data + 1u, .size = value_str.size - 2u };
		}

	return tpbrt_param_init(type_and_name, value_type, value_str, out_param);
}

/**
 * @brief Reads parameters list.
 * @param parser Parser data.
 * @param out_list Output parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_read_param_list_token(tpbrt_parser_t* const parser, tpbrt_params_list_t* const out_list) {
		if (parser == TPBRT_NULL || out_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_error_t err = tpbrt_params_list_init(out_list);
		if (err != TPBRT_ERROR_NONE) { return err; }

		while (TPBRT_TRUE) {
			tpbrt_token_t next_tok;
				if (tpbrt_tokenizer_peek(&parser->tokenizer, &next_tok) == TPBRT_FALSE) { break; }

				if (tpbrt_token_is_quoted_string(&next_tok) == TPBRT_FALSE) { break; }

			tpbrt_param_t param;
			err = tpbrt_read_param_token(parser, &param);
				// the value was already read, so an unknown type only drops this parameter
				if (err == TPBRT_ERROR_INVALID_PARAM_TYPE && parser->ignore_unknown_parameters == TPBRT_TRUE) { continue; }
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_params_list_free(out_list);
					return err;
				}

			err = tpbrt_params_list_append(out_list, &param);
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_params_list_free(out_list);
					return err;
				}
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads include and import directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_include_import(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_read_string_token(parser, &out_element->as.include_import.path);
}

/**
 * @brief Reads option directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_option(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_read_param_token(parser, &out_element->as.option.param);
}

/**
 * @brief Reads generic with params.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_generic_with_params(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_error_t err = tpbrt_read_string_token(parser, &out_element->as.generic_with_params.type_name);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_param_list_token(parser, &out_element->as.generic_with_params.params);
}

/**
 * @brief Reads named medium directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_named_medium(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_error_t err = tpbrt_read_string_token(parser, &out_element->as.named_medium.name);
		if (err != TPBRT_ERROR_NONE) { return err; }

	out_element->as.named_medium.type = TPBRT_EMPTY_STRING;

	tpbrt_token_t peek_token;
		if (tpbrt_tokenizer_peek(&parser->tokenizer, &peek_token) == TPBRT_TRUE &&
			tpbrt_token_is_quoted_string(&peek_token) == TPBRT_TRUE) {
			tpbrt_bool_t has_space = TPBRT_FALSE;
				for (tpbrt_size_t i = 0; i < peek_token.value.size; ++i) {
						if (peek_token.value.data[i] == ' ') {
							has_space = TPBRT_TRUE;
							break;
						}
				}

				if (has_space == TPBRT_FALSE) {
					err = tpbrt_read_string_token(parser, &out_element->as.named_medium.type);
						if (err != TPBRT_ERROR_NONE) { return err; }
				}
		}
	return tpbrt_read_param_list_token(parser, &out_element->as.named_medium.params);
}

/**
 * @brief Reads single string.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_single_string(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_read_string_token(parser, &out_element->as.single_string.type_name);
}

/**
 * @brief Reads single token.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_single_token(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_read_single_token(parser, &out_element->as.single_string.type_name);
}

/**
 * @brief Reads named entity.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_named_entity(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_read_string_token(parser, &out_element->as.named_entity.name);
}

/**
 * @brief Reads vector3.
 * @param parser Parser data.
 * @param out_element Output parsed element.s
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_vector3(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_read_point_token(parser, &out_element->as.vector3.v);
}

/**
 * @brief Reads rotate.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_rotate(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_error_t err = tpbrt_read_float_token(parser, &out_element->as.rotate.angle);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_point_token(parser, &out_element->as.rotate.v);
}

/**
 * @brief Reads look at directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_look_at(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_error_t err = tpbrt_read_point_token(parser, &out_element->as.look_at.eye);
		if (err != TPBRT_ERROR_NONE) { return err; }
	err = tpbrt_read_point_token(parser, &out_element->as.look_at.look_at);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_point_token(parser, &out_element->as.look_at.up);
}

/**
 * @brief Reads transform directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_transform(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_error_t err = tpbrt_skip_brace_token(parser, TPBRT_TRUE);
		if (err != TPBRT_ERROR_NONE) { return err; }
	err = tpbrt_read_matrix_token(parser, &out_element->as.transform.m);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_skip_brace_token(parser, TPBRT_FALSE);
}

/**
 * @brief Reads transform times directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_transform_times(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_error_t err = tpbrt_read_float_token(parser, &out_element->as.transform_times.start);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_float_token(parser, &out_element->as.transform_times.end);
}

/**
 * @brief Reads attribute directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_attribute(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_error_t err = tpbrt_read_string_token(parser, &out_element->as.attribute.target);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_param_list_token(parser, &out_element->as.attribute.params);
}

/**
 * @brief Reads named with params.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_named_with_params(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_error_t err = tpbrt_read_string_token(parser, &out_element->as.named_with_params.name);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_param_list_token(parser, &out_element->as.named_with_params.params);
}

/**
 * @brief Reads texture directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_texture(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_error_t err = tpbrt_read_string_token(parser, &out_element->as.texture.name);
		if (err != TPBRT_ERROR_NONE) { return err; }
	err = tpbrt_read_string_token(parser, &out_element->as.texture.type_name);
		if (err != TPBRT_ERROR_NONE) { return err; }
	err = tpbrt_read_string_token(parser, &out_element->as.texture.class_name);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_read_param_list_token(parser, &out_element->as.texture.params);
}

/**
 * @brief Reads medium interface directive.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_END_OF_FILE, TPBRT_ERROR_INVALID_STRING, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_medium_interface(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_error_t err = tpbrt_read_string_token(parser, &out_element->as.medium_interface.interior);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_token_t next;
		if (tpbrt_tokenizer_peek(&parser->tokenizer, &next) == TPBRT_TRUE && tpbrt_token_is_quoted_string(&next) == TPBRT_TRUE) {
			return tpbrt_read_string_token(parser, &out_element->as.medium_interface.exterior);
		}
	out_element->as.medium_interface.exterior = out_element->as.medium_interface.interior;
	return TPBRT_ERROR_NONE;
}

static tpbrt_error_t tpbrt_parser_read_directive(tpbrt_parser_t* parser, const tpbrt_token_t* token_ptr,
												 tpbrt_element_t* out_element);

/**
 * @brief Skips an unknown directive: everything up to the next known directive or the end of the file.
 * @param parser Parser data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_TOKEN, TPBRT_ERROR_NONE).
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_skip_unknown_directive(tpbrt_parser_t* const parser) {
	tpbrt_token_t next;
		while (tpbrt_tokenizer_peek(&parser->tokenizer, &next) == TPBRT_TRUE && tpbrt_token_is_directive(&next) == TPBRT_FALSE) {
			const tpbrt_error_t err = tpbrt_read_token(parser, &next);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Reads the next element.
 * @param parser Parser data.
 * @param out_element Output parsed element.
 * @param out_skipped Set to TPBRT_TRUE when an unknown directive or an Option with unknown parameter type was skipped.
 * @return Error code.
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_next_element(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element,
											   tpbrt_bool_t* const out_skipped) {
	*out_skipped = TPBRT_FALSE;

	tpbrt_token_t token;
	tpbrt_error_t err = tpbrt_read_token(parser, &token);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_token_is_directive(&token) == TPBRT_FALSE) {
				// a capitalized word is a directive this library does not know (other tokens are syntax errors)
				if (parser->ignore_unknown_directives == TPBRT_TRUE && tpbrt_token_is_single(&token) == TPBRT_TRUE &&
					token.value.size > 0u && token.value.data[0] >= 'A' && token.value.data[0] <= 'Z') {
					*out_skipped = TPBRT_TRUE;
					return tpbrt_parser_skip_unknown_directive(parser);
				}
			return TPBRT_ERROR_INVALID_DIRECTIVE;
		}

		if (token.directive == TPBRT_DIRECTIVE_OPTION) {
			out_element->type = token.directive;
			err				  = tpbrt_parser_read_option(parser, out_element);
				if (err == TPBRT_ERROR_INVALID_PARAM_TYPE && parser->ignore_unknown_parameters == TPBRT_TRUE) {
					*out_skipped = TPBRT_TRUE;
					return TPBRT_ERROR_NONE;
				}
			return err;
		}

	return tpbrt_parser_read_directive(parser, &token, out_element);
}

tpbrt_error_t tpbrt_parser_next(tpbrt_parser_t* const parser, tpbrt_element_t* const out_element) {
		if (parser == TPBRT_NULL || out_element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_bool_t skipped = TPBRT_TRUE;
	tpbrt_error_t err	 = TPBRT_ERROR_NONE;
		while (skipped == TPBRT_TRUE && err == TPBRT_ERROR_NONE) {
			err = tpbrt_parser_next_element(parser, out_element, &skipped);
		}
	return err;
}

/**
 * @brief Reads arguments of a known directive.
 * @param parser Parser data.
 * @param token_ptr Directive token.
 * @param out_element Output parsed element.
 * @return Error code.
 * @ingroup parser-private
 */
static tpbrt_error_t tpbrt_parser_read_directive(tpbrt_parser_t* const parser, const tpbrt_token_t* const token_ptr,
												 tpbrt_element_t* const out_element) {
	const tpbrt_token_t token = *token_ptr;

	out_element->type		  = token.directive;

		switch (token.directive) {
		case TPBRT_DIRECTIVE_INCLUDE:
			case TPBRT_DIRECTIVE_IMPORT: {
				return tpbrt_parser_read_include_import(parser, out_element);
			}

			case TPBRT_DIRECTIVE_OPTION: {
				return tpbrt_parser_read_option(parser, out_element);
			}

		case TPBRT_DIRECTIVE_FILM:
		case TPBRT_DIRECTIVE_CAMERA:
		case TPBRT_DIRECTIVE_SAMPLER:
		case TPBRT_DIRECTIVE_INTEGRATOR:
		case TPBRT_DIRECTIVE_ACCELERATOR:
		case TPBRT_DIRECTIVE_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_AREA_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_MATERIAL:
		case TPBRT_DIRECTIVE_PIXEL_FILTER:
			case TPBRT_DIRECTIVE_SHAPE:			{
				return tpbrt_parser_read_generic_with_params(parser, out_element);
			}
			case TPBRT_DIRECTIVE_MAKE_NAMED_MEDIUM: {
				return tpbrt_parser_read_named_medium(parser, out_element);
			}

			case TPBRT_DIRECTIVE_COLOR_SPACE: {
				return tpbrt_parser_read_single_string(parser, out_element);
			}
			case TPBRT_DIRECTIVE_ACTIVE_TRANSFORM: {
				return tpbrt_parser_read_single_token(parser, out_element);
			}

		case TPBRT_DIRECTIVE_COORDINATE_SYSTEM:
		case TPBRT_DIRECTIVE_COORD_SYS_TRANSFORM:
		case TPBRT_DIRECTIVE_NAMED_MATERIAL:
		case TPBRT_DIRECTIVE_OBJECT_BEGIN:
			case TPBRT_DIRECTIVE_OBJECT_INSTANCE: {
				return tpbrt_parser_read_named_entity(parser, out_element);
			}

		case TPBRT_DIRECTIVE_TRANSLATE:
			case TPBRT_DIRECTIVE_SCALE: {
				return tpbrt_parser_read_vector3(parser, out_element);
			}

			case TPBRT_DIRECTIVE_ROTATE: {
				return tpbrt_parser_read_rotate(parser, out_element);
			}

			case TPBRT_DIRECTIVE_LOOK_AT: {
				return tpbrt_parser_read_look_at(parser, out_element);
			}

		case TPBRT_DIRECTIVE_TRANSFORM:
			case TPBRT_DIRECTIVE_CONCAT_TRANSFORM: {
				return tpbrt_parser_read_transform(parser, out_element);
			}

			case TPBRT_DIRECTIVE_TRANSFORM_TIMES: {
				return tpbrt_parser_read_transform_times(parser, out_element);
			}

			case TPBRT_DIRECTIVE_ATTRIBUTE: {
				return tpbrt_parser_read_attribute(parser, out_element);
			}

			case TPBRT_DIRECTIVE_MAKE_NAMED_MATERIAL: {
				return tpbrt_parser_read_named_with_params(parser, out_element);
			}

			case TPBRT_DIRECTIVE_TEXTURE: {
				return tpbrt_parser_read_texture(parser, out_element);
			}

			case TPBRT_DIRECTIVE_MEDIUM_INTERFACE: {
				return tpbrt_parser_read_medium_interface(parser, out_element);
			}

		case TPBRT_DIRECTIVE_IDENTITY:
		case TPBRT_DIRECTIVE_REVERSE_ORIENTATION:
		case TPBRT_DIRECTIVE_WORLD_BEGIN:
		case TPBRT_DIRECTIVE_ATTRIBUTE_BEGIN:
		case TPBRT_DIRECTIVE_ATTRIBUTE_END:
		case TPBRT_DIRECTIVE_TRANSFORM_BEGIN:
		case TPBRT_DIRECTIVE_TRANSFORM_END:
			case TPBRT_DIRECTIVE_OBJECT_END:	  {
				return TPBRT_ERROR_NONE;
			}

			default: {
				return TPBRT_ERROR_INVALID_DIRECTIVE;
			}
		}
}
