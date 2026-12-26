// Scenes with errors of the tokens, parameters and values: every one gives its error code (and, for the ones which load,
// the values the scene asked for).
#include <pch.hpp>

#include <test_helpers.hpp>

#include <string>

using namespace tpbrt_test;

namespace {
	/// @brief Scene text and the result of loading it.
	struct scene_case {
		const tpbrt_char_t* text;
		tpbrt_result_t result;
	};

	void expect_results(const scene_case* const begin, const scene_case* const end, const tpbrt_uint_t flags = 0u) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
			for (const scene_case* c = begin; c != end; ++c) {
				const test_scene s(c->text, &options);
				EXPECT_EQ(s.error(), c->result) << c->text;
			}
	}
} // namespace

TEST(scene_errors, tokens_and_parameters) {
	/* clang-format off */
	static constexpr scene_case Cases[] = {
		{ "WorldBegin\nShape \"sphere\" \"float radius\" [ 1 ]\n\"unterminated",              TPBRT_ERROR_INVALID_TOKEN           },
		{ "WorldBegin\nShape \"sphere\" \"\" 1",                                                TPBRT_ERROR_INVALID_PARAM_TYPE      },
		{ "WorldBegin\nShape \"sphere\" \"float \" 1",                                          TPBRT_ERROR_INVALID_PARAM_NAME      },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" ]",                                    TPBRT_ERROR_PARSE_FLOAT             },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" \"x\"",                                TPBRT_ERROR_INVALID_OBJECT_TYPE },
		{ "WorldBegin\nShape \"sphere\" \"string radius\" 1",                                   TPBRT_ERROR_PARAM_TYPE_MISMATCH     },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" 1e",                                   TPBRT_ERROR_PARSE_FLOAT             },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" 1e+",                                  TPBRT_ERROR_PARSE_FLOAT             },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" 1e99999",                              TPBRT_ERROR_PARSE_FLOAT             },
		{ "WorldBegin\nShape sphere",                                                           TPBRT_ERROR_INVALID_STRING          },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" [ WorldBegin ]",                       TPBRT_ERROR_UNEXPECTED_TOKEN        },
		{ "WorldBegin\nshape \"sphere\"",                                                       TPBRT_ERROR_INVALID_DIRECTIVE       },
		{ "Option \"string unknown\" \"x\"\nWorldBegin",                                        TPBRT_ERROR_INVALID_OPTION            },
		{ "WorldBegin\nMaterial \"diffuse\" \"texture displacement\" \"missing\"",              TPBRT_ERROR_NOT_FOUND               },
		// CR LF, tabs and a comment without the end of the line
		{ "WorldBegin\r\n\tShape \"sphere\"\r\n# comment\r\nShape \"disk\"\n# comment at the end", TPBRT_SUCCESS                   },
		{ "Option \"bool disablepixeljitter\" true\nWorldBegin",                                TPBRT_SUCCESS                       },
	};
	/* clang-format on */
	expect_results(std::begin(Cases), std::end(Cases));
}

