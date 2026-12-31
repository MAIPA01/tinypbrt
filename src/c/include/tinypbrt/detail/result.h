#pragma once
#ifndef _TINYPBRT_RESULT_H_
#define _TINYPBRT_RESULT_H_

#include <tinypbrt/detail/fwd.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_error Error
	 * @brief Error of the C API (<tinypbrt/detail/result.h>).
	 * @ingroup tinypbrt_c
	 */

	/**
	 * @brief Result of a function: TPBRT_SUCCESS (0) or one of the TPBRT_ERROR_* codes (like VkResult of Vulkan).
	 * @ingroup tinypbrt_c_error
	 */
	typedef enum tpbrt_result_t {
		/// @brief Success, no error.
		TPBRT_SUCCESS										  = 0,
		/// @brief End of file, used only inside the library: a scene which ends too early is TPBRT_ERROR_UNEXPECTED_END_OF_FILE.
		TPBRT_ERROR_END_OF_FILE								  = 1,
		/// @brief Invalid token.
		TPBRT_ERROR_INVALID_TOKEN							  = 2,
		/// @brief Error while parsing float.
		TPBRT_ERROR_PARSE_FLOAT								  = 3,
		/// @brief Error while parsing int.
		TPBRT_ERROR_PARSE_INT								  = 4,
		/// @brief Error while parsing bool.
		TPBRT_ERROR_PARSE_BOOL								  = 5,
		/// @brief Invalid directive.
		TPBRT_ERROR_INVALID_DIRECTIVE						  = 6,
		/// @brief Invalid string.
		TPBRT_ERROR_INVALID_STRING							  = 7,
		/// @brief Invalid option.
		TPBRT_ERROR_INVALID_OPTION							  = 8,
		/// @brief Invalid coordinate system type.
		TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE				  = 9,
		/// @brief Invalid parameter name.
		TPBRT_ERROR_INVALID_PARAM_NAME						  = 10,
		/// @brief Invalid parameter type.
		TPBRT_ERROR_INVALID_PARAM_TYPE						  = 11,
		/// @brief WorldBegin directive already called.
		TPBRT_ERROR_WORLD_ALREADY_STARTED					  = 12,
		/// @brief Too many AttributeEnd directives called.
		TPBRT_ERROR_TOO_MANY_END_ATTRIBUTES					  = 13,
		/// @brief Invalid object type.
		TPBRT_ERROR_INVALID_OBJECT_TYPE						  = 14,
		/// @brief Unexpected token.
		TPBRT_ERROR_UNEXPECTED_TOKEN						  = 15,
		/// @brief Required parameter is missing.
		TPBRT_ERROR_MISSING_REQUIRED_PARAMETER				  = 16,
		/// @brief Something was not found. For example texture with given name.
		TPBRT_ERROR_NOT_FOUND								  = 17,
		/// @brief Out of memory.
		TPBRT_ERROR_OUT_OF_MEMORY							  = 18,
		/// @brief Provided NULL where it is not allowed.
		TPBRT_ERROR_INVALID_POINTER							  = 19,
		/// @brief Invalid film type.
		TPBRT_ERROR_INVALID_FILM_TYPE						  = 20,
		/// @brief Error while parsing uint.
		TPBRT_ERROR_PARSE_UINT								  = 21,
		/// @brief Invalid color space.
		TPBRT_ERROR_INVALID_COLOR_SPACE						  = 22,
		/// @brief Invalid spectrum builtin.
		TPBRT_ERROR_INVALID_SPECTRUM_BUILTIN				  = 23,
		/// @brief Too many values provided.
		TPBRT_ERROR_TOO_MANY_VALUES							  = 24,
		/// @brief Invalid film sensor.
		TPBRT_ERROR_INVALID_FILM_SENSOR						  = 25,
		/// @brief Invalid camera type.
		TPBRT_ERROR_INVALID_CAMERA_TYPE						  = 26,
		/// @brief Invalid spherical camera mapping.
		TPBRT_ERROR_INVALID_CAMERA_SPHERICAL_MAPPING		  = 27,
		/// @brief Invalid realistic camera aperture builtin.
		TPBRT_ERROR_INVALID_CAMERA_REALISTIC_APERTURE_BUILTIN = 28,
		/// @brief Invalid integrator type.
		TPBRT_ERROR_INVALID_INTEGRATOR_TYPE					  = 29,
		/// @brief Invalid integrator light sampler.
		TPBRT_ERROR_INVALID_INTEGRATOR_LIGHT_SAMPLER		  = 30,
		/// @brief Invalid accelerator type.
		TPBRT_ERROR_INVALID_ACCELERATOR_TYPE				  = 31,
		/// @brief Invalid accelerator bvh split method.
		TPBRT_ERROR_INVALID_ACCELERATOR_BVH_SPLIT_METHOD	  = 32,
		/// @brief Invalid sampler type.
		TPBRT_ERROR_INVALID_SAMPLER_TYPE					  = 33,
		/// @brief Invalid sampler random method.
		TPBRT_ERROR_INVALID_SAMPLER_RANDOM					  = 34,
		/// @brief Invalid light source type.
		TPBRT_ERROR_INVALID_LIGHT_SOURCE_TYPE				  = 35,
		/// @brief Invalid area light type.
		TPBRT_ERROR_INVALID_AREA_LIGHT_TYPE					  = 36,
		/// @brief Invalid texture type.
		TPBRT_ERROR_INVALID_TEXTURE_TYPE					  = 37,
		/// @brief Invalid texture class.
		TPBRT_ERROR_INVALID_TEXTURE_CLASS					  = 38,
		/// @brief Invalid texture wrap.
		TPBRT_ERROR_INVALID_TEXTURE_WRAP					  = 39,
		/// @brief Invalid texture filter.
		TPBRT_ERROR_INVALID_TEXTURE_FILTER					  = 40,
		/// @brief Invalid texture encoding.
		TPBRT_ERROR_INVALID_TEXTURE_ENCODING				  = 41,
		/// @brief Invalid texture mapping.
		TPBRT_ERROR_INVALID_TEXTURE_MAPPING					  = 42,
		/// @brief Duplicate texture name.
		TPBRT_ERROR_DUPLICATE_TEXTURE_NAME					  = 43,
		/// @brief Invalid handle.
		TPBRT_ERROR_INVALID_HANDLE							  = 44,
		/// @brief Invalid material type.
		TPBRT_ERROR_INVALID_MATERIAL_TYPE					  = 45,
		/// @brief Error while parsing string.
		TPBRT_ERROR_PARSE_STRING							  = 46,
		/// @brief Invalid shape type.
		TPBRT_ERROR_INVALID_SHAPE_TYPE						  = 47,
		/// @brief Invalid curve shape basis.
		TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS				  = 48,
		/// @brief Invalid curve shape type.
		TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE				  = 49,
		/// @brief Invalid parameter value.
		TPBRT_ERROR_INVALID_PARAM_VALUE						  = 50,
		/// @brief Invalid media type.
		TPBRT_ERROR_INVALID_MEDIA_TYPE						  = 51,
		/// @brief Provided file not found.
		TPBRT_ERROR_FILE_NOT_FOUND							  = 52,
		/// @brief Duplicate object name.
		TPBRT_ERROR_DUPLICATE_OBJECT_NAME					  = 53,
		/// @brief Invalid filter type.
		TPBRT_ERROR_INVALID_FILTER_TYPE						  = 54,
		/// @brief Wrong texture type.
		TPBRT_ERROR_WRONG_TEXTURE_TYPE						  = 55,
		/// @brief Index out of range.
		TPBRT_ERROR_INDEX_OUT_OF_RANGE						  = 56,
		/// @brief Includes stack overflown.
		TPBRT_ERROR_INCLUDES_STACK_OVERFLOW					  = 57,
		/// @brief Parameter type mismatch.
		TPBRT_ERROR_PARAM_TYPE_MISMATCH						  = 58,
		/// @brief Duplicate material name.
		TPBRT_ERROR_DUPLICATE_MATERIAL_NAME					  = 59,
		/// @brief Duplicate medium name.
		TPBRT_ERROR_DUPLICATE_MEDIUM_NAME					  = 60,
		/// @brief Invalid scattering builtin.
		TPBRT_ERROR_INVALID_SCATTERING_BUILTIN				  = 61,
		/// @brief Invalid load options (unknown flag, too few segments or size smaller than the first two fields).
		TPBRT_ERROR_INVALID_LOAD_OPTIONS					  = 62,
		/// @brief The feature was left out when the library was built (e.g. TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES without
		/// TINYPBRT_ENABLE_LOAD_IMAGES or a .gz file without TINYPBRT_ENABLE_LOAD_GZIP).
		TPBRT_ERROR_FEATURE_DISABLED						  = 63,
		/// @brief An image file has an unsupported format or is damaged.
		TPBRT_ERROR_INVALID_IMAGE							  = 64,
		/// @brief The file ends inside a directive (e.g. an unclosed [ or a missing argument), inside a block (AttributeBegin,
		/// ObjectBegin) or before WorldBegin.
		TPBRT_ERROR_UNEXPECTED_END_OF_FILE					  = 65,
		/// @brief Target of Attribute other than "shape", "light", "material", "medium" and "texture".
		TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET				  = 66,
		/// @brief Parameter not read by its directive (e.g. a wrong name), see
		/// TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS.
		TPBRT_ERROR_UNUSED_PARAMETER						  = 67,
		/// @brief A .gz file is damaged or larger than 2 GB.
		TPBRT_ERROR_INVALID_GZIP							  = 68,
		/// @brief Lowest value.
		TPBRT_RESULT_MIN_NUM								  = TPBRT_SUCCESS,
		/// @brief Highest value.
		TPBRT_RESULT_MAX_NUM								  = TPBRT_ERROR_INVALID_GZIP,
		/// @brief Keeps the enumeration a signed 32-bit integer: every int value is a value of the enumeration in C++ too
		/// (a newer library can add codes).
		TPBRT_RESULT_MIN_ENUM								  = -0x7FFFFFFF - 1,
		/// @brief Keeps the enumeration 32 bits wide.
		TPBRT_RESULT_MAX_ENUM								  = 0x7FFFFFFF,
	} tpbrt_result_t;

	/**
	 * @brief Writes the message of a result code to given buffer. (Preferred buffer size is 128 characters).
	 * @param result Result code.
	 * @param buffer Pointer to buffer in which the message will be stored.
	 * @param buffer_size Size of buffer.
	 * @return Size of actual message.
	 * @ingroup tinypbrt_c_error
	 */
	TPBRT_API tpbrt_size_t tpbrt_get_result_message(tpbrt_result_t result, tpbrt_char_t* buffer, tpbrt_size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif // _TINYPBRT_RESULT_H_
