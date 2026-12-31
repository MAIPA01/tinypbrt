// NOLINTBEGIN(readability-function-cognitive-complexity, readability-magic-numbers)
#include <pch.hpp>

#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/scene.h>

#include <test_helpers.hpp>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

using namespace tpbrt_test;

namespace {
	tpbrt_load_options_t options_with(const tpbrt_uint_t flags) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		return options;
	}

	struct vec3 {
		tpbrt_double_t x, y, z;
	};

	vec3 to_vec(const tpbrt_vec3_t& v) { return { v.x, v.y, v.z }; }

	vec3 sub(const vec3& a, const vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }

	vec3 cross(const vec3& a, const vec3& b) {
		return { (a.y * b.z) - (a.z * b.y), (a.z * b.x) - (a.x * b.z), (a.x * b.y) - (a.y * b.x) };
	}

	tpbrt_double_t dot(const vec3& a, const vec3& b) { return (a.x * b.x) + (a.y * b.y) + (a.z * b.z); }

	tpbrt_double_t length(const vec3& a) { return std::sqrt(dot(a, a)); }

	/// Geometric normal of triangle t as pbrt-v4 computes it (cross(p0 - p2, p1 - p2) == cross(p1 - p0, p2 - p0)).
	vec3 face_normal(const tpbrt_shape_triangle_mesh_params_t& m, const tpbrt_size_t t) {
		const vec3 p0 = to_vec(m.p.data[m.indices.data[t * 3]]);
		const vec3 p1 = to_vec(m.p.data[m.indices.data[(t * 3) + 1]]);
		const vec3 p2 = to_vec(m.p.data[m.indices.data[(t * 3) + 2]]);
		return cross(sub(p1, p0), sub(p2, p0));
	}

	vec3 face_center(const tpbrt_shape_triangle_mesh_params_t& m, const tpbrt_size_t t) {
		vec3 c { 0, 0, 0 };
			for (tpbrt_size_t k = 0; k < 3; ++k) {
				const vec3 p = to_vec(m.p.data[m.indices.data[(t * 3) + k]]);
				c			 = { c.x + (p.x / 3), c.y + (p.y / 3), c.z + (p.z / 3) };
			}
		return c;
	}

	/// Every triangle has nonzero area and its geometric normal agrees with the shading normals of its vertices.
	void expect_consistent_mesh(const tpbrt_shape_triangle_mesh_params_t& m, const bool unit_normals = true) {
		ASSERT_EQ(m.indices.count % 3, 0u);
			for (tpbrt_size_t i = 0; i < m.indices.count; ++i) { ASSERT_LT(m.indices.data[i], m.p.count); }
			for (tpbrt_size_t t = 0; t < m.indices.count / 3; ++t) {
				const vec3 n = face_normal(m, t);
				EXPECT_GT(length(n), 0.0) << "degenerate triangle " << t;
					for (tpbrt_size_t k = 0; k < 3 && m.n.count > 0; ++k) {
						EXPECT_GT(dot(n, to_vec(m.n.data[m.indices.data[(t * 3) + k]])), 0.0) << "triangle " << t;
					}
			}
			for (tpbrt_size_t v = 0; v < m.n.count && unit_normals; ++v) { EXPECT_NEAR(length(to_vec(m.n.data[v])), 1.0, 1e-5); }
	}
} // namespace

// region VALIDATION
TEST(load_options, null_options_are_the_defaults) {
	const test_scene s("WorldBegin\nShape \"sphere\"\n", static_cast<const tpbrt_load_options_t*>(nullptr));
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
}

TEST(load_options, default_options_change_nothing) {
	const tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	const test_scene s("WorldBegin\nShape \"sphere\"\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ]\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
	EXPECT_EQ(s->shapes.shapes[1].type, TPBRT_SHAPE_TYPE_BILINEAR_MESH);
}

TEST(load_options, zeroed_options_without_size_are_rejected) {
	tpbrt_load_options_t options;
	std::memset(&options, 0, sizeof(options));
	const test_scene s("WorldBegin\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

TEST(load_options, unknown_flags_are_rejected) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_ALL + 1u);
	const test_scene s("WorldBegin\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

TEST(load_options, too_few_segments_are_rejected) {
	const std::vector<std::pair<tpbrt_uint_t tpbrt_load_options_t::*, tpbrt_uint_t>> invalid = {
		{ &tpbrt_load_options_t::cylinder_u_segments, 2u },
		{ &tpbrt_load_options_t::disk_u_segments,	  2u },
		{ &tpbrt_load_options_t::sphere_u_segments,	  2u },
		{ &tpbrt_load_options_t::sphere_v_segments,	  1u },
	};
		for (const auto& [field, value] : invalid) {
			tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
			options.*field				 = value;
			const test_scene s("WorldBegin\n", &options);
			EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS) << value;
		}

	tpbrt_load_options_t minimal = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH);
	minimal.cylinder_u_segments	 = 3u;
	minimal.cylinder_v_segments	 = 1u;
	const test_scene s("WorldBegin\nShape \"cylinder\"\n", &minimal);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].as.triangle_mesh.indices.count, 3u * 6u);
}

TEST(load_options, fields_outside_of_size_are_not_read) {
	// a caller compiled with an older (smaller) structure: everything after size is garbage for the library
	tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	options.size				 = static_cast<tpbrt_uint_t>(offsetof(tpbrt_load_options_t, cylinder_u_segments));
	options.sphere_u_segments	 = 1u; // invalid, but not part of the caller's structure
	const test_scene s("WorldBegin\nShape \"sphere\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].as.triangle_mesh.p.count, 33u * 17u) << "default 32 x 16 segments";
}

// endregion

// region QUADRICS
TEST(load_options, sphere_to_triangle_mesh) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	const test_scene scene("WorldBegin\nMaterial \"conductor\"\nShape \"sphere\" \"float radius\" 2\n", &options);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_shape_t& shape = scene->shapes.shapes[0];
	ASSERT_EQ(shape.type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
	const tpbrt_material_t* material = nullptr;
	ASSERT_EQ(tpbrt_get_material_by_handle(&scene->materials, shape.material, &material), TPBRT_SUCCESS);
	EXPECT_EQ(material->type, TPBRT_MATERIAL_TYPE_CONDUCTOR) << "shape values are kept";

	const tpbrt_shape_triangle_mesh_params_t& m = shape.as.triangle_mesh;
	EXPECT_EQ(m.p.count, 33u * 17u);
	EXPECT_EQ(m.uv.count, m.p.count);
	EXPECT_EQ(m.n.count, m.p.count);
	EXPECT_EQ(m.indices.count, 3u * ((2u * 32u * 16u) - (2u * 32u))) << "no triangles at the poles";
	expect_consistent_mesh(m);
		for (tpbrt_size_t v = 0; v < m.p.count; ++v) {
			const vec3 p = to_vec(m.p.data[v]);
			EXPECT_NEAR(length(p), 2.0, 1e-5);
			const vec3 n = to_vec(m.n.data[v]);
			EXPECT_NEAR(n.x, p.x / 2, 1e-5);
			EXPECT_NEAR(n.z, p.z / 2, 1e-5);
			EXPECT_GE(m.uv.data[v].x, 0.0f);
			EXPECT_LE(m.uv.data[v].x, 1.0f);
			EXPECT_GE(m.uv.data[v].y, 0.0f);
			EXPECT_LE(m.uv.data[v].y, 1.0f);
		}
		for (tpbrt_size_t t = 0; t < m.indices.count / 3; ++t) {
			EXPECT_GT(dot(face_normal(m, t), face_center(m, t)), 0.0) << "outward like the sphere in pbrt-v4";
		}
	// v = 0 is zmin (south pole), v = 1 is zmax, like pbrt-v4
	EXPECT_NEAR(m.p.data[0].z, -2.0f, 1e-5f);
	EXPECT_NEAR(m.p.data[m.p.count - 1].z, 2.0f, 1e-5f);
}

TEST(load_options, partial_sphere_respects_zmin_zmax_phimax) {
	tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	options.sphere_u_segments	 = 8u;
	options.sphere_v_segments	 = 4u;
	const test_scene s("WorldBegin\nShape \"sphere\" \"float zmin\" -0.5 \"float zmax\" 0.75 \"float phimax\" 90\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 9u * 5u);
	EXPECT_EQ(m.indices.count, 3u * 2u * 8u * 4u) << "no pole, no skipped triangles";
	expect_consistent_mesh(m);
		for (tpbrt_size_t v = 0; v < m.p.count; ++v) {
			EXPECT_GE(m.p.data[v].z, -0.5f - 1e-5f);
			EXPECT_LE(m.p.data[v].z, 0.75f + 1e-5f);
			EXPECT_GE(m.p.data[v].x, -1e-5f) << "phi in [0, 90]";
			EXPECT_GE(m.p.data[v].y, -1e-5f) << "phi in [0, 90]";
		}
}

TEST(load_options, cylinder_to_triangle_mesh) {
	tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH);
	options.cylinder_v_segments	 = 2u;
	const test_scene s("WorldBegin\nShape \"cylinder\" \"float radius\" 2 \"float zmin\" 3 \"float zmax\" -1\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 33u * 3u);
	EXPECT_EQ(m.indices.count, 3u * 2u * 32u * 2u);
	expect_consistent_mesh(m);
	EXPECT_NEAR(m.p.data[0].z, -1.0f, 1e-6f) << "zmin and zmax sorted like pbrt-v4";
	EXPECT_NEAR(m.p.data[m.p.count - 1].z, 3.0f, 1e-6f);
		for (tpbrt_size_t v = 0; v < m.p.count; ++v) { EXPECT_NEAR(std::hypot(m.p.data[v].x, m.p.data[v].y), 2.0, 1e-5); }
		for (tpbrt_size_t t = 0; t < m.indices.count / 3; ++t) {
			const vec3 c = face_center(m, t);
			EXPECT_GT(dot(face_normal(m, t), { c.x, c.y, 0 }), 0.0) << "outward";
		}
}

TEST(load_options, disk_to_triangle_mesh) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH);
	const test_scene s("WorldBegin\nShape \"disk\" \"float height\" 0.5\nShape \"disk\" \"float innerradius\" 0.25\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();

	const tpbrt_shape_triangle_mesh_params_t& full = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(full.p.count, 33u * 2u);
	EXPECT_EQ(full.indices.count, 3u * 32u) << "one triangle per segment at the center";
	expect_consistent_mesh(full);
		for (tpbrt_size_t v = 0; v < full.p.count; ++v) {
			EXPECT_FLOAT_EQ(full.p.data[v].z, 0.5f);
			EXPECT_FLOAT_EQ(full.n.data[v].z, 1.0f);
		}

	const tpbrt_shape_triangle_mesh_params_t& annulus = s->shapes.shapes[1].as.triangle_mesh;
	EXPECT_EQ(annulus.indices.count, 3u * 2u * 32u);
	expect_consistent_mesh(annulus);
		for (tpbrt_size_t v = 0; v < annulus.p.count; ++v) {
			const tpbrt_double_t r = std::hypot(annulus.p.data[v].x, annulus.p.data[v].y);
			EXPECT_GE(r, 0.25 - 1e-6);
			EXPECT_LE(r, 1.0 + 1e-6);
		}
	EXPECT_NEAR(annulus.p.data[0].x, 1.0f, 1e-6f) << "v = 0 is the outer radius";
}

TEST(load_options, zero_size_disk_still_loads) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH);
	const test_scene s("WorldBegin\nShape \"disk\" \"float radius\" 0\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
}

TEST(load_options, only_flagged_shapes_are_converted) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH);
	const test_scene s("WorldBegin\nShape \"sphere\"\nShape \"disk\"\nShape \"cylinder\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
	EXPECT_EQ(s->shapes.shapes[1].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
	EXPECT_EQ(s->shapes.shapes[2].type, TPBRT_SHAPE_TYPE_CYLINDER);
}

TEST(load_options, shapes_of_objects_are_converted) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	const test_scene s("WorldBegin\nObjectBegin \"ball\"\nShape \"sphere\"\nObjectEnd\nObjectInstance \"ball\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->objects.count, 1u);
	ASSERT_EQ(s->objects.objects[0].children.count, 1u);
	EXPECT_EQ(s->objects.objects[0].children.shapes[0].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
}

// endregion

// region BILINEAR_MESH
TEST(load_options, bilinear_patch_without_uv_gets_patch_uvs) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH);
	const test_scene s("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0  2 0 0  0 1 0  2 1 1 ]\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	ASSERT_EQ(m.p.count, 4u);
	ASSERT_EQ(m.indices.count, 6u);
	EXPECT_EQ(m.n.count, 0u);
	ASSERT_EQ(m.uv.count, 4u);
	EXPECT_FLOAT_EQ(m.uv.data[1].x, 1.0f);
	EXPECT_FLOAT_EQ(m.uv.data[2].y, 1.0f);
	EXPECT_FLOAT_EQ(m.uv.data[3].x, 1.0f);
	EXPECT_FLOAT_EQ(m.uv.data[3].y, 1.0f);
	// geometric normal of the patch is cross(p10 - p00, p01 - p00) = +z (on average)
		for (tpbrt_size_t t = 0; t < 2; ++t) { EXPECT_GT(face_normal(m, t).z, 0.0); }
}

TEST(load_options, bilinear_mesh_with_uv_shares_vertices) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH);
	/* clang-format off */
	const test_scene s("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  0 1 0  1 1 0  2 1 0 ]"
				  " \"integer indices\" [ 0 1 3 4  1 2 4 5 ] \"point2 uv\" [ 0 0  0.5 0  1 0  0 1  0.5 1  1 1 ]"
				  " \"normal N\" [ 0 0 1 0 0 1 0 0 1 0 0 1 0 0 1 0 0 1 ]\n", &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 6u);
	EXPECT_EQ(m.indices.count, 12u);
	EXPECT_EQ(m.uv.count, 6u);
	EXPECT_FLOAT_EQ(m.uv.data[1].x, 0.5f);
	EXPECT_EQ(m.n.count, 6u);
	expect_consistent_mesh(m);
}

