#include <pch.hpp>

#include <tinypbrt/detail/scene.h>
#include <tinypbrt/detail/shape_internal.h>

#include <test_helpers.hpp>

#include <array>
#include <string>

using namespace tpbrt_test;

TEST(scene_shapes, sphere_defaults_and_params) {
	/* clang-format off */
	const test_scene s("WorldBegin\nShape \"sphere\"\nShape \"sphere\" \"float radius\" 3 \"float zmin\" -1 \"float zmax\" 2 \"float "
				  "phimax\" 180\n");
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 2u);
	const tpbrt_shape_sphere_params_t& d = s->shapes.shapes[0].as.sphere;
	EXPECT_FLOAT_EQ(d.radius, 1.0f);
	EXPECT_FLOAT_EQ(d.z_min, -1.0f);
	EXPECT_FLOAT_EQ(d.z_max, 1.0f);
	EXPECT_FLOAT_EQ(d.phi_max, 360.0f);
	const tpbrt_shape_sphere_params_t& p = s->shapes.shapes[1].as.sphere;
	EXPECT_FLOAT_EQ(p.radius, 3.0f);
	EXPECT_FLOAT_EQ(p.z_min, -1.0f);
	EXPECT_FLOAT_EQ(p.z_max, 2.0f);
	EXPECT_FLOAT_EQ(p.phi_max, 180.0f);
}

TEST(scene_shapes, cylinder_and_disk) {
	const test_scene s("WorldBegin\nShape \"cylinder\" \"float radius\" 2\nShape \"disk\" \"float innerradius\" 0.5\n");
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 2u);
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_CYLINDER);
	EXPECT_FLOAT_EQ(s->shapes.shapes[0].as.cylinder.radius, 2.0f);
	EXPECT_EQ(s->shapes.shapes[1].type, TPBRT_SHAPE_TYPE_DISK);
	EXPECT_FLOAT_EQ(s->shapes.shapes[1].as.disk.inner_radius, 0.5f);
	EXPECT_FLOAT_EQ(s->shapes.shapes[1].as.disk.radius, 1.0f);
}

TEST(scene_shapes, trianglemesh) {
	/* clang-format off */
	const test_scene s("WorldBegin\n"
		"Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0  1 1 0 ] \"integer indices\" [ 0 1 2  2 1 3 ] \"point2 uv\" [ 0 0 1 0 0 1 1 1 ] \"normal N\" [ 0 0 1 0 0 1 0 0 1 0 0 1 ]\n");
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 4u);
	EXPECT_EQ(m.indices.count, 6u);
	EXPECT_EQ(m.uv.count, 4u);
	EXPECT_EQ(m.n.count, 4u);
	EXPECT_EQ(m.indices.data[5], 3u);
}

