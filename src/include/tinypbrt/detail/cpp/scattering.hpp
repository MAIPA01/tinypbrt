/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_SCATTERING_HPP_
#define _TINYPBRT_SCATTERING_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/scattering.h>

#include <string_view>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_scattering Scattering
	 * @brief Scattering of the C++ wrapper (<tinypbrt/detail/cpp/scattering.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_scattering_builtin_t
	 * @ingroup tinypbrt_cpp_scattering
	 */
	enum class scattering_builtin : uchar_t {
		/// @copybrief TPBRT_SCATTERING_BUILTIN_APPLE
		Apple					 = TPBRT_SCATTERING_BUILTIN_APPLE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CHICKEN_1
		Chicken1				 = TPBRT_SCATTERING_BUILTIN_CHICKEN_1,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CHICKEN_2
		Chicken2				 = TPBRT_SCATTERING_BUILTIN_CHICKEN_2,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CREAM
		Cream					 = TPBRT_SCATTERING_BUILTIN_CREAM,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_KETCHUP
		Ketchup					 = TPBRT_SCATTERING_BUILTIN_KETCHUP,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_MARBLE
		Marble					 = TPBRT_SCATTERING_BUILTIN_MARBLE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_POTATO
		Potato					 = TPBRT_SCATTERING_BUILTIN_POTATO,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SKIM_MILK
		SkimMilk				 = TPBRT_SCATTERING_BUILTIN_SKIM_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SKIN_1
		Skin1					 = TPBRT_SCATTERING_BUILTIN_SKIN_1,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SKIN_2
		Skin2					 = TPBRT_SCATTERING_BUILTIN_SKIN_2,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SPECTRALON
		Spectralon				 = TPBRT_SCATTERING_BUILTIN_SPECTRALON,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_WHOLE_MILK
		WholeMilk				 = TPBRT_SCATTERING_BUILTIN_WHOLE_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_LOW_FAT_MILK
		LowFatMilk				 = TPBRT_SCATTERING_BUILTIN_LOW_FAT_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_REDUCED_MILK
		ReducedMilk				 = TPBRT_SCATTERING_BUILTIN_REDUCED_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_REGULAR_MILK
		RegularMilk				 = TPBRT_SCATTERING_BUILTIN_REGULAR_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_ESPRESSO
		Espresso				 = TPBRT_SCATTERING_BUILTIN_ESPRESSO,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_MINT_MOCHA_COFFEE
		MintMochaCoffee			 = TPBRT_SCATTERING_BUILTIN_MINT_MOCHA_COFFEE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_LOW_FAT_SOY_MILK
		LowFatSoyMilk			 = TPBRT_SCATTERING_BUILTIN_LOW_FAT_SOY_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_REGULAR_SOY_MILK
		RegularSoyMilk			 = TPBRT_SCATTERING_BUILTIN_REGULAR_SOY_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_LOW_FAT_CHOCOLATE_MILK
		LowFatChocolateMilk		 = TPBRT_SCATTERING_BUILTIN_LOW_FAT_CHOCOLATE_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_REGULAR_CHOCOLATE_MILK
		RegularChocolateMilk	 = TPBRT_SCATTERING_BUILTIN_REGULAR_CHOCOLATE_MILK,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_COKE
		Coke					 = TPBRT_SCATTERING_BUILTIN_COKE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_PEPSI
		Pepsi					 = TPBRT_SCATTERING_BUILTIN_PEPSI,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SPRITE
		Sprite					 = TPBRT_SCATTERING_BUILTIN_SPRITE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_GATORADE
		Gatorade				 = TPBRT_SCATTERING_BUILTIN_GATORADE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CHARDONNAY
		Chardonnay				 = TPBRT_SCATTERING_BUILTIN_CHARDONNAY,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_WHITE_ZINFANDEL
		WhiteZinfandel			 = TPBRT_SCATTERING_BUILTIN_WHITE_ZINFANDEL,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_MERLOT
		Merlot					 = TPBRT_SCATTERING_BUILTIN_MERLOT,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_BUDWEISER_BEER
		BudweiserBeer			 = TPBRT_SCATTERING_BUILTIN_BUDWEISER_BEER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_COORS_LIGHT_BEER
		CoorsLightBeer			 = TPBRT_SCATTERING_BUILTIN_COORS_LIGHT_BEER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CLOROX
		Clorox					 = TPBRT_SCATTERING_BUILTIN_CLOROX,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_APPLE_JUICE
		AppleJuice				 = TPBRT_SCATTERING_BUILTIN_APPLE_JUICE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CRANBERRY_JUICE
		CranberryJuice			 = TPBRT_SCATTERING_BUILTIN_CRANBERRY_JUICE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_GRAPE_JUICE
		GrapeJuice				 = TPBRT_SCATTERING_BUILTIN_GRAPE_JUICE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_RUBY_GRAPEFRUIT_JUICE
		RubyGrapefruitJuice		 = TPBRT_SCATTERING_BUILTIN_RUBY_GRAPEFRUIT_JUICE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_WHITE_GRAPEFRUIT_JUICE
		WhiteGrapefruitJuice	 = TPBRT_SCATTERING_BUILTIN_WHITE_GRAPEFRUIT_JUICE,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SHAMPOO
		Shampoo					 = TPBRT_SCATTERING_BUILTIN_SHAMPOO,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_STRAWBERRY_SHAMPOO
		StrawberryShampoo		 = TPBRT_SCATTERING_BUILTIN_STRAWBERRY_SHAMPOO,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_HEAD_AND_SHOULDERS_SHAMPOO
		HeadAndShouldersShampoo	 = TPBRT_SCATTERING_BUILTIN_HEAD_AND_SHOULDERS_SHAMPOO,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_LEMON_TEA_POWDER
		LemonTeaPowder			 = TPBRT_SCATTERING_BUILTIN_LEMON_TEA_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_ORANGE_POWDER
		OrangePowder			 = TPBRT_SCATTERING_BUILTIN_ORANGE_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_PINK_LEMONADE_POWDER
		PinkLemonadePowder		 = TPBRT_SCATTERING_BUILTIN_PINK_LEMONADE_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_CAPPUCCINO_POWDER
		CappuccinoPowder		 = TPBRT_SCATTERING_BUILTIN_CAPPUCCINO_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SALT_POWDER
		SaltPowder				 = TPBRT_SCATTERING_BUILTIN_SALT_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SUGAR_POWDER
		SugarPowder				 = TPBRT_SCATTERING_BUILTIN_SUGAR_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_SUISSE_MOCHA_POWDER
		SuisseMochaPowder		 = TPBRT_SCATTERING_BUILTIN_SUISSE_MOCHA_POWDER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_PACIFIC_OCEAN_SURFACE_WATER
		PacificOceanSurfaceWater = TPBRT_SCATTERING_BUILTIN_PACIFIC_OCEAN_SURFACE_WATER,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_MIN_NUM
		MinNum					 = TPBRT_SCATTERING_BUILTIN_MIN_NUM,
		/// @copybrief TPBRT_SCATTERING_BUILTIN_MAX_NUM
		MaxNum					 = TPBRT_SCATTERING_BUILTIN_MAX_NUM,
	};

	/**
	 * @brief Converts scattering_builtin enum value to string.
	 * @param builtin Scattering builtin.
	 * @return String value of media type.
	 * @ingroup tinypbrt_cpp_scattering
	 */
	[[nodiscard]] constexpr std::string_view to_string(const scattering_builtin builtin) noexcept {
		using enum scattering_builtin;
			switch (builtin) {
			case Apple:					   return "Apple";
			case Chicken1:				   return "Chicken1";
			case Chicken2:				   return "Chicken2";
			case Cream:					   return "Cream";
			case Ketchup:				   return "Ketchup";
			case Marble:				   return "Marble";
			case Potato:				   return "Potato";
			case SkimMilk:				   return "Skimmilk";
			case Skin1:					   return "Skin1";
			case Skin2:					   return "Skin2";
			case Spectralon:			   return "Spectralon";
			case WholeMilk:				   return "Wholemilk";
			case LowFatMilk:			   return "Lowfat Milk";
			case ReducedMilk:			   return "Reduced Milk";
			case RegularMilk:			   return "Regular Milk";
			case Espresso:				   return "Espresso";
			case MintMochaCoffee:		   return "Mint Mocha Coffee";
			case LowFatSoyMilk:			   return "Lowfat Soy Milk";
			case RegularSoyMilk:		   return "Regular Soy Milk";
			case LowFatChocolateMilk:	   return "Lowfat Chocolate Milk";
			case RegularChocolateMilk:	   return "Regular Chocolate Milk";
			case Coke:					   return "Coke";
			case Pepsi:					   return "Pepsi";
			case Sprite:				   return "Sprite";
			case Gatorade:				   return "Gatorade";
			case Chardonnay:			   return "Chardonnay";
			case WhiteZinfandel:		   return "White Zinfandel";
			case Merlot:				   return "Merlot";
			case BudweiserBeer:			   return "Budweiser Beer";
			case CoorsLightBeer:		   return "Coors Light Beer";
			case Clorox:				   return "Clorox";
			case AppleJuice:			   return "Apple Juice";
			case CranberryJuice:		   return "Cranberry Juice";
			case GrapeJuice:			   return "Grape Juice";
			case RubyGrapefruitJuice:	   return "Ruby Grapefruit Juice";
			case WhiteGrapefruitJuice:	   return "White Grapefruit Juice";
			case Shampoo:				   return "Shampoo";
			case StrawberryShampoo:		   return "Strawberry Shampoo";
			case HeadAndShouldersShampoo:  return "Head & Shoulders Shampoo";
			case LemonTeaPowder:		   return "Lemon Tea Powder";
			case OrangePowder:			   return "Orange Powder";
			case PinkLemonadePowder:	   return "Pink Lemonade Powder";
			case CappuccinoPowder:		   return "Cappuccino Powder";
			case SaltPowder:			   return "Salt Powder";
			case SugarPowder:			   return "Sugar Powder";
			case SuisseMochaPowder:		   return "Suisse Mocha Powder";
			case PacificOceanSurfaceWater: return "Pacific Ocean Surface Water";
			}
		return "UNKNOWN";
	}
} // namespace tpbrt
#endif // _TINYPBRT_SCATTERING_HPP_
