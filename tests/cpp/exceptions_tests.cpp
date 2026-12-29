// Exceptions of C++ code called by the C library (a resolution callback, a standard allocator): they do not go through
// the C functions, the load functions of the wrapper throw them again. result::OutOfMemory is only the error of C.
#include <cpp_test_helpers.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace tpbrt_cpp_test;

namespace {
	constexpr const char* SphereScene	= "WorldBegin\nShape \"sphere\"\n";
	constexpr const char* TexturesScene = "WorldBegin\nTexture \"a\" \"float\" \"dots\"\nTexture \"b\" \"float\" \"dots\"\n";

	/// @brief Resolution callback that throws the given message and counts its calls.
	struct throwing_callback {
		std::string message;
		int calls = 0;

		std::optional<mstd::uvec2> operator()(const tpbrt::texture& /*texture*/, const tpbrt::textures_list& /*textures*/,
		  const mstd::uvec2& /*size*/) {
			++calls;
			throw std::runtime_error(message);
		}
	};

	/// @brief Loads the textures with a resolution callback.
	template<class Callback>
	tpbrt::expected<tpbrt::scene> load_textures(Callback& callback) {
		return tpbrt::load_scene_from_memory(TexturesScene, ".",
		  tpbrt::load_options(tpbrt::load_option_flag::GenerateTextureImages).set_texture_image_resolution(callback));
	}

	/// @brief Message of the exception of code (empty without an exception).
	template<class Code>
	std::string message_of(const Code& code) {
			try {
				static_cast<void>(code());
			}
			catch (const std::exception& error) {
				return error.what();
			}
		return {};
	}

	/// @brief Standard allocator that throws its own exception when no blocks are left.
	template<class T>
	struct limited_allocator {
		using value_type = T;

		int* left;

		explicit limited_allocator(int& blocks_left) noexcept : left(&blocks_left) {}

		template<class U>
		explicit limited_allocator(const limited_allocator<U>& other) noexcept : left(other.left) {}

		T* allocate(const std::size_t count) {
				if (*left == 0) { throw std::length_error("no blocks left"); }
			--*left;
			return std::allocator<T>().allocate(count);
		}

		void deallocate(T* const ptr, const std::size_t count) noexcept { std::allocator<T>().deallocate(ptr, count); }

		bool operator==(const limited_allocator& other) const noexcept { return left == other.left; }
	};
} // namespace

TEST(cpp_exceptions, exception_of_a_callback_is_thrown_by_the_load_function) {
	throwing_callback callback { "callback" };
	EXPECT_EQ(message_of([&] { return load_textures(callback); }), "callback");
	EXPECT_EQ(callback.calls, 1) << "not called again after the exception";
	// the next loading is not affected
	EXPECT_TRUE(tpbrt::load_scene_from_memory(TexturesScene));
}

TEST(cpp_exceptions, exception_of_a_warning_callback_is_thrown_by_the_load_function) {
	int calls	  = 0;
	auto throwing = [&calls](const tpbrt::warning warning) {
		++calls;
		throw std::runtime_error(std::string(tpbrt::to_string(warning)));
	};
	const std::string message = message_of([&] {
		return tpbrt::load_scene_from_memory("WorldBegin\nLightSource \"goniometric\"\nLightSource \"goniometric\"\n", ".",
		  tpbrt::load_options().set_warning_callback(throwing));
	});
	EXPECT_EQ(message, "GoniometricLightWithoutFile");
	EXPECT_EQ(calls, 1) << "not called again after the exception";
}

TEST(cpp_exceptions, exception_of_an_allocator_is_thrown_by_the_load_function) {
	int loaded_after = 0;
		// every allocation of the loading fails once
		for (bool loaded = false; !loaded; ++loaded_after) {
			int left = loaded_after;
			limited_allocator<std::byte> limited(left);
			const tpbrt::allocator adapter(limited);
			const std::string message = message_of([&] {
				const auto scene = tpbrt::load_scene_from_memory(SphereScene, ".", tpbrt::load_options().set_allocator(adapter));
				loaded			 = scene.has_value();
				return loaded;
			});
			EXPECT_EQ(message, loaded ? "" : "no blocks left");
		}
	EXPECT_GT(loaded_after, 1);
}

TEST(cpp_exceptions, exception_of_an_allocator_is_thrown_by_the_wrapper_of_it) {
	int left = 1;
	limited_allocator<std::byte> limited(left);
	const tpbrt::allocator adapter(limited);
	void* const block = adapter.allocate(1u);
	ASSERT_NE(block, nullptr);
	EXPECT_THROW(static_cast<void>(adapter.allocate(1u)), std::length_error);
	EXPECT_THROW(static_cast<void>(adapter.reallocate(block, 1u, 2u)), std::length_error) << "the old block stays valid";
	// C code gets a failed allocation
	EXPECT_EQ(adapter.native().allocate(adapter.user_data(), 1u), nullptr);
	adapter.deallocate(block, 1u);
}

TEST(cpp_exceptions, failed_allocation_of_c_is_out_of_memory) {
	const tpbrt::allocator failing(tpbrt_allocator_t {
		.allocate	= [](void*, tpbrt_size_t) -> void* { return nullptr; },
		.reallocate = nullptr,
		.deallocate = [](void*, void*, tpbrt_size_t) {},
		.user_data	= nullptr,
	});
	EXPECT_EQ(failing.allocate(1u), nullptr);
	const auto loaded = tpbrt::load_scene_from_memory(SphereScene, ".", tpbrt::load_options().set_allocator(failing));
	EXPECT_EQ(loaded.error(), tpbrt::result::OutOfMemory);
}

TEST(cpp_exceptions, loading_in_a_callback_has_its_own_exception) {
	std::vector<std::string> inner_messages;
	auto outer = [&](const tpbrt::texture& /*texture*/, const tpbrt::textures_list& /*textures*/,
				   const mstd::uvec2& size) -> std::optional<mstd::uvec2> {
		throwing_callback inner { "inner" };
		inner_messages.push_back(message_of([&] { return load_textures(inner); }));
			if (inner_messages.size() == 2u) { throw std::runtime_error("outer"); }
		return size;
	};
	EXPECT_EQ(message_of([&] { return load_textures(outer); }), "outer");
	EXPECT_EQ(inner_messages, std::vector<std::string>(2u, "inner"));
}

TEST(cpp_exceptions, threads_have_their_own_exceptions) {
	constexpr std::size_t ThreadsCount = 4u;
	constexpr int Loads				   = 50;
	std::vector<int> wrong(ThreadsCount, 0);
	std::vector<std::thread> threads;
	threads.reserve(ThreadsCount);
		for (std::size_t t = 0; t < ThreadsCount; ++t) {
			threads.emplace_back([&wrong, t] {
				const std::string message = "thread " + std::to_string(t);
					for (int i = 0; i < Loads; ++i) {
						throwing_callback callback { message };
							if (message_of([&] { return load_textures(callback); }) != message) { ++wrong[t]; }
							if (!tpbrt::load_scene_from_memory(TexturesScene)) { ++wrong[t]; }
					}
			});
		}
		for (std::thread& thread : threads) { thread.join(); }
	EXPECT_EQ(wrong, std::vector<int>(ThreadsCount, 0));
}
