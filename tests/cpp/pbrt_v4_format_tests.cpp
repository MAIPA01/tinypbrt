// docs/pages/pbrt_v4_format.md: every example is loaded, every default value written there as code gives the same scene as no
// parameter at all.
#include <cpp_test_helpers.hpp>

#include <fstream>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

using namespace std::string_view_literals;

namespace {
	/// @brief Parameter with a default value.
	struct default_value {
		std::string name;
		std::string type;
		std::string value;
	};

	/// @brief Part of the page with an example and the parameters of its last directive.
	struct section {
		std::string title;
		std::string example;
		std::vector<default_value> defaults;
	};

	/// @brief Cell of a table without the spaces around it.
	std::string_view trim(std::string_view text) {
		const size_t first = text.find_first_not_of(' ');
			if (first == std::string_view::npos) { return {}; }
		return text.substr(first, text.find_last_not_of(' ') - first + 1u);
	}

	/// @brief Text of a cell which is only one piece of code (`text`), empty for the other ones.
	std::string_view code(const std::string_view cell) {
		const bool is_code = cell.size() > 2u && cell.front() == '`' && cell.find('`', 1u) == cell.size() - 1u;
		return is_code ? cell.substr(1u, cell.size() - 2u) : std::string_view();
	}

	/// @brief Type in a scene file of a default value (e.g. a number is a constant for a "spectrum texture").
	std::string type_of(const std::string_view type, const std::string_view value) {
			if (type.starts_with("spectrum") && value.starts_with('"')) { return "spectrum"; }
			if (!code(type).empty()) { return std::string(code(type)); }
		return "float";
	}

	/// @brief Parts of a text between separators, without the spaces around them.
	std::vector<std::string_view> split(const std::string_view text, const std::string_view separator) {
		std::vector<std::string_view> parts;
			for (const auto part : std::views::split(text, separator)) {
				parts.push_back(trim(std::string_view(part.begin(), part.end())));
			}
		return parts;
	}

	/// @brief Row of a table of parameters: names, type, default value, meaning.
	void read_row(const std::string_view line, section& section) {
		// the first and the last cell are empty: outside of the table
		static constexpr size_t MinCells		  = 6u;

		const std::vector<std::string_view> cells = split(line, "|"sv);
			if (cells.size() < MinCells || code(cells[3]).empty()) { return; }
		const std::string value(code(cells[3]));
			for (const std::string_view name : split(cells[1], ","sv)) {
				// the default value of some parameters is another one, e.g. `roughness`
				const bool is_value =
				  value.find_first_of("\"[0123456789") != std::string::npos || value == "true" || value == "false";
					if (is_value && !code(name).empty()) {
						section.defaults.push_back({ std::string(code(name)), type_of(cells[2], value), value });
					}
			}
	}

	/// @brief Sections of the page with examples.
	std::vector<section> read_sections() {
		std::ifstream page(TINYPBRT_FORMAT_PAGE);
		std::vector<section> sections;
		section current;
		bool is_example	  = false;
		const auto finish = [&] {
			if (!current.example.empty()) { sections.push_back(current); }
		current = {};
		};
			for (std::string line; std::getline(page, line);) {
					if (line.starts_with("```")) { is_example = line == "```text"; }
					else if (is_example) { current.example += line + "\n"; }
					else if (line.starts_with("## ") || line.starts_with("### ")) {
						finish();
						current.title = line;
					}
					else if (line.starts_with('|') && !current.example.empty()) { read_row(line, current); }
			}
		finish();
		return sections;
	}

	/// @brief A parameter with its default value, added to the example: the options have a directive for each.
	std::string with_default(const section& section, const default_value& parameter) {
		const std::string directive = section.title == "## Option" ? "Option " : "";
		return section.example + directive + "\"" + parameter.type + " " + parameter.name + "\" " + parameter.value + "\n";
	}

	/// @brief Scene of an example, the options are before WorldBegin.
	std::string scene_of(const std::string& example) {
			if (example.find("WorldBegin") != std::string::npos) { return example; }
			for (const std::string_view directive : { "Camera", "Film", "PixelFilter", "Sampler", "Integrator", "Accelerator" }) {
					if (example.starts_with(directive)) { return example + "WorldBegin\n"; }
			}
		return "WorldBegin\n" + example;
	}
} // namespace

TEST(cpp_pbrt_v4_format, examples_and_default_values) {
	const std::vector<section> sections = read_sections();
	ASSERT_FALSE(sections.empty()) << TINYPBRT_FORMAT_PAGE;
	size_t defaults = 0u;
		for (const section& section : sections) {
			SCOPED_TRACE(section.title);
			const tpbrt::scene expected = tpbrt_cpp_test::load(scene_of(section.example));
				for (const default_value& parameter : section.defaults) {
					const tpbrt::scene explicit_value = tpbrt_cpp_test::load(scene_of(with_default(section, parameter)));
					EXPECT_TRUE(explicit_value == expected) << parameter.name << " " << parameter.value;
					++defaults;
				}
		}
	EXPECT_GT(defaults, sections.size()) << "tables of parameters";
}
