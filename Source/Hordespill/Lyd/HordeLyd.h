#pragma once

#include "CoreMinimal.h"
#include "LydRegler.h"
#include "Subsystems/WorldSubsystem.h"
#include "HordeLyd.generated.h"

class USoundBase;

/**
 * Spiller lydene i spillet. Leser tilstanden en gang per bilde, saa ingen andre trenger aa kalle paa lyd.
 * Lydene ligger i /Game/Lyd. Automatiske kjoeringer er stille, med mindre -HordeLyd er satt.
 */
UCLASS()
class HORDESPILL_API UHordeLyd : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Der Verktoy/importer_lyder.py legger filene. */
	static FString GetAssetPath(ELyd Sound, int32 Variant);
	static float GetGroupVolume(ELydgruppe Group);

	/** For lyder som ikke kan leses ut av tilstanden. Samme grenser som ellers. */
	void Play(ELyd Sound, int32 Events = 1);

	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickable() const override { return bActive; }
	/** Menyene og kortene har lyd mens runden staar stille. */
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool Read(FLydBilde& Out);

	/** Alle variantene etter hverandre. Null der filen mangler. */
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Sounds;
	int32 FirstVariant[static_cast<int32>(ELyd::Count)] = {};

	FLydRegler Rules;
	FLydBilde Last;
	/** Gjenbrukes, saa bossvarselet ikke allokerer hvert bilde. */
	FString BossText;
	/** Kortene spilleren har valgt. Hoeres gjennom delegaten, for valget er borte fra menyen i det neste bildet. */
	uint32 Picks = 0;
	int32 Picked = INDEX_NONE;
	bool bHearsPicks = false;
	/** Hvor mange ganger spilleren har byttet figur, vaapen eller element. */
	uint32 Choices = 0;
	bool bHasLast = false;
	bool bActive = false;
};
