/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_HPP_
#define _TINYPBRT_HPP_

/**
 * @defgroup tinypbrt_cpp C++ wrapper
 * @brief Header-only C++20 wrapper of the C API (<tinypbrt/tinypbrt.hpp>, namespace tpbrt, import tinypbrt;).
 * @ingroup tinypbrt
 */

#include <tinypbrt/detail/cpp/config.hpp>
#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/tinypbrt.h>

#include <tinypbrt/detail/cpp/accelerator.hpp>
#include <tinypbrt/detail/cpp/allocator.hpp>
#include <tinypbrt/detail/cpp/assert.hpp>
#include <tinypbrt/detail/cpp/camera.hpp>
#include <tinypbrt/detail/cpp/color.hpp>
#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/coord.hpp>
#include <tinypbrt/detail/cpp/extension.hpp>
#include <tinypbrt/detail/cpp/film.hpp>
#include <tinypbrt/detail/cpp/filter.hpp>
#include <tinypbrt/detail/cpp/image.hpp>
#include <tinypbrt/detail/cpp/integrator.hpp>
#include <tinypbrt/detail/cpp/light.hpp>
#include <tinypbrt/detail/cpp/load_options.hpp>
#include <tinypbrt/detail/cpp/material.hpp>
#include <tinypbrt/detail/cpp/math.hpp>
#include <tinypbrt/detail/cpp/media.hpp>
#include <tinypbrt/detail/cpp/object.hpp>
#include <tinypbrt/detail/cpp/object_instance.hpp>
#include <tinypbrt/detail/cpp/options.hpp>
#include <tinypbrt/detail/cpp/result.hpp>
#include <tinypbrt/detail/cpp/sampler.hpp>
#include <tinypbrt/detail/cpp/scene.hpp>
#include <tinypbrt/detail/cpp/shape.hpp>
#include <tinypbrt/detail/cpp/texture.hpp>
#include <tinypbrt/detail/cpp/transform.hpp>

#endif // _TINYPBRT_HPP_
