// NOLINTBEGIN(readability-function-cognitive-complexity)
#pragma once
#ifndef _TINYPBRT_TESTS_TEST_HELPERS_HPP_
#define _TINYPBRT_TESTS_TEST_HELPERS_HPP_

#include <tinypbrt/tinypbrt.h>

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

inline constexpr tpbrt_size_t ResultMessageSize = 128;

inline void print_to(const tpbrt_result_t res, std::ostream* const os) {
	tpbrt_char_t msg[ResultMessageSize] = {};
	tpbrt_get_result_message(res, msg, sizeof(msg));
	*os << res << " (" << msg << ")";
}

namespace tpbrt_test {

	inline tpbrt_string_t str(const tpbrt_char_t* const s) {
		tpbrt_string_t out;
		out.data = s;
		out.size = std::strlen(s);
		return out;
	}

	inline tpbrt_spectrum_t constant_spectrum(const tpbrt_float_t value) {
		tpbrt_spectrum_t s = {};
		s.type			   = TPBRT_SPECTRUM_TYPE_CONSTANT;
		s.as.constant	   = value;
		return s;
	}

	inline tpbrt_texture_handle_t constant_handle(const tpbrt_float_t value) {
		tpbrt_texture_handle_t h = {};
		h.value_type			 = TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM;
		h.as.spectrum			 = constant_spectrum(value);
		return h;
	}

	inline std::string to_std(const tpbrt_string_t s) { return s.data == nullptr ? std::string() : std::string(s.data, s.size); }

	/// @brief Contents of a file (empty when it cannot be read).
	inline std::string read_file(const std::string& path) {
		const std::ifstream in(path, std::ios::binary);
		std::ostringstream text;
		text << in.rdbuf();
		return text.str();
	}

	class test_scene {
	public:
		explicit test_scene(const std::string& source, const tpbrt_char_t* const working_directory = ".") : _source(source) {
			std::memset(&_scene, 0, sizeof(_scene));
			_res = tpbrt_scene_load_from_memory(_source.c_str(), working_directory, &_scene);
		}

		test_scene(const std::string& source, const tpbrt_load_options_t* const options,
		  const tpbrt_char_t* const working_directory = ".")
			: _source(source) {
			std::memset(&_scene, 0, sizeof(_scene));
			_res = tpbrt_scene_load_from_memory_ex(_source.c_str(), working_directory, options, &_scene);
		}

		static test_scene from_file(const std::string& path) {
			test_scene s;
			s._res = tpbrt_scene_load_from_file(path.c_str(), &s._scene);
			return s;
		}

		test_scene(const test_scene&)			 = delete;
		test_scene& operator=(const test_scene&) = delete;

		test_scene(test_scene&& other) noexcept : _scene(other._scene), _res(other._res), _source(std::move(other._source)) {
			other._res = TPBRT_ERROR_INVALID_POINTER;
		}

		test_scene& operator=(test_scene&&) = delete;

		~test_scene() {
				if (_res == TPBRT_SUCCESS) { tpbrt_scene_free(&_scene); }
		}

		tpbrt_result_t error() const { return _res; }

		bool ok() const { return _res == TPBRT_SUCCESS; }

		const tpbrt_scene_t& operator*() const { return _scene; }

		const tpbrt_scene_t* operator->() const { return &_scene; }

	private:
		test_scene() : _res(TPBRT_SUCCESS) { std::memset(&_scene, 0, sizeof(_scene)); }

		tpbrt_scene_t _scene;
		tpbrt_result_t _res;
		std::string _source;
	};

	inline const tpbrt_mat4_t& matrix(const tpbrt_scene_t& scene, const tpbrt_transform_handle_t handle) {
		static tpbrt_mat4_t Invalid;
		const tpbrt_mat4_t* m	 = nullptr;
		const tpbrt_result_t res = tpbrt_get_transform(&scene.transforms, handle, &m);
		EXPECT_EQ(res, TPBRT_SUCCESS) << "invalid transform handle " << handle.transform_idx;
			if (res != TPBRT_SUCCESS || m == nullptr) {
				tpbrt_mat4_identity(&Invalid);
				return Invalid;
			}
		return *m;
	}

