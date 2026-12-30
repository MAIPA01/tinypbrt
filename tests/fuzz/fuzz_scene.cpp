// libFuzzer target: the scene parser of the C library with load options from the first bytes. Every input loads or gives
// one of the error codes, the same in every load, and leaves no allocated block (the allocator of the load options
// counts them). Inputs with Include or Import are skipped: they read files.
#include <tinypbrt/tinypbrt.h>

#include <fuzzer/FuzzedDataProvider.h>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}

	/// @brief Allocator which counts the blocks it gave and did not get back.
	struct counting_allocator {
		std::int64_t blocks = 0;

		static void* allocate(void* const user, const tpbrt_size_t size) {
			++static_cast<counting_allocator*>(user)->blocks;
			return std::malloc(size); // NOLINT(cppcoreguidelines-no-malloc)
		}

		static void deallocate(void* const user, void* const ptr, const tpbrt_size_t /*size*/) {
			--static_cast<counting_allocator*>(user)->blocks;
			std::free(ptr); // NOLINT(cppcoreguidelines-no-malloc)
		}
	};

	/// @brief Load options which read no files (no images, no spectrum files).
	constexpr std::array<tpbrt_uint_t, 24> Flags = { TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH,
		TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH, TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH,
		TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH, TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH,
		TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION, TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION,
		TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS,
		TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS,
		TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS, TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA,
		TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING, TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS,
		TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES, TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS, TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES,
		TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS, TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS, TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES,
		TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS, TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS, TPBRT_LOAD_OPTION_FLAG_NONE };

	/// @brief Loads the scene, frees it and checks that every block came back.
	tpbrt_result_t load(const std::string& text, const tpbrt_uint_t flags, tpbrt_size_t* const shapes) {
		counting_allocator counter;
		tpbrt_allocator_t allocator {};
		allocator.allocate			 = &counting_allocator::allocate;
		allocator.deallocate		 = &counting_allocator::deallocate;
		allocator.user_data			 = &counter;
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		options.allocator			 = &allocator;
		tpbrt_scene_t scene;
		const tpbrt_result_t res = tpbrt_scene_load_from_memory_ex(text.c_str(), ".", &options, &scene);
			if (res == TPBRT_SUCCESS) {
				*shapes = scene.shapes.count;
				tpbrt_scene_free(&scene);
			}
		require(counter.blocks == 0);
		return res;
	}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* const data, const std::size_t size) {
	FuzzedDataProvider provider(data, size);
	tpbrt_uint_t flags = 0u;
		for (const tpbrt_uint_t flag : Flags) { flags |= provider.ConsumeBool() ? flag : 0u; }
	const std::string text = provider.ConsumeRemainingBytesAsString();
		if (text.find("Include") != std::string::npos || text.find("Import") != std::string::npos) { return -1; }

	tpbrt_size_t shapes		 = 0u;
	const tpbrt_result_t res = load(text, flags, &shapes);
	require(res >= TPBRT_RESULT_MIN_NUM && res <= TPBRT_RESULT_MAX_NUM);
	// the same result in every load
	tpbrt_size_t again = 0u;
	require(load(text, flags, &again) == res && again == shapes);
	return 0;
}
