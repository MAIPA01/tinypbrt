#include <tinypbrt/pch.h>

#include <tinypbrt/detail/scene_internal.h>

#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/texture_image_internal.h>

const tpbrt_scene_extension_t* tpbrt_scene_find_extension(const tpbrt_scene_t* const scene,
														  const tpbrt_scene_extension_type_t type) {
		if (scene == TPBRT_NULL || type == TPBRT_SCENE_EXTENSION_TYPE_NONE) { return TPBRT_NULL; }
		for (const tpbrt_scene_extension_t* extension = scene->extensions; extension != TPBRT_NULL; extension = extension->next) {
				if (extension->type == type) { return extension; }
		}
	return TPBRT_NULL;
}

void tpbrt_scene_append_extension(tpbrt_scene_t* const scene, tpbrt_scene_extension_t* const extension) {
	extension->next = TPBRT_NULL;
		if (scene->extensions == TPBRT_NULL) {
			scene->extensions = extension;
			return;
		}

	// extensions are few, walking the chain is cheaper than keeping its end
	tpbrt_scene_extension_t* last = (tpbrt_scene_extension_t*)scene->extensions;
		while (last->next != TPBRT_NULL) { last = (tpbrt_scene_extension_t*)last->next; }
	last->next = extension;
}

void tpbrt_scene_extensions_free(tpbrt_scene_t* const scene) {
	tpbrt_scene_extension_t* extension = (tpbrt_scene_extension_t*)scene->extensions;
		while (extension != TPBRT_NULL) {
			tpbrt_scene_extension_t* const next = (tpbrt_scene_extension_t*)extension->next;
				switch (extension->type) {
					case TPBRT_SCENE_EXTENSION_TYPE_IMAGES: {
						tpbrt_scene_images_free((tpbrt_scene_images_t*)extension);
						break;
					}
					case TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES: {
						tpbrt_scene_texture_images_free((tpbrt_scene_texture_images_t*)extension);
						break;
					}
					default: {
						break;
					}
				}
			tpbrt_free(extension);
			extension = next;
		}
	scene->extensions = TPBRT_NULL;
}
