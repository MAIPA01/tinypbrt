// The C++ wrapper without exceptions (-fno-exceptions): GoogleTest needs them, so it is a program without it. The macros
// _TPBRT_TRY and _TPBRT_CATCH_ALL handle the exceptions of callbacks and standard allocators, without exceptions there are none.
#include <tinypbrt/tinypbrt.hpp>

#include <cstdlib>
#include <memory_resource>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}
} // namespace

int main() {
	const auto loaded = tpbrt::load_scene_from_memory("WorldBegin\nMakeNamedMaterial \"gold\" \"string type\" \"conductor\"\n"
													  "NamedMaterial \"gold\"\nShape \"sphere\" \"float radius\" 2\n");
	require(loaded.has_value());
	require(loaded->shapes().size() == 1u);
	require(loaded->shapes()[0].as_sphere()->radius() == 2.0f);
	require(loaded->materials().at("gold")->type() == tpbrt::material_type::Conductor);
	require(tpbrt::load_scene_from_memory("WorldBegin\nShape \"unknown\"\n").get_error() == tpbrt::result::InvalidShapeType);

	// a scene in the blocks of a standard allocator
	std::pmr::monotonic_buffer_resource resource;
	std::pmr::polymorphic_allocator<std::byte> pmr(&resource);
	const tpbrt::allocator allocator(pmr);
	const auto from_pmr =
	  tpbrt::load_scene_from_memory("WorldBegin\nShape \"disk\"\n", ".", tpbrt::load_options().set_allocator(allocator));
	require(from_pmr.has_value() && from_pmr->shapes()[0].type() == tpbrt::shape_type::Disk);
	return 0;
}
