#include <pch.hpp>

#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/scene.h>

#include <test_helpers.hpp>

#include <cmath>
#include <cstddef>
#include <cstring>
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
	const Scene s(
	  "WorldBegin\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0  4 0 0  0 4 0 ] \"integer indices\" [ 0 1 2 ] " "\"integer levels\" "
																											 "1\n",
	  &options
	);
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
	const Scene non_manifold(
	  "WorldBegin\nShape \"loopsubdiv\" \"point3 P\" [ 0 0 0 1 0 0 0 1 0 0 -1 0 0 0 1 ]" " \"integer indices\" [ 0 1 2  1 0 3  0 "
																						 "1 4 ]\n",
	  &options
	);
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
