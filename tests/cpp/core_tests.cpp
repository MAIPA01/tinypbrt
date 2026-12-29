// Core building blocks of the C++ wrapper: wrapper views, string, array, result.
#include <cpp_test_helpers.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace tpbrt_cpp_test;

// views are regular, pointer sized values
static_assert(std::copyable<tpbrt::shape>);
static_assert(std::copyable<tpbrt::material>);
static_assert(std::copyable<tpbrt::spectrum>);
static_assert(sizeof(tpbrt::shape) == sizeof(void*));
static_assert(sizeof(tpbrt::shapes_list) == sizeof(void*));
static_assert(!std::is_default_constructible_v<tpbrt::shape>, "a view must always point to a C struct");

// an index of any integer type selects operator[], not the built-in subscript of the conversion to the C array or pointer
// (an int index on 32-bit targets, where std::ptrdiff_t is int)
template<class Array>
concept indexable_by_every_integer = requires (const Array& array) {
	array[0];
	array[0u];
	array[std::ptrdiff_t { 0 }];
	array[std::size_t { 0 }];
	array[short { 0 }];
};
static_assert(indexable_by_every_integer<tpbrt::mat4>);
static_assert(indexable_by_every_integer<tpbrt::array<tpbrt_float_t[4], tpbrt::float_t>>);
static_assert(indexable_by_every_integer<tpbrt::shapes_list>);

// a view cannot be created from a temporary C struct (it would dangle)
static_assert(!std::is_constructible_v<tpbrt::string, tpbrt_string_t&&>);
static_assert(std::is_constructible_v<tpbrt::string, const tpbrt_string_t&>);

// arrays are standard ranges whose iterators outlive the array object
static_assert(std::ranges::random_access_range<tpbrt::shapes_list>);
static_assert(std::ranges::sized_range<tpbrt::shapes_list>);
static_assert(std::ranges::borrowed_range<tpbrt::shapes_list>);
static_assert(std::ranges::borrowed_range<tpbrt::materials_list>);
static_assert(std::ranges::random_access_range<tpbrt::float_array>);
static_assert(std::ranges::contiguous_range<tpbrt::float_array>, "identity arrays iterate the C data directly");
static_assert(std::random_access_iterator<tpbrt::shapes_list::iterator>);
static_assert(std::same_as<std::ranges::range_value_t<tpbrt::shapes_list>, tpbrt::shape>);

// tpbrt::array over a pointer and a count is a view, tpbrt::array over std::array owns its elements.
using float_span_array	= tpbrt::array<std::span<const tpbrt::float_t>>;
using owned_point_array = tpbrt::array<std::array<tpbrt_point3_t, 4>, tpbrt::point3>;
static_assert(std::ranges::contiguous_range<float_span_array>);
static_assert(std::ranges::borrowed_range<float_span_array>);
static_assert(std::ranges::random_access_range<owned_point_array>);
static_assert(!std::ranges::borrowed_range<owned_point_array>, "iterators of an owning array point into it");
static_assert(std::same_as<std::ranges::range_value_t<owned_point_array>, tpbrt::point3>);

// the scene owns the C memory
static_assert(!std::copyable<tpbrt::scene>);
static_assert(std::movable<tpbrt::scene>);
static_assert(std::derived_from<tpbrt::scene, tpbrt::scene_view>);

// every variant alternative is a distinct type, so std::visit can tell them apart
static_assert(!std::same_as<tpbrt::texture_fbm_params, tpbrt::texture_wrinkled_params>);
static_assert(!std::same_as<tpbrt::texture_fbm_params, tpbrt::texture_windy_params>);
static_assert(!std::same_as<tpbrt::texture_mapping_spherical_params, tpbrt::texture_mapping_cylindrical_params>);
static_assert(!std::same_as<tpbrt::blackbody, tpbrt::float_t>);

TEST(cpp_version, macros_equal_project_version) {
	EXPECT_EQ(std::string_view(TPBRT_VERSION_STRING), TINYPBRT_PROJECT_VERSION);
	EXPECT_EQ(std::string_view(TPBRT_VERSION), TPBRT_VERSION_STRING);
	constexpr tpbrt::int_t MajorWeight = 10'000;
	constexpr tpbrt::int_t MinorWeight = 100;
	static_assert(TPBRT_VERSION_INT ==
				  (TPBRT_VERSION_MAJOR * MajorWeight) + (TPBRT_VERSION_MINOR * MinorWeight) + TPBRT_VERSION_PATCH);
	EXPECT_EQ(std::string_view(TPBRT_LAST_UPDATE_DATE), std::to_string(TPBRT_LAST_UPDATE_DAY) + "." +
														  std::to_string(TPBRT_LAST_UPDATE_MONTH) + "." +
														  std::to_string(TPBRT_LAST_UPDATE_YEAR));
}

