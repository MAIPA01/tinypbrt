// NOLINTBEGIN(readability-function-cognitive-complexity, readability-magic-numbers)
#include <pch.hpp>

#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/scene.h>

#include <test_helpers.hpp>

#include <cstring>
#include <limits>
#include <string>
#include <thread>
#include <vector>

using namespace tpbrt_test;

namespace {
	/* clang-format off */
	const tpbrt_char_t* const SceneSource =
		"LookAt 0 0 -5  0 0 0  0 1 0\nCamera \"perspective\" \"float fov\" 45\n"
		"WorldBegin\n"
		"LightSource \"point\" \"blackbody I\" 3000\n"
		"Texture \"checks\" \"spectrum\" \"checkerboard\" \"rgb tex1\" [ .1 .1 .1 ] \"rgb tex2\" [ .8 .8 .8 ]\n"
		"MakeNamedMaterial \"red\" \"string type\" \"diffuse\" \"texture reflectance\" \"checks\"\n"
		"ObjectBegin \"tri\"\n"
		"  Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n"
		"ObjectEnd\n"
		"AttributeBegin\n"
		"  NamedMaterial \"red\"\n  Translate 1 2 3\n  Shape \"sphere\" \"float radius\" 0.5\n"
		"  ObjectInstance \"tri\"\n"
		"AttributeEnd\n";
	/* clang-format on */

	/// test_scene with every named list past its linear search limit, so the name indexes grow too.
	std::string named_lists_source() {
		static const tpbrt_int_t NamedCount = 12;
		std::string source					= "Camera \"perspective\"\nWorldBegin\n";
			for (tpbrt_int_t i = 0; i < NamedCount; ++i) {
				const std::string id = std::to_string(i);
				source += "Texture \"t" + id + "\" \"float\" \"constant\" \"float value\" 0.5\n";
				source += "MakeNamedMaterial \"m" + id + "\" \"string type\" \"diffuse\"\n";
				source += "MakeNamedMedium \"f" + id + "\" \"string type\" \"homogeneous\"\n";
				source += "ObjectBegin \"o" + id + "\"\n  Shape \"disk\"\nObjectEnd\n";
			}
		source += "Material \"conductor\"\nAreaLightSource \"diffuse\" \"blackbody L\" 5000\nShape \"sphere\"\n";
		source += "ObjectInstance \"o3\"\n";
		return source;
	}

} // namespace

TEST(memory, custom_allocator_gets_every_block_back_with_its_size) {
	const tpbrt_uint_t flag_sets[] = { 0u, TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH |
											 TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS |
											 TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB |
											 TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS };
	const bool reallocate[]		   = { true, false };
		for (const bool with_reallocate : reallocate) {
				for (const tpbrt_uint_t flags : flag_sets) {
					counting_allocator counter(with_reallocate);
					const tpbrt_load_options_t options = options_with_allocator(&counter.native, flags);
					tpbrt_scene_t scene;
					ASSERT_EQ(tpbrt_scene_load_from_memory_ex(SceneSource, ".", &options, &scene), TPBRT_SUCCESS);
					EXPECT_GT(counter.blocks.load(), 0) << "the scene lives in blocks of the allocator";
					EXPECT_EQ(scene.shapes.count, (flags & TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES) != 0u ? 2u : 1u);
					tpbrt_scene_free(&scene);
					EXPECT_EQ(counter.blocks.load(), 0) << "flags " << flags;
					EXPECT_EQ(counter.bytes.load(), 0) << "flags " << flags;
				}
		}
}

TEST(memory, allocator_is_used_for_the_file_and_only_for_its_scene) {
	const temp_dir dir;
	const std::string main = dir.write("main.pbrt", std::string(SceneSource) + "Include \"more.pbrt\"\n");
	dir.write("more.pbrt", "Shape \"disk\"\n");

	counting_allocator counter;
	const tpbrt_load_options_t options = options_with_allocator(&counter.native);
	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &options, &scene), TPBRT_SUCCESS);
	const tpbrt_longlong_t calls = counter.calls.load();

	// a scene without an allocator uses malloc, even on the thread that just used the custom one
	const test_scene plain(SceneSource);
	ASSERT_TRUE(plain.ok()) << plain.error();
	EXPECT_EQ(counter.calls.load(), calls);

	tpbrt_scene_free(&scene);
	EXPECT_EQ(counter.blocks.load(), 0);
	EXPECT_EQ(counter.bytes.load(), 0);
}

