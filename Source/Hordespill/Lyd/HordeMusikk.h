#pragma once

#include "CoreMinimal.h"
#include "MusikkRegler.h"
#include "Subsystems/WorldSubsystem.h"
#include "HordeMusikk.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * Spiller musikken. Leser tilstanden en gang per bilde, som UHordeLyd, og er stille i de samme automatiske kjoeringene.
 * Filene ligger i /Game/Lyd/Musikk. Volumet er Music i Settings.
 */
UCLASS()
class HORDESPILL_API UHordeMusikk : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Der Verktoy/importer_musikk.py legger filene. */
	static FString GetAssetPath(EMusikk Track);

	EMusikk GetTrack() const { return Track; }
	/** Hvor fort takten i spillet skal gaa naa, saa den foelger musikken. 1 uten musikk. Se FMusikkRegler::GetBeatRate. */
	double GetBeatRate(double ClockBeats) const;

	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickable() const override { return bActive; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool Read(FMusikkBilde& Out) const;
	void Change(EMusikk Wanted);
	/** Hvor i sporet det er naa, i sekunder fra starten av fila. */
	double GetPlace() const;

	/** En per spor. Null der filen mangler. */
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Songs;
	UPROPERTY() TObjectPtr<UAudioComponent> Player;
	/** Den som toner ut. Holdes, saa soeppelsamlingen ikke kutter den. */
	UPROPERTY() TObjectPtr<UAudioComponent> Leaving;

	FMusikkRegler Rules;
	EMusikk Track = EMusikk::None;
	/** FPlatformTime da sporet var paa null. Musikken gaar i ekte tid, ogsaa mens runden staar stille. */
	double Started = 0.0;
	float Volume = 0.f;
	bool bActive = false;
};