	inline std::array<tpbrt_float_t, 3> transform_point(const tpbrt_mat4_t& m, const tpbrt_float_t x, const tpbrt_float_t y,
	  const tpbrt_float_t z) {
		std::array<tpbrt_float_t, 3> out {};
			for (tpbrt_int_t r = 0; r < 3; ++r) {
				out[r] = (m.m[(r * 4) + 0] * x) + (m.m[(r * 4) + 1] * y) + (m.m[(r * 4) + 2] * z) + m.m[(r * 4) + 3];
			}
		return out;
	}

	inline std::array<tpbrt_float_t, 3> origin(const tpbrt_scene_t& scene, const tpbrt_transform_handle_t handle) {
		return transform_point(matrix(scene, handle), 0.0f, 0.0f, 0.0f);
	}

	constexpr tpbrt_float_t EPS = 1e-4f;

#define TPBRT_EXPECT_VEC3_NEAR(actual, ex, ey, ez)              \
		do {                                                    \
			const std::array<tpbrt_float_t, 3> _v = (actual);   \
			EXPECT_NEAR(_v[0], (ex), ::tpbrt_test::EPS) << "x"; \
			EXPECT_NEAR(_v[1], (ey), ::tpbrt_test::EPS) << "y"; \
			EXPECT_NEAR(_v[2], (ez), ::tpbrt_test::EPS) << "z"; \
	} while (0)

	class test_params {
	public:
		explicit test_params(const std::string& params_text) : _text("Shape \"sphere\" " + params_text + "\n") {
			std::memset(&_element, 0, sizeof(_element));
			tpbrt_parser_t parser;
			_res = tpbrt_parser_init(&parser, str(_text.c_str()));
				if (_res == TPBRT_SUCCESS) { _res = tpbrt_parser_next(&parser, &_element); }
		}

		test_params(const test_params&)			   = delete;
		test_params& operator=(const test_params&) = delete;

		~test_params() {
				if (_res == TPBRT_SUCCESS) { tpbrt_element_free(&_element); }
		}

		tpbrt_result_t error() const { return _res; }

		const tpbrt_params_list_t& list() const { return _element.as.generic_with_params.params; }

	private:
		std::string _text;
		tpbrt_element_t _element;
		tpbrt_result_t _res;
	};

	class temp_dir {
	public:
		temp_dir() {
			static constexpr std::uintptr_t AddressMask = 0xFFFFu;
			static std::atomic<tpbrt_uint_t> Counter { 0 };
			const auto base = std::filesystem::temp_directory_path();
				for (;;) {
					_path = base / ("tinypbrt-tests-" + std::to_string(Counter++) + "-" +
									 std::to_string(reinterpret_cast<std::uintptr_t>(this) & AddressMask));
					std::error_code ec;
						if (std::filesystem::create_directories(_path, ec)) { break; }
				}
		}

		temp_dir(const temp_dir&)			 = delete;
		temp_dir& operator=(const temp_dir&) = delete;

		~temp_dir() {
			std::error_code ec;
			std::filesystem::remove_all(_path, ec);
		}

		std::string write(const std::string& relative, const std::string& content) const {
			const auto p = _path / relative;
			std::filesystem::create_directories(p.parent_path());
			std::ofstream(p, std::ios::binary) << content;
			return p.string();
		}

		std::string path() const { return _path.string(); }

	private:
		std::filesystem::path _path;
	};

	/// Allocator that counts blocks and bytes, so every block has to come back with the size it was allocated with.
	struct counting_allocator {
		std::atomic<tpbrt_longlong_t> blocks { 0 };
		std::atomic<tpbrt_longlong_t> bytes { 0 };
		std::atomic<tpbrt_longlong_t> calls { 0 };
		/// allocate and reallocate fail after this many calls (negative: never).
		tpbrt_longlong_t fail_after = -1;
		/// only the first call after fail_after fails.
		bool fail_once				= false;
		tpbrt_allocator_t native {};

