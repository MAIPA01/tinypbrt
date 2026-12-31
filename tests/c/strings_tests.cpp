// NOLINTBEGIN(readability-function-cognitive-complexity)
#include <pch.hpp>

#include <tinypbrt/detail/common_internal.h>

#include <test_helpers.hpp>

using namespace tpbrt_test;

TEST(strings, copy_unescaped_decodes_pbrt_escapes) {
	struct case_t {
		const tpbrt_char_t* input;
		const tpbrt_char_t* expected;
	};

	const case_t cases[] = {
		{ .input = "plain",			.expected = "plain"		 },
		{ .input = "a\\\"b.png",	.expected = "a\"b.png"	 },
		{ .input = R"(C:\\tex\\a)", .expected = "C:\\tex\\a" },
		{ .input = "x\\ty\\nz",		.expected = "x\ty\nz"	 },
		{ .input = "\\'q\\'",		.expected = "'q'"		 },
		{ .input = R"(\b\f\r)",		.expected = "\b\f\r"	 },
	};

		for (const case_t& c : cases) {
			tpbrt_string_t out;
			ASSERT_EQ(tpbrt_string_copy_unescaped(&out, str(c.input)), TPBRT_SUCCESS) << c.input;
			EXPECT_EQ(to_std(out), c.expected) << c.input;
			tpbrt_string_free(&out);
		}
}

TEST(strings, copy_unescaped_rejects_unknown_escape) {
	tpbrt_string_t out;
	EXPECT_EQ(tpbrt_string_copy_unescaped(&out, str("bad\\q")), TPBRT_ERROR_INVALID_STRING);
}

TEST(strings, copy_unescaped_empty) {
	tpbrt_string_t out;
	ASSERT_EQ(tpbrt_string_copy_unescaped(&out, TPBRT_EMPTY_STRING), TPBRT_SUCCESS);
	EXPECT_EQ(tpbrt_string_empty(out), TPBRT_TRUE);
	EXPECT_EQ(tpbrt_string_copy_unescaped(nullptr, str("x")), TPBRT_ERROR_INVALID_POINTER);
}

TEST(strings, copy_chars) {
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_char_t buf[8];
	ASSERT_EQ(tpbrt_copy_chars(buf, sizeof(buf), "abcdef", 3u), TPBRT_SUCCESS);
	EXPECT_STREQ(buf, "abc");

	EXPECT_EQ(tpbrt_copy_chars(buf, sizeof(buf), "abcdefgh", 8u), TPBRT_ERROR_INVALID_STRING);
	EXPECT_EQ(tpbrt_copy_chars(buf, 0u, "a", 0u), TPBRT_ERROR_INVALID_STRING);
	EXPECT_EQ(tpbrt_copy_chars(nullptr, 4u, "a", 1u), TPBRT_ERROR_INVALID_STRING);
	EXPECT_EQ(tpbrt_copy_chars(buf, sizeof(buf), nullptr, 1u), TPBRT_ERROR_INVALID_STRING);

	ASSERT_EQ(tpbrt_copy_chars(buf, sizeof(buf), nullptr, 0u), TPBRT_SUCCESS);
	EXPECT_STREQ(buf, "");
}

TEST(strings, copy_to_truncates) {
	tpbrt_char_t buf[4];
	tpbrt_size_t written = 0u;
	ASSERT_EQ(tpbrt_string_copy_to(str("abcdef"), buf, sizeof(buf), &written), TPBRT_SUCCESS);
	EXPECT_STREQ(buf, "abc");
	EXPECT_EQ(written, 3u);
}

TEST(strings, equals) {
	EXPECT_EQ(tpbrt_string_equals(str("abc"), str("abc")), TPBRT_TRUE);
	EXPECT_EQ(tpbrt_string_equals(str("abc"), str("abd")), TPBRT_FALSE);
	EXPECT_EQ(tpbrt_string_equals(str("abc"), str("ab")), TPBRT_FALSE);
	EXPECT_EQ(tpbrt_string_equals_cstr(str("abc"), "abc"), TPBRT_TRUE);
}

TEST(strings, error_message) {
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_char_t buf[128];
	EXPECT_GT(tpbrt_get_result_message(TPBRT_SUCCESS, buf, sizeof(buf)), 0u);
	EXPECT_STREQ(buf, "Success");

	EXPECT_GT(tpbrt_get_result_message(static_cast<tpbrt_result_t>(TPBRT_RESULT_MAX_NUM + 5), buf, sizeof(buf)), 0u);
	EXPECT_STREQ(buf, "Unknown result");
	// the first value after the highest one
	EXPECT_GT(tpbrt_get_result_message(static_cast<tpbrt_result_t>(TPBRT_RESULT_MAX_NUM + 1), buf, sizeof(buf)), 0u);
	EXPECT_STREQ(buf, "Unknown result");
	// every int is a value of tpbrt_result_t (_MIN_ENUM and _MAX_ENUM), also the negative ones
		for (const tpbrt_result_t unknown : { static_cast<tpbrt_result_t>(-1), TPBRT_RESULT_MIN_ENUM, TPBRT_RESULT_MAX_ENUM }) {
			EXPECT_GT(tpbrt_get_result_message(unknown, buf, sizeof(buf)), 0u);
			EXPECT_STREQ(buf, "Unknown result");
		}

	tpbrt_char_t tiny[1] = { 'x' };
	EXPECT_EQ(tpbrt_get_result_message(TPBRT_SUCCESS, tiny, sizeof(tiny)), 0u);
	EXPECT_EQ(tiny[0], '\0');

	EXPECT_EQ(tpbrt_get_result_message(TPBRT_SUCCESS, nullptr, 16u), 0u);
}

TEST(strings, every_error_has_message) {
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_char_t buf[128];
		for (tpbrt_int_t e = TPBRT_RESULT_MIN_NUM; e <= TPBRT_RESULT_MAX_NUM; ++e) {
			ASSERT_GT(tpbrt_get_result_message(static_cast<tpbrt_result_t>(e), buf, sizeof(buf)), 0u) << "error " << e;
			EXPECT_STRNE(buf, "Unknown result") << "error " << e;
		}
}

// NOLINTEND(readability-function-cognitive-complexity)
