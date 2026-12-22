#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/** Alle tallene til Wildfire Dash, Q-evnen til Ronja (id tamsin). */
struct FDashSettings
{
	float Cooldown = 6.f;
	float Distance = 750.f;
	float Time = 0.22f;
	/** Halve bredden paa ilden bak henne. */
	float Radius = 110.f;
	float Damage = 8.f;
};

/** Alle tallene til Flashpoint, E-evnen til Ronja (id tamsin). */
struct FFlashpointSettings
{
	float Cooldown = 10.f;
	/** Vokser med antallet som brenner, opp til det dobbelte ved FullCount. */
	float Radius = 125.f;
	float MaxRadius = 250.f;
	float Damage = 10.f;
	float MaxDamage = 20.f;
	int32 FullCount = 60;
	float Knockback = 450.f;
	/** Brennende fiender som staar tettere enn dette, deler en eksplosjon. Mindre enn Radius, saa alle blir truffet. */
	float Spacing = 90.f;
	static constexpr int32 MaxBlasts = 80;
	/** Resten venter til neste bilde. */
	static constexpr int32 MaxPerFrame = 6;
	/** En fiende tar skade fra hoeyst saa mange eksplosjoner. */
	static constexpr int32 MaxHits = 3;
	/** Eksplosjonene brer seg utover fra henne, og den siste gaar av innen dette. */
	float Speed = 2600.f;
	float MaxTime = 0.5f;
};

/** Farten i et rush. Flytter like langt ved alle bildefrekvenser. */
class FDashSim
{
public:
	void Reset() { Left = 0.f; }
	void Begin(const FVector2f& InDirection, float Distance, float Time);
	/** Flyttingen i dette bildet. */
	FVector2f Step(float DeltaSeconds);
	bool IsRunning() const { return Left > 0.f; }

private:
	FVector2f Velocity = FVector2f(0.f, 0.f);
	float Left = 0.f;
};

/** Beroerer fienden strekket? Offset er fra Start. */
HORDESPILL_API bool IsNearSegment(const FVector2f& Offset, const FVector2f& Along, float Reach);

/** Eksplosjonene i Flashpoint. Kjenner ikke horden, bare hvor det brant da den startet. */
class HORDESPILL_API FFlashpointSim
{
public:
	explicit FFlashpointSim(const FFlashpointSettings& InSettings = FFlashpointSettings()) : Settings(InSettings) {}

	struct FBlast
	{
		FVector2f Position = FVector2f(0.f, 0.f);
		/** Sekunder etter starten. */
		float Time = 0.f;
	};

	void Reset() { Blasts.Reset(); Next = 0; }
	/** Burning er stedene til alle som brenner. false naar ingen gjoer det. */
	bool Begin(const FVector2f& Center, TArray<FVector2f>& Burning);
	/** Struck er merkene den deler med hver tredje eksplosjon. */
	void Step(float DeltaSeconds, TFunctionRef<void(const FVector2f& Position, TBitArray<>& Struck)> Burst);

	bool IsRunning() const { return Next < Blasts.Num(); }
	int32 GetLeft() const { return Blasts.Num() - Next; }
	/** For alle eksplosjonene denne gangen. */
	float GetRadius() const { return FMath::Lerp(Settings.Radius, Settings.MaxRadius, Share); }
	float GetDamage() const { return FMath::Lerp(Settings.Damage, Settings.MaxDamage, Share); }
	const FFlashpointSettings& GetSettings() const { return Settings; }

private:
	FFlashpointSettings Settings;
	TArray<FBlast> Blasts;
	int32 Next = 0;
	float Age = 0.f;
	/** Hvor mange som brant, 0..1. */
	float Share = 0.f;
	TBitArray<> Struck[FFlashpointSettings::MaxHits];
};