// endregion

// region LOOP_SUBDIVISION
namespace {
	/* clang-format off */
	const tpbrt_char_t* const Tetrahedron = "Shape \"loopsubdiv\" \"point3 P\" [ 1 1 1  1 -1 -1  -1 1 -1  -1 -1 1 ]"
									" \"integer indices\" [ 0 1 2  0 3 1  0 2 3  1 3 2 ]";
	/* clang-format on */
} // namespace

TEST(load_options, loop_subdivision_level_0_moves_to_the_limit_surface) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const test_scene s(std::string("WorldBegin\n") + Tetrahedron + " \"integer levels\" 0\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	ASSERT_EQ(m.p.count, 4u);
	EXPECT_EQ(m.indices.count, 12u);
	// valence 3: gamma = 1/5, limit = (1 - 3/5) p + 1/5 (sum of the others) = p / 5 for a tetrahedron around the origin
	EXPECT_NEAR(m.p.data[0].x, 0.2f, 1e-6f);
	EXPECT_NEAR(m.p.data[1].y, -0.2f, 1e-6f);
	expect_consistent_mesh(m, false);
		for (tpbrt_size_t t = 0; t < 4; ++t) { EXPECT_GT(dot(face_normal(m, t), face_center(m, t)), 0.0) << "outward"; }
}

TEST(load_options, loop_subdivision_levels) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const test_scene s(std::string("WorldBegin\n") + Tetrahedron + " \"integer levels\" 2\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	// V: 4 -> 4 + 6 = 10 -> 10 + 24 = 34, F: 4 -> 16 -> 64 (closed mesh: V - E + F = 2)
	EXPECT_EQ(m.p.count, 34u);
	EXPECT_EQ(m.indices.count, 3u * 64u);
	EXPECT_EQ(m.uv.count, 0u);
	expect_consistent_mesh(m, false);
		for (tpbrt_size_t t = 0; t < 64; ++t) { EXPECT_GT(dot(face_normal(m, t), face_center(m, t)), 0.0) << "outward"; }
}

TEST(load_options, loop_subdivision_boundary_stays_planar) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const test_scene s(
	  "WorldBegin\n"
	  "Shape \"loopsubdiv\" \"point3 P\" [ 0 0 0  4 0 0  0 4 0 ] \"integer indices\" [ 0 1 2 ] \"integer levels\" 1\n",
	  &options
	);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 6u);
	EXPECT_EQ(m.indices.count, 12u);
		for (tpbrt_size_t v = 0; v < m.p.count; ++v) {
			EXPECT_FLOAT_EQ(m.p.data[v].z, 0.0f);
			EXPECT_FLOAT_EQ(m.n.data[v].x, 0.0f);
			EXPECT_FLOAT_EQ(m.n.data[v].y, 0.0f);
			EXPECT_GT(m.n.data[v].z, 0.0f);
		}
	expect_consistent_mesh(m, false);
}

namespace {
	/// Subdivision surface with the values of LoopSubdivide of pbrt-v4 for "levels" 0.
	struct limit_surface final {
		const char* name;
		const char* shape;
		std::vector<std::array<tpbrt_float_t, 3>> positions;
		/// Not of unit length, against the winding.
		std::vector<std::array<tpbrt_float_t, 3>> normals;
	};
} // namespace

TEST(load_options, loop_subdivision_has_the_positions_and_normals_of_pbrt) {
	const std::vector<limit_surface> surfaces {
		{ .name		   = "interior vertex of valence 6, corners with 2 and 3 neighbors, edges with 4",
		 .shape		= R"("point3 P" [ 0 0 0  1 0 1  2 0 0  0 1 1  1 1 3  2 1 0  0 2 0  1 2 1  2 2 2 ]
			"integer indices" [ 0 1 4  0 4 3  1 2 5  1 5 4  3 4 7  3 7 6  4 5 8  4 8 7 ])",
		 .positions = { { 0.2f, 0.2f, 0.4f }, { 1.0f, 0.0f, 0.6f }, { 1.8f, 0.2f, 0.2f }, { 0.0f, 1.0f, 0.6f },
				{ 1.0f, 1.0f, 1.9166667f }, { 2.0f, 1.0f, 0.4f }, { 0.2f, 1.8f, 0.4f }, { 1.0f, 2.0f, 1.0f },
				{ 1.8f, 1.8f, 1.4f } },
		 .normals	= { { 1.5166668f, 1.5166668f, -1.6f }, { -0.72f, 4.9333334f, -5.76f }, { -0.72f, 0.48f, -1.2f },
				{ 6.1333332f, 0.0f, -5.76f }, { 0.5542566f, 3.2562566f, -9.0066662f }, { -6.6133337f, 4.3200006f, -5.7600007f },
				{ 1.04f, -0.56f, -1.2f }, { 3.6000009f, -3.9733338f, -5.76f }, { -0.9966667f, -0.0366666f, -1.6f } } },
		{ .name		   = "boundary vertex with 5 neighbors",
		 .shape		= R"("point3 P" [ 0 0 1  2 0 0  1 1 0  0 2 0  -1 1 0  -2 0 0 ]
			"integer indices" [ 0 1 2  0 2 3  0 3 4  0 4 5 ])",
		 .positions = { { 0.0f, 0.0f, 0.6f }, { 1.4f, 0.2f, 0.2f }, { 1.0f, 1.0f, 0.0f }, { 0.0f, 1.6f, 0.0f },
				{ -1.0f, 1.0f, 0.0f }, { -1.4f, 0.2f, 0.2f } },
		 .normals	= { { 0.0f, -0.7919597f, -4.1519599f }, { -0.56f, -0.88f, -2.4f }, { -0.64f, -1.04f, -2.8f },
				{ 0.0f, -1.2f, -3.2f }, { 0.64f, -1.04f, -2.8f }, { 0.56f, -0.88f, -2.4f } }						 },
		{ .name		   = "vertex shared by two separate fans: the last one is used",
		 .shape		= R"("point3 P" [ 0 0 1  1 0 0  1 1 0  -1 0 0  -1 -2 0 ] "integer indices" [ 0 1 2  0 3 4 ])",
		 .positions = { { -0.4f, -0.4f, 0.6f }, { 0.8f, 0.2f, 0.2f }, { 0.8f, 0.6f, 0.2f }, { -0.8f, -0.4f, 0.2f },
				{ -0.8f, -1.2f, 0.2f } },
		 .normals	= { { 0.64f, 0.0f, -0.64f }, { -0.32f, 0.0f, -0.96f }, { -0.32f, 0.0f, -0.96f }, { 0.64f, 0.0f, -0.64f },
				{ 0.64f, 0.0f, -0.64f } }																			 },
	};
	constexpr tpbrt_float_t Eps		   = 2e-6f;
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
		for (const limit_surface& surface : surfaces) {
			const test_scene s(std::string("WorldBegin\nShape \"loopsubdiv\" \"integer levels\" 0 ") + surface.shape + "\n",
			  &options);
			ASSERT_TRUE(s.ok()) << surface.name << s.error();
			const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
			ASSERT_EQ(m.p.count, surface.positions.size()) << surface.name;
			ASSERT_EQ(m.n.count, surface.normals.size()) << surface.name;
			// the normals of the mesh are oriented like its winding, reverse_orientation turns them around
			EXPECT_TRUE(s->shapes.shapes[0].reverse_orientation) << surface.name;
				for (tpbrt_size_t v = 0u; v < m.p.count; ++v) {
					EXPECT_NEAR(m.p.data[v].x, surface.positions[v][0], Eps) << surface.name << v;
					EXPECT_NEAR(m.p.data[v].y, surface.positions[v][1], Eps) << surface.name << v;
					EXPECT_NEAR(m.p.data[v].z, surface.positions[v][2], Eps) << surface.name << v;
					EXPECT_NEAR(m.n.data[v].x, -surface.normals[v][0], Eps) << surface.name << v;
					EXPECT_NEAR(m.n.data[v].y, -surface.normals[v][1], Eps) << surface.name << v;
					EXPECT_NEAR(m.n.data[v].z, -surface.normals[v][2], Eps) << surface.name << v;
				}
		}
}

TEST(load_options, loop_subdivision_errors) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const test_scene out_of_range(
	  "WorldBegin\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ] \"integer indices\" [ 0 1 5 ]\n", &options
	);
	EXPECT_EQ(out_of_range.error(), TPBRT_ERROR_INDEX_OUT_OF_RANGE);

	// three triangles sharing the edge 0-1
	const test_scene non_manifold(
	  "WorldBegin\n"
	  "Shape \"loopsubdiv\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 0 -1 0 0 0 1 ] \"integer indices\" [ 0 1 2  1 0 3  0 1 4 ]\n",
	  &options
	);
	EXPECT_EQ(non_manifold.error(), TPBRT_ERROR_INVALID_PARAM_VALUE);

	const test_scene without_flag(std::string("WorldBegin\n") + Tetrahedron + "\n");
	ASSERT_TRUE(without_flag.ok());
	EXPECT_EQ(without_flag->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_LOOP_SUBDIV);
}

// endregion

// region REVERSE_ORIENTATION
TEST(load_options, reverse_orientation_of_triangle_mesh) {
	/* clang-format off */
	const std::string source = "WorldBegin\nReverseOrientation\nShape \"trianglemesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ]"
							   " \"normal N\" [ 0 0 1 0 0 1 0 0 1 ]\n";
	/* clang-format on */
	const test_scene kept(source);
	ASSERT_TRUE(kept.ok());
	EXPECT_TRUE(kept->shapes.shapes[0].reverse_orientation);
	EXPECT_EQ(kept->shapes.shapes[0].as.triangle_mesh.indices.data[1], 1u);

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const test_scene applied(source, &options);
	ASSERT_TRUE(applied.ok()) << applied.error();
	const tpbrt_shape_t& shape = applied->shapes.shapes[0];
	EXPECT_FALSE(shape.reverse_orientation);
	EXPECT_EQ(shape.as.triangle_mesh.indices.data[1], 2u);
	EXPECT_EQ(shape.as.triangle_mesh.indices.data[2], 1u);
	EXPECT_FLOAT_EQ(shape.as.triangle_mesh.n.data[0].z, -1.0f);
	expect_consistent_mesh(shape.as.triangle_mesh);
}

TEST(load_options, reverse_orientation_of_converted_sphere) {
	const tpbrt_load_options_t options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const test_scene s("WorldBegin\nAttributeBegin\nReverseOrientation\nShape \"sphere\"\nAttributeEnd\nShape \"sphere\"\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& inward  = s->shapes.shapes[0].as.triangle_mesh;
	const tpbrt_shape_triangle_mesh_params_t& outward = s->shapes.shapes[1].as.triangle_mesh;
	EXPECT_FALSE(s->shapes.shapes[0].reverse_orientation);
	expect_consistent_mesh(inward);
		for (tpbrt_size_t t = 0; t < inward.indices.count / 3; ++t) {
			EXPECT_LT(dot(face_normal(inward, t), face_center(inward, t)), 0.0) << "inward";
			EXPECT_GT(dot(face_normal(outward, t), face_center(outward, t)), 0.0) << "outward";
		}
}

TEST(load_options, reverse_orientation_of_other_shapes_is_kept) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const test_scene s("WorldBegin\nReverseOrientation\nShape \"sphere\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
	EXPECT_TRUE(s->shapes.shapes[0].reverse_orientation);
}

// endregion

TEST(load_options, load_from_file_ex) {
	const temp_dir dir;
	const std::string main			   = dir.write("main.pbrt", "WorldBegin\nInclude \"shapes.pbrt\"\n");
	std::ignore						   = dir.write("shapes.pbrt", "Shape \"cylinder\"\n");
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH);

	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &options, &scene), TPBRT_SUCCESS);
	EXPECT_EQ(scene.shapes.shapes[0].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH) << "shapes from Include are converted too";
	tpbrt_scene_free(&scene);

	const tpbrt_load_options_t invalid = options_with(1u << 30);
	EXPECT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &invalid, &scene), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

// region RESOLVE_FILE_PATHS
namespace {
	/// Absolute, lexically normalized path like the library produces it.
	std::string expected_path(const std::filesystem::path& directory, const std::string& relative) {
		return (std::filesystem::absolute(directory) / relative).lexically_normal().string();
	}

