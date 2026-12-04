#include <pch.hpp>

#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/scene.h>

#include <test_helpers.hpp>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

using namespace tpbrt_test;

namespace {
	tpbrt_load_options_t options_with(const tpbrt_uint_t flags) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		return options;
	}

	struct vec3 {
		double x, y, z;
	};

	vec3 to_vec(const tpbrt_vec3_t& v) { return { v.x, v.y, v.z }; }

	vec3 sub(const vec3 a, const vec3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }

	vec3 cross(const vec3 a, const vec3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }

	double dot(const vec3 a, const vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

	double length(const vec3 a) { return std::sqrt(dot(a, a)); }

	/// Geometric normal of triangle t as pbrt-v4 computes it (cross(p0 - p2, p1 - p2) == cross(p1 - p0, p2 - p0)).
	vec3 face_normal(const tpbrt_shape_triangle_mesh_params_t& m, const std::size_t t) {
		const vec3 p0 = to_vec(m.p.data[m.indices.data[t * 3]]);
		const vec3 p1 = to_vec(m.p.data[m.indices.data[t * 3 + 1]]);
		const vec3 p2 = to_vec(m.p.data[m.indices.data[t * 3 + 2]]);
		return cross(sub(p1, p0), sub(p2, p0));
	}

	vec3 face_center(const tpbrt_shape_triangle_mesh_params_t& m, const std::size_t t) {
		vec3 c { 0, 0, 0 };
			for (std::size_t k = 0; k < 3; ++k) {
				const vec3 p = to_vec(m.p.data[m.indices.data[t * 3 + k]]);
				c			 = { c.x + p.x / 3, c.y + p.y / 3, c.z + p.z / 3 };
			}
		return c;
	}

	/// Every triangle has nonzero area and its geometric normal agrees with the shading normals of its vertices.
	void expect_consistent_mesh(const tpbrt_shape_triangle_mesh_params_t& m) {
		ASSERT_EQ(m.indices.count % 3, 0u);
			for (std::size_t i = 0; i < m.indices.count; ++i) { ASSERT_LT(m.indices.data[i], m.p.count); }
			for (std::size_t t = 0; t < m.indices.count / 3; ++t) {
				const vec3 n = face_normal(m, t);
				EXPECT_GT(length(n), 0.0) << "degenerate triangle " << t;
					for (std::size_t k = 0; k < 3 && m.n.count > 0; ++k) {
						EXPECT_GT(dot(n, to_vec(m.n.data[m.indices.data[t * 3 + k]])), 0.0) << "triangle " << t;
					}
			}
			for (std::size_t v = 0; v < m.n.count; ++v) { EXPECT_NEAR(length(to_vec(m.n.data[v])), 1.0, 1e-5); }
	}
} // namespace

// region VALIDATION
TEST(load_options, null_options_are_the_defaults) {
	const Scene s("WorldBegin\nShape \"sphere\"\n", static_cast<const tpbrt_load_options_t*>(nullptr));
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
}

TEST(load_options, default_options_change_nothing) {
	const tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	const Scene s("WorldBegin\nShape \"sphere\"\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 1 1 0 ]\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
	EXPECT_EQ(s->shapes.shapes[1].type, TPBRT_SHAPE_TYPE_BILINEAR_MESH);
}

TEST(load_options, zeroed_options_without_size_are_rejected) {
	tpbrt_load_options_t options;
	std::memset(&options, 0, sizeof(options));
	const Scene s("WorldBegin\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

TEST(load_options, unknown_flags_are_rejected) {
	const tpbrt_load_options_t options = options_with(1u << 20);
	const Scene s("WorldBegin\n", &options);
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
			const Scene s("WorldBegin\n", &options);
			EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS) << value;
		}

	tpbrt_load_options_t minimal = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH);
	minimal.cylinder_u_segments	 = 3u;
	minimal.cylinder_v_segments	 = 1u;
	const Scene s("WorldBegin\nShape \"cylinder\"\n", &minimal);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].as.triangle_mesh.indices.count, 3u * 6u);
}

