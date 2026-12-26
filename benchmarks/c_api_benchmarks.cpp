#include <benchmark/benchmark.h>

#include <tinypbrt/tinypbrt.h>

#include <scene_generators.hpp>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

	void fail(benchmark::State& state, const tpbrt_result_t res) {
		static constexpr tpbrt_uchar_t MessageSize = 128u;

		tpbrt_char_t message[MessageSize]		   = {};
		tpbrt_get_result_message(res, message, sizeof(message));
		state.SkipWithError(message);
	}

	void run_load(benchmark::State& state, const std::string& source, const tpbrt_longlong_t items) {
			for (auto _ : state) {
				tpbrt_scene_t scene;
				const tpbrt_result_t res = tpbrt_scene_load_from_memory(source.c_str(), ".", &scene);
					if (res != TPBRT_SUCCESS) {
						fail(state, res);
						return;
					}
				benchmark::DoNotOptimize(scene.shapes.count);
				tpbrt_scene_free(&scene);
			}

		static constexpr tpbrt_double_t OneKb = 1024.0;

		state.SetBytesProcessed(state.iterations() * static_cast<tpbrt_longlong_t>(source.size()));
		state.SetItemsProcessed(state.iterations() * items);
		state.counters["scene_MiB"] = static_cast<tpbrt_double_t>(source.size()) / (OneKb * OneKb);
	}

	void BM_load_spheres_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::spheres(n), state.range(0));
	}

	BENCHMARK(BM_load_spheres_c)->RangeMultiplier(10)->Range(100, 100'000)->Unit(benchmark::kMillisecond);

	void BM_load_triangle_mesh_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::triangle_mesh(n), state.range(0));
	}

	BENCHMARK(BM_load_triangle_mesh_c)->RangeMultiplier(10)->Range(1000, 1'000'000)->Unit(benchmark::kMillisecond);

	void BM_load_named_materials_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::named_materials(n), state.range(0));
	}

	BENCHMARK(BM_load_named_materials_c)->RangeMultiplier(10)->Range(10, 10000)->Unit(benchmark::kMillisecond);

	void BM_load_instances_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::instances(n), state.range(0));
	}

	BENCHMARK(BM_load_instances_c)->RangeMultiplier(10)->Range(100, 100'000)->Unit(benchmark::kMillisecond);

	void BM_load_shared_transforms_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::shared_transforms(n), state.range(0));
	}

	BENCHMARK(BM_load_shared_transforms_c)->RangeMultiplier(10)->Range(100, 100'000)->Unit(benchmark::kMillisecond);

	void BM_load_nested_attributes_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::nested_attributes(n), state.range(0));
	}

	BENCHMARK(BM_load_nested_attributes_c)->RangeMultiplier(10)->Range(10, 10000)->Unit(benchmark::kMillisecond);

	void BM_load_mixed_c(benchmark::State& state) {
		const tpbrt_size_t n = static_cast<tpbrt_size_t>(state.range(0));
		run_load(state, tpbrt_bench::mixed(n), state.range(0));
	}

	BENCHMARK(BM_load_mixed_c)->Arg(100)->Arg(1000)->Arg(10000)->Unit(benchmark::kMillisecond);

	void BM_load_from_file_c(benchmark::State& state) {
		const std::string source = tpbrt_bench::spheres(static_cast<tpbrt_size_t>(state.range(0)));
		const std::string path	 = "tinypbrt_benchmark_scene.pbrt";
		{
			std::ofstream out(path, std::ios::binary);
			out << source;
		}
			for (auto _ : state) {
				tpbrt_scene_t scene;
					if (const tpbrt_result_t res = tpbrt_scene_load_from_file(path.c_str(), &scene); res != TPBRT_SUCCESS) {
						fail(state, res);
						break;
					}
				tpbrt_scene_free(&scene);
			}
		std::remove(path.c_str());
		state.SetBytesProcessed(state.iterations() * static_cast<tpbrt_longlong_t>(source.size()));
	}

	BENCHMARK(BM_load_from_file_c)->Arg(10000)->Unit(benchmark::kMillisecond);

	class loaded_scene : public benchmark::Fixture {
	public:
		void SetUp(benchmark::State& state) override {
			_source = tpbrt_bench::named_materials(static_cast<tpbrt_size_t>(state.range(0)));
			_err	= tpbrt_scene_load_from_memory(_source.c_str(), ".", &_scene);
		}

		void TearDown(benchmark::State&) override {
				if (_err == TPBRT_SUCCESS) { tpbrt_scene_free(&_scene); }
		}

	protected:
		std::string _source;
		tpbrt_scene_t _scene {};
		tpbrt_result_t _err = TPBRT_SUCCESS;
	};

	BENCHMARK_DEFINE_F(loaded_scene, resolve_shape_handles)(benchmark::State& state) {
			if (_err != TPBRT_SUCCESS) {
				fail(state, _err);
				return;
			}
			for (auto _ : state) {
					for (tpbrt_size_t i = 0; i < _scene.shapes.count; ++i) {
						const tpbrt_shape_t& shape		 = _scene.shapes.shapes[i];
						const tpbrt_material_t* material = nullptr;
						const tpbrt_mat4_t* transform	 = nullptr;
						tpbrt_get_material_by_handle(&_scene.materials, shape.material, &material);
						tpbrt_get_transform(&_scene.transforms, shape.transform.start_transform, &transform);
						benchmark::DoNotOptimize(material);
						benchmark::DoNotOptimize(transform);
					}
			}
		state.SetItemsProcessed(state.iterations() * static_cast<tpbrt_longlong_t>(_scene.shapes.count));
	}

	BENCHMARK_REGISTER_F(loaded_scene, resolve_shape_handles)->Arg(1000)->Arg(10000);

	BENCHMARK_DEFINE_F(loaded_scene, material_by_name)(benchmark::State& state) {
			if (_err != TPBRT_SUCCESS) {
				fail(state, _err);
				return;
			}
		std::vector<std::string> names;
			for (tpbrt_longlong_t i = 0; i < state.range(0); ++i) { names.push_back("mat" + std::to_string(i)); }
		tpbrt_size_t next = 0;
			for (auto _ : state) {
				const std::string& name = names[next];
				next					= (next + 1u) % names.size();
				tpbrt_string_t key;
				key.data						 = name.c_str();
				key.size						 = name.size();
				const tpbrt_material_t* material = nullptr;
				benchmark::DoNotOptimize(tpbrt_get_material_by_name(&_scene.materials, key, &material));
				benchmark::DoNotOptimize(material);
			}
		state.SetItemsProcessed(state.iterations());
	}

	BENCHMARK_REGISTER_F(loaded_scene, material_by_name)->Arg(10)->Arg(1000)->Arg(10000);

	void register_scene_file(const std::string& path) {
		benchmark::RegisterBenchmark("BM_load_file/" + path, [path](benchmark::State& state) {
			const std::ifstream in(path, std::ios::binary);
			std::stringstream ss;
			ss << in.rdbuf();
			const tpbrt_longlong_t size = static_cast<tpbrt_longlong_t>(ss.str().size());
				for (auto _ : state) {
					tpbrt_scene_t scene;
					const tpbrt_result_t res = tpbrt_scene_load_from_file(path.c_str(), &scene);
						if (res != TPBRT_SUCCESS) {
							fail(state, res);
							break;
						}
					state.counters["shapes"] = static_cast<tpbrt_double_t>(scene.shapes.count);
					tpbrt_scene_free(&scene);
				}
			state.SetBytesProcessed(state.iterations() * size);
		})->Unit(benchmark::kMillisecond);
	}

} // namespace

int main(int argc, char** argv) {
	benchmark::Initialize(&argc, argv);
		for (tpbrt_int_t i = 1; i < argc; ++i) { register_scene_file(argv[i]); }
	benchmark::RunSpecifiedBenchmarks();
	benchmark::Shutdown();
	return 0;
}
