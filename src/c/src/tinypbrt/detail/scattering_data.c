// Measured scattering coefficients from pbrt-v4 (https://github.com/mmp/pbrt-v4, src/pbrt/media.cpp,
// GetMediumScatteringProperties):
//   pbrt is Copyright(c) 1998-2020 Matt Pharr, Wenzel Jakob, and Greg Humphreys.
//   The pbrt source code is licensed under the Apache License, Version 2.0 (licenses/pbrt-v4-LICENSE.txt).
//   SPDX-License-Identifier: Apache-2.0
//
// This file is licensed under the Apache License, Version 2.0, not under the tinypbrt license.
// Changes made to the original data: the table is indexed by tpbrt_scattering_builtin_t instead of names and the values
// are float literals.

#include <tinypbrt/pch.h>

#include <tinypbrt/detail/scattering_internal.h>

#include <tinypbrt/detail/color_internal.h>

// clang-format off
void tpbrt_scattering_builtin_sigma(const tpbrt_scattering_builtin_t builtin, tpbrt_rgb_t* const out_sigma_a,
  tpbrt_rgb_t* const out_sigma_s) {
	// pbrt-v4 GetMediumScatteringProperties (media.cpp): reduced scattering (sigma_prime_s) and absorption coefficients
	// in mm^-1, rgb of sRGB. Jensen et al. "A Practical Model for Subsurface Light Transport" (SIGGRAPH 2001) and
	// Narasimhan et al. "Acquiring Scattering Properties of Participating Media by Dilution" (SIGGRAPH 2006).
	static const tpbrt_rgb_t SIGMAS[TPBRT_SCATTERING_BUILTIN_MAX_NUM + 1][2] = {
		{ TPBRT_RGB_INIT(2.29f, 2.39f, 1.97f), TPBRT_RGB_INIT(0.0030f, 0.0034f, 0.046f) }, // Apple
		{ TPBRT_RGB_INIT(0.15f, 0.21f, 0.38f), TPBRT_RGB_INIT(0.015f, 0.077f, 0.19f) }, // Chicken1
		{ TPBRT_RGB_INIT(0.19f, 0.25f, 0.32f), TPBRT_RGB_INIT(0.018f, 0.088f, 0.20f) }, // Chicken2
		{ TPBRT_RGB_INIT(7.38f, 5.47f, 3.15f), TPBRT_RGB_INIT(0.0002f, 0.0028f, 0.0163f) }, // Cream
		{ TPBRT_RGB_INIT(0.18f, 0.07f, 0.03f), TPBRT_RGB_INIT(0.061f, 0.97f, 1.45f) }, // Ketchup
		{ TPBRT_RGB_INIT(2.19f, 2.62f, 3.00f), TPBRT_RGB_INIT(0.0021f, 0.0041f, 0.0071f) }, // Marble
		{ TPBRT_RGB_INIT(0.68f, 0.70f, 0.55f), TPBRT_RGB_INIT(0.0024f, 0.0090f, 0.12f) }, // Potato
		{ TPBRT_RGB_INIT(0.70f, 1.22f, 1.90f), TPBRT_RGB_INIT(0.0014f, 0.0025f, 0.0142f) }, // Skimmilk
		{ TPBRT_RGB_INIT(0.74f, 0.88f, 1.01f), TPBRT_RGB_INIT(0.032f, 0.17f, 0.48f) }, // Skin1
		{ TPBRT_RGB_INIT(1.09f, 1.59f, 1.79f), TPBRT_RGB_INIT(0.013f, 0.070f, 0.145f) }, // Skin2
		{ TPBRT_RGB_INIT(11.6f, 20.4f, 14.9f), TPBRT_RGB_INIT(0.00f, 0.00f, 0.00f) }, // Spectralon
		{ TPBRT_RGB_INIT(2.55f, 3.21f, 3.77f), TPBRT_RGB_INIT(0.0011f, 0.0024f, 0.014f) }, // Wholemilk
		{ TPBRT_RGB_INIT(0.89187f, 1.5136f, 2.532f), TPBRT_RGB_INIT(0.002875f, 0.00575f, 0.0115f) }, // Lowfat Milk
		{ TPBRT_RGB_INIT(2.4858f, 3.1669f, 4.5214f), TPBRT_RGB_INIT(0.0025556f, 0.0051111f, 0.012778f) }, // Reduced Milk
		{ TPBRT_RGB_INIT(4.5513f, 5.8294f, 7.136f), TPBRT_RGB_INIT(0.0015333f, 0.0046f, 0.019933f) }, // Regular Milk
		{ TPBRT_RGB_INIT(0.72378f, 0.84557f, 1.0247f), TPBRT_RGB_INIT(4.7984f, 6.5751f, 8.8493f) }, // Espresso
		{ TPBRT_RGB_INIT(0.31602f, 0.38538f, 0.48131f), TPBRT_RGB_INIT(3.772f, 5.8228f, 7.82f) }, // Mint Mocha Coffee
		{ TPBRT_RGB_INIT(0.30576f, 0.34233f, 0.61664f), TPBRT_RGB_INIT(0.0014375f, 0.0071875f, 0.035937f) }, // Lowfat Soy Milk
		{ TPBRT_RGB_INIT(0.59223f, 0.73866f, 1.4693f), TPBRT_RGB_INIT(0.0019167f, 0.0095833f, 0.065167f) }, // Regular Soy Milk
		{ TPBRT_RGB_INIT(0.64925f, 0.83916f, 1.1057f), TPBRT_RGB_INIT(0.0115f, 0.0368f, 0.1564f) }, // Lowfat Chocolate Milk
		{ TPBRT_RGB_INIT(1.4585f, 2.1289f, 2.9527f), TPBRT_RGB_INIT(0.010063f, 0.043125f, 0.14375f) }, // Regular Chocolate Milk
		{ TPBRT_RGB_INIT(8.9053e-05f, 8.372e-05f, 0.0f), TPBRT_RGB_INIT(0.10014f, 0.16503f, 0.2468f) }, // Coke
		{ TPBRT_RGB_INIT(6.1697e-05f, 4.2564e-05f, 0.0f), TPBRT_RGB_INIT(0.091641f, 0.14158f, 0.20729f) }, // Pepsi
		{ TPBRT_RGB_INIT(6.0306e-06f, 6.4139e-06f, 6.5504e-06f), TPBRT_RGB_INIT(0.001886f, 0.0018308f, 0.0020025f) }, // Sprite
		{ TPBRT_RGB_INIT(0.0024574f, 0.003007f, 0.0037325f), TPBRT_RGB_INIT(0.024794f, 0.019289f, 0.008878f) }, // Gatorade
		{ TPBRT_RGB_INIT(1.7982e-05f, 1.3758e-05f, 1.2023e-05f), TPBRT_RGB_INIT(0.010782f, 0.011855f, 0.023997f) }, // Chardonnay
		{ TPBRT_RGB_INIT(1.7501e-05f, 1.9069e-05f, 1.288e-05f), TPBRT_RGB_INIT(0.012072f, 0.016184f, 0.019843f) }, // White Zinfandel
		{ TPBRT_RGB_INIT(2.1129e-05f, 0.0f, 0.0f), TPBRT_RGB_INIT(0.11632f, 0.25191f, 0.29434f) }, // Merlot
		{ TPBRT_RGB_INIT(2.4356e-05f, 2.4079e-05f, 1.0564e-05f), TPBRT_RGB_INIT(0.011492f, 0.024911f, 0.057786f) }, // Budweiser Beer
		{ TPBRT_RGB_INIT(5.0922e-05f, 4.301e-05f, 0.0f), TPBRT_RGB_INIT(0.006164f, 0.013984f, 0.034983f) }, // Coors Light Beer
		{ TPBRT_RGB_INIT(0.0024035f, 0.0031373f, 0.003991f), TPBRT_RGB_INIT(0.0033542f, 0.014892f, 0.026297f) }, // Clorox
		{ TPBRT_RGB_INIT(0.00013612f, 0.00015836f, 0.000227f), TPBRT_RGB_INIT(0.012957f, 0.023741f, 0.052184f) }, // Apple Juice
		{ TPBRT_RGB_INIT(0.00010402f, 0.00011646f, 7.8139e-05f), TPBRT_RGB_INIT(0.039437f, 0.094223f, 0.12426f) }, // Cranberry Juice
		{ TPBRT_RGB_INIT(5.382e-05f, 0.0f, 0.0f), TPBRT_RGB_INIT(0.10404f, 0.23958f, 0.29325f) }, // Grape Juice
		{ TPBRT_RGB_INIT(0.011002f, 0.010927f, 0.011036f), TPBRT_RGB_INIT(0.085867f, 0.18314f, 0.25262f) }, // Ruby Grapefruit Juice
		{ TPBRT_RGB_INIT(0.22826f, 0.23998f, 0.32748f), TPBRT_RGB_INIT(0.0138f, 0.018831f, 0.056781f) }, // White Grapefruit Juice
		{ TPBRT_RGB_INIT(0.0007176f, 0.0008303f, 0.0009016f), TPBRT_RGB_INIT(0.014107f, 0.045693f, 0.061717f) }, // Shampoo
		{ TPBRT_RGB_INIT(0.00015671f, 0.00015947f, 1.518e-05f), TPBRT_RGB_INIT(0.01449f, 0.05796f, 0.075823f) }, // Strawberry Shampoo
		{ TPBRT_RGB_INIT(0.023805f, 0.028804f, 0.034306f), TPBRT_RGB_INIT(0.084621f, 0.15688f, 0.20365f) }, // Head & Shoulders Shampoo
		{ TPBRT_RGB_INIT(0.040224f, 0.045264f, 0.051081f), TPBRT_RGB_INIT(2.4288f, 4.5757f, 7.2127f) }, // Lemon Tea Powder
		{ TPBRT_RGB_INIT(0.00015617f, 0.00017482f, 0.0001762f), TPBRT_RGB_INIT(0.001449f, 0.003441f, 0.007863f) }, // Orange Powder
		{ TPBRT_RGB_INIT(0.00012103f, 0.00013073f, 0.00012528f), TPBRT_RGB_INIT(0.001165f, 0.002366f, 0.003195f) }, // Pink Lemonade Powder
		{ TPBRT_RGB_INIT(1.8436f, 2.5851f, 2.1662f), TPBRT_RGB_INIT(35.844f, 49.547f, 61.084f) }, // Cappuccino Powder
		{ TPBRT_RGB_INIT(0.027333f, 0.032451f, 0.031979f), TPBRT_RGB_INIT(0.28415f, 0.3257f, 0.34148f) }, // Salt Powder
		{ TPBRT_RGB_INIT(0.00022272f, 0.00025513f, 0.000271f), TPBRT_RGB_INIT(0.012638f, 0.031051f, 0.050124f) }, // Sugar Powder
		{ TPBRT_RGB_INIT(2.7979f, 3.5452f, 4.3365f), TPBRT_RGB_INIT(17.502f, 27.004f, 35.433f) }, // Suisse Mocha Powder
		{ TPBRT_RGB_INIT(0.0001764f, 0.00032095f, 0.00019617f), TPBRT_RGB_INIT(0.031845f, 0.031324f, 0.030147f) }, // Pacific Ocean Surface Water
	};
	// clang-format on
	*out_sigma_s = SIGMAS[builtin][0];
	*out_sigma_a = SIGMAS[builtin][1];
}
