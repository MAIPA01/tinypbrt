// NOLINTNEXTLINE
#define __STDC_WANT_LIB_EXT1__ 1
#include <example_utils.h>

#include <stdarg.h>
#include <stdio.h>

tpbrt_int_t example_fprintf(FILE* const out, const tpbrt_char_t* const format, ...) {
	va_list args;
	va_start(args, format);
#if defined(__STDC_LIB_EXT1__) || defined(_MSC_VER)
	const tpbrt_int_t written = vfprintf_s(out, format, args);
#else
	const tpbrt_int_t written = vfprintf(out, format, args);
#endif
	va_end(args);
	return written;
}

const tpbrt_char_t* example_name(const tpbrt_char_t* const* names, const tpbrt_size_t count, const tpbrt_uint_t value) {
	return value < count && names[value] != NULL ? names[value] : "?";
}

const tpbrt_char_t* const EXAMPLE_CAMERA_NAMES[TPBRT_CAMERA_TYPE_MAX_NUM + 1] = {
	"orthographic",
	"perspective",
	"realistic",
	"spherical",
};
const tpbrt_char_t* const EXAMPLE_FILM_NAMES[TPBRT_FILM_TYPE_MAX_NUM + 1]		= { "rgb", "gbuffer", "spectral" };
const tpbrt_char_t* const EXAMPLE_SAMPLER_NAMES[TPBRT_SAMPLER_TYPE_MAX_NUM + 1] = {
	"halton",
	"independent",
	"paddedsobol",
	"sobol",
	"stratified",
	"zsobol",
	"pmj02bn",
};
const tpbrt_char_t* const EXAMPLE_INTEGRATOR_NAMES[TPBRT_INTEGRATOR_TYPE_MAX_NUM + 1] = {
	"ambientocclusion",
	"bdpt",
	"lightpath",
	"mlt",
	"path",
	"randomwalk",
	"simplepath",
	"simplevolpath",
	"sppm",
	"volpath",
};
const tpbrt_char_t* const EXAMPLE_FILTER_NAMES[TPBRT_FILTER_TYPE_MAX_NUM + 1]			= { "box", "gaussian", "mitchell", "sinc",
	"triangle" };
const tpbrt_char_t* const EXAMPLE_ACCELERATOR_NAMES[TPBRT_ACCELERATOR_TYPE_MAX_NUM + 1] = { "bvh", "kdtree" };
const tpbrt_char_t* const EXAMPLE_SHAPE_NAMES[TPBRT_SHAPE_TYPE_MAX_NUM + 1]				= {
	"bilinearmesh",
	"curve",
	"cylinder",
	"disk",
	"sphere",
	"trianglemesh",
	"plymesh",
	"loopsubdiv",
};
const tpbrt_char_t* const EXAMPLE_MATERIAL_NAMES[TPBRT_MATERIAL_TYPE_MAX_NUM + 1] = {
	"coateddiffuse",
	"coatedconductor",
	"conductor",
	"dielectric",
	"diffuse",
	"diffusetransmission",
	"hair",
	"interface",
	"measured",
	"mix",
	"subsurface",
	"thindielectric",
};
const tpbrt_char_t* const EXAMPLE_TEXTURE_CLASS_NAMES[TPBRT_TEXTURE_CLASS_MAX_NUM + 1] = {
	"bilerp",
	"checkerboard",
	"constant",
	"directionmix",
	"dots",
	"fbm",
	"imagemap",
	"marble",
	"mix",
	"ptex",
	"scale",
	"windy",
	"wrinkled",
};
const tpbrt_char_t* const EXAMPLE_LIGHT_NAMES[TPBRT_LIGHT_SOURCE_TYPE_MAX_NUM + 1] = {
	"distant",
	"goniometric",
	"infinite",
	"point",
	"projection",
	"spot",
};
const tpbrt_char_t* const EXAMPLE_MEDIA_NAMES[TPBRT_MEDIA_TYPE_MAX_NUM + 1] = {
	"cloud",
	"homogeneous",
	"nanovdb",
	"rgbgrid",
	"uniformgrid",
};

void example_print_error(const tpbrt_char_t* const what, const tpbrt_result_t res) {
	tpbrt_char_t message[128]; // NOLINT(readability-magic-numbers)
	tpbrt_get_result_message(res, message, sizeof(message));
	example_fprintf(stderr, "%s: %s (error %d)\n", what, message, (int)res);
}

