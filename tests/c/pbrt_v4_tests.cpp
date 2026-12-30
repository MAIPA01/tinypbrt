// Behavior taken from the source of pbrt-v4 (src/pbrt/parser.cpp, scene.cpp, paramdict.cpp, shapes.cpp).
#include <pch.hpp>

#include <tinypbrt/detail/shape_internal.h>
#include <test_helpers.hpp>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace tpbrt_test;

namespace {
	/// @brief Error of a scene loaded with given flags.
	tpbrt_result_t load_error(const std::string& source, const tpbrt_uint_t flags = 0u) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		return test_scene(source, &options).error();
	}

	/// @brief Checks if the parameter is not set in the scene.
	bool is_missing(const tpbrt_texture_handle_t& handle) {
		return handle.value_type == TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX &&
			   handle.as.texture_idx == TPBRT_TEXTURE_IDX_INVALID;
	}

	/// @brief x of the translation of a transform.
	tpbrt_float_t translation_x(const tpbrt_scene_t& scene, const tpbrt_transform_handle_t handle) {
		return origin(scene, handle)[0];
	}
} // namespace

#pragma region TRANSFORMS

TEST(pbrt_v4, world_begin_makes_both_transforms_active) {
	const test_scene s("ActiveTransform StartTime\nWorldBegin\nTranslate 3 0 0\nShape \"sphere\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(translation_x(*s, s->shapes.shapes[0].transform.start_transform), 3.0f);
	EXPECT_FLOAT_EQ(translation_x(*s, s->shapes.shapes[0].transform.end_transform), 3.0f);
}

TEST(pbrt_v4, world_coordinate_system) {
	const test_scene s("Translate 7 0 0\nWorldBegin\nTranslate 5 0 0\nCoordSysTransform \"world\"\nShape \"sphere\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(translation_x(*s, s->shapes.shapes[0].transform.start_transform), 0.0f);
}

TEST(pbrt_v4, coord_sys_transform_changes_both_transforms) {
	const test_scene s("WorldBegin\nTranslate 1 0 0\nCoordinateSystem \"a\"\nIdentity\nActiveTransform StartTime\n"
					   "CoordSysTransform \"a\"\nTranslate 2 0 0\nShape \"sphere\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(translation_x(*s, s->shapes.shapes[0].transform.start_transform), 3.0f);
	EXPECT_FLOAT_EQ(translation_x(*s, s->shapes.shapes[0].transform.end_transform), 1.0f);
}

TEST(pbrt_v4, directives_only_after_world_begin) {
		for (const tpbrt_char_t* const directive :
		  { "AttributeBegin\nAttributeEnd", "TransformBegin\nTransformEnd", "ReverseOrientation" }) {
			EXPECT_EQ(load_error(std::string(directive) + "\nWorldBegin\n"), TPBRT_ERROR_UNEXPECTED_TOKEN) << directive;
			EXPECT_EQ(load_error("WorldBegin\n" + std::string(directive) + "\n"), TPBRT_SUCCESS) << directive;
		}
}

TEST(pbrt_v4, degenerate_look_at) {
	EXPECT_EQ(load_error("LookAt 0 0 0  0 1 0  0 1 0\nWorldBegin\n"), TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("LookAt 0 0 0  0 -2 0  0 1 0\nWorldBegin\n"), TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("LookAt 1 2 3  1 2 3  0 1 0\nWorldBegin\n"), TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("LookAt 0 0 0  0 0 1  0 1 0\nWorldBegin\n"), TPBRT_SUCCESS);
}

#pragma endregion

#pragma region MESHES

TEST(pbrt_v4, mesh_attributes_with_a_wrong_count_are_discarded) {
	const test_scene s(
	  "WorldBegin\nShape \"trianglemesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0] \"integer indices\" [0 1 2]"
	  " \"normal N\" [0 0 1] \"vector3 S\" [1 0 0 1 0 0] \"point2 uv\" [0 0]\n"
	  "Shape \"trianglemesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0] \"integer indices\" [0 1 2]"
	  " \"normal N\" [0 0 1 0 0 1 0 0 1] \"point2 uv\" [0 0 1 0 0 1]\n"
	  "Shape \"bilinearmesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0 1 1 0] \"normal N\" [0 0 1] \"point2 uv\" [0 0]\n"
	);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& wrong = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(wrong.n.count, 0u);
	EXPECT_EQ(wrong.n.data, nullptr);
	EXPECT_EQ(wrong.s.count, 0u);
	EXPECT_EQ(wrong.uv.count, 0u);
	EXPECT_EQ(s->shapes.shapes[1].as.triangle_mesh.n.count, 3u);
	EXPECT_EQ(s->shapes.shapes[1].as.triangle_mesh.uv.count, 3u);
	EXPECT_EQ(s->shapes.shapes[2].as.bilinear_mesh.n.count, 0u);
	EXPECT_EQ(s->shapes.shapes[2].as.bilinear_mesh.uv.count, 0u);
}

TEST(pbrt_v4, excess_indices_are_discarded) {
	const test_scene s("WorldBegin\nShape \"trianglemesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0] \"integer indices\" [0 1 2 0 1]\n"
					   "Shape \"bilinearmesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0 1 1 0] \"integer indices\" [0 1 2 3 0 1 2]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].as.triangle_mesh.indices.count, 3u);
	EXPECT_EQ(s->shapes.shapes[1].as.bilinear_mesh.indices.count, 4u);
	// nothing is left
	EXPECT_EQ(load_error("WorldBegin\nShape \"trianglemesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0] \"integer indices\" [0 1]\n"),
	  TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0 1 1 0] \"integer indices\" [0]\n"),
	  TPBRT_ERROR_INVALID_PARAM_VALUE);
}

#pragma endregion

#pragma region IMPORT

TEST(pbrt_v4, import_has_its_own_state) {
	const temp_dir dir;
	const std::string main = dir.write("main.pbrt",
	  "WorldBegin\nTranslate 1 0 0\nImport \"part.pbrt\"\nShape \"disk\"\nNamedMaterial \"imported\"\nShape \"cylinder\"\n");
	std::ignore			   = dir.write("part.pbrt",
	  "MakeNamedMaterial \"imported\" \"string type\" \"conductor\"\nMaterial \"dielectric\"\nTranslate 10 0 0\n"
	  "Attribute \"shape\" \"float radius\" 4\nReverseOrientation\nShape \"sphere\"\n");

	const test_scene s	   = test_scene::from_file(main);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 3u);
	// the state of the importing file is the start of the imported one
	const tpbrt_shape_t& sphere = s->shapes.shapes[0];
	EXPECT_FLOAT_EQ(translation_x(*s, sphere.transform.start_transform), 11.0f);
	EXPECT_FLOAT_EQ(sphere.as.sphere.radius, 4.0f);
	// and its changes end with the file
	const tpbrt_shape_t& disk = s->shapes.shapes[1];
	EXPECT_FLOAT_EQ(translation_x(*s, disk.transform.start_transform), 1.0f);
	EXPECT_FLOAT_EQ(disk.as.disk.radius, 1.0f);
	EXPECT_EQ(disk.reverse_orientation, TPBRT_FALSE);
	EXPECT_EQ(disk.material.material_idx, TPBRT_MATERIAL_IDX_INVALID);
	// named entities stay
	EXPECT_EQ(s->materials.materials[s->shapes.shapes[2].material.material_idx].type, TPBRT_MATERIAL_TYPE_CONDUCTOR);
}

TEST(pbrt_v4, import_has_its_own_coordinate_systems) {
	const temp_dir dir;
	const std::string main = dir.write("main.pbrt",
	  "WorldBegin\nAttributeBegin\nTranslate 2 0 0\nCoordinateSystem \"outer\"\nAttributeEnd\nImport \"part.pbrt\"\n"
	  "CoordSysTransform \"inner\"\nShape \"sphere\"\nCoordSysTransform \"outer\"\nShape \"sphere\"\n");
	std::ignore			   = dir.write("part.pbrt",
	  "CoordSysTransform \"outer\"\nShape \"sphere\"\nTranslate 9 0 0\nCoordinateSystem \"inner\"\nInclude \"deep.pbrt\"\n");
	std::ignore			   = dir.write("deep.pbrt", "Identity\nCoordSysTransform \"inner\"\nShape \"sphere\"\n");

	const test_scene s	   = test_scene::from_file(main);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 4u);
	const std::vector<tpbrt_float_t> expected { 0.0f, 9.0f, 0.0f, 2.0f };
		for (tpbrt_size_t i = 0; i < expected.size(); ++i) {
			EXPECT_FLOAT_EQ(translation_x(*s, s->shapes.shapes[i].transform.start_transform), expected[i]) << i;
		}
}

TEST(pbrt_v4, import_inside_an_object) {
	const temp_dir dir;
	const std::string main =
	  dir.write("main.pbrt", "WorldBegin\nObjectBegin \"o\"\nImport \"part.pbrt\"\nObjectEnd\nObjectInstance \"o\"\n");
	std::ignore		   = dir.write("part.pbrt", "Shape \"sphere\"\nAttributeBegin\nShape \"disk\"\nAttributeEnd\n");

	const test_scene s = test_scene::from_file(main);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.count, 0u);
	ASSERT_EQ(s->objects.count, 1u);
	EXPECT_EQ(s->objects.objects[0].children.count, 2u);
}