	/// Path with the native separator ('\\' on Windows) like the library produces it.
	std::string native_path(const std::string& path) { return std::filesystem::path(path).make_preferred().string(); }
} // namespace

TEST(load_options, resolve_file_paths) {
	const temp_dir dir;
	/* clang-format off */
	const std::string main = dir.write("scenes/main.pbrt",
		"Option \"string msereferenceimage\" \"ref/reference.exr\"\n"
		"Film \"rgb\" \"string filename\" \"out.exr\"\n"
		"Camera \"realistic\" \"string lensfile\" \"lenses/wide.dat\" \"string aperture\" \"gaussian\"\n"
		"WorldBegin\n"
		"Texture \"wood\" \"spectrum\" \"imagemap\" \"string filename\" \"tex/wood.png\"\n"
		"Texture \"array\" \"spectrum\" \"imagemap\" \"string filename\" [ \"tex/array.png\" ]\n"
		"Texture \"up\" \"spectrum\" \"imagemap\" \"string filename\" \"../shared/./x/../up.png\"\n"
		"Texture \"abs\" \"spectrum\" \"imagemap\" \"string filename\" \"/data/abs.png\"\n"
		"Material \"dielectric\" \"spectrum eta\" \"spd/glass.spd\"\n"
		"Material \"conductor\" \"spectrum eta\" \"metal-Cu-eta\" \"spectrum k\" \"metal-Cu-k\"\n"
		"Include \"parts/part.pbrt\"\n");
	std::ignore = dir.write("scenes/parts/part.pbrt", "Shape \"plymesh\" \"string filename\" \"meshes/bunny.ply\"\n"
		"Attribute \"shape\" \"string filename\" \"meshes/default.ply\"\nShape \"plymesh\"\n");
	/* clang-format on */
	const std::filesystem::path scenes = std::filesystem::path(dir.path()) / "scenes";

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS);
	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &options, &scene), TPBRT_SUCCESS);

	EXPECT_EQ(to_std(scene.options.mse_reference_image), expected_path(scenes, "ref/reference.exr"));
	EXPECT_EQ(to_std(scene.film.file_name), "out.exr") << "output image is kept as written";
	EXPECT_EQ(to_std(scene.camera.as.realistic.lens_file), expected_path(scenes, "lenses/wide.dat"));
	EXPECT_EQ(scene.camera.as.realistic.aperture.type, TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_BUILTIN) << "builtin, not a file";

	ASSERT_EQ(scene.textures.count, 4u);
	EXPECT_EQ(to_std(scene.textures.textures[0].as.image_map.file_name), expected_path(scenes, "tex/wood.png"));
	EXPECT_EQ(to_std(scene.textures.textures[1].as.image_map.file_name), expected_path(scenes, "tex/array.png"));
	EXPECT_EQ(to_std(scene.textures.textures[2].as.image_map.file_name), expected_path(dir.path(), "shared/up.png"));
	EXPECT_EQ(to_std(scene.textures.textures[3].as.image_map.file_name), native_path("/data/abs.png"))
	  << "absolute paths are kept (with the native separator)";

	ASSERT_EQ(scene.materials.count, 2u);
	const tpbrt_texture_handle_t& eta = scene.materials.materials[0].as.dielectric.eta;
	ASSERT_EQ(eta.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
	ASSERT_EQ(eta.as.spectrum.type, TPBRT_SPECTRUM_TYPE_FILE);
	EXPECT_EQ(to_std(eta.as.spectrum.as.file_name), expected_path(scenes, "spd/glass.spd"));
	EXPECT_EQ(scene.materials.materials[1].as.conductor.as.conductor.eta.as.spectrum.type, TPBRT_SPECTRUM_TYPE_BUILTIN)
	  << "builtin, not a file";

	ASSERT_EQ(scene.shapes.count, 2u);
	// pbrt-v4 resolves paths of included files against the directory of the main file, like Include itself
	EXPECT_EQ(to_std(scene.shapes.shapes[0].as.ply_mesh.file_name), expected_path(scenes, "meshes/bunny.ply"));
	EXPECT_EQ(to_std(scene.shapes.shapes[1].as.ply_mesh.file_name), expected_path(scenes, "meshes/default.ply"))
	  << "defaults from Attribute are resolved too";
	tpbrt_scene_free(&scene);

	ASSERT_EQ(tpbrt_scene_load_from_file(main.c_str(), &scene), TPBRT_SUCCESS);
	EXPECT_EQ(to_std(scene.textures.textures[0].as.image_map.file_name), "tex/wood.png") << "without the flag nothing changes";
	tpbrt_scene_free(&scene);
}

TEST(load_options, resolve_file_paths_from_memory_uses_working_directory) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS);
	const test_scene relative("WorldBegin\nShape \"plymesh\" \"string filename\" \"a.ply\"\n", &options);
	ASSERT_TRUE(relative.ok()) << relative.error();
	EXPECT_EQ(to_std(relative->shapes.shapes[0].as.ply_mesh.file_name), expected_path(std::filesystem::current_path(), "a.ply"));

	const test_scene absolute("WorldBegin\nShape \"plymesh\" \"string filename\" \"meshes\\\\a.ply\"\n", &options,
	  "/scenes/x/..");
	ASSERT_TRUE(absolute.ok()) << absolute.error();
	EXPECT_EQ(to_std(absolute->shapes.shapes[0].as.ply_mesh.file_name), native_path("/scenes/meshes/a.ply"))
	  << "both separators are accepted, the result uses the native one";
}

TEST(load_options, array_string_parameters_are_unescaped_once) {
	// "a\\tb" in the file is the string a\tb (backslash, t), not a tab
	const test_scene s("WorldBegin\nShape \"plymesh\" \"string filename\" [ \"a\\\\tb.ply\" ]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(to_std(s->shapes.shapes[0].as.ply_mesh.file_name), "a\\tb.ply");
}

// endregion

// region IGNORE_UNKNOWN
TEST(load_options, ignore_unknown_directives) {
	const std::string source = "WorldBegin\n"
							   "MakeNamedHair \"h\" \"float width\" [ 1 2 ] \"string x\" \"Shape\"\n"
							   "Shape \"sphere\"\n"
							   "FutureDirective\n";
	const test_scene strict(source);
	EXPECT_EQ(strict.error(), TPBRT_ERROR_INVALID_DIRECTIVE);

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES);
	const test_scene lenient(source, &options);
	ASSERT_TRUE(lenient.ok()) << lenient.error();
	EXPECT_EQ(lenient->shapes.count, 1u) << "the quoted \"Shape\" argument is not a directive";

	const test_scene syntax_error("WorldBegin\n12 Shape \"sphere\"\n", &options);
	EXPECT_EQ(syntax_error.error(), TPBRT_ERROR_INVALID_DIRECTIVE) << "only capitalized words are unknown directives";
}

TEST(load_options, ignore_unknown_parameters) {
	const std::string source = "Option \"vector5 future\" [ 1 2 3 4 5 ]\n"
							   "WorldBegin\n"
							   "Material \"diffuse\" \"color Kd\" [ 1 0 0 ] \"rgb reflectance\" [ 0 1 0 ]\n";
	const test_scene strict(source);
	EXPECT_EQ(strict.error(), TPBRT_ERROR_INVALID_PARAM_TYPE);

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS);
	const test_scene lenient(source, &options);
	ASSERT_TRUE(lenient.ok()) << lenient.error();
	ASSERT_EQ(lenient->materials.count, 1u);
	const tpbrt_texture_handle_t& reflectance = lenient->materials.materials[0].as.diffuse.reflectance;
	ASSERT_EQ(reflectance.as.spectrum.type, TPBRT_SPECTRUM_TYPE_RGB);
	EXPECT_FLOAT_EQ(reflectance.as.spectrum.as.rgb.g, 1.0f) << "known parameters after the unknown one are read";
}

// endregion

// region SKIP
namespace {
	/* clang-format off */
	const tpbrt_char_t* const SkipScene =
		"WorldBegin\n"
		"LightSource \"point\"\n"
		"Texture \"checks\" \"spectrum\" \"checkerboard\"\n"
		"Texture \"mask\" \"float\" \"constant\"\n"
		"MakeNamedMaterial \"red\" \"string type\" \"diffuse\" \"texture reflectance\" \"checks\"\n"
		"NamedMaterial \"red\"\n"
		"AttributeBegin\nAreaLightSource \"diffuse\"\nShape \"sphere\" \"texture alpha\" \"mask\"\nAttributeEnd\n"
		"ObjectBegin \"tree\"\nShape \"disk\"\nObjectEnd\n"
		"ObjectInstance \"tree\"\n"
		"Shape \"cylinder\"\n";
	/* clang-format on */

	bool is_invalid(const tpbrt_texture_handle_t& h) {
		return h.value_type == TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX && h.as.texture_idx == TPBRT_TEXTURE_IDX_INVALID;
	}
} // namespace

TEST(load_options, skip_nothing) {
	const test_scene s(SkipScene);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->lights.lights_sources.count, 1u);
	EXPECT_EQ(s->lights.area_lights.count, 1u);
	EXPECT_EQ(s->textures.count, 2u);
	EXPECT_EQ(s->materials.count, 1u);
	EXPECT_EQ(s->shapes.count, 2u);
	EXPECT_EQ(s->objects.count, 1u);
	EXPECT_EQ(s->instances.count, 1u);
}

TEST(load_options, skip_materials) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS);
	const test_scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->materials.count, 0u);
	EXPECT_EQ(s->textures.count, 2u);
		for (tpbrt_size_t i = 0; i < s->shapes.count; ++i) {
			EXPECT_EQ(s->shapes.shapes[i].material.material_idx, TPBRT_MATERIAL_IDX_INVALID);
		}
}

TEST(load_options, skip_textures) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES);
	const test_scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->textures.count, 0u);
	ASSERT_EQ(s->materials.count, 1u);
	EXPECT_TRUE(is_invalid(s->materials.materials[0].as.diffuse.reflectance));
	EXPECT_TRUE(is_invalid(s->shapes.shapes[0].alpha));
	EXPECT_EQ(s->shapes.shapes[0].material.material_idx, 0u) << "materials are kept";
}

TEST(load_options, skipped_reflectance_of_a_conductor_is_not_eta_and_k) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES);
	const test_scene s("WorldBegin\nTexture \"t\" \"spectrum\" \"constant\"\n"
					   "Material \"conductor\" \"texture reflectance\" \"t\"\n"
					   "Material \"coatedconductor\" \"texture reflectance\" \"t\"\n"
					   "Material \"conductor\" \"texture eta\" \"t\"\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_t* const materials = s->materials.materials;
	EXPECT_EQ(materials[0].as.conductor.value_type, TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE);
	EXPECT_TRUE(is_invalid(materials[0].as.conductor.as.reflectance));
	EXPECT_EQ(materials[1].as.coated_conductor.value_type, TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE);
	EXPECT_TRUE(is_invalid(materials[1].as.coated_conductor.as.reflectance));
	EXPECT_EQ(materials[2].as.conductor.value_type, TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_ETA_K);
	EXPECT_TRUE(is_invalid(materials[2].as.conductor.as.conductor.eta));
}

TEST(load_options, skip_lights) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS);
	const test_scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->lights.lights_sources.count, 0u);
	EXPECT_EQ(s->lights.area_lights.count, 0u);
	ASSERT_EQ(s->shapes.count, 2u);
	EXPECT_EQ(s->shapes.shapes[0].area_light.area_light_idx, TPBRT_AREA_LIGHT_IDX_INVALID);
}

TEST(load_options, skip_shapes) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES);
	const test_scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.count, 0u);
	EXPECT_EQ(s->objects.count, 0u);
	EXPECT_EQ(s->instances.count, 0u);
	EXPECT_EQ(s->materials.count, 1u);
	EXPECT_EQ(s->lights.lights_sources.count, 1u);

	// ObjectBegin still opens a scope that ObjectEnd has to close
	const test_scene unbalanced("WorldBegin\nObjectBegin \"a\"\nShape \"sphere\"\nAttributeEnd\n", &options);
	EXPECT_FALSE(unbalanced.ok());
}

TEST(load_options, skip_everything) {
	const tpbrt_load_options_t options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS | TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES |
				   TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS | TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES);
	const test_scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.count + s->materials.count + s->textures.count + s->lights.lights_sources.count, 0u);
}

// endregion

