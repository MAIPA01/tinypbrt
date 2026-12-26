#pragma once
#ifndef _TINYPBRT_EXAMPLE_UTILS_H_
#define _TINYPBRT_EXAMPLE_UTILS_H_

#include <stddef.h>
#include <stdio.h>

#include <tinypbrt/tinypbrt.h>

#define EXAMPLE_STR_FMT	   "%.*s"
#define EXAMPLE_STR_ARG(s) (int)(s).size, ((s).data != NULL ? (s).data : "")

/** Nazwa wartości enuma z tablicy `names` (albo "?" spoza zakresu). */
const tpbrt_char_t* example_name(const tpbrt_char_t* const* names, tpbrt_size_t count, tpbrt_uint_t value);

#define EXAMPLE_NAME(table, value) example_name((table), sizeof(table) / sizeof((table)[0]), (tpbrt_uint_t)(value))

/* Nazwy typów z pliku sceny, indeksowane wartością enuma (rozmiar tablic = *_MAX_NUM + 1). */
extern const tpbrt_char_t* const EXAMPLE_CAMERA_NAMES[TPBRT_CAMERA_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_FILM_NAMES[TPBRT_FILM_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_SAMPLER_NAMES[TPBRT_SAMPLER_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_INTEGRATOR_NAMES[TPBRT_INTEGRATOR_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_FILTER_NAMES[TPBRT_FILTER_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_ACCELERATOR_NAMES[TPBRT_ACCELERATOR_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_SHAPE_NAMES[TPBRT_SHAPE_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_MATERIAL_NAMES[TPBRT_MATERIAL_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_TEXTURE_CLASS_NAMES[TPBRT_TEXTURE_CLASS_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_LIGHT_NAMES[TPBRT_LIGHT_SOURCE_TYPE_MAX_NUM + 1];
extern const tpbrt_char_t* const EXAMPLE_MEDIA_NAMES[TPBRT_MEDIA_TYPE_MAX_NUM + 1];

#ifdef __GNUC__
#define EXAMPLE_PRINTF_FORMAT(format_index, args_index) __attribute__((format(printf, format_index, args_index)))
#else
#define EXAMPLE_PRINTF_FORMAT(format_index, args_index)
#endif

/** fprintf_s (C11 Annex K) tam, gdzie biblioteka C go ma (MSVC, __STDC_LIB_EXT1__), w innych (glibc, musl, macOS) fprintf. */
tpbrt_int_t example_fprintf(FILE* out, const tpbrt_char_t* format, ...) EXAMPLE_PRINTF_FORMAT(2, 3);

/** Wypisuje kod błędu i jego opis z tpbrt_get_result_message na stderr. */
void example_print_error(const tpbrt_char_t* what, tpbrt_result_t res);

/** Wypisuje widmo (rgb, blackbody, stała, wbudowane, plik, pary długość fali/wartość). */
void example_print_spectrum(FILE* out, const tpbrt_spectrum_t* s);

/** Wypisuje parametr teksturowalny: wartość wpisaną w scenie albo nazwę tekstury. */
void example_print_texture_handle(FILE* out, tpbrt_textures_list_t textures, const tpbrt_texture_handle_t* handle);

/** Punkt przekształcony macierzą row-major (p' = M * (p, 1), z dzieleniem przez w). */
tpbrt_vec3_t example_transform_point(const tpbrt_mat4_t* m, tpbrt_vec3_t p);

/** Iloczyn macierzy a * b (najpierw b, potem a). */
tpbrt_mat4_t example_mat4_mul(const tpbrt_mat4_t* a, const tpbrt_mat4_t* b);

/** fopen_s tam, gdzie jest dostępne (Windows, Annex K), w przeciwnym razie fopen. */
FILE* example_fopen(const tpbrt_char_t* path, const tpbrt_char_t* mode);

#endif /* _TINYPBRT_EXAMPLE_UTILS_H_ */
