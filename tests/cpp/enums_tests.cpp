// Enums: every C++ enum has the values of the C enum (also MinNum and MaxNum), to_string() of every value, the names the
// C parser accepts, All of the flags and MinNum and MaxNum of the other enums.
#include <cpp_test_helpers.hpp>

extern "C" {
#include <tinypbrt/detail/accelerator_internal.h>
#include <tinypbrt/detail/camera_internal.h>
#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/coord_internal.h>
#include <tinypbrt/detail/film_internal.h>
#include <tinypbrt/detail/filter_internal.h>
#include <tinypbrt/detail/integrator_internal.h>
#include <tinypbrt/detail/light_internal.h>
#include <tinypbrt/detail/material_internal.h>
#include <tinypbrt/detail/media_internal.h>
#include <tinypbrt/detail/sampler_internal.h>
#include <tinypbrt/detail/scattering_internal.h>
#include <tinypbrt/detail/shape_internal.h>
#include <tinypbrt/detail/texture_internal.h>
}

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string_view>
#include <type_traits>

namespace {
	// a constant expression in every standard
	static_assert(tpbrt::to_string(tpbrt::camera_type::Perspective) == "perspective");
	static_assert(tpbrt::to_string(tpbrt::result::NotFound) == "NotFound");
	static_assert(tpbrt::to_string(tpbrt::load_option_flag::None) == "None");

	// codes and extensions of a newer library have the same value in C and in C++
	static_assert(std::is_same_v<std::underlying_type_t<tpbrt::result>, std::underlying_type_t<tpbrt_result_t>>);
	static_assert(std::is_same_v<std::underlying_type_t<tpbrt::warning>, std::underlying_type_t<tpbrt_warning_t>>);
	static_assert(
	  std::is_same_v<std::underlying_type_t<tpbrt::scene_extension_type>, std::underlying_type_t<tpbrt_scene_extension_type_t>>
	);

	/// @brief True when the value has a name.
	template<class Enum>
	[[nodiscard]] constexpr bool has_name(const std::int64_t value) {
		// values out of range are tested too
		// NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
		return tpbrt::to_string(static_cast<Enum>(value)) != "UNKNOWN";
	}

	/// @brief C++ enum, C enum, the lowest and the highest value of the C enum.
	template<class CppEnum, class CEnum, CEnum CMinNum, CEnum CMaxNum>
	struct enum_pair {
		using cpp_type				  = CppEnum;
		using c_type				  = CEnum;

		static constexpr CEnum MinNum = CMinNum;
		static constexpr CEnum MaxNum = CMaxNum;
	};

#define TPBRT_TEST_ENUM(CPP, C, PREFIX) enum_pair<tpbrt::CPP, C, PREFIX##_MIN_NUM, PREFIX##_MAX_NUM>

	template<class Pair>
	class enumeration_tests : public ::testing::Test {};

