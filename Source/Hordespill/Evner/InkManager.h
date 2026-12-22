#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "../InstancePool.h"
#include "FrozenSim.h"
#include "GameFramework/Actor.h"
#include "InkSim.h"
#include "InkManager.generated.h"

class UIldriFigure;

/** Long Stroke, Second Draft og Final Page. Evnene utloeses av AAbilityManager. */
UCLASS()
class HORDESPILL_API AInkManager : public AActor
{
	GENERATED_BODY()

public:
	AInkManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();

	/** Setter fra seg kopien. Den lokker horden til den sprekker. */
	void PlaceDouble(const FVector2f& Place, EHordeDamage Source = EHordeDamage::Trail);
	/** false naar ingen har blekk paa seg. */
	bool TurnPage(const FVector2f& Center);
	/** Har minst Count fiender blekk paa seg? */
	bool HasInked(int32 Count) const;

	const FSecondDraftSettings& GetDraft() const { return Draft.GetSettings(); }
	const FFrozenSettings& GetPage() const { return Page.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	struct FMark
	{
		FVector2f Position = FVector2f(0.f, 0.f);
		/** 0 for et strykemerke. Ellers er det spruten fra kopien, saa stor. */
		float Radius = 0.f;
		float Age = 0.f;
	};

	/** Bygger kopien en gang. Mangler modellen, tegnes den med enkle former. */
	void BuildDouble();
	void ShowDouble(bool bShow);
	void DrawStrokes();
	void DrawDouble();
	void DrawPage();
	void DrawMarks();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;
	UPROPERTY() TObjectPtr<UIldriFigure> Double;

	FInstancePool Balls;
	FInstancePool Cones;
	FLongStrokeSim Strokes;
	FSecondDraftSim Draft;
	FFrozenSim Page;
	TArray<FMark> Marks;
	FVector2f PageCenter = FVector2f(0.f, 0.f);
	EHordeDamage DraftSource = EHordeDamage::Trail;
	float DoubleYaw = 0.f;
	float Clock = 0.f;
	bool bDoubleTried = false;
	bool bDoubleShown = false;
	bool bLinked = false;
};
