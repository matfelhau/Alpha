#pragma once

#include "CoreMinimal.h"
#include "FrozenSim.h"
#include "Templates/Function.h"

/** Alle tallene til Long Stroke, grunnangrepet. */
struct FLongStrokeSettings
{
	float Interval = 0.75f;
	float Length = 480.f;
	/** Halve bredden. */
	float Radius = 85.f;
	/** Sekunder fra hun begynner til stroeket er malt. */
	float Time = 0.18f;
	/** Saa lenge blir det liggende. Bare til tegning. */
	float FadeTime = 0.45f;
	float Damage = 9.f;
	float Knockback = 120.f;
};

/** Alle tallene til Second Draft, Q-evnen. */
struct FSecondDraftSettings
{
	float Cooldown = 12.f;
	float Time = 4.f;
	/** Saa langt unna lokkes de. */
	float LureRadius = 1400.f;
	float Radius = 340.f;
	float Damage = 14.f;
	float Knockback = 450.f;
};

/** Stroekene. De staar der hun malte dem, og hvert treffer hver fiende en gang. */
class HORDESPILL_API FLongStrokeSim
{
public:
	struct FStroke
	{
		FVector2f Start = FVector2f(0.f, 0.f);
		/** Hele stroeket, fra Start. */
		FVector2f Along = FVector2f(0.f, 0.f);
		float Radius = 0.f;
		float Age = 0.f;
		/** Hoeyere enn 1 naar slaget er kritisk. */
		float Strength = 1.f;
		TBitArray<> Struck;
	};

	void Reset() { Strokes.Reset(); Cooldown = 0.f; }
	/** true naar et nytt stroek skal males. Kall Paint da. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget, float AttackSpeed);
	void Paint(const FVector2f& Start, const FVector2f& Direction, float Area, float Strength = 1.f);
	/** Painted er den delen som er malt til naa. */
	void Step(float DeltaSeconds, TFunctionRef<void(FStroke& Stroke, const FVector2f& Painted)> Strike);
	float GetShare(const FStroke& Stroke) const { return FMath::Min(1.f, Stroke.Age / Settings.Time); }

	const TArray<FStroke>& GetStrokes() const { return Strokes; }
	const FLongStrokeSettings& GetSettings() const { return Settings; }

private:
	FLongStrokeSettings Settings;
	TArray<FStroke> Strokes;
	float Cooldown = 0.f;
};

/** Kopien som lokker horden. */
class HORDESPILL_API FSecondDraftSim
{
public:
	void Reset() { Age = -1.f; }
	void Begin(const FVector2f& Place) { Center = Place; Age = 0.f; }
	/** true i det bildet den sprekker. */
	bool Step(float DeltaSeconds);
	bool IsActive() const { return Age >= 0.f; }
	float GetAge() const { return Age; }
	const FVector2f& GetCenter() const { return Center; }
	const FSecondDraftSettings& GetSettings() const { return Settings; }

private:
	FSecondDraftSettings Settings;
	FVector2f Center = FVector2f(0.f, 0.f);
	float Age = -1.f;
};

namespace InkNumbers
{
	/** Alle strykes ut nesten samtidig, av en strek. */
	inline FFrozenSettings GetFinalPage()
	{
		FFrozenSettings Page;
		Page.Cooldown = 12.f;
		Page.FreezeTime = 1.f;
		Page.Speed = 9000.f;
		Page.MaxSpread = 0.25f;
		return Page;
	}
}
