#include <pch.hpp>

#include <tinypbrt/detail/math_internal.h>

#include <test_helpers.hpp>

#include <limits>

using namespace tpbrt_test;

namespace {
	tpbrt_vec3_t vec3(const tpbrt_float_t x, const tpbrt_float_t y, const tpbrt_float_t z) {
		tpbrt_vec3_t v;
		v.x = x;
		v.y = y;
		v.z = z;
		return v;
	}

	void expect_mat_near(const tpbrt_mat4_t& a, const tpbrt_mat4_t& b) {
		// NOLINTNEXTLINE(readability-magic-numbers)
			for (tpbrt_int_t i = 0; i < 16; ++i) { EXPECT_NEAR(a.m[i], b.m[i], EPS) << "element " << i; }
	}
} // namespace

TEST(math, identity) {
	tpbrt_mat4_t m;
	tpbrt_mat4_identity(&m);
		for (tpbrt_int_t r = 0; r < 4; ++r) {
				for (tpbrt_int_t c = 0; c < 4; ++c) { EXPECT_EQ(m.rows[r].v[c], r == c ? 1.0f : 0.0f); }
		}
}

TEST(math, translation_is_row_major) {
	tpbrt_mat4_t t;
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_mat4_from_translation(&t, vec3(5.0f, 6.0f, 7.0f));
	EXPECT_EQ(t.m[3], 5.0f);
	EXPECT_EQ(t.m[7], 6.0f);
	EXPECT_EQ(t.m[11], 7.0f);
	TPBRT_EXPECT_VEC3_NEAR(transform_point(t, 1.0f, 1.0f, 1.0f), 6.0f, 7.0f, 8.0f);
}

TEST(math, multiply_applies_right_operand_first) {
	tpbrt_mat4_t translate;
	tpbrt_mat4_t scale;
	tpbrt_mat4_t ts;
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_mat4_from_translation(&translate, vec3(5.0f, 0.0f, 0.0f));
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_mat4_from_scale(&scale, vec3(2.0f, 2.0f, 2.0f));
	tpbrt_mat4_multiply(&ts, &translate, &scale);
	TPBRT_EXPECT_VEC3_NEAR(transform_point(ts, 1.0f, 0.0f, 0.0f), 7.0f, 0.0f, 0.0f);

	tpbrt_mat4_t st;
	tpbrt_mat4_multiply(&st, &scale, &translate);
	TPBRT_EXPECT_VEC3_NEAR(transform_point(st, 1.0f, 0.0f, 0.0f), 12.0f, 0.0f, 0.0f);
}

TEST(math, rotation_uses_degrees) {
	tpbrt_mat4_t r;
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_mat4_from_axis_angle(&r, vec3(0.0f, 0.0f, 1.0f), 90.0f);
	TPBRT_EXPECT_VEC3_NEAR(transform_point(r, 1.0f, 0.0f, 0.0f), 0.0f, 1.0f, 0.0f);
}

TEST(math, inverse) {
	tpbrt_mat4_t a;
	tpbrt_mat4_t b;
	tpbrt_mat4_t ab;
	tpbrt_mat4_t inv;
	tpbrt_mat4_t product;
	tpbrt_mat4_t identity;
	// NOLINTBEGIN(readability-magic-numbers)
	tpbrt_mat4_from_translation(&a, vec3(1.0f, -2.0f, 3.0f));
	tpbrt_mat4_from_axis_angle(&b, vec3(0.0f, 1.0f, 0.0f), 30.0f);
	// NOLINTEND(readability-magic-numbers)
	tpbrt_mat4_multiply(&ab, &a, &b);
	tpbrt_mat4_inverse(&inv, &ab);
	tpbrt_mat4_multiply(&product, &ab, &inv);
	tpbrt_mat4_identity(&identity);
	expect_mat_near(product, identity);
}

TEST(math, transpose) {
	tpbrt_mat4_t m;
	tpbrt_mat4_t t;
	// NOLINTNEXTLINE(readability-magic-numbers)
		for (tpbrt_int_t i = 0; i < 16; ++i) { m.m[i] = static_cast<tpbrt_float_t>(i); }
	tpbrt_mat4_transpose(&t, &m);
		for (tpbrt_int_t r = 0; r < 4; ++r) {
				for (tpbrt_int_t c = 0; c < 4; ++c) { EXPECT_EQ(t.rows[r].v[c], m.rows[c].v[r]); }
		}
}

TEST(math, equals_and_hash) {
	tpbrt_mat4_t a;
	tpbrt_mat4_t b;
	tpbrt_mat4_t c;
	// NOLINTBEGIN(readability-magic-numbers)
	tpbrt_mat4_from_translation(&a, vec3(1.0f, 2.0f, 3.0f));
	tpbrt_mat4_from_translation(&b, vec3(1.0f, 2.0f, 3.0f));
	tpbrt_mat4_from_translation(&c, vec3(1.0f, 2.0f, 3.5f));
	// NOLINTEND(readability-magic-numbers)

	EXPECT_EQ(tpbrt_mat4_equals(&a, &b), TPBRT_TRUE);
	EXPECT_EQ(tpbrt_mat4_hash(&a), tpbrt_mat4_hash(&b));
	EXPECT_EQ(tpbrt_mat4_equals(&a, &c), TPBRT_FALSE);
	EXPECT_NE(tpbrt_mat4_hash(&a), tpbrt_mat4_hash(&c));

	EXPECT_EQ(tpbrt_mat4_equals(&a, nullptr), TPBRT_FALSE);
	EXPECT_EQ(tpbrt_mat4_hash(nullptr), 0u);
}

TEST(math, size_mul) {
	constexpr tpbrt_size_t Max = std::numeric_limits<tpbrt_size_t>::max();
	tpbrt_size_t product	   = 1u;
	EXPECT_EQ(tpbrt_size_mul(0u, Max, &product), TPBRT_TRUE);
	EXPECT_EQ(product, 0u);
	EXPECT_EQ(tpbrt_size_mul(Max, 0u, &product), TPBRT_TRUE);
	EXPECT_EQ(product, 0u);
	EXPECT_EQ(tpbrt_size_mul(6u, 7u, &product), TPBRT_TRUE);
	EXPECT_EQ(product, 42u);
	EXPECT_EQ(tpbrt_size_mul(Max / 2u, 2u, &product), TPBRT_TRUE);
	EXPECT_EQ(product, Max - 1u);
	EXPECT_EQ(tpbrt_size_mul(Max / 2u + 1u, 2u, &product), TPBRT_FALSE);
	EXPECT_EQ(product, 0u) << "the lowest bits of the product";
	EXPECT_EQ(tpbrt_size_mul(Max, Max, &product), TPBRT_FALSE);
	EXPECT_EQ(product, 1u);
}

TEST(math, previous_power_of_two) {
	EXPECT_EQ(tpbrt_previous_power_of_two(0u), 1u);
	EXPECT_EQ(tpbrt_previous_power_of_two(1u), 1u);
	EXPECT_EQ(tpbrt_previous_power_of_two(3u), 2u);
	EXPECT_EQ(tpbrt_previous_power_of_two(100u), 64u);
	EXPECT_EQ(tpbrt_previous_power_of_two(128u), 128u);
	EXPECT_EQ(tpbrt_previous_power_of_two(0xFFFF'FFFFu), 0x8000'0000u);
}
