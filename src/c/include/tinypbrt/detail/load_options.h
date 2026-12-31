#pragma once
#ifndef _TINYPBRT_LOAD_OPTIONS_H_
#define _TINYPBRT_LOAD_OPTIONS_H_

#include <tinypbrt/detail/fwd.h>

#include <tinypbrt/detail/allocator.h>
#include <tinypbrt/detail/common.h>
#include <tinypbrt/detail/export.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_load_options Load Options
	 * @ingroup tinypbrt_c
	 * @brief Options changing how a scene is loaded (tpbrt_scene_load_from_file_ex(), tpbrt_scene_load_from_memory_ex()).
	 */

	/**
	 * @brief Flags of tpbrt_load_options_t::flags (combine with |).
	 * @details Every shape produced by a conversion is a triangle mesh with positions, indices, normals and (except loop
	 * subdivision) texture coordinates. Its winding and reverse_orientation give the same geometric normal as the
	 * original shape (reverse_orientation is toggled for loop subdivision surfaces and for shapes under a transform which
	 * swaps handedness), the other shape values (transform, material, area light, media, alpha) are kept.
	 * @ingroup tinypbrt_c_load_options
	 */
	typedef enum tpbrt_load_option_flag_t {
		/// @brief Default behavior.
		TPBRT_LOAD_OPTION_FLAG_NONE									  = 0,
		/// @brief Replace every bilinear mesh with an equivalent triangle mesh (two triangles per patch,
		/// face indices are repeated). "emissionfilename" is lost, a triangle mesh does not have it.
		TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH = 1u << 0,
		/// @brief Replace every curve with a triangle mesh (see tpbrt_load_options_t::curve_segments). A "ribbon" becomes a
		/// strip oriented by its normals; "flat" and "cylinder" curves, which always face the ray in pbrt-v4, become tubes
		/// with the curve width as diameter (the only mesh with the same silhouette from every direction). Width and
		/// texture coordinates follow pbrt-v4: u along every Bezier segment, v across the width (around a tube). The
		/// normals of a tube point outward.
		TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH		  = 1u << 1,
		/// @brief Replace every cylinder with an equivalent triangle mesh (see tpbrt_load_options_t::cylinder_u_segments).
		TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH	  = 1u << 2,
		/// @brief Replace every disk with an equivalent triangle mesh (see tpbrt_load_options_t::disk_u_segments).
		TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH		  = 1u << 3,
		/// @brief Replace every sphere with an equivalent triangle mesh (see tpbrt_load_options_t::sphere_u_segments).
		TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH		  = 1u << 4,
		/// @brief Replace every loop subdivision surface with a triangle mesh subdivided "levels" times and moved to the
		/// limit surface. The normals are the ones of pbrt-v4: opposite to the winding (reverse_orientation) and not
		/// of unit length (0 where the surface has no normal), see TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS.
		TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION				  = 1u << 5,
		/// @brief Reverse the winding and the normals of triangle meshes (also those produced by the other flags) created
		/// with ReverseOrientation, and clear their reverse_orientation. Meshes without "uv" get the default ones of
		/// pbrt-v4. Other shapes keep reverse_orientation. Applied at the end of loading, after
		/// TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS.
		TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION			  = 1u << 6,
		/// @brief Replaces every ObjectInstance with copies of the object shapes in the scene shapes list (transform =
		/// instance transform * shape transform), then removes all objects and instances. The normals stay as in pbrt-v4:
		/// spheres, cylinders, disks and curves get reverse_orientation toggled by a mirrored instance. For renderers without
		/// instancing; the last instance of every object takes its shapes without a copy.
		TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES					  = 1u << 7,
		/// @brief Applies static transforms of meshes (triangle meshes, also converted shapes, bilinear meshes, loop
		/// subdivision surfaces) to their vertices, normals and tangents; their transform becomes identity. Like in
		/// pbrt-v4 the normals are not normalized, so interpolated ones have the same direction. Animated transforms, other
		/// shapes and degenerate transforms are kept. When the transform swaps handedness, reverse_orientation is
		/// toggled and the normals of the vertices are negated, so the normals stay as in pbrt-v4 (with
		/// TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION it then becomes reversed winding). Shapes of objects get their
		/// own transform baked, instance transforms are kept (use TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES to bake them).
		TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS						  = 1u << 8,
		/// @brief Skips unknown directives (a capitalized word that is not a pbrt-v4 directive) with all their arguments up
		/// to the next directive, instead of returning TPBRT_ERROR_INVALID_DIRECTIVE.
		TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES			  = 1u << 9,
		/// @brief Skips parameters of unknown type (e.g. "color Kd" from pbrt-v3) instead of returning
		/// TPBRT_ERROR_INVALID_PARAM_TYPE, and parameters not read by their directive (e.g. an unknown name) instead of
		/// returning TPBRT_ERROR_UNUSED_PARAMETER. Unused parameters of Attribute are never an error.
		TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS			  = 1u << 10,
		/// @brief Replaces relative paths of input files (textures, PLY meshes, spectra, lens and aperture files, normal maps,
		/// light images, measured materials, NanoVDB media, MSE reference image) with absolute normalized paths. They are
		/// resolved against the directory of the main scene file, like Include (load from memory: working_directory). The
		/// output image (Film "filename") is kept as written.
		TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS					  = 1u << 11,
		/// @brief Replaces builtin spectra (e.g. "metal-Cu-eta", "stdillum-D65") with their samples from pbrt-v4
		/// (TPBRT_SPECTRUM_TYPE_WAVELENGTHS, the same values pbrt-v4 uses, illuminants normalized to a luminance of 1).
		TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA				  = 1u << 12,
		/// @brief Reads spectrum files (pairs of wavelength and value, "#" comments) into TPBRT_SPECTRUM_TYPE_WAVELENGTHS.
		/// Relative paths are resolved like with TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS. A missing file is
		/// TPBRT_ERROR_FILE_NOT_FOUND, an invalid one TPBRT_ERROR_PARSE_FLOAT or TPBRT_ERROR_INVALID_PARAM_VALUE.
		TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES				  = 1u << 13,
		/// @brief Converts every spectrum to rgb in the color space active where it was defined (implies
		/// TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA and TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES), for rgb
		/// renderers. Reflectances and other material and medium values (eta, k, sigma) are projected under the illuminant
		/// of the color space (white = rgb(1, 1, 1)), light spectra and medium emission are normalized to a luminance of
		/// 1 like pbrt-v4 does (the scale stays separate). Constant (float) values and rgb
		/// values are kept. The result is an approximation of the color the spectrum would give in pbrt-v4.
		TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB = 1u << 14 | TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA |
		  TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES,
		/// @brief Replaces named measured scattering ("preset" of homogeneous and uniform grid media, "name" of subsurface
		/// materials, e.g. "Apple", "Shampoo") with the rgb sigma_a and sigma_s pbrt-v4 uses for them (in mm^-1, given in
		/// sRGB and converted to the color space active where the object is defined). Subsurface materials also get g = 0
		/// like in pbrt-v4, the values are reduced scattering coefficients. Other spectrum options apply to the result.
		TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING = 1u << 15,
		/// @brief Skips Material and MakeNamedMaterial; material handles of shapes are invalid.
		TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS			  = 1u << 16,
		/// @brief Skips Texture; references to named textures (in materials and shape alpha) are invalid texture handles.
		TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES			  = 1u << 17,
		/// @brief Skips LightSource and AreaLightSource; area light handles of shapes are invalid.
		TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS				  = 1u << 18,
		/// @brief Skips Shape and ObjectInstance, objects are not created (ObjectBegin and ObjectEnd still open and close a
		/// scope like AttributeBegin and AttributeEnd).
		TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES				  = 1u << 19,
		/// @brief Skips MakeNamedMedium; MediumInterface sets no media, so the media handles of the camera, shapes and
		/// lights are invalid.
		TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS				  = 1u << 20,
		/// @brief Converts the scene from the left-handed pbrt-v4 convention to a right-handed one by mirroring the world
		/// over the x-axis (x -> -x), so a right-handed renderer gives the same image as pbrt-v4. Every transform M becomes
		/// S * M (S = diag(-1, 1, 1)): lights, media, texture transforms, spheres, cylinders, disks, curves, loop
		/// subdivision surfaces and PLY meshes (their transforms get a negative determinant, spheres, cylinders, disks and
		/// curves also a toggled reverse_orientation, so their normals stay). Triangle and bilinear meshes are mirrored in
		/// their own data (positions, normals, tangents, reversed winding, the default "uv" of pbrt-v4 when they have none)
		/// and get S * M * S, so their handedness and outward normals stay; object instances get S * M * S too. The camera
		/// to world transform becomes S * M * F (F = diag(1, 1, -1)): the camera looks along -z with x right and y up
		/// (OpenGL, glTF). Texture space is kept. Applied at the end of loading, before
		/// TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES.
		TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS			  = 1u << 21,
		/// @brief Reads the images the scene refers to (image map textures, normal maps, light and area light images) into
		/// the TPBRT_SCENE_EXTENSION_TYPE_IMAGES extension (tpbrt_scene_images_t). Every file is read once, relative paths
		/// are resolved like with TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS. Pixels are kept as stored in the file (8 or
		/// 16-bit integers, or floats for EXR, PFM and HDR) unless TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR is set.
		/// Needs a library built with TINYPBRT_ENABLE_LOAD_IMAGES, see tpbrt_supported_load_option_flags().
		TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES				  = 1u << 22,
		/// @brief Implies TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES. The images of tpbrt_scene_images_t become linear floats with
		/// the encoding pbrt-v4 decodes them with: integer images of image map textures with the "encoding" of the
		/// texture, images of lights as sRGB, normal maps as linear. Like in pbrt-v4 the alpha channel is decoded too.
		/// Float images (EXR, PFM, HDR) are kept. "scale" and "invert" of textures are not applied here (see
		/// TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS). A file used with different encodings gives several images.
		TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR	  = 1u << 23 | TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES,
		/// @brief Implies TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES. Every image map texture gets an image in the
		/// TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES extension (tpbrt_scene_texture_images_t) with the values pbrt-v4
		/// evaluates: decoded with "encoding", sampled with the texture mapping, "wrap" and "filter" (bilinear or point,
		/// always from the full resolution image), multiplied by "scale", inverted when "invert" is set and converted from
		/// the color space of the image to the one of the texture. Textures with a mapping other than "uv" get no image.
		/// See tpbrt_scene_texture_images_t for the layout and the resolution.
		TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS = 1u << 24 | TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES,
		/// @brief Renders procedural textures into the TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES extension
		/// (tpbrt_scene_texture_images_t) with the formulas of pbrt-v4: "constant", "bilerp", 2D "checkerboard" (with its
		/// antialiasing over the pixel), "dots" ("inside" is used outside of the dots like in pbrt-v4), "mix" and "scale" (when their inputs can be rendered too; image map
		/// inputs need TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES). Textures defined in 3D ("fbm", "wrinkled", "windy",
		/// "marble", 3D "checkerboard"), "directionmix", "ptex" and textures with a mapping other than "uv" get no image.
		/// Works without TINYPBRT_ENABLE_LOAD_IMAGES.
		TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES	  = 1u << 25,
		/// @brief Drops the motion blur of ActiveTransform: the transforms of EndTime are ignored, so every end_transform is
		/// the start_transform (camera, shapes, instances). TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS then bakes all meshes.
		/// start_time, end_time and the shutter of the camera are kept.
		TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS		  = 1u << 26,
		/// @brief Gives the normals of the vertices of triangle meshes, bilinear meshes and curves unit length, also the
		/// ones from the file. Without it they have the lengths of pbrt-v4, which uses them as weights: it normalizes only
		/// the normal interpolated over a face, so with this flag that normal can have another direction than in pbrt-v4
		/// (after a non-uniform scale baked by TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS, on surfaces of
		/// TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION, for such normals in the file). An interpolated normal has to be
		/// normalized anyway. A normal (0, 0, 0) stays: use the one of the face there. Applied at the end of loading.
		TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS		  = 1u << 27,
		/// @brief All flags known by this version of the library.
		TPBRT_LOAD_OPTION_FLAG_ALL						  = (1u << 28) - 1u,
	} tpbrt_load_option_flag_t;

	/**
	 * @brief Callback choosing the resolution of the image of a texture in tpbrt_scene_texture_images_t.
	 * @param user_data tpbrt_load_options_t::texture_image_user_data.
	 * @param textures Textures of the scene (inputs of a texture have smaller indices).
	 * @param texture_idx Index of the texture.
	 * @param width In: resolution chosen by the rules of tpbrt_load_options_t::texture_image_width, out: the width.
	 * @param height In: resolution chosen by the rules, out: the height.
	 * @return TPBRT_FALSE when the texture should get no image (a width or height of 0 means the same).
	 * @ingroup tinypbrt_c_load_options
	 */
	typedef tpbrt_bool_t (*tpbrt_texture_image_resolution_t)(void* user_data, const tpbrt_textures_list_t* textures,
	  tpbrt_size_t texture_idx, tpbrt_uint_t* width, tpbrt_uint_t* height);

	/**
	 * @brief Things in a scene which pbrt-v4 only warns about: the scene is loaded.
	 * @ingroup tinypbrt_c_load_options
	 */
	typedef enum tpbrt_warning_t {
		/// @brief A "goniometric" light without "filename" (tpbrt_light_source_goniometric_params_t::file_name is empty).
		TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE = 0,
		/// @brief An EXR image with "chromaticities" of no tpbrt_color_space_t: its colors are taken as sRGB.
		TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE		 = 1,
		/// @brief Lowest value.
		TPBRT_WARNING_MIN_NUM						 = TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE,
		/// @brief Highest value.
		TPBRT_WARNING_MAX_NUM						 = TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE,
		/// @brief Keeps the enumeration a signed 32-bit integer: every int value is a value of the enumeration in C++ too
		/// (a newer library can add warnings).
		TPBRT_WARNING_MIN_ENUM						 = -0x7FFFFFFF - 1,
		/// @brief Keeps the enumeration 32 bits wide.
		TPBRT_WARNING_MAX_ENUM						 = 0x7FFFFFFF,
	} tpbrt_warning_t;

	/**
	 * @brief Callback getting the warnings of a scene, during the loading.
	 * @param user_data tpbrt_load_options_t::warning_user_data.
	 * @param warning Warning.
	 * @ingroup tinypbrt_c_load_options
	 */
	typedef void (*tpbrt_warning_callback_t)(void* user_data, tpbrt_warning_t warning);

	/**
	 * @brief Options for loading a scene.
	 * @details Initialize with TPBRT_LOAD_OPTIONS_INIT. Every field equal to 0 means the default value. New fields are only
	 * appended at the end, size tells the library which fields the caller knows (the others get their default values).
	 *
	 * The u and v segments follow the parameterization of pbrt-v4: u goes around the z axis (phi, up to phimax), v goes
	 * along the height of a cylinder (zmin to zmax), from the outer to the inner radius of a disk and from zmin to zmax of
	 * a sphere (theta). Segments are counted over the covered range, so a half sphere with 16 v segments gets 16 rows.
	 * @ingroup tinypbrt_c_load_options
	 */
	typedef struct tpbrt_load_options_t {
		/// @brief Size of the structure in bytes (sizeof(tpbrt_load_options_t)), set by TPBRT_LOAD_OPTIONS_INIT.
		tpbrt_uint_t size;
		/// @brief Combination of tpbrt_load_option_flag_t values.
		tpbrt_load_option_flags_t flags;
		/// @brief Segments along every cubic Bezier segment of a converted curve, at least 1 (0 = 2^splitdepth of the
		/// curve, the number of pieces pbrt-v4 splits it into, 8 by default).
		tpbrt_uint_t curve_segments;
		/// @brief Segments across a converted "ribbon" curve or around a tube made from a "flat" or "cylinder" curve, at
		/// least 1 (0 = 1 for a ribbon, 6 for a tube; a tube gets at least 3).
		tpbrt_uint_t curve_width_segments;
		/// @brief Segments around the axis of a converted cylinder, at least 3 (0 = 32).
		tpbrt_uint_t cylinder_u_segments;
		/// @brief Segments along the height of a converted cylinder, at least 1 (0 = 1).
		tpbrt_uint_t cylinder_v_segments;
		/// @brief Segments around the center of a converted disk, at least 3 (0 = 32).
		tpbrt_uint_t disk_u_segments;
		/// @brief Rings between the outer and the inner radius of a converted disk, at least 1 (0 = 1).
		tpbrt_uint_t disk_v_segments;
		/// @brief Segments around the axis of a converted sphere, at least 3 (0 = 32).
		tpbrt_uint_t sphere_u_segments;
		/// @brief Segments from zmin to zmax of a converted sphere, at least 2 (0 = 16).
		tpbrt_uint_t sphere_v_segments;
		/// @brief Custom allocator, TPBRT_NULL for malloc/realloc/free. See tpbrt_allocator_t.
		const tpbrt_allocator_t* allocator;
		/// @brief Width of the images of procedural textures (0 = 512). Constant textures get 1 x 1, image maps the
		/// resolution of the file times "uscale" and "vscale", "mix" and "scale" the largest resolution of their inputs.
		tpbrt_uint_t texture_image_width;
		/// @brief Height of the images of procedural textures (0 = 512), see texture_image_width.
		tpbrt_uint_t texture_image_height;
		/// @brief Optional callback changing the resolution of every texture image (TPBRT_NULL keeps the rules of
		/// texture_image_width). Resolutions are limited to TPBRT_TEXTURE_IMAGE_MAX_SIZE on every side.
		tpbrt_texture_image_resolution_t texture_image_resolution;
		/// @brief Passed to texture_image_resolution.
		void* texture_image_user_data;
		/// @brief Optional callback getting the warnings (TPBRT_NULL skips them).
		tpbrt_warning_callback_t warning_callback;
		/// @brief Passed to warning_callback.
		void* warning_user_data;
	} tpbrt_load_options_t;

