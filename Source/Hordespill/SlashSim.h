#pragma once

#include "CoreMinimal.h"

enum class EHordeElement : uint8;
struct FUpgradeFactors;
struct FWeaponAttack;

/** Et sveip med armen. Radiant Arc til Aurora og Reap til Juniper er samme bevegelse med ulike tall. */
struct FSlashSettings
{
	float Damage = 10.f;
	float Knockback = 420.f;
	float Radius = 260.f;
	/** Hele bredden, i grader. */
	float Arc = 150.f;
	/** Sekunder mellom sveip. */
	float Interval = 0.55f;
	/** Et sveip per animasjon, i fast rekkefoelge: sekundet hun treffer, og veien. 1 = mot hennes hoeyre, -1 = mot venstre. */
	struct FStep { float HitTime; float Side; };
	TArray<FStep, TInlineAllocator<3>> Steps = { { 4.f / 30.f, -1.f }, { 4.f / 30.f, 1.f }, { 5.f / 30.f, -1.f } };
	/** Saa lenge maa hvert sveip minst faa vare. Kommer neste foer, gaar bevegelsen tilsvarende fortere. */
	float FullTime = 0.3f;
	/** Buen tegnes fra saa lenge foer treffet til saa lenge etter, som haanden i animasjonen. */
	float Lead = 0.067f;
	float Follow = 0.1f;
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

	/** Radiant Arc. Resonance trenger fem treff, saa Sound slaar svakere, oftere og videre. */
	FSlashSettings GetArc(EHordeElement Element);
	FSlashSettings GetReap();
	/** Flare Kick, sparket til Ronja (id tamsin). */
	FSlashSettings GetKick();
	/** Tallene med kortene og vaapenet. Factors har alt begge, saa vaapenet skal ikke regnes inn andre steder. */
	FSlashSettings WithFactors(FSlashSettings Settings, const FUpgradeFactors& Factors);
	/** Beroerer fienden en bue rundt origo? Facing og Arc er i radianer. */
	bool IsInArc(const FVector2f& Offset, float EnemyRadius, float Facing, float Arc);
}

/** Ren simulering av sveipene. De foelger den som slaar. */
class FSlashSim
{
public:
	void Reset();
	/** true naar et nytt sveip starter. Hoeyst ett per kall. Direction er mot maalet, i XY. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget, const FVector2f& Direction, const FSlashSettings& Settings);
	/** Legger det vaapenet gjoer, paa sveipet som nettopp startet. */
	void Strengthen(const FWeaponAttack& Attack);
	/** Foerer armen videre. true i det ene bildet der hun treffer. */
	bool Advance(float DeltaSeconds);
	/** Er fienden i buen? De som staar helt inntil henne, er alltid det. */
	bool IsInArc(const FVector2f& Offset, float EnemyRadius) const;

	/** Hver fiende treffes en gang per sveip. */
	TBitArray<>& GetStruck() { return Struck; }
	/** Tallene for sveipet som gaar, med tillegget for et tungt sveip. */
	const FSlashSettings& GetSwing() const { return Swing; }
	bool IsHeavy() const { return bHeavy; }
	/** Plassen i Steps, og hvor mye fortere enn vanlig det gaar. */
	int32 GetStep() const { return Step; }
	float GetRate() const { return Rate; }
	bool IsVisible() const { return Age > HitTime - Swing.Lead && Age < HitTime + Swing.Follow + SlashNumbers::FadeTime; }
	/** Hvor langt haanden er kommet, 0..1. */
	float GetProgress() const { return FMath::Clamp((Age - HitTime + Swing.Lead) / (Swing.Lead + Swing.Follow), 0.f, 1.f); }
	float GetFade() const { return 1.f - FMath::Clamp((Age - HitTime - Swing.Follow) / SlashNumbers::FadeTime, 0.f, 1.f); }
	/** Vinkelen i radianer der haanden er naar den er kommet Share av veien. */
	float GetAngle(float Share) const { return Facing + Side * GetArc() * (Share - 0.5f); }
	float GetFacing() const { return Facing; }
	float GetArc() const { return FMath::DegreesToRadians(Swing.Arc); }
	float GetCooldown() const { return Cooldown; }

private:
	FSlashSettings Swing;
	TBitArray<> Struck;
	float Cooldown = 0.f;
	/** Sekunder i animasjonen, der HitTime er treffet. */
	float Age = 1000.f;
	float HitTime = 0.f;
	float Rate = 1.f;
	float Facing = 0.f;
	float Side = 1.f;
	int32 Step = 0;
	int32 Count = 0;
	bool bHeavy = false;
	bool bStriking = false;
};
