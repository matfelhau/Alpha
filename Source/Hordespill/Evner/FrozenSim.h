#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class FHordeSim;
enum class EHordeDamage : uint8;
enum class EHordeEffect : uint8;

/** First Frost og Final Page: alle med en effekt stivner, og saa treffes de. */
struct FFrozenSettings
{
	float Cooldown = 10.f;
	/** Saa lenge staar de stille foer de foerste treffes. */
	float FreezeTime = 0.45f;
	/** Treffene brer seg utover fra henne, og de siste kommer innen MaxSpread. */
	float Speed = 3000.f;
	float MaxSpread = 0.45f;
	float Damage = 28.f;
	/** Andelen av livet de mister i tillegg. Gjelder ikke bosser. */
	float HealthShare = 0.2f;

	float GetDamage(float MaxHealth, float Factor, bool bBoss) const { return Damage * Factor + (bBoss ? 0.f : HealthShare * MaxHealth); }
};

/** Husker hvem som stivnet, paa tegneplassen og id-en, for indeksene i horden flytter seg og plassene brukes om igjen. */
class HORDESPILL_API FFrozenSim
{
public:
	struct FFrozen
	{
		int32 Slot = INDEX_NONE;
		int32 Id = 0;
		FVector2f Position = FVector2f(0.f, 0.f);
		/** Sekunder etter starten. */
		float Time = 0.f;
	};

	explicit FFrozenSim(const FFrozenSettings& InSettings = FFrozenSettings()) : Settings(InSettings) {}

	/** Har minst Count levende fiender effekten? Stopper saa snart den vet det. */
	static bool HasAtLeast(const FHordeSim& Horde, EHordeEffect Wanted, int32 Count);

	void Reset() { Frozen.Reset(); Next = 0; }
	/** false naar ingen har effekten. */
	bool Begin(FHordeSim& Horde, EHordeEffect InEffect, const FVector2f& Center);
	/** Holder dem stille og treffer dem det er tur til. Factor er skaden fra kort og vaapen. OnStruck faar stedet. */
	void Step(float DeltaSeconds, FHordeSim& Horde, float Factor, EHordeDamage Source, TFunctionRef<void(const FVector2f&)> OnStruck);

	bool IsRunning() const { return Next < Frozen.Num(); }
	/** De som fortsatt staar stille. */
	TConstArrayView<FFrozen> GetFrozen() const { return TConstArrayView<FFrozen>(Frozen.GetData() + Next, Frozen.Num() - Next); }
	/** Id-en til den som staar stille paa hver tegneplass, ellers 0. */
	TArray<int32> GetHeld() const;
	float GetAge() const { return Age; }
	const FFrozenSettings& GetSettings() const { return Settings; }

private:
	FFrozenSettings Settings;
	TArray<FFrozen> Frozen;
	EHordeEffect Effect = {};
	int32 Next = 0;
	float Age = 0.f;
};
