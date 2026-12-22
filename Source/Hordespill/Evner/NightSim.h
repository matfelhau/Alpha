#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/** Alle tallene til Nightfall, grunnangrepet: en vifte av moerke kronblad. */
struct FNightfallSettings
{
	float Interval = 0.9f;
	float Radius = 420.f;
	/** Hele bredden, i grader. */
	float Arc = 110.f;
	/** Sekunder ut til Radius. */
	float Time = 0.3f;
	/** Ekkoet legger til resten, se EchoRules. Sammen er det nok til en vanlig fiende. */
	float Damage = 12.f;
	float Knockback = 180.f;
};

/** Alle tallene til Borrowed Time og Midnight, Q og E. */
struct FBorrowSettings
{
	float Cooldown = 12.f;
	float Time = 5.f;
	float Factor = 2.f;
	float MidnightCooldown = 4.f;
	float MidnightKnockback = 350.f;
};

/** Viftene som er paa vei ut. De staar igjen der hun slo. */
class HORDESPILL_API FNightfallSim
{
public:
	struct FFan
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		/** Radianer. */
		float Facing = 0.f;
		float Arc = 0.f;
		float Radius = 0.f;
		float Age = 0.f;
		/** Hoeyere enn 1 naar slaget er kritisk. */
		float Strength = 1.f;
		/** Fra en hjelper. Skaden spares aldri. */
		bool bHelper = false;
		TBitArray<> Struck;
	};

	void Reset() { Fans.Reset(); Cooldown = 0.f; }
	/** true naar en ny vifte skal ut. Kall Launch da. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget, float AttackSpeed);
	void Launch(const FVector2f& Center, const FVector2f& Direction, float Area, float Strength = 1.f);
	/** Hele veien rundt. */
	void LaunchHelper(const FVector2f& Center, float Area);
	/** Reach er hvor langt viften er kommet. */
	void Step(float DeltaSeconds, TFunctionRef<void(FFan& Fan, float Reach)> Strike);
	/** Er fienden i vinkelen til viften? Avstanden sjekkes ikke. */
	static bool IsInFan(const FFan& Fan, const FVector2f& Offset, float EnemyRadius);

	const TArray<FFan>& GetFans() const { return Fans; }
	const FNightfallSettings& GetSettings() const { return Settings; }

private:
	FNightfallSettings Settings;
	TArray<FFan> Fans;
	float Cooldown = 0.f;
};

/** Skaden som er spart opp, per fiende. Husker tegneplassen, for indeksene i horden flytter seg. */
class HORDESPILL_API FBorrowSim
{
public:
	void Reset();
	void Begin() { Left = Settings.Time; }
	void Step(float DeltaSeconds) { Left = FMath::Max(0.f, Left - DeltaSeconds); }
	bool IsSaving() const { return Left > 0.f; }
	/** 1 rett etter trykket, 0 naar tiden er ute. */
	float GetShare() const { return Left / Settings.Time; }
	void Save(int32 Slot, float Damage);
	/** Fjerner det som var spart til fiender som er doede. Alive er merket paa tegneplass. */
	void Forget(const TBitArray<>& Alive);
	float GetSaved(int32 Slot) const { return Saved.IsValidIndex(Slot) ? Saved[Slot] : 0.f; }
	float GetTotal() const { return Total; }
	/** Toemmer alt og avslutter sparingen. Gir det som var spart, per tegneplass. */
	TArray<float> TakeAll();
	const FBorrowSettings& GetSettings() const { return Settings; }

private:
	FBorrowSettings Settings;
	TArray<float> Saved;
	float Total = 0.f;
	float Left = 0.f;
};
