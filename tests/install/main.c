#include <tinypbrt/tinypbrt.h>

int main(void) {
	static const char Scene[] = "WorldBegin\nShape \"sphere\"\n";
	tpbrt_scene_t scene;
	const tpbrt_result_t res = tpbrt_scene_load_from_memory(Scene, ".", &scene);
		if (res != TPBRT_SUCCESS) { return 1; }
	const int ok = scene.shapes.count == 1u;
	tpbrt_scene_free(&scene);
	return ok ? 0 : 1;
}