TEST(memory, one_failed_allocation_does_not_lose_attributes) {
	static const tpbrt_char_t* const Source = "WorldBegin\n"
											  "Attribute \"shape\" \"float radius\" 2\n"
											  "Attribute \"light\" \"float scale\" 3\n"
											  "Attribute \"material\" \"float roughness\" 0.25\n"
											  "Attribute \"medium\" \"float g\" 0.5\n"
											  "Attribute \"texture\" \"float value\" 4\n"
											  "AttributeBegin\nAttributeEnd\n"
											  "Shape \"sphere\"\nLightSource \"point\"\nMaterial \"conductor\"\n"
											  "MakeNamedMedium \"m\" \"string type\" \"homogeneous\"\n"
											  "Texture \"t\" \"float\" \"constant\"\n";
	bool failed								= true;
		for (tpbrt_longlong_t call = 0; failed; ++call) {
			counting_allocator counter;
			counter.fail_after				   = call;
			counter.fail_once				   = true;
			const tpbrt_load_options_t options = options_with_allocator(&counter.native);
			tpbrt_scene_t scene;
			const tpbrt_result_t res = tpbrt_scene_load_from_memory_ex(Source, ".", &options, &scene);
			failed					 = counter.calls.load() > call;
				if (res != TPBRT_SUCCESS) {
					ASSERT_EQ(res, TPBRT_ERROR_OUT_OF_MEMORY) << "failing call " << call;
					continue;
				}
			// e.g. a list that could not be shrunk
			EXPECT_EQ(scene.shapes.shapes[0].as.sphere.radius, 2.0f) << "failing call " << call;
			EXPECT_EQ(scene.lights.lights_sources.lights[0].scale, 3.0f) << "failing call " << call;
			EXPECT_EQ(
			  scene.materials.materials[scene.materials.count - 1u]
				.as.conductor.roughness_params.u_roughness.as.spectrum.as.constant,
			  0.25f
			) << "failing call "
			  << call;
			EXPECT_EQ(scene.medias.medias[0].as.homogeneous.g, 0.5f) << "failing call " << call;
			EXPECT_EQ(scene.textures.textures[0].as.constant.value.as.spectrum.as.constant, 4.0f) << "failing call " << call;
			tpbrt_scene_free(&scene);
		}
}

TEST(memory, out_of_memory_at_any_point_leaks_nothing) {
	const tpbrt_uint_t flags = TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES |
							   TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB;
	expect_no_leaks_when_memory_runs_out(SceneSource, flags);
	expect_no_leaks_when_memory_runs_out(named_lists_source().c_str(), flags);
	expect_no_leaks_when_memory_runs_out(named_lists_source().c_str(), TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
}

TEST(memory, out_of_memory_in_continued_directives_and_owned_fields_leaks_nothing) {
	const temp_dir dir;
	std::ignore = dir.write("material.pbrt", R"(Material "coatedconductor" "spectrum conductor.eta" [ 400 1 700 2 ])");
	const std::string source =
	  "Sampler \"pmj02bn\"\n"
	  "MakeNamedMedium \"m\" \"string type\" \"nanovdb\" \"string filename\" \"a.nvdb\" \"string gridname\" \"g\"\n"
	  "WorldBegin\nInclude \"material.pbrt\"\n\"spectrum interface.eta\" [ 400 1 700 2 ]\n"
	  "Material \"coatedconductor\" \"spectrum reflectance\" [ 400 .1 700 .2 ] \"string normalmap\" \"n.png\"\n"
	  "Material \"hair\" \"spectrum color\" [ 400 .1 700 .2 ]\n"
	  "ObjectBegin \"o\"\nShape \"bilinearmesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0 1 1 0]"
	  " \"integer faceIndices\" [5] \"string emissionfilename\" \"light.png\"\nObjectEnd\n"
	  "ObjectInstance \"o\"\nObjectInstance \"o\"\n";
	const tpbrt_uint_t flag_sets[] = { 0u,
		TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES | TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB,
		TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS };
		for (const tpbrt_uint_t flags : flag_sets) {
			expect_no_leaks_when_memory_runs_out(source.c_str(), flags, dir.path().c_str());
		}
}

TEST(memory, threads_use_their_own_allocators) {
	constexpr tpbrt_int_t Threads = 4;
	std::vector<counting_allocator> counters(Threads);
	std::vector<tpbrt_result_t> errors(Threads, TPBRT_SUCCESS);
	std::vector<std::thread> threads;
	threads.reserve(Threads);
		for (tpbrt_int_t t = 0; t < Threads; ++t) {
			threads.emplace_back([&counters, &errors, t] {
				for (tpbrt_int_t i = 0; i < 20 && errors[t] == TPBRT_SUCCESS; ++i) {
					const tpbrt_load_options_t options = options_with_allocator(&counters[t].native);
					tpbrt_scene_t scene;
					errors[t] = tpbrt_scene_load_from_memory_ex(SceneSource, ".", &options, &scene);
						if (errors[t] == TPBRT_SUCCESS) { tpbrt_scene_free(&scene); }
				}
			});
		}
		for (std::thread& thread : threads) { thread.join(); }
		for (tpbrt_int_t t = 0; t < Threads; ++t) {
			EXPECT_EQ(errors[t], TPBRT_SUCCESS);
			EXPECT_GT(counters[t].calls.load(), 0);
			EXPECT_EQ(counters[t].blocks.load(), 0);
			EXPECT_EQ(counters[t].bytes.load(), 0);
		}
}

TEST(memory, every_block_goes_back_to_its_allocator) {
	counting_allocator owner;
	const tpbrt_load_options_t options = options_with_allocator(&owner.native);
	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_memory_ex(SceneSource, ".", &options, &scene), TPBRT_SUCCESS);

	// a copy of the structure freed on another thread, which is loading with its own allocator meanwhile
	tpbrt_scene_t moved = scene;
	counting_allocator other;
	std::thread([&moved, &other] {
		const tpbrt_load_options_t other_options = options_with_allocator(&other.native);
		tpbrt_scene_t other_scene;
		ASSERT_EQ(tpbrt_scene_load_from_memory_ex(SceneSource, ".", &other_options, &other_scene), TPBRT_SUCCESS);
		tpbrt_scene_free(&moved);
		tpbrt_scene_free(&other_scene);
	}).join();
	EXPECT_EQ(owner.blocks.load(), 0);
	EXPECT_EQ(other.blocks.load(), 0);

	// a freed scene is empty, so freeing it again does nothing
	EXPECT_EQ(moved.internal, nullptr);
	EXPECT_EQ(moved.shapes.shapes, nullptr);
	tpbrt_scene_free(&moved);
}

