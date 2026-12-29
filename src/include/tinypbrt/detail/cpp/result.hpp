/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_RESULT_HPP_
#define _TINYPBRT_RESULT_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/result.h>

#include <mstd/expected.hpp>

#include <string>
#include <string_view>
#include <type_traits>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_error Error
	 * @brief Error of the C++ wrapper (<tinypbrt/detail/cpp/result.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_result_t
	 * @ingroup tinypbrt_cpp_error
	 */
	// the type of the C enum, so codes of a newer library are not cut
	// NOLINTNEXTLINE(performance-enum-size)
	enum class result : std::underlying_type_t<tpbrt_result_t> {
		/// @copybrief TPBRT_SUCCESS
		Success								  = TPBRT_SUCCESS,
		/// @copybrief TPBRT_ERROR_END_OF_FILE
		EndOfFile							  = TPBRT_ERROR_END_OF_FILE,
		/// @copybrief TPBRT_ERROR_INVALID_TOKEN
		InvalidToken						  = TPBRT_ERROR_INVALID_TOKEN,
		/// @copybrief TPBRT_ERROR_PARSE_FLOAT
		ParseFloat							  = TPBRT_ERROR_PARSE_FLOAT,
		/// @copybrief TPBRT_ERROR_PARSE_INT
		ParseInt							  = TPBRT_ERROR_PARSE_INT,
		/// @copybrief TPBRT_ERROR_PARSE_BOOL
		ParseBool							  = TPBRT_ERROR_PARSE_BOOL,
		/// @copybrief TPBRT_ERROR_INVALID_DIRECTIVE
		InvalidDirective					  = TPBRT_ERROR_INVALID_DIRECTIVE,
		/// @copybrief TPBRT_ERROR_INVALID_STRING
		InvalidString						  = TPBRT_ERROR_INVALID_STRING,
		/// @copybrief TPBRT_ERROR_INVALID_OPTION
		InvalidOption						  = TPBRT_ERROR_INVALID_OPTION,
		/// @copybrief TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE
		InvalidCoordSystemType				  = TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_PARAM_NAME
		InvalidParamName					  = TPBRT_ERROR_INVALID_PARAM_NAME,
		/// @copybrief TPBRT_ERROR_INVALID_PARAM_TYPE
		InvalidParamType					  = TPBRT_ERROR_INVALID_PARAM_TYPE,
		/// @copybrief TPBRT_ERROR_WORLD_ALREADY_STARTED
		WorldAlreadyStarted					  = TPBRT_ERROR_WORLD_ALREADY_STARTED,
		/// @copybrief TPBRT_ERROR_TOO_MANY_END_ATTRIBUTES
		TooManyEndAttributes				  = TPBRT_ERROR_TOO_MANY_END_ATTRIBUTES,
		/// @copybrief TPBRT_ERROR_INVALID_OBJECT_TYPE
		InvalidObjectType					  = TPBRT_ERROR_INVALID_OBJECT_TYPE,
		/// @copybrief TPBRT_ERROR_UNEXPECTED_TOKEN
		UnexpectedToken						  = TPBRT_ERROR_UNEXPECTED_TOKEN,
		/// @copybrief TPBRT_ERROR_MISSING_REQUIRED_PARAMETER
		MissingRequiredParameter			  = TPBRT_ERROR_MISSING_REQUIRED_PARAMETER,
		/// @copybrief TPBRT_ERROR_NOT_FOUND
		NotFound							  = TPBRT_ERROR_NOT_FOUND,
		/// @copybrief TPBRT_ERROR_OUT_OF_MEMORY
		OutOfMemory							  = TPBRT_ERROR_OUT_OF_MEMORY,
		/// @copybrief TPBRT_ERROR_INVALID_POINTER
		InvalidPointer						  = TPBRT_ERROR_INVALID_POINTER,
		/// @copybrief TPBRT_ERROR_INVALID_FILM_TYPE
		InvalidFilmType						  = TPBRT_ERROR_INVALID_FILM_TYPE,
		/// @copybrief TPBRT_ERROR_PARSE_UINT
		ParseUint							  = TPBRT_ERROR_PARSE_UINT,
		/// @copybrief TPBRT_ERROR_INVALID_COLOR_SPACE
		InvalidColorSpace					  = TPBRT_ERROR_INVALID_COLOR_SPACE,
		/// @copybrief TPBRT_ERROR_INVALID_SPECTRUM_BUILTIN
		InvalidSpectrumBuiltin				  = TPBRT_ERROR_INVALID_SPECTRUM_BUILTIN,
		/// @copybrief TPBRT_ERROR_TOO_MANY_VALUES
		TooManyValues						  = TPBRT_ERROR_TOO_MANY_VALUES,
		/// @copybrief TPBRT_ERROR_INVALID_FILM_SENSOR
		InvalidFilmSensor					  = TPBRT_ERROR_INVALID_FILM_SENSOR,
		/// @copybrief TPBRT_ERROR_INVALID_CAMERA_TYPE
		InvalidCameraType					  = TPBRT_ERROR_INVALID_CAMERA_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_CAMERA_SPHERICAL_MAPPING
		InvalidCameraSphericalMapping		  = TPBRT_ERROR_INVALID_CAMERA_SPHERICAL_MAPPING,
		/// @copybrief TPBRT_ERROR_INVALID_CAMERA_REALISTIC_APERTURE_BUILTIN
		InvalidCameraRealisticApertureBuiltin = TPBRT_ERROR_INVALID_CAMERA_REALISTIC_APERTURE_BUILTIN,
		/// @copybrief TPBRT_ERROR_INVALID_INTEGRATOR_TYPE
		InvalidIntegratorType				  = TPBRT_ERROR_INVALID_INTEGRATOR_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_INTEGRATOR_LIGHT_SAMPLER
		InvalidIntegratorLightSampler		  = TPBRT_ERROR_INVALID_INTEGRATOR_LIGHT_SAMPLER,
		/// @copybrief TPBRT_ERROR_INVALID_ACCELERATOR_TYPE
		InvalidAcceleratorType				  = TPBRT_ERROR_INVALID_ACCELERATOR_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_ACCELERATOR_BVH_SPLIT_METHOD
		InvalidAcceleratorBvhSplitMethod	  = TPBRT_ERROR_INVALID_ACCELERATOR_BVH_SPLIT_METHOD,
		/// @copybrief TPBRT_ERROR_INVALID_SAMPLER_TYPE
		InvalidSamplerType					  = TPBRT_ERROR_INVALID_SAMPLER_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_SAMPLER_RANDOM
		InvalidSamplerRandom				  = TPBRT_ERROR_INVALID_SAMPLER_RANDOM,
		/// @copybrief TPBRT_ERROR_INVALID_LIGHT_SOURCE_TYPE
		InvalidLightSourceType				  = TPBRT_ERROR_INVALID_LIGHT_SOURCE_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_AREA_LIGHT_TYPE
		InvalidAreaLightType				  = TPBRT_ERROR_INVALID_AREA_LIGHT_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_TEXTURE_TYPE
		InvalidTextureType					  = TPBRT_ERROR_INVALID_TEXTURE_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_TEXTURE_CLASS
		InvalidTextureClass					  = TPBRT_ERROR_INVALID_TEXTURE_CLASS,
		/// @copybrief TPBRT_ERROR_INVALID_TEXTURE_WRAP
		InvalidTextureWrap					  = TPBRT_ERROR_INVALID_TEXTURE_WRAP,
		/// @copybrief TPBRT_ERROR_INVALID_TEXTURE_FILTER
		InvalidTextureFilter				  = TPBRT_ERROR_INVALID_TEXTURE_FILTER,
		/// @copybrief TPBRT_ERROR_INVALID_TEXTURE_ENCODING
		InvalidTextureEncoding				  = TPBRT_ERROR_INVALID_TEXTURE_ENCODING,
		/// @copybrief TPBRT_ERROR_INVALID_TEXTURE_MAPPING
		InvalidTextureMapping				  = TPBRT_ERROR_INVALID_TEXTURE_MAPPING,
		/// @copybrief TPBRT_ERROR_DUPLICATE_TEXTURE_NAME
		DuplicateTextureName				  = TPBRT_ERROR_DUPLICATE_TEXTURE_NAME,
		/// @copybrief TPBRT_ERROR_INVALID_HANDLE
		InvalidHandle						  = TPBRT_ERROR_INVALID_HANDLE,
		/// @copybrief TPBRT_ERROR_INVALID_MATERIAL_TYPE
		InvalidMaterialType					  = TPBRT_ERROR_INVALID_MATERIAL_TYPE,
		/// @copybrief TPBRT_ERROR_PARSE_STRING
		ParseString							  = TPBRT_ERROR_PARSE_STRING,
		/// @copybrief TPBRT_ERROR_INVALID_SHAPE_TYPE
		InvalidShapeType					  = TPBRT_ERROR_INVALID_SHAPE_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS
		InvalidShapeCurveBasis				  = TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS,
		/// @copybrief TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE
		InvalidShapeCurveType				  = TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE,
		/// @copybrief TPBRT_ERROR_INVALID_PARAM_VALUE
		InvalidParamValue					  = TPBRT_ERROR_INVALID_PARAM_VALUE,
		/// @copybrief TPBRT_ERROR_INVALID_MEDIA_TYPE
		InvalidMediaType					  = TPBRT_ERROR_INVALID_MEDIA_TYPE,
		/// @copybrief TPBRT_ERROR_FILE_NOT_FOUND
		FileNotFound						  = TPBRT_ERROR_FILE_NOT_FOUND,
		/// @copybrief TPBRT_ERROR_DUPLICATE_OBJECT_NAME
		DuplicateObjectName					  = TPBRT_ERROR_DUPLICATE_OBJECT_NAME,
		/// @copybrief TPBRT_ERROR_INVALID_FILTER_TYPE
		InvalidFilterType					  = TPBRT_ERROR_INVALID_FILTER_TYPE,
		/// @copybrief TPBRT_ERROR_WRONG_TEXTURE_TYPE
		WrongTextureType					  = TPBRT_ERROR_WRONG_TEXTURE_TYPE,
		/// @copybrief TPBRT_ERROR_INDEX_OUT_OF_RANGE
		IndexOutOfRange						  = TPBRT_ERROR_INDEX_OUT_OF_RANGE,
		/// @copybrief TPBRT_ERROR_INCLUDES_STACK_OVERFLOW
		IncludesStackOverflow				  = TPBRT_ERROR_INCLUDES_STACK_OVERFLOW,
		/// @copybrief TPBRT_ERROR_PARAM_TYPE_MISMATCH
		ParamTypeMismatch					  = TPBRT_ERROR_PARAM_TYPE_MISMATCH,
		/// @copybrief TPBRT_ERROR_DUPLICATE_MATERIAL_NAME
		DuplicateMaterialName				  = TPBRT_ERROR_DUPLICATE_MATERIAL_NAME,
		/// @copybrief TPBRT_ERROR_DUPLICATE_MEDIUM_NAME
		DuplicateMediumName					  = TPBRT_ERROR_DUPLICATE_MEDIUM_NAME,
		/// @copybrief TPBRT_ERROR_INVALID_SCATTERING_BUILTIN
		InvalidScatteringBuiltin			  = TPBRT_ERROR_INVALID_SCATTERING_BUILTIN,
		/// @copybrief TPBRT_ERROR_INVALID_LOAD_OPTIONS
		InvalidLoadOptions					  = TPBRT_ERROR_INVALID_LOAD_OPTIONS,
		/// @copybrief TPBRT_ERROR_FEATURE_DISABLED
		FeatureDisabled						  = TPBRT_ERROR_FEATURE_DISABLED,
		/// @copybrief TPBRT_ERROR_INVALID_IMAGE
		InvalidImage						  = TPBRT_ERROR_INVALID_IMAGE,
		/// @copybrief TPBRT_ERROR_UNEXPECTED_END_OF_FILE
		UnexpectedEndOfFile					  = TPBRT_ERROR_UNEXPECTED_END_OF_FILE,
		/// @copybrief TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET
		InvalidAttributeTarget				  = TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET,
		/// @copybrief TPBRT_ERROR_UNUSED_PARAMETER
		UnusedParameter						  = TPBRT_ERROR_UNUSED_PARAMETER,
		/// @copybrief TPBRT_ERROR_INVALID_GZIP
		InvalidGzip							  = TPBRT_ERROR_INVALID_GZIP,
		/// @copybrief TPBRT_RESULT_MIN_NUM
		MinNum								  = TPBRT_RESULT_MIN_NUM,
		/// @copybrief TPBRT_RESULT_MAX_NUM
		MaxNum								  = TPBRT_RESULT_MAX_NUM,
	};

	/**
	 * @brief Writes the message of a result code to given buffer.
	 * @param result_code Result code.
	 * @param buffer Pointer to buffer in which the message will be stored.
	 * @param buffer_size Size of buffer.
	 * @return Size of actual message.
	 * @ingroup tinypbrt_cpp_error
	 */
	[[nodiscard]] inline size_t get_result_message(const result result_code, char_t* const buffer,
	  const size_t buffer_size) noexcept {
		return tpbrt_get_result_message(static_cast<tpbrt_result_t>(result_code), buffer, buffer_size);
	}

	/**
	 * @brief Returns the message of a result code (tpbrt_get_result_message()).
	 * @param result_code Result code.
	 * @return String with the message ("Unknown result" for a value without a name).
	 * @ingroup tinypbrt_cpp_error
	 */
	[[nodiscard]] inline std::string get_result_message(const result result_code) {
		constexpr size_t BufferSize = 256;
		char_t buffer[BufferSize];

		const size_t count = get_result_message(result_code, buffer, BufferSize);
		return std::string { buffer, count };
	}

	/**
	 * @brief Converts result enum value to string (the name of the value, get_result_message() gives the message).
	 * @param result_code Result code.
	 * @return Name of the value, "UNKNOWN" for a value without a name.
	 * @ingroup tinypbrt_cpp_error
	 */
	[[nodiscard]] constexpr std::string_view to_string(const result result_code) noexcept {
		using enum result;
			switch (result_code) {
			case Success:								return "Success";
			case EndOfFile:								return "EndOfFile";
			case InvalidToken:							return "InvalidToken";
			case ParseFloat:							return "ParseFloat";
			case ParseInt:								return "ParseInt";
			case ParseBool:								return "ParseBool";
			case InvalidDirective:						return "InvalidDirective";
			case InvalidString:							return "InvalidString";
			case InvalidOption:							return "InvalidOption";
			case InvalidCoordSystemType:				return "InvalidCoordSystemType";
			case InvalidParamName:						return "InvalidParamName";
			case InvalidParamType:						return "InvalidParamType";
			case WorldAlreadyStarted:					return "WorldAlreadyStarted";
			case TooManyEndAttributes:					return "TooManyEndAttributes";
			case InvalidObjectType:						return "InvalidObjectType";
			case UnexpectedToken:						return "UnexpectedToken";
			case MissingRequiredParameter:				return "MissingRequiredParameter";
			case NotFound:								return "NotFound";
			case OutOfMemory:							return "OutOfMemory";
			case InvalidPointer:						return "InvalidPointer";
			case InvalidFilmType:						return "InvalidFilmType";
			case ParseUint:								return "ParseUint";
			case InvalidColorSpace:						return "InvalidColorSpace";
			case InvalidSpectrumBuiltin:				return "InvalidSpectrumBuiltin";
			case TooManyValues:							return "TooManyValues";
			case InvalidFilmSensor:						return "InvalidFilmSensor";
			case InvalidCameraType:						return "InvalidCameraType";
			case InvalidCameraSphericalMapping:			return "InvalidCameraSphericalMapping";
			case InvalidCameraRealisticApertureBuiltin: return "InvalidCameraRealisticApertureBuiltin";
			case InvalidIntegratorType:					return "InvalidIntegratorType";
			case InvalidIntegratorLightSampler:			return "InvalidIntegratorLightSampler";
			case InvalidAcceleratorType:				return "InvalidAcceleratorType";
			case InvalidAcceleratorBvhSplitMethod:		return "InvalidAcceleratorBvhSplitMethod";
			case InvalidSamplerType:					return "InvalidSamplerType";
			case InvalidSamplerRandom:					return "InvalidSamplerRandom";
			case InvalidLightSourceType:				return "InvalidLightSourceType";
			case InvalidAreaLightType:					return "InvalidAreaLightType";
			case InvalidTextureType:					return "InvalidTextureType";
			case InvalidTextureClass:					return "InvalidTextureClass";
			case InvalidTextureWrap:					return "InvalidTextureWrap";
			case InvalidTextureFilter:					return "InvalidTextureFilter";
			case InvalidTextureEncoding:				return "InvalidTextureEncoding";
			case InvalidTextureMapping:					return "InvalidTextureMapping";
			case DuplicateTextureName:					return "DuplicateTextureName";
			case InvalidHandle:							return "InvalidHandle";
			case InvalidMaterialType:					return "InvalidMaterialType";
			case ParseString:							return "ParseString";
			case InvalidShapeType:						return "InvalidShapeType";
			case InvalidShapeCurveBasis:				return "InvalidShapeCurveBasis";
			case InvalidShapeCurveType:					return "InvalidShapeCurveType";
			case InvalidParamValue:						return "InvalidParamValue";
			case InvalidMediaType:						return "InvalidMediaType";
			case FileNotFound:							return "FileNotFound";
			case DuplicateObjectName:					return "DuplicateObjectName";
			case InvalidFilterType:						return "InvalidFilterType";
			case WrongTextureType:						return "WrongTextureType";
			case IndexOutOfRange:						return "IndexOutOfRange";
			case IncludesStackOverflow:					return "IncludesStackOverflow";
			case ParamTypeMismatch:						return "ParamTypeMismatch";
			case DuplicateMaterialName:					return "DuplicateMaterialName";
			case DuplicateMediumName:					return "DuplicateMediumName";
			case InvalidScatteringBuiltin:				return "InvalidScatteringBuiltin";
			case InvalidLoadOptions:					return "InvalidLoadOptions";
			case FeatureDisabled:						return "FeatureDisabled";
			case InvalidImage:							return "InvalidImage";
			case UnexpectedEndOfFile:					return "UnexpectedEndOfFile";
			case InvalidAttributeTarget:				return "InvalidAttributeTarget";
			case UnusedParameter:						return "UnusedParameter";
			case InvalidGzip:							return "InvalidGzip";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief Makes result formattable with {fmt}: a failed assert of an expected without a value has the name of the error.
	 * @param result_code Result code.
	 * @return Name of the value (to_string()).
	 * @ingroup tinypbrt_cpp_error
	 */
	[[nodiscard]] constexpr std::string_view format_as(const result result_code) noexcept { return to_string(result_code); }

	/**
	 * @brief Value of an operation or the error code: mstd::expected (the interface of std::expected of C++23, nothing is
	 * thrown, access to a value or an error which is not there is a failed mstd_assert).
	 * @tparam T Type of value returned on success (void when there is only success).
	 * @ingroup tinypbrt_cpp_error
	 */
	template<class T>
	using expected	 = mstd::expected<T, result>;

	/**
	 * @brief Error code for tpbrt::expected: `return tpbrt::unexpected(tpbrt::result::NotFound);`.
	 * @ingroup tinypbrt_cpp_error
	 */
	using unexpected = mstd::unexpected<result>;
} // namespace tpbrt
#endif // _TINYPBRT_RESULT_HPP_