TEST(load_options, fields_outside_of_size_are_not_read) {
	// a caller compiled with an older (smaller) structure: everything after size is garbage for the library
	tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	options.size				 = static_cast<tpbrt_uint_t>(offsetof(tpbrt_load_options_t, cylinder_u_segments));
	options.sphere_u_segments	 = 1u; // invalid, but not part of the caller's structure
	const Scene s("WorldBegin\nShape \"sphere\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].as.triangle_mesh.p.count, 33u * 17u) << "default 32 x 16 segments";
}

// endregion

// region QUADRICS
TEST(load_options, sphere_to_triangle_mesh) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	const Scene scene("WorldBegin\nMaterial \"conductor\"\nShape \"sphere\" \"float radius\" 2\n", &options);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_shape_t& shape = scene->shapes.shapes[0];
	ASSERT_EQ(shape.type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
	const tpbrt_material_t* material = nullptr;
	ASSERT_EQ(tpbrt_get_material_by_handle(&scene->materials, shape.material, &material), TPBRT_ERROR_NONE);
	EXPECT_EQ(material->type, TPBRT_MATERIAL_TYPE_CONDUCTOR) << "shape values are kept";

	const tpbrt_shape_triangle_mesh_params_t& m = shape.as.triangle_mesh;
	EXPECT_EQ(m.p.count, 33u * 17u);
	EXPECT_EQ(m.uv.count, m.p.count);
	EXPECT_EQ(m.n.count, m.p.count);
	EXPECT_EQ(m.indices.count, 3u * (2u * 32u * 16u - 2u * 32u)) << "no triangles at the poles";
	expect_consistent_mesh(m);
		for (std::size_t v = 0; v < m.p.count; ++v) {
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
		for (std::size_t t = 0; t < m.indices.count / 3; ++t) {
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
	const Scene s("WorldBegin\nShape \"sphere\" \"float zmin\" -0.5 \"float zmax\" 0.75 \"float phimax\" 90\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 9u * 5u);
	EXPECT_EQ(m.indices.count, 3u * 2u * 8u * 4u) << "no pole, no skipped triangles";
	expect_consistent_mesh(m);
		for (std::size_t v = 0; v < m.p.count; ++v) {
			EXPECT_GE(m.p.data[v].z, -0.5f - 1e-5f);
			EXPECT_LE(m.p.data[v].z, 0.75f + 1e-5f);
			EXPECT_GE(m.p.data[v].x, -1e-5f) << "phi in [0, 90]";
			EXPECT_GE(m.p.data[v].y, -1e-5f) << "phi in [0, 90]";
		}
}

TEST(load_options, cylinder_to_triangle_mesh) {
	tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH);
	options.cylinder_v_segments	 = 2u;
	const Scene s("WorldBegin\nShape \"cylinder\" \"float radius\" 2 \"float zmin\" 3 \"float zmax\" -1\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 33u * 3u);
	EXPECT_EQ(m.indices.count, 3u * 2u * 32u * 2u);
	expect_consistent_mesh(m);
	EXPECT_NEAR(m.p.data[0].z, -1.0f, 1e-6f) << "zmin and zmax sorted like pbrt-v4";
	EXPECT_NEAR(m.p.data[m.p.count - 1].z, 3.0f, 1e-6f);
		for (std::size_t v = 0; v < m.p.count; ++v) { EXPECT_NEAR(std::hypot(m.p.data[v].x, m.p.data[v].y), 2.0, 1e-5); }
		for (std::size_t t = 0; t < m.indices.count / 3; ++t) {
			const vec3 c = face_center(m, t);
			EXPECT_GT(dot(face_normal(m, t), { c.x, c.y, 0 }), 0.0) << "outward";
		}
}

TEST(load_options, disk_to_triangle_mesh) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH);
	const Scene s("WorldBegin\nShape \"disk\" \"float height\" 0.5\nShape \"disk\" \"float innerradius\" 0.25\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();

	const tpbrt_shape_triangle_mesh_params_t& full = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(full.p.count, 33u * 2u);
	EXPECT_EQ(full.indices.count, 3u * 32u) << "one triangle per segment at the center";
	expect_consistent_mesh(full);
		for (std::size_t v = 0; v < full.p.count; ++v) {
			EXPECT_FLOAT_EQ(full.p.data[v].z, 0.5f);
			EXPECT_FLOAT_EQ(full.n.data[v].z, 1.0f);
		}

	const tpbrt_shape_triangle_mesh_params_t& annulus = s->shapes.shapes[1].as.triangle_mesh;
	EXPECT_EQ(annulus.indices.count, 3u * 2u * 32u);
	expect_consistent_mesh(annulus);
		for (std::size_t v = 0; v < annulus.p.count; ++v) {
			const double r = std::hypot(annulus.p.data[v].x, annulus.p.data[v].y);
			EXPECT_GE(r, 0.25 - 1e-6);
			EXPECT_LE(r, 1.0 + 1e-6);
		}
	EXPECT_NEAR(annulus.p.data[0].x, 1.0f, 1e-6f) << "v = 0 is the outer radius";
}

TEST(load_options, zero_size_disk_still_loads) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH);
	const Scene s("WorldBegin\nShape \"disk\" \"float radius\" 0\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
}

TEST(load_options, only_flagged_shapes_are_converted) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH);
	const Scene s("WorldBegin\nShape \"sphere\"\nShape \"disk\"\nShape \"cylinder\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
	EXPECT_EQ(s->shapes.shapes[1].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
	EXPECT_EQ(s->shapes.shapes[2].type, TPBRT_SHAPE_TYPE_CYLINDER);
}

TEST(load_options, shapes_of_objects_are_converted) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH);
	const Scene s("WorldBegin\nObjectBegin \"ball\"\nShape \"sphere\"\nObjectEnd\nObjectInstance \"ball\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->objects.count, 1u);
	ASSERT_EQ(s->objects.objects[0].children.count, 1u);
	EXPECT_EQ(s->objects.objects[0].children.shapes[0].type, TPBRT_SHAPE_TYPE_TRIANGLE_MESH);
}

// endregion

// region BILINEAR_MESH
TEST(load_options, bilinear_patch_without_uv_gets_patch_uvs) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH);
	const Scene s("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0  2 0 0  0 1 0  2 1 1 ]\n", &options);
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
		for (std::size_t t = 0; t < 2; ++t) { EXPECT_GT(face_normal(m, t).z, 0.0); }
}