TEST(pbrt_v4, import_errors) {
	const temp_dir dir;
	std::ignore		= dir.write("shape.pbrt", "Shape \"sphere\"\n");
	std::ignore		= dir.write("open.pbrt", "AttributeBegin\nShape \"sphere\"\n");
	std::ignore		= dir.write("close.pbrt", "AttributeEnd\n");
	std::ignore		= dir.write("object_end.pbrt", "ObjectEnd\n");
	const auto load = [&](const std::string& source) { return test_scene(source, dir.path().c_str()).error(); };

	EXPECT_EQ(load("Import \"shape.pbrt\"\nWorldBegin\n"), TPBRT_ERROR_UNEXPECTED_TOKEN);
	EXPECT_EQ(load("WorldBegin\nImport \"open.pbrt\"\nAttributeEnd\n"), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
	EXPECT_EQ(load("WorldBegin\nAttributeBegin\nImport \"close.pbrt\"\n"), TPBRT_ERROR_UNEXPECTED_TOKEN);
	EXPECT_EQ(load("WorldBegin\nObjectBegin \"o\"\nImport \"object_end.pbrt\"\n"), TPBRT_ERROR_UNEXPECTED_TOKEN);
	EXPECT_EQ(load("WorldBegin\nImport \"missing.pbrt\"\n"), TPBRT_ERROR_FILE_NOT_FOUND);
	// Include has the state of the including file
	EXPECT_EQ(load("WorldBegin\nInclude \"open.pbrt\"\nAttributeEnd\n"), TPBRT_SUCCESS);
}

#pragma endregion

#pragma region REFERENCES

TEST(pbrt_v4, names_defined_after_their_use) {
	const test_scene s("WorldBegin\nObjectInstance \"o\"\nNamedMaterial \"m\"\nMediumInterface \"in\" \"out\"\nShape \"sphere\"\n"
					   "LightSource \"point\"\nObjectBegin \"o\"\nShape \"disk\"\nObjectEnd\n"
					   "MakeNamedMedium \"out\" \"string type\" \"homogeneous\"\n"
					   "MakeNamedMaterial \"m\" \"string type\" \"conductor\"\n"
					   "MakeNamedMedium \"in\" \"string type\" \"homogeneous\"\nShape \"cylinder\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->instances.count, 1u);
	EXPECT_EQ(s->instances.instances[0].object.object_idx, 0u);

	const auto expect_names = [&](const tpbrt_shape_t& shape) {
		EXPECT_EQ(shape.material.material_idx, 0u);
		EXPECT_EQ(shape.interior_media_handle.media_idx, 1u);
		EXPECT_EQ(shape.exterior_media_handle.media_idx, 0u);
	};
	ASSERT_EQ(s->shapes.count, 2u);
	expect_names(s->shapes.shapes[0]);
	expect_names(s->shapes.shapes[1]);
	expect_names(s->objects.objects[0].children.shapes[0]);
	EXPECT_EQ(s->lights.lights_sources.lights[0].exterior_media_handle.media_idx, 0u);
	EXPECT_EQ(s->lights.lights_sources.lights[0].interior_media_handle.media_idx, 1u);
}

TEST(pbrt_v4, textures_and_materials_defined_after_a_material) {
	const test_scene s(
	  "ColorSpace \"rec2020\"\nWorldBegin\nMaterial \"diffuse\" \"texture reflectance\" \"t\"\nShape \"sphere\"\n"
	  "MakeNamedMaterial \"m\" \"string type\" \"diffuse\" \"texture displacement\" \"d\"\n"
	  "Material \"mix\" \"string materials\" [ \"m\" \"later\" ]\nShape \"disk\"\n"
	  "MakeNamedMaterial \"later\" \"string type\" \"conductor\"\n"
	  "Texture \"d\" \"float\" \"constant\"\nTexture \"t\" \"spectrum\" \"constant\"\n"
	);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->materials.count, 4u);
	const tpbrt_material_t* const materials = s->materials.materials;
		for (tpbrt_idx_t i = 0u; i < 4u; ++i) { EXPECT_EQ(materials[i].idx, i); }
	EXPECT_EQ(s->shapes.shapes[0].material.material_idx, 0u);
	EXPECT_EQ(materials[0].type, TPBRT_MATERIAL_TYPE_DIFFUSE);
	EXPECT_EQ(materials[0].as.diffuse.reflectance.as.texture_idx, 1u);
	EXPECT_EQ(to_std(materials[1].name), "m");
	EXPECT_EQ(materials[1].as.diffuse.bump_map.as.displacement.as.texture_idx, 0u);
	EXPECT_EQ(s->shapes.shapes[1].material.material_idx, 2u);
	EXPECT_EQ(materials[2].as.mix.materials[0].material_idx, 1u);
	EXPECT_EQ(materials[2].as.mix.materials[1].material_idx, 3u);

	EXPECT_EQ(load_error("WorldBegin\nMaterial \"diffuse\" \"texture reflectance\" \"t\"\n"), TPBRT_ERROR_NOT_FOUND);
	// a named material can use only the named ones before it, so there are no cycles
	EXPECT_EQ(load_error("WorldBegin\nMakeNamedMaterial \"a\" \"string type\" \"mix\" \"string materials\" [ \"b\" \"b\" ]\n"
						 "MakeNamedMaterial \"b\" \"string type\" \"diffuse\"\n"),
	  TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nMakeNamedMaterial \"a\" \"string type\" \"mix\" \"string materials\" [ \"a\" \"a\" ]\n"),
	  TPBRT_ERROR_NOT_FOUND);
}

TEST(pbrt_v4, textures_defined_after_a_shape) {
	const test_scene s("WorldBegin\nTexture \"name\" \"spectrum\" \"constant\"\n"
					   "Shape \"sphere\" \"texture alpha\" \"mask\"\n"
					   "Shape \"plymesh\" \"string filename\" \"a.ply\" \"texture displacement\" \"bumps\"\n"
					   "ObjectBegin \"o\"\nShape \"disk\" \"texture alpha\" \"name\"\nObjectEnd\n"
					   "Texture \"bumps\" \"float\" \"constant\"\nTexture \"mask\" \"float\" \"constant\"\n"
					   "Shape \"sphere\" \"texture alpha\" \"mask\"\nTexture \"name\" \"float\" \"constant\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const auto expect_texture = [](const tpbrt_texture_handle_t& handle, const tpbrt_idx_t idx) {
		ASSERT_EQ(handle.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX);
		EXPECT_EQ(handle.as.texture_idx, idx);
	};
	expect_texture(s->shapes.shapes[0].alpha, 2u);
	expect_texture(s->shapes.shapes[1].as.ply_mesh.displacement, 1u);
	expect_texture(s->shapes.shapes[2].alpha, 2u);
	// the float texture, not the spectrum texture with the same name defined before the shape
	expect_texture(s->objects.objects[0].children.shapes[0].alpha, 3u);

	EXPECT_EQ(load_error("WorldBegin\nShape \"sphere\" \"texture alpha\" \"t\"\n"), TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nShape \"sphere\" \"texture alpha\" \"t\"\nTexture \"t\" \"spectrum\" \"constant\"\n"),
	  TPBRT_ERROR_WRONG_TEXTURE_TYPE);
}

TEST(pbrt_v4, camera_medium_defined_after_the_camera) {
	const test_scene s("MediumInterface \"\" \"fog\"\nCamera \"perspective\"\n"
					   "MakeNamedMedium \"fog\" \"string type\" \"homogeneous\"\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->camera.interior_media_handle.media_idx, TPBRT_MEDIA_IDX_INVALID);
	EXPECT_EQ(s->camera.exterior_media_handle.media_idx, 0u);
}

TEST(pbrt_v4, undefined_names_are_errors_only_when_used) {
	EXPECT_EQ(load_error("WorldBegin\nObjectInstance \"o\"\n"), TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nNamedMaterial \"m\"\nShape \"sphere\"\n"), TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nMediumInterface \"m\" \"\"\nShape \"sphere\"\n"), TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nMediumInterface \"\" \"m\"\nLightSource \"point\"\n"), TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nObjectBegin \"o\"\nNamedMaterial \"m\"\nShape \"sphere\"\nObjectEnd\n"),
	  TPBRT_ERROR_NOT_FOUND);
	EXPECT_EQ(load_error("WorldBegin\nNamedMaterial \"m\"\nMediumInterface \"m\"\n"), TPBRT_SUCCESS);
}

#pragma endregion

#pragma region OBJECTS

TEST(pbrt_v4, objects_cannot_be_nested) {
	EXPECT_EQ(load_error("WorldBegin\nObjectBegin \"a\"\nObjectBegin \"b\"\nObjectEnd\nObjectEnd\n"),
	  TPBRT_ERROR_UNEXPECTED_TOKEN);
	EXPECT_EQ(load_error("WorldBegin\nObjectBegin \"a\"\nObjectEnd\nObjectBegin \"b\"\nObjectInstance \"a\"\nObjectEnd\n"),
	  TPBRT_ERROR_UNEXPECTED_TOKEN);
}

// pbrt-v4 has no such lights, the scene keeps what the file says
TEST(pbrt_v4, shapes_of_objects_keep_their_area_light) {
	const std::string source =
	  "WorldBegin\nAreaLightSource \"diffuse\"\nObjectBegin \"o\"\nShape \"sphere\"\nObjectEnd\nShape \"disk\"\n"
	  "ObjectInstance \"o\"\n";
	const test_scene s(source);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->objects.objects[0].children.shapes[0].area_light.area_light_idx, 0u);
	EXPECT_EQ(s->shapes.shapes[0].area_light.area_light_idx, 0u);

	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.flags				 = TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES;
	const test_scene flat(source, &options);
	ASSERT_TRUE(flat.ok()) << flat.error();
	ASSERT_EQ(flat->shapes.count, 2u);
	EXPECT_EQ(flat->shapes.shapes[1].area_light.area_light_idx, 0u);
}

TEST(pbrt_v4, shapes_with_the_interface_material_keep_their_area_light) {
	const std::string light = "WorldBegin\nAreaLightSource \"diffuse\"\n";
		for (const tpbrt_char_t* const material : { "Material \"interface\"", "Material \"none\"", "Material \"\"",
				 "NamedMaterial \"n\"\nMakeNamedMaterial \"n\" \"string type\" \"interface\"" }) {
			const test_scene s(light + material + "\nShape \"sphere\"\n");
			ASSERT_TRUE(s.ok()) << material << ": " << s.error();
			EXPECT_EQ(s->shapes.shapes[0].area_light.area_light_idx, 0u) << material;
		}
}

#pragma endregion

#pragma region END_OF_SCENE

