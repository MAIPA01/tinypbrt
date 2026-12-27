// The C++ wrapper used through import tinypbrt; (TINYPBRT_BUILD_MODULES): the names of namespace tpbrt and the mstd types
// of the API are exported, the iterators of the views are borrowed ranges also in importers.
#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <ranges>
#include <string_view>
#include <unordered_set>

import tinypbrt;

namespace {
	constexpr std::string_view Scene = "WorldBegin\n"
									   "Texture \"dots\" \"float\" \"dots\"\n"
									   "Shape \"sphere\" \"float radius\" [ 2 ]\n"
									   "Shape \"sphere\" \"float radius\" [ 3 ]\n";

	constexpr tpbrt::load_options Options =
	  tpbrt::load_options(tpbrt::load_option_flag::GenerateTextureImages)
		.set_texture_image_size(mstd::uvec2(4u, 2u))
		.set_texture_image_resolution([](const tpbrt::texture& /*texture*/, const tpbrt::textures_list& /*textures*/,
										const mstd::uvec2& size) -> std::optional<mstd::uvec2> { return size * 2u; });
} // namespace

static_assert(std::ranges::borrowed_range<tpbrt::shapes_list>);
static_assert(Options.validate() == tpbrt::result::Success);

TEST(cpp_module, load_and_read) {
	const auto loaded = tpbrt::load_scene_from_memory<Options>(Scene.data());
	ASSERT_TRUE(loaded) << tpbrt::get_result_message(loaded.get_error());

	const auto shapes = loaded->shapes();
	ASSERT_EQ(shapes.size(), 2u);
	const auto largest = std::ranges::max(shapes, {}, [](const tpbrt::shape shape) { return shape.as_sphere()->radius(); });
	EXPECT_EQ(largest.as_sphere()->radius(), 3.0f);

	const auto images = loaded->texture_images();
	ASSERT_TRUE(images);
	EXPECT_EQ(images->at(images->textures()[0])->width(), 8u);
}

TEST(cpp_module, hashes_and_types_of_mstd) {
	const auto loaded = tpbrt::load_scene_from_memory("WorldBegin\nMaterial \"diffuse\"\nTranslate 1 2 3\nShape \"sphere\"\n");
	ASSERT_TRUE(loaded);
	const tpbrt::shape sphere = loaded->shapes()[0];
	const std::unordered_set<tpbrt::material_handle> materials { sphere.material() };
	EXPECT_TRUE(materials.contains(sphere.material()));

	const auto transform = tpbrt::get_transform(loaded->transforms(), sphere.transform().start_transform());
	ASSERT_TRUE(transform);
	const mstd::mat<4, 4, float> matrix = transform->to_mat();
	EXPECT_TRUE((matrix[3] == mstd::vec<4, float>(1.0f, 2.0f, 3.0f, 1.0f))) << "translation";
}