TEST(load_options, bilinear_mesh_with_uv_shares_vertices) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH);
	/* clang-format off */
	const Scene s("WorldBegin\nShape \"bilinearmesh\" \"point3 P\" [ 0 0 0  1 0 0  2 0 0  0 1 0  1 1 0  2 1 0 ]"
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
	const char* const Tetrahedron = "Shape \"loopsubdiv\" \"point3 P\" [ 1 1 1  1 -1 -1  -1 1 -1  -1 -1 1 ]"
									" \"integer indices\" [ 0 1 2  0 3 1  0 2 3  1 3 2 ]";
	/* clang-format on */
} // namespace

TEST(load_options, loop_subdivision_level_0_moves_to_the_limit_surface) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const Scene s(std::string("WorldBegin\n") + Tetrahedron + " \"integer levels\" 0\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	ASSERT_EQ(m.p.count, 4u);
	EXPECT_EQ(m.indices.count, 12u);
	// valence 3: gamma = 1/5, limit = (1 - 3/5) p + 1/5 (sum of the others) = p / 5 for a tetrahedron around the origin
	EXPECT_NEAR(m.p.data[0].x, 0.2f, 1e-6f);
	EXPECT_NEAR(m.p.data[1].y, -0.2f, 1e-6f);
	expect_consistent_mesh(m);
		for (std::size_t t = 0; t < 4; ++t) { EXPECT_GT(dot(face_normal(m, t), face_center(m, t)), 0.0) << "outward"; }
}