/**
 * @brief Largest width and height of an image in tpbrt_scene_texture_images_t: larger values in the options are
 * TPBRT_ERROR_INVALID_LOAD_OPTIONS, larger results of tpbrt_load_options_t::texture_image_resolution are clamped.
 * @ingroup tinypbrt_c_load_options
 */
#define TPBRT_TEXTURE_IMAGE_MAX_SIZE 16384u

	/**
	 * @brief Returns the load option flags this build of the library supports: TPBRT_LOAD_OPTION_FLAG_ALL without
	 * TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES and TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS when it was built without
	 * TINYPBRT_ENABLE_LOAD_IMAGES. Other flags fail with TPBRT_ERROR_FEATURE_DISABLED.
	 * @return Supported flags.
	 * @ingroup tinypbrt_c_load_options
	 */
	TPBRT_API tpbrt_load_option_flags_t tpbrt_supported_load_option_flags(void);

/**
 * @brief Initializer of tpbrt_load_options_t with default values.
 * @ingroup tinypbrt_c_load_options
 */
#define TPBRT_LOAD_OPTIONS_INIT       \
	{                                 \
		sizeof(tpbrt_load_options_t), \
		TPBRT_LOAD_OPTION_FLAG_NONE,  \
		0u,                           \
		0u,                           \
		0u,                           \
		0u,                           \
		0u,                           \
		0u,                           \
		0u,                           \
		0u,                           \
		TPBRT_NULL,                   \
		0u,                           \
		0u,                           \
		TPBRT_NULL,                   \
		TPBRT_NULL,                   \
		TPBRT_NULL,                   \
		TPBRT_NULL,                   \
	}

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_LOAD_OPTIONS_H_
