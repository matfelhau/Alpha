#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "MenyInnstillinger.h"

enum class ESkadetall : uint8 { Small, Big, Burn };

struct FSkadetall
{
	/** Midten av fienden da den ble truffet, og toppen av den, i cm. */
	FVector2f Position = FVector2f(0.f, 0.f);
	float Height = 0.f;
	int32 Amount = 0;
	ESkadetall Sort = ESkadetall::Small;
	float Age = 0.f;
	/** -1..1, saa tall fra samme fiende ikke dekker hverandre helt. */
	float Side = 0.f;

	/** 1 mens det kan leses, og ned mot 0 til slutt. */
	HORDESPILL_API float GetShown() const;
};

/** Skadetallene over fiendene. Aldri flere enn MaxShown, uansett hvor stor horden er. */
class HORDESPILL_API FSkadetallListe
{
public:
	static constexpr int32 MaxShown = 60;
	static constexpr float Life = 0.75f;
	/** Et stort treff er saa mange ganger et vanlig treff med grunnangrepet. */
	static constexpr float BigShare = 1.6f;

	void Reset();
	void Add(TConstArrayView<FHordeHitMark> Marks, EMenyskadetall Wanted);
	void Step(float DeltaSeconds);
	const TArray<FSkadetall>& GetNumbers() const { return Numbers; }

private:
	/** Plassen til et nytt tall. Er det fullt, viker et lite for et stort. null naar det ikke er plass. */
	FSkadetall* MakeRoom(ESkadetall Sort);

	TArray<FSkadetall> Numbers;
	/** Et vanlig treff med grunnangrepet. Foelger kortene, og er lik for alle figurer. */
	float Usual = 0.f;
	int32 Added = 0;
};