TEST(load_options, loop_subdivision_levels) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const Scene s(std::string("WorldBegin\n") + Tetrahedron + " \"integer levels\" 2\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	// V: 4 -> 4 + 6 = 10 -> 10 + 24 = 34, F: 4 -> 16 -> 64 (closed mesh: V - E + F = 2)
	EXPECT_EQ(m.p.count, 34u);
	EXPECT_EQ(m.indices.count, 3u * 64u);
	EXPECT_EQ(m.uv.count, 0u);
	expect_consistent_mesh(m);
		for (std::size_t t = 0; t < 64; ++t) { EXPECT_GT(dot(face_normal(m, t), face_center(m, t)), 0.0) << "outward"; }
}

TEST(load_options, loop_subdivision_boundary_stays_planar) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const Scene
	  s("WorldBegin\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0  4 0 0  0 4 0 ] \"integer indices\" [ 0 1 2 ] " "\"integer "
																											   "levels\" " "1\n",
		&options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& m = s->shapes.shapes[0].as.triangle_mesh;
	EXPECT_EQ(m.p.count, 6u);
	EXPECT_EQ(m.indices.count, 12u);
		for (std::size_t v = 0; v < m.p.count; ++v) {
			EXPECT_FLOAT_EQ(m.p.data[v].z, 0.0f);
			EXPECT_FLOAT_EQ(m.n.data[v].z, 1.0f);
		}
	expect_consistent_mesh(m);
}

TEST(load_options, loop_subdivision_errors) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION);
	const Scene out_of_range(
	  "WorldBegin\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 ] \"integer indices\" [ 0 1 5 ]\n", &options
	);
	EXPECT_EQ(out_of_range.error(), TPBRT_ERROR_INDEX_OUT_OF_RANGE);

	// three triangles sharing the edge 0-1
	const Scene
	  non_manifold("WorldBegin\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 0 -1 0 0 0 1 ]" " \"integer indices\" [ 0 "
																									  "1 2  1 0 3  0 " "1 4 ]\n",
		&options);
	EXPECT_EQ(non_manifold.error(), TPBRT_ERROR_INVALID_PARAM_VALUE);

	const Scene without_flag(std::string("WorldBegin\n") + Tetrahedron + "\n");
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
	const Scene kept(source);
	ASSERT_TRUE(kept.ok());
	EXPECT_TRUE(kept->shapes.shapes[0].reverse_orientation);
	EXPECT_EQ(kept->shapes.shapes[0].as.triangle_mesh.indices.data[1], 1u);

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const Scene applied(source, &options);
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
	const Scene s("WorldBegin\nAttributeBegin\nReverseOrientation\nShape \"sphere\"\nAttributeEnd\nShape \"sphere\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_shape_triangle_mesh_params_t& inward  = s->shapes.shapes[0].as.triangle_mesh;
	const tpbrt_shape_triangle_mesh_params_t& outward = s->shapes.shapes[1].as.triangle_mesh;
	EXPECT_FALSE(s->shapes.shapes[0].reverse_orientation);
	expect_consistent_mesh(inward);
		for (std::size_t t = 0; t < inward.indices.count / 3; ++t) {
			EXPECT_LT(dot(face_normal(inward, t), face_center(inward, t)), 0.0) << "inward";
			EXPECT_GT(dot(face_normal(outward, t), face_center(outward, t)), 0.0) << "outward";
		}
}

TEST(load_options, reverse_orientation_of_other_shapes_is_kept) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const Scene s("WorldBegin\nReverseOrientation\nShape \"sphere\"\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.shapes[0].type, TPBRT_SHAPE_TYPE_SPHERE);
	EXPECT_TRUE(s->shapes.shapes[0].reverse_orientation);
}

// endregion

