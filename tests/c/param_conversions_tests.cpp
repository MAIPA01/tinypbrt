// Conversions of parameter values (tpbrt_param_as_*) and their lookups in a parameters list (tpbrt_params_list_get_*):
// every family is checked the same way - invalid pointers, wrong value kinds, values without brackets, empty values, values that do not parse,
// incomplete tuples and the number of values.
#include <pch.hpp>

#include <tinypbrt/detail/param_internal.h>

#include <test_helpers.hpp>

#include <string>
#include <vector>

using namespace tpbrt_test;

namespace {
	/// @brief Parameter with given value (the value has to live as long as the parameter).
	tpbrt_param_t param_of(const tpbrt_char_t* const value, const tpbrt_param_value_type_t value_type,
	  const tpbrt_param_type_t type = TPBRT_PARAM_TYPE_FLOAT) {
		tpbrt_param_t param {};
		param.name		 = str("p");
		param.value		 = str(value);
		param.type		 = type;
		param.value_type = value_type;
		return param;
	}

	/// @brief Values of one kind read as an array.
	template<class Array>
	struct array_family {
		const tpbrt_char_t* name;
		tpbrt_result_t (*many)(const tpbrt_param_t*, Array*);
		tpbrt_result_t (*of_size)(const tpbrt_param_t*, tpbrt_size_t, Array*);
		void (*free)(Array*);
		/// @brief Value with two elements.
		const tpbrt_char_t* two;
		/// @brief Values with an element that does not parse.
		std::vector<const tpbrt_char_t*> bad;
		/// @brief Value with an incomplete element (nullptr when every count of values is complete).
		const tpbrt_char_t* incomplete;
		tpbrt_result_t parse_error;
		/// @brief Kind of a value which cannot be an element (a quoted string of numbers, a number of strings).
		tpbrt_param_value_type_t wrong_kind;
	};