	using enumerations = ::testing::Types<TPBRT_TEST_ENUM(accelerator_type, tpbrt_accelerator_type_t, TPBRT_ACCELERATOR_TYPE),
	  TPBRT_TEST_ENUM(accelerator_bvh_split_method, tpbrt_accelerator_bvh_split_method_t, TPBRT_ACCELERATOR_BVH_SPLIT_METHOD),
	  TPBRT_TEST_ENUM(camera_type, tpbrt_camera_type_t, TPBRT_CAMERA_TYPE),
	  TPBRT_TEST_ENUM(camera_spherical_mapping, tpbrt_camera_spherical_mapping_t, TPBRT_CAMERA_SPHERICAL_MAPPING),
	  TPBRT_TEST_ENUM(camera_realistic_aperture_type, tpbrt_camera_realistic_aperture_type_t,
		TPBRT_CAMERA_REALISTIC_APERTURE_TYPE),
	  TPBRT_TEST_ENUM(camera_realistic_aperture_builtin, tpbrt_camera_realistic_aperture_builtin_t,
		TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN),
	  TPBRT_TEST_ENUM(color_space, tpbrt_color_space_t, TPBRT_COLOR_SPACE),
	  TPBRT_TEST_ENUM(spectrum_type, tpbrt_spectrum_type_t, TPBRT_SPECTRUM_TYPE),
	  TPBRT_TEST_ENUM(spectrum_builtin, tpbrt_spectrum_builtin_t, TPBRT_SPECTRUM_BUILTIN),
	  TPBRT_TEST_ENUM(coord_system_type, tpbrt_coord_system_type_t, TPBRT_COORD_SYSTEM_TYPE),
	  TPBRT_TEST_ENUM(scene_extension_type, tpbrt_scene_extension_type_t, TPBRT_SCENE_EXTENSION_TYPE),
	  TPBRT_TEST_ENUM(film_type, tpbrt_film_type_t, TPBRT_FILM_TYPE),
	  TPBRT_TEST_ENUM(film_sensor, tpbrt_film_sensor_t, TPBRT_FILM_SENSOR),
	  TPBRT_TEST_ENUM(filter_type, tpbrt_filter_type_t, TPBRT_FILTER_TYPE),
	  TPBRT_TEST_ENUM(image_format, tpbrt_image_format_t, TPBRT_IMAGE_FORMAT),
	  TPBRT_TEST_ENUM(image_channels, tpbrt_image_channels_t, TPBRT_IMAGE_CHANNELS),
	  TPBRT_TEST_ENUM(integrator_type, tpbrt_integrator_type_t, TPBRT_INTEGRATOR_TYPE),
	  TPBRT_TEST_ENUM(integrator_light_sampler, tpbrt_integrator_light_sampler_t, TPBRT_INTEGRATOR_LIGHT_SAMPLER),
	  TPBRT_TEST_ENUM(light_source_type, tpbrt_light_source_type_t, TPBRT_LIGHT_SOURCE_TYPE),
	  TPBRT_TEST_ENUM(area_light_type, tpbrt_area_light_type_t, TPBRT_AREA_LIGHT_TYPE),
	  TPBRT_TEST_ENUM(material_type, tpbrt_material_type_t, TPBRT_MATERIAL_TYPE),
	  TPBRT_TEST_ENUM(material_bump_map_type, tpbrt_material_bump_map_type_t, TPBRT_MATERIAL_BUMP_MAP_TYPE),
	  TPBRT_TEST_ENUM(material_conductor_value_type, tpbrt_material_conductor_value_type_t, TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE),
	  TPBRT_TEST_ENUM(material_subsurface_scattering_value, tpbrt_material_subsurface_scattering_value_t,
		TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE),
	  TPBRT_TEST_ENUM(media_type, tpbrt_media_type_t, TPBRT_MEDIA_TYPE),
	  TPBRT_TEST_ENUM(media_scattering_value, tpbrt_media_scattering_value_t, TPBRT_MEDIA_SCATTERING_VALUE),
	  TPBRT_TEST_ENUM(result, tpbrt_result_t, TPBRT_RESULT),
	  TPBRT_TEST_ENUM(sampler_type, tpbrt_sampler_type_t, TPBRT_SAMPLER_TYPE),
	  TPBRT_TEST_ENUM(sampler_random, tpbrt_sampler_random_t, TPBRT_SAMPLER_RANDOM),
	  TPBRT_TEST_ENUM(scattering_builtin, tpbrt_scattering_builtin_t, TPBRT_SCATTERING_BUILTIN),
	  TPBRT_TEST_ENUM(shape_type, tpbrt_shape_type_t, TPBRT_SHAPE_TYPE),
	  TPBRT_TEST_ENUM(shape_curve_basis, tpbrt_shape_curve_basis_t, TPBRT_SHAPE_CURVE_BASIS),
	  TPBRT_TEST_ENUM(shape_curve_degree, tpbrt_shape_curve_degree_t, TPBRT_SHAPE_CURVE_DEGREE),
	  TPBRT_TEST_ENUM(shape_curve_type, tpbrt_shape_curve_type_t, TPBRT_SHAPE_CURVE_TYPE),
	  TPBRT_TEST_ENUM(texture_handle_value_type, tpbrt_texture_handle_value_type_t, TPBRT_TEXTURE_HANDLE_VALUE_TYPE),
	  TPBRT_TEST_ENUM(texture_type, tpbrt_texture_type_t, TPBRT_TEXTURE_TYPE),
	  TPBRT_TEST_ENUM(texture_class, tpbrt_texture_class_t, TPBRT_TEXTURE_CLASS),
	  TPBRT_TEST_ENUM(texture_wrap, tpbrt_texture_wrap_t, TPBRT_TEXTURE_WRAP),
	  TPBRT_TEST_ENUM(texture_filter, tpbrt_texture_filter_t, TPBRT_TEXTURE_FILTER),
	  TPBRT_TEST_ENUM(texture_encoding, tpbrt_texture_encoding_t, TPBRT_TEXTURE_ENCODING),
	  TPBRT_TEST_ENUM(texture_mapping, tpbrt_texture_mapping_t, TPBRT_TEXTURE_MAPPING),
	  TPBRT_TEST_ENUM(warning, tpbrt_warning_t, TPBRT_WARNING)>;

#undef TPBRT_TEST_ENUM

