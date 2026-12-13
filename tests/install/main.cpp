#include <tinypbrt/tinypbrt.hpp>

int main() {
	const auto scene = tpbrt::load_scene_from_memory("WorldBegin\nShape \"sphere\"\n");
	return scene && scene->shapes().size() == 1u ? 0 : 1;
}
