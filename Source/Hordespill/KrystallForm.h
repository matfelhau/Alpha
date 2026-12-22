#pragma once

#include "CoreMinimal.h"

/**
 * Formen paa EXP-krystallene, i ren C++. Slipte staver med seks sider, der hver flate har sin egen farge.
 * Lyset er malt paa flatene, saa krystallene ser like slipte ut fra spillkameraet uansett sol og skygge.
 */
namespace KrystallForm
{
	/** Hva krystallen er verdt, leses av formen: en, en med en liten ved siden av, og en klynge. */
	enum class ETier : uint8 { Small, Medium, Large, Count };
	inline constexpr int32 NumTiers = static_cast<int32>(ETier::Count);
	/** Fra saa mye EXP. Resten er smaa. */
	inline constexpr int32 MediumFrom = 2;
	inline constexpr int32 LargeFrom = 10;

	/** Lysest foerst. Den siste er streken rundt. */
	inline constexpr int32 NumTones = 5;
	inline constexpr int32 LineTone = NumTones;
	/** Hver stav har seks flater i toppen, seks par rundt midten og seks nederst. */
	inline constexpr int32 TrianglesPerRod = 24;
	/** Tykkelsen paa streken, i cm. */
	inline constexpr double Outline = 2.2;

	struct FFace
	{
		/** I den rekkefoelgen Unreal vil ha dem for aa vises utenfra. For streken: innenfra. */
		FVector Corners[3];
		int32 Tone = 0;
	};

	struct FShape
	{
		TArray<FFace> Faces;
		/** Det samme, litt stoerre og vrengt, saa bare kanten synes rundt. */
		TArray<FFace> Line;
	};

	HORDESPILL_API ETier GetTier(int32 Value);
	/** Spissen nederst staar i origo, i cm. Vendt mot spillkameraet, som ser langs X. */
	HORDESPILL_API FShape Make(ETier Tier);
	/** Tone er 0 til LineTone. sRGB. */
	HORDESPILL_API FColor GetColor(ETier Tier, int32 Tone);
}