// region SPECTRA
namespace {
	const tpbrt_spectrum_t& handle_spectrum(const tpbrt_texture_handle_t& handle) {
		EXPECT_EQ(handle.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
		return handle.as.spectrum;
	}

#define EXPECT_RGB_NEAR(spectrum, er, eg, eb)            \
		do {                                             \
			const tpbrt_spectrum_t& _s = (spectrum);     \
			ASSERT_EQ(_s.type, TPBRT_SPECTRUM_TYPE_RGB); \
			EXPECT_NEAR(_s.as.rgb.r, (er), 1e-3) << "r"; \
			EXPECT_NEAR(_s.as.rgb.g, (eg), 1e-3) << "g"; \
			EXPECT_NEAR(_s.as.rgb.b, (eb), 1e-3) << "b"; \
	} while (0)
} // namespace

TEST(load_options, resolve_builtin_spectra) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA);
	/* clang-format off */
	const test_scene s("WorldBegin\nMaterial \"conductor\" \"spectrum eta\" \"metal-Cu-eta\" \"spectrum k\" \"metal-Cu-k\"\n"
				  "LightSource \"point\"\nLightSource \"point\" \"blackbody I\" 3000\n",
	  &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();

	const tpbrt_spectrum_t& eta = handle_spectrum(s->materials.materials[0].as.conductor.as.conductor.eta);
	ASSERT_EQ(eta.type, TPBRT_SPECTRUM_TYPE_WAVELENGTHS);
	ASSERT_EQ(eta.as.wavelengths.count, 56u);
	// first and last sample of pbrt-v4 Cu_eta
	EXPECT_NEAR(eta.as.wavelengths.data[0].wavelength, 298.75705f, 1e-3f);
	EXPECT_NEAR(eta.as.wavelengths.data[0].value, 1.400313f, 1e-6f);
	EXPECT_NEAR(eta.as.wavelengths.data[55].wavelength, 885.601257f, 1e-3f);
		for (tpbrt_size_t i = 1; i < eta.as.wavelengths.count; ++i) {
			EXPECT_LT(eta.as.wavelengths.data[i - 1].wavelength, eta.as.wavelengths.data[i].wavelength);
		}

	// default light spectrum is the illuminant of the color space (D65 for sRGB), normalized to a luminance of 1
	const tpbrt_spectrum_t& i = s->lights.lights_sources.lights[0].as.point.i;
	ASSERT_EQ(i.type, TPBRT_SPECTRUM_TYPE_WAVELENGTHS);
	EXPECT_EQ(i.as.wavelengths.data[0].wavelength, 300.0f);
	EXPECT_EQ(i.as.wavelengths.data[i.as.wavelengths.count - 1].wavelength, 830.0f);

	EXPECT_EQ(s->lights.lights_sources.lights[1].as.point.i.type, TPBRT_SPECTRUM_TYPE_BLACKBODY) << "only builtins change";

	const test_scene plain("WorldBegin\nMaterial \"conductor\"\n");
	ASSERT_TRUE(plain.ok()) << plain.error();
	EXPECT_EQ(handle_spectrum(plain->materials.materials[0].as.conductor.as.conductor.eta).type, TPBRT_SPECTRUM_TYPE_BUILTIN)
	  << "without the flag nothing changes";
}

TEST(load_options, load_wavelengths_files) {
	const temp_dir dir;
	/* clang-format off */
	const std::string main = dir.write("scenes/main.pbrt",
	  "WorldBegin\nMaterial \"dielectric\" \"spectrum eta\" \"spd/glass.spd\"\nLightSource \"point\" \"spectrum I\" \"spd/l.spd\"\n");
	/* clang-format on */
	std::ignore						   = dir.write("scenes/spd/glass.spd", "# glass\n400 1.5  # blue\n500, 1.25\n\n600\t1.0\r\n");
	std::ignore						   = dir.write("scenes/spd/l.spd", "380 0 780 2");

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES);
	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &options, &scene), TPBRT_SUCCESS);

	const tpbrt_spectrum_t& eta = handle_spectrum(scene.materials.materials[0].as.dielectric.eta);
	ASSERT_EQ(eta.type, TPBRT_SPECTRUM_TYPE_WAVELENGTHS);
	ASSERT_EQ(eta.as.wavelengths.count, 3u);
	/* clang-format off */
	const tpbrt_float_t expected[3][2] = { { 400.0f, 1.5f }, { 500.0f, 1.25f }, { 600.0f, 1.0f } };
	/* clang-format on */
		for (tpbrt_size_t k = 0; k < 3; ++k) {
			EXPECT_EQ(eta.as.wavelengths.data[k].wavelength, expected[k][0]);
			EXPECT_EQ(eta.as.wavelengths.data[k].value, expected[k][1]);
		}
	EXPECT_EQ(scene.lights.lights_sources.lights[0].as.point.i.as.wavelengths.count, 2u);
	tpbrt_scene_free(&scene);

	// relative to the working directory when loaded from memory
	const test_scene memory("WorldBegin\nMaterial \"dielectric\" \"spectrum eta\" \"spd/glass.spd\"\n", &options,
	  (dir.path() + "/scenes").c_str());
	ASSERT_TRUE(memory.ok()) << memory.error();
	EXPECT_EQ(handle_spectrum(memory->materials.materials[0].as.dielectric.eta).as.wavelengths.count, 3u);
}

TEST(load_options, invalid_wavelengths_files) {
	const temp_dir dir;
	/* clang-format off */
	const std::pair<std::string, tpbrt_result_t> files[] = {
		{ "400 1 500", TPBRT_ERROR_INVALID_PARAM_VALUE },
		{ "# nothing\n", TPBRT_ERROR_INVALID_PARAM_VALUE },
		{ "500 1 400 1", TPBRT_ERROR_INVALID_PARAM_VALUE },
		{ "400 1 500 x", TPBRT_ERROR_PARSE_FLOAT },
	};
	/* clang-format on */
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES);
		for (const auto& [content, error] : files) {
			std::ignore = dir.write("bad.spd", content);
			const test_scene s("WorldBegin\nMaterial \"dielectric\" \"spectrum eta\" \"bad.spd\"\n", &options,
			  dir.path().c_str());
			EXPECT_EQ(s.error(), error) << content;
		}

	const test_scene missing("WorldBegin\nMaterial \"dielectric\" \"spectrum eta\" \"missing.spd\"\n", &options,
	  dir.path().c_str());
	EXPECT_EQ(missing.error(), TPBRT_ERROR_FILE_NOT_FOUND);
}

TEST(load_options, convert_spectra_to_rgb) {
	const temp_dir dir;
	std::ignore						   = dir.write("half.spd", "300 0.5\n900 0.5\n");
	/* clang-format off */
	const std::string source =
		"WorldBegin\n"
		"Material \"conductor\"\n"
		"Material \"diffuse\" \"spectrum reflectance\" \"half.spd\"\n"
		"Material \"diffuse\" \"rgb reflectance\" [ 0.1 0.2 0.3 ]\n"
		"Material \"dielectric\" \"float eta\" 1.33\n"
		"Texture \"t\" \"spectrum\" \"constant\" \"spectrum value\" [ 300 0.25 900 0.25 ]\n"
		"LightSource \"point\"\n"
		"LightSource \"point\" \"blackbody I\" 3000\n"
		"LightSource \"point\" \"spectrum I\" [ 300 7 900 7 ]\n"
		"AreaLightSource \"diffuse\" \"blackbody L\" 3000\n"
		"MakeNamedMedium \"m\" \"homogeneous\" \"spectrum Le\" [ 300 7 900 7 ] \"spectrum sigma_a\" [ 300 2 900 2 ]\n"
		"ColorSpace \"aces2065-1\"\n"
		"Material \"diffuse\" \"spectrum reflectance\" [ 300 0.5 900 0.5 ]\n"
		"LightSource \"point\"\n";
	/* clang-format on */
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB);
	const test_scene s(source, &options, dir.path().c_str());
	ASSERT_TRUE(s.ok()) << s.error();

	// reference values computed independently from the pbrt-v4 data (sRGB, D65)
	const tpbrt_material_t* const m = s->materials.materials;
	ASSERT_EQ(s->materials.count, 5u);
	EXPECT_RGB_NEAR(handle_spectrum(m[0].as.conductor.as.conductor.eta), 0.104494, 0.978171, 1.204672);
	EXPECT_RGB_NEAR(handle_spectrum(m[0].as.conductor.as.conductor.k), 3.273334, 2.592352, 2.369246);
	EXPECT_RGB_NEAR(handle_spectrum(m[1].as.diffuse.reflectance), 0.5, 0.5, 0.5);
	EXPECT_RGB_NEAR(handle_spectrum(m[2].as.diffuse.reflectance), 0.1, 0.2, 0.3);
	EXPECT_EQ(handle_spectrum(m[3].as.dielectric.eta).type, TPBRT_SPECTRUM_TYPE_CONSTANT) << "float values are kept";
	EXPECT_RGB_NEAR(handle_spectrum(m[4].as.diffuse.reflectance), 0.5, 0.5, 0.5);

	EXPECT_RGB_NEAR(handle_spectrum(s->textures.textures[0].as.constant.value), 0.25, 0.25, 0.25);

	// lights keep only the color (luminance 1), like pbrt-v4 which divides the scale by the luminance of the spectrum
	const tpbrt_light_source_t* const l = s->lights.lights_sources.lights;
	ASSERT_EQ(s->lights.lights_sources.count, 4u);
	EXPECT_RGB_NEAR(l[0].as.point.i, 1.0, 1.0, 1.0);
	EXPECT_RGB_NEAR(l[1].as.point.i, 1.770644, 0.844281, 0.272139);
	EXPECT_RGB_NEAR(l[2].as.point.i, 1.204875, 0.948238, 0.909198);
	// default of ACES2065-1 is its own white
	EXPECT_RGB_NEAR(l[3].as.point.i, 1.0, 1.0, 1.0);
	ASSERT_EQ(s->lights.area_lights.count, 1u);
	EXPECT_RGB_NEAR(s->lights.area_lights.lights[0].as.diffuse.l, 1.770644, 0.844281, 0.272139);

	// pbrt-v4 divides the scale of the emission of a medium by the luminance of the spectrum too
	const tpbrt_media_homogeneous_params_t& h = s->medias.medias[0].as.homogeneous;
	EXPECT_RGB_NEAR(h.le, 1.204875, 0.948238, 0.909198);
	ASSERT_EQ(h.scattering.type, TPBRT_MEDIA_SCATTERING_VALUE_SIGMA);
	EXPECT_RGB_NEAR(h.scattering.as.sigma.a, 2.0, 2.0, 2.0);
}

TEST(load_options, convert_spectra_to_rgb_reports_file_errors) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB);
	const test_scene s("WorldBegin\nLightSource \"point\" \"spectrum I\" \"missing.spd\"\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_FILE_NOT_FOUND);
}

// endregion

TEST(load_options, every_supported_flag_is_accepted) {
	const tpbrt_load_options_t options = options_with(tpbrt_supported_load_option_flags());
	const test_scene s("WorldBegin\nShape \"sphere\"\nShape \"curve\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
}

TEST(load_options, flags_left_out_of_the_build_are_reported) {
	const tpbrt_uint_t missing = TPBRT_LOAD_OPTION_FLAG_ALL & ~tpbrt_supported_load_option_flags();
		if (missing == 0u) { GTEST_SKIP() << "every flag is built in"; }
	// generating textures needs no decoder
	EXPECT_EQ(missing, TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES | TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR |
						 TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS);
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES);
	const test_scene s("WorldBegin\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_FEATURE_DISABLED);
}

// region FLATTEN_AND_BAKE
namespace {
	tpbrt_mat4_t matrix_of(const tpbrt_scene_t& scene, const tpbrt_transform_handle_t handle) {
		const tpbrt_mat4_t* m = nullptr;
		EXPECT_EQ(tpbrt_get_transform(&scene.transforms, handle, &m), TPBRT_SUCCESS);
		return m != nullptr ? *m : tpbrt_mat4_t {};
	}

	bool is_identity(const tpbrt_mat4_t& m) {
			for (tpbrt_int_t r = 0; r < 4; ++r) {
					for (tpbrt_int_t c = 0; c < 4; ++c) {
							if (m.m[(r * 4) + c] != (r == c ? 1.0f : 0.0f)) { return false; }
					}
			}
		return true;
	}

	/* clang-format off */
	const tpbrt_char_t* const InstancedScene =
		"WorldBegin\n"
		"Shape \"sphere\"\n"
		"ObjectBegin \"tree\"\n"
		"  Translate 0 1 0\n"
		"  Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n"
		"  Shape \"sphere\" \"float radius\" 0.5\n"
		"ObjectEnd\n"
		"ObjectBegin \"unused\"\nShape \"disk\"\nObjectEnd\n"
		"AttributeBegin\nTranslate 10 0 0\nObjectInstance \"tree\"\nAttributeEnd\n"
		"ObjectInstance \"tree\"\n";
	/* clang-format on */
} // namespace

TEST(load_options, flatten_instances) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES);
	const test_scene s(InstancedScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->objects.count, 0u);
	EXPECT_EQ(s->instances.count, 0u);
	ASSERT_EQ(s->shapes.count, 5u) << "1 world shape + 2 instances x 2 shapes, the unused object is dropped";

	// first instance: Translate 10 0 0 * Translate 0 1 0
	const tpbrt_mat4_t first = matrix_of(*s, s->shapes.shapes[1].transform.start_transform);
	EXPECT_FLOAT_EQ(first.m03, 10.0f);
	EXPECT_FLOAT_EQ(first.m13, 1.0f);
	// second instance: identity * Translate 0 1 0
	const tpbrt_mat4_t second = matrix_of(*s, s->shapes.shapes[3].transform.start_transform);
	EXPECT_FLOAT_EQ(second.m03, 0.0f);
	EXPECT_FLOAT_EQ(second.m13, 1.0f);

	const tpbrt_shape_triangle_mesh_params_t& copy = s->shapes.shapes[1].as.triangle_mesh;
	const tpbrt_shape_triangle_mesh_params_t& last = s->shapes.shapes[3].as.triangle_mesh;
	ASSERT_EQ(copy.p.count, 3u);
	ASSERT_EQ(last.p.count, 3u);
	EXPECT_NE(copy.p.data, last.p.data) << "every instance owns its own copy";
	EXPECT_FLOAT_EQ(copy.p.data[1].x, last.p.data[1].x);
	EXPECT_FLOAT_EQ(s->shapes.shapes[2].as.sphere.radius, 0.5f);
}

