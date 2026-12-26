// C++ wrapper benchmarks: every BM_<what>_cpp* benchmark has a twin BM_<what>_c doing the same work through the C API
// (BM_load_spheres_c is in c_api_benchmarks.cpp), so the overhead of the wrapper (views, iterators, std::variant,
// std::optional, result) can be read directly from the results.
#include <benchmark/benchmark.h>

#include <tinypbrt/tinypbrt.hpp>

#include <scene_generators.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace {
	/// @brief Scene loaded once per benchmark (both APIs read the same C scene).
	struct loaded_scene {
		tpbrt::scene scene;
		std::string source;
	};

	loaded_scene load_or_skip(benchmark::State& state, std::string source) {
		auto loaded = tpbrt::load_scene_from_memory(source);
			if (!loaded) {
				state.SkipWithError(tpbrt::get_result_message(loaded.get_error()));
				auto empty = tpbrt::load_scene_from_memory("WorldBegin\n");
				return { .scene = std::move(*empty), .source = std::move(source) };
			}
		return { .scene = std::move(*loaded), .source = std::move(source) };
	}

	// region LOAD
	void BM_load_spheres_cpp(benchmark::State& state) {
		const std::string source = tpbrt_bench::spheres(static_cast<tpbrt::size_t>(state.range(0)));
			for (auto _ : state) {
				const auto scene = tpbrt::load_scene_from_memory(source);
					if (!scene) {
						state.SkipWithError(tpbrt::get_result_message(scene.get_error()));
						return;
					}
				benchmark::DoNotOptimize(scene->shapes().size());
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	BENCHMARK(BM_load_spheres_cpp)->Arg(1000)->Arg(100'000)->Unit(benchmark::kMillisecond);
	// endregion

	// region TRAVERSE_SHAPES
	void BM_sum_radii_c(benchmark::State& state) {
		const loaded_scene loaded		  = load_or_skip(state, tpbrt_bench::spheres(static_cast<tpbrt::size_t>(state.range(0))));
		const tpbrt_shapes_list_t& shapes = loaded.scene.native().shapes;
			for (auto _ : state) {
				tpbrt::float_t sum = 0.0f;
					for (tpbrt_size_t i = 0; i < shapes.count; ++i) {
							switch (shapes.shapes[i].type) {
							case TPBRT_SHAPE_TYPE_SPHERE:	sum += shapes.shapes[i].as.sphere.radius; break;
							case TPBRT_SHAPE_TYPE_DISK:		sum += shapes.shapes[i].as.disk.radius; break;
							case TPBRT_SHAPE_TYPE_CYLINDER: sum += shapes.shapes[i].as.cylinder.radius; break;
							default:						break;
							}
					}
				benchmark::DoNotOptimize(sum);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	BENCHMARK(BM_sum_radii_c)->Arg(100'000);

	template<class... Fs>
	struct overloaded : Fs... {
		using Fs::operator()...;
	};
	template<class... Fs>
	overloaded(Fs...) -> overloaded<Fs...>;

	void BM_sum_radii_cpp_visit(benchmark::State& state) {
		const loaded_scene loaded = load_or_skip(state, tpbrt_bench::spheres(static_cast<tpbrt::size_t>(state.range(0))));
			for (auto _ : state) {
				tpbrt::float_t sum = 0.0f;
					for (const tpbrt::shape shape : loaded.scene.shapes()) {
						shape.visit(overloaded {
							[&](const tpbrt::shape_sphere_params& p) { sum += p.radius(); },
							[&](const tpbrt::shape_disk_params& p) { sum += p.radius(); },
							[&](const tpbrt::shape_cylinder_params& p) { sum += p.radius(); },
							[](const auto&) {},
						});
					}
				benchmark::DoNotOptimize(sum);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	BENCHMARK(BM_sum_radii_cpp_visit)->Arg(100'000);

	void BM_sum_radii_cpp_as(benchmark::State& state) {
		const loaded_scene loaded = load_or_skip(state, tpbrt_bench::spheres(static_cast<tpbrt::size_t>(state.range(0))));
			for (auto _ : state) {
				tpbrt::float_t sum = 0.0f;
					for (const tpbrt::shape shape : loaded.scene.shapes()) {
							if (const auto sphere = shape.as_sphere()) { sum += sphere->radius(); }
					}
				benchmark::DoNotOptimize(sum);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	BENCHMARK(BM_sum_radii_cpp_as)->Arg(100'000);
	// endregion

	// region MESH_VERTICES
	void BM_mesh_bounds_c(benchmark::State& state) {
		const loaded_scene loaded = load_or_skip(state, tpbrt_bench::triangle_mesh(static_cast<tpbrt::size_t>(state.range(0))));
		const tpbrt_point3_array_t& p = loaded.scene.native().shapes.shapes[0].as.triangle_mesh.p;
			for (auto _ : state) {
				tpbrt::float_t max_x = 0.0f;
					for (tpbrt_size_t i = 0; i < p.count; ++i) { max_x = p.data[i].x > max_x ? p.data[i].x : max_x; }
				benchmark::DoNotOptimize(max_x);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	BENCHMARK(BM_mesh_bounds_c)->Arg(1'000'000);

	void BM_mesh_bounds_cpp(benchmark::State& state) {
		const loaded_scene loaded = load_or_skip(state, tpbrt_bench::triangle_mesh(static_cast<tpbrt::size_t>(state.range(0))));
		const auto mesh			  = loaded.scene.shapes()[0].as_triangle_mesh();
			if (!mesh) {
				state.SkipWithError("the scene has no triangle mesh");
				return;
			}
		const tpbrt::point3_array p = mesh->p();
			for (auto _ : state) {
				tpbrt::float_t max_x = 0.0f;
					for (const tpbrt::point3 point : p) { max_x = point.x() > max_x ? point.x() : max_x; }
				benchmark::DoNotOptimize(max_x);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	BENCHMARK(BM_mesh_bounds_cpp)->Arg(1'000'000);
	// endregion

	// region LOOKUP_BY_NAME
	std::vector<std::string> material_names(const tpbrt::size_t count) {
		std::vector<std::string> names;
		names.reserve(count);
			for (tpbrt::size_t i = 0; i < count; ++i) { names.push_back("mat" + std::to_string(i)); }
		return names;
	}

	void BM_material_by_name_c(benchmark::State& state) {
		const auto count							  = static_cast<tpbrt::size_t>(state.range(0));
		const loaded_scene loaded					  = load_or_skip(state, tpbrt_bench::named_materials(count));
		const auto names							  = material_names(count);
		const tpbrt_materials_list_t* const materials = &loaded.scene.native().materials;
		tpbrt::size_t i								  = 0;
			for (auto _ : state) {
				const std::string& name		= names[i++ % count];
				const tpbrt_material_t* out = nullptr;
				benchmark::DoNotOptimize(tpbrt_get_material_by_name(materials, tpbrt_string_t { name.data(), name.size() },
				  &out));
				benchmark::DoNotOptimize(out);
			}
	}

	BENCHMARK(BM_material_by_name_c)->Arg(10)->Arg(10'000);

	void BM_material_by_name_cpp(benchmark::State& state) {
		const auto count					  = static_cast<tpbrt::size_t>(state.range(0));
		const loaded_scene loaded			  = load_or_skip(state, tpbrt_bench::named_materials(count));
		const auto names					  = material_names(count);
		const tpbrt::materials_list materials = loaded.scene.materials();
		tpbrt::size_t i						  = 0;
			for (auto _ : state) {
				auto material = materials.at(names[i++ % count]);
				benchmark::DoNotOptimize(material);
			}
	}

	BENCHMARK(BM_material_by_name_cpp)->Arg(10)->Arg(10'000);
	// endregion
} // namespace
