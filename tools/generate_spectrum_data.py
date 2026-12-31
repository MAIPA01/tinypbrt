#!/usr/bin/env python3
"""Generates src/c/src/tinypbrt/detail/spectrum_data.c from the pbrt-v4 sources.

The spectral data (CIE 1931 color matching functions, standard illuminants, metals, glasses) and the RGB color spaces
come from pbrt-v4 (https://github.com/mmp/pbrt-v4), Copyright(c) 1998-2020 Matt Pharr, Wenzel Jakob, and Greg Humphreys,
licensed under the Apache License, Version 2.0 (see licenses/pbrt-v4-LICENSE.txt).

What this script changes compared to pbrt-v4: the arrays are converted to C (pairs of wavelength and value), every
named spectrum is stored exactly as PiecewiseLinearSpectrum::FromInterleaved() builds it (extended to 360-830 nm and,
for illuminants, normalized to a luminance of 1) and the RGB color space matrices are precomputed the same way as the
RGBColorSpace constructor does it.

usage: generate_spectrum_data.py <pbrt-v4 checkout> <output .c file>
"""
import re
import sys

LAMBDA_MIN, LAMBDA_MAX = 360, 830
CIE_Y_INTEGRAL = 106.856895

# tpbrt_spectrum_builtin_t order: (pbrt name, pbrt array, normalize)
BUILTINS = [
    ("glass-BK7", "GlassBK7_eta", False), ("glass-BAF10", "GlassBAF10_eta", False),
    ("glass-FK51A", "GlassFK51A_eta", False), ("glass-LASF9", "GlassLASF9_eta", False),
    ("glass-F5", "GlassSF5_eta", False), ("glass-F10", "GlassSF10_eta", False), ("glass-F11", "GlassSF11_eta", False),
    ("metal-Ag-eta", "Ag_eta", False), ("metal-Ag-k", "Ag_k", False), ("metal-Al-eta", "Al_eta", False),
    ("metal-Al-k", "Al_k", False), ("metal-Au-eta", "Au_eta", False), ("metal-Au-k", "Au_k", False),
    ("metal-Cu-eta", "Cu_eta", False), ("metal-Cu-k", "Cu_k", False), ("metal-CuZn-eta", "CuZn_eta", False),
    ("metal-CuZn-k", "CuZn_k", False), ("metal-MgO-eta", "MgO_eta", False), ("metal-MgO-k", "MgO_k", False),
    ("metal-TiO2-eta", "TiO2_eta", False), ("metal-TiO2-k", "TiO2_k", False),
    ("stdillum-A", "CIE_Illum_A", True), ("stdillum-D50", "CIE_Illum_D5000", True),
    ("stdillum-D65", "CIE_Illum_D6500", True),
] + [("stdillum-F%d" % i, "CIE_Illum_F%d" % i, True) for i in range(1, 13)] + [
    ("illum-acesD60", "ACES_Illum_D60", True),
]

# tpbrt_color_space_t order, primaries and illuminant from pbrt-v4 src/pbrt/util/colorspace.cpp
COLOR_SPACES = [
    ("ACES2065-1", (0.7347, 0.2653), (0.0, 1.0), (0.0001, -0.077), "illum-acesD60"),
    ("Rec2020", (0.708, 0.292), (0.170, 0.797), (0.131, 0.046), "stdillum-D65"),
    ("DCI-P3", (0.68, 0.32), (0.265, 0.690), (0.15, 0.06), "stdillum-D65"),
    ("sRGB", (0.64, 0.33), (0.3, 0.6), (0.15, 0.06), "stdillum-D65"),
]


def read_arrays(source):
    arrays = {}
    for m in re.finditer(r"const Float (\w+)\[[^\]]*\]\s*=\s*\{(.*?)\};", source, re.S):
        body = re.sub(r"//[^\n]*", "", m.group(2))
        arrays[m.group(1)] = [float(v) for v in body.replace("\n", " ").split(",") if v.strip()]
    return arrays


def piecewise_eval(lam, val, x):
    # PiecewiseLinearSpectrum::operator(): zero outside of the samples
    if not lam or x < lam[0] or x > lam[-1]:
        return 0.0
    lo, hi = 0, len(lam) - 1
    while hi - lo > 1:
        mid = (lo + hi) // 2
        if lam[mid] <= x:
            lo = mid
        else:
            hi = mid
    if lam[lo] == x or lo == len(lam) - 1:
        return val[lo]
    t = (x - lam[lo]) / (lam[lo + 1] - lam[lo])
    return val[lo] * (1 - t) + val[lo + 1] * t


def from_interleaved(samples, normalize, cie_y):
    lam, val = samples[0::2], samples[1::2]
    if lam[0] > LAMBDA_MIN:
        lam, val = [LAMBDA_MIN - 1] + lam, [val[0]] + val
    if lam[-1] < LAMBDA_MAX:
        lam, val = lam + [LAMBDA_MAX + 1], val + [val[-1]]
    if normalize:
        y = sum(piecewise_eval(lam, val, l) * cie_y[l - LAMBDA_MIN] for l in range(LAMBDA_MIN, LAMBDA_MAX + 1))
        val = [v * CIE_Y_INTEGRAL / y for v in val]
    return lam, val


def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


def mat_inv(m):
    (a, b, c), (d, e, f), (g, h, i) = m
    det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
    return [[(e * i - f * h) / det, (c * h - b * i) / det, (b * f - c * e) / det],
            [(f * g - d * i) / det, (a * i - c * g) / det, (c * d - a * f) / det],
            [(d * h - e * g) / det, (b * g - a * h) / det, (a * e - b * d) / det]]