	TYPED_TEST_SUITE(enumeration_tests, enumerations, ::testing::internal::DefaultNameGenerator);

	TYPED_TEST(enumeration_tests, min_and_max_are_the_values_of_the_c_enum) {
		using cpp_type = typename TypeParam::cpp_type;
		EXPECT_EQ(static_cast<std::int64_t>(cpp_type::MinNum), static_cast<std::int64_t>(TypeParam::MinNum));
		EXPECT_EQ(static_cast<std::int64_t>(cpp_type::MaxNum), static_cast<std::int64_t>(TypeParam::MaxNum));
	}

	TYPED_TEST(enumeration_tests, min_and_max_are_the_first_and_the_last_value_with_a_name) {
		using cpp_type			 = typename TypeParam::cpp_type;
		constexpr auto First	 = static_cast<std::int64_t>(cpp_type::MinNum);
		constexpr auto Last		 = static_cast<std::int64_t>(cpp_type::MaxNum);
		constexpr auto Margin	 = std::int64_t { 256 }; // every value of the enums of one byte
		using limits			 = std::numeric_limits<std::underlying_type_t<cpp_type>>;
		constexpr auto Lowest	 = static_cast<std::int64_t>(limits::min());
		constexpr auto Highest	 = static_cast<std::int64_t>(limits::max());
		std::int64_t lowest		 = std::numeric_limits<std::int64_t>::max();
		std::int64_t highest	 = std::numeric_limits<std::int64_t>::min();
		std::int64_t names_count = 0;
			for (std::int64_t value = std::max(First - Margin, Lowest); value <= std::min(Last + Margin, Highest); ++value) {
					if (has_name<cpp_type>(value)) {
						lowest	= std::min(lowest, value);
						highest = std::max(highest, value);
						++names_count;
					}
			}
		EXPECT_EQ(lowest, First);
		EXPECT_EQ(highest, Last);
		// the values of the enums have no gaps, enum_range goes over all of them
		EXPECT_EQ(names_count, Last - First + 1);
		EXPECT_EQ(static_cast<std::int64_t>(mstd::enum_size<cpp_type>()), names_count);
	}

	TYPED_TEST(enumeration_tests, every_value_has_a_name) {
		using cpp_type		  = typename TypeParam::cpp_type;
		std::int64_t expected = static_cast<std::int64_t>(cpp_type::MinNum);
			for (const auto value : mstd::enum_range<cpp_type>) {
				EXPECT_EQ(static_cast<std::int64_t>(value), expected++);
				EXPECT_NE(tpbrt::to_string(value), "UNKNOWN");
			}
	}

	TEST(cpp_enums, load_option_flags_all_has_every_named_bit) {
		using value_type	 = tpbrt::load_option_flags_t;
		constexpr int Digits = std::numeric_limits<value_type>::digits;
		const auto flag		 = [](const int bit) -> value_type { return value_type { 1 } << static_cast<unsigned>(bit); };
		const tpbrt::load_option_flags all(tpbrt::load_option_flag::All);
		EXPECT_EQ(tpbrt::to_string(tpbrt::load_option_flag::None), "None");
		EXPECT_EQ(tpbrt::to_string(tpbrt::load_option_flag::All), "All");
		EXPECT_EQ(static_cast<value_type>(tpbrt::load_option_flag::All), static_cast<value_type>(TPBRT_LOAD_OPTION_FLAG_ALL));
			for (int bit = 0; bit != Digits; ++bit) {
				bool named = has_name<tpbrt::load_option_flag>(flag(bit));
					// some flags are up to three bits, e.g. ConvertSpectraToRgb has the bits of ResolveBuiltinSpectra and
					// LoadWavelengthsFiles too
					for (int other = 0; other != Digits && !named; ++other) {
							for (int third = other; third != Digits && !named; ++third) {
								named = has_name<tpbrt::load_option_flag>(flag(bit) | flag(other) | flag(third));
							}
					}
				EXPECT_EQ(all.contains(static_cast<tpbrt::load_option_flag>(flag(bit))), named) << "bit " << bit;
			}
	}

