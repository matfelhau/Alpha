#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Det som kan gjoeres med en tast i runden. Navnene lagres, se MenyTaster.cpp. */
enum class EMenytast : uint8 { Up, Left, Down, Right, Ability1, Ability2, Helper1, Helper2, Training, Pause, Restart, Count };

/** Tastene spilleren har valgt, for tastatur og kontroller. Uten Slate og lagring, saa de kan testes. */
class HORDESPILL_API FMenyTaster
{
public:
	static constexpr int32 Num = static_cast<int32>(EMenytast::Count);

	/** Slik de er fra start. */
	FMenyTaster();

	/** Ugyldig for bevegelse paa kontroller: den er alltid paa venstre stikke. */
	const FKey& Get(EMenytast Action, bool bPad) const { return Keys[static_cast<int32>(Action)][bPad ? 1 : 0]; }
	static bool CanUse(EMenytast Action, bool bPad, const FKey& Key);
	/** Er tasten opptatt, bytter de to plass. false naar en av dem ikke kan bruke den nye. */
	bool Set(EMenytast Action, bool bPad, const FKey& Key);
	/** Er tasten i bruk til noe? */
	bool IsUsed(const FKey& Key) const;
	bool IsDefault() const;
	static bool CanRebind(EMenytast Action, bool bPad) { return !bPad || Action >= EMenytast::Ability1; }

	/** Kort navn slik det staar paa tasten: Q, Esc, LB. */
	static FString GetName(const FKey& Key);
	FString GetName(EMenytast Action, bool bPad) const { return GetName(Get(Action, bPad)); }
	/** «WASD», eller alle fire med mellomrom naar en av dem har et langt navn. */
	FString GetMoveNames() const;

	/** Bare det som er endret. */
	TArray<FString> Save() const;
	/** Ukjente linjer og taster hoppes over. */
	void Load(const TArray<FString>& Lines);

private:
	FKey Keys[Num][2];
};
