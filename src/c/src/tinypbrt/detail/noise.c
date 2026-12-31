#include <tinypbrt/pch.h>

#include <tinypbrt/detail/noise_internal.h>

/**
 * @brief Size of the permutation table.
 * @ingroup noise-private
 */
#define TPBRT_NOISE_PERM_SIZE 256

/**
 * @brief Permutation table of pbrt-v4 (Ken Perlin's reference table). pbrt-v4 stores it twice; indices are wrapped here
 * instead, which gives the same values.
 * @ingroup noise-private
 */
_TPBRT_CONSTANT tpbrt_byte_t TPBRT_NOISE_PERM[TPBRT_NOISE_PERM_SIZE] = {
	/* clang-format off */
	151, 160, 137,  91,  90,  15, 131,  13, 201,  95,  96,  53, 194, 233,   7, 225,
	140,  36, 103,  30,  69, 142,   8,  99,  37, 240,  21,  10,  23, 190,   6, 148,
	247, 120, 234,  75,   0,  26, 197,  62,  94, 252, 219, 203, 117,  35,  11,  32,
	 57, 177,  33,  88, 237, 149,  56,  87, 174,  20, 125, 136, 171, 168,  68, 175,
	 74, 165,  71, 134, 139,  48,  27, 166,  77, 146, 158, 231,  83, 111, 229, 122,
	 60, 211, 133, 230, 220, 105,  92,  41,  55,  46, 245,  40, 244, 102, 143,  54,
	 65,  25,  63, 161,   1, 216,  80,  73, 209,  76, 132, 187, 208,  89,  18, 169,
	200, 196, 135, 130, 116, 188, 159,  86, 164, 100, 109, 198, 173, 186,   3,  64,
	 52, 217, 226, 250, 124, 123,   5, 202,  38, 147, 118, 126, 255,  82,  85, 212,
	207, 206,  59, 227,  47,  16,  58,  17, 182, 189,  28,  42, 223, 183, 170, 213,
	119, 248, 152,   2,  44, 154, 163,  70, 221, 153, 101, 155, 167,  43, 172,   9,
	129,  22,  39, 253,  19,  98, 108, 110,  79, 113, 224, 232, 178, 185, 112, 104,
	218, 246,  97, 228, 251,  34, 242, 193, 238, 210, 144,  12, 191, 179, 162, 241,
	 81,  51, 145, 235, 249,  14, 239, 107,  49, 192, 214,  31, 181, 199, 106, 157,
	184,  84, 204, 176, 115, 121,  50,  45, 127,   4, 150, 254, 138, 236, 205,  93,
	222, 114,  67,  29,  24,  72, 243, 141, 128, 195,  78,  66, 215,  61, 156, 180,
	/* clang-format on */
};

/**
 * @brief Wraps an index into the permutation table (x & 255 of pbrt-v4, also for negative values).
 * @ingroup noise-private
 */
static tpbrt_int_t tpbrt_noise_wrap(const tpbrt_int_t value) {
	return ((value % TPBRT_NOISE_PERM_SIZE) + TPBRT_NOISE_PERM_SIZE) % TPBRT_NOISE_PERM_SIZE;
}

/**
 * @brief Gradient of a lattice point dotted with the offset (Grad of pbrt-v4).
 * @ingroup noise-private
 */
static tpbrt_float_t tpbrt_noise_grad(const tpbrt_int_t x, const tpbrt_int_t y, const tpbrt_int_t z, const tpbrt_float_t dx,
  const tpbrt_float_t dy, const tpbrt_float_t dz) {
	_TPBRT_CONSTANT tpbrt_int_t GRADIENT_MASK = 15;
	_TPBRT_CONSTANT tpbrt_int_t FIRST_HALF	  = 8;
	_TPBRT_CONSTANT tpbrt_int_t FIRST_QUARTER = 4;
	_TPBRT_CONSTANT tpbrt_int_t USE_DX_A	  = 12;
	_TPBRT_CONSTANT tpbrt_int_t USE_DX_B	  = 13;
	const tpbrt_int_t h =
	  TPBRT_NOISE_PERM[tpbrt_noise_wrap(TPBRT_NOISE_PERM[tpbrt_noise_wrap(TPBRT_NOISE_PERM[tpbrt_noise_wrap(x)] + y)] + z)] &
	  GRADIENT_MASK;
	const tpbrt_bool_t special = h == USE_DX_A || h == USE_DX_B ? TPBRT_TRUE : TPBRT_FALSE;
	const tpbrt_float_t u	   = h < FIRST_HALF || special == TPBRT_TRUE ? dx : dy;
	const tpbrt_float_t v	   = h < FIRST_QUARTER || special == TPBRT_TRUE ? dy : dz;
	return ((h & 1) != 0 ? -u : u) + ((h & 2) != 0 ? -v : v);
}

