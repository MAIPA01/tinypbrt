#include <pch.hpp>

#include <tinypbrt/detail/options_internal.h>
#include <tinypbrt/detail/scene.h>

#include <test_helpers.hpp>

using namespace tpbrt_test;

TEST(scene_options, sampler_pixelsamples_rounded_for_sobol) {
	const test_scene s("Sampler \"zsobol\" \"integer pixelsamples\" 100\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->sampler.as.z_sobol.pixel_samples, 128u);
}

TEST(scene_options, sampler_types) {
	EXPECT_EQ(test_scene("Sampler \"independent\"\nWorldBegin\n")->sampler.type, TPBRT_SAMPLER_TYPE_INDEPENDENT);
	EXPECT_EQ(test_scene("Sampler \"stratified\"\nWorldBegin\n")->sampler.type, TPBRT_SAMPLER_TYPE_STRATIFIED);
	EXPECT_EQ(test_scene("Sampler \"sobol\"\nWorldBegin\n")->sampler.type, TPBRT_SAMPLER_TYPE_SOBOL);
	EXPECT_EQ(test_scene("Sampler \"paddedsobol\"\nWorldBegin\n")->sampler.type, TPBRT_SAMPLER_TYPE_PADDED_SOBOL);
	EXPECT_EQ(test_scene("Sampler \"lowdiscrepancy\"\nWorldBegin\n").error(), TPBRT_ERROR_INVALID_SAMPLER_TYPE);
}

TEST(scene_options, integrators) {
	{
		const test_scene s("Integrator \"volpath\" \"string lightsampler\" \"power\" \"integer maxdepth\" 7\nWorldBegin\n");
		ASSERT_TRUE(s.ok()) << s.error();
		EXPECT_EQ(s->integrator.as.vol_path.light_sampler, TPBRT_INTEGRATOR_LIGHT_SAMPLER_POWER);
		EXPECT_EQ(s->integrator.as.vol_path.max_depth, 7u);
	}
	{
		const test_scene s("Integrator \"mlt\"\nWorldBegin\n");
		ASSERT_TRUE(s.ok()) << s.error();
		EXPECT_EQ(s->integrator.type, TPBRT_INTEGRATOR_TYPE_MLT);
		EXPECT_FLOAT_EQ(s->integrator.as.mlt.large_step_probability, 0.3f);
	}
	EXPECT_EQ(test_scene("Integrator \"whitted\"\nWorldBegin\n").error(), TPBRT_ERROR_INVALID_INTEGRATOR_TYPE);
	EXPECT_EQ(test_scene("Integrator \"path\" \"string lightsampler\" \"random\"\nWorldBegin\n").error(),
	  TPBRT_ERROR_INVALID_INTEGRATOR_LIGHT_SAMPLER);
}

TEST(scene_options, negative_value_for_unsigned_param) {
	EXPECT_EQ(test_scene("Integrator \"path\" \"integer maxdepth\" -1\nWorldBegin\n").error(), TPBRT_ERROR_PARSE_UINT);
}

TEST(scene_options, film) {
	const test_scene s(
	  "Film \"gbuffer\" \"integer xresolution\" 64 \"integer yresolution\" 32 \"string filename\" \"g.exr\"\nWorldBegin\n"
	);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->film.type, TPBRT_FILM_TYPE_GBUFFER);
	EXPECT_EQ(s->film.x_resolution, 64u);
	EXPECT_EQ(to_std(s->film.file_name), "g.exr");
	EXPECT_EQ(test_scene("Film \"image\"\nWorldBegin\n").error(), TPBRT_ERROR_INVALID_FILM_TYPE);
}

