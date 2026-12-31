/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_MSTD_HPP_
#define _TINYPBRT_MSTD_HPP_

// The parts of mstd (https://github.com/MAIPA01/mstd) used by the wrapper: mstd::flags, mstd::unique_types, mstd::vec,
// mstd::mat, mstd::hash_append, mstd::add_overflow and the assert handlers.
#include <mstd/assert_base.hpp>
#include <mstd/flags.hpp>
#include <mstd/hash.hpp>
#include <mstd/management_types.hpp>
#include <mstd/mat.hpp>
#include <mstd/overflow_operations.hpp>
#include <mstd/vec.hpp>

#endif // _TINYPBRT_MSTD_HPP_