/**
 * @brief Smooth weight 6t^5 - 15t^4 + 10t^3 (NoiseWeight of pbrt-v4).
 * @ingroup noise-private
 */
static tpbrt_float_t tpbrt_noise_weight(const tpbrt_float_t t) {
	_TPBRT_CONSTANT tpbrt_float_t A = 6.0f;
	_TPBRT_CONSTANT tpbrt_float_t B = 15.0f;
	_TPBRT_CONSTANT tpbrt_float_t C = 10.0f;
	// the powers are multiplied in the order of Pow<n> of pbrt-v4, so the rounding is the same
	const tpbrt_float_t t2			= t * t;
	const tpbrt_float_t t3			= t2 * t;
	const tpbrt_float_t t4			= t2 * t2;
	const tpbrt_float_t t5			= t4 * t;
	return A * t5 - B * t4 + C * t3;
}

/**
 * @brief Linear interpolation (Lerp of pbrt-v4).
 * @ingroup noise-private
 */
static tpbrt_float_t tpbrt_noise_lerp(const tpbrt_float_t t, const tpbrt_float_t a, const tpbrt_float_t b) {
	return (1.0f - t) * a + t * b;
}

tpbrt_float_t tpbrt_noise(tpbrt_float_t x, tpbrt_float_t y, tpbrt_float_t z) {
	// large coordinates would overflow the integer cell indices
	_TPBRT_CONSTANT tpbrt_float_t PERIOD = (tpbrt_float_t)(1 << 30);
	x									 = fmodf(x, PERIOD);
	y									 = fmodf(y, PERIOD);
	z									 = fmodf(z, PERIOD);
	const tpbrt_int_t ix				 = (tpbrt_int_t)floorf(x);
	const tpbrt_int_t iy				 = (tpbrt_int_t)floorf(y);
	const tpbrt_int_t iz				 = (tpbrt_int_t)floorf(z);
	const tpbrt_float_t dx				 = x - (tpbrt_float_t)ix;
	const tpbrt_float_t dy				 = y - (tpbrt_float_t)iy;
	const tpbrt_float_t dz				 = z - (tpbrt_float_t)iz;
	const tpbrt_int_t x0				 = tpbrt_noise_wrap(ix);
	const tpbrt_int_t y0				 = tpbrt_noise_wrap(iy);
	const tpbrt_int_t z0				 = tpbrt_noise_wrap(iz);

	const tpbrt_float_t w000			 = tpbrt_noise_grad(x0, y0, z0, dx, dy, dz);
	const tpbrt_float_t w100			 = tpbrt_noise_grad(x0 + 1, y0, z0, dx - 1.0f, dy, dz);
	const tpbrt_float_t w010			 = tpbrt_noise_grad(x0, y0 + 1, z0, dx, dy - 1.0f, dz);
	const tpbrt_float_t w110			 = tpbrt_noise_grad(x0 + 1, y0 + 1, z0, dx - 1.0f, dy - 1.0f, dz);
	const tpbrt_float_t w001			 = tpbrt_noise_grad(x0, y0, z0 + 1, dx, dy, dz - 1.0f);
	const tpbrt_float_t w101			 = tpbrt_noise_grad(x0 + 1, y0, z0 + 1, dx - 1.0f, dy, dz - 1.0f);
	const tpbrt_float_t w011			 = tpbrt_noise_grad(x0, y0 + 1, z0 + 1, dx, dy - 1.0f, dz - 1.0f);
	const tpbrt_float_t w111			 = tpbrt_noise_grad(x0 + 1, y0 + 1, z0 + 1, dx - 1.0f, dy - 1.0f, dz - 1.0f);

	const tpbrt_float_t wx				 = tpbrt_noise_weight(dx);
	const tpbrt_float_t wy				 = tpbrt_noise_weight(dy);
	const tpbrt_float_t wz				 = tpbrt_noise_weight(dz);
	const tpbrt_float_t x00				 = tpbrt_noise_lerp(wx, w000, w100);
	const tpbrt_float_t x10				 = tpbrt_noise_lerp(wx, w010, w110);
	const tpbrt_float_t x01				 = tpbrt_noise_lerp(wx, w001, w101);
	const tpbrt_float_t x11				 = tpbrt_noise_lerp(wx, w011, w111);
	const tpbrt_float_t y0v				 = tpbrt_noise_lerp(wy, x00, x10);
	const tpbrt_float_t y1v				 = tpbrt_noise_lerp(wy, x01, x11);
	return tpbrt_noise_lerp(wz, y0v, y1v);
}