void example_print_spectrum(FILE* const out, const tpbrt_spectrum_t* const s) {
		switch (s->type) {
		case TPBRT_SPECTRUM_TYPE_RGB:		example_fprintf(out, "rgb(%g, %g, %g)", s->as.rgb.r, s->as.rgb.g, s->as.rgb.b); break;
		case TPBRT_SPECTRUM_TYPE_BLACKBODY: example_fprintf(out, "blackbody(%g K)", s->as.blackbody); break;
		case TPBRT_SPECTRUM_TYPE_CONSTANT:	example_fprintf(out, "%g", s->as.constant); break;
		case TPBRT_SPECTRUM_TYPE_BUILTIN:	example_fprintf(out, "builtin #%u", (unsigned)s->as.builtin); break;
		case TPBRT_SPECTRUM_TYPE_FILE:
			example_fprintf(out, "file \"" EXAMPLE_STR_FMT "\"", EXAMPLE_STR_ARG(s->as.file_name));
			break;
		case TPBRT_SPECTRUM_TYPE_WAVELENGTHS:
			example_fprintf(out, "%zu (lambda, value) pairs", s->as.wavelengths.count);
				if (s->as.wavelengths.count > 0u) {
					example_fprintf(out, " [%g nm: %g ...]", s->as.wavelengths.data[0].wavelength,
					  s->as.wavelengths.data[0].value);
				}
			break;
		default: example_fprintf(out, "<unknown spectrum>"); break;
		}
}

void example_print_texture_handle(FILE* const out, const tpbrt_textures_list_t textures,
  const tpbrt_texture_handle_t* const handle) {
		if (handle->value_type == TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM) {
			example_print_spectrum(out, &handle->as.spectrum);
			return;
		}

	const tpbrt_texture_t* texture = NULL;
		if (tpbrt_get_texture_by_handle(&textures, handle, &texture) == TPBRT_SUCCESS && texture != NULL) {
			example_fprintf(out, "texture \"" EXAMPLE_STR_FMT "\" (%s)", EXAMPLE_STR_ARG(texture->name),
			  EXAMPLE_NAME(EXAMPLE_TEXTURE_CLASS_NAMES, texture->tex_class));
		}
		else { example_fprintf(out, "<none>"); }
}

tpbrt_vec3_t example_transform_point(const tpbrt_mat4_t* const m, const tpbrt_vec3_t p) {
	tpbrt_vec3_t r;
	// NOLINTBEGIN(readability-magic-numbers)
	const tpbrt_float_t w = (m->m[12] * p.x) + (m->m[13] * p.y) + (m->m[14] * p.z) + m->m[15];
	r.x					  = (m->m[0] * p.x) + (m->m[1] * p.y) + (m->m[2] * p.z) + m->m[3];
	r.y					  = (m->m[4] * p.x) + (m->m[5] * p.y) + (m->m[6] * p.z) + m->m[7];
	r.z					  = (m->m[8] * p.x) + (m->m[9] * p.y) + (m->m[10] * p.z) + m->m[11];
	// NOLINTEND(readability-magic-numbers)
		if (w != 0.0f && w != 1.0f) {
			r.x /= w;
			r.y /= w;
			r.z /= w;
		}
	return r;
}

tpbrt_mat4_t example_mat4_mul(const tpbrt_mat4_t* const a, const tpbrt_mat4_t* const b) {
	tpbrt_mat4_t r;
		for (tpbrt_int_t row = 0; row < 4; ++row) {
				for (tpbrt_int_t col = 0; col < 4; ++col) {
					tpbrt_float_t sum = 0.0f;
						for (tpbrt_int_t k = 0; k < 4; ++k) { sum += a->m[(row * 4) + k] * b->m[(k * 4) + col]; }
					r.m[(row * 4) + col] = sum;
				}
		}
	return r;
}

FILE* example_fopen(const tpbrt_char_t* const path, const tpbrt_char_t* const mode) {
#if defined(_WIN32) || defined(__STDC_LIB_EXT1__)
	/* CRT Microsoftu (MSVC, clang, MinGW) oznacza fopen jako przestarzałe; fopen_s jest w Annex K C11 */
	FILE* file = NULL;
	return fopen_s(&file, path, mode) == 0 ? file : NULL;
#else
	/* glibc, musl, macOS: Annex K (fopen_s) nie jest dostępny */
	return fopen(path, mode);
#endif
}
