// NOLINTBEGIN(readability-function-cognitive-complexity)
// fprintf_s of C11 Annex K, where the C library has it
#define __STDC_WANT_LIB_EXT1__ 1 // NOLINT(bugprone-reserved-identifier,readability-identifier-naming)
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <tinypbrt/tinypbrt.h>

static tpbrt_int_t failures = 0;

/* fprintf_s (C11 Annex K) on stderr where the C library has it (MSVC, __STDC_LIB_EXT1__), fprintf elsewhere (glibc,
 * musl, macOS do not have Annex K) */
#if defined(__GNUC__)
__attribute__((format(printf, 1, 2)))
#endif
static void report(const tpbrt_char_t* const format, ...) {
	va_list args;
	va_start(args, format);
#if defined(__STDC_LIB_EXT1__) || defined(_MSC_VER)
	vfprintf_s(stderr, format, args);
#else
	vfprintf(stderr, format, args);
#endif
	va_end(args);
}

#define CHECK(cond)                                                                 \
		do {                                                                        \
				if (!(cond)) {                                                      \
					report("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
					++failures;                                                     \
				}                                                                   \
	} while (0)

/* clang-format off */
static const tpbrt_char_t* const SCENE_STR = "LookAt 0 0 -5  0 0 0  0 1 0\n"
								 "Camera \"perspective\" \"float fov\" 45\n"
								 "Film \"rgb\" \"integer xresolution\" 400 \"integer yresolution\" 400\n"
								 "WorldBegin\n"
								 "LightSource \"point\" \"point3 from\" [ 0 4 0 ] \"blackbody I\" 3000\n"
								 "AttributeBegin\n"
								 "  Material \"diffuse\" \"rgb reflectance\" [ .8 .2 .2 ]\n"
								 "  Translate 1 2 3\n"
								 "  Shape \"sphere\" \"float radius\" 0.5\n"
								 "AttributeEnd\n";
/* clang-format on */

static void print_error(const tpbrt_result_t res) {
	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_char_t message[128];
	tpbrt_get_result_message(res, message, sizeof(message));
	report("tinypbrt error %d: %s\n", (int)res, message);
}

int main(void) {
	// the version macros (in C) equal project() of CMakeLists.txt
	CHECK(strcmp(TPBRT_VERSION_STRING, TINYPBRT_PROJECT_VERSION) == 0);
	CHECK(strcmp(TPBRT_VERSION, TPBRT_VERSION_STRING) == 0);
	CHECK(TPBRT_VERSION_INT == (TPBRT_VERSION_MAJOR * 10000) + (TPBRT_VERSION_MINOR * 100) + TPBRT_VERSION_PATCH);

	tpbrt_scene_t scene;
	const tpbrt_result_t res = tpbrt_scene_load_from_memory(SCENE_STR, ".", &scene);
		if (res != TPBRT_SUCCESS) {
			print_error(res);
			return 1;
		}

	CHECK(scene.camera.type == TPBRT_CAMERA_TYPE_PERSPECTIVE);
	// NOLINTNEXTLINE(readability-magic-numbers)
	CHECK(scene.camera.as.perspective.fov == 45.0f);
	CHECK(scene.film.x_resolution == 400u);
	CHECK(scene.lights.lights_sources.count == 1u);
	CHECK(scene.shapes.count == 1u);

		if (scene.shapes.count == 1u) {
			const tpbrt_shape_t* const shape = &scene.shapes.shapes[0];
			CHECK(shape->type == TPBRT_SHAPE_TYPE_SPHERE);
			// NOLINTNEXTLINE(readability-magic-numbers)
			CHECK(shape->as.sphere.radius == 0.5f);

			const tpbrt_mat4_t* object_to_world = NULL;
			CHECK(tpbrt_get_transform(&scene.transforms, shape->transform.start_transform, &object_to_world) == TPBRT_SUCCESS);
				if (object_to_world != NULL) {
					CHECK(object_to_world->m[3] == 1.0f);
					// NOLINTNEXTLINE(readability-magic-numbers)
					CHECK(object_to_world->m[7] == 2.0f);
					// NOLINTNEXTLINE(readability-magic-numbers)
					CHECK(object_to_world->m[11] == 3.0f);
				}

			const tpbrt_material_t* material = NULL;
			CHECK(tpbrt_get_material_by_handle(&scene.materials, shape->material, &material) == TPBRT_SUCCESS);
				if (material != NULL) { CHECK(material->type == TPBRT_MATERIAL_TYPE_DIFFUSE); }
		}

	// extensions: the images extension exists only with TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES, the field check is plain C
	CHECK(scene.extensions == NULL);
	CHECK(tpbrt_scene_find_extension(&scene, TPBRT_SCENE_EXTENSION_TYPE_IMAGES) == NULL);
	{
		tpbrt_scene_images_t images;
		images.header.size = (tpbrt_uint_t)offsetof(tpbrt_scene_images_t, textures);
		CHECK(TPBRT_SCENE_EXTENSION_HAS(&images, tpbrt_scene_images_t, images_count));
		CHECK(!TPBRT_SCENE_EXTENSION_HAS(&images, tpbrt_scene_images_t, textures));
	}

	tpbrt_scene_free(&scene);

	tpbrt_scene_t broken;
	CHECK(tpbrt_scene_load_from_memory("WorldBegin\nShape \"torus\"\n", ".", &broken) == TPBRT_ERROR_INVALID_SHAPE_TYPE);
	CHECK(tpbrt_scene_load_from_file("this/file/does/not/exist.pbrt", &broken) == TPBRT_ERROR_FILE_NOT_FOUND);

	// load options: initializer macro and flags must work in strict C11
	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.flags = TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION;

	enum { SPHERE_U_SEGMENTS = 8, SPHERE_V_SEGMENTS = 4, UNKNOWN_FLAG_BIT = 30 };

	options.sphere_u_segments = SPHERE_U_SEGMENTS;
	options.sphere_v_segments = SPHERE_V_SEGMENTS;
	tpbrt_scene_t converted;
	CHECK(tpbrt_scene_load_from_memory_ex("WorldBegin\nShape \"sphere\"\n", ".", &options, &converted) == TPBRT_SUCCESS);
	CHECK(converted.shapes.count == 1u);
		if (converted.shapes.count == 1u) {
			CHECK(converted.shapes.shapes[0].type == TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
			// one more vertex than segments around and along (the seam and the poles are duplicated)
			CHECK(converted.shapes.shapes[0].as.triangle_mesh.p.count == (SPHERE_U_SEGMENTS + 1u) * (SPHERE_V_SEGMENTS + 1u));
		}
	tpbrt_scene_free(&converted);
	options.flags = 1u << UNKNOWN_FLAG_BIT;
	CHECK(tpbrt_scene_load_from_memory_ex("WorldBegin\n", ".", &options, &broken) == TPBRT_ERROR_INVALID_LOAD_OPTIONS);

	// NOLINTNEXTLINE(readability-magic-numbers)
	tpbrt_char_t message[64];
	CHECK(tpbrt_get_result_message(TPBRT_ERROR_FILE_NOT_FOUND, message, sizeof(message)) > 0u);
	CHECK(strcmp(message, "File could not be opened or found") == 0);

		if (failures != 0) {
			report("%d check(s) failed\n", failures);
			return 1;
		}
	printf("c_api_test: OK\n");
	return 0;
}

// NOLINTEND(readability-function-cognitive-complexity)