TEST(memory, scene_without_its_internal_data_is_still_freed) {
	counting_allocator counter;
	const tpbrt_load_options_t options = options_with_allocator(&counter.native);
	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_memory_ex(SceneSource, ".", &options, &scene), TPBRT_SUCCESS);

	// every block knows its allocator: without the internal data only that one block stays
	tpbrt_scene_internal_t* const internal = scene.internal;
	scene.internal						   = nullptr;
	tpbrt_scene_free(&scene);
	EXPECT_EQ(counter.blocks.load(), 1);

	scene.internal = internal;
	tpbrt_scene_free(&scene);
	EXPECT_EQ(counter.blocks.load(), 0);
	EXPECT_EQ(counter.bytes.load(), 0);
}

TEST(memory, incomplete_allocator_is_rejected) {
	counting_allocator counter;
	counter.native.deallocate		   = nullptr;
	const tpbrt_load_options_t options = options_with_allocator(&counter.native);
	const test_scene s("WorldBegin\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
	tpbrt_scene_t scene;
	EXPECT_EQ(tpbrt_scene_load_from_file_ex("missing.pbrt", &options, &scene), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
	EXPECT_EQ(counter.calls.load(), 0);
}

TEST(memory, scene_without_extensions) {
	const test_scene s(SceneSource);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->extensions, nullptr);
	EXPECT_NE(s->internal, nullptr);
	EXPECT_EQ(tpbrt_scene_find_extension(&*s, TPBRT_SCENE_EXTENSION_TYPE_IMAGES), nullptr);
	EXPECT_EQ(tpbrt_scene_find_extension(nullptr, TPBRT_SCENE_EXTENSION_TYPE_IMAGES), nullptr);

	// a zeroed scene (e.g. after a failed load) can always be freed
	tpbrt_scene_t zeroed;
	std::memset(&zeroed, 0, sizeof(zeroed));
	tpbrt_scene_free(&zeroed);
	tpbrt_scene_free(nullptr);
}

TEST(memory, malloc_array) {
	constexpr tpbrt_size_t Max = std::numeric_limits<tpbrt_size_t>::max();
	void* const block		   = tpbrt_malloc_array(3u, sizeof(tpbrt_uint_t));
	EXPECT_NE(block, nullptr);
	tpbrt_free(block);
	void* const empty = tpbrt_malloc_array(0u, sizeof(tpbrt_uint_t));
	EXPECT_NE(empty, nullptr) << "like tpbrt_malloc(0)";
	tpbrt_free(empty);
	// the size of the array does not fit in tpbrt_size_t
	EXPECT_EQ(tpbrt_malloc_array(Max / 2u, 4u), nullptr);
	EXPECT_EQ(tpbrt_calloc(Max / 2u, 4u), nullptr);
}

// NOLINTEND(readability-function-cognitive-complexity, readability-magic-numbers)
