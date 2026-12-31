#include <tinypbrt/pch.h>

#include <tinypbrt/detail/param_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/spectrum_convert_internal.h>
#include <tinypbrt/detail/texture_internal.h>

#pragma region PARAM

tpbrt_result_t tpbrt_param_type_from_string(const tpbrt_string_t type_str, tpbrt_param_type_t* const type_out) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_PARAM_TYPE_MAX_NUM] = {
		TPBRT_STRING_INIT("integer"),
		TPBRT_STRING_INIT("float"),
		TPBRT_STRING_INIT("point2"),
		TPBRT_STRING_INIT("vector2"),
		TPBRT_STRING_INIT("point3"),
		TPBRT_STRING_INIT("point"),
		TPBRT_STRING_INIT("vector3"),
		TPBRT_STRING_INIT("vector"),
		TPBRT_STRING_INIT("normal3"),
		TPBRT_STRING_INIT("normal"),
		TPBRT_STRING_INIT("spectrum"),
		TPBRT_STRING_INIT("rgb"),
		TPBRT_STRING_INIT("blackbody"),
		TPBRT_STRING_INIT("bool"),
		TPBRT_STRING_INIT("string"),
		TPBRT_STRING_INIT("texture"),
	};

		if (type_out == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_PARAM_TYPE; }

		for (tpbrt_param_type_t t = 0; t < TPBRT_PARAM_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type_out = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_PARAM_TYPE;
}

tpbrt_result_t tpbrt_param_init(const tpbrt_string_t declaration, const tpbrt_param_value_type_t value_type,
  const tpbrt_string_t value_str, tpbrt_param_t* const param) {
		if (param == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(param, sizeof(tpbrt_param_t));

		// declaration -> "type name"
		if (tpbrt_string_empty(declaration) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_PARAM_TYPE; }

	tpbrt_string_t token		  = declaration;
	const tpbrt_char_t* end		  = declaration.data + declaration.size;

	const tpbrt_string_t type_str = tpbrt_next_value(token.data, end);
		if (type_str.data == TPBRT_NULL || type_str.size == 0) { return TPBRT_ERROR_INVALID_PARAM_TYPE; }
	// type_str starts after the leading spaces
	token.data = type_str.data + type_str.size;

	tpbrt_param_type_t param_type;
	const tpbrt_result_t error = tpbrt_param_type_from_string(type_str, &param_type);
		if (error != TPBRT_SUCCESS) { return error; }

	const tpbrt_string_t name_str = tpbrt_next_value(token.data, end);
		if (name_str.data == TPBRT_NULL || name_str.size == 0) { return TPBRT_ERROR_INVALID_PARAM_NAME; }

	*param = (tpbrt_param_t) {
		.name		= name_str,
		.type		= param_type,
		.value_type = value_type,
		.value		= value_str,
		.used		= TPBRT_FALSE,
	};
	return TPBRT_SUCCESS;
}

tpbrt_bool_t tpbrt_param_is_string(const tpbrt_param_t* const param) {
		if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY) {
			return param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING ? TPBRT_TRUE : TPBRT_FALSE;
		}

	const tpbrt_string_t first = tpbrt_next_value(param->value.data, param->value.data + param->value.size);
	return first.data != TPBRT_NULL && first.size > 0u && first.data[0] == '"' ? TPBRT_TRUE : TPBRT_FALSE;
}

#pragma region STRING

tpbrt_result_t tpbrt_param_as_strings(const tpbrt_param_t* const param, tpbrt_string_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_SINGLE) {
			*out_vals = TPBRT_EMPTY_STRING_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	// one string without brackets, its value is already without the quotes
	const tpbrt_bool_t is_one = param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING ? TPBRT_TRUE : TPBRT_FALSE;
	const tpbrt_size_t count  = is_one == TPBRT_TRUE ? 1u : tpbrt_count_values(param->value);
	tpbrt_string_t token	  = param->value;
	const tpbrt_char_t* end	  = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_STRING_ARRAY;
			return TPBRT_SUCCESS;
		}

	out_vals->data = tpbrt_calloc(count, sizeof(tpbrt_string_t));
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count = count;

		if (is_one == TPBRT_TRUE) {
			const tpbrt_result_t res = tpbrt_string_copy_unescaped(&out_vals->data[0], param->value);
				if (res != TPBRT_SUCCESS) { tpbrt_string_array_free(out_vals); }
			return res;
		}

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
			tpbrt_string_t temp;
				if (tpbrt_read_string_value(token, &temp) == TPBRT_FALSE) {
					tpbrt_string_array_free(out_vals);
					return TPBRT_ERROR_PARSE_STRING;
				}
			const tpbrt_result_t res = tpbrt_string_copy_unescaped(&out_vals->data[idx], temp);
				if (res != TPBRT_SUCCESS) {
					tpbrt_string_array_free(out_vals);
					return res;
				}

			++idx;
			token.data += token.size;
		}
	// the values parsed, never more than counted
	out_vals->count = idx;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_strings_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_string_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_string_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_strings(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_string_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_string_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_string(const tpbrt_param_t* const param, tpbrt_string_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY && param->value_type != TPBRT_PARAM_VALUE_TYPE_STRING) {
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_ARRAY) {
			tpbrt_string_array_t strings;
			tpbrt_result_t res = tpbrt_param_as_strings_of_size(param, 1u, &strings);
				if (res != TPBRT_SUCCESS) { return res; }

			// tpbrt_param_as_strings() already unescaped the values, take the first one as it is
			*out_val		= strings.data[0];
			strings.data[0] = TPBRT_EMPTY_STRING;
			tpbrt_string_array_free(&strings);
			return res;
		}

	return tpbrt_string_copy_unescaped(out_val, param->value);
}

#pragma endregion

#pragma region BOOL

