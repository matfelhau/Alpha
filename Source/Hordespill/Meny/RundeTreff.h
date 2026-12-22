#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"

/** Et treff spilleren har tatt. */
struct FRundeTreff
{
	/** Rundetiden i sekunder. */
	float Time = 0.f;
	/** Livet foer og etter. */
	float Before = 0.f;
	float After = 0.f;
	/** Hvor det kom fra, i cm. */
	FVector2f From = FVector2f(0.f, 0.f);
	/** Count naar det ikke er kjent hvem som traff. */
	EHordeKind Kind = EHordeKind::Count;
	bool bShot = false;

	/** Tapet i hele tall, slik livslinja viste det. */
	HORDESPILL_API int32 GetDamage() const;
};

/** Det som skjedde rett foer runden var over. */
struct FRundeDoed
{
	/** De siste treffene, eldst foerst. Tom naar ingenting er kjent. */
	TArray<FRundeTreff> Hits;
	/** Omringet da det siste treffet kom. */
	bool bSurrounded = false;

	/** «Gloamlings» naar flere av samme slag traff. Tom naar det ikke er kjent hvem. */
	HORDESPILL_API FString GetName() const;
	/** «4 hits in 3 seconds.» */
	HORDESPILL_API FString GetSummary() const;
	/** En kort forklaring til. Tom naar det ikke er noe aa si. */
	HORDESPILL_API FString GetReason() const;
};

/** Husker de siste treffene i runden, til varslene og resultatet. */
class HORDESPILL_API FRundeTreffLogg
{
public:
	/** Flest treff som huskes, og saa lenge foer det siste de teller med. */
	static constexpr int32 MaxHits = 5;
	static constexpr float Window = 6.f;
	/** Fiender lenger unna enn dette omringer ingen, cm. */
	static constexpr float SurroundRange = 320.f;

	void Reset() { *this = FRundeTreffLogg(); }
	void Add(const FRundeTreff& Hit);
	void SetSurrounded(bool bNow) { bSurrounded = bNow; }
	const TArray<FRundeTreff>& GetHits() const { return Hits; }
	/** Tom mens spilleren lever. */
	FRundeDoed GetDeath() const;
	/** Minst fem fiender, og paa minst tre av fire kanter. Offsets er fra spilleren. */
	static bool IsSurrounded(TConstArrayView<FVector2f> Offsets);

private:
	TArray<FRundeTreff> Hits;
	bool bSurrounded = false;
};

namespace RundeFare
{
	/** Under dette varsles det om lite liv. */
	inline constexpr float LowHealth = 0.25f;
	/** Saa lenge merket for et treff staar, i sekunder. */
	inline constexpr float MarkSeconds = 1.2f;
	/** Buen rundt spilleren er flatere enn en sirkel, saa den ser ut til aa ligge paa bakken. */
	inline constexpr float Flat = 0.8f;

	/** 0 naar det ikke er fare, ellers 0..1 mot doeden. Den laveste verdien er over 0. */
	HORDESPILL_API float GetDanger(float Health, float MaxHealth);
	/** 1 rett etter treffet, 0 naar merket er borte. */
	HORDESPILL_API float GetMark(float Age);
	/** Vinkelen paa buen, slik at den peker langs Toward paa skjermen. */
	HORDESPILL_API float GetAngle(const FVector2f& Toward);
}
