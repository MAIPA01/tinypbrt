/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_SHAPE_HPP_
#define _TINYPBRT_SHAPE_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/shape.h>

#include <tinypbrt/detail/cpp/light.hpp>
#include <tinypbrt/detail/cpp/material.hpp>
#include <tinypbrt/detail/cpp/math.hpp>
#include <tinypbrt/detail/cpp/texture.hpp>

#include <array>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_shape Shape
	 * @brief Shape of the C++ wrapper (<tinypbrt/detail/cpp/shape.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_shape_type_t
	 * @ingroup tinypbrt_cpp_shape
	 */
	enum class shape_type : uchar_t {
		/// @copybrief TPBRT_SHAPE_TYPE_BILINEAR_MESH
		BilinearMesh = TPBRT_SHAPE_TYPE_BILINEAR_MESH,
		/// @copybrief TPBRT_SHAPE_TYPE_CURVE
		Curve		 = TPBRT_SHAPE_TYPE_CURVE,
		/// @copybrief TPBRT_SHAPE_TYPE_CYLINDER
		Cylinder	 = TPBRT_SHAPE_TYPE_CYLINDER,
		/// @copybrief TPBRT_SHAPE_TYPE_DISK
		Disk		 = TPBRT_SHAPE_TYPE_DISK,
		/// @copybrief TPBRT_SHAPE_TYPE_SPHERE
		Sphere		 = TPBRT_SHAPE_TYPE_SPHERE,
		/// @copybrief TPBRT_SHAPE_TYPE_TRIANGLE_MESH
		TriangleMesh = TPBRT_SHAPE_TYPE_TRIANGLE_MESH,
		/// @copybrief TPBRT_SHAPE_TYPE_PLY_MESH
		PlyMesh		 = TPBRT_SHAPE_TYPE_PLY_MESH,
		/// @copybrief TPBRT_SHAPE_TYPE_LOOP_SUBDIV
		LoopSubdiv	 = TPBRT_SHAPE_TYPE_LOOP_SUBDIV,
		/// @copybrief TPBRT_SHAPE_TYPE_MIN_NUM
		MinNum		 = TPBRT_SHAPE_TYPE_MIN_NUM,
		/// @copybrief TPBRT_SHAPE_TYPE_MAX_NUM
		MaxNum		 = TPBRT_SHAPE_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts shape_type enum value to string.
	 * @param type Shape type.
	 * @return String value of shape type.
	 * @ingroup tinypbrt_cpp_shape
	 */
	[[nodiscard]] constexpr std::string_view to_string(const shape_type type) noexcept {
		using enum shape_type;
			switch (type) {
			case BilinearMesh: return "bilinearmesh";
			case Curve:		   return "curve";
			case Cylinder:	   return "cylinder";
			case Disk:		   return "disk";
			case Sphere:	   return "sphere";
			case TriangleMesh: return "trianglemesh";
			case PlyMesh:	   return "plymesh";
			case LoopSubdiv:   return "loopsubdiv";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_shape_curve_basis_t
	 * @ingroup tinypbrt_cpp_shape
	 */
	enum class shape_curve_basis : uchar_t {
		/// @copybrief TPBRT_SHAPE_CURVE_BASIS_BEZIER
		Bezier	= TPBRT_SHAPE_CURVE_BASIS_BEZIER,
		/// @copybrief TPBRT_SHAPE_CURVE_BASIS_BSPLINE
		Bspline = TPBRT_SHAPE_CURVE_BASIS_BSPLINE,
		/// @copybrief TPBRT_SHAPE_CURVE_BASIS_MIN_NUM
		MinNum	= TPBRT_SHAPE_CURVE_BASIS_MIN_NUM,
		/// @copybrief TPBRT_SHAPE_CURVE_BASIS_MAX_NUM
		MaxNum	= TPBRT_SHAPE_CURVE_BASIS_MAX_NUM,
	};

	/**
	 * @brief Converts shape_curve_basis enum value to string.
	 * @param basis Shape curve basis.
	 * @return String value of shape curve basis.
	 * @ingroup tinypbrt_cpp_shape
	 */
	[[nodiscard]] constexpr std::string_view to_string(const shape_curve_basis basis) noexcept {
		using enum shape_curve_basis;
			switch (basis) {
			case Bezier:  return "bezier";
			case Bspline: return "bspline";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_shape_curve_degree_t
	 * @ingroup tinypbrt_cpp_shape
	 */
	enum class shape_curve_degree : uchar_t {
		/// @copybrief TPBRT_SHAPE_CURVE_DEGREE_2
		Degree2 = TPBRT_SHAPE_CURVE_DEGREE_2,
		/// @copybrief TPBRT_SHAPE_CURVE_DEGREE_3
		Degree3 = TPBRT_SHAPE_CURVE_DEGREE_3,
		/// @copybrief TPBRT_SHAPE_CURVE_DEGREE_MIN_NUM
		MinNum	= TPBRT_SHAPE_CURVE_DEGREE_MIN_NUM,
		/// @copybrief TPBRT_SHAPE_CURVE_DEGREE_MAX_NUM
		MaxNum	= TPBRT_SHAPE_CURVE_DEGREE_MAX_NUM,
	};

	/**
	 * @brief Converts shape_curve_degree enum value to string.
	 * @param degree Shape curve degree.
	 * @return String value of shape curve degree.
	 * @ingroup tinypbrt_cpp_shape
	 */
	[[nodiscard]] constexpr std::string_view to_string(const shape_curve_degree degree) noexcept {
		using enum shape_curve_degree;
			switch (degree) {
			case Degree2: return "2";
			case Degree3: return "3";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_shape_curve_type_t
	 * @ingroup tinypbrt_cpp_shape
	 */
	enum class shape_curve_type : uchar_t {
		/// @copybrief TPBRT_SHAPE_CURVE_TYPE_FLAT
		Flat	 = TPBRT_SHAPE_CURVE_TYPE_FLAT,
		/// @copybrief TPBRT_SHAPE_CURVE_TYPE_CYLINDER
		Cylinder = TPBRT_SHAPE_CURVE_TYPE_CYLINDER,
		/// @copybrief TPBRT_SHAPE_CURVE_TYPE_RIBBON
		Ribbon	 = TPBRT_SHAPE_CURVE_TYPE_RIBBON,
		/// @copybrief TPBRT_SHAPE_CURVE_TYPE_MIN_NUM
		MinNum	 = TPBRT_SHAPE_CURVE_TYPE_MIN_NUM,
		/// @copybrief TPBRT_SHAPE_CURVE_TYPE_MAX_NUM
		MaxNum	 = TPBRT_SHAPE_CURVE_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts shape_curve_type enum value to string.
	 * @param type Shape curve type.
	 * @return String value of shape curve type.
	 * @ingroup tinypbrt_cpp_shape
	 */
	[[nodiscard]] constexpr std::string_view to_string(const shape_curve_type type) noexcept {
		using enum shape_curve_type;
			switch (type) {
			case Flat:	   return "flat";
			case Cylinder: return "cylinder";
			case Ribbon:   return "ribbon";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_shape_bilinear_mesh_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_bilinear_mesh_params : detail::wrapper<shape_bilinear_mesh_params, tpbrt_shape_bilinear_mesh_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns indices value.
		[[nodiscard]] constexpr uint_array indices() const noexcept { return _native->indices; }

		/// @brief Returns p value.
		[[nodiscard]] constexpr point3_array p() const noexcept { return _native->p; }

		/// @brief Returns n value.
		[[nodiscard]] constexpr normal_array n() const noexcept { return _native->n; }

		/// @brief Returns uv value.
		[[nodiscard]] constexpr point2_array uv() const noexcept { return _native->uv; }

		/// @brief Returns face_indices value.
		[[nodiscard]] constexpr uint_array face_indices() const noexcept { return _native->face_indices; }

		/// @brief Returns emission_file_name value.
		[[nodiscard]] constexpr string emission_file_name() const noexcept { return _native->emission_file_name; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(indices(), p(), n(), uv(), face_indices(), emission_file_name());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_curve_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_curve_params : detail::wrapper<shape_curve_params, tpbrt_shape_curve_params_t> {
		/// @brief Number of control points of a cubic Bezier segment.
		static constexpr size_t BezierPointsCount = 4;

		/// @brief Control points of one cubic Bezier segment (see bezier_segment()), owned by the array.
		using bezier_points_type				  = array<std::array<tpbrt_point3_t, BezierPointsCount>, point3>;

		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns p value.
		[[nodiscard]] constexpr point3_array p() const noexcept { return _native->p; }

		/// @brief Returns n value.
		[[nodiscard]] constexpr normal_array n() const noexcept { return _native->n; }

		/// @brief Returns the number of cubic Bezier segments (tpbrt_shape_curve_segments_count()).
		[[nodiscard]] size_t segments_count() const noexcept { return tpbrt_shape_curve_segments_count(_native); }

		/// @brief Returns the control points of a segment as a cubic Bezier (tpbrt_shape_curve_get_bezier_segment()).
		[[nodiscard]] expected<bezier_points_type> bezier_segment(const size_t segment) const noexcept {
			bezier_points_type::storage_type points {};
				if (const auto res = static_cast<result>(tpbrt_shape_curve_get_bezier_segment(_native, segment, points.data()));
				  res != result::Success) {
					return unexpected(res);
				}
			return bezier_points_type(points);
		}

		/// @brief Returns width value.
		[[nodiscard]] constexpr float_t width() const noexcept { return _native->width; }

		/// @brief Returns width0 value.
		[[nodiscard]] constexpr opt_float width0() const noexcept { return _native->width0; }

		/// @brief Returns width1 value.
		[[nodiscard]] constexpr opt_float width1() const noexcept { return _native->width1; }

		/// @brief Returns split_depth value.
		[[nodiscard]] constexpr uint_t split_depth() const noexcept { return _native->split_depth; }

		/// @brief Returns basis value.
		[[nodiscard]] constexpr shape_curve_basis basis() const noexcept {
			return static_cast<shape_curve_basis>(_native->basis);
		}

		/// @brief Returns degree value.
		[[nodiscard]] constexpr shape_curve_degree degree() const noexcept {
			return static_cast<shape_curve_degree>(_native->degree);
		}

		/// @brief Returns type value.
		[[nodiscard]] constexpr shape_curve_type type() const noexcept { return static_cast<shape_curve_type>(_native->type); }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(p(), n(), width(), width0(), width1(), split_depth(), basis(), degree(), type());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_cylinder_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_cylinder_params : detail::wrapper<shape_cylinder_params, tpbrt_shape_cylinder_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns radius value.
		[[nodiscard]] constexpr float_t radius() const noexcept { return _native->radius; }

		/// @brief Returns z_min value.
		[[nodiscard]] constexpr float_t z_min() const noexcept { return _native->z_min; }

		/// @brief Returns z_max value.
		[[nodiscard]] constexpr float_t z_max() const noexcept { return _native->z_max; }

		/// @brief Returns phi_max value.
		[[nodiscard]] constexpr float_t phi_max() const noexcept { return _native->phi_max; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(radius(), z_min(), z_max(), phi_max()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_disk_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_disk_params : detail::wrapper<shape_disk_params, tpbrt_shape_disk_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns height value.
		[[nodiscard]] constexpr float_t height() const noexcept { return _native->height; }

		/// @brief Returns radius value.
		[[nodiscard]] constexpr float_t radius() const noexcept { return _native->radius; }

		/// @brief Returns inner_radius value.
		[[nodiscard]] constexpr float_t inner_radius() const noexcept { return _native->inner_radius; }

		/// @brief Returns phi_max value.
		[[nodiscard]] constexpr float_t phi_max() const noexcept { return _native->phi_max; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(height(), radius(), inner_radius(), phi_max());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_sphere_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_sphere_params : detail::wrapper<shape_sphere_params, tpbrt_shape_sphere_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns radius value.
		[[nodiscard]] constexpr float_t radius() const noexcept { return _native->radius; }

		/// @brief Returns z_min value.
		[[nodiscard]] constexpr float_t z_min() const noexcept { return _native->z_min; }

		/// @brief Returns z_max value.
		[[nodiscard]] constexpr float_t z_max() const noexcept { return _native->z_max; }

		/// @brief Returns phi_max value.
		[[nodiscard]] constexpr float_t phi_max() const noexcept { return _native->phi_max; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(radius(), z_min(), z_max(), phi_max()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_triangle_mesh_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_triangle_mesh_params : detail::wrapper<shape_triangle_mesh_params, tpbrt_shape_triangle_mesh_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns indices value.
		[[nodiscard]] constexpr uint_array indices() const noexcept { return _native->indices; }

		/// @brief Returns p value.
		[[nodiscard]] constexpr point3_array p() const noexcept { return _native->p; }

		/// @brief Returns n value.
		[[nodiscard]] constexpr normal_array n() const noexcept { return _native->n; }

		/// @brief Returns s value.
		[[nodiscard]] constexpr vec3_array s() const noexcept { return _native->s; }

		/// @brief Returns uv value.
		[[nodiscard]] constexpr point2_array uv() const noexcept { return _native->uv; }

		/// @brief Returns face_indices value.
		[[nodiscard]] constexpr uint_array face_indices() const noexcept { return _native->face_indices; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(indices(), p(), n(), s(), uv(), face_indices());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_ply_mesh_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_ply_mesh_params : detail::wrapper<shape_ply_mesh_params, tpbrt_shape_ply_mesh_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns file_name value.
		[[nodiscard]] constexpr string file_name() const noexcept { return _native->file_name; }

		/// @brief Returns displacement value.
		[[nodiscard]] constexpr texture_handle displacement() const noexcept { return _native->displacement; }

		/// @brief Returns edge_length value.
		[[nodiscard]] constexpr float_t edge_length() const noexcept { return _native->edge_length; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(file_name(), displacement(), edge_length());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_loop_subdiv_params_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape_loop_subdiv_params : detail::wrapper<shape_loop_subdiv_params, tpbrt_shape_loop_subdiv_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns indices value.
		[[nodiscard]] constexpr uint_array indices() const noexcept { return _native->indices; }

		/// @brief Returns p value.
		[[nodiscard]] constexpr point_array p() const noexcept { return _native->p; }

		/// @brief Returns levels value.
		[[nodiscard]] constexpr uint_t levels() const noexcept { return _native->levels; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(indices(), p(), levels()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_shape_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shape
		: detail::wrapper<shape, tpbrt_shape_t>,
		  detail::with_variant<shape, shape_bilinear_mesh_params, shape_curve_params, shape_cylinder_params, shape_disk_params,
			shape_sphere_params, shape_triangle_mesh_params, shape_ply_mesh_params, shape_loop_subdiv_params> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns alpha value.
		[[nodiscard]] constexpr texture_handle alpha() const noexcept { return _native->alpha; }

		/// @brief Returns transform value.
		[[nodiscard]] constexpr transform_animated transform() const noexcept { return _native->transform; }

		/// @brief Returns material value.
		[[nodiscard]] constexpr material_handle material() const noexcept { return _native->material; }

		/// @brief Returns area_light value.
		[[nodiscard]] constexpr area_light_handle area_light() const noexcept { return _native->area_light; }

		/// @brief Returns interior_media_handle value.
		[[nodiscard]] constexpr media_handle interior_media_handle() const noexcept { return _native->interior_media_handle; }

		/// @brief Returns exterior_media_handle value.
		[[nodiscard]] constexpr media_handle exterior_media_handle() const noexcept { return _native->exterior_media_handle; }

		/// @brief Returns reverse_orientation value.
		[[nodiscard]] constexpr bool_t reverse_orientation() const noexcept { return _native->reverse_orientation; }

		/// @brief Returns type value.
		[[nodiscard]] constexpr shape_type type() const noexcept { return static_cast<shape_type>(_native->type); }

		/// @brief Returns true if type is bilinear_mesh.
		[[nodiscard]] constexpr bool_t is_bilinear_mesh() const noexcept { return type() == shape_type::BilinearMesh; }

		/// @brief Returns true if type is curve.
		[[nodiscard]] constexpr bool_t is_curve() const noexcept { return type() == shape_type::Curve; }

		/// @brief Returns true if type is cylinder.
		[[nodiscard]] constexpr bool_t is_cylinder() const noexcept { return type() == shape_type::Cylinder; }

		/// @brief Returns true if type is disk.
		[[nodiscard]] constexpr bool_t is_disk() const noexcept { return type() == shape_type::Disk; }

		/// @brief Returns true if type is sphere.
		[[nodiscard]] constexpr bool_t is_sphere() const noexcept { return type() == shape_type::Sphere; }

		/// @brief Returns true if type is triangle_mesh.
		[[nodiscard]] constexpr bool_t is_triangle_mesh() const noexcept { return type() == shape_type::TriangleMesh; }

		/// @brief Returns true if type is ply_mesh.
		[[nodiscard]] constexpr bool_t is_ply_mesh() const noexcept { return type() == shape_type::PlyMesh; }

		/// @brief Returns true if type is loop_subdiv.
		[[nodiscard]] constexpr bool_t is_loop_subdiv() const noexcept { return type() == shape_type::LoopSubdiv; }

		/// @brief Returns shape parameters as bilinear_mesh.
		[[nodiscard]] constexpr std::optional<shape_bilinear_mesh_params> as_bilinear_mesh() const noexcept {
				if (!is_bilinear_mesh()) { return std::nullopt; }
			return _native->as.bilinear_mesh;
		}

		/// @brief Returns shape parameters as curve.
		[[nodiscard]] constexpr std::optional<shape_curve_params> as_curve() const noexcept {
				if (!is_curve()) { return std::nullopt; }
			return _native->as.curve;
		}

		/// @brief Returns shape parameters as cylinder.
		[[nodiscard]] constexpr std::optional<shape_cylinder_params> as_cylinder() const noexcept {
				if (!is_cylinder()) { return std::nullopt; }
			return _native->as.cylinder;
		}

		/// @brief Returns shape parameters as disk.
		[[nodiscard]] constexpr std::optional<shape_disk_params> as_disk() const noexcept {
				if (!is_disk()) { return std::nullopt; }
			return _native->as.disk;
		}

		/// @brief Returns shape parameters as sphere.
		[[nodiscard]] constexpr std::optional<shape_sphere_params> as_sphere() const noexcept {
				if (!is_sphere()) { return std::nullopt; }
			return _native->as.sphere;
		}

		/// @brief Returns shape parameters as triangle_mesh.
		[[nodiscard]] constexpr std::optional<shape_triangle_mesh_params> as_triangle_mesh() const noexcept {
				if (!is_triangle_mesh()) { return std::nullopt; }
			return _native->as.triangle_mesh;
		}

		/// @brief Returns shape parameters as ply_mesh.
		[[nodiscard]] constexpr std::optional<shape_ply_mesh_params> as_ply_mesh() const noexcept {
				if (!is_ply_mesh()) { return std::nullopt; }
			return _native->as.ply_mesh;
		}

		/// @brief Returns shape parameters as loop_subdiv.
		[[nodiscard]] constexpr std::optional<shape_loop_subdiv_params> as_loop_subdiv() const noexcept {
				if (!is_loop_subdiv()) { return std::nullopt; }
			return _native->as.loop_subdiv;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum shape_type;
				switch (type()) {
				case BilinearMesh: return _native->as.bilinear_mesh;
				case Curve:		   return _native->as.curve;
				case Cylinder:	   return _native->as.cylinder;
				case Disk:		   return _native->as.disk;
				case Sphere:	   return _native->as.sphere;
				case TriangleMesh: return _native->as.triangle_mesh;
				case PlyMesh:	   return _native->as.ply_mesh;
				case LoopSubdiv:   return _native->as.loop_subdiv;
				default:		   break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(alpha(), transform(), material(), area_light(), interior_media_handle(),
			  exterior_media_handle(), type(), reverse_orientation(), to_variant());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_shapes_list_t.
	 * @ingroup tinypbrt_cpp_shape
	 */
	struct shapes_list : array<tpbrt_shapes_list_t, shape, &tpbrt_shapes_list_t::shapes> {
		/// @brief Default array constructor.
		using array::array;
	};
} // namespace tpbrt
#endif // _TINYPBRT_SHAPE_HPP_
