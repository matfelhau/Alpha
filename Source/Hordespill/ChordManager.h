#pragma once

#include "CoreMinimal.h"
#include "ChordSim.h"
#include "Evner/DropSim.h"
#include "GameFramework/Actor.h"
#include "ChordManager.generated.h"

class UInstancedStaticMeshComponent;

/** Lyric: Power Chord gir en lydring fra kroppen hennes paa hvert slag. Drop og Encore utloeses av AAbilityManager. */
UCLASS()
class HORDESPILL_API AChordManager : public AActor
{
	GENERATED_BODY()

public:
	AChordManager();
	void ResetForRun();
	virtual void Tick(float DeltaSeconds) override;

	void PressDrop();
	const FDropSim& GetDrop() const { return Drop; }
	/** false naar ingen ringer er slaatt ennaa. */
	bool CanEncore() const { return Sim.CanEncore(); }
	void PlayEncore();
	/** Lyric som hjelper. */
	void PlayAssist(const FVector2f& Center, int32 Count, float Area, EHordeDamage Source, float Power = 1.f) { Sim.PlayTogether(Center, Count, Area, Source, Power); }
	/** Ved rundestart, med talentene. */
	void SetSettings(const FChordSettings& Rings, const FDropSettings& Beats) { Sim.SetSettings(Rings); Drop.SetSettings(Beats); }
	const FChordSettings& GetSettings() const { return Sim.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	void Draw();
	void Push(const FTransform& Transform, const FLinearColor& Color, float Glow);
	/** Drop: en ring som trekker seg sammen og naar den faste ringen rundt beina akkurat paa slaget. */
	void DrawBeat();

	/** Lydboelgen: staver i ring, som en equalizer. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bars;

	FChordSim Sim;
	FChordRhythm Rhythm;
	FDropSim Drop;
	/** Blink rundt beina: 1 rett etter et treff eller en bom. */
	float HitFlash = 0.f;
	float MissFlash = 0.f;
	bool bShowBeat = false;
	int32 Used = 0;
	TArray<FTransform> Transforms;
	TArray<float> Data;
	int32 LastDrawn = 0;
	bool bLinked = false;
};
