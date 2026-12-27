#pragma once
#ifndef _TINYPBRT_TESTS_CPP_TEST_HELPERS_HPP_
#define _TINYPBRT_TESTS_CPP_TEST_HELPERS_HPP_

#include <tinypbrt/tinypbrt.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <map>
#include <ostream>
#include <string>

namespace tpbrt {
	/// @brief Readable result codes in gtest messages.
	inline void print_to(const result res, std::ostream* const os) {
		*os << static_cast<tpbrt::int_t>(res) << " (" << to_string(res) << ")";
	}
} // namespace tpbrt

namespace tpbrt_cpp_test {
	/// @brief Loads scene from text and fails the current test (fatal) when it cannot be loaded.
	inline tpbrt::scene load(const std::string& text) {
		auto loaded = tpbrt::load_scene_from_memory(text);
			if (!loaded) {
				ADD_FAILURE() << "scene failed to load: " << tpbrt::get_result_message(loaded.get_error()) << "\n" << text;
				// an empty but valid scene, so the caller can continue without crashing
				auto empty = tpbrt::load_scene_from_memory("WorldBegin\n");
				return std::move(*empty);
			}
		return std::move(*loaded);
	}

	/// @brief Parameters some types require.
	inline std::string required_params(const std::string& name) {
		static const std::map<std::string, std::string, std::less<>> Params = {
			{ "measured",	  R"("string filename" "brdf.bsdf")"										},
			{ "mix",		  R"("string materials" [ "a" "b" ])"										},
			{ "imagemap",	  R"("string filename" "image.png")"										},
			{ "goniometric",  R"("string filename" "light.exr")"										},
			{ "projection",	  R"("string filename" "light.exr")"										},
			{ "plymesh",	  R"("string filename" "mesh.ply")"											},
			{ "trianglemesh", R"("point3 P" [ 0 0 0 1 0 0 0 1 0 ] "integer indices" [ 0 1 2 ])"			},
			{ "loopsubdiv",	  R"("point3 P" [ 0 0 0 1 0 0 0 1 0 ] "integer indices" [ 0 1 2 ])"			},
			{ "bilinearmesh", R"("point3 P" [ 0 0 0 1 0 0 0 1 0 1 1 0 ] "integer indices" [ 0 1 2 3 ])" },
			{ "curve",		  R"("point3 P" [ 0 0 0 1 0 0 1 1 0 0 1 0 ])"								},
		};
		const auto found = Params.find(name);
		return found == Params.end() ? std::string() : " " + found->second;
	}

	/// @brief Parameters a texture class needs to be loaded ("mix" is also a material, which needs others).
	inline std::string required_texture_params(const std::string& name) {
		return name == "mix" ? std::string() : required_params(name);
	}

	/// @brief Error returned when loading given scene text.
	inline tpbrt::result load_error(const std::string& text) { return tpbrt::load_scene_from_memory(text).get_error(); }
} // namespace tpbrt_cpp_test

#endif // _TINYPBRT_TESTS_CPP_TEST_HELPERS_HPP_