TEST(scene_options, accelerator) {
	const test_scene s("Accelerator \"kdtree\" \"integer maxprims\" 3\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->accelerator.type, TPBRT_ACCELERATOR_TYPE_KD_TREE);
	EXPECT_EQ(s->accelerator.as.kd_tree.max_prims, 3u);
	EXPECT_EQ(test_scene("Accelerator \"grid\"\nWorldBegin\n").error(), TPBRT_ERROR_INVALID_ACCELERATOR_TYPE);
}

TEST(scene_options, pixel_filter) {
	EXPECT_TRUE(test_scene("PixelFilter \"gaussian\" \"float sigma\" 0.5\nWorldBegin\n").ok());
	EXPECT_EQ(test_scene("PixelFilter \"lanczos\"\nWorldBegin\n").error(), TPBRT_ERROR_INVALID_FILTER_TYPE);
}

TEST(scene_options, option_directive) {
	EXPECT_TRUE(test_scene("Option \"bool disablepixeljitter\" true\nWorldBegin\n").ok());
	EXPECT_NE(test_scene("Option \"bool nosuchoption\" true\nWorldBegin\n").error(), TPBRT_SUCCESS);
}

TEST(scene_options, every_option) {
	const test_scene s("Option \"bool disabletexturefiltering\" true\n"
					   "Option \"bool disablewavelengthjitter\" true\n"
					   "Option \"float displacementedgescale\" 2\n"
					   "Option \"string msereferenceout\" \"mse.txt\"\n"
					   "Option \"string rendercoordsys\" \"world\"\n"
					   "Option \"integer seed\" 7\n"
					   "Option \"bool forcediffuse\" true\n"
					   "Option \"bool pixelstats\" true\n"
					   "Option \"bool wavefront\" true\n"
					   "WorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_TRUE(s->options.disable_texture_filtering);
	EXPECT_TRUE(s->options.disable_wave_length_jitter);
	EXPECT_FLOAT_EQ(s->options.displacement_edge_scale, 2.0f);
	EXPECT_EQ(to_std(s->options.mse_reference_out), "mse.txt");
	EXPECT_EQ(s->options.render_coord_sys, TPBRT_COORD_SYSTEM_TYPE_WORLD);
	EXPECT_EQ(s->options.seed, 7);
	EXPECT_TRUE(s->options.force_diffuse);
	EXPECT_TRUE(s->options.pixel_stats);
	EXPECT_TRUE(s->options.wavefront);

	EXPECT_EQ(test_scene("Option \"string rendercoordsys\" \"screen\"\nWorldBegin\n").error(),
	  TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE);
	EXPECT_EQ(test_scene("Option \"integer seed\" 1.5\nWorldBegin\n").error(), TPBRT_ERROR_PARSE_INT);
}

TEST(scene_options, film_parameters) {
	const test_scene s("Film \"rgb\" \"float cropwindow\" [ 0 .5 0 .5 ] \"integer pixelbounds\" [ 0 8 0 4 ]"
					   " \"string sensor\" \"nikon_d850\" \"float iso\" 200 \"float whitebalance\" 5000\nWorldBegin\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(s->film.crop_window[1], 0.5f);
	EXPECT_EQ(s->film.pixel_bounds[1], 8u);
	EXPECT_EQ(s->film.sensor, TPBRT_FILM_SENSOR_NIKON_D850);

	const test_scene gbuffer("Film \"gbuffer\" \"string coordinatesystem\" \"world\"\nWorldBegin\n");
	ASSERT_TRUE(gbuffer.ok()) << gbuffer.error();
	EXPECT_EQ(gbuffer->film.as.gbuffer.coordinate_system, TPBRT_COORD_SYSTEM_TYPE_WORLD);

	const std::pair<const tpbrt_char_t*, tpbrt_result_t> errors[] = {
		{ R"("string coordinatesystem" "screen")", TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE  },
		{ "\"integer xresolution\" -1",			   TPBRT_ERROR_PARSE_UINT				  },
		{ "\"integer yresolution\" -1",			   TPBRT_ERROR_PARSE_UINT				  },
		{ "\"float cropwindow\" [ 0 1 ]",		   TPBRT_ERROR_MISSING_REQUIRED_PARAMETER },
		{ "\"integer pixelbounds\" [ 0 1 ]",	   TPBRT_ERROR_MISSING_REQUIRED_PARAMETER },
		{ "\"float diagonal\" x",				   TPBRT_ERROR_PARSE_FLOAT				  },
		{ R"("string filename" [ "a" "b" ])",	   TPBRT_ERROR_TOO_MANY_VALUES			  },
		{ "\"bool savefp16\" maybe",			   TPBRT_ERROR_PARSE_BOOL				  },
		{ "\"float iso\" x",					   TPBRT_ERROR_PARSE_FLOAT				  },
		{ "\"float whitebalance\" x",			   TPBRT_ERROR_PARSE_FLOAT				  },
		{ R"("string sensor" "phone")",			   TPBRT_ERROR_INVALID_FILM_SENSOR		  },
		{ "\"float maxcomponentvalue\" x",		   TPBRT_ERROR_PARSE_FLOAT				  },
	};
		for (const auto& [params, error] : errors) {
			EXPECT_EQ(test_scene(std::string("Film \"gbuffer\" ") + params + "\nWorldBegin\n").error(), error) << params;
		}
}