tpbrt_result_t tpbrt_param_as_bools(const tpbrt_param_t* const param, tpbrt_bool_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_BOOL_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	const tpbrt_size_t count = tpbrt_count_values(param->value);
	tpbrt_string_t token	 = param->value;
	const tpbrt_char_t* end	 = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_BOOL_ARRAY;
			return TPBRT_SUCCESS;
		}

	out_vals->data = tpbrt_malloc(sizeof(tpbrt_bool_t) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_bool_value(token, &out_vals->data[idx]) == TPBRT_FALSE) {
					tpbrt_bool_array_free(out_vals);
					return TPBRT_ERROR_PARSE_BOOL;
				}
			++idx;
			token.data += token.size;
		}
	// the values parsed, never more than counted
	out_vals->count = idx;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_bools_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_bool_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_bool_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_bools(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_bool_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_bool_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_bool(const tpbrt_param_t* const param, tpbrt_bool_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY && param->value_type != TPBRT_PARAM_VALUE_TYPE_SINGLE) {
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_ARRAY) {
			tpbrt_bool_array_t bools;
			const tpbrt_result_t res = tpbrt_param_as_bools_of_size(param, 1u, &bools);
				if (res != TPBRT_SUCCESS) { return res; }

			*out_val = bools.data[0];
			tpbrt_bool_array_free(&bools);
			return TPBRT_SUCCESS;
		}

	const tpbrt_string_t token = tpbrt_next_value(param->value.data, param->value.data + param->value.size);
		if (token.data == TPBRT_NULL) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }
		if (tpbrt_read_bool_value(token, out_val) == TPBRT_FALSE) { return TPBRT_ERROR_PARSE_BOOL; }
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region FLOAT

tpbrt_result_t tpbrt_param_as_floats(const tpbrt_param_t* const param, tpbrt_float_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_FLOAT_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	const tpbrt_size_t count = tpbrt_count_values(param->value);
	tpbrt_string_t token	 = param->value;
	const tpbrt_char_t* end	 = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_FLOAT_ARRAY;
			return TPBRT_SUCCESS;
		}

	out_vals->data = tpbrt_malloc(sizeof(tpbrt_float_t) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_float_value(token, &out_vals->data[idx]) == TPBRT_FALSE) {
					tpbrt_float_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			++idx;
			token.data += token.size;
		}
	// the values parsed, never more than counted
	out_vals->count = idx;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_floats_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_float_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_float_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_floats(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_float_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_float_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_float(const tpbrt_param_t* const param, tpbrt_float_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY && param->value_type != TPBRT_PARAM_VALUE_TYPE_SINGLE) {
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_ARRAY) {
			tpbrt_float_array_t floats;
			const tpbrt_result_t res = tpbrt_param_as_floats_of_size(param, 1u, &floats);
				if (res != TPBRT_SUCCESS) { return res; }

			*out_val = floats.data[0];
			tpbrt_float_array_free(&floats);
			return TPBRT_SUCCESS;
		}

	const tpbrt_string_t token = tpbrt_next_value(param->value.data, param->value.data + param->value.size);
		if (token.data == TPBRT_NULL) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }
		if (tpbrt_read_float_value(token, out_val) == TPBRT_FALSE) { return TPBRT_ERROR_PARSE_FLOAT; }
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region INT

tpbrt_result_t tpbrt_param_as_ints(const tpbrt_param_t* const param, tpbrt_int_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_INT_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	const tpbrt_size_t count = tpbrt_count_values(param->value);
	tpbrt_string_t token	 = param->value;
	const tpbrt_char_t* end	 = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_INT_ARRAY;
			return TPBRT_SUCCESS;
		}

	out_vals->data = tpbrt_malloc(sizeof(*out_vals->data) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_int_value(token, &out_vals->data[idx]) == TPBRT_FALSE) {
					tpbrt_int_array_free(out_vals);
					return TPBRT_ERROR_PARSE_INT;
				}
			++idx;
			token.data += token.size;
		}
	// the values parsed, never more than counted
	out_vals->count = idx;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_ints_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_int_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_int_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_ints(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_int_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_int_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_int(const tpbrt_param_t* const param, tpbrt_int_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY && param->value_type != TPBRT_PARAM_VALUE_TYPE_SINGLE) {
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_ARRAY) {
			tpbrt_int_array_t ints;
			const tpbrt_result_t res = tpbrt_param_as_ints_of_size(param, 1u, &ints);
				if (res != TPBRT_SUCCESS) { return res; }

			*out_val = ints.data[0];
			tpbrt_int_array_free(&ints);
			return TPBRT_SUCCESS;
		}

	const tpbrt_string_t token = tpbrt_next_value(param->value.data, param->value.data + param->value.size);
		if (token.data == TPBRT_NULL) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }
		if (tpbrt_read_int_value(token, out_val) == TPBRT_FALSE) { return TPBRT_ERROR_PARSE_INT; }
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region UINT

tpbrt_result_t tpbrt_param_as_uints(const tpbrt_param_t* const param, tpbrt_uint_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_UINT_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	const tpbrt_size_t count = tpbrt_count_values(param->value);
	tpbrt_string_t token	 = param->value;
	const tpbrt_char_t* end	 = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_UINT_ARRAY;
			return TPBRT_SUCCESS;
		}

	out_vals->data = tpbrt_malloc(sizeof(*out_vals->data) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_uint_value(token, &out_vals->data[idx]) == TPBRT_FALSE) {
					tpbrt_uint_array_free(out_vals);
					return TPBRT_ERROR_PARSE_UINT;
				}
			++idx;
			token.data += token.size;
		}
	// the values parsed, never more than counted
	out_vals->count = idx;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_uints_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_uint_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_uint_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_uints(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_uint_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_uint_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_uint(const tpbrt_param_t* const param, tpbrt_uint_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY && param->value_type != TPBRT_PARAM_VALUE_TYPE_SINGLE) {
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_ARRAY) {
			tpbrt_uint_array_t uints;
			const tpbrt_result_t res = tpbrt_param_as_uints_of_size(param, 1u, &uints);
				if (res != TPBRT_SUCCESS) { return res; }

			*out_val = uints.data[0];
			tpbrt_uint_array_free(&uints);
			return TPBRT_SUCCESS;
		}

	const tpbrt_string_t token = tpbrt_next_value(param->value.data, param->value.data + param->value.size);
		if (token.data == TPBRT_NULL) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }
		if (tpbrt_read_uint_value(token, out_val) == TPBRT_FALSE) { return TPBRT_ERROR_PARSE_UINT; }
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region RGB

