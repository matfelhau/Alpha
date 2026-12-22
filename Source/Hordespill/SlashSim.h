#pragma once

#include "CoreMinimal.h"

enum class EHordeElement : uint8;

/** Et sveip med vaapen. Reap og hugget til Aurora er samme bevegelse med ulike tall. */
struct FSlashSettings
{
	float Damage = 10.f;
	float Knockback = 420.f;
	float Radius = 260.f;
	/** Hele bredden, i grader. */
	float Arc = 150.f;
	/** Sekunder mellom sveip. */
	float Interval = 0.55f;
	/** Fra vaapenet starter til det er gjennom buen. */
	float SwingTime = 0.1f;
	/** Annethvert sveip gaar motsatt vei. */
	bool bAlternate = true;
	/** Hvert sveip med dette nummeret er bredere og kraftigere. 0 = aldri. */
	int32 HeavyEvery = 3;
	float HeavyDamage = 2.f;
	float HeavyKnockback = 1.5f;
	float HeavyRadius = 1.2f;
	float HeavyArc = 1.4f;
};

/** Alle tallene for sveipene. En vanlig fiende har 20 HP og skader henne paa 82 cm. */
namespace SlashNumbers
{
	constexpr float FadeTime = 0.14f;
	/** Hun sveiper naar kanten av en fiende er saa langt innenfor rekkevidden. */
	constexpr float TriggerShare = 0.95f;

	/** Sverdet. Resonance trenger fem treff, saa Sound slaar svakere, oftere og videre. */
	FSlashSettings GetSword(EHordeElement Element);
	FSlashSettings GetReap();
}

/** Ren simulering av sveipene. De foelger den som slaar. */
class FSlashSim
{
public:
	void Reset();
	/** true naar et nytt sveip starter. Hoeyst ett per kall. Direction er mot maalet, i XY. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget, const FVector2f& Direction, const FSlashSettings& Settings);
	/** Foerer vaapenet videre. false naar det ikke er noe som kan treffes. */
	bool Advance(float DeltaSeconds);
	/** Er vaapenet kommet forbi denne retningen? Fiender helt inntil henne teller alltid. */
	bool HasPassed(const FVector2f& Offset, float EnemyRadius) const;

	/** Hver fiende treffes en gang per sveip. */
	TBitArray<>& GetStruck() { return Struck; }
	/** Tallene for sveipet som gaar, med tillegget for et tungt sveip. */
	const FSlashSettings& GetSwing() const { return Swing; }
	bool IsHeavy() const { return bHeavy; }
	bool IsVisible() const { return Age < Swing.SwingTime + SlashNumbers::FadeTime; }
	/** Hvor langt vaapenet er kommet, 0..1. */
	float GetProgress() const { return FMath::Clamp(Age / Swing.SwingTime, 0.f, 1.f); }
	float GetFade() const { return 1.f - FMath::Clamp((Age - Swing.SwingTime) / SlashNumbers::FadeTime, 0.f, 1.f); }
	/** Vinkelen i radianer der vaapenet er naar det er kommet Share av veien. */
	float GetAngle(float Share) const { return Facing + Side * GetArc() * (Share - 0.5f); }
	float GetArc() const { return FMath::DegreesToRadians(Swing.Arc); }
	float GetCooldown() const { return Cooldown; }

private:
	FSlashSettings Swing;
	TBitArray<> Struck;
	float Cooldown = 0.f;
	float Age = 1000.f;
	float Facing = 0.f;
	/** 1 = mot klokka i XY, -1 = med. */
	float Side = 1.f;
	int32 Count = 0;
	bool bHeavy = false;
	bool bStriking = false;
};