	TEST(cpp_enums, values_without_a_name_are_unknown) {
		EXPECT_EQ(tpbrt::to_string(static_cast<tpbrt::shape_type>(200)), "UNKNOWN");
		EXPECT_EQ(tpbrt::to_string(tpbrt::shape_type::MinNum), "bilinearmesh") << "the name of the value, not of MinNum";
		EXPECT_EQ(tpbrt::to_string(tpbrt::shape_type::MaxNum), "loopsubdiv");
		EXPECT_EQ(tpbrt::to_string(tpbrt::texture_encoding::Srgb), "sRGB");
		EXPECT_EQ(tpbrt::to_string(tpbrt::shape_curve_degree::Degree3), "3");
		EXPECT_EQ(tpbrt::to_string(static_cast<tpbrt::shape_curve_degree>(0)), "UNKNOWN");
	}

	/// @brief Expects a CamelCase name: a big letter, no separators.
	template<class Enum>
	void expect_camel_case(const Enum value) {
		const std::string_view name = tpbrt::to_string(value);
		ASSERT_FALSE(name.empty());
		EXPECT_TRUE(name.front() >= 'A' && name.front() <= 'Z') << name;
		EXPECT_EQ(name.find_first_of("_- "), std::string_view::npos) << name;
	}

	/// @brief Expects a CamelCase name of every value of the enums.
	template<class... Enums>
	void expect_camel_case_enums() {
		const auto expect_enum = []<class Enum>(const std::type_identity<Enum> /*enum_type*/) {
			for (const auto value : mstd::enum_range<Enum>) { expect_camel_case(value); }
		};
		(expect_enum(std::type_identity<Enums> {}), ...);
	}

	// the enums which are not read from a name in a scene file (the others are in ROUND_TRIP below)
	TEST(cpp_enums, names_of_enums_without_names_in_scene_files_are_camel_case) {
		expect_camel_case_enums<tpbrt::result, tpbrt::scene_extension_type, tpbrt::image_format, tpbrt::image_channels>();
		// the used field of a value
		expect_camel_case_enums<tpbrt::spectrum_type, tpbrt::texture_handle_value_type, tpbrt::camera_realistic_aperture_type,
		  tpbrt::material_bump_map_type, tpbrt::material_conductor_value_type, tpbrt::material_subsurface_scattering_value,
		  tpbrt::media_scattering_value>();
			for (tpbrt::uint_t bit = 0u; bit < std::numeric_limits<tpbrt::uint_t>::digits; ++bit) {
				const auto flag = static_cast<tpbrt::load_option_flag>(1u << bit);
					if (tpbrt::to_string(flag) != "UNKNOWN") { expect_camel_case(flag); }
			}
	}

	TEST(cpp_enums, format_of_a_result) {
		EXPECT_EQ(fmt::format("{}", tpbrt::result::NotFound), tpbrt::to_string(tpbrt::result::NotFound));
	}

	TEST(cpp_enums, extension_types_of_a_newer_library) {
		using enum tpbrt::scene_extension_type;
		EXPECT_EQ(static_cast<std::int64_t>(MinEnum), std::numeric_limits<std::int32_t>::min());
		EXPECT_EQ(static_cast<std::int64_t>(MaxEnum), std::numeric_limits<std::int32_t>::max());
		EXPECT_EQ(tpbrt::to_string(MinEnum), "UNKNOWN");
		EXPECT_EQ(tpbrt::to_string(MaxEnum), "UNKNOWN");
			for (const auto type : { -1, 3, 1 << 20 }) {
				tpbrt_scene_extension_t header {};
				header.type = static_cast<tpbrt_scene_extension_type_t>(type);
				EXPECT_EQ(static_cast<int>(tpbrt::scene_extension(header).type()), type);
				EXPECT_EQ(tpbrt::to_string(tpbrt::scene_extension(header).type()), "UNKNOWN");
			}
	}

	TEST(cpp_enums, flags_to_string) {
		const tpbrt::load_option_flags flags = tpbrt::load_option_flag::SkipLights | tpbrt::load_option_flag::SkipShapes;
		EXPECT_EQ(mstd::to_string(flags), "SkipLights | SkipShapes");
		EXPECT_EQ(mstd::to_string(tpbrt::load_option_flags {}), "None");
	}

