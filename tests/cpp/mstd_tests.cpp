// Conversions to the types of mstd (mstd::vec, mstd::mat) and the hashes of the wrapper.
#include <cpp_test_helpers.hpp>

#include <algorithm>
#include <functional>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace tpbrt_cpp_test;

static_assert(std::is_same_v<decltype(std::declval<tpbrt::vec2>().to_vec()), mstd::vec2>);
static_assert(std::is_same_v<decltype(std::declval<tpbrt::rgb>().to_vec()), mstd::vec3>);
static_assert(std::is_same_v<decltype(std::declval<tpbrt::vec4>().to_vec()), mstd::vec4>);
static_assert(std::is_same_v<decltype(std::declval<tpbrt::mat4>().to_mat()), mstd::mat4>);

TEST(cpp_mstd, vectors) {
	tpbrt_vec4_t native4 = {};
	native4.x			 = 1.0f;
	native4.y			 = 2.0f;
	native4.z			 = 3.0f;
	native4.w			 = 4.0f;
	tpbrt_vec3_t native3 = {};
	std::copy_n(std::begin(native4.v), std::size(native3.v), std::begin(native3.v));
	tpbrt_vec2_t native2 = {};
	std::copy_n(std::begin(native4.v), std::size(native2.v), std::begin(native2.v));
	EXPECT_EQ(tpbrt::vec2(native2).to_vec(), mstd::vec2(1.0f, 2.0f));
	EXPECT_EQ(tpbrt::vec3(native3).to_vec(), mstd::vec3(1.0f, 2.0f, 3.0f));
	EXPECT_EQ(tpbrt::vec4(native4).to_vec(), mstd::vec4(1.0f, 2.0f, 3.0f, 4.0f));
}

TEST(cpp_mstd, matrices) {
	const tpbrt::scene loaded = load("WorldBegin\nTranslate 1 2 3\nScale 2 3 4\nShape \"sphere\"\n");
	const auto transform	  = tpbrt::get_transform(loaded.transforms(), loaded.shapes()[0].transform().start_transform());
	ASSERT_TRUE(transform);
	const tpbrt::mat4 native = *transform;
	const mstd::mat4 matrix	 = native.to_mat();
		// the element in a row and a column is the same
		for (tpbrt::size_t row = 0; row != tpbrt::mat4::RowsCount; ++row) {
				for (tpbrt::size_t column = 0; column != tpbrt::mat4::RowLength; ++column) {
					EXPECT_EQ(matrix[column][row], native[row][column]) << row << ", " << column;
				}
		}
	// a point is scaled, then translated
	EXPECT_EQ(matrix * mstd::vec4(1.0f, 1.0f, 1.0f, 1.0f), mstd::vec4(3.0f, 5.0f, 7.0f, 1.0f));
}

TEST(cpp_mstd, hash_of_handles) {
	const tpbrt::scene loaded = load("WorldBegin\nMaterial \"diffuse\"\nShape \"sphere\"\nShape \"disk\"\n"
									 "Material \"conductor\"\nShape \"sphere\"\n");
	std::unordered_map<tpbrt::material_handle, int> shapes_of;
		for (const tpbrt::shape shape : loaded.shapes()) { ++shapes_of[shape.material()]; }
	EXPECT_EQ(shapes_of.size(), 2u);
	EXPECT_EQ(shapes_of[loaded.shapes()[0].material()], 2);
	EXPECT_EQ(shapes_of[loaded.shapes()[2].material()], 1);
}

TEST(cpp_mstd, hash_of_strings) {
	const tpbrt::scene loaded = load("WorldBegin\nMakeNamedMaterial \"gold\" \"string type\" \"conductor\"\n");
	const tpbrt::string name  = loaded.materials()[0].name();
	const std::hash<tpbrt::string> hash;
	EXPECT_EQ(hash(name), hash("gold"));
	EXPECT_EQ(hash(name), std::hash<std::string_view>()("gold"));

	const std::unordered_set<tpbrt::string, std::hash<tpbrt::string>, std::equal_to<>> names { name };
	EXPECT_TRUE(names.contains(std::string_view("gold")));
	EXPECT_FALSE(names.contains(std::string_view("silver")));
}

TEST(cpp_mstd, hash_of_load_option_flags) {
	using enum tpbrt::load_option_flag;
	const std::unordered_map<tpbrt::load_option_flags, std::string_view> names {
		{ SkipLights | SkipShapes, "cameras and materials" },
		{ SkipMaterials,		   "geometry"				   },
	};
	EXPECT_EQ(names.at(SkipShapes | SkipLights), "cameras and materials");
	EXPECT_EQ(names.at(SkipMaterials), "geometry");
	EXPECT_FALSE(names.contains(SkipShapes));
}
