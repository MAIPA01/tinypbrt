// C++ scene summary: camera, film, sampler, integrator, lights and textures with their parameters.
//   tinypbrt-cpp-example-scene_info <scene.pbrt>
// Run by ctest with examples/scenes/forest.pbrt
// Output:
// camera:     perspective (fov 50)
// film:       rgb 800x450 -> forest.exr
// sampler:    halton
// integrator: volpath
#include <tinypbrt/tinypbrt.hpp>

#include <iostream>
#include <type_traits>

namespace {
	void print_spectrum(const std::string_view label, const tpbrt::spectrum spectrum) {
		std::cout << label << ' ';
		// a generic lambda with if constexpr also works as a visitor
		spectrum.visit([]<class Value>(const Value& value) {
			using value_type = std::decay_t<Value>;
				if constexpr (std::is_same_v<value_type, tpbrt::rgb>) {
					std::cout << "rgb(" << value.r() << ", " << value.g() << ", " << value.b() << ')';
				}
				else if constexpr (std::is_same_v<value_type, tpbrt::blackbody>) {
					std::cout << "blackbody " << value.temperature() << " K";
				}
				else if constexpr (std::is_same_v<value_type, tpbrt::spectrum_builtin>) {
					std::cout << "builtin " << tpbrt::to_string(value);
				}
				else if constexpr (std::is_same_v<value_type, tpbrt::float_t>) { std::cout << "constant " << value; }
				else if constexpr (std::is_same_v<value_type, tpbrt::wavelength_array>) {
					std::cout << value.size() << " samples";
				}
				else { std::cout << "file " << value.to_string_view(); }
		});
		std::cout << '\n';
	}
} // namespace

// std::visit throws only for a variant without a value: the variants of the wrapper always have one
// NOLINTNEXTLINE(bugprone-exception-escape)
int main(const int argc, const char* const* const argv) {
		if (argc < 2) {
			std::cerr << "usage: " << argv[0] << " <scene.pbrt>\n";
			return 1;
		}
	const auto scene = tpbrt::load_scene_from_file(argv[1]);
		if (!scene) {
			std::cerr << "cannot load " << argv[1] << ": " << tpbrt::get_result_message(scene.get_error()) << '\n';
			return 1;
		}

	std::cout << "camera:     " << tpbrt::to_string(scene->camera().type());
		if (const auto perspective = scene->camera().as_perspective()) { std::cout << " (fov " << perspective->fov() << ')'; }
	std::cout << "\nfilm:       " << tpbrt::to_string(scene->film().type()) << ' ' << scene->film().x_resolution() << 'x'
			  << scene->film().y_resolution() << " -> " << scene->film().file_name().to_string_view() << '\n';
	std::cout << "sampler:    " << tpbrt::to_string(scene->sampler().type()) << '\n';
	std::cout << "integrator: " << tpbrt::to_string(scene->integrator().type()) << '\n';
	std::cout << "filter:     " << tpbrt::to_string(scene->filter().type()) << " (radius " << scene->filter().x_radius() << " x "
			  << scene->filter().y_radius() << ")\n";

		for (const tpbrt::light_source light : scene->lights().lights_sources()) {
			std::cout << "light:      " << tpbrt::to_string(light.type()) << ", scale " << light.scale() << '\n';
				if (const auto infinite = light.as_infinite()) { print_spectrum("            L", infinite->l()); }
				if (const auto point = light.as_point()) { print_spectrum("            I", point->i()); }
		}
		for (const tpbrt::area_light light : scene->lights().area_lights()) {
			std::cout << "area light: " << tpbrt::to_string(light.type());
				if (light.power().has_value()) { std::cout << ", power " << light.power().value() << " W"; }
			std::cout << '\n';
				if (const auto diffuse = light.as_diffuse()) { print_spectrum("            L", diffuse->l()); }
		}
		for (const tpbrt::texture texture : scene->textures()) {
			std::cout << "texture:    \"" << texture.name().to_string_view() << "\" " << tpbrt::to_string(texture.type()) << ' '
					  << tpbrt::to_string(texture.tex_class()) << ", mapping " << tpbrt::to_string(texture.mapping()) << '\n';
		}
	return 0;
}