		explicit counting_allocator(const bool with_reallocate = true) {
			native.allocate	  = &allocate;
			native.reallocate = with_reallocate ? &reallocate : nullptr;
			native.deallocate = &deallocate;
			native.user_data  = this;
		}

		bool should_fail() {
			const tpbrt_longlong_t call = calls++;
			return fail_after >= 0 && (fail_once ? call == fail_after : call >= fail_after);
		}

		static void* allocate(void* const user, const tpbrt_size_t size) {
			auto* const self = static_cast<counting_allocator*>(user);
				if (self->should_fail()) { return nullptr; }
			++self->blocks;
			self->bytes += static_cast<tpbrt_longlong_t>(size);
			return std::malloc(size); // NOLINT(cppcoreguidelines-no-malloc)
		}

		static void* reallocate(void* const user, void* const ptr, const tpbrt_size_t old_size, const tpbrt_size_t new_size) {
			auto* const self = static_cast<counting_allocator*>(user);
				if (self->should_fail()) { return nullptr; }
			void* const grown = std::realloc(ptr, new_size); // NOLINT(cppcoreguidelines-no-malloc)
				if (grown != nullptr) {
					self->bytes += static_cast<tpbrt_longlong_t>(new_size) - static_cast<tpbrt_longlong_t>(old_size);
				}
			return grown;
		}

		static void deallocate(void* const user, void* const ptr, const tpbrt_size_t size) {
			auto* const self = static_cast<counting_allocator*>(user);
			--self->blocks;
			self->bytes -= static_cast<tpbrt_longlong_t>(size);
			std::free(ptr); // NOLINT(cppcoreguidelines-no-malloc)
		}
	};

	/// Load options with an allocator and flags.
	inline tpbrt_load_options_t options_with_allocator(const tpbrt_allocator_t* const allocator, const tpbrt_uint_t flags = 0u) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		options.allocator			 = allocator;
		return options;
	}

	/**
	 * @brief Fails every allocation from the n-th one for every n of a successful load: every error path has to return
	 * TPBRT_ERROR_OUT_OF_MEMORY and free what it allocated.
	 */
	inline void expect_no_leaks_when_memory_runs_out(const tpbrt_char_t* const source, const tpbrt_uint_t flags,
	  const tpbrt_char_t* const working_directory = ".") {
		tpbrt_longlong_t calls = 0;
		{
			counting_allocator counter;
			const tpbrt_load_options_t options = options_with_allocator(&counter.native, flags);
			tpbrt_scene_t scene;
			ASSERT_EQ(tpbrt_scene_load_from_memory_ex(source, working_directory, &options, &scene), TPBRT_SUCCESS) << source;
			tpbrt_scene_free(&scene);
			calls = counter.calls.load();
		}
			for (tpbrt_longlong_t fail_after = 0; fail_after < calls; ++fail_after) {
				counting_allocator counter;
				counter.fail_after				   = fail_after;
				const tpbrt_load_options_t options = options_with_allocator(&counter.native, flags);
				tpbrt_scene_t scene;
				const tpbrt_result_t res = tpbrt_scene_load_from_memory_ex(source, working_directory, &options, &scene);
					if (res == TPBRT_SUCCESS) { tpbrt_scene_free(&scene); }
					else { ASSERT_EQ(res, TPBRT_ERROR_OUT_OF_MEMORY) << "failing call " << fail_after; }
				ASSERT_EQ(counter.blocks.load(), 0) << "failing call " << fail_after;
				ASSERT_EQ(counter.bytes.load(), 0) << "failing call " << fail_after;
			}
	}
} // namespace tpbrt_test

#endif // _TINYPBRT_TESTS_TEST_HELPERS_HPP_
// NOLINTEND(readability-function-cognitive-complexity)
