#pragma once
#ifndef _TINYPBRT_H_
#define _TINYPBRT_H_

/**
 * @defgroup tinypbrt tinypbrt
 * @brief pbrt-v4 scene loader in C11 with a header-only C++20 wrapper.
 * More information about the pbrt-v4 file format can be found at https://pbrt.org/fileformat-v4.
 */

/**
 * @defgroup tinypbrt_c C API
 * @brief Library for parsing pbrt-v4 files in C11 (<tinypbrt/tinypbrt.h>).
 * @ingroup tinypbrt
 */

#include <tinypbrt/detail/fwd.h>

#include <tinypbrt/detail/accelerator.h>
#include <tinypbrt/detail/allocator.h>
#include <tinypbrt/detail/camera.h>
#include <tinypbrt/detail/color.h>
#include <tinypbrt/detail/common.h>
#include <tinypbrt/detail/coord.h>
#include <tinypbrt/detail/export.h>
#include <tinypbrt/detail/extension.h>
#include <tinypbrt/detail/film.h>
#include <tinypbrt/detail/filter.h>
#include <tinypbrt/detail/image.h>
#include <tinypbrt/detail/integrator.h>
#include <tinypbrt/detail/light.h>
#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/material.h>
#include <tinypbrt/detail/math.h>
#include <tinypbrt/detail/media.h>
#include <tinypbrt/detail/object.h>
#include <tinypbrt/detail/object_instance.h>
#include <tinypbrt/detail/options.h>
#include <tinypbrt/detail/result.h>
#include <tinypbrt/detail/sampler.h>
#include <tinypbrt/detail/scene.h>
#include <tinypbrt/detail/shape.h>
#include <tinypbrt/detail/texture.h>
#include <tinypbrt/detail/version.h>

#endif // _TINYPBRT_H_