TEST(load_options, load_from_file_ex) {
	const TempDir dir;
	const std::string main = dir.write("main.pbrt", "WorldBegin\nInclude \"shapes.pbrt\"\n");
	dir.write("shapes.pbrt", "Shape \"cylinder\"\n");
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH);

	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &options, &scene), TPBRT_ERROR_NONE);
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
} // namespace

TEST(load_options, resolve_file_paths) {
	const TempDir dir;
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
	dir.write("scenes/parts/part.pbrt", "Shape \"plymesh\" \"string filename\" \"meshes/bunny.ply\"\n"
		"Attribute \"shape\" \"string filename\" \"meshes/default.ply\"\nShape \"plymesh\"\n");
	/* clang-format on */
	const std::filesystem::path scenes = std::filesystem::path(dir.path()) / "scenes";

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS);
	tpbrt_scene_t scene;
	ASSERT_EQ(tpbrt_scene_load_from_file_ex(main.c_str(), &options, &scene), TPBRT_ERROR_NONE);

	EXPECT_EQ(to_std(scene.options.mse_reference_image), expected_path(scenes, "ref/reference.exr"));
	EXPECT_EQ(to_std(scene.film.file_name), "out.exr") << "output image is kept as written";
	EXPECT_EQ(to_std(scene.camera.as.realistic.lens_file), expected_path(scenes, "lenses/wide.dat"));
	EXPECT_EQ(scene.camera.as.realistic.aperture.type, TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_BUILTIN) << "builtin, not a file";

	ASSERT_EQ(scene.textures.count, 4u);
	EXPECT_EQ(to_std(scene.textures.textures[0].as.image_map.file_name), expected_path(scenes, "tex/wood.png"));
	EXPECT_EQ(to_std(scene.textures.textures[1].as.image_map.file_name), expected_path(scenes, "tex/array.png"));
	EXPECT_EQ(to_std(scene.textures.textures[2].as.image_map.file_name), expected_path(dir.path(), "shared/up.png"));
	EXPECT_EQ(to_std(scene.textures.textures[3].as.image_map.file_name), "/data/abs.png") << "absolute paths are kept";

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

	ASSERT_EQ(tpbrt_scene_load_from_file(main.c_str(), &scene), TPBRT_ERROR_NONE);
	EXPECT_EQ(to_std(scene.textures.textures[0].as.image_map.file_name), "tex/wood.png") << "without the flag nothing changes";
	tpbrt_scene_free(&scene);
}

TEST(load_options, resolve_file_paths_from_memory_uses_working_directory) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS);
	const Scene relative("WorldBegin\nShape \"plymesh\" \"string filename\" \"a.ply\"\n", &options);
	ASSERT_TRUE(relative.ok()) << relative.error();
	EXPECT_EQ(to_std(relative->shapes.shapes[0].as.ply_mesh.file_name), expected_path(std::filesystem::current_path(), "a.ply"));

	const Scene absolute("WorldBegin\nShape \"plymesh\" \"string filename\" \"meshes\\\\a.ply\"\n", &options, "/scenes/x/..");
	ASSERT_TRUE(absolute.ok()) << absolute.error();
	EXPECT_EQ(to_std(absolute->shapes.shapes[0].as.ply_mesh.file_name), "/scenes/meshes/a.ply")
	  << "both separators are accepted, the result uses the native one";
}

