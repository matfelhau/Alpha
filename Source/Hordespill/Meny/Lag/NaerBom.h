#pragma once

#include "CoreMinimal.h"

/** En fiende like ved henne i denne ruten. */
struct FNaerFiende
{
	/** Den samme saa lenge fienden lever. */
	uint32 Id = 0;
	FVector2f Position = FVector2f(0.f, 0.f);
	/** Avstanden fra der den ville truffet henne, i cm. 0 eller mindre er et treff. */
	float Gap = 0.f;
};

/** Finner fiendene hun saa vidt slipper forbi. Bare for foelelsen, det gir ingenting. Ren C++. */
class HORDESPILL_API FNaerBom
{
public:
	/** Saa naer maa det vaere. */
	static constexpr float Margin = 40.f;
	/** Fiender innen dette fra der de ville truffet, sendes inn. Stoerre enn Margin, saa hver av dem er sett i ruten foer. */
	static constexpr float Search = 110.f;
	/** Flere enn dette samtidig ses ikke. Da staar hun midt i horden uansett. */
	static constexpr int32 MaxNear = 32;
	/** Hun maa loepe, ikke lunte. */
	static constexpr float MinSpeed = 250.f;
	/** Lengre flytt i en rute er en ny plass, ikke loeping. */
	static constexpr float MaxMove = 300.f;
	/** Saa lang tid har hun paa aa faa den neste i rekken. */
	static constexpr float ChainSeconds = 1.6f;
	static constexpr float ShowSeconds = 0.45f;

	void Reset() { *this = FNaerBom(); }
	/** Gir antallet nye. bHurt: hun mistet liv, og da er rekken over. */
	int32 Update(float DeltaSeconds, const FVector2f& Player, bool bHurt, TConstArrayView<FNaerFiende> Near);

	/** Hvor mange paa rad. */
	int32 GetChain() const { return Chain; }
	/** Fra henne mot den siste hun slapp forbi. */
	const FVector2f& GetSide() const { return Side; }
	/** Veien hun loep da. */
	const FVector2f& GetHeading() const { return Heading; }
	/** 0..1 gjennom glimtet. 1 er ferdig. */
	float GetGlint() const { return FMath::Clamp(Age / ShowSeconds, 0.f, 1.f); }
	/** Hvor synlig teksten er. Den staar litt lenger enn glimtet. */
	float GetTextShown() const { return Chain > 0 ? FMath::Clamp((ChainSeconds - Age) / 0.4f, 0.f, 1.f) : 0.f; }

private:
	struct FSett
	{
		uint32 Id = 0;
		FVector2f Offset = FVector2f(0.f, 0.f);
		/** Talt, eller hun har vaert borti den. Teller ikke igjen foer den har vaert ute av syne. */
		bool bDone = false;
	};

	TArray<FSett, TInlineAllocator<MaxNear>> Seen;
	FVector2f LastPlayer = FVector2f(0.f, 0.f);
	FVector2f Side = FVector2f(1.f, 0.f);
	FVector2f Heading = FVector2f(1.f, 0.f);
	float Age = 1000.f;
	int32 Chain = 0;
	bool bPlaced = false;
};