TEST(pbrt_v4, end_of_the_scene) {
	EXPECT_EQ(load_error(""), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
	EXPECT_EQ(load_error("Camera \"perspective\"\n"), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
	EXPECT_EQ(load_error("WorldBegin\nAttributeBegin\nShape \"sphere\"\n"), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
	EXPECT_EQ(load_error("WorldBegin\nObjectBegin \"o\"\nShape \"sphere\"\n"), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
	EXPECT_EQ(load_error("WorldBegin"), TPBRT_SUCCESS);
}

#pragma endregion

#pragma region PARAMETERS

TEST(pbrt_v4, last_value_of_a_repeated_parameter) {
	const test_scene s("WorldBegin\nAttribute \"shape\" \"float radius\" 5 \"float zmin\" -0.5\n"
					   "Shape \"sphere\" \"float radius\" 1 \"float radius\" 2\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(s->shapes.shapes[0].as.sphere.radius, 2.0f);
	EXPECT_FLOAT_EQ(s->shapes.shapes[0].as.sphere.z_min, -0.5f);
}

TEST(pbrt_v4, unused_parameters) {
	static const std::vector<std::string> Scenes {
		"Camera \"perspective\" \"float foo\" 1\nWorldBegin\n",
		"Film \"rgb\" \"float fov\" 1\nWorldBegin\n",
		"Sampler \"halton\" \"integer foo\" 1\nWorldBegin\n",
		"Integrator \"path\" \"integer foo\" 1\nWorldBegin\n",
		"Accelerator \"bvh\" \"integer foo\" 1\nWorldBegin\n",
		"PixelFilter \"box\" \"float foo\" 1\nWorldBegin\n",
		"WorldBegin\nShape \"sphere\" \"float Radius\" 1\n",
		"WorldBegin\nShape \"disk\" \"float zmin\" 1\n",
		"WorldBegin\nMaterial \"diffuse\" \"float roughness\" 1\n",
		"WorldBegin\nMakeNamedMaterial \"m\" \"string type\" \"diffuse\" \"rgb foo\" [1 1 1]\n",
		"WorldBegin\nTexture \"t\" \"float\" \"constant\" \"float foo\" 1\n",
		"WorldBegin\nLightSource \"point\" \"float foo\" 1\n",
		"WorldBegin\nAreaLightSource \"diffuse\" \"float foo\" 1\n",
		"WorldBegin\nMakeNamedMedium \"m\" \"string type\" \"cloud\" \"float foo\" 1\n",
		// the same name with another type is another parameter
		"WorldBegin\nShape \"sphere\" \"integer radius\" 1 \"float radius\" 2\n",
	};
		for (const std::string& scene : Scenes) {
			EXPECT_EQ(load_error(scene), TPBRT_ERROR_UNUSED_PARAMETER) << scene;
			EXPECT_EQ(load_error(scene, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS), TPBRT_SUCCESS) << scene;
		}
	// parameters of Attribute can be unused
	EXPECT_EQ(
	  load_error("WorldBegin\nAttribute \"shape\" \"float foo\" 1 \"float radius\" 2\nShape \"disk\"\nShape \"sphere\"\n"),
	  TPBRT_SUCCESS
	);
}

TEST(pbrt_v4, directive_continued_after_an_included_file) {
	const temp_dir dir;
	const auto load = [&dir](const std::string& source, const tpbrt_uint_t flags = 0u) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		return test_scene(source, &options, dir.path().c_str());
	};
	std::ignore = dir.write("shape.pbrt", R"(Shape "sphere" "float radius" 2 # comment)");
	std::ignore = dir.write("nested.pbrt", "Shape \"disk\"\nInclude \"shape.pbrt\"");
	std::ignore = dir.write("translate.pbrt", "Translate 1");
	std::ignore = dir.write("array.pbrt", R"(Shape "trianglemesh" "point3 P" [0 0 0 1)");
	std::ignore = dir.write("unknown.pbrt", R"(Unknown "a")");
	std::ignore = dir.write("empty.pbrt", "\n");
	std::ignore = dir.write("string.pbrt", R"(Shape "sph)");

		for (const tpbrt_char_t* const file : { "shape.pbrt", "nested.pbrt" }) {
			const test_scene s =
			  load("WorldBegin\nInclude \"" + std::string(file) + "\"\n\"float zmin\" -1 \"float zmax\" 1\nShape \"disk\"\n");
			ASSERT_TRUE(s.ok()) << file << ": " << s.error();
			const tpbrt_shape_t& sphere = s->shapes.shapes[s->shapes.count - 2u];
			ASSERT_EQ(sphere.type, TPBRT_SHAPE_TYPE_SPHERE) << file;
			EXPECT_FLOAT_EQ(sphere.as.sphere.radius, 2.0f) << file;
			EXPECT_FLOAT_EQ(sphere.as.sphere.z_min, -1.0f) << file;
			EXPECT_FLOAT_EQ(sphere.as.sphere.z_max, 1.0f) << file;
		}

	const test_scene translated = load("WorldBegin\nInclude \"translate.pbrt\" 2 3\nShape \"sphere\"\n");
	ASSERT_TRUE(translated.ok()) << translated.error();
	TPBRT_EXPECT_VEC3_NEAR(origin(*translated, translated->shapes.shapes[0].transform.start_transform), 1.0f, 2.0f, 3.0f);

	const test_scene mesh = load("WorldBegin\nInclude \"array.pbrt\"\n0 0 0 1 0]\n");
	ASSERT_TRUE(mesh.ok()) << mesh.error();
	EXPECT_EQ(mesh->shapes.shapes[0].as.triangle_mesh.p.count, 3u);

	EXPECT_EQ(
	  load("WorldBegin\nInclude \"unknown.pbrt\"\n\"b\" [ 1 ]\n", TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES).error(),
	  TPBRT_SUCCESS
	);

	// nothing to continue
	EXPECT_NE(load("WorldBegin\nShape \"sphere\"\nInclude \"empty.pbrt\"\n\"float radius\" 2\n").error(), TPBRT_SUCCESS);
	EXPECT_NE(load("WorldBegin\nInclude \"translate.pbrt\" 2 3\n\"float radius\" 2\n").error(), TPBRT_SUCCESS);
	EXPECT_EQ(load("WorldBegin\nInclude \"translate.pbrt\"\n").error(), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
	EXPECT_NE(load("WorldBegin\nInclude \"string.pbrt\"\nere\"\n").error(), TPBRT_SUCCESS);
	// a file of Import is parsed alone
	EXPECT_NE(load("WorldBegin\nImport \"shape.pbrt\"\n\"float zmin\" -1\n").error(), TPBRT_SUCCESS);
	EXPECT_EQ(load("WorldBegin\nImport \"translate.pbrt\"\n2 3\n").error(), TPBRT_ERROR_UNEXPECTED_END_OF_FILE);
}

TEST(pbrt_v4, brackets_are_not_needed_around_one_value) {
	const test_scene s("Film \"rgb\" \"string filename\" [ \"a.exr\" ] \"integer xresolution\" [ 4 ]\nWorldBegin\n"
					   "MakeNamedMedium \"m\" \"string type\" \"uniformgrid\" \"float density\" 0.5\n"
					   "Shape \"curve\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ] \"float width\" 2\n"
					   "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ] "
					   "\"integer faceIndices\" 7\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_float_array_t& density = s->medias.medias[0].as.uniform_grid.density;
	ASSERT_EQ(density.count, 1u);
	EXPECT_FLOAT_EQ(density.data[0], 0.5f);
	const tpbrt_uint_array_t& face_indices = s->shapes.shapes[1].as.triangle_mesh.face_indices;
	ASSERT_EQ(face_indices.count, 1u);
	EXPECT_EQ(face_indices.data[0], 7u);

	EXPECT_EQ(load_error("WorldBegin\nMakeNamedMedium \"m\" \"string type\" \"uniformgrid\" \"float density\" \"a\"\n"),
	  TPBRT_ERROR_INVALID_OBJECT_TYPE);
	EXPECT_EQ(load_error("WorldBegin\nMaterial \"diffuse\" \"rgb reflectance\" 1\n"), TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);
}

TEST(pbrt_v4, spaces_in_a_parameter_declaration) {
	const test_scene s("WorldBegin\nShape \"sphere\" \" float radius\" 2 \"\tfloat\t zmin \" -1\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(s->shapes.shapes[0].as.sphere.radius, 2.0f);
	EXPECT_FLOAT_EQ(s->shapes.shapes[0].as.sphere.z_min, -1.0f);
}

TEST(pbrt_v4, old_names_of_the_interface_material) {
	const test_scene s("WorldBegin\nMaterial \"\"\nMaterial \"none\"\nMakeNamedMaterial \"a\" \"string type\" \"none\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
		for (tpbrt_size_t i = 0; i < s->materials.count; ++i) {
			EXPECT_EQ(s->materials.materials[i].type, TPBRT_MATERIAL_TYPE_INTERFACE) << i;
		}
	// a named material must have a type
	EXPECT_NE(load_error("WorldBegin\nMakeNamedMaterial \"a\" \"string type\" \"\"\n"), TPBRT_SUCCESS);
	EXPECT_NE(load_error("WorldBegin\nMakeNamedMaterial \"a\"\n"), TPBRT_SUCCESS);
}

TEST(pbrt_v4, normal_map_is_used_instead_of_displacement) {
	const test_scene s("WorldBegin\nTexture \"bumps\" \"float\" \"constant\"\n"
					   "Material \"diffuse\" \"texture displacement\" \"bumps\" \"string normalmap\" \"n.png\"\n"
					   "Material \"diffuse\" \"texture displacement\" \"bumps\" \"string normalmap\" \"\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_bump_map_params_t& both = s->materials.materials[0].as.diffuse.bump_map;
	ASSERT_EQ(both.type, TPBRT_MATERIAL_BUMP_MAP_TYPE_NORMAL_MAP);
	EXPECT_EQ(to_std(both.as.normal_map), "n.png");
	EXPECT_EQ(s->materials.materials[1].as.diffuse.bump_map.type, TPBRT_MATERIAL_BUMP_MAP_TYPE_DISPLACEMENT);
}

TEST(pbrt_v4, mean_free_path_is_a_spectrum) {
	const test_scene s("WorldBegin\nTexture \"path\" \"spectrum\" \"constant\"\n"
					   "Material \"subsurface\" \"rgb mfp\" [1 2 3]\nMaterial \"subsurface\" \"texture mfp\" \"path\"\n"
					   "Material \"subsurface\" \"float mfp\" 2\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_texture_handle_t& rgb = s->materials.materials[0].as.subsurface.mfp;
	ASSERT_EQ(rgb.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
	EXPECT_EQ(rgb.as.spectrum.type, TPBRT_SPECTRUM_TYPE_RGB);
	EXPECT_EQ(s->materials.materials[1].as.subsurface.mfp.as.texture_idx, 0u);
	EXPECT_FLOAT_EQ(s->materials.materials[2].as.subsurface.mfp.as.spectrum.as.constant, 2.0f);
}

TEST(pbrt_v4, remap_roughness_of_the_coated_conductor) {
	const test_scene s("WorldBegin\nMaterial \"coatedconductor\" \"bool remaproughness\" false\nMaterial \"coatedconductor\"\n"
					   "Material \"coatedconductor\" \"bool conductor.remaproughness\" false\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_t* const materials = s->materials.materials;
	EXPECT_EQ(materials[0].as.coated_conductor.conductor_roughness_params.remap_roughness, TPBRT_FALSE);
	EXPECT_EQ(materials[0].as.coated_conductor.interface_roughness_params.remap_roughness, TPBRT_FALSE);
	EXPECT_NE(materials[1].as.coated_conductor.conductor_roughness_params.remap_roughness, TPBRT_FALSE);
	EXPECT_NE(materials[1].as.coated_conductor.interface_roughness_params.remap_roughness, TPBRT_FALSE);
	EXPECT_EQ(materials[2].as.coated_conductor.conductor_roughness_params.remap_roughness, TPBRT_FALSE);
	EXPECT_NE(materials[2].as.coated_conductor.interface_roughness_params.remap_roughness, TPBRT_FALSE);
}

TEST(pbrt_v4, textures_of_coated_materials) {
	const test_scene s("WorldBegin\nTexture \"f\" \"float\" \"constant\"\nTexture \"s\" \"spectrum\" \"constant\"\n"
					   "Material \"coateddiffuse\" \"texture thickness\" \"f\"\n"
					   "Material \"coatedconductor\" \"texture thickness\" \"f\" \"texture reflectance\" \"s\"\n"
					   "Material \"coatedconductor\" \"texture conductor.eta\" \"s\" \"texture conductor.k\" \"s\""
					   " \"float interface.eta\" 1.25\n"
					   "Material \"coatedconductor\" \"spectrum interface.eta\" \"glass-BK7\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const auto expect_texture = [](const tpbrt_texture_handle_t& handle, const tpbrt_idx_t idx) {
		ASSERT_EQ(handle.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX);
		EXPECT_EQ(handle.as.texture_idx, idx);
	};
	const auto builtin = [](const tpbrt_texture_handle_t& handle) {
		EXPECT_EQ(handle.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
		EXPECT_EQ(handle.as.spectrum.type, TPBRT_SPECTRUM_TYPE_BUILTIN);
		return handle.as.spectrum.as.builtin;
	};
	expect_texture(s->materials.materials[0].as.coated_diffuse.thickness, 0u);

	const tpbrt_material_coated_conductor_params_t& reflective = s->materials.materials[1].as.coated_conductor;
	expect_texture(reflective.thickness, 0u);
	ASSERT_EQ(reflective.value_type, TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE);
	expect_texture(reflective.as.reflectance, 1u);
	EXPECT_FLOAT_EQ(reflective.interface_eta.as.spectrum.as.constant, 1.5f);

	const tpbrt_material_coated_conductor_params_t& textured = s->materials.materials[2].as.coated_conductor;
	ASSERT_EQ(textured.value_type, TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_ETA_K);
	expect_texture(textured.as.conductor.eta, 1u);
	expect_texture(textured.as.conductor.k, 1u);
	EXPECT_FLOAT_EQ(textured.interface_eta.as.spectrum.as.constant, 1.25f);
	EXPECT_FLOAT_EQ(textured.thickness.as.spectrum.as.constant, 0.01f);

	const tpbrt_material_coated_conductor_params_t& defaults = s->materials.materials[3].as.coated_conductor;
	EXPECT_EQ(builtin(defaults.interface_eta), TPBRT_SPECTRUM_BUILTIN_GLASS_BK7);
	EXPECT_EQ(builtin(defaults.as.conductor.eta), TPBRT_SPECTRUM_BUILTIN_METAL_CU_ETA);
	EXPECT_EQ(builtin(defaults.as.conductor.k), TPBRT_SPECTRUM_BUILTIN_METAL_CU_K);
}

TEST(pbrt_v4, pmj02bn_sampler) {
	const test_scene s("Sampler \"pmj02bn\" \"integer pixelsamples\" 65 \"integer seed\" 3\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->sampler.type, TPBRT_SAMPLER_TYPE_PMJ02BN);
	EXPECT_EQ(s->sampler.as.pmj02bn.pixel_samples, 65u);
	EXPECT_EQ(s->sampler.seed, 3);
}

TEST(pbrt_v4, names_of_nanovdb_grids) {
	const test_scene s("MakeNamedMedium \"a\" \"string type\" \"nanovdb\" \"string filename\" \"a.nvdb\"\n"
					   "MakeNamedMedium \"b\" \"string type\" \"nanovdb\" \"string filename\" \"b.nvdb\""
					   " \"string gridname\" \"smoke\" \"string temperaturename\" \"heat\"\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(to_std(s->medias.medias[0].as.nano_vdb.grid_name), "density");
	EXPECT_EQ(to_std(s->medias.medias[0].as.nano_vdb.temperature_name), "temperature");
	EXPECT_EQ(to_std(s->medias.medias[1].as.nano_vdb.grid_name), "smoke");
	EXPECT_EQ(to_std(s->medias.medias[1].as.nano_vdb.temperature_name), "heat");
}

TEST(pbrt_v4, face_indices_and_emission_of_meshes) {
	const std::string patches =
	  "Shape \"bilinearmesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0 1 1 0] \"integer indices\" [0 1 2 3 0 1 2 3]"
	  " \"string emissionfilename\" \"light.png\"";
	const std::string source = "WorldBegin\nShape \"trianglemesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0] \"integer faceIndices\" [7]\n"
							   "Shape \"trianglemesh\" \"point3 P\" [0 0 0 1 0 0 0 1 0] \"integer faceIndices\" [7 8]\n" +
							   patches + " \"integer faceIndices\" [5 6]\n" + patches + "\n";
	const auto faces		 = [](const tpbrt_uint_array_t& array) {
		return std::vector<tpbrt_uint_t>(array.data, array.data + array.count);
	};
	const test_scene s(source);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(faces(s->shapes.shapes[0].as.triangle_mesh.face_indices), std::vector<tpbrt_uint_t>({ 7u }));
	EXPECT_EQ(s->shapes.shapes[1].as.triangle_mesh.face_indices.count, 0u) << "a wrong count";
	EXPECT_EQ(faces(s->shapes.shapes[2].as.bilinear_mesh.face_indices), std::vector<tpbrt_uint_t>({ 5u, 6u }));
	EXPECT_EQ(to_std(s->shapes.shapes[2].as.bilinear_mesh.emission_file_name), "light.png");
	EXPECT_EQ(s->shapes.shapes[3].as.bilinear_mesh.face_indices.count, 0u);

	tpbrt_shape_t copy;
	ASSERT_EQ(tpbrt_shape_copy(&copy, &s->shapes.shapes[2]), TPBRT_SUCCESS);
	EXPECT_EQ(faces(copy.as.bilinear_mesh.face_indices), std::vector<tpbrt_uint_t>({ 5u, 6u }));
	EXPECT_EQ(to_std(copy.as.bilinear_mesh.emission_file_name), "light.png");
	tpbrt_shape_free(&copy);

	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.flags				 = TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH;
	const test_scene converted(source, &options);
	ASSERT_TRUE(converted.ok()) << converted.error();
	EXPECT_EQ(faces(converted->shapes.shapes[2].as.triangle_mesh.face_indices), std::vector<tpbrt_uint_t>({ 5u, 5u, 6u, 6u }));
	EXPECT_EQ(converted->shapes.shapes[3].as.triangle_mesh.face_indices.count, 0u);
}

TEST(pbrt_v4, old_names_of_parameters) {
	const test_scene s(
	  "WorldBegin\nMaterial \"hair\" \"rgb color\" [.1 .2 .3]\n"
	  "MakeNamedMedium \"a\" \"string type\" \"uniformgrid\" \"float density\" [1] \"float temperaturecutoff\" 5\n"
	  "MakeNamedMedium \"b\" \"string type\" \"nanovdb\" \"string filename\" \"b.nvdb\""
	  " \"float temperaturecutoff\" 5 \"float temperatureoffset\" 6\n"
	);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_texture_handle_t& reflectance = s->materials.materials[0].as.hair.reflectance;
	ASSERT_EQ(reflectance.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
	EXPECT_EQ(reflectance.as.spectrum.type, TPBRT_SPECTRUM_TYPE_RGB);
	EXPECT_FLOAT_EQ(s->medias.medias[0].as.uniform_grid.temperature_offset, 5.0f);
	EXPECT_FLOAT_EQ(s->medias.medias[1].as.nano_vdb.temperature_offset, 6.0f) << "the new name wins";
}

/// @brief A directive of pbrt-v4 and the parameters pbrt-v4 reads for it.
struct known_params {
	const tpbrt_char_t* directive;
	std::vector<std::string> params;
	bool in_world = true;
};

// every parameter pbrt-v4 reads (also the ones without a field in the C API) is a known one
TEST(pbrt_v4, parameters_of_pbrt_are_known) {
	static const std::vector<std::string> Roughness { "\"float roughness\" 0.1", "\"float uroughness\" 0.1",
		"\"float vroughness\" 0.1", "\"bool remaproughness\" false" };
	static const std::vector<std::string> Bump { R"("texture displacement" "f")", R"("string normalmap" "n.png")",
		R"("texture displacement" "f" "string normalmap" "n.png")" };
	static const std::vector<std::string> CameraBase { "\"float shutteropen\" 0.1", "\"float shutterclose\" 0.9" };
	static const std::vector<std::string> CameraLens { "\"float lensradius\" 0.1", "\"float focaldistance\" 10",
		"\"float frameaspectratio\" 1", "\"float screenwindow\" [-1 1 -1 1]" };
	static const std::vector<std::string> FilmBase { R"("string filename" "a.exr")", "\"integer xresolution\" 4",
		"\"integer yresolution\" 4", "\"integer pixelbounds\" [0 1 0 1]", "\"float cropwindow\" [0 1 0 1]",
		"\"float diagonal\" 35", "\"float iso\" 100", "\"float whitebalance\" 5000", R"("string sensor" "cie1931")",
		"\"float maxcomponentvalue\" 10", "\"bool savefp16\" true" };
	static const std::vector<std::string> Mapping { R"("string mapping" "uv")", "\"float uscale\" 2", "\"float vscale\" 2",
		"\"float udelta\" 1", "\"float vdelta\" 1", R"("string mapping" "planar" "vector3 v1" [1 0 0] "vector3 v2" [0 1 0])" };
	static const std::vector<std::string> Image { "\"float maxanisotropy\" 8", R"("string filter" "bilinear")",
		R"("string wrap" "repeat")", "\"float scale\" 2", "\"bool invert\" true", R"("string encoding" "sRGB")" };
	static const std::vector<std::string> Sigma { "\"rgb sigma_a\" [1 1 1]", "\"rgb sigma_s\" [1 1 1]", "\"float g\" 0.1" };
	static const std::vector<std::string> Box { "\"point3 p0\" [0 0 0]", "\"point3 p1\" [1 1 1]" };
	static const std::vector<std::string> Temperature { "\"float temperatureoffset\" 1", "\"float temperaturecutoff\" 1",
		"\"float temperaturescale\" 1", "\"float Lescale\" 1", "\"float scale\" 1" };
	static const std::vector<std::string> Layers { "\"float thickness\" 0.1", R"("texture thickness" "f")",
		"\"integer maxdepth\" 1", "\"integer nsamples\" 1", "\"float g\" 0.1", "\"rgb albedo\" [1 1 1]",
		"\"rgb reflectance\" [1 1 1]" };
	static const std::vector<std::string> Seed { "\"integer pixelsamples\" 4", "\"integer seed\" 1" };
	static const std::vector<std::string> Randomization { R"("string randomization" "none")" };
	const auto join = [](const std::vector<std::vector<std::string>>& lists) {
		std::vector<std::string> all;
			for (const std::vector<std::string>& list : lists) { all.insert(all.end(), list.begin(), list.end()); }
		return all;
	};
	static constexpr const tpbrt_char_t* Triangle = R"(Shape "trianglemesh" "point3 P" [0 0 0 1 0 0 0 1 0])";
	static constexpr const tpbrt_char_t* Patch	  = R"(Shape "bilinearmesh" "point3 P" [0 0 0 1 0 0 0 1 0 1 1 0])";

	const std::vector<known_params> known {
		{ "Camera \"orthographic\"", join({ CameraBase, CameraLens }), false },
		{ "Camera \"perspective\"", join({ CameraBase, CameraLens, { "\"float fov\" 40" } }), false },
		{ "Camera \"spherical\"", join({ CameraBase, CameraLens, { R"("string mapping" "equalarea")" } }), false },
		{ "Camera \"realistic\"",
		 join({ CameraBase, { R"("string lensfile" "a.dat")", "\"float aperturediameter\" 1", "\"float focusdistance\" 1",
								   R"("string aperture" "gaussian")" } }),
		 false },
		{ "Film \"rgb\"", FilmBase, false },
		{ "Film \"gbuffer\"", join({ FilmBase, { R"("string coordinatesystem" "world")" } }), false },
		{ "Film \"spectral\"",
		 join({ FilmBase, { "\"integer nbuckets\" 8", "\"float lambdamin\" 400", "\"float lambdamax\" 700" } }), false },
		{ "Sampler \"halton\"", join({ Seed, Randomization }), false },
		{ "Sampler \"paddedsobol\"", join({ Seed, Randomization }), false },
		{ "Sampler \"zsobol\"", join({ Seed, Randomization }), false },
		{ "Sampler \"sobol\"", join({ Seed, Randomization }), false },
		{ "Sampler \"independent\"", Seed, false },
		{ "Sampler \"pmj02bn\"", Seed, false },
		{ "Sampler \"stratified\"",
		 { "\"bool jitter\" true", "\"integer xsamples\" 2", "\"integer ysamples\" 2", "\"integer seed\" 1" }, false },
		{ "PixelFilter \"box\"", { "\"float xradius\" 1", "\"float yradius\" 1" }, false },
		{ "PixelFilter \"triangle\"", { "\"float xradius\" 1", "\"float yradius\" 1" }, false },
		{ "PixelFilter \"gaussian\"", { "\"float xradius\" 1", "\"float yradius\" 1", "\"float sigma\" 1" }, false },
		{ "PixelFilter \"mitchell\"", { "\"float xradius\" 1", "\"float yradius\" 1", "\"float B\" 1", "\"float C\" 1" }, false },
		{ "PixelFilter \"sinc\"", { "\"float xradius\" 1", "\"float yradius\" 1", "\"float tau\" 1" }, false },
		{ "Integrator \"randomwalk\"", { "\"integer maxdepth\" 1" }, false },
		{ "Integrator \"simplepath\"", { "\"integer maxdepth\" 1", "\"bool samplelights\" true", "\"bool samplebsdf\" true" },
		 false },
		{ "Integrator \"lightpath\"", { "\"integer maxdepth\" 1" }, false },
		{ "Integrator \"path\"", { "\"integer maxdepth\" 1", R"("string lightsampler" "bvh")", "\"bool regularize\" true" },
		 false },
		{ "Integrator \"simplevolpath\"", { "\"integer maxdepth\" 1" }, false },
		{ "Integrator \"volpath\"", { "\"integer maxdepth\" 1", R"("string lightsampler" "bvh")", "\"bool regularize\" true" },
		 false },
		{ "Integrator \"ambientocclusion\"", { "\"bool cossample\" true", "\"float maxdistance\" 1" }, false },
		{ "Integrator \"bdpt\"",
		 { "\"integer maxdepth\" 1", "\"bool visualizestrategies\" true", "\"bool visualizeweights\" true",
				"\"bool regularize\" true" },
		 false },
		{ "Integrator \"mlt\"",
		 { "\"integer maxdepth\" 1", "\"integer bootstrapsamples\" 1", "\"integer chains\" 1",
				"\"integer mutationsperpixel\" 1", "\"float largestepprobability\" 0.1", "\"float sigma\" 0.1",
				"\"bool regularize\" true" },
		 false },
		{ "Integrator \"sppm\"",
		 { "\"integer maxdepth\" 1", "\"integer photonsperiteration\" 1", "\"float radius\" 1", "\"integer seed\" 1" },
		 false },
		{ "Accelerator \"bvh\"", { R"("string splitmethod" "sah")", "\"integer maxnodeprims\" 1" }, false },
		{ "Accelerator \"kdtree\"",
		 { "\"integer intersectcost\" 1", "\"integer traversalcost\" 1", "\"float emptybonus\" 0.1", "\"integer maxprims\" 1",
				"\"integer maxdepth\" 1" },
		 false },
		{ "LightSource \"point\"", { "\"rgb I\" [1 1 1]", "\"float scale\" 1", "\"float power\" 1", "\"point3 from\" [0 0 0]" } },
		{ "LightSource \"distant\"", { "\"rgb L\" [1 1 1]", "\"float scale\" 1", "\"float illuminance\" 1",
										 "\"point3 from\" [0 0 0]", "\"point3 to\" [0 0 1]" } },
		{ R"(LightSource "projection" "string filename" "a.png")",
		 { "\"float scale\" 1", "\"float power\" 1", "\"float fov\" 1" } },
		{ R"(LightSource "goniometric" "string filename" "a.png")",
		 { "\"rgb I\" [1 1 1]", "\"float scale\" 1", "\"float power\" 1" } },
		{ "LightSource \"spot\"", { "\"rgb I\" [1 1 1]", "\"float scale\" 1", "\"float power\" 1", "\"float coneangle\" 1",
									  "\"float conedeltaangle\" 1", "\"point3 from\" [0 0 0]", "\"point3 to\" [0 0 1]" } },
		{ "LightSource \"infinite\"", { "\"rgb L\" [1 1 1]", "\"float scale\" 1", "\"float illuminance\" 1",
										  R"("string filename" "a.png")", "\"point3 portal\" [0 0 0 1 0 0 1 1 0 0 1 0]" } },
		{ "AreaLightSource \"diffuse\"", { "\"rgb L\" [1 1 1]", "\"float scale\" 1", "\"float power\" 1",
											 "\"bool twosided\" true", R"("string filename" "a.png")" } },
		{ R"(MakeNamedMedium "m" "string type" "homogeneous")",
		 join({ Sigma, { R"("string preset" "Apple")", "\"rgb Le\" [1 1 1]", "\"float Lescale\" 1", "\"float scale\" 1" } }) },
		{ R"(MakeNamedMedium "m" "string type" "uniformgrid")",
		 join({ Sigma, Box, Temperature,
				{ "\"float density\" [1]", "\"float temperature\" [1]", "\"integer nx\" 1", "\"integer ny\" 1",
					"\"integer nz\" 1", "\"rgb Le\" [1 1 1]" } }) },
		{ R"(MakeNamedMedium "m" "string type" "rgbgrid")",
		 join({ Sigma, Box,
				{ R"("rgb Le" [1 1 1] "rgb sigma_a" [1 1 1])", "\"integer nx\" 1", "\"integer ny\" 1", "\"integer nz\" 1",
					"\"float Lescale\" 1", "\"float scale\" 1" } }) },
		{ R"(MakeNamedMedium "m" "string type" "cloud")",
		 join({ Sigma, Box, { "\"float density\" 1", "\"float wispiness\" 1", "\"float frequency\" 1" } }) },
		{ R"(MakeNamedMedium "m" "string type" "nanovdb" "string filename" "a.nvdb")",
		 join({ Sigma, Temperature, { R"("string gridname" "density")", R"("string temperaturename" "temperature")" } }) },
		{ R"(Texture "t" "spectrum" "constant")", { "\"rgb value\" [1 1 1]" } },
		{ R"(Texture "t" "float" "bilerp")",
		 join({ Mapping, { "\"float v00\" 1", "\"float v01\" 1", "\"float v10\" 1", "\"float v11\" 1" } }) },
		{ R"(Texture "t" "float" "checkerboard")",
		 join({ Mapping, { "\"integer dimension\" 2", "\"float tex1\" 1", "\"float tex2\" 1" } }) },
		{ R"(Texture "t" "float" "checkerboard" "integer dimension" 3)", { "\"float tex1\" 1" } },
		{ R"(Texture "t" "float" "dots")", join({ Mapping, { "\"float inside\" 1", "\"float outside\" 1" } }) },
		{ R"(Texture "t" "float" "fbm")", { "\"integer octaves\" 8", "\"float roughness\" 0.5" } },
		{ R"(Texture "t" "float" "windy")", {} },
		{ R"(Texture "t" "float" "wrinkled")", { "\"integer octaves\" 8", "\"float roughness\" 0.5" } },
		{ R"(Texture "t" "spectrum" "marble")",
		 { "\"integer octaves\" 8", "\"float roughness\" 0.5", "\"float scale\" 1", "\"float variation\" 1" } },
		{ R"(Texture "t" "spectrum" "imagemap" "string filename" "a.png")", join({ Mapping, Image }) },
		{ R"(Texture "t" "float" "imagemap" "string filename" "a.png")", join({ Mapping, Image }) },
		{ R"(Texture "t" "spectrum" "mix")", { "\"rgb tex1\" [1 1 1]", "\"rgb tex2\" [1 1 1]", "\"float amount\" 0.1" } },
		{ R"(Texture "t" "spectrum" "directionmix")",
		 { "\"rgb tex1\" [1 1 1]", "\"rgb tex2\" [1 1 1]", "\"vector3 dir\" [0 1 0]" } },
		{ R"(Texture "t" "spectrum" "ptex" "string filename" "a.ptx")", { R"("string encoding" "sRGB")", "\"float scale\" 1" } },
		{ R"(Texture "t" "spectrum" "scale")", { "\"rgb tex\" [1 1 1]", "\"float scale\" 1" } },
		{ "Material \"diffuse\"", join({ Bump, { "\"rgb reflectance\" [1 1 1]" } }) },
		{ "Material \"diffusetransmission\"",
		 join({ Bump, { "\"rgb reflectance\" [1 1 1]", "\"rgb transmittance\" [1 1 1]", "\"float scale\" 1" } }) },
		{ "Material \"dielectric\"", join({ Bump, Roughness, { "\"float eta\" 1.5" } }) },
		{ "Material \"thindielectric\"", join({ Bump, { "\"float eta\" 1.5" } }) },
		{ "Material \"conductor\"",
		 join({ Bump, Roughness,
				{ R"("spectrum eta" "metal-Ag-eta")", R"("spectrum k" "metal-Ag-k")", "\"rgb reflectance\" [1 1 1]" } }) },
		{ "Material \"coateddiffuse\"", join({ Bump, Roughness, Layers, { "\"float eta\" 1.5" } }) },
		{ "Material \"coatedconductor\"",
		 join({ Bump, Layers,
				{ "\"float interface.roughness\" 0.1", "\"float interface.uroughness\" 0.1", "\"float interface.vroughness\" 0.1",
					"\"float interface.eta\" 1.5", "\"float conductor.roughness\" 0.1", "\"float conductor.uroughness\" 0.1",
					"\"float conductor.vroughness\" 0.1", R"("spectrum conductor.eta" "metal-Ag-eta")",
					R"("spectrum conductor.k" "metal-Ag-k")", "\"bool remaproughness\" false" } }) },
		{ "Material \"subsurface\"",
		 join({ Bump, Roughness, Sigma,
				{ R"("string name" "Apple")", "\"rgb reflectance\" [1 1 1]", "\"float scale\" 1", "\"float eta\" 1.5" } }) },
		{ "Material \"hair\"", join({ Bump, { "\"rgb sigma_a\" [1 1 1]", "\"rgb reflectance\" [1 1 1]", "\"rgb color\" [1 1 1]",
												"\"float eumelanin\" 1", "\"float pheomelanin\" 1", "\"float eta\" 1.5",
												"\"float beta_m\" 0.1", "\"float beta_n\" 0.1", "\"float alpha\" 2" } }) },
		{ R"(Material "measured" "string filename" "a.bsdf")", Bump },
		{ R"(Material "mix" "string materials" ["a" "b"])", { "\"float amount\" 0.1" } },
		{ "Material \"interface\"", { R"("string normalmap" "n.png")" } },
		{ "Shape \"sphere\"", { "\"float radius\" 1", "\"float zmin\" -1", "\"float zmax\" 1", "\"float phimax\" 90",
								  "\"float alpha\" 1", R"("texture alpha" "f")" } },
		{ "Shape \"cylinder\"", { "\"float radius\" 1", "\"float zmin\" -1", "\"float zmax\" 1", "\"float phimax\" 90" } },
		{ "Shape \"disk\"", { "\"float radius\" 1", "\"float height\" 1", "\"float innerradius\" 0.1", "\"float phimax\" 90" } },
		{ Triangle, { "\"integer indices\" [0 1 2]", "\"point2 uv\" [0 0 1 0 0 1]", "\"vector3 S\" [1 0 0 1 0 0 1 0 0]",
						"\"normal N\" [0 0 1 0 0 1 0 0 1]", "\"integer faceIndices\" [0]" } },
		{ Patch, { "\"integer indices\" [0 1 2 3]", "\"point2 uv\" [0 0 1 0 0 1 1 1]", "\"normal N\" [0 0 1 0 0 1 0 0 1 0 0 1]",
					 "\"integer faceIndices\" [0]", R"("string emissionfilename" "a.png")" } },
		{ R"(Shape "curve" "point3 P" [0 0 0 1 0 0 2 0 0 3 0 0])",
		 { "\"float width\" 1", "\"float width0\" 1", "\"float width1\" 1", "\"integer degree\" 3",
				R"("string basis" "bezier")", R"("string type" "cylinder")", "\"normal N\" [0 0 1 0 0 1]",
				"\"integer splitdepth\" 1" } },
		{ R"(Shape "plymesh" "string filename" "a.ply")", { "\"float edgelength\" 1", R"("texture displacement" "f")" } },
		{ R"(Shape "loopsubdiv" "point3 P" [0 0 0 1 0 0 0 1 0] "integer indices" [0 1 2])",
		 { "\"integer levels\" 1", R"("string scheme" "loop")" } },
	};
	static constexpr const tpbrt_char_t* World = "WorldBegin\nTexture \"f\" \"float\" \"constant\"\n"
												 "MakeNamedMaterial \"a\" \"string type\" \"diffuse\"\n"
												 "MakeNamedMaterial \"b\" \"string type\" \"diffuse\"\n";
		for (const known_params& directive : known) {
			std::vector<std::string> all = directive.params;
			all.emplace_back(); // and without any
				for (const std::string& param : all) {
					const std::string text = std::string(directive.directive) + " " + param + "\n";
					EXPECT_EQ(load_error(directive.in_world ? World + text : text + World), TPBRT_SUCCESS) << text;
				}
		}
}

TEST(pbrt_v4, negative_rgb) {
	EXPECT_EQ(load_error("WorldBegin\nMaterial \"diffuse\" \"rgb reflectance\" [-0.1 0 0]\n"), TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("WorldBegin\nLightSource \"point\" \"rgb I\" [1 1 -1]\n"), TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("WorldBegin\nMaterial \"conductor\" \"rgb eta\" [3 0 0]\n"), TPBRT_SUCCESS);
}

TEST(pbrt_v4, values_of_spectra) {
	EXPECT_EQ(load_error("WorldBegin\nMaterial \"diffuse\" \"spectrum reflectance\" [400 0.5 500]\n"),
	  TPBRT_ERROR_INVALID_PARAM_VALUE);
	EXPECT_EQ(load_error("WorldBegin\nMaterial \"conductor\" \"spectrum eta\" [ \"metal-Ag-eta\" \"metal-Au-eta\" ]\n"),
	  TPBRT_ERROR_TOO_MANY_VALUES);

	// a name in brackets, like in the scenes of pbrt-v4
	const test_scene s("WorldBegin\nMaterial \"conductor\" \"spectrum eta\" [ \"metal-Ag-eta\" ] \"spectrum k\" [ \"a.spd\" ]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_conductor_params_t& conductor = s->materials.materials[0].as.conductor;
	EXPECT_EQ(conductor.as.conductor.eta.as.spectrum.type, TPBRT_SPECTRUM_TYPE_BUILTIN);
	EXPECT_EQ(conductor.as.conductor.eta.as.spectrum.as.builtin, TPBRT_SPECTRUM_BUILTIN_METAL_AG_ETA);
	EXPECT_EQ(conductor.as.conductor.k.as.spectrum.type, TPBRT_SPECTRUM_TYPE_FILE);
	EXPECT_EQ(to_std(conductor.as.conductor.k.as.spectrum.as.file_name), "a.spd");
}

#pragma endregion

#pragma region OPTIONS

TEST(pbrt_v4, options_without_a_type) {
	const test_scene s("Option \"disablepixeljitter\" true\n"
					   "Option \"displacementedgescale\" 2\n"
					   "Option \"msereferenceimage\" \"mse.exr\"\n"
					   "Option \"rendercoordsys\" \"world\"\n"
					   "Option \"seed\" 7\n"
					   "WorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_TRUE(s->options.disable_pixel_jitter);
	EXPECT_FLOAT_EQ(s->options.displacement_edge_scale, 2.0f);
	EXPECT_EQ(to_std(s->options.mse_reference_image), "mse.exr");
	EXPECT_EQ(s->options.render_coord_sys, TPBRT_COORD_SYSTEM_TYPE_WORLD);
	EXPECT_EQ(s->options.seed, 7);

	EXPECT_EQ(load_error("Option \"nosuchoption\" true\nWorldBegin\n"), TPBRT_ERROR_INVALID_OPTION);
	EXPECT_NE(load_error("Option \"\" true\nWorldBegin\n"), TPBRT_SUCCESS);
	EXPECT_EQ(load_error("Option \"disablepixeljitter\" \"true\"\nWorldBegin\n"), TPBRT_ERROR_INVALID_OBJECT_TYPE);
	EXPECT_EQ(load_error("Option \"text seed\" 7\nWorldBegin\n"), TPBRT_ERROR_INVALID_PARAM_TYPE);
	EXPECT_EQ(load_error("Film \"rgb\" \"iso\" 200\nWorldBegin\n"), TPBRT_ERROR_INVALID_PARAM_TYPE)
	  << "only options have no type";
}

TEST(pbrt_v4, repeated_options_leak_nothing) {
	expect_no_leaks_when_memory_runs_out(
	  "Option \"msereferenceimage\" \"a.exr\"\nOption \"msereferenceimage\" \"b.exr\"\n"
	  "Option \"msereferenceout\" \"a.txt\"\nOption \"msereferenceout\" \"b.txt\"\nWorldBegin\n",
	  0u
	);
	const test_scene s("Option \"msereferenceout\" \"a.txt\"\nOption \"msereferenceout\" \"b.txt\"\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(to_std(s->options.mse_reference_out), "b.txt");
}

TEST(pbrt_v4, options_after_world_begin) {
	const test_scene s("Option \"seed\" 1\nWorldBegin\nOption \"seed\" 2\nAttributeBegin\nOption \"integer seed\" 3\n"
					   "AttributeEnd\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->options.seed, 3);
}

TEST(pbrt_v4, names_of_options_ignore_case_and_separators) {
	const test_scene s("Option \"disablePixelJitter\" true\n"
					   "Option \"bool force-diffuse\" true\n"
					   "Option \"Render_Coord_Sys\" \"camera\"\n"
					   "WorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_TRUE(s->options.disable_pixel_jitter);
	EXPECT_TRUE(s->options.force_diffuse);
	EXPECT_EQ(s->options.render_coord_sys, TPBRT_COORD_SYSTEM_TYPE_CAMERA);
	EXPECT_EQ(load_error("Option \"seeds\" 1\nWorldBegin\n"), TPBRT_ERROR_INVALID_OPTION);
	EXPECT_EQ(load_error("Option \"see\" 1\nWorldBegin\n"), TPBRT_ERROR_INVALID_OPTION);
}

TEST(pbrt_v4, resolved_path_of_an_option_without_a_type) {
	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.flags				 = TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS;
	const test_scene s("Option \"mseReferenceImage\" \"mse.exr\"\nWorldBegin\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const std::string path = to_std(s->options.mse_reference_image);
	EXPECT_GT(path.size(), std::string("mse.exr").size()) << path;
}

TEST(pbrt_v4, objects_keep_the_color_space_they_were_defined_in) {
	const std::string objects = "Material \"diffuse\" \"rgb reflectance\" [ 1 0 0 ]\n"
								"LightSource \"point\" \"rgb I\" [ 1 0 0 ]\n"
								"AreaLightSource \"diffuse\" \"rgb L\" [ 1 0 0 ]\n";
	const test_scene s("ColorSpace \"rec2020\"\nFilm \"rgb\"\nColorSpace \"srgb\"\nWorldBegin\n" + objects +
					   "AttributeBegin\nColorSpace \"dci-p3\"\n" + objects +
					   "MakeNamedMaterial \"named\" \"string type\" \"diffuse\"\n"
					   "MakeNamedMedium \"medium\" \"string type\" \"homogeneous\" \"rgb sigma_a\" [ 1 0 0 ]\n"
					   "AttributeEnd\n" +
					   objects);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->film.color_space, TPBRT_COLOR_SPACE_REC_2020);
	ASSERT_EQ(s->medias.count, 1u);
	EXPECT_EQ(s->medias.medias[0].color_space, TPBRT_COLOR_SPACE_DCI_P3);

	const tpbrt_material_t* const materials = s->materials.materials;
	ASSERT_EQ(s->materials.count, 4u);
	EXPECT_EQ(materials[0].color_space, TPBRT_COLOR_SPACE_SRGB);
	EXPECT_EQ(materials[1].color_space, TPBRT_COLOR_SPACE_DCI_P3);
	EXPECT_EQ(materials[2].color_space, TPBRT_COLOR_SPACE_DCI_P3) << "named";
	EXPECT_EQ(materials[3].color_space, TPBRT_COLOR_SPACE_SRGB) << "after AttributeEnd";

	const std::array<tpbrt_color_space_t, 3> lights { TPBRT_COLOR_SPACE_SRGB, TPBRT_COLOR_SPACE_DCI_P3, TPBRT_COLOR_SPACE_SRGB };
	ASSERT_EQ(s->lights.lights_sources.count, lights.size());
	ASSERT_EQ(s->lights.area_lights.count, lights.size());
		for (tpbrt_size_t i = 0u; i < lights.size(); ++i) {
			EXPECT_EQ(s->lights.lights_sources.lights[i].color_space, lights[i]) << i;
			EXPECT_EQ(s->lights.area_lights.lights[i].color_space, lights[i]) << i;
		}

	EXPECT_EQ(test_scene("WorldBegin\n")->film.color_space, TPBRT_COLOR_SPACE_SRGB) << "default";
}

TEST(pbrt_v4, colors_of_attributes_have_the_color_space_of_the_attribute) {
	constexpr tpbrt_float_t Eps = 1e-3f;
	const auto expect_rgb = [](const tpbrt_rgb_t rgb, const std::array<tpbrt_float_t, 3>& expected, const char* const what) {
		EXPECT_NEAR(rgb.r, expected[0], Eps) << what;
		EXPECT_NEAR(rgb.g, expected[1], Eps) << what;
		EXPECT_NEAR(rgb.b, expected[2], Eps) << what;
	};
	const test_scene s("WorldBegin\nColorSpace \"rec2020\"\n"
					   "Attribute \"material\" \"rgb reflectance\" [ 1 0 0 ]\n"
					   "Attribute \"texture\" \"rgb value\" [ 1 0 0 ]\n"
					   "ColorSpace \"aces2065-1\"\n"
					   "Attribute \"light\" \"rgb L\" [ 1 1 1 ] \"rgb I\" [ 0.5 0.25 1 ]\n"
					   "Attribute \"medium\" \"rgb sigma_a\" [ 1 1 1 ] \"rgb Le\" [ 1 1 1 ]\n"
					   "ColorSpace \"srgb\"\n"
					   "Material \"diffuse\"\n"
					   "Material \"diffuse\" \"rgb reflectance\" [ 1 0 0 ]\n"
					   "Texture \"t\" \"spectrum\" \"constant\"\n"
					   "LightSource \"point\"\n"
					   "AreaLightSource \"diffuse\"\n"
					   "MakeNamedMedium \"m\" \"string type\" \"homogeneous\"\n"
					   "ColorSpace \"rec2020\"\nMaterial \"diffuse\"\n");
	ASSERT_TRUE(s.ok()) << s.error();

	// reflectances are relative to the white of the color space, so white stays white
	constexpr std::array<tpbrt_float_t, 3> Rec2020Red { 1.6605f, -0.1246f, -0.0182f };
	ASSERT_EQ(s->materials.count, 3u);
	const auto reflectance = [&s](const tpbrt_size_t i) {
		return s->materials.materials[i].as.diffuse.reflectance.as.spectrum.as.rgb;
	};
	expect_rgb(reflectance(0), Rec2020Red, "attribute");
	expect_rgb(reflectance(1), { 1.0f, 0.0f, 0.0f }, "parameter of the material");
	expect_rgb(reflectance(2), { 1.0f, 0.0f, 0.0f }, "the same color space");
	expect_rgb(s->textures.textures[0].as.constant.value.as.spectrum.as.rgb, Rec2020Red, "texture");
	const tpbrt_media_homogeneous_params_t& medium = s->medias.medias[0].as.homogeneous;
	expect_rgb(medium.scattering.as.sigma.a.as.rgb, { 1.0f, 1.0f, 1.0f }, "sigma_a");

	// emission has the color of the white of the color space (D60 of ACES)
	constexpr std::array<tpbrt_float_t, 3> D60 { 1.0469f, 0.9946f, 0.9155f };
	expect_rgb(medium.le.as.rgb, D60, "Le");
	expect_rgb(s->lights.area_lights.lights[0].as.diffuse.l.as.rgb, D60, "L");
	expect_rgb(s->lights.lights_sources.lights[0].as.point.i.as.rgb, { 0.6074f, 0.1090f, 1.0355f }, "I");
}

TEST(pbrt_v4, names_of_color_spaces_ignore_case) {
	const std::pair<const tpbrt_char_t*, tpbrt_color_space_t> names[] = {
		{ "sRGB",		TPBRT_COLOR_SPACE_SRGB		  },
		{ "Rec2020",	TPBRT_COLOR_SPACE_REC_2020	  },
		{ "DCI-P3",		TPBRT_COLOR_SPACE_DCI_P3	  },
		{ "ACES2065-1", TPBRT_COLOR_SPACE_ACES_2065_1 },
	};
		for (const auto& [name, color_space] : names) {
			tpbrt_color_space_t value = TPBRT_COLOR_SPACE_MAX_NUM;
			tpbrt_string_t text;
			ASSERT_EQ(tpbrt_string_from_cstr(name, &text), TPBRT_SUCCESS);
			EXPECT_EQ(tpbrt_color_space_from_string(text, &value), TPBRT_SUCCESS) << name;
			EXPECT_EQ(value, color_space) << name;
			EXPECT_EQ(load_error("ColorSpace \"" + std::string(name) + "\"\nWorldBegin\n"), TPBRT_SUCCESS) << name;
		}
	EXPECT_EQ(load_error("ColorSpace \"s-RGB\"\nWorldBegin\n"), TPBRT_ERROR_INVALID_COLOR_SPACE);
}

#pragma endregion

#pragma region DEFAULTS

TEST(pbrt_v4, default_focal_distance) {
	static constexpr tpbrt_float_t FocalDistance = 1e6f;
	const test_scene perspective("Camera \"perspective\"\nWorldBegin\n");
	ASSERT_TRUE(perspective.ok()) << perspective.error();
	EXPECT_FLOAT_EQ(perspective->camera.as.perspective.focal_distance, FocalDistance);
	const test_scene orthographic("Camera \"orthographic\"\nWorldBegin\n");
	ASSERT_TRUE(orthographic.ok()) << orthographic.error();
	EXPECT_FLOAT_EQ(orthographic->camera.as.orthographic.focal_distance, FocalDistance);
}

TEST(pbrt_v4, pixel_samples) {
	const auto samples = [](const std::string& sampler) {
		const test_scene s("Sampler " + sampler + "\nWorldBegin\n");
		EXPECT_TRUE(s.ok()) << sampler;
			switch (s->sampler.type) {
			case TPBRT_SAMPLER_TYPE_INDEPENDENT:  return s->sampler.as.independent.pixel_samples;
			case TPBRT_SAMPLER_TYPE_PADDED_SOBOL: return s->sampler.as.padded_sobol.pixel_samples;
			case TPBRT_SAMPLER_TYPE_SOBOL:		  return s->sampler.as.sobol.pixel_samples;
			case TPBRT_SAMPLER_TYPE_Z_SOBOL:	  return s->sampler.as.z_sobol.pixel_samples;
			default:							  return 0u;
			}
	};
	EXPECT_EQ(samples("\"independent\""), 4u);
	EXPECT_EQ(samples("\"sobol\""), 16u);
	EXPECT_EQ(samples("\"independent\" \"integer pixelsamples\" 100"), 100u);
	EXPECT_EQ(samples("\"sobol\" \"integer pixelsamples\" 100"), 100u);
	EXPECT_EQ(samples("\"paddedsobol\" \"integer pixelsamples\" 100"), 100u);
	EXPECT_EQ(samples("\"zsobol\" \"integer pixelsamples\" 100"), 64u) << "a power of 2, rounded down";
	EXPECT_EQ(samples("\"zsobol\" \"integer pixelsamples\" 128"), 128u);
}

TEST(pbrt_v4, default_screen_window_follows_the_frame_aspect_ratio) {
	const std::pair<const tpbrt_char_t*, std::vector<tpbrt_float_t>> windows[] = {
		{ "2",	 { -2.0f, 2.0f, -1.0f, 1.0f } },
		{ "0.5", { -1.0f, 1.0f, -2.0f, 2.0f } },
		{ "1",	 { -1.0f, 1.0f, -1.0f, 1.0f } },
	};
		for (const auto& [ratio, window] : windows) {
				for (const std::string camera : { "perspective", "orthographic" }) {
					const test_scene s("Film \"rgb\" \"integer xresolution\" 300 \"integer yresolution\" 100\nCamera \"" +
									   camera + R"(" "float frameaspectratio" )" + ratio + "\nWorldBegin\n");
					ASSERT_TRUE(s.ok()) << s.error();
					const tpbrt_float_t* const values = s->camera.type == TPBRT_CAMERA_TYPE_PERSPECTIVE ?
														  s->camera.as.perspective.screen_window :
														  s->camera.as.orthographic.screen_window;
					EXPECT_EQ(std::vector<tpbrt_float_t>(values, values + 4), window) << camera << " " << ratio;
				}
		}
}

TEST(pbrt_v4, default_seed_is_the_seed_of_the_options) {
	const test_scene s("Sampler \"halton\"\nOption \"seed\" 7\nIntegrator \"sppm\"\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->sampler.seed, 7);
	EXPECT_EQ(s->integrator.as.sppm.seed, 7);

	const test_scene own("Option \"seed\" 7\nSampler \"halton\" \"integer seed\" 0\nIntegrator \"sppm\" \"integer seed\" 3\n"
						 "WorldBegin\n");
	ASSERT_TRUE(own.ok()) << own.error();
	EXPECT_EQ(own->sampler.seed, 0);
	EXPECT_EQ(own->integrator.as.sppm.seed, 3);

	const test_scene last("Option \"seed\" 7\nSampler \"halton\" \"integer seed\" 5\nSampler \"sobol\"\nWorldBegin\n");
	ASSERT_TRUE(last.ok()) << last.error();
	EXPECT_EQ(last->sampler.seed, 7) << "only the last sampler counts";

	const test_scene default_sampler("Option \"seed\" 7\nWorldBegin\n");
	ASSERT_TRUE(default_sampler.ok()) << default_sampler.error();
	EXPECT_EQ(default_sampler->sampler.seed, 7);
}

TEST(pbrt_v4, default_scattering_of_subsurface) {
	const test_scene s("WorldBegin\nMaterial \"subsurface\"\n"
					   "Material \"subsurface\" \"rgb reflectance\" [.5 .5 .5]\n"
					   "Material \"subsurface\" \"rgb reflectance\" [.5 .5 .5] \"float mfp\" 3\n"
					   "Material \"subsurface\" \"rgb reflectance\" [.5 .5 .5] \"rgb sigma_a\" [1 1 1] \"rgb sigma_s\" [2 2 2]\n"
					   "Material \"subsurface\" \"rgb reflectance\" [.5 .5 .5] \"string name\" \"Apple\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const auto material = [&](const tpbrt_size_t i) -> const tpbrt_material_subsurface_params_t& {
		return s->materials.materials[i].as.subsurface;
	};
	EXPECT_FLOAT_EQ(material(0).scattering.as.sigma.a.as.spectrum.as.rgb.r, 0.0011f);
	EXPECT_FLOAT_EQ(material(0).scattering.as.sigma.s.as.spectrum.as.rgb.r, 2.55f);
	EXPECT_TRUE(is_missing(material(0).mfp));

	EXPECT_FLOAT_EQ(material(1).mfp.as.spectrum.as.constant, 1.0f);
	EXPECT_TRUE(is_missing(material(1).scattering.as.sigma.a));
	EXPECT_TRUE(is_missing(material(1).scattering.as.sigma.s));

	EXPECT_FLOAT_EQ(material(2).mfp.as.spectrum.as.constant, 3.0f);
	EXPECT_TRUE(is_missing(material(2).scattering.as.sigma.a));

	EXPECT_TRUE(is_missing(material(3).mfp)) << "sigma_a and sigma_s win over reflectance";
	EXPECT_FLOAT_EQ(material(3).scattering.as.sigma.s.as.spectrum.as.rgb.r, 2.0f);
	EXPECT_TRUE(is_missing(material(4).mfp)) << "a name wins over reflectance";
	EXPECT_EQ(material(4).scattering.type, TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_BUILTIN);
}

// the default sigma_a and sigma_s of pbrt-v4 are always sRGB
TEST(pbrt_v4, default_scattering_of_subsurface_in_another_color_space) {
	const test_scene s("ColorSpace \"aces2065-1\"\nWorldBegin\nMaterial \"subsurface\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_rgb_t sigma_a = s->materials.materials[0].as.subsurface.scattering.as.sigma.a.as.spectrum.as.rgb;
	EXPECT_NEAR(sigma_a.r, 0.004038f, 1e-5f);
	EXPECT_NEAR(sigma_a.g, 0.003469f, 1e-5f);
	EXPECT_NEAR(sigma_a.b, 0.012501f, 1e-5f);
}

TEST(pbrt_v4, default_color_of_hair) {
	static constexpr tpbrt_float_t DefaultEumelanin = 1.3f;
	const test_scene s("WorldBegin\nMaterial \"hair\"\n"
					   "Material \"hair\" \"float pheomelanin\" 0.5\n"
					   "Material \"hair\" \"float eumelanin\" 2\n"
					   "Material \"hair\" \"rgb sigma_a\" [1 1 1]\n"
					   "Material \"hair\" \"rgb color\" [.5 .5 .5]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_t* const materials = s->materials.materials;
	EXPECT_FLOAT_EQ(materials[0].as.hair.eumelanin.as.spectrum.as.constant, DefaultEumelanin);
	EXPECT_TRUE(is_missing(materials[1].as.hair.eumelanin));
	EXPECT_FLOAT_EQ(materials[1].as.hair.pheomelanin.as.spectrum.as.constant, 0.5f);
	EXPECT_FLOAT_EQ(materials[2].as.hair.eumelanin.as.spectrum.as.constant, 2.0f);
	EXPECT_TRUE(is_missing(materials[3].as.hair.eumelanin));
	EXPECT_TRUE(is_missing(materials[4].as.hair.eumelanin));
}

#pragma endregion

#pragma region NAMES

TEST(pbrt_v4, names_missing_in_the_documentation) {
	EXPECT_EQ(load_error("Integrator \"volpath\" \"string lightsampler\" \"exhaustive\"\nWorldBegin\n"), TPBRT_SUCCESS);
		for (const tpbrt_char_t* const param : { R"("string wrap" "octahedralsphere")", R"("string filter" "EWA")" }) {
			EXPECT_EQ(
			  load_error("WorldBegin\nTexture \"t\" \"float\" \"imagemap\" \"string filename\" \"a.png\" " + std::string(param) +
						 "\n"),
			  TPBRT_SUCCESS
			) << param;
		}
}

TEST(pbrt_v4, uniform_grid_le_scale_per_cell) {
	const auto grid = [](const std::string& le_scale) {
		return test_scene("WorldBegin\nMakeNamedMedium \"m\" \"string type\" \"uniformgrid\" \"integer nx\" 2 "
						  "\"float density\" [1 1] " +
						  le_scale + "\n");
	};
	const auto values = [](const test_scene& s) {
		EXPECT_TRUE(s.ok()) << s.error();
		const tpbrt_float_array_t& le_scale = s->medias.medias[0].as.uniform_grid.le_scale;
		return std::vector<tpbrt_float_t>(le_scale.data, le_scale.data + le_scale.count);
	};
	EXPECT_EQ(values(grid("\"float Lescale\" [1 2]")), std::vector<tpbrt_float_t>({ 1.0f, 2.0f }));
	EXPECT_EQ(values(grid("\"float Lescale\" 3")), std::vector<tpbrt_float_t>({ 3.0f })) << "one value for all cells";
	EXPECT_TRUE(values(grid("")).empty()) << "a scale of 1";
	EXPECT_EQ(grid("\"float Lescale\" [1 2 3]").error(), TPBRT_ERROR_INDEX_OUT_OF_RANGE);
}

TEST(pbrt_v4, goniometric_light_without_a_file_is_a_warning) {
	const std::string source = "WorldBegin\nLightSource \"goniometric\" \"float scale\" 2\n"
							   "LightSource \"goniometric\" \"string filename\" \"\"\n"
							   "LightSource \"goniometric\" \"string filename\" \"a.exr\"\n";
	const test_scene s(source);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->lights.lights_sources.lights[0].as.goniometric.file_name.size, 0u);

	std::vector<tpbrt_warning_t> warnings;
	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.warning_user_data	 = &warnings;
	options.warning_callback	 = [](void* const user_data, const tpbrt_warning_t warning) {
		static_cast<std::vector<tpbrt_warning_t>*>(user_data)->push_back(warning);
	};
	ASSERT_TRUE(test_scene(source, &options).ok());
	EXPECT_EQ(warnings, std::vector<tpbrt_warning_t>(2u, TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE));

	// not a field of an older structure
	warnings.clear();
	options.size = static_cast<tpbrt_uint_t>(offsetof(tpbrt_load_options_t, warning_callback));
	ASSERT_TRUE(test_scene(source, &options).ok());
	EXPECT_TRUE(warnings.empty());
}

#pragma endregion