	/// @brief Every value of the C++ enum, written by to_string(), is read by the parser of the C library.
	template<class CppEnum, class CEnum, class Parse>
	void expect_round_trip(const Parse parse) {
			for (const auto value : mstd::enum_range<CppEnum>) {
				const std::string_view name = tpbrt::to_string(value);
				CEnum parsed {};
				EXPECT_EQ(parse(tpbrt_string_t { .data = name.data(), .size = name.size() }, &parsed), TPBRT_SUCCESS) << name;
				EXPECT_EQ(static_cast<std::int64_t>(parsed), static_cast<std::int64_t>(value)) << name;
			}
	}
} // namespace

#define ROUND_TRIP(CPP, C, PARSE)                                                                             \
	TEST(cpp_enums, CPP) {                                                                                    \
		expect_round_trip<tpbrt::CPP, C>([](const tpbrt_string_t s, C* const out) { return PARSE(s, out); }); \
	}

ROUND_TRIP(accelerator_type, tpbrt_accelerator_type_t, tpbrt_accelerator_type_from_string)
ROUND_TRIP(accelerator_bvh_split_method, tpbrt_accelerator_bvh_split_method_t, tpbrt_accelerator_bvh_split_method_from_string)
ROUND_TRIP(camera_type, tpbrt_camera_type_t, tpbrt_camera_type_from_string)
ROUND_TRIP(camera_spherical_mapping, tpbrt_camera_spherical_mapping_t, tpbrt_camera_spherical_mapping_from_string)
ROUND_TRIP(camera_realistic_aperture_builtin, tpbrt_camera_realistic_aperture_builtin_t,
  tpbrt_camera_realistic_aperture_builtin_from_string)
ROUND_TRIP(color_space, tpbrt_color_space_t, tpbrt_color_space_from_string)
ROUND_TRIP(spectrum_builtin, tpbrt_spectrum_builtin_t, tpbrt_spectrum_builtin_from_string)
ROUND_TRIP(coord_system_type, tpbrt_coord_system_type_t, tpbrt_coord_system_type_from_string)
ROUND_TRIP(film_type, tpbrt_film_type_t, tpbrt_film_type_from_string)
ROUND_TRIP(film_sensor, tpbrt_film_sensor_t, tpbrt_film_sensor_from_string)
ROUND_TRIP(filter_type, tpbrt_filter_type_t, tpbrt_filter_type_from_string)
ROUND_TRIP(integrator_type, tpbrt_integrator_type_t, tpbrt_integrator_type_from_string)
ROUND_TRIP(integrator_light_sampler, tpbrt_integrator_light_sampler_t, tpbrt_integrator_light_sampler_from_string)
ROUND_TRIP(light_source_type, tpbrt_light_source_type_t, tpbrt_light_source_type_from_string)
ROUND_TRIP(area_light_type, tpbrt_area_light_type_t, tpbrt_area_light_type_from_string)
ROUND_TRIP(material_type, tpbrt_material_type_t, tpbrt_material_type_from_string)
ROUND_TRIP(media_type, tpbrt_media_type_t, tpbrt_media_type_from_string)
ROUND_TRIP(sampler_type, tpbrt_sampler_type_t, tpbrt_sampler_type_from_string)
ROUND_TRIP(sampler_random, tpbrt_sampler_random_t, tpbrt_sampler_random_from_string)
ROUND_TRIP(scattering_builtin, tpbrt_scattering_builtin_t, tpbrt_scattering_builtin_from_string)
ROUND_TRIP(shape_type, tpbrt_shape_type_t, tpbrt_shape_type_from_string)
ROUND_TRIP(shape_curve_basis, tpbrt_shape_curve_basis_t, tpbrt_shape_curve_basis_from_string)
ROUND_TRIP(shape_curve_type, tpbrt_shape_curve_type_t, tpbrt_shape_curve_type_from_string)
ROUND_TRIP(texture_type, tpbrt_texture_type_t, tpbrt_texture_type_from_string)
ROUND_TRIP(texture_class, tpbrt_texture_class_t, tpbrt_texture_class_from_string)
ROUND_TRIP(texture_wrap, tpbrt_texture_wrap_t, tpbrt_texture_wrap_from_string)
ROUND_TRIP(texture_filter, tpbrt_texture_filter_t, tpbrt_texture_filter_from_string)
ROUND_TRIP(texture_mapping, tpbrt_texture_mapping_t, tpbrt_texture_mapping_from_string)

#undef ROUND_TRIP
