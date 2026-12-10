#pragma once
#ifndef _TINYPBRT_MSTD_HPP_
#define _TINYPBRT_MSTD_HPP_

// The parts of mstd (https://github.com/MAIPA01/mstd) used by the wrapper: mstd::flags and the assert handlers.

// mstd 1.5.6 takes these from its precompiled header: std::exchange (<utility>), uint8_t ... uint64_t (<cstdint>) and an
// unqualified nullptr_t, which only the standard library of MSVC puts into the global namespace
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace mstd { using std::nullptr_t; } // namespace mstd

#include <mstd/assert_base.hpp>
#include <mstd/flags.hpp>

#endif // _TINYPBRT_MSTD_HPP_