TEST(load_options, array_string_parameters_are_unescaped_once) {
	// "a\\tb" in the file is the string a\tb (backslash, t), not a tab
	const Scene s("WorldBegin\nShape \"plymesh\" \"string filename\" [ \"a\\\\tb.ply\" ]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(to_std(s->shapes.shapes[0].as.ply_mesh.file_name), "a\\tb.ply");
}

// endregion

// region IGNORE_UNKNOWN
TEST(load_options, ignore_unknown_directives) {
	const std::string source =
	  "WorldBegin\nMakeNamedHair \"h\" \"float width\" [ 1 2 ] \"string x\" \"Shape\"\n" "Shape \"sphere\"\nFutureDirective\n";
	const Scene strict(source);
	EXPECT_EQ(strict.error(), TPBRT_ERROR_INVALID_DIRECTIVE);

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES);
	const Scene lenient(source, &options);
	ASSERT_TRUE(lenient.ok()) << lenient.error();
	EXPECT_EQ(lenient->shapes.count, 1u) << "the quoted \"Shape\" argument is not a directive";

	const Scene syntax_error("WorldBegin\n12 Shape \"sphere\"\n", &options);
	EXPECT_EQ(syntax_error.error(), TPBRT_ERROR_INVALID_DIRECTIVE) << "only capitalized words are unknown directives";
}

TEST(load_options, ignore_unknown_parameters) {
	const std::string source = "Option \"vector5 future\" [ 1 2 3 4 5 ]\nWorldBegin\n" "Material \"diffuse\" \"color Kd\" [ 1 0 "
																					   "0 ] \"rgb reflectance\" [ 0 1 0 ]\n";
	const Scene strict(source);
	EXPECT_EQ(strict.error(), TPBRT_ERROR_INVALID_PARAM_TYPE);

	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS);
	const Scene lenient(source, &options);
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
	const char* const SkipScene =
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
	const Scene s(SkipScene);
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
	const Scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->materials.count, 0u);
	EXPECT_EQ(s->textures.count, 2u);
		for (tpbrt_size_t i = 0; i < s->shapes.count; ++i) {
			EXPECT_EQ(s->shapes.shapes[i].material.material_idx, TPBRT_MATERIAL_IDX_INVALID);
		}
}

TEST(load_options, skip_textures) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES);
	const Scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->textures.count, 0u);
	ASSERT_EQ(s->materials.count, 1u);
	EXPECT_TRUE(is_invalid(s->materials.materials[0].as.diffuse.reflectance));
	EXPECT_TRUE(is_invalid(s->shapes.shapes[0].alpha));
	EXPECT_EQ(s->shapes.shapes[0].material.material_idx, 0u) << "materials are kept";
}

TEST(load_options, skip_lights) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS);
	const Scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->lights.lights_sources.count, 0u);
	EXPECT_EQ(s->lights.area_lights.count, 0u);
	ASSERT_EQ(s->shapes.count, 2u);
	EXPECT_EQ(s->shapes.shapes[0].area_light.area_light_idx, TPBRT_AREA_LIGHT_IDX_INVALID);
}

TEST(load_options, skip_shapes) {
	const tpbrt_load_options_t options = options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES);
	const Scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.count, 0u);
	EXPECT_EQ(s->objects.count, 0u);
	EXPECT_EQ(s->instances.count, 0u);
	EXPECT_EQ(s->materials.count, 1u);
	EXPECT_EQ(s->lights.lights_sources.count, 1u);

	// ObjectBegin still opens a scope that ObjectEnd has to close
	const Scene unbalanced("WorldBegin\nObjectBegin \"a\"\nShape \"sphere\"\nAttributeEnd\n", &options);
	EXPECT_FALSE(unbalanced.ok());
}

TEST(load_options, skip_everything) {
	const tpbrt_load_options_t options =
	  options_with(TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS | TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES |
				   TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS | TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES);
	const Scene s(SkipScene, &options);
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(s->shapes.count + s->materials.count + s->textures.count + s->lights.lights_sources.count, 0u);
}

// endregion

TEST(load_options, not_implemented_options_are_rejected) {
	const tpbrt_uint_t not_implemented[] = { TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH,
		TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS,
		TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB, TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS };
		for (const tpbrt_uint_t flag : not_implemented) {
			const tpbrt_load_options_t options = options_with(flag);
			const Scene s("WorldBegin\n", &options);
			EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS) << flag;
		}

	tpbrt_allocator_t allocator {};
	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.allocator			 = &allocator;
	const Scene s("WorldBegin\n", &options);
	EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}