	template<class Array>
	void check(const array_family<Array>& family) {
		SCOPED_TRACE(family.name);
		Array values {};
		const tpbrt_param_t two = param_of(family.two, TPBRT_PARAM_VALUE_TYPE_ARRAY);
		EXPECT_EQ(family.many(nullptr, &values), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.many(&two, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.of_size(nullptr, 1u, &values), TPBRT_ERROR_INVALID_POINTER);

		const tpbrt_param_t wrong = param_of(family.two, family.wrong_kind);
		EXPECT_EQ(family.many(&wrong, &values), TPBRT_ERROR_INVALID_OBJECT_TYPE);
		EXPECT_EQ(family.of_size(&wrong, 2u, &values), TPBRT_ERROR_INVALID_OBJECT_TYPE);

		const tpbrt_param_t empty = param_of("", TPBRT_PARAM_VALUE_TYPE_ARRAY);
		ASSERT_EQ(family.many(&empty, &values), TPBRT_SUCCESS);
		EXPECT_EQ(values.count, 0u);
		EXPECT_EQ(family.of_size(&empty, 1u, &values), TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);

			for (const tpbrt_char_t* const bad : family.bad) {
				const tpbrt_param_t param = param_of(bad, TPBRT_PARAM_VALUE_TYPE_ARRAY);
				EXPECT_EQ(family.many(&param, &values), family.parse_error) << bad;
			}
			if (family.incomplete != nullptr) {
				const tpbrt_param_t param = param_of(family.incomplete, TPBRT_PARAM_VALUE_TYPE_ARRAY);
				EXPECT_EQ(family.many(&param, &values), TPBRT_ERROR_INVALID_PARAM_VALUE);
			}

		ASSERT_EQ(family.many(&two, &values), TPBRT_SUCCESS);
		EXPECT_EQ(values.count, 2u);
		family.free(&values);
		ASSERT_EQ(family.of_size(&two, 2u, &values), TPBRT_SUCCESS);
		family.free(&values);
		EXPECT_EQ(family.of_size(&two, 3u, &values), TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);
		EXPECT_EQ(family.of_size(&two, 1u, &values), TPBRT_ERROR_TOO_MANY_VALUES);
	}

	/// @brief One value of a kind.
	template<class Value>
	struct single_family {
		const tpbrt_char_t* name;
		tpbrt_result_t (*one)(const tpbrt_param_t*, Value*);
		/// @brief Value with one and with two elements.
		const tpbrt_char_t* one_value;
		const tpbrt_char_t* two;
		/// @brief Value without brackets (nullptr when one number is not enough).
		const tpbrt_char_t* without_brackets;
		const tpbrt_char_t* bad;
		tpbrt_result_t parse_error;
	};

	template<class Value>
	void check(const single_family<Value>& family) {
		SCOPED_TRACE(family.name);
		Value value {};
		const tpbrt_param_t one = param_of(family.one_value, TPBRT_PARAM_VALUE_TYPE_ARRAY);
		EXPECT_EQ(family.one(nullptr, &value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.one(&one, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.one(&one, &value), TPBRT_SUCCESS);

		const tpbrt_param_t two = param_of(family.two, TPBRT_PARAM_VALUE_TYPE_ARRAY);
		EXPECT_EQ(family.one(&two, &value), TPBRT_ERROR_TOO_MANY_VALUES);

		const tpbrt_param_t text = param_of(family.one_value, TPBRT_PARAM_VALUE_TYPE_STRING);
		EXPECT_EQ(family.one(&text, &value), TPBRT_ERROR_INVALID_OBJECT_TYPE);

			if (family.without_brackets == nullptr) {
				const tpbrt_param_t single = param_of("1", TPBRT_PARAM_VALUE_TYPE_SINGLE);
				EXPECT_EQ(family.one(&single, &value), TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);
				return;
			}

		const tpbrt_param_t single = param_of(family.without_brackets, TPBRT_PARAM_VALUE_TYPE_SINGLE);
		EXPECT_EQ(family.one(&single, &value), TPBRT_SUCCESS);
		const tpbrt_param_t missing = param_of("", TPBRT_PARAM_VALUE_TYPE_SINGLE);
		EXPECT_EQ(family.one(&missing, &value), TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);
		const tpbrt_param_t bad = param_of(family.bad, TPBRT_PARAM_VALUE_TYPE_SINGLE);
		EXPECT_EQ(family.one(&bad, &value), family.parse_error);
	}

	constexpr tpbrt_param_value_type_t Text = TPBRT_PARAM_VALUE_TYPE_STRING;
} // namespace

TEST(param_conversions, arrays) {
	check(array_family<tpbrt_string_array_t> { "strings", tpbrt_param_as_strings, tpbrt_param_as_strings_of_size,
		tpbrt_string_array_free, R"("a" "b")", { R"("a" b)" }, nullptr, TPBRT_ERROR_PARSE_STRING,
		TPBRT_PARAM_VALUE_TYPE_SINGLE });
	check(array_family<tpbrt_bool_array_t> { "bools", tpbrt_param_as_bools, tpbrt_param_as_bools_of_size, tpbrt_bool_array_free,
		"true false", { "true maybe" }, nullptr, TPBRT_ERROR_PARSE_BOOL, Text });
	check(array_family<tpbrt_float_array_t> { "floats", tpbrt_param_as_floats, tpbrt_param_as_floats_of_size,
		tpbrt_float_array_free, "1 2", { "1 x" }, nullptr, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_int_array_t> { "ints", tpbrt_param_as_ints, tpbrt_param_as_ints_of_size, tpbrt_int_array_free,
		"1 -2", { "1 x" }, nullptr, TPBRT_ERROR_PARSE_INT, Text });
	check(array_family<tpbrt_uint_array_t> { "uints", tpbrt_param_as_uints, tpbrt_param_as_uints_of_size, tpbrt_uint_array_free,
		"1 2", { "1 -2" }, nullptr, TPBRT_ERROR_PARSE_UINT, Text });
	const std::vector<const tpbrt_char_t*> bad_wavelengths = { "x 1", "400 x" };
	check(array_family<tpbrt_wavelength_array_t> { "wavelengths", tpbrt_param_as_wavelengths, tpbrt_param_as_wavelengths_of_size,
		tpbrt_wavelength_array_free, "400 1 500 2", bad_wavelengths, "400 1 500", TPBRT_ERROR_PARSE_FLOAT, Text });

	const std::vector<const tpbrt_char_t*> bad_vec2 = { "x 2", "1 x" };
	check(array_family<tpbrt_vec2_array_t> { "vec2s", tpbrt_param_as_vec2s, tpbrt_param_as_vec2s_of_size, tpbrt_vec2_array_free,
		"1 2 3 4", bad_vec2, "1 2 3", TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_point2_array_t> { "point2s", tpbrt_param_as_point2s, tpbrt_param_as_point2s_of_size,
		tpbrt_vec2_array_free, "1 2 3 4", bad_vec2, "1 2 3", TPBRT_ERROR_PARSE_FLOAT, Text });

	const std::vector<const tpbrt_char_t*> bad_vec3 = { "x 2 3", "1 x 3", "1 2 x" };
	const tpbrt_char_t* const two_vec3				= "1 2 3 4 5 6";
	const tpbrt_char_t* const incomplete_vec3		= "1 2 3 4";
	check(array_family<tpbrt_vec3_array_t> { "vec3s", tpbrt_param_as_vec3s, tpbrt_param_as_vec3s_of_size, tpbrt_vec3_array_free,
		two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_rgb_array_t> { "rgbs", tpbrt_param_as_rgbs, tpbrt_param_as_rgbs_of_size, tpbrt_rgb_array_free,
		two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_vec_array_t> { "vecs", tpbrt_param_as_vecs, tpbrt_param_as_vecs_of_size, tpbrt_vec3_array_free,
		two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_point3_array_t> { "point3s", tpbrt_param_as_point3s, tpbrt_param_as_point3s_of_size,
		tpbrt_vec3_array_free, two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_point_array_t> { "points", tpbrt_param_as_points, tpbrt_param_as_points_of_size,
		tpbrt_vec3_array_free, two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_normal3_array_t> { "normal3s", tpbrt_param_as_normal3s, tpbrt_param_as_normal3s_of_size,
		tpbrt_vec3_array_free, two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
	check(array_family<tpbrt_normal_array_t> { "normals", tpbrt_param_as_normals, tpbrt_param_as_normals_of_size,
		tpbrt_vec3_array_free, two_vec3, bad_vec3, incomplete_vec3, TPBRT_ERROR_PARSE_FLOAT, Text });
}

TEST(param_conversions, arrays_of_one_value_without_brackets) {
	const tpbrt_param_t text = param_of(R"(a \"b\")", TPBRT_PARAM_VALUE_TYPE_STRING);
	tpbrt_string_array_t strings {};
	ASSERT_EQ(tpbrt_param_as_strings(&text, &strings), TPBRT_SUCCESS);
	ASSERT_EQ(strings.count, 1u);
	EXPECT_EQ(to_std(strings.data[0]), R"(a "b")");
	tpbrt_string_array_free(&strings);

	const tpbrt_param_t number = param_of("2", TPBRT_PARAM_VALUE_TYPE_SINGLE);
	tpbrt_float_array_t floats {};
	ASSERT_EQ(tpbrt_param_as_floats_of_size(&number, 1u, &floats), TPBRT_SUCCESS);
	EXPECT_FLOAT_EQ(floats.data[0], 2.0f);
	tpbrt_float_array_free(&floats);

	tpbrt_point2_array_t points {};
	EXPECT_EQ(tpbrt_param_as_point2s(&number, &points), TPBRT_ERROR_INVALID_PARAM_VALUE);
}

TEST(param_conversions, single_values) {
	check(single_family<tpbrt_bool_t> { "bool", tpbrt_param_as_bool, "true", "true false", "false", "maybe",
		TPBRT_ERROR_PARSE_BOOL });
	check(single_family<tpbrt_float_t> { "float", tpbrt_param_as_float, "1", "1 2", "1", "x", TPBRT_ERROR_PARSE_FLOAT });
	check(single_family<tpbrt_int_t> { "int", tpbrt_param_as_int, "-1", "1 2", "-1", "x", TPBRT_ERROR_PARSE_INT });
	check(single_family<tpbrt_uint_t> { "uint", tpbrt_param_as_uint, "1", "1 2", "1", "-1", TPBRT_ERROR_PARSE_UINT });

	const tpbrt_char_t* const one_vec3 = "1 2 3";
	const tpbrt_char_t* const two_vec3 = "1 2 3 4 5 6";
	check(single_family<tpbrt_vec2_t> { "vec2", tpbrt_param_as_vec2, "1 2", "1 2 3 4", nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_point2_t> { "point2", tpbrt_param_as_point2, "1 2", "1 2 3 4", nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_vec3_t> { "vec3", tpbrt_param_as_vec3, one_vec3, two_vec3, nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_rgb_t> { "rgb", tpbrt_param_as_rgb, one_vec3, two_vec3, nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_vec_t> { "vec", tpbrt_param_as_vec, one_vec3, two_vec3, nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_point3_t> { "point3", tpbrt_param_as_point3, one_vec3, two_vec3, nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_point_t> { "point", tpbrt_param_as_point, one_vec3, two_vec3, nullptr, nullptr, TPBRT_SUCCESS });
	check(single_family<tpbrt_normal3_t> { "normal3", tpbrt_param_as_normal3, one_vec3, two_vec3, nullptr, nullptr,
		TPBRT_SUCCESS });
	check(single_family<tpbrt_normal_t> { "normal", tpbrt_param_as_normal, one_vec3, two_vec3, nullptr, nullptr, TPBRT_SUCCESS });
}

TEST(param_conversions, string_value) {
	tpbrt_string_t value	  = TPBRT_EMPTY_STRING;
	const tpbrt_param_t array = param_of(R"("a")", TPBRT_PARAM_VALUE_TYPE_ARRAY);
	EXPECT_EQ(tpbrt_param_as_string(nullptr, &value), TPBRT_ERROR_INVALID_POINTER);
	EXPECT_EQ(tpbrt_param_as_string(&array, nullptr), TPBRT_ERROR_INVALID_POINTER);
	ASSERT_EQ(tpbrt_param_as_string(&array, &value), TPBRT_SUCCESS);
	EXPECT_EQ(to_std(value), "a");
	tpbrt_string_free(&value);

	const tpbrt_param_t single = param_of("a", TPBRT_PARAM_VALUE_TYPE_SINGLE);
	EXPECT_EQ(tpbrt_param_as_string(&single, &value), TPBRT_ERROR_INVALID_OBJECT_TYPE);
	const tpbrt_param_t two = param_of(R"("a" "b")", TPBRT_PARAM_VALUE_TYPE_ARRAY);
	EXPECT_EQ(tpbrt_param_as_string(&two, &value), TPBRT_ERROR_TOO_MANY_VALUES);
}

TEST(param_conversions, spectrum_value) {
	tpbrt_spectrum_t spectrum {};
	EXPECT_EQ(tpbrt_param_as_spectrum(nullptr, &spectrum), TPBRT_ERROR_INVALID_POINTER);

	const tpbrt_param_t integer = param_of("1", TPBRT_PARAM_VALUE_TYPE_ARRAY, TPBRT_PARAM_TYPE_INTEGER);
	EXPECT_EQ(tpbrt_param_as_spectrum(&integer, &spectrum), TPBRT_ERROR_INVALID_PARAM_TYPE);

	const tpbrt_param_t single = param_of("400", TPBRT_PARAM_VALUE_TYPE_SINGLE, TPBRT_PARAM_TYPE_SPECTRUM);
	EXPECT_EQ(tpbrt_param_as_spectrum(&single, &spectrum), TPBRT_ERROR_INVALID_PARAM_VALUE);

	const tpbrt_param_t bad = param_of("400 x", TPBRT_PARAM_VALUE_TYPE_ARRAY, TPBRT_PARAM_TYPE_SPECTRUM);
	EXPECT_EQ(tpbrt_param_as_spectrum(&bad, &spectrum), TPBRT_ERROR_PARSE_FLOAT);
}

namespace {
	/// @brief Values of one kind read from a parameters list.
	template<class Array>
	struct list_family {
		const tpbrt_char_t* name;
		tpbrt_result_t (*many)(const tpbrt_params_list_t*, tpbrt_string_t, Array*);
		tpbrt_result_t (*of_size)(const tpbrt_params_list_t*, tpbrt_string_t, tpbrt_size_t, Array*);
		void (*free)(Array*);
		/// @brief Declaration of the parameter with two values (named "v") and of the wrong type (named "wrong").
		std::string declarations;
	};

	template<class Array>
	void check(const list_family<Array>& family) {
		SCOPED_TRACE(family.name);
		const test_params params(family.declarations);
		ASSERT_EQ(params.error(), TPBRT_SUCCESS);
		const tpbrt_params_list_t& list = params.list();
		Array values {};

		EXPECT_EQ(family.many(&list, str("v"), nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.of_size(&list, str("v"), 2u, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.many(&list, str("missing"), &values), TPBRT_ERROR_NOT_FOUND);
		EXPECT_EQ(family.of_size(&list, str("missing"), 2u, &values), TPBRT_ERROR_NOT_FOUND);
		EXPECT_EQ(family.many(&list, str("wrong"), &values), TPBRT_ERROR_PARAM_TYPE_MISMATCH);
		EXPECT_EQ(family.of_size(&list, str("wrong"), 2u, &values), TPBRT_ERROR_PARAM_TYPE_MISMATCH);

		ASSERT_EQ(family.many(&list, str("v"), &values), TPBRT_SUCCESS);
		EXPECT_EQ(values.count, 2u);
		family.free(&values);
		ASSERT_EQ(family.of_size(&list, str("v"), 2u, &values), TPBRT_SUCCESS);
		family.free(&values);
	}

	/// @brief One value of a kind read from a parameters list, with a default.
	template<class Value>
	struct list_single_family {
		const tpbrt_char_t* name;
		tpbrt_result_t (*one)(const tpbrt_params_list_t*, tpbrt_string_t, Value, Value*);
		/// @brief Declaration of the parameter with one value (named "v") and of the wrong type (named "wrong").
		std::string declarations;
	};

	template<class Value>
	void check(const list_single_family<Value>& family) {
		SCOPED_TRACE(family.name);
		const test_params params(family.declarations);
		ASSERT_EQ(params.error(), TPBRT_SUCCESS);
		const tpbrt_params_list_t& list = params.list();
		Value value {};

		EXPECT_EQ(family.one(&list, str("v"), Value {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(family.one(&list, str("missing"), Value {}, &value), TPBRT_SUCCESS);
		EXPECT_EQ(family.one(&list, str("wrong"), Value {}, &value), TPBRT_ERROR_PARAM_TYPE_MISMATCH);
		EXPECT_EQ(family.one(&list, str("v"), Value {}, &value), TPBRT_SUCCESS);
	}

	/// @brief A parameter of another type than the families read (the error of every family).
	// a std::string: the scenes of the tests are concatenated with it
	// NOLINTNEXTLINE(modernize-use-string-view)
	std::string wrong_string() { return R"( "string wrong" "x")"; }
} // namespace

TEST(param_conversions, list_arrays) {
	check(list_family<tpbrt_string_array_t> { "strings", tpbrt_params_list_get_strings, tpbrt_params_list_get_strings_of_size,
		tpbrt_string_array_free, R"("string v" [ "a" "b" ] "float wrong" 1)" });
	check(list_family<tpbrt_bool_array_t> { "bools", tpbrt_params_list_get_bools, tpbrt_params_list_get_bools_of_size,
		tpbrt_bool_array_free, R"("bool v" [ true false ])" + wrong_string() });
	check(list_family<tpbrt_float_array_t> { "floats", tpbrt_params_list_get_floats, tpbrt_params_list_get_floats_of_size,
		tpbrt_float_array_free, R"("float v" [ 1 2 ])" + wrong_string() });
	check(list_family<tpbrt_int_array_t> { "ints", tpbrt_params_list_get_ints, tpbrt_params_list_get_ints_of_size,
		tpbrt_int_array_free, R"("integer v" [ 1 2 ])" + wrong_string() });
	check(list_family<tpbrt_uint_array_t> { "uints", tpbrt_params_list_get_uints, tpbrt_params_list_get_uints_of_size,
		tpbrt_uint_array_free, R"("integer v" [ 1 2 ])" + wrong_string() });
	check(list_family<tpbrt_rgb_array_t> { "rgbs", tpbrt_params_list_get_rgbs, tpbrt_params_list_get_rgbs_of_size,
		tpbrt_rgb_array_free, R"("rgb v" [ 1 2 3 4 5 6 ])" + wrong_string() });
	check(list_family<tpbrt_wavelength_array_t> { "wavelengths", tpbrt_params_list_get_wavelengths,
		tpbrt_params_list_get_wavelengths_of_size, tpbrt_wavelength_array_free,
		R"("spectrum v" [ 400 1 500 2 ])" + wrong_string() });
	check(list_family<tpbrt_vec2_array_t> { "vec2s", tpbrt_params_list_get_vec2s, tpbrt_params_list_get_vec2s_of_size,
		tpbrt_vec2_array_free, R"("vector2 v" [ 1 2 3 4 ])" + wrong_string() });
	check(list_family<tpbrt_point2_array_t> { "point2s", tpbrt_params_list_get_point2s, tpbrt_params_list_get_point2s_of_size,
		tpbrt_vec2_array_free, R"("point2 v" [ 1 2 3 4 ])" + wrong_string() });
	check(list_family<tpbrt_vec3_array_t> { "vec3s", tpbrt_params_list_get_vec3s, tpbrt_params_list_get_vec3s_of_size,
		tpbrt_vec3_array_free, R"("vector3 v" [ 1 2 3 4 5 6 ])" + wrong_string() });
	check(list_family<tpbrt_vec_array_t> { "vecs", tpbrt_params_list_get_vecs, tpbrt_params_list_get_vecs_of_size,
		tpbrt_vec3_array_free, R"("vector v" [ 1 2 3 4 5 6 ])" + wrong_string() });
	check(list_family<tpbrt_point3_array_t> { "point3s", tpbrt_params_list_get_point3s, tpbrt_params_list_get_point3s_of_size,
		tpbrt_vec3_array_free, R"("point3 v" [ 1 2 3 4 5 6 ])" + wrong_string() });
	check(list_family<tpbrt_point_array_t> { "points", tpbrt_params_list_get_points, tpbrt_params_list_get_points_of_size,
		tpbrt_vec3_array_free, R"("point v" [ 1 2 3 4 5 6 ])" + wrong_string() });
	check(list_family<tpbrt_normal3_array_t> { "normal3s", tpbrt_params_list_get_normal3s, tpbrt_params_list_get_normal3s_of_size,
		tpbrt_vec3_array_free, R"("normal3 v" [ 1 2 3 4 5 6 ])" + wrong_string() });
	check(list_family<tpbrt_normal_array_t> { "normals", tpbrt_params_list_get_normals, tpbrt_params_list_get_normals_of_size,
		tpbrt_vec3_array_free, R"("normal v" [ 1 2 3 4 5 6 ])" + wrong_string() });
}

TEST(param_conversions, list_single_values) {
	check(list_single_family<tpbrt_bool_t> { "bool", tpbrt_params_list_get_bool, R"("bool v" true)" + wrong_string() });
	check(list_single_family<tpbrt_float_t> { "float", tpbrt_params_list_get_float, R"("float v" 1)" + wrong_string() });
	check(list_single_family<tpbrt_int_t> { "int", tpbrt_params_list_get_int, R"("integer v" 1)" + wrong_string() });
	check(list_single_family<tpbrt_uint_t> { "uint", tpbrt_params_list_get_uint, R"("integer v" 1)" + wrong_string() });
	check(list_single_family<tpbrt_rgb_t> { "rgb", tpbrt_params_list_get_rgb, R"("rgb v" [ 1 2 3 ])" + wrong_string() });
	check(list_single_family<tpbrt_vec2_t> { "vec2", tpbrt_params_list_get_vec2, R"("vector2 v" [ 1 2 ])" + wrong_string() });
	check(list_single_family<tpbrt_point2_t> { "point2", tpbrt_params_list_get_point2,
		R"("point2 v" [ 1 2 ])" + wrong_string() });
	check(list_single_family<tpbrt_vec3_t> { "vec3", tpbrt_params_list_get_vec3, R"("vector3 v" [ 1 2 3 ])" + wrong_string() });
	check(list_single_family<tpbrt_vec_t> { "vec", tpbrt_params_list_get_vec, R"("vector v" [ 1 2 3 ])" + wrong_string() });
	check(list_single_family<tpbrt_point3_t> { "point3", tpbrt_params_list_get_point3,
		R"("point3 v" [ 1 2 3 ])" + wrong_string() });
	check(list_single_family<tpbrt_point_t> { "point", tpbrt_params_list_get_point, R"("point v" [ 1 2 3 ])" + wrong_string() });
	check(list_single_family<tpbrt_normal3_t> { "normal3", tpbrt_params_list_get_normal3,
		R"("normal3 v" [ 1 2 3 ])" + wrong_string() });
	check(list_single_family<tpbrt_normal_t> { "normal", tpbrt_params_list_get_normal,
		R"("normal v" [ 1 2 3 ])" + wrong_string() });
}
