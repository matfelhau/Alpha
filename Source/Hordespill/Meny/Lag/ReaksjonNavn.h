#pragma once

#include "CoreMinimal.h"
#include "../../ReactionRules.h"

/** Et navn som spretter ut av horden naar to elementer moetes. Like reaksjoner tett sammen deler ett. */
struct FReaksjonsnavn
{
	EHordeReaction Reaction = EHordeReaction::None;
	/** Midt i fiendene som reagerte. Glir etter naar det kommer flere. */
	FVector2f Position = FVector2f(0.f, 0.f);
	int32 Count = 0;
	/** Sekunder siden navnet kom, og siden det sist kom en fiende til. */
	float Age = 0.f;
	float Idle = 0.f;

	/** 1 mens det kan leses, og ned mot 0 til slutt. */
	HORDESPILL_API float GetShown() const;
	/** Hvor stort det er: 1 for en fiende, og stoerre jo flere som reagerer samtidig. */
	HORDESPILL_API float GetSize() const;
	/** 1 idet det kommer en fiende til, og raskt ned. */
	float GetPop() const { return FMath::Exp(-14.f * Idle); }

private:
	friend class FReaksjonsliste;
	FVector2f Sum = FVector2f(0.f, 0.f);
};

/** Navnene paa skjermen. Aldri flere enn MaxShown, uansett hvor stor horden er. */
class HORDESPILL_API FReaksjonsliste
{
public:
	static constexpr int32 MaxShown = 6;
	/** Saa naer og saa tett i tid maa fiender reagere for aa dele navn. */
	static constexpr float JoinRadius = 550.f;
	static constexpr float JoinSeconds = 0.45f;
	/** Etter dette faar nye fiender et nytt navn, saa tallet ikke bare vokser naar hagen brenner lenge. */
	static constexpr float MaxJoinAge = 1.6f;
	static constexpr float Life = 1.1f;
	static constexpr float FadeSeconds = 0.35f;
	static constexpr float MaxSize = 2.6f;

	void Reset() { Names.Reset(); }
	void Add(TConstArrayView<FHordeReactionEvent> Events);
	void Step(float DeltaSeconds);
	const TArray<FReaksjonsnavn>& GetNames() const { return Names; }

private:
	/** Plassen til et nytt navn. Er det fullt, viker det som er naermest borte. */
	FReaksjonsnavn& MakeRoom();

	TArray<FReaksjonsnavn> Names;
};

namespace ReaksjonText
{
	/** Navnet paa engelsk og fargen til blandingen. En ny reaksjon trenger en linje her. */
	HORDESPILL_API const TCHAR* GetName(EHordeReaction Reaction);
	HORDESPILL_API FColor GetTint(EHordeReaction Reaction);
}
