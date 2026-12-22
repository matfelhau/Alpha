#pragma once

#include "CoreMinimal.h"

/** Alle tallene til Juniper staar her. */
struct FReapSettings
{
	float Damage = 12.f;
	float Knockback = 260.f;
	float Radius = 330.f;
	/** Hele bredden paa sveipet, i grader. */
	float Arc = 200.f;
	/** Fra ljaaen starter til den er gjennom buen. */
	float SwingTime = 0.2f;
	float FadeTime = 0.14f;
	/** Sekunder mellom sveip. */
	float Interval = 0.8f;
	/** Hun slaar naar noen er saa naer. */
	float TriggerRange = 380.f;
	/** Flere blomster enn dette fjerner de eldste. */
	int32 MaxFlowers = 120;
	float FlowerGrowTime = 0.35f;
};

struct FReapFlower
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** Fast tall 0..1 for stoerrelse, farge og retning. */
	float Variation = 0.f;
};

/** Ren simulering av ljaasveipet og blomstene det etterlater. Sveipet foelger Juniper. */
class FReapSim
{
public:
	explicit FReapSim(const FReapSettings& InSettings = FReapSettings()) : Settings(InSettings) {}

	void Reset();
	/** true naar et nytt sveip starter. Direction er mot maalet, i XY. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget, const FVector2f& Direction);
	/** Foerer ljaaen videre. false naar det ikke er noe som kan treffes. */
	bool Advance(float DeltaSeconds);
	/** Er ljaaen kommet forbi denne retningen fra Juniper? Fiender helt inntil henne teller alltid. */
	bool HasPassed(const FVector2f& Offset, float EnemyRadius) const;

	void Plant(const FVector2f& Position);
	void AgeFlowers(float DeltaSeconds);

	/** Hver fiende treffes en gang per sveip. */
	TBitArray<>& GetStruck() { return Struck; }
	bool IsVisible() const { return SwingAge < Settings.SwingTime + Settings.FadeTime; }
	/** Hvor langt ljaaen er kommet, 0..1. */
	float GetProgress() const { return FMath::Clamp(SwingAge / Settings.SwingTime, 0.f, 1.f); }
	float GetFade() const { return 1.f - FMath::Clamp((SwingAge - Settings.SwingTime) / Settings.FadeTime, 0.f, 1.f); }
	/** Vinkelen buen starter i, radianer. */
	float GetStartAngle() const { return Facing - 0.5f * GetArc(); }
	float GetArc() const { return FMath::DegreesToRadians(Settings.Arc); }
	float GetCooldown() const { return Cooldown; }
	/** Eldste foerst. */
	const TArray<FReapFlower>& GetFlowers() const { return Flowers; }
	const FReapSettings& GetSettings() const { return Settings; }

private:
	FReapSettings Settings;
	TArray<FReapFlower> Flowers;
	TBitArray<> Struck;
	float Cooldown = 0.f;
	float SwingAge = 1000.f;
	float Facing = 0.f;
	int32 Planted = 0;
	bool bStriking = false;
};