tpbrt_result_t tpbrt_param_as_rgbs(const tpbrt_param_t* const param, tpbrt_rgb_array_t* const out_vals) {
	return tpbrt_param_as_vec3s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_rgbs_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_rgb_array_t* const out_vals) {
	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_rgb(const tpbrt_param_t* const param, tpbrt_rgb_t* const out_val) {
	return tpbrt_param_as_vec3(param, out_val);
}

#pragma endregion

#pragma region WAVELENGTH

tpbrt_result_t tpbrt_param_as_wavelengths(const tpbrt_param_t* const param, tpbrt_wavelength_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_WAVELENGTHS_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	tpbrt_size_t count		= tpbrt_count_values(param->value);
	tpbrt_string_t token	= param->value;
	const tpbrt_char_t* end = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_WAVELENGTHS_ARRAY;
			return TPBRT_SUCCESS;
		}

		if (count % 2 != 0) {
			*out_vals = TPBRT_EMPTY_WAVELENGTHS_ARRAY;
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}

	count /= 2;

	out_vals->data = tpbrt_malloc(sizeof(tpbrt_wavelength_t) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_float_value(token, &out_vals->data[idx].wavelength) == TPBRT_FALSE) {
					tpbrt_wavelength_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			token = tpbrt_next_value(token.data, end);
				if (tpbrt_read_float_value(token, &out_vals->data[idx].value) == TPBRT_FALSE) {
					tpbrt_wavelength_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			++idx;
		}
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_wavelengths_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_wavelength_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_wavelength_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_wavelengths(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_wavelength_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_wavelength_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region SPECTRUM

/**
 * @brief Converts the color of a spectrum parameter to the color space of the object which uses it. Reflectances and other
 * unitless values are relative to the white of their color space, emission has the color of this white.
 * @ingroup param-private
 */
static tpbrt_rgb_t tpbrt_param_convert_rgb(const tpbrt_param_t* const param, const tpbrt_rgb_t rgb) {
	static const tpbrt_string_t EMISSION_NAMES[] = { TPBRT_STRING_INIT("L"), TPBRT_STRING_INIT("I"), TPBRT_STRING_INIT("Le") };
	tpbrt_bool_t keep_white						 = TPBRT_TRUE;
		for (tpbrt_size_t i = 0u; i < sizeof(EMISSION_NAMES) / sizeof(EMISSION_NAMES[0]); ++i) {
				if (tpbrt_string_equals(param->name, EMISSION_NAMES[i]) == TPBRT_TRUE) { keep_white = TPBRT_FALSE; }
		}
	tpbrt_color_conversion_t conversion;
	tpbrt_color_conversion_init(param->color_space, param->target_color_space, keep_white, &conversion);
	return tpbrt_color_conversion_apply(&conversion, rgb);
}

tpbrt_result_t tpbrt_param_as_spectrum(const tpbrt_param_t* const param, tpbrt_spectrum_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		switch (param->type) {
			case TPBRT_PARAM_TYPE_RGB: {
				out_val->type			 = TPBRT_SPECTRUM_TYPE_RGB;
				const tpbrt_result_t res = tpbrt_param_as_rgb(param, &out_val->as.rgb);
					if (res != TPBRT_SUCCESS) { return res; }

				const tpbrt_rgb_t rgb = out_val->as.rgb;
					if (rgb.r < 0.0f || rgb.g < 0.0f || rgb.b < 0.0f) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
				// a color outside of the gamut of the other color space gets a negative component
				out_val->as.rgb = tpbrt_param_convert_rgb(param, rgb);
				return TPBRT_SUCCESS;
			}
			case TPBRT_PARAM_TYPE_BLACKBODY: {
				out_val->type = TPBRT_SPECTRUM_TYPE_BLACKBODY;
				return tpbrt_param_as_float(param, &out_val->as.blackbody);
			}
			case TPBRT_PARAM_TYPE_FLOAT: {
				out_val->type = TPBRT_SPECTRUM_TYPE_CONSTANT;
				return tpbrt_param_as_float(param, &out_val->as.constant);
			}
			case TPBRT_PARAM_TYPE_SPECTRUM: {
					if (tpbrt_param_is_string(param) == TPBRT_FALSE) {
						out_val->type = TPBRT_SPECTRUM_TYPE_WAVELENGTHS;
						return tpbrt_param_as_wavelengths(param, &out_val->as.wavelengths);
					}

				// name of a builtin spectrum or of a file
				tpbrt_string_t name;
				const tpbrt_result_t res = tpbrt_param_as_string(param, &name);
					if (res != TPBRT_SUCCESS) { return res; }

				tpbrt_spectrum_builtin_t builtin = TPBRT_SPECTRUM_BUILTIN_MAX_NUM + 1;
					if (tpbrt_spectrum_builtin_from_string(name, &builtin) == TPBRT_SUCCESS) {
						tpbrt_string_free(&name);
						out_val->type		= TPBRT_SPECTRUM_TYPE_BUILTIN;
						out_val->as.builtin = builtin;
						return TPBRT_SUCCESS;
					}

				out_val->type		  = TPBRT_SPECTRUM_TYPE_FILE;
				out_val->as.file_name = name;
				return TPBRT_SUCCESS;
			}
			default: {
				return TPBRT_ERROR_INVALID_PARAM_TYPE;
			}
		}
}

#pragma endregion

#pragma region VEC2

tpbrt_result_t tpbrt_param_as_vec2s(const tpbrt_param_t* const param, tpbrt_vec2_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_VEC2_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	tpbrt_size_t count		= tpbrt_count_values(param->value);
	tpbrt_string_t token	= param->value;
	const tpbrt_char_t* end = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_VEC2_ARRAY;
			return TPBRT_SUCCESS;
		}

		if (count % 2 != 0) {
			*out_vals = TPBRT_EMPTY_VEC2_ARRAY;
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}

	count /= 2;

	out_vals->data = tpbrt_malloc(sizeof(tpbrt_vec2_t) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_float_value(token, &out_vals->data[idx].x) == TPBRT_FALSE) {
					tpbrt_vec2_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			token = tpbrt_next_value(token.data, end);
				if (tpbrt_read_float_value(token, &out_vals->data[idx].y) == TPBRT_FALSE) {
					tpbrt_vec2_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			++idx;
		}
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_vec2s_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_vec2_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_vec2_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_vec2s(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_vec2_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_vec2_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_vec2(const tpbrt_param_t* const param, tpbrt_vec2_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_float_array_t floats;
	const tpbrt_result_t res = tpbrt_param_as_floats_of_size(param, 2u, &floats);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_memory_copy(out_val->v, floats.data, sizeof(tpbrt_float_t) * 2u);
	tpbrt_float_array_free(&floats);
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_point2s(const tpbrt_param_t* const param, tpbrt_point2_array_t* const out_vals) {
	return tpbrt_param_as_vec2s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_point2s_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_point2_array_t* const out_vals) {
	return tpbrt_param_as_vec2s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_point2(const tpbrt_param_t* const param, tpbrt_point2_t* const out_val) {
	return tpbrt_param_as_vec2(param, out_val);
}

#pragma endregion

#pragma region VEC3

tpbrt_result_t tpbrt_param_as_vec3s(const tpbrt_param_t* const param, tpbrt_vec3_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) {
			*out_vals = TPBRT_EMPTY_VEC3_ARRAY;
			return TPBRT_ERROR_INVALID_OBJECT_TYPE;
		}

	tpbrt_size_t count		= tpbrt_count_values(param->value);
	tpbrt_string_t token	= param->value;
	const tpbrt_char_t* end = param->value.data + param->value.size;

		if (count == 0) {
			*out_vals = TPBRT_EMPTY_VEC3_ARRAY;
			return TPBRT_SUCCESS;
		}

		if (count % 3 != 0) {
			*out_vals = TPBRT_EMPTY_VEC3_ARRAY;
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}

	count /= 3;

	out_vals->data = tpbrt_malloc(sizeof(tpbrt_vec3_t) * count);
		if (out_vals->data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	out_vals->count	 = count;

	token.data		 = param->value.data;
	tpbrt_size_t idx = 0;
		while (idx < count && (token = tpbrt_next_value(token.data, end)).data != TPBRT_NULL) {
				if (tpbrt_read_float_value(token, &out_vals->data[idx].x) == TPBRT_FALSE) {
					tpbrt_vec3_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			token = tpbrt_next_value(token.data, end);
				if (tpbrt_read_float_value(token, &out_vals->data[idx].y) == TPBRT_FALSE) {
					tpbrt_vec3_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			token = tpbrt_next_value(token.data, end);
				if (tpbrt_read_float_value(token, &out_vals->data[idx].z) == TPBRT_FALSE) {
					tpbrt_vec3_array_free(out_vals);
					return TPBRT_ERROR_PARSE_FLOAT;
				}
			token.data += token.size;

			++idx;
		}
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_vec3s_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_vec3_array_t* const out_vals) {
		if (param == TPBRT_NULL || out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_vec3_array_t values;
	const tpbrt_result_t res = tpbrt_param_as_vec3s(param, &values);
		if (res != TPBRT_SUCCESS) { return res; }

		if (values.count < desired_size) {
				if (values.data != TPBRT_NULL) { tpbrt_vec3_array_free(&values); }
			return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER;
		}

		if (values.count > desired_size) {
			tpbrt_vec3_array_free(&values);
			return TPBRT_ERROR_TOO_MANY_VALUES;
		}

	*out_vals = values;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_vec3(const tpbrt_param_t* const param, tpbrt_vec3_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_float_array_t floats;
	const tpbrt_result_t res = tpbrt_param_as_floats_of_size(param, 3u, &floats);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_memory_copy(out_val->v, floats.data, sizeof(tpbrt_float_t) * 3u);
	tpbrt_float_array_free(&floats);
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_param_as_vecs(const tpbrt_param_t* const param, tpbrt_vec_array_t* const out_vals) {
	return tpbrt_param_as_vec3s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_vecs_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_vec_array_t* const out_vals) {
	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_vec(const tpbrt_param_t* const param, tpbrt_vec_t* const out_val) {
	return tpbrt_param_as_vec3(param, out_val);
}

tpbrt_result_t tpbrt_param_as_point3s(const tpbrt_param_t* const param, tpbrt_point3_array_t* const out_vals) {
	return tpbrt_param_as_vec3s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_point3s_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_point3_array_t* const out_vals) {
	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_point3(const tpbrt_param_t* const param, tpbrt_point3_t* const out_val) {
	return tpbrt_param_as_vec3(param, out_val);
}

tpbrt_result_t tpbrt_param_as_points(const tpbrt_param_t* const param, tpbrt_point_array_t* const out_vals) {
	return tpbrt_param_as_point3s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_points_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_point_array_t* const out_vals) {
	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_point(const tpbrt_param_t* const param, tpbrt_point_t* const out_val) {
	return tpbrt_param_as_point3(param, out_val);
}

tpbrt_result_t tpbrt_param_as_normal3s(const tpbrt_param_t* const param, tpbrt_normal3_array_t* const out_vals) {
	return tpbrt_param_as_vec3s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_normal3s_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_normal3_array_t* const out_vals) {
	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_normal3(const tpbrt_param_t* const param, tpbrt_normal3_t* const out_val) {
	return tpbrt_param_as_vec3(param, out_val);
}

tpbrt_result_t tpbrt_param_as_normals(const tpbrt_param_t* const param, tpbrt_normal_array_t* const out_vals) {
	return tpbrt_param_as_normal3s(param, out_vals);
}

tpbrt_result_t tpbrt_param_as_normals_of_size(const tpbrt_param_t* const param, const tpbrt_size_t desired_size,
  tpbrt_normal_array_t* const out_vals) {
	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_param_as_normal(const tpbrt_param_t* const param, tpbrt_normal_t* const out_val) {
	return tpbrt_param_as_normal3(param, out_val);
}

#pragma endregion

#pragma region TEXTURE

tpbrt_result_t tpbrt_param_as_texture(const tpbrt_param_t* const param, const tpbrt_textures_list_t* const textures_list,
  tpbrt_texture_handle_t* const out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		switch (param->type) {
		case TPBRT_PARAM_TYPE_BLACKBODY:
		case TPBRT_PARAM_TYPE_SPECTRUM:
		case TPBRT_PARAM_TYPE_RGB:
			case TPBRT_PARAM_TYPE_FLOAT: {
				const tpbrt_result_t res = tpbrt_param_as_spectrum(param, &out_val->as.spectrum);
					if (res != TPBRT_SUCCESS) {
						*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
						return res;
					}
				out_val->value_type = TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM;
				return TPBRT_SUCCESS;
			}
		case TPBRT_PARAM_TYPE_STRING:
			case TPBRT_PARAM_TYPE_TEXTURE: {
				tpbrt_string_t temp_string = TPBRT_EMPTY_STRING;
				tpbrt_result_t res		   = tpbrt_param_as_string(param, &temp_string);
					if (res != TPBRT_SUCCESS) {
						*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
						return res;
					}
				// no textures list: textures are skipped (TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES), references become invalid
					if (textures_list == TPBRT_NULL) {
						tpbrt_string_free(&temp_string);
						*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
						return TPBRT_SUCCESS;
					}
				res = tpbrt_textures_list_get_handle(textures_list, temp_string, out_val);
				tpbrt_string_free(&temp_string);
				return res;
			}
			default: {
				return TPBRT_ERROR_INVALID_PARAM_TYPE;
			}
		}
}

tpbrt_result_t tpbrt_param_as_texture_of_type(const tpbrt_param_t* const param, const tpbrt_textures_list_t* const textures_list,
  const tpbrt_texture_type_t texture_type, tpbrt_texture_handle_t* out_val) {
		if (param == TPBRT_NULL || out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		switch (param->type) {
		case TPBRT_PARAM_TYPE_BLACKBODY:
		case TPBRT_PARAM_TYPE_SPECTRUM:
			case TPBRT_PARAM_TYPE_RGB:	 {
					if (texture_type != TPBRT_TEXTURE_TYPE_SPECTRUM) { return TPBRT_ERROR_INVALID_TEXTURE_TYPE; }
			}
			/* fall through */
			case TPBRT_PARAM_TYPE_FLOAT: {
				const tpbrt_result_t res = tpbrt_param_as_spectrum(param, &out_val->as.spectrum);
					if (res != TPBRT_SUCCESS) {
						*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
						return res;
					}
				out_val->value_type = TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM;
				return TPBRT_SUCCESS;
			}
		case TPBRT_PARAM_TYPE_STRING:
			case TPBRT_PARAM_TYPE_TEXTURE: {
				tpbrt_string_t temp_string = TPBRT_EMPTY_STRING;
				tpbrt_result_t res		   = tpbrt_param_as_string(param, &temp_string);
					if (res != TPBRT_SUCCESS) {
						*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
						return res;
					}
				// no textures list: textures are skipped (TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES), references become invalid
					if (textures_list == TPBRT_NULL) {
						tpbrt_string_free(&temp_string);
						*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
						return TPBRT_SUCCESS;
					}
				res = tpbrt_textures_list_get_handle_with_type(textures_list, temp_string, texture_type, out_val);
				tpbrt_string_free(&temp_string);
				return res;
			}
			default: {
				return TPBRT_ERROR_INVALID_PARAM_TYPE;
			}
		}
}

#pragma endregion

#pragma endregion

#pragma region PARAMS_LIST
/**
 * @brief Initializes empty parameters list with type conversion.
 * @ingroup param-private
 */
#define TPBRT_EMPTY_PARAMS_LIST (tpbrt_params_list_t) { .params = TPBRT_NULL, .count = 0, .capacity = 0 }

tpbrt_result_t tpbrt_params_list_init(tpbrt_params_list_t* const params_list) {
		if (params_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*params_list = TPBRT_EMPTY_PARAMS_LIST;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_params_list_reserve(tpbrt_params_list_t* const params_list, const tpbrt_size_t new_capacity) {
		if (params_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (params_list->capacity >= new_capacity) { return TPBRT_SUCCESS; }

	tpbrt_param_t* new_list = tpbrt_realloc(params_list->params, sizeof(tpbrt_param_t) * new_capacity);
		if (new_list == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	*params_list = (tpbrt_params_list_t) { .params = new_list, .count = params_list->count, .capacity = new_capacity };
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_params_list_resize(tpbrt_params_list_t* const params_list, const tpbrt_size_t new_size) {
		if (params_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_param_t* new_list = tpbrt_realloc(params_list->params, sizeof(tpbrt_param_t) * new_size);
		if (new_list == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	*params_list = (tpbrt_params_list_t) { .params = new_list, .count = new_size, .capacity = new_size };
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_params_list_append(tpbrt_params_list_t* const params_list, const tpbrt_param_t* const param) {
		if (param == TPBRT_NULL || params_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_result_t res = tpbrt_params_list_reserve(params_list, params_list->count + 1);
		if (res != TPBRT_SUCCESS) { return res; }

	params_list->params[params_list->count] = *param;
	++params_list->count;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_params_list_extend(tpbrt_params_list_t* const dst_params_list,
  const tpbrt_params_list_t* const src_params_list) {
		if (dst_params_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_result_t reserve_err =
	  tpbrt_params_list_reserve(dst_params_list, dst_params_list->count + src_params_list->count);
		if (reserve_err != TPBRT_SUCCESS) { return reserve_err; }

		for (tpbrt_size_t i = 0; i < src_params_list->count; i++) {
			tpbrt_param_t* existing;
				if (tpbrt_params_list_get(dst_params_list, src_params_list->params[i].name, &existing) == TPBRT_SUCCESS) {
					*existing = src_params_list->params[i];
					continue;
				}

			const tpbrt_result_t res = tpbrt_params_list_append(dst_params_list, &src_params_list->params[i]);
				if (res != TPBRT_SUCCESS) { return res; }
		}
	return TPBRT_SUCCESS;
}

void tpbrt_params_list_set_color_space(const tpbrt_params_list_t* const params_list, const tpbrt_color_space_t color_space) {
		for (tpbrt_size_t i = 0u; i < params_list->count; ++i) { params_list->params[i].color_space = color_space; }
}

tpbrt_result_t tpbrt_params_list_extend_missing(tpbrt_params_list_t* const dst_params_list,
  const tpbrt_params_list_t* const src_params_list, const tpbrt_color_space_t color_space) {
		if (dst_params_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_result_t reserve_err =
	  tpbrt_params_list_reserve(dst_params_list, dst_params_list->count + src_params_list->count);
		if (reserve_err != TPBRT_SUCCESS) { return reserve_err; }

		for (tpbrt_size_t i = 0; i < src_params_list->count; i++) {
			tpbrt_param_t* existing;
				if (tpbrt_params_list_get(dst_params_list, src_params_list->params[i].name, &existing) == TPBRT_SUCCESS) {
					continue;
				}

			const tpbrt_result_t res = tpbrt_params_list_append(dst_params_list, &src_params_list->params[i]);
				if (res != TPBRT_SUCCESS) { return res; }
			tpbrt_param_t* const added = &dst_params_list->params[dst_params_list->count - 1u];
			added->used				   = TPBRT_TRUE;
			added->target_color_space  = color_space;
		}
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_params_list_get(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_param_t** const param) {
		if (param == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(param_name) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_PARAM_NAME; }

		// the last one of a repeated parameter, like in pbrt-v4
		for (tpbrt_size_t i = params_list->count; i > 0u; --i) {
				if (tpbrt_string_equals(params_list->params[i - 1u].name, param_name) == TPBRT_TRUE) {
					*param = &params_list->params[i - 1u];
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_NOT_FOUND;
}

tpbrt_result_t tpbrt_params_list_get_const(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_param_t** const param) {
	tpbrt_param_t* non_const_param = TPBRT_NULL;
	const tpbrt_result_t res	   = tpbrt_params_list_get(params_list, param_name, &non_const_param);
	*param						   = (const tpbrt_param_t*)non_const_param;
	return res;
}

void tpbrt_params_list_mark_used(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name) {
	tpbrt_param_t* param;
		if (tpbrt_params_list_get(params_list, param_name, &param) == TPBRT_SUCCESS) { param->used = TPBRT_TRUE; }
}

/**
 * @brief Checks if a used parameter has the same name and type as given one.
 * @ingroup param-private
 */
static tpbrt_bool_t tpbrt_params_list_is_repeated(const tpbrt_params_list_t* const params_list,
  const tpbrt_param_t* const param) {
		for (tpbrt_size_t i = 0u; i < params_list->count; ++i) {
			const tpbrt_param_t* const other = &params_list->params[i];
				if (other->used == TPBRT_TRUE && other->type == param->type &&
					tpbrt_string_equals(other->name, param->name) == TPBRT_TRUE) {
					return TPBRT_TRUE;
				}
		}
	return TPBRT_FALSE;
}

tpbrt_result_t tpbrt_params_list_check_used(const tpbrt_params_list_t* const params_list) {
		for (tpbrt_size_t i = 0u; i < params_list->count; ++i) {
			const tpbrt_param_t* const param = &params_list->params[i];
				if (param->used == TPBRT_FALSE && tpbrt_params_list_is_repeated(params_list, param) == TPBRT_FALSE) {
					return TPBRT_ERROR_UNUSED_PARAMETER;
				}
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Calculates parameter type bit.
 * @param type Parameter type.
 * @ingroup param-private
 */
#define TPBRT_PARAM_BIT(type) (1u << (type))

/**
 * @brief Parameters types groups bitmasks.
 * @ingroup param-private
 */
enum {
	/// @brief String types bitmask.
	TPBRT_PARAM_TYPES_STRING	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_STRING),
	/// @brief Bool types bitmask.
	TPBRT_PARAM_TYPES_BOOL		  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_BOOL),
	/// @brief Float types bitmask.
	TPBRT_PARAM_TYPES_FLOAT		  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_FLOAT),
	/// @brief Int types bitmask.
	TPBRT_PARAM_TYPES_INTEGER	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_INTEGER),
	/// @brief Point2 types bitmask.
	TPBRT_PARAM_TYPES_POINT2	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_POINT2),
	/// @brief Vector2 types bitmask.
	TPBRT_PARAM_TYPES_VECTOR2	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_VECTOR2),
	/// @brief Vec2 types bitmask.
	TPBRT_PARAM_TYPES_VEC2		  = TPBRT_PARAM_TYPES_POINT2 | TPBRT_PARAM_TYPES_VECTOR2,
	/// @brief Point3 types bitmask.
	TPBRT_PARAM_TYPES_POINT3	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_POINT3) | TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_POINT),
	/// @brief Vector3 types bitmask.
	TPBRT_PARAM_TYPES_VECTOR3	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_VECTOR3) | TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_VECTOR),
	/// @brief Normal3 types bitmask.
	TPBRT_PARAM_TYPES_NORMAL3	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_NORMAL3) | TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_NORMAL),
	/// @brief Rgb types bitmask.
	TPBRT_PARAM_TYPES_RGB		  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_RGB),
	/// @brief Vec3 types bitmask.
	TPBRT_PARAM_TYPES_VEC3		  = TPBRT_PARAM_TYPES_POINT3 | TPBRT_PARAM_TYPES_VECTOR3 | TPBRT_PARAM_TYPES_NORMAL3,
	/// @brief Wavelengths types bitmask.
	TPBRT_PARAM_TYPES_WAVELENGTHS = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_SPECTRUM),
	/// @brief Spectrum types bitmask.
	TPBRT_PARAM_TYPES_SPECTRUM	  = TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_SPECTRUM) | TPBRT_PARAM_TYPES_RGB |
	  TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_BLACKBODY) | TPBRT_PARAM_TYPES_FLOAT,
	/// @brief Texture types bitmask.
	TPBRT_PARAM_TYPES_TEXTURE = TPBRT_PARAM_TYPES_SPECTRUM | TPBRT_PARAM_BIT(TPBRT_PARAM_TYPE_TEXTURE) | TPBRT_PARAM_TYPES_STRING,
};

#undef TPBRT_PARAM_BIT

/**
 * @brief Finds parameter of accepted type in parameters list.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted types' bitmask.
 * @param param Output parameter.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 * @ingroup param-private
 */
static tpbrt_result_t tpbrt_params_list_find(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_uint_t accepted_types, const tpbrt_param_t** const param) {
	tpbrt_param_t* found	 = TPBRT_NULL;
	const tpbrt_result_t res = tpbrt_params_list_get(params_list, param_name, &found);
	*param					 = found;
		if (res != TPBRT_SUCCESS) { return res; }
	found->used = TPBRT_TRUE;

		if (((accepted_types >> (tpbrt_uint_t)(*param)->type) & 1u) == 0u) {
			*param = TPBRT_NULL;
			return TPBRT_ERROR_PARAM_TYPE_MISMATCH;
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Returns parameter from list as vec3s array with type check.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted vec3 types.
 * @param out_vals Output vec3s array.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 * @ingroup param-private
 */
static tpbrt_result_t tpbrt_params_list_get_vec3s_typed(const tpbrt_params_list_t* params_list, tpbrt_string_t param_name,
  tpbrt_uint_t accepted_types, tpbrt_vec3_array_t* out_vals);
/**
 * @brief Returns parameter from list as vec3s array of desired size with type check.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted vec3 types.
 * @param desired_size Array desired size.
 * @param out_vals Output vec3s array of desired size.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 * @ingroup param-private
 */
static tpbrt_result_t tpbrt_params_list_get_vec3s_of_size_typed(const tpbrt_params_list_t* params_list, tpbrt_string_t param_name,
  tpbrt_uint_t accepted_types, tpbrt_size_t desired_size, tpbrt_vec3_array_t* out_vals);
/**
 * @brief Returns parameter from list as single vec3 with type check.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted vec3 types.
 * @param default_val Default vec3 value.
 * @param out_val Output vec3 value.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 * @ingroup param-private
 */
static tpbrt_result_t tpbrt_params_list_get_vec3_typed(const tpbrt_params_list_t* params_list, tpbrt_string_t param_name,
  tpbrt_uint_t accepted_types, tpbrt_vec3_t default_val, tpbrt_vec3_t* out_val);

void tpbrt_params_list_free(tpbrt_params_list_t* const params_list) {
		if (params_list == TPBRT_NULL || params_list->params == TPBRT_NULL) { return; }

	tpbrt_free(params_list->params);
	*params_list = TPBRT_EMPTY_PARAMS_LIST;
}

tpbrt_bool_t tpbrt_params_list_empty(const tpbrt_params_list_t* const params_list) {
	return params_list->params == TPBRT_NULL || params_list->count == 0 ? TPBRT_TRUE : TPBRT_FALSE;
}

#pragma region STRING

tpbrt_result_t tpbrt_params_list_get_strings(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_string_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_STRING, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_STRING_ARRAY;
			return res;
		}

	return tpbrt_param_as_strings(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_strings_of_size(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_size_t desired_size, tpbrt_string_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_STRING, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_STRING_ARRAY;
			return res;
		}

	return tpbrt_param_as_strings_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_string(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_string_t default_val, tpbrt_string_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_STRING, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) { return tpbrt_string_copy(out_val, default_val); }

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_EMPTY_STRING;
			return res;
		}

	return tpbrt_param_as_string(param, out_val);
}

tpbrt_result_t tpbrt_params_list_get_string_required(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, tpbrt_string_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_STRING, &param);

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_EMPTY_STRING;
			return res;
		}

	return tpbrt_param_as_string(param, out_val);
}

#pragma endregion

#pragma region BOOL

tpbrt_result_t tpbrt_params_list_get_bools(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_bool_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_BOOL, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_BOOL_ARRAY;
			return res;
		}

	return tpbrt_param_as_bools(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_bools_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_bool_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_BOOL, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_BOOL_ARRAY;
			return res;
		}

	return tpbrt_param_as_bools_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_bool(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_bool_t default_val, tpbrt_bool_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_BOOL, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = default_val;
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_FALSE;
			return res;
		}

	return tpbrt_param_as_bool(param, out_val);
}

#pragma endregion

#pragma region FLOAT

tpbrt_result_t tpbrt_params_list_get_floats(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_float_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_FLOAT, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_FLOAT_ARRAY;
			return res;
		}

	return tpbrt_param_as_floats(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_floats_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_float_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_FLOAT, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_FLOAT_ARRAY;
			return res;
		}

	return tpbrt_param_as_floats_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_float(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_float_t default_val, tpbrt_float_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_FLOAT, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = default_val;
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = 0.0f;
			return res;
		}

	return tpbrt_param_as_float(param, out_val);
}

tpbrt_result_t tpbrt_params_list_get_opt_float(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_opt_float_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_FLOAT, &param);

		if (res != TPBRT_SUCCESS) {
			out_val->has_value = TPBRT_FALSE;
			return res == TPBRT_ERROR_NOT_FOUND ? TPBRT_SUCCESS : res;
		}

	res = tpbrt_param_as_float(param, &out_val->value);
		if (res != TPBRT_SUCCESS) {
			out_val->has_value = TPBRT_FALSE;
			return res;
		}

	out_val->has_value = TPBRT_TRUE;
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region INT

tpbrt_result_t tpbrt_params_list_get_ints(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_int_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_INTEGER, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_INT_ARRAY;
			return res;
		}

	return tpbrt_param_as_ints(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_ints_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_int_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_INTEGER, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_INT_ARRAY;
			return res;
		}

	return tpbrt_param_as_ints_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_int(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_int_t default_val, tpbrt_int_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_INTEGER, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = default_val;
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = 0;
			return res;
		}

	return tpbrt_param_as_int(param, out_val);
}

#pragma endregion

#pragma region UINT

tpbrt_result_t tpbrt_params_list_get_uints(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_uint_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_INTEGER, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_UINT_ARRAY;
			return res;
		}

	return tpbrt_param_as_uints(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_uints_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_uint_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_INTEGER, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_UINT_ARRAY;
			return res;
		}

	return tpbrt_param_as_uints_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_uint(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_uint_t default_val, tpbrt_uint_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_INTEGER, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = default_val;
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = 0u;
			return res;
		}

	return tpbrt_param_as_uint(param, out_val);
}

#pragma endregion

#pragma region RGB

tpbrt_result_t tpbrt_params_list_get_rgbs(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_rgb_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_RGB, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_rgbs_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_rgb_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_RGB, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_rgb(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_rgb_t default_val, tpbrt_rgb_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_RGB, default_val, out_val);
}

#pragma endregion

#pragma region WAVELENGTH

tpbrt_result_t tpbrt_params_list_get_wavelengths(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_wavelength_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_WAVELENGTHS, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_WAVELENGTHS_ARRAY;
			return res;
		}

	return tpbrt_param_as_wavelengths(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_wavelengths_of_size(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_size_t desired_size, tpbrt_wavelength_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_WAVELENGTHS, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_WAVELENGTHS_ARRAY;
			return res;
		}

	return tpbrt_param_as_wavelengths_of_size(param, desired_size, out_vals);
}

#pragma endregion

#pragma region SPECTRUM

tpbrt_result_t tpbrt_params_list_get_spectrum(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_spectrum_t* const default_val, tpbrt_spectrum_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_SPECTRUM, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = (*default_val);
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_SPECTRUM_CONSTANT(0.0f);
			return res;
		}

	return tpbrt_param_as_spectrum(param, out_val);
}

tpbrt_result_t tpbrt_params_list_get_spectrum_required(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, tpbrt_spectrum_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_SPECTRUM, &param);

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_SPECTRUM_CONSTANT(0.0f);
			return res;
		}

	return tpbrt_param_as_spectrum(param, out_val);
}

#pragma endregion

#pragma region VEC2

/**
 * @brief Returns parameter from list as vec2s array with type check.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted vec2 types.
 * @param out_vals Output vec2s array.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 */
static tpbrt_result_t tpbrt_params_list_get_vec2s_typed(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_uint_t accepted_types, tpbrt_vec2_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, accepted_types, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_VEC2_ARRAY;
			return res;
		}

	return tpbrt_param_as_vec2s(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_vec2s(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_vec2_array_t* const out_vals) {
	return tpbrt_params_list_get_vec2s_typed(params_list, param_name, TPBRT_PARAM_TYPES_VEC2, out_vals);
}

/**
 * @brief Returns parameter from list as vec2s array of desired size with type check.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted vec2 types.
 * @param desired_size Array desired size.
 * @param out_vals Output vec2s array of desired size.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 */
static tpbrt_result_t tpbrt_params_list_get_vec2s_of_size_typed(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_uint_t accepted_types, const tpbrt_size_t desired_size,
  tpbrt_vec2_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, accepted_types, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_VEC2_ARRAY;
			return res;
		}

	return tpbrt_param_as_vec2s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_vec2s_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_vec2_array_t* const out_vals) {
	return tpbrt_params_list_get_vec2s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_VEC2, desired_size, out_vals);
}

/**
 * @brief Returns parameter from list as single vec2 with type check.
 * @param params_list Parameters list.
 * @param param_name Parameter name.
 * @param accepted_types Accepted vec2 types.
 * @param default_val Default vec2 value.
 * @param out_val Output vec2.
 * @return Result code (possible errors TPBRT_ERROR_PARAM_TYPE_MISMATCH, TPBRT_ERROR_INVALID_POINTER).
 */
static tpbrt_result_t tpbrt_params_list_get_vec2_typed(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_uint_t accepted_types, const tpbrt_vec2_t default_val,
  tpbrt_vec2_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, accepted_types, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = default_val;
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_VEC2(0.0f, 0.0f);
			return res;
		}

	return tpbrt_param_as_vec2(param, out_val);
}

tpbrt_result_t tpbrt_params_list_get_vec2(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_vec2_t default_val, tpbrt_vec2_t* const out_val) {
	return tpbrt_params_list_get_vec2_typed(params_list, param_name, TPBRT_PARAM_TYPES_VEC2, default_val, out_val);
}

tpbrt_result_t tpbrt_params_list_get_point2s(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_point2_array_t* const out_vals) {
	return tpbrt_params_list_get_vec2s_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT2, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_point2s_of_size(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_size_t desired_size, tpbrt_point2_array_t* const out_vals) {
	return tpbrt_params_list_get_vec2s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT2, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_point2(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_point2_t default_val, tpbrt_point2_t* const out_val) {
	return tpbrt_params_list_get_vec2_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT2, default_val, out_val);
}

#pragma endregion

#pragma region VEC3

static tpbrt_result_t tpbrt_params_list_get_vec3s_typed(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_uint_t accepted_types, tpbrt_vec3_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, accepted_types, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_VEC3_ARRAY;
			return res;
		}

	return tpbrt_param_as_vec3s(param, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_vec3s(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_vec3_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_VEC3, out_vals);
}

static tpbrt_result_t tpbrt_params_list_get_vec3s_of_size_typed(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_uint_t accepted_types, const tpbrt_size_t desired_size,
  tpbrt_vec3_array_t* const out_vals) {
		if (out_vals == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, accepted_types, &param);

		if (res != TPBRT_SUCCESS) {
			*out_vals = TPBRT_EMPTY_VEC3_ARRAY;
			return res;
		}

	return tpbrt_param_as_vec3s_of_size(param, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_vec3s_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_vec3_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_VEC3, desired_size, out_vals);
}

static tpbrt_result_t tpbrt_params_list_get_vec3_typed(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_uint_t accepted_types, const tpbrt_vec3_t default_val,
  tpbrt_vec3_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, accepted_types, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = default_val;
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_VEC3(0.0f, 0.0f, 0.0f);
			return res;
		}

	return tpbrt_param_as_vec3(param, out_val);
}

tpbrt_result_t tpbrt_params_list_get_vec3(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_vec3_t default_val, tpbrt_vec3_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_VEC3, default_val, out_val);
}

tpbrt_result_t tpbrt_params_list_get_vecs(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_vec_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_VECTOR3, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_vecs_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_vec_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_VECTOR3, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_vec(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_vec_t default_val, tpbrt_vec_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_VECTOR3, default_val, out_val);
}

tpbrt_result_t tpbrt_params_list_get_point3s(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_point3_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT3, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_point3s_of_size(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_size_t desired_size, tpbrt_point3_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT3, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_point3(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_point3_t default_val, tpbrt_point3_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT3, default_val, out_val);
}

tpbrt_result_t tpbrt_params_list_get_points(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_point_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT3, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_points_of_size(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_size_t desired_size, tpbrt_point_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT3, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_point(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_point_t default_val, tpbrt_point_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_POINT3, default_val, out_val);
}

tpbrt_result_t tpbrt_params_list_get_normal3s(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_normal3_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_NORMAL3, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_normal3s_of_size(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_size_t desired_size, tpbrt_normal3_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_NORMAL3, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_normal3(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_normal3_t default_val, tpbrt_normal3_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_NORMAL3, default_val, out_val);
}

tpbrt_result_t tpbrt_params_list_get_normals(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  tpbrt_normal_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_typed(params_list, param_name, TPBRT_PARAM_TYPES_NORMAL3, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_normals_of_size(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_size_t desired_size, tpbrt_normal_array_t* const out_vals) {
	return tpbrt_params_list_get_vec3s_of_size_typed(params_list, param_name, TPBRT_PARAM_TYPES_NORMAL3, desired_size, out_vals);
}

tpbrt_result_t tpbrt_params_list_get_normal(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_normal_t default_val, tpbrt_normal_t* const out_val) {
	return tpbrt_params_list_get_vec3_typed(params_list, param_name, TPBRT_PARAM_TYPES_NORMAL3, default_val, out_val);
}

#pragma endregion

#pragma region TEXTURE

tpbrt_result_t tpbrt_params_list_get_texture(const tpbrt_params_list_t* const params_list, const tpbrt_string_t param_name,
  const tpbrt_textures_list_t* const textures_list, const tpbrt_texture_handle_t* const default_val,
  tpbrt_texture_handle_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_TEXTURE, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = (*default_val);
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
			return res;
		}

	return tpbrt_param_as_texture(param, textures_list, out_val);
}

tpbrt_result_t tpbrt_params_list_get_texture_of_type(const tpbrt_params_list_t* const params_list,
  const tpbrt_string_t param_name, const tpbrt_textures_list_t* const textures_list, const tpbrt_texture_type_t texture_type,
  const tpbrt_texture_handle_t* const default_val, tpbrt_texture_handle_t* const out_val) {
		if (out_val == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_param_t* param;
	const tpbrt_result_t res = tpbrt_params_list_find(params_list, param_name, TPBRT_PARAM_TYPES_TEXTURE, &param);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			*out_val = (*default_val);
			return TPBRT_SUCCESS;
		}

		if (res != TPBRT_SUCCESS) {
			*out_val = TPBRT_TEXTURE_HANDLE_INVALID;
			return res;
		}

	return tpbrt_param_as_texture_of_type(param, textures_list, texture_type, out_val);
}

#pragma endregion

#pragma endregion