TEST(cpp_string, compares_characters_not_pointers) {
	constexpr tpbrt::char_t AText[] = "glass";
	constexpr tpbrt::char_t BText[] = "glass";
	const tpbrt_string_t a_native { .data = AText, .size = 5 };
	const tpbrt_string_t b_native { .data = BText, .size = 5 };
	constexpr tpbrt_string_t CNative { .data = "gold", .size = 4 };
	const tpbrt::string a = a_native;
	const tpbrt::string b = b_native;
	const tpbrt::string c = CNative;

	EXPECT_EQ(a, b);
	EXPECT_NE(a, c);
	EXPECT_TRUE(a < c); // "glass" < "gold"
	EXPECT_EQ(a, std::string_view("glass"));
	EXPECT_EQ(a.to_string_view(), "glass");
	EXPECT_EQ(std::string(a.begin(), a.end()), "glass");
	EXPECT_EQ(a.size(), 5u);
	EXPECT_FALSE(a.empty());

	constexpr tpbrt_string_t EmptyNative { .data = nullptr, .size = 0 };
	const tpbrt::string empty = EmptyNative;
	EXPECT_TRUE(empty.empty());
	EXPECT_EQ(empty.to_string_view(), std::string_view());
}

TEST(cpp_array, indexing_iteration_and_bounds) {
	const tpbrt::scene s			= load("WorldBegin\n"
										   "Shape \"sphere\" \"float radius\" 1\n"
										   "Shape \"sphere\" \"float radius\" 2\n"
										   "Shape \"sphere\" \"float radius\" 3\n");
	const tpbrt::shapes_list shapes = s.shapes();
	ASSERT_EQ(shapes.size(), 3u);
	EXPECT_FALSE(shapes.empty());
	EXPECT_EQ(shapes.data(), s.native().shapes.shapes);

	EXPECT_FLOAT_EQ(shapes[0].as_sphere()->radius(), 1.0f);
	EXPECT_FLOAT_EQ(shapes.front().as_sphere()->radius(), 1.0f);
	EXPECT_FLOAT_EQ(shapes.back().as_sphere()->radius(), 3.0f);
	ASSERT_TRUE(shapes.at(2).has_value());
	EXPECT_FLOAT_EQ(shapes.at(2)->as_sphere()->radius(), 3.0f);
	EXPECT_EQ(shapes.at(3).error(), tpbrt::result::IndexOutOfRange);

	std::vector<tpbrt::float_t> radii;
		for (const tpbrt::shape shape : shapes) { radii.push_back(shape.as_sphere()->radius()); }
	const std::vector<tpbrt::float_t> expected_radii { 1.0f, 2.0f, 3.0f };
	EXPECT_EQ(radii, expected_radii);

	// iterators work with the standard algorithms, also when the array object is a temporary (borrowed range)
	constexpr tpbrt::float_t MinRadius = 1.5f;
	const auto it =
	  std::ranges::find_if(s.shapes(), [](const tpbrt::shape shape) { return shape.as_sphere()->radius() > MinRadius; });
	ASSERT_NE(it, s.shapes().end());
	EXPECT_FLOAT_EQ((*it).as_sphere()->radius(), 2.0f);
	EXPECT_EQ(std::ranges::distance(s.shapes()), 3);
	EXPECT_EQ(s.shapes().end() - s.shapes().begin(), 3);

	auto radii_view = s.shapes() | std::views::transform([](const tpbrt::shape shape) { return shape.as_sphere()->radius(); });
	EXPECT_FLOAT_EQ(*std::ranges::max_element(radii_view), 3.0f);
}

TEST(cpp_array, compares_elements) {
	const tpbrt::scene a = load("WorldBegin\nShape \"sphere\" \"float radius\" 1\n");
	const tpbrt::scene b = load("WorldBegin\nShape \"sphere\" \"float radius\" 1\n");
	const tpbrt::scene c = load("WorldBegin\nShape \"sphere\" \"float radius\" 2\n");
	EXPECT_EQ(a.shapes(), b.shapes());
	EXPECT_NE(a.shapes(), c.shapes());
	EXPECT_TRUE(a.shapes() < c.shapes());
	EXPECT_EQ(a.shapes()[0], b.shapes()[0]);
}