TEST(load_options, flatten_animated_instance) {
	tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES);
	const test_scene s("WorldBegin\n"
					   "ObjectBegin \"o\"\n"
					   "Shape \"sphere\"\n"
					   "ObjectEnd\n"
					   "ActiveTransform EndTime\n"
					   "Translate 5 0 0\n"
					   "ActiveTransform All\n"
					   "ObjectInstance \"o\"\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 1u);
	EXPECT_FLOAT_EQ(matrix_of(*s, s->shapes.shapes[0].transform.start_transform).m03, 0.0f);
	EXPECT_FLOAT_EQ(matrix_of(*s, s->shapes.shapes[0].transform.end_transform).m03, 5.0f);
}

TEST(load_options, bake_transforms) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	/* clang-format off */
	const test_scene s("WorldBegin\nTranslate 1 2 3\nScale 2 4 1\n"
				  "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]"
				  " \"normal N\" [ 1 1 0  1 1 0  1 1 0 ] \"vector3 S\" [ 1 0 0  1 0 0  1 0 0 ]\n"
				  "Shape \"sphere\"\n", &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_t& mesh = s->shapes.shapes[0];
	EXPECT_TRUE(is_identity(matrix_of(*s, mesh.transform.start_transform)));
	EXPECT_EQ(mesh.transform.start_transform.transform_idx, mesh.transform.end_transform.transform_idx);
	const tpbrt_shape_triangle_mesh_params_t& m = mesh.as.triangle_mesh;
	EXPECT_FLOAT_EQ(m.p.data[0].x, 1.0f);
	EXPECT_FLOAT_EQ(m.p.data[1].x, 3.0f);
	EXPECT_FLOAT_EQ(m.p.data[2].y, 6.0f);
	EXPECT_FLOAT_EQ(m.p.data[2].z, 3.0f);
	// normals use the inverse transpose: (1, 1, 0) / (2, 4, 1), pbrt-v4 interpolates them without normalizing
	EXPECT_FLOAT_EQ(m.n.data[0].x, 0.5f);
	EXPECT_FLOAT_EQ(m.n.data[0].y, 0.25f);
	EXPECT_FLOAT_EQ(m.s.data[0].x, 2.0f) << "tangents are vectors (no translation)";
	EXPECT_FALSE(mesh.reverse_orientation);

	EXPECT_FALSE(is_identity(matrix_of(*s, s->shapes.shapes[1].transform.start_transform))) << "quadrics keep the transform";
}

