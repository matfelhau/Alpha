#pragma once

#include "CoreMinimal.h"
#include "UpgradeSim.h"

/** Et kort i bunken: et vanlig kort med nivaaer, eller et spesialkort. */
struct FDeckCard
{
	EHordeUpgrade Card = EHordeUpgrade::Count;
	/** Plassen i SpecialRules::GetCards, eller INDEX_NONE. */
	int32 Special = INDEX_NONE;
	bool IsLeveled() const { return Special == INDEX_NONE; }
	/** Fast noekkel i lagringen. */
	FString GetKey() const;
};

/** Kortene spilleren har tatt ut av bunken, for hver figur. Resten kan komme i runden. Ren C++, saa den kan testes alene. */
class HORDESPILL_API FCardDeck
{
public:
	/** Saa mange maa vaere med, og saa mange av dem med nivaaer, saa ingen kan sile bunken ned til de beste kortene. */
	static constexpr int32 MinCards = 12;
	static constexpr int32 MinLeveled = 5;

	/** Alle kortene figuren kan ha i bunken, i den rekkefoelgen de vises. Mend, Fusion og elementer er aldri med. */
	static TArray<FDeckCard> GetCards(FName Character);

	bool IsIn(FName Character, const FDeckCard& Card) const;
	int32 GetNumIn(FName Character) const;
	/** Tar kortet ut eller inn. false naar det maa bli i bunken. */
	bool Toggle(FName Character, const FDeckCard& Card);

	// «aurora:Magnet,LastToll;lyric:Swift». Noekler denne versjonen ikke kjenner, blir staaende, saa filen taaler bytte av versjon begge veier.
	FString Write() const;
	void Read(const FString& Line);

private:
	struct FEntry
	{
		FString Character;
		TArray<FString> Out;
	};
	/** De som faktisk er ute. Er det for mange i filen, gjelder de foerste. */
	TArray<FString> GetOut(FName Character) const;

	TArray<FEntry> Entries;
};