TEST(cpp_array, fixed_size_c_arrays) {
	const tpbrt::scene s = load("Camera \"perspective\" \"float screenwindow\" [ -2 2 -1 1 ]\nWorldBegin\n");
	const auto window	 = s.camera().as_perspective()->screen_window();
	static_assert(decltype(window)::Extent == 4);
	ASSERT_EQ(window.size(), 4u);
	EXPECT_FLOAT_EQ(window[0], -2.0f);
	EXPECT_FLOAT_EQ(window[3], 1.0f);
}

TEST(cpp_result, value_and_error) {
	static_assert(std::is_same_v<tpbrt::expected<tpbrt::int_t>, mstd::expected<tpbrt::int_t, tpbrt::result>>);

	constexpr tpbrt::expected<tpbrt::int_t> Ok = 5;
	EXPECT_TRUE(Ok.has_value());
	EXPECT_EQ(*Ok, 5);
	EXPECT_EQ(Ok.error_or(tpbrt::result::Success), tpbrt::result::Success);

	constexpr tpbrt::expected<tpbrt::int_t> Failed = tpbrt::unexpected(tpbrt::result::NotFound);
	EXPECT_FALSE(Failed.has_value());
	EXPECT_EQ(Failed.error(), tpbrt::result::NotFound);
	EXPECT_EQ(Failed, tpbrt::unexpected(tpbrt::result::NotFound));
	EXPECT_EQ(Failed.value_or(7), 7);
}

TEST(cpp_result, lookups_in_a_chain) {
	const auto loaded = tpbrt::load_scene_from_memory("WorldBegin\nMakeNamedMaterial \"gold\" \"string type\" \"conductor\"\n");
	ASSERT_TRUE(loaded);
	const auto type_of = [&](const std::string_view name) {
		return loaded->materials().at(name).transform([](const tpbrt::material& material) { return material.type(); });
	};
	EXPECT_EQ(type_of("gold"), tpbrt::material_type::Conductor);
	EXPECT_EQ(type_of("silver"), tpbrt::unexpected(tpbrt::result::NotFound));
}

TEST(cpp_error, messages) {
	EXPECT_EQ(tpbrt::get_result_message(tpbrt::result::Success), "Success");
	EXPECT_EQ(tpbrt::get_result_message(tpbrt::result::ParamTypeMismatch),
	  "Parameter is declared with a different type than expected (e.g. \"string radius\" instead of \"float radius\")");
	EXPECT_EQ(tpbrt::get_result_message(static_cast<tpbrt::result>(TPBRT_RESULT_MAX_NUM + 1)), "Unknown result");
		for (const auto code : mstd::enum_range<tpbrt::result>) {
			EXPECT_NE(tpbrt::get_result_message(code), "Unknown result") << tpbrt::to_string(code);
		}
	// the name of the value (like every enum of the wrapper), not the message
	static_assert(tpbrt::to_string(tpbrt::result::ParamTypeMismatch) == "ParamTypeMismatch");
	// C and C++ error codes are the same values
	EXPECT_EQ(static_cast<tpbrt::int_t>(tpbrt::result::InvalidScatteringBuiltin), TPBRT_ERROR_INVALID_SCATTERING_BUILTIN);
	EXPECT_EQ(static_cast<tpbrt::int_t>(tpbrt::result::MaxNum), TPBRT_RESULT_MAX_NUM);
}

TEST(cpp_core, arrays_made_on_the_fly) {
	static constexpr std::array<tpbrt::float_t, 3> Values = { 1.0f, 2.0f, 3.0f };

	constexpr tpbrt::array<std::span<const tpbrt::float_t>> View(Values.data(), Values.size());
	EXPECT_EQ(View.size(), Values.size());
	EXPECT_EQ(View[1], Values[1]);
	EXPECT_TRUE(tpbrt::array<std::span<const tpbrt::float_t>>(nullptr, Values.size()).empty());

	constexpr tpbrt::array<std::array<tpbrt::float_t, Values.size()>> Owned(Values, 2);
	static_assert(Owned.size() == 2 && Owned.back() == Values[1], "only the first count elements are used");
	EXPECT_EQ(Owned.at(2).error(), tpbrt::result::IndexOutOfRange);
	EXPECT_TRUE(std::ranges::equal(Owned, View.to_span().first(2)));
}