TEST(load_options, bake_mirror_keeps_orientation) {
	const std::string mirrored =
	  "WorldBegin\n"
	  "Scale -1 1 1\n"
	  "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n"
	  "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ] \"normal N\" [ 0 0 1  0 0 1  0 0 1 ]\n";

	// pbrt-v4: without normals the geometric normal is flipped when the transform swaps handedness
	const tpbrt_load_options_t bake = options_with(TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene baked(mirrored, &bake);
	ASSERT_TRUE(baked.ok()) << baked.error();
	EXPECT_TRUE(baked->shapes.shapes[0].reverse_orientation) << "the flip of the transform moves to reverse_orientation";
	EXPECT_TRUE(baked->shapes.shapes[1].reverse_orientation);
	EXPECT_FLOAT_EQ(baked->shapes.shapes[1].as.triangle_mesh.n.data[0].z, -1.0f) << "reverse_orientation turns it back to +z";
	EXPECT_LT(face_normal(baked->shapes.shapes[1].as.triangle_mesh, 0).z, 0.0) << "normals agree with the winding";
	EXPECT_FLOAT_EQ(baked->shapes.shapes[0].as.triangle_mesh.p.data[1].x, -1.0f);

	// with reverse orientation applied the flip ends up in the winding
	const tpbrt_load_options_t both =
	  options_with(TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS | TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const test_scene applied(mirrored, &both);
	ASSERT_TRUE(applied.ok()) << applied.error();
	const tpbrt_shape_triangle_mesh_params_t& m = applied->shapes.shapes[0].as.triangle_mesh;
	EXPECT_FALSE(applied->shapes.shapes[0].reverse_orientation);
	EXPECT_EQ(m.indices.data[1], 2u);
	// world positions (0,0,0) (-1,0,0) (0,1,0) give -z, pbrt-v4 flips it because the mirror swaps handedness -> +z
	EXPECT_GT(face_normal(m, 0).z, 0.0);
	const tpbrt_shape_triangle_mesh_params_t& with_normals = applied->shapes.shapes[1].as.triangle_mesh;
	EXPECT_FALSE(applied->shapes.shapes[1].reverse_orientation);
	EXPECT_FLOAT_EQ(with_normals.n.data[0].z, 1.0f);
	EXPECT_GT(face_normal(with_normals, 0).z, 0.0) << "normals agree with the winding";

	// ReverseOrientation and the mirror cancel each other
	const test_scene cancelled("WorldBegin\n"
							   "ReverseOrientation\n"
							   "Scale -1 1 1\n"
							   "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n",
	  &both);
	ASSERT_TRUE(cancelled.ok()) << cancelled.error();
	EXPECT_FALSE(cancelled->shapes.shapes[0].reverse_orientation);
	EXPECT_LT(face_normal(cancelled->shapes.shapes[0].as.triangle_mesh, 0).z, 0.0) << "no flip: -z from the world winding";
}

TEST(load_options, bake_skips_animated_transforms) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene s("WorldBegin\n"
					   "ActiveTransform EndTime\n"
					   "Translate 1 0 0\n"
					   "ActiveTransform All\n"
					   "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_FLOAT_EQ(matrix_of(*s, s->shapes.shapes[0].transform.end_transform).m03, 1.0f);
	EXPECT_FLOAT_EQ(s->shapes.shapes[0].as.triangle_mesh.p.data[1].x, 1.0f) << "vertices unchanged";
}

TEST(load_options, ignore_animations) {
	const std::string animation = "ActiveTransform EndTime\nTranslate 0 0 5\nActiveTransform All\n";
	const std::string scene		= "TransformTimes 0 2\n" + animation + "Camera \"perspective\"\nWorldBegin\nTranslate 1 0 0\n" +
								  "ObjectBegin \"o\"\nShape \"sphere\"\nObjectEnd\n" + animation + "ObjectInstance \"o\"\n" +
								  "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n";
	const auto expect_static	= [](const test_scene& s, const tpbrt_transform_animated_t& transform, const float x) {
		EXPECT_EQ(transform.end_transform.transform_idx, transform.start_transform.transform_idx);
		EXPECT_FLOAT_EQ(matrix_of(*s, transform.start_transform).m03, x);
		EXPECT_FLOAT_EQ(matrix_of(*s, transform.start_transform).m23, 0.0f);
	};

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS);
	const test_scene s(scene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	expect_static(s, s->camera.transform, 0.0f);
	expect_static(s, s->instances.instances[0].transform, 1.0f);
	expect_static(s, s->shapes.shapes[0].transform, 1.0f);
	EXPECT_EQ(s->transforms.count, 2u) << "the matrices of the end are not stored";
	EXPECT_EQ(s->end_time, 2.0f);

	// without animations every mesh can be baked
	const tpbrt_load_options_t bake_options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene baked(scene, &bake_options);
	ASSERT_TRUE(baked.ok()) << baked.error();
	expect_static(baked, baked->shapes.shapes[0].transform, 0.0f);
	EXPECT_FLOAT_EQ(baked->shapes.shapes[0].as.triangle_mesh.p.data[1].x, 2.0f);
}

TEST(load_options, normalize_normals) {
	const auto expect_normal = [](const tpbrt_vec3_t& n, const float x, const float y, const float z) {
		EXPECT_NEAR(n.x, x, 1e-6f);
		EXPECT_NEAR(n.y, y, 1e-6f);
		EXPECT_NEAR(n.z, z, 1e-6f);
	};
	const std::string scene =
	  "WorldBegin\nScale 1 1 4\n"
	  "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"normal N\" [ 0 0 3  1 0 1  0 0 0 ]\n"
	  "Shape \"bilinearmesh\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0  1 1 0 ]"
	  " \"normal N\" [ 0 0 2  0 0 2  0 0 2  0 0 2 ]\n"
	  "Shape \"curve\" \"string type\" \"ribbon\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]"
	  " \"normal N\" [ 0 0 5  0 0 -5 ]\n"
	  "ObjectBegin \"o\"\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0  1 0 0  0 1 0 ] \"integer indices\" [ 0 1 2 ]\n"
	  "ObjectEnd\nShape \"sphere\"\n";
	const tpbrt_load_options_t options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS | TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const test_scene s(scene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_t* const shapes = s->shapes.shapes;
	const tpbrt_normal_array_t& mesh  = shapes[0].as.triangle_mesh.n;
	expect_normal(mesh.data[0], 0.0f, 0.0f, 1.0f);
	expect_normal(mesh.data[1], std::sqrt(0.5f), 0.0f, std::sqrt(0.5f));
	expect_normal(mesh.data[2], 0.0f, 0.0f, 0.0f);
	expect_normal(shapes[1].as.bilinear_mesh.n.data[3], 0.0f, 0.0f, 1.0f);
	expect_normal(shapes[2].as.curve.n.data[1], 0.0f, 0.0f, -1.0f);
	const tpbrt_normal_array_t& subdivided = s->objects.objects[0].children.shapes[0].as.triangle_mesh.n;
	ASSERT_GT(subdivided.count, 0u);
		for (tpbrt_size_t i = 0; i < subdivided.count; ++i) { EXPECT_NEAR(length(to_vec(subdivided.data[i])), 1.0, 1e-6); }

	// after baking: (1, 0, 1) becomes (1, 0, 1/4)
	const tpbrt_load_options_t bake_options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene baked(scene, &bake_options);
	ASSERT_TRUE(baked.ok()) << baked.error();
	const float baked_length = std::hypot(1.0f, 0.25f);
	expect_normal(baked->shapes.shapes[0].as.triangle_mesh.n.data[1], 1.0f / baked_length, 0.0f, 0.25f / baked_length);
}

TEST(load_options, bake_converted_and_subdivided_meshes) {
	const tpbrt_load_options_t options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS | TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	const test_scene s("WorldBegin\n"
					   "Translate 0 0 5\n"
					   "Shape \"sphere\"\n"
					   "Shape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ]\n"
					   "Shape \"loopsubdiv\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ] \"integer indices\" [ 0 1 2 ]\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
		for (tpbrt_size_t i = 0; i < 3; ++i) {
			EXPECT_TRUE(is_identity(matrix_of(*s, s->shapes.shapes[i].transform.start_transform)));
		}
	const tpbrt_shape_triangle_mesh_params_t& sphere = s->shapes.shapes[0].as.triangle_mesh;
		for (tpbrt_size_t v = 0; v < sphere.p.count; ++v) {
			EXPECT_NEAR(length({ sphere.p.data[v].x, sphere.p.data[v].y, sphere.p.data[v].z - 5.0 }), 1.0, 1e-5);
		}
	EXPECT_FLOAT_EQ(s->shapes.shapes[1].as.bilinear_mesh.p.data[0].z, 5.0f);
	EXPECT_FLOAT_EQ(s->shapes.shapes[2].as.loop_subdiv.p.data[0].z, 5.0f);
}

TEST(load_options, bake_object_shapes_without_flatten) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene s(InstancedScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->objects.count, 2u);
	const tpbrt_shape_t& child = s->objects.objects[0].children.shapes[0];
	EXPECT_TRUE(is_identity(matrix_of(*s, child.transform.start_transform)));
	EXPECT_FLOAT_EQ(child.as.triangle_mesh.p.data[0].y, 1.0f) << "object transform baked";
	EXPECT_FLOAT_EQ(matrix_of(*s, s->instances.instances[0].transform.start_transform).m03, 10.0f) << "instance kept";
}

TEST(load_options, flatten_and_bake_everything_to_world) {
	const tpbrt_load_options_t options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene s(InstancedScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 5u);
	const tpbrt_shape_triangle_mesh_params_t& first	 = s->shapes.shapes[1].as.triangle_mesh;
	const tpbrt_shape_triangle_mesh_params_t& second = s->shapes.shapes[3].as.triangle_mesh;
	EXPECT_FLOAT_EQ(first.p.data[0].x, 10.0f);
	EXPECT_FLOAT_EQ(first.p.data[0].y, 1.0f);
	EXPECT_FLOAT_EQ(second.p.data[0].x, 0.0f);
	EXPECT_FLOAT_EQ(second.p.data[0].y, 1.0f);
}

// endregion

// region CURVES
namespace {
	tpbrt_load_options_t curve_options(const tpbrt_uint_t along, const tpbrt_uint_t across) {
		tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH);
		options.curve_segments		 = along;
		options.curve_width_segments = across;
		return options;
	}

	const tpbrt_shape_triangle_mesh_params_t& only_mesh(const test_scene& s) {
		EXPECT_EQ(s->shapes.count, 1u);
		EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
		return s->shapes.shapes[0].as.triangle_mesh;
	}
} // namespace

TEST(load_options, ribbon_curve_to_strip) {
	const tpbrt_load_options_t options = curve_options(3u, 2u);
	/* clang-format off */
	const test_scene s("WorldBegin\nShape \"curve\" \"string type\" \"ribbon\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]"
				  " \"normal N\" [ 0 0 1  0 0 1 ] \"float width\" 0.5\n", &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = only_mesh(s);
	EXPECT_EQ(m.p.count, 4u * 3u);
	EXPECT_EQ(m.indices.count, 3u * 2u * 2u * 3u);
	ASSERT_EQ(m.uv.count, m.p.count);
	expect_consistent_mesh(m);

	// side = cross(N, tangent) = cross(z, x) = y, v = 0 at -width / 2
		for (tpbrt_size_t k = 0; k < 4; ++k) {
				for (tpbrt_size_t j = 0; j < 3; ++j) {
					const tpbrt_size_t i = (k * 3) + j;
					EXPECT_NEAR(m.p.data[i].x, static_cast<tpbrt_float_t>(k), EPS);
					EXPECT_NEAR(m.p.data[i].y, -0.25f + (0.25f * static_cast<tpbrt_float_t>(j)), EPS);
					EXPECT_NEAR(m.p.data[i].z, 0.0f, EPS);
					EXPECT_NEAR(m.n.data[i].z, 1.0f, EPS);
					EXPECT_NEAR(m.uv.data[i].x, static_cast<tpbrt_float_t>(k) / 3.0f, EPS);
					EXPECT_NEAR(m.uv.data[i].y, static_cast<tpbrt_float_t>(j) / 2.0f, EPS);
				}
		}
}

TEST(load_options, ribbon_normals_are_interpolated) {
	const tpbrt_load_options_t options = curve_options(2u, 1u);
	/* clang-format off */
	const test_scene s("WorldBegin\nShape \"curve\" \"string type\" \"ribbon\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]"
				  " \"normal N\" [ 0 0 2  0 1 0 ]\n", &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = only_mesh(s);
	expect_consistent_mesh(m);
	const tpbrt_float_t half = std::sqrt(0.5f);
	// rows of 2 vertices: start z, middle (y + z) / sqrt(2), end y
	TPBRT_EXPECT_VEC3_NEAR((std::array<tpbrt_float_t, 3> { m.n.data[0].x, m.n.data[0].y, m.n.data[0].z }), 0.0f, 0.0f, 1.0f);
	TPBRT_EXPECT_VEC3_NEAR((std::array<tpbrt_float_t, 3> { m.n.data[2].x, m.n.data[2].y, m.n.data[2].z }), 0.0f, half, half);
	TPBRT_EXPECT_VEC3_NEAR((std::array<tpbrt_float_t, 3> { m.n.data[4].x, m.n.data[4].y, m.n.data[4].z }), 0.0f, 1.0f, 0.0f);
}

TEST(load_options, flat_and_cylinder_curves_to_tubes) {
	const tpbrt_load_options_t options = curve_options(0u, 0u);
	const tpbrt_char_t* const types[]  = { "flat", "cylinder" };
		for (const tpbrt_char_t* const type : types) {
			/* clang-format off */
			const test_scene s(std::string("WorldBegin\nShape \"curve\" \"string type\" \"") + type +
						  "\" \"point3 P\" [ 0 0 0  0 0 1  0 0 2  0 0 3 ] \"float width\" 2\n", &options);
			/* clang-format on */
			ASSERT_TRUE(s.ok()) << s.error();
			const tpbrt_shape_triangle_mesh_params_t& m = only_mesh(s);
			// default: 2^splitdepth (3) = 8 segments along, 6 around (+ the seam column)
			EXPECT_EQ(m.p.count, 9u * 7u) << type;
			EXPECT_EQ(m.indices.count, 8u * 6u * 2u * 3u) << type;
			expect_consistent_mesh(m);
				for (tpbrt_size_t i = 0; i < m.p.count; ++i) {
					const vec3 radial { m.p.data[i].x, m.p.data[i].y, 0.0 };
					EXPECT_NEAR(length(radial), 1.0, 1e-5) << "radius = width / 2";
					EXPECT_GT(dot(radial, to_vec(m.n.data[i])), 0.99) << "normals point outwards";
				}
			EXPECT_NEAR(m.p.data[m.p.count - 1].z, 3.0f, EPS);
		}
}

TEST(load_options, curve_width_and_segments) {
	/* clang-format off */
	const std::string curve = "WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0  0 0 1  0 0 2  0 0 3 ]"
							  " \"float width0\" 1 \"float width1\" 3 \"integer splitdepth\" 1\n";
	/* clang-format on */
	const tpbrt_load_options_t defaults = curve_options(0u, 2u);
	const test_scene s(curve, &defaults);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = only_mesh(s);
	// splitdepth 1: 2 segments along; a tube has at least 3 segments around
	ASSERT_EQ(m.p.count, 3u * 4u);
	const auto radius = [&m](const tpbrt_size_t i) { return std::hypot(m.p.data[i].x, m.p.data[i].y); };
	EXPECT_NEAR(radius(0), 0.5, 1e-5);
	EXPECT_NEAR(radius(4), 1.0, 1e-5);
	EXPECT_NEAR(radius(8), 1.5, 1e-5);

	const tpbrt_load_options_t explicit_segments = curve_options(5u, 4u);
	const test_scene e(curve, &explicit_segments);
	ASSERT_TRUE(e.ok()) << e.error();
	EXPECT_EQ(only_mesh(e).p.count, 6u * 5u) << "curve_segments wins over splitdepth";
}

TEST(load_options, curve_bases_follow_pbrt) {
	const tpbrt_load_options_t options = curve_options(4u, 3u);
	const std::string points		   = " \"point3 P\" [ 0 0 0  0 0 3  0 3 3  0 3 6 ]\n";

	// cubic bspline: one Bezier segment from (p0 + 4 p1 + p2) / 6 to (p1 + 4 p2 + p3) / 6
	const test_scene cubic("WorldBegin\nShape \"curve\" \"string basis\" \"bspline\"" + points, &options);
	ASSERT_TRUE(cubic.ok()) << cubic.error();
	const tpbrt_shape_triangle_mesh_params_t& c = only_mesh(cubic);
	ASSERT_EQ(c.p.count, 5u * 4u);
	const auto center = [](const tpbrt_shape_triangle_mesh_params_t& m, const tpbrt_size_t row) {
		std::array<tpbrt_float_t, 3> sum {};
			for (tpbrt_size_t j = 0; j < 3; ++j) {
				sum[0] += m.p.data[(row * 4) + j].x / 3.0f;
				sum[1] += m.p.data[(row * 4) + j].y / 3.0f;
				sum[2] += m.p.data[(row * 4) + j].z / 3.0f;
			}
		return sum;
	};
	TPBRT_EXPECT_VEC3_NEAR(center(c, 0), 0.0f, 0.5f, 2.5f);
	TPBRT_EXPECT_VEC3_NEAR(center(c, 4), 0.0f, 2.5f, 3.5f);

	// quadratic bspline: two segments, from (p0 + p1) / 2 over (p1 + p2) / 2 to (p2 + p3) / 2
	const test_scene quadratic("WorldBegin\nShape \"curve\" \"string basis\" \"bspline\" \"integer degree\" 2" + points,
	  &options);
	ASSERT_TRUE(quadratic.ok()) << quadratic.error();
	const tpbrt_shape_triangle_mesh_params_t& q = only_mesh(quadratic);
	ASSERT_EQ(q.p.count, 2u * 5u * 4u);
	TPBRT_EXPECT_VEC3_NEAR(center(q, 0), 0.0f, 0.0f, 1.5f);
	TPBRT_EXPECT_VEC3_NEAR(center(q, 4), 0.0f, 1.5f, 3.0f);
	TPBRT_EXPECT_VEC3_NEAR(center(q, 5), 0.0f, 1.5f, 3.0f);
	TPBRT_EXPECT_VEC3_NEAR(center(q, 9), 0.0f, 3.0f, 4.5f);
	expect_consistent_mesh(q);

	// cubic Bezier: from p0 to p3
	const test_scene bezier("WorldBegin\nShape \"curve\"" + points, &options);
	ASSERT_TRUE(bezier.ok()) << bezier.error();
	TPBRT_EXPECT_VEC3_NEAR(center(only_mesh(bezier), 0), 0.0f, 0.0f, 0.0f);
	TPBRT_EXPECT_VEC3_NEAR(center(only_mesh(bezier), 4), 0.0f, 3.0f, 6.0f);
}

TEST(load_options, multi_segment_curves) {
	const tpbrt_load_options_t options = curve_options(2u, 1u);
	/* clang-format off */
	const test_scene ribbon("WorldBegin\nShape \"curve\" \"string type\" \"ribbon\""
					   " \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0  4 0 0  5 0 0  6 0 0 ]"
					   " \"normal N\" [ 0 0 1  0 1 0  0 0 1 ] \"float width0\" 1 \"float width1\" 3\n", &options);
	/* clang-format on */
	ASSERT_TRUE(ribbon.ok()) << ribbon.error();
	const tpbrt_shape_triangle_mesh_params_t& m = only_mesh(ribbon);
	// 2 segments x 3 rows x 2 vertices
	ASSERT_EQ(m.p.count, 12u);
	expect_consistent_mesh(m);
	// every segment interpolates its own pair of normals: z -> y, then y -> z
	EXPECT_NEAR(m.n.data[0].z, 1.0f, EPS);
	EXPECT_NEAR(m.n.data[4].y, 1.0f, EPS);
	EXPECT_NEAR(m.n.data[6].y, 1.0f, EPS);
	EXPECT_NEAR(m.n.data[10].z, 1.0f, EPS);
	// width along the whole curve: 1 at x = 0, 2 at x = 3, 3 at x = 6 (strip across y or z)
	const auto width = [&m](const tpbrt_size_t row) {
		return length(sub(to_vec(m.p.data[(row * 2) + 1]), to_vec(m.p.data[row * 2])));
	};
	EXPECT_NEAR(width(0), 1.0, 1e-5);
	EXPECT_NEAR(width(2), 2.0, 1e-5);
	EXPECT_NEAR(width(5), 3.0, 1e-5);
	// u restarts on every segment like in pbrt-v4
	EXPECT_NEAR(m.uv.data[4].x, 1.0f, EPS);
	EXPECT_NEAR(m.uv.data[6].x, 0.0f, EPS);
}

TEST(load_options, flatten_copies_curves) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES);
	/* clang-format off */
	const test_scene s("WorldBegin\nObjectBegin \"hair\"\nShape \"curve\" \"string type\" \"ribbon\""
				  " \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ] \"normal N\" [ 0 0 1  0 1 0 ]\nObjectEnd\n"
				  "ObjectInstance \"hair\"\nTranslate 0 5 0\nObjectInstance \"hair\"\n", &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 2u);
	const tpbrt_shape_curve_params_t& a = s->shapes.shapes[0].as.curve;
	const tpbrt_shape_curve_params_t& b = s->shapes.shapes[1].as.curve;
	ASSERT_EQ(a.p.count, 4u);
	ASSERT_EQ(b.p.count, 4u);
	ASSERT_EQ(a.n.count, 2u);
	EXPECT_NE(a.p.data, b.p.data) << "the copy owns its arrays";
	EXPECT_EQ(b.n.data[1].y, 1.0f);
}

TEST(load_options, degenerate_curves_have_finite_vertices) {
	const tpbrt_load_options_t options = curve_options(4u, 0u);
	const tpbrt_char_t* const curves[] = {
		"\"point3 P\" [ 0 0 0  0 0 0  1 1 1  1 1 1 ]", // zero derivative at both ends
		"\"point3 P\" [ 2 2 2  2 2 2  2 2 2  2 2 2 ]", // a single point
		R"("string type" "ribbon" "point3 P" [ 0 0 0  1 0 0  2 0 0  3 0 0 ] "normal N" [ 1 0 0  -1 0 0 ])",
	};
		for (const tpbrt_char_t* const curve : curves) {
			const test_scene s(std::string("WorldBegin\nShape \"curve\" ") + curve + "\n", &options);
			ASSERT_TRUE(s.ok()) << s.error();
			const tpbrt_shape_triangle_mesh_params_t& m = only_mesh(s);
				for (tpbrt_size_t i = 0; i < m.p.count; ++i) {
					EXPECT_TRUE(std::isfinite(m.p.data[i].x) && std::isfinite(m.p.data[i].y) && std::isfinite(m.p.data[i].z))
					  << curve;
					EXPECT_NEAR(length(to_vec(m.n.data[i])), 1.0, 1e-5) << curve;
				}
		}
}

TEST(load_options, converted_curve_keeps_shape_values) {
	const tpbrt_load_options_t options = curve_options(0u, 0u);
	/* clang-format off */
	const test_scene s("WorldBegin\nTranslate 1 2 3\nReverseOrientation\n"
				  "Shape \"curve\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]\n", &options);
	/* clang-format on */
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_t& shape = s->shapes.shapes[0];
	EXPECT_EQ(shape.type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
	EXPECT_EQ(shape.reverse_orientation, TPBRT_TRUE);
	TPBRT_EXPECT_VEC3_NEAR(origin(*s, shape.transform.start_transform), 1.0f, 2.0f, 3.0f);

	const test_scene plain("WorldBegin\nShape \"curve\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ]\n");
	ASSERT_TRUE(plain.ok()) << plain.error();
	EXPECT_EQ(plain->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_CURVE) << "without the flag nothing changes";
}

// endregion

// region NORMALS_OF_MIRRORED_SHAPES

namespace {
	/// @brief reverse_orientation of a shape after `Scale -1 1 1` in an object or in the world.
	tpbrt_bool_t reversed(const std::string& world, const tpbrt_load_option_flags_t flags) {
		const tpbrt_load_options_t options = options_with(flags);
		const test_scene s("WorldBegin\n" + world, &options);
		EXPECT_TRUE(s.ok()) << world << s.error();
		return s->shapes.shapes[0].reverse_orientation;
	}

	constexpr const tpbrt_char_t* Curve = "Shape \"curve\" \"point3 P\" [ 0 0 0 1 0 0 2 1 0 3 0 0 ]\n";
	constexpr const tpbrt_char_t* Quad	= "Shape \"trianglemesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ]\n";
} // namespace

// pbrt-v4 makes the normals of these shapes before the transform and flips them when it swaps handedness

TEST(load_options, normals_of_quadrics_and_curves_in_the_right_handed_world) {
		for (const std::string shape : { "Shape \"sphere\"\n", "Shape \"cylinder\"\n", "Shape \"disk\"\n", Curve }) {
			EXPECT_TRUE(reversed(shape, TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS)) << shape;
			EXPECT_FALSE(reversed("ReverseOrientation\n" + shape, TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS)) << shape;
		}
	// mirrored in their own data
	EXPECT_FALSE(reversed(Quad, TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS));
}

TEST(load_options, normals_in_a_flattened_mirrored_instance) {
	const auto instance = [](const std::string& shape, const std::string& scale) {
		return "ObjectBegin \"o\"\n" + shape + "ObjectEnd\nScale " + scale + "\nObjectInstance \"o\"\n";
	};
		for (const std::string& shape : { std::string("Shape \"sphere\"\n"), std::string("Shape \"cylinder\"\n"),
				 std::string("Shape \"disk\"\n"), std::string(Curve) }) {
			EXPECT_TRUE(reversed(instance(shape, "-1 1 1"), TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES)) << shape;
			EXPECT_FALSE(reversed(instance(shape, "-1 -1 1"), TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES)) << shape;
		}
	EXPECT_FALSE(reversed(instance(Quad, "-1 1 1"), TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES));
}

TEST(load_options, normals_of_mirrored_shapes_converted_to_meshes) {
	constexpr tpbrt_load_option_flags_t ToMeshes =
	  TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH |
	  TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH |
	  TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH;
		for (const std::string& shape : { std::string("Shape \"sphere\"\n"), std::string("Shape \"cylinder\"\n"),
				 std::string("Shape \"disk\"\n"), std::string(Curve) }) {
			EXPECT_TRUE(reversed("Scale -1 1 1\n" + shape, ToMeshes)) << shape;
			EXPECT_FALSE(reversed("Scale 2 1 1\n" + shape, ToMeshes)) << shape;
		}
	EXPECT_FALSE(reversed(std::string("Scale -1 1 1\n") + Quad, ToMeshes));
	EXPECT_FALSE(reversed("Scale -1 1 1\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ]\n", ToMeshes));
}

TEST(load_options, normals_of_loop_subdivision_are_against_the_winding) {
	const std::string shape = std::string(Tetrahedron) + "\n";
	EXPECT_TRUE(reversed(shape, TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION));
	EXPECT_FALSE(reversed("ReverseOrientation\n" + shape, TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION));
}

// endregion

// region CONVERT_TO_RHS
namespace {
	tpbrt_double_t determinant3(const tpbrt_mat4_t& m) {
		return (static_cast<tpbrt_double_t>(m.m00) *
				 ((static_cast<tpbrt_double_t>(m.m11) * m.m22) - (static_cast<tpbrt_double_t>(m.m12) * m.m21))) -
			   (static_cast<tpbrt_double_t>(m.m01) *
				 ((static_cast<tpbrt_double_t>(m.m10) * m.m22) - (static_cast<tpbrt_double_t>(m.m12) * m.m20))) +
			   (static_cast<tpbrt_double_t>(m.m02) *
				 ((static_cast<tpbrt_double_t>(m.m10) * m.m21) - (static_cast<tpbrt_double_t>(m.m11) * m.m20)));
	}

	std::array<tpbrt_float_t, 3> world_point(const tpbrt_scene_t& scene, const tpbrt_shape_t& shape, const tpbrt_vec3_t p) {
		return transform_point(matrix_of(scene, shape.transform.start_transform), p.x, p.y, p.z);
	}

	std::array<tpbrt_float_t, 3> world_direction(const tpbrt_mat4_t& m, const tpbrt_float_t x, const tpbrt_float_t y,
	  const tpbrt_float_t z) {
		return { (m.m00 * x) + (m.m01 * y) + (m.m02 * z), (m.m10 * x) + (m.m11 * y) + (m.m12 * z),
			(m.m20 * x) + (m.m21 * y) + (m.m22 * z) };
	}

	/// World space geometric normal of triangle t (from the winding) of a mesh shape.
	vec3 world_face_normal(const tpbrt_scene_t& scene, const tpbrt_shape_t& shape, const tpbrt_size_t t) {
		const tpbrt_shape_triangle_mesh_params_t& m = shape.as.triangle_mesh;
		std::array<vec3, 3> p {};
			for (tpbrt_size_t k = 0; k < 3; ++k) {
				const std::array<tpbrt_float_t, 3> w = world_point(scene, shape, m.p.data[m.indices.data[(t * 3) + k]]);
				p[k]								 = { w[0], w[1], w[2] };
			}
		const vec3 n		   = cross(sub(p[1], p[0]), sub(p[2], p[0]));
		const tpbrt_double_t l = length(n);
		return { n.x / l, n.y / l, n.z / l };
	}

	/* clang-format off */
	const tpbrt_char_t* const RhsScene =
		"LookAt 0 0 -5  0 0 0  0 1 0\nCamera \"perspective\"\n"
		"WorldBegin\n"
		"LightSource \"point\" \"point3 from\" [ 1 2 3 ]\n"
		"Texture \"p\" \"float\" \"checkerboard\" \"string mapping\" \"planar\" \"vector3 v1\" [ 1 0 0 ] \"vector3 v2\" [ 0 1 0 ]\n"
		"AttributeBegin\n"
		"  Translate 1 2 3\n"
		"  Shape \"trianglemesh\" \"point3 P\" [ 0 0 0  0 1 0  0 0 1 ] \"integer indices\" [ 0 1 2 ]\n"
		"  Shape \"sphere\"\n"
		"AttributeEnd\n";
	/* clang-format on */
} // namespace

TEST(load_options, convert_to_rhs_mirrors_the_world) {
	const test_scene lhs(RhsScene);
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const test_scene rhs(RhsScene, &options);
	ASSERT_TRUE(lhs.ok()) << lhs.error();
	ASSERT_TRUE(rhs.ok()) << rhs.error();

	// mesh: every point is mirrored (x -> -x), the transform keeps its handedness and the winding gives the mirrored normal
	const tpbrt_shape_t& mesh_lhs = lhs->shapes.shapes[0];
	const tpbrt_shape_t& mesh_rhs = rhs->shapes.shapes[0];
		for (tpbrt_size_t i = 0; i < 3; ++i) {
			const std::array<tpbrt_float_t, 3> a = world_point(*lhs, mesh_lhs, mesh_lhs.as.triangle_mesh.p.data[i]);
			const std::array<tpbrt_float_t, 3> b = world_point(*rhs, mesh_rhs, mesh_rhs.as.triangle_mesh.p.data[i]);
			TPBRT_EXPECT_VEC3_NEAR(b, -a[0], a[1], a[2]);
		}
	EXPECT_GT(determinant3(matrix_of(*rhs, mesh_rhs.transform.start_transform)), 0.0);
	const vec3 n_lhs = world_face_normal(*lhs, mesh_lhs, 0);
	const vec3 n_rhs = world_face_normal(*rhs, mesh_rhs, 0);
	EXPECT_NEAR(n_lhs.x, 1.0, 1e-6);
	EXPECT_NEAR(n_rhs.x, -1.0, 1e-6);

	// sphere: the mirror is in its transform
	const tpbrt_mat4_t sphere = matrix_of(*rhs, rhs->shapes.shapes[1].transform.start_transform);
	TPBRT_EXPECT_VEC3_NEAR(transform_point(sphere, 0.0f, 0.0f, 0.0f), -1.0f, 2.0f, 3.0f);
	EXPECT_LT(determinant3(sphere), 0.0);

	// light: from is in light space, the light transform is mirrored
	const tpbrt_light_source_t& light = rhs->lights.lights_sources.lights[0];
	TPBRT_EXPECT_VEC3_NEAR(transform_point(matrix_of(*rhs, light.transform), light.as.point.from.x, light.as.point.from.y,
							 light.as.point.from.z),
	  -1.0f, 2.0f, 3.0f);

	// planar mapping: texture space is kept, the render from texture transform is mirrored
	const tpbrt_texture_mapping_planar_params_t& planar = rhs->textures.textures[0].mapping_as.planar;
	EXPECT_EQ(planar.v1.x, 1.0f);
	EXPECT_EQ(matrix_of(*rhs, planar.transform).m00, -1.0f);
}

TEST(load_options, convert_to_rhs_camera_looks_along_minus_z) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const test_scene s(RhsScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_mat4_t camera = matrix_of(*s, s->camera.transform.start_transform);
	EXPECT_GT(determinant3(camera), 0.0) << "a proper rotation, no mirror";
	TPBRT_EXPECT_VEC3_NEAR(transform_point(camera, 0.0f, 0.0f, 0.0f), 0.0f, 0.0f, -5.0f);
	// camera -z (forward) still looks at the origin, camera x (right) is world -x in the mirrored world, y stays up
	TPBRT_EXPECT_VEC3_NEAR(world_direction(camera, 0.0f, 0.0f, -1.0f), 0.0f, 0.0f, 1.0f);
	TPBRT_EXPECT_VEC3_NEAR(world_direction(camera, 1.0f, 0.0f, 0.0f), -1.0f, 0.0f, 0.0f);
	TPBRT_EXPECT_VEC3_NEAR(world_direction(camera, 0.0f, 1.0f, 0.0f), 0.0f, 1.0f, 0.0f);
}

TEST(load_options, convert_to_rhs_with_instances_flatten_and_bake) {
	const tpbrt_load_options_t all = options_with(
	  TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS | TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS
	);
	const tpbrt_load_options_t flatten =
	  options_with(TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const test_scene reference(InstancedScene, &flatten);
	const test_scene rhs(InstancedScene, &all);
	ASSERT_TRUE(reference.ok()) << reference.error();
	ASSERT_TRUE(rhs.ok()) << rhs.error();
	ASSERT_EQ(rhs->shapes.count, reference->shapes.count);

		for (tpbrt_size_t i = 0; i < rhs->shapes.count; ++i) {
			const tpbrt_shape_t& a = reference->shapes.shapes[i];
			const tpbrt_shape_t& b = rhs->shapes.shapes[i];
			ASSERT_EQ(a.type, b.type);
				if (b.type == TPBRT_SHAPE_TYPE_TRIANGLE_MESH) {
					EXPECT_TRUE(is_identity(matrix_of(*rhs, b.transform.start_transform))) << "baked";
					EXPECT_EQ(b.reverse_orientation, a.reverse_orientation) << "no handedness flip to compensate";
						for (tpbrt_size_t k = 0; k < b.as.triangle_mesh.p.count; ++k) {
							const tpbrt_vec3_t p = a.as.triangle_mesh.p.data[k];
							const tpbrt_vec3_t q = b.as.triangle_mesh.p.data[k];
							TPBRT_EXPECT_VEC3_NEAR((std::array<tpbrt_float_t, 3> { q.x, q.y, q.z }), -p.x, p.y, p.z);
						}
					const vec3 na = face_normal(a.as.triangle_mesh, 0);
					const vec3 nb = face_normal(b.as.triangle_mesh, 0);
					EXPECT_NEAR(nb.x, -na.x, 1e-6);
					EXPECT_NEAR(nb.y, na.y, 1e-6);
					EXPECT_NEAR(nb.z, na.z, 1e-6);
				}
				else {
					const std::array<tpbrt_float_t, 3> oa = origin(*reference, a.transform.start_transform);
					TPBRT_EXPECT_VEC3_NEAR(origin(*rhs, b.transform.start_transform), -oa[0], oa[1], oa[2]);
				}
		}
}

TEST(load_options, convert_to_rhs_keeps_object_space_of_instances) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const test_scene s(InstancedScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->instances.count, 2u);
	// S * Translate(10, 0, 0) * S = Translate(-10, 0, 0), object shapes are mirrored inside the object
	const tpbrt_mat4_t instance = matrix_of(*s, s->instances.instances[0].transform.start_transform);
	EXPECT_GT(determinant3(instance), 0.0);
	TPBRT_EXPECT_VEC3_NEAR(transform_point(instance, 0.0f, 0.0f, 0.0f), -10.0f, 0.0f, 0.0f);
	const tpbrt_shape_t& child = s->objects.objects[0].children.shapes[0];
	EXPECT_EQ(child.as.triangle_mesh.p.data[1].x, -1.0f);
}

// v of a curve and the default uv of a subdivision surface depend on the handedness and the winding of their data
TEST(load_options, convert_to_rhs_keeps_the_data_of_curves_and_subdivision_surfaces) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const test_scene s("WorldBegin\nTranslate 1 0 0\nShape \"curve\" \"string type\" \"ribbon\""
					   " \"point3 P\" [ 0 0 0  1 0 0  2 0 0  3 0 0 ] \"normal N\" [ 1 0 1  0 0 1 ]\n" +
						 std::string(Tetrahedron) + "\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_t& curve = s->shapes.shapes[0];
	EXPECT_EQ(curve.as.curve.p.data[3].x, 3.0f);
	EXPECT_EQ(curve.as.curve.n.data[0].x, 1.0f);
	EXPECT_LT(determinant3(matrix_of(*s, curve.transform.start_transform)), 0.0);
	TPBRT_EXPECT_VEC3_NEAR(world_point(*s, curve, curve.as.curve.p.data[3]), -4.0f, 0.0f, 0.0f);
	EXPECT_TRUE(curve.reverse_orientation) << "pbrt-v4 flips the normals under such a transform";

	const tpbrt_shape_t& surface = s->shapes.shapes[1];
	EXPECT_EQ(surface.as.loop_subdiv.p.data[0].x, 1.0f);
	EXPECT_EQ(surface.as.loop_subdiv.indices.data[1], 1u);
	EXPECT_LT(determinant3(matrix_of(*s, surface.transform.start_transform)), 0.0);
	EXPECT_FALSE(surface.reverse_orientation) << "its normals are the ones of a mesh";
}

// endregion

// region DEFAULT_UV_OF_REVERSED_MESHES

namespace {
	/// Texture coordinates of pbrt-v4 for the corners of a triangle and a bilinear patch of a mesh without "uv".
	constexpr std::array<std::array<tpbrt_float_t, 2>, 3> TriangleUv {
		{ { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f } }
	};
	constexpr std::array<std::array<tpbrt_float_t, 2>, 4> PatchUv {
		{ { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } }
	};

	// the vertices 0 and 2 are shared, 0 is the first corner of both triangles
	constexpr const tpbrt_char_t* TwoTriangles =
	  "\"point3 P\" [ 1 0 0  2 0 0  3 1 0  4 1 0 ] \"integer indices\" [ 0 1 2  0 2 3 ]\n";
	constexpr const tpbrt_char_t* TwoPatches =
	  "Shape \"bilinearmesh\" \"point3 P\" [ 1 0 0  2 0 0  3 1 0  4 1 0  5 2 0  6 2 0 ] \"integer indices\" [ 0 1 2 3  2 3 4 5 ]\n";

	/// Checks that every corner of the faces has the position and the texture coordinates of the same corner of the
	/// original mesh. The x coordinates of the vertices are index + 1.
	template<class Mesh, std::size_t Corners>
	void expect_default_uv(const Mesh& mesh, const std::vector<tpbrt_uint_t>& original,
	  const std::array<std::array<tpbrt_float_t, 2>, Corners>& uv, const std::array<tpbrt_size_t, Corners>& order,
	  const tpbrt_float_t side) {
		ASSERT_EQ(mesh.indices.count, original.size());
		ASSERT_EQ(mesh.uv.count, mesh.p.count);
			for (tpbrt_size_t i = 0u; i < original.size(); ++i) {
				const tpbrt_size_t corner = order[i % Corners];
				const tpbrt_uint_t vertex = mesh.indices.data[i];
				ASSERT_LT(vertex, mesh.p.count);
				EXPECT_EQ(mesh.p.data[vertex].x * side, static_cast<tpbrt_float_t>(original[i - (i % Corners) + corner] + 1u))
				  << i;
				EXPECT_EQ(mesh.uv.data[vertex].x, uv[corner][0]) << i;
				EXPECT_EQ(mesh.uv.data[vertex].y, uv[corner][1]) << i;
			}
	}

	const tpbrt_shape_triangle_mesh_params_t& triangles_of(const test_scene& s) { return s->shapes.shapes[0].as.triangle_mesh; }
} // namespace

TEST(load_options, reversed_meshes_keep_the_default_uv) {
	const std::vector<tpbrt_uint_t> indices { 0u, 1u, 2u, 0u, 2u, 3u };
	constexpr std::array<tpbrt_size_t, 3> Reversed { 0u, 2u, 1u };
	const std::string mesh			   = std::string("Shape \"trianglemesh\" ") + TwoTriangles;

	const tpbrt_load_options_t rhs	   = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const tpbrt_load_options_t reverse = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const test_scene mirrored("WorldBegin\n" + mesh, &rhs);
	const test_scene reversed("WorldBegin\nReverseOrientation\n" + mesh, &reverse);
	ASSERT_TRUE(mirrored.ok()) << mirrored.error();
	ASSERT_TRUE(reversed.ok()) << reversed.error();
	expect_default_uv(triangles_of(mirrored), indices, TriangleUv, Reversed, -1.0f);
	expect_default_uv(triangles_of(reversed), indices, TriangleUv, Reversed, 1.0f);
	// only the vertex 2 is another corner in the second triangle
	EXPECT_EQ(triangles_of(mirrored).p.count, 5u);

	// reversed twice: the default uv stay the ones of the first winding
	const tpbrt_load_options_t both =
	  options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS | TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const test_scene twice("WorldBegin\nReverseOrientation\n" + mesh, &both);
	ASSERT_TRUE(twice.ok()) << twice.error();
	expect_default_uv(triangles_of(twice), indices, TriangleUv, { 0u, 1u, 2u }, -1.0f);
}

TEST(load_options, reversed_meshes_repeat_the_normals_and_tangents_of_vertices) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const std::string vectors = R"( "normal N" [ 1 0 0  2 0 0  3 0 0  4 0 0 ] "vector3 S" [ 1 0 0  2 0 0  3 0 0  4 0 0 ] )";
	const test_scene s("WorldBegin\nShape \"trianglemesh\"" + vectors + TwoTriangles, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& mesh = triangles_of(s);
	ASSERT_EQ(mesh.p.count, 5u);
	ASSERT_EQ(mesh.n.count, mesh.p.count);
	ASSERT_EQ(mesh.s.count, mesh.p.count);
		for (tpbrt_size_t i = 0u; i < mesh.p.count; ++i) {
			EXPECT_EQ(mesh.n.data[i].x, mesh.p.data[i].x) << i;
			EXPECT_EQ(mesh.s.data[i].x, mesh.p.data[i].x) << i;
		}

	// a mesh with "uv" keeps its vertices
	const test_scene with_uv(
	  std::string("WorldBegin\nShape \"trianglemesh\" \"point2 uv\" [ 0 0  1 0  2 0  3 0 ] ") + TwoTriangles, &options
	);
	ASSERT_TRUE(with_uv.ok()) << with_uv.error();
	EXPECT_EQ(triangles_of(with_uv).p.count, 4u);
	EXPECT_EQ(triangles_of(with_uv).uv.data[3].x, 3.0f);
}

// the corners of a triangle without "uv" have different texture coordinates, so their order matters
TEST(load_options, loop_subdivision_keeps_the_corners_of_pbrt) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const test_scene cage(std::string("WorldBegin\n") + Tetrahedron + "\n");
	const test_scene s(std::string("WorldBegin\n") + Tetrahedron + " \"integer levels\" 1\n", &options);
	ASSERT_TRUE(cage.ok()) << cage.error();
	ASSERT_TRUE(s.ok()) << s.error();
	constexpr tpbrt_size_t Corners	 = 3u;
	constexpr tpbrt_size_t Children	 = 4u;
	const tpbrt_uint_array_t faces	 = cage->shapes.shapes[0].as.loop_subdiv.indices;
	const tpbrt_uint_array_t indices = triangles_of(s).indices;
	ASSERT_EQ(indices.count, faces.count * Children);
		for (tpbrt_size_t i = 0u; i < faces.count; ++i) {
			const tpbrt_size_t corner		   = i % Corners;
			const tpbrt_size_t next			   = (corner + 1u) % Corners;
			const tpbrt_uint_t* const children = &indices.data[(i - corner) * Children];
			// the child of every corner has the former vertex at this corner, the middle child has the edges in order
			EXPECT_EQ(children[(corner * Corners) + corner], faces.data[i]) << i;
			const tpbrt_uint_t edge = children[(3u * Corners) + corner];
			EXPECT_EQ(children[(corner * Corners) + next], edge) << i;
			EXPECT_EQ(children[(next * Corners) + corner], edge) << i;
		}
}

TEST(load_options, mirrored_bilinear_meshes_keep_the_default_uv) {
	const std::vector<tpbrt_uint_t> indices { 0u, 1u, 2u, 3u, 2u, 3u, 4u, 5u };
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const test_scene s(std::string("WorldBegin\n") + TwoPatches, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	expect_default_uv(s->shapes.shapes[0].as.bilinear_mesh, indices, PatchUv, { 0u, 2u, 1u, 3u }, -1.0f);
	EXPECT_FALSE(s->shapes.shapes[0].reverse_orientation);
}

// pbrt-v4 ignores "emissionfilename" of a mesh with "uv", so such a mesh gets none and keeps its corners instead
TEST(load_options, mirrored_bilinear_meshes_with_an_emission_image_keep_their_corners) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS);
	const std::string mesh =
	  R"(Shape "bilinearmesh" "string emissionfilename" "e.png" "point3 P" [ 1 0 0  2 0 0  1 1 0  2 1 0 ])";
	const test_scene s("WorldBegin\n" + mesh + "\n" + mesh + " \"normal N\" [ 0 0 1  0 0 1  0 0 1  0 0 1 ]\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
		for (tpbrt_size_t i = 0u; i < 2u; ++i) {
			const tpbrt_shape_bilinear_mesh_params_t& patch = s->shapes.shapes[i].as.bilinear_mesh;
			EXPECT_EQ(patch.uv.count, 0u) << i;
			EXPECT_EQ(patch.p.data[1].x, -2.0f) << i;
			EXPECT_EQ(patch.indices.data[1], 1u) << i;
		}
	EXPECT_TRUE(s->shapes.shapes[0].reverse_orientation) << "keeps the normal of the reversed corners";
	EXPECT_TRUE(s->shapes.shapes[1].reverse_orientation);
	EXPECT_EQ(s->shapes.shapes[1].as.bilinear_mesh.n.data[0].z, -1.0f) << "reverse_orientation turns it back";
}

// endregion

// NOLINTEND(readability-function-cognitive-complexity, readability-magic-numbers)

TEST(load_options, skip_medias) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS);
	// a medium that does not exist is no error either, nothing is looked up
	const test_scene s("MakeNamedMedium \"fog\" \"string type\" \"homogeneous\"\nMediumInterface \"fog\" \"missing\"\n"
					   "Camera \"perspective\"\nWorldBegin\nMediumInterface \"fog\" \"\"\nShape \"sphere\"\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->medias.count, 0u);
	ASSERT_EQ(s->shapes.count, 1u);
	EXPECT_EQ(s->shapes.shapes[0].interior_media_handle.media_idx, TPBRT_MEDIA_IDX_INVALID);
	EXPECT_EQ(s->shapes.shapes[0].exterior_media_handle.media_idx, TPBRT_MEDIA_IDX_INVALID);
	EXPECT_EQ(s->camera.interior_media_handle.media_idx, TPBRT_MEDIA_IDX_INVALID);
}

TEST(load_options, implied_flags_alone_do_not_set_the_flag_implying_them) {
	// TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB contains RESOLVE_BUILTIN_SPECTRA, which alone gives samples
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA);
	const test_scene s("WorldBegin\nLightSource \"point\" \"spectrum I\" \"stdillum-D65\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->lights.lights_sources.lights[0].as.point.i.type, TPBRT_SPECTRUM_TYPE_WAVELENGTHS);

	// TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS contains LOAD_IMAGES, which alone makes no texture images
		if ((tpbrt_supported_load_option_flags() & TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) == 0u) { return; }
	const tpbrt_load_options_t images = options_with(TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES);
	const test_scene t("WorldBegin\n", &images);
	ASSERT_TRUE(t.ok()) << t.error();
	EXPECT_EQ(tpbrt_scene_find_extension(&*t, TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES), nullptr);
	EXPECT_NE(tpbrt_scene_find_extension(&*t, TPBRT_SCENE_EXTENSION_TYPE_IMAGES), nullptr);
}