def xyz_from_xy(xy, y=1.0):
    return [xy[0] * y / xy[1], y, (1 - xy[0] - xy[1]) * y / xy[1]] if xy[1] != 0 else [0.0, 0.0, 0.0]


def fmt(v):
    return "%.9gf" % v if "e" in "%.9g" % v or "." in "%.9g" % v else "%.1ff" % v


def main():
    pbrt, out = sys.argv[1], sys.argv[2]
    source = open(pbrt + "/src/pbrt/util/spectrum.cpp", encoding="utf-8").read()
    arrays = read_arrays(source)
    cie = {k: arrays["CIE_" + k] for k in ("X", "Y", "Z", "lambda")}
    assert cie["lambda"] == [float(l) for l in range(LAMBDA_MIN, LAMBDA_MAX + 1)]

    spectra = {name: from_interleaved(arrays[array], norm, cie["Y"]) for name, array, norm in BUILTINS}

    spaces = []
    for name, r, g, b, illum in COLOR_SPACES:
        lam, val = spectra[illum]
        w = [sum(piecewise_eval(lam, val, l) * cie[c][l - LAMBDA_MIN] for l in range(LAMBDA_MIN, LAMBDA_MAX + 1))
             / CIE_Y_INTEGRAL for c in ("X", "Y", "Z")]
        R, G, B = xyz_from_xy(r), xyz_from_xy(g), xyz_from_xy(b)
        rgb = [[R[0], G[0], B[0]], [R[1], G[1], B[1]], [R[2], G[2], B[2]]]
        inv = mat_inv(rgb)
        c = [sum(inv[i][k] * w[k] for k in range(3)) for i in range(3)]
        xyz_from_rgb = mat_mul(rgb, [[c[0], 0, 0], [0, c[1], 0], [0, 0, c[2]]])
        spaces.append((name, mat_inv(xyz_from_rgb), illum))

    o = []
    o.append("""// Generated by tools/generate_spectrum_data.py, do not edit.
//
// Spectral data and RGB color spaces from pbrt-v4 (https://github.com/mmp/pbrt-v4, src/pbrt/util/spectrum.cpp and
// src/pbrt/util/colorspace.cpp):
//   pbrt is Copyright(c) 1998-2020 Matt Pharr, Wenzel Jakob, and Greg Humphreys.
//   The pbrt source code is licensed under the Apache License, Version 2.0 (licenses/pbrt-v4-LICENSE.txt).
//   SPDX-License-Identifier: Apache-2.0
// Glass data in pbrt-v4 comes from https://refractiveindex.info (public domain, CC0).
//
// This file is licensed under the Apache License, Version 2.0, not under the tinypbrt license.
// Changes made to the original data: converted to C arrays of (wavelength, value) pairs, every spectrum is stored as
// pbrt-v4 PiecewiseLinearSpectrum::FromInterleaved() builds it (extended to 360-830 nm, illuminants normalized to a
// luminance of 1) and the color space matrices are precomputed like in the pbrt-v4 RGBColorSpace constructor.

#include <tinypbrt/pch.h>

#include <tinypbrt/detail/spectrum_data_internal.h>

// clang-format off
""")
    for c in ("X", "Y", "Z"):
        o.append("const tpbrt_float_t TPBRT_CIE_%s[TPBRT_CIE_SAMPLES] = {" % c)
        vals = [fmt(v) for v in cie[c]]
        for i in range(0, len(vals), 8):
            o.append("\t" + ", ".join(vals[i:i + 8]) + ",")
        o.append("};\n")
    for name, array, norm in BUILTINS:
        lam, val = spectra[name]
        o.append("/// @brief %s (pbrt-v4 %s%s)." % (name, array, ", normalized" if norm else ""))
        o.append("static const tpbrt_wavelength_t SPECTRUM_%s[] = {" % array.upper())
        pairs = ["{ %s, %s }" % (fmt(l), fmt(v)) for l, v in zip(lam, val)]
        for i in range(0, len(pairs), 4):
            o.append("\t" + ", ".join(pairs[i:i + 4]) + ",")
        o.append("};\n")
    o.append("const tpbrt_builtin_spectrum_data_t TPBRT_BUILTIN_SPECTRA[TPBRT_SPECTRUM_BUILTIN_MAX_NUM + 1] = {")
    for name, array, norm in BUILTINS:
        o.append("\t{ SPECTRUM_%s, sizeof(SPECTRUM_%s) / sizeof(SPECTRUM_%s[0]) }, // %s" % ((array.upper(),) * 3 + (name,)))
    o.append("};\n")
    builtin_enum = {"illum-acesD60": "TPBRT_SPECTRUM_BUILTIN_ILLUM_ACES_D60", "stdillum-D65": "TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65"}
    o.append("const tpbrt_color_space_data_t TPBRT_COLOR_SPACES[TPBRT_COLOR_SPACE_MAX_NUM + 1] = {")
    for name, m, illum in spaces:
        rows = ", ".join("{ %s }" % ", ".join("%.17g" % v for v in row) for row in m)
        o.append("\t{ { %s }, %s }, // %s" % (rows, builtin_enum[illum], name))
    o.append("};")
    o.append("// clang-format on")
    open(out, "w", encoding="utf-8", newline="\n").write("\n".join(o) + "\n")


if __name__ == "__main__":
    main()
