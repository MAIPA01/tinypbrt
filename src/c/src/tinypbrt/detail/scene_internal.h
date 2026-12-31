#pragma once
#ifndef _TINYPBRT_SCENE_INTERNAL_H_
#define _TINYPBRT_SCENE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/scene.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @brief Private data of a scene.
	 * @ingroup scene-private
	 */
	struct tpbrt_scene_internal_t {
		/// @brief Copy of the custom allocator (valid when has_allocator is TPBRT_TRUE), the first member: the block of
		/// the internal data and every block of the scene belong to it (tpbrt_malloc_allocator_owner()).
		tpbrt_allocator_t allocator;
		/// @brief TPBRT_TRUE when the scene was loaded with a custom allocator.
		tpbrt_bool_t has_allocator;
	};

	_TPBRT_STATIC_ASSERT(offsetof(tpbrt_scene_internal_t, allocator) == 0u, "the copy of the allocator starts its own block");

	/**
	 * @brief Appends an extension to the chain of the scene, the scene takes ownership of it.
	 * @param scene Scene.
	 * @param extension Extension allocated with tpbrt_malloc() (next is set to TPBRT_NULL).
	 * @ingroup scene-private
	 */
	void tpbrt_scene_append_extension(tpbrt_scene_t* scene, tpbrt_scene_extension_t* extension);

	/**
	 * @brief Frees every extension of the scene (inside the memory scope of the scene).
	 * @param scene Scene.
	 * @ingroup scene-private
	 */
	void tpbrt_scene_extensions_free(tpbrt_scene_t* scene);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SCENE_INTERNAL_H_
