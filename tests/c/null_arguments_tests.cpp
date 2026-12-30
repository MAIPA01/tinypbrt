// Every function of the library returns TPBRT_ERROR_INVALID_POINTER for each pointer argument which is null (one at a
// time, the other arguments are valid objects).
// NOLINTBEGIN(readability-function-cognitive-complexity, readability-function-size)
#include <pch.hpp>

extern "C" {
#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/light.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/material.h>
#include <tinypbrt/detail/media.h>
#include <tinypbrt/detail/name_index_internal.h>
#include <tinypbrt/detail/object.h>
#include <tinypbrt/detail/options_internal.h>
#include <tinypbrt/detail/path_internal.h>
#include <tinypbrt/detail/scattering_internal.h>
#include <tinypbrt/detail/scene.h>
#include <tinypbrt/detail/spectrum_convert_internal.h>
#include <tinypbrt/detail/state_internal.h>
#include <tinypbrt/detail/texture.h>
#include <tinypbrt/detail/texture_image_internal.h>
}

TEST(null_arguments, spectrum_convert) {
	{
		tpbrt_area_light_t light_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_area_light_apply_spectrum_settings(nullptr, &settings_value, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_area_light_apply_spectrum_settings(&light_value, nullptr, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_light_source_t light_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_light_source_apply_spectrum_settings(nullptr, &settings_value, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_light_source_apply_spectrum_settings(&light_value, nullptr, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_material_t material_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_material_apply_spectrum_settings(nullptr, &settings_value, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_material_apply_spectrum_settings(&material_value, nullptr, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_media_t media_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_media_apply_spectrum_settings(nullptr, &settings_value, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_media_apply_spectrum_settings(&media_value, nullptr, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_texture_t texture_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_texture_apply_spectrum_settings(nullptr, &settings_value, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_texture_apply_spectrum_settings(&texture_value, nullptr, tpbrt_color_space_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_spectrum_t spectrum_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_spectrum_apply_load_settings(nullptr, &settings_value, tpbrt_color_space_t {}, tpbrt_spectrum_usage_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_spectrum_apply_load_settings(&spectrum_value, nullptr, tpbrt_color_space_t {}, tpbrt_spectrum_usage_t {}),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_spectrum_t spectrum_value {};
		tpbrt_rgb_t out_rgb_value {};
		EXPECT_EQ(tpbrt_spectrum_to_rgb(nullptr, tpbrt_string_t {}, tpbrt_color_space_t {}, tpbrt_spectrum_usage_t {},
					&out_rgb_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_spectrum_to_rgb(&spectrum_value, tpbrt_string_t {}, tpbrt_color_space_t {}, tpbrt_spectrum_usage_t {},
					nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, path) {
	{
		tpbrt_char_t directory_value[1] = {};
		tpbrt_string_t out_path_value {};
		EXPECT_EQ(tpbrt_path_absolute_directory(nullptr, &out_path_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_path_absolute_directory(directory_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_path_resolve(tpbrt_string_t {}, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, texture_image) {
	{
		const tpbrt_load_settings_t settings_value {};
		tpbrt_scene_t scene_value {};
		EXPECT_EQ(tpbrt_scene_make_texture_images(nullptr, &scene_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_scene_make_texture_images(&settings_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, accelerator) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_accelerator_init(tpbrt_string_t {}, &params_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_accelerator_init_default(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, light) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_area_light_init(tpbrt_string_t {}, &params_value, tpbrt_color_space_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_light_source_init(tpbrt_string_t {}, &params_value, tpbrt_color_space_t {}, tpbrt_transform_handle_t {},
					tpbrt_media_handle_t {}, tpbrt_media_handle_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_lights_list_t lights_list_value {};
		tpbrt_area_light_handle_t handle_value {};
		const tpbrt_area_light_t area_light_value {};
		EXPECT_EQ(tpbrt_lights_list_append_area_light(&lights_list_value, &handle_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_lights_list_append_area_light(nullptr, &handle_value, &area_light_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_lights_list_append_area_light(&lights_list_value, nullptr, &area_light_value),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_lights_list_t lights_list_value {};
		const tpbrt_light_source_t light_source_value {};
		EXPECT_EQ(tpbrt_lights_list_append_light_source(&lights_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_lights_list_append_light_source(nullptr, &light_source_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_lights_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		const tpbrt_area_lights_list_t area_lights_list_value {};
		EXPECT_EQ(tpbrt_get_area_light_by_handle(&area_lights_list_value, tpbrt_area_light_handle_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, camera) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_camera_create_info_init(tpbrt_string_t {}, &params_value, tpbrt_transform_animated_t {},
					tpbrt_media_handle_t {}, tpbrt_media_handle_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_camera_create_info_init_default(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		const tpbrt_camera_create_info_t info_value {};
		const tpbrt_film_t film_value {};
		tpbrt_camera_t camera_value {};
		EXPECT_EQ(tpbrt_camera_init(&info_value, &film_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_camera_init(&info_value, nullptr, &camera_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_camera_init(nullptr, &film_value, &camera_value), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, coord) {
	{
		const tpbrt_coord_system_map_t map_value {};
		tpbrt_mat4_animated_t out_transform_value {};
		EXPECT_EQ(tpbrt_coord_system_map_get(nullptr, tpbrt_string_t {}, &out_transform_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_coord_system_map_get(&map_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_coord_system_map_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		tpbrt_coord_system_map_t map_value {};
		const tpbrt_mat4_animated_t transform_value {};
		EXPECT_EQ(tpbrt_coord_system_map_insert(nullptr, tpbrt_string_t {}, &transform_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_coord_system_map_insert(&map_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, film) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_film_init(tpbrt_string_t {}, &params_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_film_init_default(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, filter) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_filter_init(tpbrt_string_t {}, &params_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_filter_init_default(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, image) {
	{
		const tpbrt_image_t raw_value {};
		tpbrt_image_t out_image_value {};
		EXPECT_EQ(tpbrt_image_convert_to_linear(nullptr, tpbrt_texture_encoding_t {}, tpbrt_float_t {}, &out_image_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_image_convert_to_linear(&raw_value, tpbrt_texture_encoding_t {}, tpbrt_float_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, integrator) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_integrator_init(tpbrt_string_t {}, &params_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_integrator_init_default(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, load_postprocess) {
	{
		const tpbrt_load_settings_t settings_value {};
		tpbrt_transforms_list_builder_t transforms_list_builder_value {};
		tpbrt_scene_t scene_value {};
		EXPECT_EQ(tpbrt_load_settings_apply_to_scene(nullptr, &transforms_list_builder_value, &scene_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_load_settings_apply_to_scene(&settings_value, nullptr, &scene_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_load_settings_apply_to_scene(&settings_value, &transforms_list_builder_value, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, load_options) {
	{
		const tpbrt_load_options_t options_value {};
		EXPECT_EQ(tpbrt_load_settings_init(&options_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, material) {
	{
		const tpbrt_params_list_t params_value {};
		const tpbrt_textures_list_t textures_value {};
		const tpbrt_materials_list_t materials_value {};
		EXPECT_EQ(tpbrt_material_init(tpbrt_string_t {}, &params_value, TPBRT_COLOR_SPACE_SRGB, &textures_value, &materials_value,
					nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_value {};
		const tpbrt_textures_list_t textures_value {};
		const tpbrt_materials_list_t materials_value {};
		EXPECT_EQ(tpbrt_material_init_named(tpbrt_string_t {}, &params_value, TPBRT_COLOR_SPACE_SRGB, &textures_value,
					&materials_value, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_materials_list_t materials_list_value {};
		const tpbrt_material_t material_value {};
		tpbrt_material_handle_t handle_value {};
		EXPECT_EQ(tpbrt_materials_list_append(&materials_list_value, nullptr, &handle_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_materials_list_append(nullptr, &material_value, &handle_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_materials_list_append(&materials_list_value, &material_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_materials_list_t materials_list_value {};
		EXPECT_EQ(tpbrt_materials_list_get(&materials_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_materials_list_t materials_list_value {};
		EXPECT_EQ(tpbrt_materials_list_get_handle(&materials_list_value, tpbrt_string_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_materials_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_materials_list_shrink_to_fit(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		const tpbrt_materials_list_t materials_value {};
		EXPECT_EQ(tpbrt_get_material_by_handle(&materials_value, tpbrt_material_handle_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, media) {
	{
		const tpbrt_params_list_t params_value {};
		tpbrt_media_t media_value {};
		EXPECT_EQ(tpbrt_media_init(tpbrt_string_t {}, tpbrt_string_t {}, &params_value, tpbrt_transform_handle_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_media_init(tpbrt_string_t {}, tpbrt_string_t {}, nullptr, tpbrt_transform_handle_t {}, &media_value),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_medias_list_t medias_list_value {};
		const tpbrt_media_t media_value {};
		EXPECT_EQ(tpbrt_medias_list_append(&medias_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_medias_list_append(nullptr, &media_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_medias_list_t medias_list_value {};
		EXPECT_EQ(tpbrt_medias_list_get(&medias_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_medias_list_t medias_list_value {};
		EXPECT_EQ(tpbrt_medias_list_get_handle(&medias_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_medias_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_medias_list_shrink_to_fit(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		const tpbrt_medias_list_t medias_value {};
		EXPECT_EQ(tpbrt_get_media_by_handle(&medias_value, tpbrt_media_handle_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, name_index) {
	{
		const tpbrt_name_index_view_t view_value {};
		EXPECT_EQ(tpbrt_name_index_insert(nullptr, &view_value, tpbrt_idx_t {}), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_name_index_view_t view_value {};
		EXPECT_EQ(tpbrt_name_index_shrink(nullptr, &view_value), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, object) {
	{
		tpbrt_object_t object_value {};
		const tpbrt_shape_t shape_value {};
		EXPECT_EQ(tpbrt_object_add_shape(nullptr, &shape_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_object_add_shape(&object_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_object_init(tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		tpbrt_objects_list_t objects_list_value {};
		const tpbrt_object_t object_value {};
		EXPECT_EQ(tpbrt_objects_list_append(&objects_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_objects_list_append(nullptr, &object_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_objects_list_t objects_list_value {};
		EXPECT_EQ(tpbrt_objects_list_get(&objects_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_objects_list_t objects_list_value {};
		EXPECT_EQ(tpbrt_objects_list_get_handle(&objects_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_objects_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_objects_list_shrink_to_fit(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		const tpbrt_objects_list_t objects_value {};
		EXPECT_EQ(tpbrt_get_object_by_handle(&objects_value, tpbrt_object_handle_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, object_instance) {
	{
		const tpbrt_objects_list_t objects_value {};
		EXPECT_EQ(tpbrt_object_instance_init(tpbrt_string_t {}, &objects_value, tpbrt_transform_animated_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_objects_instances_list_t instances_list_value {};
		const tpbrt_object_instance_t instance_value {};
		EXPECT_EQ(tpbrt_objects_instances_list_append(nullptr, &instance_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_objects_instances_list_append(&instances_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_objects_instances_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, options) {
	{
		tpbrt_options_t options_value {};
		const tpbrt_param_t param_value {};
		EXPECT_EQ(tpbrt_options_apply(nullptr, &param_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_options_apply(&options_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_options_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, param) {
	{
		const tpbrt_param_t param_value {};
		tpbrt_bool_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_bools_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_bools_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_float_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_floats_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_floats_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_int_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_ints_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_ints_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_spectrum_t out_val_value {};
		EXPECT_EQ(tpbrt_param_as_spectrum(nullptr, &out_val_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_spectrum(&param_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_string_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_strings_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_strings_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		const tpbrt_textures_list_t textures_list_value {};
		tpbrt_texture_handle_t out_val_value {};
		EXPECT_EQ(tpbrt_param_as_texture(nullptr, &textures_list_value, &out_val_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_texture(&param_value, &textures_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		const tpbrt_textures_list_t textures_list_value {};
		tpbrt_texture_handle_t out_val_value {};
		EXPECT_EQ(tpbrt_param_as_texture_of_type(nullptr, &textures_list_value, tpbrt_texture_type_t {}, &out_val_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_texture_of_type(&param_value, &textures_list_value, tpbrt_texture_type_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_uint_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_uints_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_uints_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_vec2_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_vec2s_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_vec2s_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_vec3_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_vec3s_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_vec3s_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_param_t param_value {};
		tpbrt_wavelength_array_t out_vals_value {};
		EXPECT_EQ(tpbrt_param_as_wavelengths_of_size(nullptr, tpbrt_size_t {}, &out_vals_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_param_as_wavelengths_of_size(&param_value, tpbrt_size_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		EXPECT_EQ(tpbrt_param_init(tpbrt_string_t {}, tpbrt_param_value_type_t {}, tpbrt_string_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_params_list_t params_list_value {};
		const tpbrt_param_t param_value {};
		EXPECT_EQ(tpbrt_params_list_append(&params_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_params_list_append(nullptr, &param_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t src_params_list_value {};
		EXPECT_EQ(tpbrt_params_list_extend(nullptr, &src_params_list_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t src_params_list_value {};
		EXPECT_EQ(tpbrt_params_list_extend_missing(nullptr, &src_params_list_value, TPBRT_COLOR_SPACE_SRGB),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		EXPECT_EQ(tpbrt_params_list_get_opt_float(&params_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		const tpbrt_spectrum_t default_val_value {};
		EXPECT_EQ(tpbrt_params_list_get_spectrum(&params_list_value, tpbrt_string_t {}, &default_val_value, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		EXPECT_EQ(tpbrt_params_list_get_spectrum_required(&params_list_value, tpbrt_string_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		EXPECT_EQ(tpbrt_params_list_get_string(&params_list_value, tpbrt_string_t {}, tpbrt_string_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		EXPECT_EQ(tpbrt_params_list_get_string_required(&params_list_value, tpbrt_string_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		const tpbrt_textures_list_t textures_list_value {};
		const tpbrt_texture_handle_t default_val_value {};
		EXPECT_EQ(tpbrt_params_list_get_texture(&params_list_value, tpbrt_string_t {}, &textures_list_value, &default_val_value,
					nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_list_value {};
		const tpbrt_textures_list_t textures_list_value {};
		const tpbrt_texture_handle_t default_val_value {};
		EXPECT_EQ(tpbrt_params_list_get_texture_of_type(&params_list_value, tpbrt_string_t {}, &textures_list_value,
					tpbrt_texture_type_t {}, &default_val_value, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_params_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_params_list_reserve(nullptr, tpbrt_size_t {}), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_params_list_resize(nullptr, tpbrt_size_t {}), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, parser) {
	{ EXPECT_EQ(tpbrt_parser_init(nullptr, tpbrt_string_t {}), TPBRT_ERROR_INVALID_POINTER); }
	{
		tpbrt_parser_t parser_value {};
		tpbrt_element_t out_element_value {};
		EXPECT_EQ(tpbrt_parser_next(nullptr, &out_element_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_parser_next(&parser_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, sampler) {
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_sampler_init(tpbrt_string_t {}, &params_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_sampler_init_default(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, scattering) {
	{ EXPECT_EQ(tpbrt_scattering_builtin_from_string(tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, shape_convert) {
	{
		tpbrt_shape_t shape_value {};
		const tpbrt_load_settings_t settings_value {};
		const tpbrt_mat4_t matrix_value {};
		EXPECT_EQ(tpbrt_shape_apply_load_settings(nullptr, &matrix_value, &settings_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_shape_apply_load_settings(&shape_value, nullptr, &settings_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_shape_apply_load_settings(&shape_value, &matrix_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, shape_curve) {
	{
		tpbrt_shape_t shape_value {};
		const tpbrt_load_settings_t settings_value {};
		EXPECT_EQ(tpbrt_shape_convert_curve(nullptr, &settings_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_shape_convert_curve(&shape_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, shape) {
	{
		tpbrt_shape_t dst_value {};
		const tpbrt_shape_t src_value {};
		EXPECT_EQ(tpbrt_shape_copy(nullptr, &src_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_shape_copy(&dst_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_params_list_t params_value {};
		EXPECT_EQ(tpbrt_shape_init(tpbrt_string_t {}, &params_value, tpbrt_transform_animated_t {}, tpbrt_material_handle_t {},
					tpbrt_area_light_handle_t {}, tpbrt_media_handle_t {}, tpbrt_media_handle_t {}, tpbrt_bool_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_shapes_list_t shapes_list_value {};
		const tpbrt_shape_t shape_value {};
		EXPECT_EQ(tpbrt_shapes_list_append(nullptr, &shape_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_shapes_list_append(&shapes_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_shapes_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, color) {
	{
		const tpbrt_spectrum_t src_value {};
		EXPECT_EQ(tpbrt_spectrum_copy(nullptr, &src_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_wavelengths_array_copy(nullptr, tpbrt_wavelength_array_t {}), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, state) {
	{
		tpbrt_state_t dest_value {};
		const tpbrt_state_t src_value {};
		EXPECT_EQ(tpbrt_state_clone(nullptr, &src_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_state_clone(&dest_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_state_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_states_stack_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		tpbrt_states_stack_t stack_value {};
		tpbrt_state_t out_state_value {};
		EXPECT_EQ(tpbrt_states_stack_pop(nullptr, &out_state_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_states_stack_pop(&stack_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_states_stack_t stack_value {};
		const tpbrt_state_t state_value {};
		EXPECT_EQ(tpbrt_states_stack_push(nullptr, &state_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_states_stack_push(&stack_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, common) {
	{ EXPECT_EQ(tpbrt_string_copy(nullptr, tpbrt_string_t {}), TPBRT_ERROR_INVALID_POINTER); }
	{
		tpbrt_size_t out_size_value {};
		EXPECT_EQ(tpbrt_string_copy_to(tpbrt_string_t {}, nullptr, tpbrt_size_t {}, &out_size_value),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_char_t cstr_value[1] = {};
		tpbrt_string_t out_val_value {};
		EXPECT_EQ(tpbrt_string_from_cstr(nullptr, &out_val_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_string_from_cstr(cstr_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, texture) {
	{
		const tpbrt_params_list_t params_value {};
		const tpbrt_textures_list_t textures_value {};
		EXPECT_EQ(tpbrt_texture_init(tpbrt_string_t {}, tpbrt_string_t {}, tpbrt_string_t {}, &params_value, &textures_value,
					tpbrt_transform_handle_t {}, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_textures_list_t textures_list_value {};
		const tpbrt_texture_t texture_value {};
		EXPECT_EQ(tpbrt_textures_list_append(&textures_list_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_textures_list_append(nullptr, &texture_value), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_textures_list_t textures_list_value {};
		EXPECT_EQ(tpbrt_textures_list_get(&textures_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_textures_list_t textures_list_value {};
		EXPECT_EQ(tpbrt_textures_list_get_handle(&textures_list_value, tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		const tpbrt_textures_list_t textures_list_value {};
		EXPECT_EQ(tpbrt_textures_list_get_handle_with_type(&textures_list_value, tpbrt_string_t {}, tpbrt_texture_type_t {},
					nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{ EXPECT_EQ(tpbrt_textures_list_init(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{ EXPECT_EQ(tpbrt_textures_list_shrink_to_fit(nullptr), TPBRT_ERROR_INVALID_POINTER); }
	{
		const tpbrt_textures_list_t textures_value {};
		const tpbrt_texture_handle_t handle_value {};
		EXPECT_EQ(tpbrt_get_texture_by_handle(&textures_value, &handle_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, token) {
	{ EXPECT_EQ(tpbrt_token_init(tpbrt_string_t {}, nullptr), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, tokenizer) {
	{ EXPECT_EQ(tpbrt_tokenizer_init(nullptr, tpbrt_string_t {}), TPBRT_ERROR_INVALID_POINTER); }
}

TEST(null_arguments, transform) {
	{
		tpbrt_transforms_list_t transforms_list_value {};
		const tpbrt_mat4_t transform_value {};
		tpbrt_transform_handle_t out_handle_value {};
		EXPECT_EQ(tpbrt_transforms_list_append(nullptr, &transform_value, &out_handle_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_append(&transforms_list_value, nullptr, &out_handle_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_append(&transforms_list_value, &transform_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_transforms_list_builder_t builder_value {};
		const tpbrt_mat4_t transform_value {};
		tpbrt_transform_handle_t out_handle_value {};
		EXPECT_EQ(tpbrt_transforms_list_builder_append(nullptr, &transform_value, &out_handle_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_builder_append(&builder_value, nullptr, &out_handle_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_builder_append(&builder_value, &transform_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_transforms_list_builder_t builder_value {};
		const tpbrt_mat4_animated_t transform_value {};
		tpbrt_transform_animated_t out_transform_value {};
		EXPECT_EQ(tpbrt_transforms_list_builder_append_animated(nullptr, &transform_value, &out_transform_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_builder_append_animated(&builder_value, nullptr, &out_transform_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_builder_append_animated(&builder_value, &transform_value, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_transforms_list_builder_t builder_value {};
		tpbrt_transforms_list_t list_value {};
		EXPECT_EQ(tpbrt_transforms_list_builder_init(nullptr, &list_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_transforms_list_builder_init(&builder_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
}

TEST(null_arguments, scene) {
	{
		tpbrt_char_t filepath_value[1] = {};
		const tpbrt_load_options_t options_value {};
		tpbrt_scene_t out_scene_value {};
		EXPECT_EQ(tpbrt_scene_load_from_file_ex(nullptr, &options_value, &out_scene_value), TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_scene_load_from_file_ex(filepath_value, &options_value, nullptr), TPBRT_ERROR_INVALID_POINTER);
	}
	{
		tpbrt_char_t data_value[1]				= {};
		tpbrt_char_t working_directory_value[1] = {};
		const tpbrt_load_options_t options_value {};
		tpbrt_scene_t out_scene_value {};
		EXPECT_EQ(tpbrt_scene_load_from_memory_ex(nullptr, working_directory_value, &options_value, &out_scene_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_scene_load_from_memory_ex(data_value, nullptr, &options_value, &out_scene_value),
		  TPBRT_ERROR_INVALID_POINTER);
		EXPECT_EQ(tpbrt_scene_load_from_memory_ex(data_value, working_directory_value, &options_value, nullptr),
		  TPBRT_ERROR_INVALID_POINTER);
	}
}

// NOLINTEND(readability-function-cognitive-complexity, readability-function-size)
