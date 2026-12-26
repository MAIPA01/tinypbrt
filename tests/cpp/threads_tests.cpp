// Threads: scenes loaded at the same time and one scene read by many threads (also checked by ThreadSanitizer,
// TINYPBRT_ENABLE_THREAD_SANITIZER).
#include <cpp_test_helpers.hpp>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

using namespace tpbrt_cpp_test;

namespace {
	constexpr tpbrt::int_t Threads = 4;
	constexpr tpbrt::int_t Loads   = 10;

	/// @brief Scene with a named material, a texture and spheres of different radii.
	std::string threads_scene(const tpbrt::int_t spheres) {
		std::string text = "WorldBegin\nTexture \"t\" \"float\" \"constant\" \"float value\" 0.5\n"
						   "MakeNamedMaterial \"m\" \"string type\" \"diffuse\"\nNamedMaterial \"m\"\n";
			for (tpbrt::int_t i = 1; i <= spheres; ++i) {
				text.append(R"(Shape "sphere" "float radius" )").append(std::to_string(i)).append("\n");
			}
		return text;
	}
} // namespace

TEST(cpp_threads, scenes_are_loaded_at_the_same_time) {
	std::vector<std::thread> threads;
	std::vector<tpbrt::int_t> loaded(Threads, 0);
	threads.reserve(Threads);
		for (tpbrt::int_t t = 0; t < Threads; ++t) {
			threads.emplace_back([&loaded, t] {
				// every thread its own scene, with the default load options and with flags
				const std::string text = threads_scene(t + 1);
					for (tpbrt::int_t i = 0; i < Loads; ++i) {
						const auto scene = t % 2 == 0 ?
											 tpbrt::load_scene_from_memory(text) :
											 tpbrt::load_scene_from_memory<tpbrt::load_option_flag::FlattenInstances>(text);
							if (scene && scene->shapes().size() == static_cast<tpbrt::size_t>(t) + 1u) { ++loaded[t]; }
					}
			});
		}
		for (std::thread& thread : threads) { thread.join(); }
		for (tpbrt::int_t t = 0; t < Threads; ++t) { EXPECT_EQ(loaded[t], Loads) << "thread " << t; }
}

TEST(cpp_threads, one_scene_is_read_by_many_threads) {
	constexpr tpbrt::int_t Spheres = 8;
	const tpbrt::scene scene	   = load(threads_scene(Spheres));
	std::atomic<tpbrt::int_t> radii_sum { 0 };
	std::atomic<tpbrt::int_t> found { 0 };
	std::vector<std::thread> threads;
	threads.reserve(Threads);
		for (tpbrt::int_t t = 0; t < Threads; ++t) {
			threads.emplace_back([&] {
				for (const tpbrt::shape shape : scene.shapes()) {
					radii_sum += static_cast<tpbrt::int_t>(shape.as_sphere()->radius());
				}
				if (scene.materials().at("m") && scene.textures().at("t")) { ++found; }
			});
		}
		for (std::thread& thread : threads) { thread.join(); }
	constexpr tpbrt::int_t SumOfRadii = Spheres * (Spheres + 1) / 2;
	EXPECT_EQ(radii_sum.load(), Threads * SumOfRadii);
	EXPECT_EQ(found.load(), Threads);
}