TEST(scene_errors, end_of_file_inside_a_directive) {
	/* clang-format off */
	static constexpr scene_case Cases[] = {
		{ "WorldBegin\nShape \"sphere\" \"float radius\" [ 1",       TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ "WorldBegin\nShape \"sphere\" \"float radius\" [",         TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ "WorldBegin\nShape \"sphere\" \"float radius\"",           TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ "WorldBegin\nShape",                                       TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ "Translate 1 2",                                           TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ "Transform [ 1 0 0 0 0 1 0 0 0 0 1 0 0 0 0",               TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ R"(Texture "t" "float")",                                  TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ R"(Option "bool disablepixeljitter")",                     TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		{ "Include",                                                 TPBRT_ERROR_UNEXPECTED_END_OF_FILE },
		// the end of the file between directives is the normal end
		{ "WorldBegin\nShape \"sphere\" \"float radius\" [ 1 ]\n",   TPBRT_SUCCESS                      },
		{ "",                                                        TPBRT_SUCCESS                      },
	};
	/* clang-format on */
	expect_results(std::begin(Cases), std::end(Cases));
	// an unknown directive is skipped up to the next one, also at the end of the file
	static constexpr scene_case Skipped[] = {
		{ "WorldBegin\nUnknown \"x\" [ 1", TPBRT_SUCCESS },
	};
	expect_results(std::begin(Skipped), std::end(Skipped), TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES);
}

TEST(scene_errors, attribute_targets) {
	/* clang-format off */
	static constexpr scene_case Cases[] = {
		{ "WorldBegin\nAttribute \"shape\" \"float radius\" 2",              TPBRT_SUCCESS                        },
		{ "WorldBegin\nAttribute \"light\" \"float scale\" 2",               TPBRT_SUCCESS                        },
		{ "WorldBegin\nAttribute \"material\" \"float roughness\" 0.5",      TPBRT_SUCCESS                        },
		{ "WorldBegin\nAttribute \"medium\" \"float scale\" 2",              TPBRT_SUCCESS                        },
		{ "WorldBegin\nAttribute \"texture\" \"float scale\" 2",             TPBRT_SUCCESS                        },
		{ "WorldBegin\nAttribute \"camera\" \"float fov\" 30",               TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET },
		{ "WorldBegin\nAttribute \"Shape\" \"float radius\" 2",              TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET },
		{ "WorldBegin\nAttribute \"\"",                                      TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET },
	};
	/* clang-format on */
	expect_results(std::begin(Cases), std::end(Cases));
}

TEST(scene_errors, values_of_shapes_and_media) {
	/* clang-format off */
	static constexpr scene_case Cases[] = {
		{ "WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 1 1 0 0 1 0 ] \"integer degree\" 4", TPBRT_ERROR_INVALID_PARAM_VALUE },
		{ "WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 1 1 0 0 1 0 ] \"integer degree\" 1", TPBRT_ERROR_INVALID_PARAM_VALUE },
		{ "WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 1 1 0 0 1 0 ] \"string basis\" \"bspline\" "
		  "\"string type\" \"ribbon\" \"normal N\" [ 0 0 1 0 0 1 ]",                                    TPBRT_SUCCESS                   },
		{ "WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ] \"integer indices\" [ 0 1 2 ]",
		                                                                                                TPBRT_ERROR_MISSING_REQUIRED_PARAMETER },
		{ "MakeNamedMedium \"m\" \"string type\" \"rgbgrid\" \"integer nx\" 1 \"integer ny\" 1 \"integer nz\" 2 "
		  "\"rgb sigma_a\" [ 1 1 1 1 1 1 ] \"rgb Le\" [ 1 1 1 ]\nWorldBegin",                           TPBRT_ERROR_INDEX_OUT_OF_RANGE  },
		{ "MakeNamedMedium \"m\" \"string type\" \"rgbgrid\" \"integer nx\" 1 \"integer ny\" 1 \"integer nz\" 2 "
		  "\"rgb sigma_s\" [ 1 1 1 ]\nWorldBegin",                                                      TPBRT_ERROR_INDEX_OUT_OF_RANGE  },
		{ "MakeNamedMedium \"m\" \"string type\" \"uniformgrid\" \"integer nx\" 1 \"integer ny\" 1 \"integer nz\" 2 "
		  "\"float density\" [ 1 1 ] \"float temperature\" [ 1 ]\nWorldBegin",                          TPBRT_ERROR_INDEX_OUT_OF_RANGE  },
	};
	/* clang-format on */
	expect_results(std::begin(Cases), std::end(Cases));
}

TEST(scene_errors, default_spectrum_of_lights_is_the_illuminant_of_the_color_space) {
	struct color_space_case {
		const tpbrt_char_t* name;
		tpbrt_spectrum_builtin_t illuminant;
	};

	static constexpr color_space_case Cases[] = {
		{ "srgb",		TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65  },
		{ "rec2020",	TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65  },
		{ "dci-p3",		TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65  },
		{ "aces2065-1", TPBRT_SPECTRUM_BUILTIN_ILLUM_ACES_D60 },
	};
		for (const color_space_case& c : Cases) {
			const test_scene s(std::string("ColorSpace \"") + c.name +
							   "\"\nWorldBegin\nLightSource \"point\"\nAreaLightSource \"diffuse\"\nShape \"sphere\"\n");
			ASSERT_TRUE(s.ok()) << c.name << ": " << s.error();
			const tpbrt_spectrum_t& point = s->lights.lights_sources.lights[0].as.point.i;
			EXPECT_EQ(point.type, TPBRT_SPECTRUM_TYPE_BUILTIN) << c.name;
			EXPECT_EQ(point.as.builtin, c.illuminant) << c.name;
			const tpbrt_spectrum_t& area = s->lights.area_lights.lights[0].as.diffuse.l;
			EXPECT_EQ(area.type, TPBRT_SPECTRUM_TYPE_BUILTIN) << c.name;
			EXPECT_EQ(area.as.builtin, c.illuminant) << c.name;
		}
}

TEST(scene_errors, handles_out_of_the_lists_are_invalid) {
	const test_scene s("WorldBegin\nTexture \"t\" \"float\" \"constant\"\nMakeNamedMedium \"m\" \"string type\" \"homogeneous\"\n"
					   "Material \"diffuse\"\nAreaLightSource \"diffuse\"\nShape \"sphere\"\n");
	ASSERT_TRUE(s.ok()) << s.error();

	const tpbrt_material_t* material = nullptr;
	EXPECT_EQ(tpbrt_get_material_by_handle(&s->materials,
				tpbrt_material_handle_t { static_cast<tpbrt_material_idx_t>(s->materials.count) }, &material),
	  TPBRT_ERROR_INVALID_HANDLE);
	EXPECT_EQ(material, nullptr);
	EXPECT_EQ(tpbrt_get_material_by_handle(&s->materials, tpbrt_material_handle_t { TPBRT_MATERIAL_IDX_INVALID }, &material),
	  TPBRT_ERROR_INVALID_HANDLE);

	const tpbrt_media_t* media = nullptr;
	EXPECT_EQ(tpbrt_get_media_by_handle(&s->medias, tpbrt_media_handle_t { static_cast<tpbrt_media_idx_t>(s->medias.count) },
				&media),
	  TPBRT_ERROR_INVALID_HANDLE);
	EXPECT_EQ(tpbrt_get_media_by_handle(&s->medias, tpbrt_media_handle_t { TPBRT_MEDIA_IDX_INVALID }, &media),
	  TPBRT_ERROR_INVALID_HANDLE);
	EXPECT_EQ(media, nullptr);

	const tpbrt_texture_t* texture = nullptr;
	tpbrt_texture_handle_t texture_handle {};
	texture_handle.value_type	  = TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX;
	texture_handle.as.texture_idx = static_cast<tpbrt_texture_idx_t>(s->textures.count);
	EXPECT_EQ(tpbrt_get_texture_by_handle(&s->textures, &texture_handle, &texture), TPBRT_ERROR_INVALID_HANDLE);
	texture_handle.as.texture_idx = TPBRT_TEXTURE_IDX_INVALID;
	EXPECT_EQ(tpbrt_get_texture_by_handle(&s->textures, &texture_handle, &texture), TPBRT_ERROR_INVALID_HANDLE);
	EXPECT_EQ(texture, nullptr);

	const tpbrt_area_light_t* area_light = nullptr;
	EXPECT_EQ(tpbrt_get_area_light_by_handle(&s->lights.area_lights,
				tpbrt_area_light_handle_t { static_cast<tpbrt_area_light_idx_t>(s->lights.area_lights.count) }, &area_light),
	  TPBRT_ERROR_INVALID_HANDLE);
	EXPECT_EQ(tpbrt_get_area_light_by_handle(&s->lights.area_lights, tpbrt_area_light_handle_t { TPBRT_AREA_LIGHT_IDX_INVALID },
				&area_light),
	  TPBRT_ERROR_INVALID_HANDLE);
	EXPECT_EQ(area_light, nullptr);
}
