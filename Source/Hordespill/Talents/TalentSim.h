#pragma once

#include "CoreMinimal.h"
#include "TalentSim.generated.h"

/** Reglene for talents. Prisene er forslag og kan endres fritt her. */
namespace TalentRules
{
	/** Grunnangrepet, Q og E. */
	inline constexpr int32 NumTalents = 3;
	inline constexpr int32 MaxLevel = 5;
	/** Embers til nivaa 2, 3, 4 og 5. */
	inline constexpr int32 Prices[MaxLevel - 1] = { 50, 100, 200, 400 };
	/** Nivaa 2 og 4 gir saa mye mer skade hver. */
	inline constexpr float DamageStep = 0.15f;

	/** Prisen for neste nivaa. 0 paa hoeyeste nivaa. */
	HORDESPILL_API int32 GetPrice(int32 Level);
	/** Ganges med skaden til evnen. */
	HORDESPILL_API float GetDamage(int32 Level);
	/** Nivaa 3 og 5 endrer evnen i stedet for aa gi mer skade. */
	constexpr bool ChangesAbility(int32 Level) { return Level == 3 || Level == 5; }
	/** Kan oppgraderes. Foerst naar alle nivaaene merkes i runden, saa spilleren aldri betaler for noe som ikke virker. */
	HORDESPILL_API bool IsReady(FName Figure, int32 Talent);
}

/** Svaret paa om et talent kan oppgraderes. */
enum class ETalentAnswer : uint8 { Ready, NotEnough, MaxLevel, NotMade };

/** Nivaaene til en figur. Et talent som mangler, er paa nivaa 1. */
USTRUCT()
struct HORDESPILL_API FTalentLevels
{
	GENERATED_BODY()

	UPROPERTY() TArray<int32> Levels;
};

/** Nivaaene til alle figurene. Laget for aa ligge i samme lagring som lommeboken. Foelger plassen til evnen, ikke navnet, saa den taaler at en evne byttes ut. */
USTRUCT()
struct HORDESPILL_API FTalentBook
{
	GENERATED_BODY()

	UPROPERTY() TMap<FName, FTalentLevels> Figures;

	int32 GetLevel(FName Figure, int32 Talent) const;
	void SetLevel(FName Figure, int32 Talent, int32 Level);
	ETalentAnswer Check(FName Figure, int32 Talent, int32 Embers, bool bReady) const;
	/** Trekker prisen og oeker nivaaet. false uten aa endre noe hvis det ikke gaar. */
	bool Upgrade(FName Figure, int32 Talent, int32& Embers, bool bReady);
	/** Oedelagte tall fra disk skal ikke gi nivaaer som ikke finnes. */
	void Limit();
};
