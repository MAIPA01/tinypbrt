// Out of memory at any point of loading scenes with every type of every directive and with the conversions of the load
// options: every error path returns result::OutOfMemory and frees what it allocated.
#include <pch.hpp>

#include <cpp_test_helpers.hpp>
#include <test_helpers.hpp>

#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using namespace tpbrt_cpp_test;

namespace {
	/// @brief Name of an enum value as written in scene files.
	template<class Enum>
	std::string name_of(const Enum value) {
		return std::string(tpbrt::to_string(value));
	}

	/// @brief One scene for every value of the enum of a directive that can be given only once (camera, film, ...).
	template<class Enum>
	void add_once_directives(std::vector<std::string>& scenes, const std::string_view directive) {
			for (const auto value : mstd::enum_range<Enum>) {
				std::ostringstream scene;
				scene << directive << R"( ")" << name_of(value) << R"(")" << "\nWorldBegin\nShape \"sphere\"\n";
				scenes.push_back(scene.str());
			}
	}

	/// @brief Scene with every material, texture class, light, shape and medium, named and in objects.
	std::string every_world_type_scene() {
		std::ostringstream scene;
		scene << R"(MakeNamedMedium "fog" "string type" "homogeneous")" << "\nWorldBegin\n";
		scene << R"(MakeNamedMaterial "a" "string type" "diffuse")" << '\n';
		scene << R"(MakeNamedMaterial "b" "string type" "conductor")" << '\n';
			for (const auto value : mstd::enum_range<tpbrt::media_type>) {
				const std::string name = name_of(value);
				scene << R"(MakeNamedMedium "m)" << name << R"(" "string type" ")" << name << R"(")" << '\n';
			}
			for (const auto value : mstd::enum_range<tpbrt::texture_class>) {
				const std::string name = name_of(value);
				scene << R"(Texture "f)" << name << R"(" "float" ")" << name << '"' << required_texture_params(name) << '\n';
				scene << R"(Texture "s)" << name << R"(" "spectrum" ")" << name << '"' << required_texture_params(name) << '\n';
			}
			for (const auto value : mstd::enum_range<tpbrt::material_type>) {
				const std::string name = name_of(value);
				scene << "AttributeBegin\nMaterial \"" << name << '"' << required_params(name) << '\n';
				scene << R"(MakeNamedMaterial "n)" << name << R"(" "string type" ")" << name << '"' << required_params(name);
				scene << "\nAttributeEnd\n";
			}
			for (const auto value : mstd::enum_range<tpbrt::light_source_type>) {
				const std::string name = name_of(value);
				scene << R"(LightSource ")" << name << '"' << required_params(name) << '\n';
			}
		scene << "AttributeBegin\nMediumInterface \"fog\" \"\"\nAreaLightSource \"diffuse\" \"blackbody L\" 5000\n";
		scene << "ReverseOrientation\nTranslate 1 2 3\nShape \"sphere\"\nAttributeEnd\nObjectBegin \"every shape\"\n";
			for (const auto value : mstd::enum_range<tpbrt::shape_type>) {
				const std::string name = name_of(value);
				scene << R"(Shape ")" << name << '"' << required_params(name) << '\n';
			}
		scene << "ObjectEnd\nObjectInstance \"every shape\"\nAttributeBegin\nRotate 90 0 1 0\n";
		scene << "ObjectInstance \"every shape\"\nAttributeEnd\n";
		return scene.str();
	}

	/// @brief Every scene of the sweep.
	std::vector<std::string> sweep_scenes() {
		std::vector<std::string> scenes;
		add_once_directives<tpbrt::camera_type>(scenes, "Camera");
		add_once_directives<tpbrt::film_type>(scenes, "Film");
		add_once_directives<tpbrt::sampler_type>(scenes, "Sampler");
		add_once_directives<tpbrt::integrator_type>(scenes, "Integrator");
		add_once_directives<tpbrt::filter_type>(scenes, "PixelFilter");
		add_once_directives<tpbrt::accelerator_type>(scenes, "Accelerator");
		scenes.push_back(every_world_type_scene());
		return scenes;
	}
} // namespace

TEST(cpp_memory, out_of_memory_while_loading_every_type_leaks_nothing) {
	using enum tpbrt::load_option_flag;
	const tpbrt::load_option_flags conversions =
	  ConvertBilinearMeshToTriangleMesh | ConvertCurveToTriangleMesh | ConvertCylinderToTriangleMesh | ConvertDiskToTriangleMesh |
	  ConvertSphereToTriangleMesh | ApplyLoopSubdivision | ApplyReverseOrientation | FlattenInstances | BakeTransforms |
	  ResolveBuiltinSpectra | ResolveBuiltinScattering | ConvertToRhs;
	const tpbrt::load_option_flags flag_sets[] = { tpbrt::load_option_flags {}, conversions,
		ConvertSpectraToRgb | FlattenInstances | IgnoreUnknownParameters };
		for (const std::string& scene : sweep_scenes()) {
				for (const tpbrt::load_option_flags flags : flag_sets) {
					SCOPED_TRACE(scene);
					SCOPED_TRACE(mstd::to_string(flags));
					tpbrt_test::expect_no_leaks_when_memory_runs_out(scene.c_str(), flags.value());
				}
		}
}

TEST(cpp_memory, out_of_memory_while_loading_the_example_scenes_leaks_nothing) {
	using enum tpbrt::load_option_flag;
	const tpbrt::load_option_flags flag_sets[] = { tpbrt::load_option_flags {},
		ConvertSphereToTriangleMesh | ConvertCylinderToTriangleMesh | ConvertBilinearMeshToTriangleMesh | FlattenInstances |
		  BakeTransforms | ConvertSpectraToRgb | ResolveBuiltinScattering | ConvertToRhs };
		for (const char* const file : { "cornell_box.pbrt", "forest.pbrt" }) {
			const std::string scene = tpbrt_test::read_file(std::string(TINYPBRT_EXAMPLE_SCENES_DIR) + "/" + file);
				for (const tpbrt::load_option_flags flags : flag_sets) {
					SCOPED_TRACE(file);
					SCOPED_TRACE(mstd::to_string(flags));
					// Include of the scenes is relative to their directory
					tpbrt_test::expect_no_leaks_when_memory_runs_out(scene.c_str(), flags.value(), TINYPBRT_EXAMPLE_SCENES_DIR);
				}
		}
}