TEST(scene_shapes, single_triangle_gets_default_indices) {
	const test_scene s("WorldBegin\nShape \"trianglemesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	ASSERT_EQ(m.indices.count, 3u);
	EXPECT_EQ(m.indices.data[0], 0u);
	EXPECT_EQ(m.indices.data[1], 1u);
	EXPECT_EQ(m.indices.data[2], 2u);
}

TEST(scene_shapes, trianglemesh_errors) {
	EXPECT_EQ(test_scene("WorldBegin\nShape \"trianglemesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ]\n").error(),
	  TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);
	EXPECT_EQ(
	  test_scene("WorldBegin\nShape \"trianglemesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ] \"integer indices\" [ 0 1 2 0 ]\n")
		.error(),
	  TPBRT_ERROR_MISSING_REQUIRED_PARAMETER
	);
	EXPECT_EQ(
	  test_scene("WorldBegin\nShape \"trianglemesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ] \"integer indices\" [ 0 1 5 ]\n").error(),
	  TPBRT_ERROR_INDEX_OUT_OF_RANGE
	);
	EXPECT_NE(test_scene("WorldBegin\nShape \"trianglemesh\" \"integer indices\" [ 0 1 2 ]\n").error(), TPBRT_SUCCESS);
}

TEST(scene_shapes, bilinearmesh) {
	/* clang-format off */
	const test_scene s(
	  "WorldBegin\n"
	  	"Shape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 2 0 0 0 1 0 1 1 0 2 1 0 ] \"integer indices\" [ 0 1 3 4  1 2 4 5 ]\n"
	);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_bilinear_mesh_params_t& m = s->shapes.shapes[0].as.bilinear_mesh;
	EXPECT_EQ(m.p.count, 6u);
	EXPECT_EQ(m.indices.count, 8u);
}

TEST(scene_shapes, bilinearmesh_errors) {
	EXPECT_EQ(test_scene("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 0 0 1 ]\n").error(),
	  TPBRT_ERROR_MISSING_REQUIRED_PARAMETER);
	EXPECT_EQ(
	  test_scene("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ] \"integer indices\" [ 0 1 2 7 ]\n")
		.error(),
	  TPBRT_ERROR_INDEX_OUT_OF_RANGE
	);
}

TEST(scene_shapes, curve_defaults) {
	const test_scene s("WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 2 0 0 3 0 0 ]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_curve_params_t& c = s->shapes.shapes[0].as.curve;
	EXPECT_EQ(c.basis, TPBRT_SHAPE_CURVE_BASIS_BEZIER);
	EXPECT_EQ(c.type, TPBRT_SHAPE_CURVE_TYPE_FLAT);
	ASSERT_EQ(c.p.count, 4u);
	EXPECT_FLOAT_EQ(c.p.data[3].x, 3.0f);
	EXPECT_EQ(c.n.count, 0u);
}

TEST(scene_shapes, curve_control_points_follow_pbrt) {
	struct curve_case {
		const tpbrt_char_t* params;
		tpbrt_result_t error;
		tpbrt_size_t segments;
	};

	/* clang-format off */
	const curve_case cases[] = {
		{ "\"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0  5 0 0  6 0 0 ]", TPBRT_SUCCESS, 2u },
		{ "\"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0 ]", TPBRT_ERROR_INVALID_PARAM_VALUE, 0u },
		{ "\"point3 P\" [ 0 0 0  1 0 0  2 0 0 ]", TPBRT_ERROR_INVALID_PARAM_VALUE, 0u },
		{ "\"integer degree\" 2 \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0 ]", TPBRT_SUCCESS, 2u },
		{ "\"integer degree\" 2 \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]", TPBRT_ERROR_INVALID_PARAM_VALUE, 0u },
		{ "\"string basis\" \"bspline\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0 ]", TPBRT_SUCCESS, 2u },
		{ "\"string basis\" \"bspline\" \"integer degree\" 2 \"point3 P\" [ 0 0 0  1 0 0  2 0 0 ]", TPBRT_SUCCESS, 1u },
		{ "\"string basis\" \"bspline\" \"integer degree\" 2 \"point3 P\" [ 0 0 0  1 0 0 ]", TPBRT_ERROR_INVALID_PARAM_VALUE, 0u },
		{ "\"float width\" 1", TPBRT_ERROR_MISSING_REQUIRED_PARAMETER, 0u },
		{ "\"string type\" \"ribbon\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0  5 0 0  6 0 0 ]"
		  " \"normal N\" [ 0 0 1  0 1 0  0 0 1 ]", TPBRT_SUCCESS, 2u },
		{ "\"string type\" \"ribbon\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0  5 0 0  6 0 0 ]"
		  " \"normal N\" [ 0 0 1  0 0 1 ]", TPBRT_ERROR_INVALID_PARAM_VALUE, 0u },
		{ "\"string type\" \"ribbon\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]", TPBRT_ERROR_MISSING_REQUIRED_PARAMETER, 0u },
	};
	/* clang-format on */
		for (const curve_case& c : cases) {
			const test_scene s(std::string("WorldBegin\nShape \"curve\" ") + c.params + "\n");
			ASSERT_EQ(s.error(), c.error) << c.params;
				if (s.ok()) {
					EXPECT_EQ(tpbrt_shape_curve_segments_count(&s->shapes.shapes[0].as.curve), c.segments) << c.params;
				}
		}

	// normals of other types are ignored like in pbrt-v4
	const test_scene flat("WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ] \"normal N\" [ 0 0 1 ]\n");
	ASSERT_TRUE(flat.ok()) << flat.error();
	EXPECT_EQ(flat->shapes.shapes[0].as.curve.n.count, 0u);
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
TEST(scene_shapes, curve_bezier_segments) {
	/* clang-format off */
	const test_scene s("WorldBegin\n"
				  "Shape \"curve\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 1 0  5 1 0  6 1 0 ]\n"
				  "Shape \"curve\" \"integer degree\" 2 \"point3 P\" [ 0 0 0  3 0 0  3 3 0 ]\n"
				  "Shape \"curve\" \"string basis\" \"bspline\" \"point3 P\" [ 0 0 0  6 0 0  6 6 0  12 6 0  12 12 0 ]\n");
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const auto segment = [&s](const tpbrt_size_t shape, const tpbrt_size_t index) {
		std::array<tpbrt_point3_t, 4> p {};
		EXPECT_EQ(tpbrt_shape_curve_get_bezier_segment(&s->shapes.shapes[shape].as.curve, index, p.data()), TPBRT_SUCCESS);
		return p;
	};
	// Bezier segments share the end point
	EXPECT_FLOAT_EQ(segment(0, 0)[3].x, 3.0f);
	EXPECT_FLOAT_EQ(segment(0, 1)[0].x, 3.0f);
	EXPECT_FLOAT_EQ(segment(0, 1)[3].x, 6.0f);
	std::array<tpbrt_point3_t, 4> unused {};
	EXPECT_EQ(tpbrt_shape_curve_get_bezier_segment(&s->shapes.shapes[0].as.curve, 2u, unused.data()),
	  TPBRT_ERROR_INDEX_OUT_OF_RANGE);
	EXPECT_EQ(tpbrt_shape_curve_get_bezier_segment(nullptr, 0u, unused.data()), TPBRT_ERROR_INVALID_POINTER);
	EXPECT_EQ(tpbrt_shape_curve_segments_count(nullptr), 0u);

	// quadratic Bezier elevated: p0, p0 + 2/3 (p1 - p0), p2 + 2/3 (p1 - p2), p2
	const std::array<tpbrt_point3_t, 4> q = segment(1, 0);
	EXPECT_FLOAT_EQ(q[1].x, 2.0f);
	EXPECT_FLOAT_EQ(q[2].x, 3.0f);
	EXPECT_FLOAT_EQ(q[2].y, 1.0f);

	// cubic b-spline: segment k goes from (p[k] + 4 p[k + 1] + p[k + 2]) / 6 to (p[k + 1] + 4 p[k + 2] + p[k + 3]) / 6
	const std::array<tpbrt_point3_t, 4> b0 = segment(2, 0);
	const std::array<tpbrt_point3_t, 4> b1 = segment(2, 1);
	EXPECT_FLOAT_EQ(b0[0].x, 5.0f);
	EXPECT_FLOAT_EQ(b0[0].y, 1.0f);
	EXPECT_FLOAT_EQ(b0[3].x, 7.0f);
	EXPECT_FLOAT_EQ(b0[3].y, 5.0f);
	EXPECT_FLOAT_EQ(b1[0].x, b0[3].x);
	EXPECT_FLOAT_EQ(b1[0].y, b0[3].y);
}

TEST(scene_shapes, curve_explicit_basis_and_type) {
	/* clang-format off */
	const test_scene s("WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 2 0 0 3 0 0 ] \"string basis\" \"bspline\" \"string "
				  "type\" \"cylinder\"\n");
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].as.curve.basis, TPBRT_SHAPE_CURVE_BASIS_BSPLINE);
	EXPECT_EQ(s->shapes.shapes[0].as.curve.type, TPBRT_SHAPE_CURVE_TYPE_CYLINDER);
	EXPECT_EQ(test_scene("WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 2 0 0 3 0 0 ] \"string basis\" \"x\"\n").error(),
	  TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS);
}

TEST(scene_shapes, plymesh_requires_filename) {
	EXPECT_EQ(test_scene("WorldBegin\nShape \"plymesh\"\n").error(), TPBRT_ERROR_NOT_FOUND);

	const test_scene s("WorldBegin\nShape \"plymesh\" \"string filename\" \"mesh.ply\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(to_std(s->shapes.shapes[0].as.ply_mesh.file_name), "mesh.ply");
}

TEST(scene_shapes, alpha_is_float_texture) {
	const test_scene s("WorldBegin\nShape \"sphere\" \"float alpha\" 0.25\nShape \"disk\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_texture_handle_t& a = s->shapes.shapes[0].alpha;
	ASSERT_EQ(a.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
	EXPECT_FLOAT_EQ(a.as.spectrum.as.constant, 0.25f);
	EXPECT_FLOAT_EQ(s->shapes.shapes[1].alpha.as.spectrum.as.constant, 1.0f);

	EXPECT_NE(test_scene("WorldBegin\nShape \"sphere\" \"spectrum alpha\" [ 400 1 700 1 ]\n").error(), TPBRT_SUCCESS);
}

TEST(scene_shapes, area_light_attached) {
	/* clang-format off */
	const test_scene s(
	  "WorldBegin\nAttributeBegin\nAreaLightSource \"diffuse\" \"blackbody L\" 6500\nShape \"sphere\"\nAttributeEnd\nShape \"disk\"\n"
	);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->lights.area_lights.count, 1u);
	EXPECT_EQ(s->shapes.shapes[0].area_light.area_light_idx, s->lights.area_lights.lights[0].idx);
	EXPECT_EQ(s->shapes.shapes[1].area_light.area_light_idx, TPBRT_AREA_LIGHT_IDX_INVALID);
}

TEST(scene_shapes, invalid_type) {
	EXPECT_EQ(test_scene("WorldBegin\nShape \"torus\"\n").error(), TPBRT_ERROR_INVALID_SHAPE_TYPE);
}
