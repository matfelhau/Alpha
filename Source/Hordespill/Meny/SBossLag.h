#pragma once

#include "CoreMinimal.h"
#include "../Fiender/BossMoments.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

class AHordeGameMode;
class UTexture2D;

/** Det HUD-en viser om bosser og fiender: ankomst, seier, effekter paa bossen, nye fiender, livlinjer paa de toeffe, og sjansene i en kiste. */
struct FBossLagVisning
{
	/** 0 mens maalerne er skjult. */
	float Shown = 0.f;
	EHordeKind Boss = EHordeKind::Count;
	float Arrival = 0.f;
	float Defeat = 0.f;
	float FightTime = 0.f;

	/** Effektene paa bossen. Tomme vises ikke. */
	float BossShown = 0.f;
	float Burn = 0.f;
	float Root = 0.f;
	int32 Charges = 0;

	struct FTough
	{
		EHordeKind Kind = EHordeKind::Count;
		/** Andel av skjermen. */
		FVector2f Place = FVector2f(0.f, 0.f);
		float Health = 1.f;
	};
	TArray<FTough, TInlineAllocator<8>> Tough;

	FNewEnemyCards Cards;

	float ChestShown = 0.f;
	int32 ChestRound = 0;
	float Clock = 0.f;
};

/** Eget lag oppaa skjermen under runden, saa SRundeHud ikke trenger aa kjenne det. */
class SBossLag : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBossLag) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	/** Bildene av fiendene, en plass per EHordeKind. Den som kaller, holder dem i live. Tomme plasser gir lag uten bilde. */
	void SetPictures(const TArray<TObjectPtr<UTexture2D>>& Textures);
	/** En gang per rute. Project gir sted paa skjermen i piksler, og Z under null bak kameraet. */
	void Read(const AHordeGameMode& GameMode, float Shown, const FVector2f& Screen, TFunctionRef<FVector(const FVector&)> Project);

	/** Sant mens ankomsten fyller skjermen. */
	bool IsFilling() const { return View.Arrival > 0.5f; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	FBossLagVisning View;
	float LastRunTime = 0.f;
	FSlateBrush Pictures[EnemyKinds::Num];
};
