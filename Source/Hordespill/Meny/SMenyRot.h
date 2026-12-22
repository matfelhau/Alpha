#pragma once

#include "CoreMinimal.h"
#include "MenyFlyt.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
class SBox;

/** Alle menyskjermene. Leser tilstanden fra AMenyActor, og sender tastetrykk og klikk tilbake dit. */
class SMenyRot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenyRot) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	struct FPage
	{
		EMenyside Side;
		TSharedPtr<SWidget> Widget;
		float Shown = 0.f;
	};

	EMenyside GetSide() const;
	bool IsSelected(int32 Index) const;
	float GetScale() const;
	/** Page toner inn og ut etter hvilken skjerm som er oppe. */
	void AddPage(const TSharedRef<class SOverlay>& Stack, EMenyside Side, const TSharedRef<SWidget>& Content);
	TSharedRef<SWidget> BuildTitle();
	TSharedRef<SWidget> BuildMain();
	TSharedRef<SWidget> BuildCharacters();
	TSharedRef<SWidget> BuildDetails(int32 Index);
	/** Plassen til vaapenet. Bytting kobles paa her naar vaapenlisten finnes. */
	TSharedRef<SWidget> BuildWeapon(const struct FMenyFigur& Figure);
	TSharedRef<SWidget> BuildEntering();
	TSharedRef<SWidget> BuildPaused();
	TSharedRef<SWidget> BuildResult();
	TSharedRef<SWidget> BuildList(EMenyside Side, float Width);
	TSharedRef<SWidget> BuildNumber(const TCHAR* Label, TFunction<FString(const AMenyActor&)> Value);
	TSharedRef<SWidget> BuildHint(const TCHAR* Key, const TCHAR* Meaning);
	/** Tasthjelpen nederst, lik paa alle skjermene. */
	TSharedRef<SWidget> BuildHints(bool bCanGoBack);

	TWeakObjectPtr<AMenyActor> Owner;
	TArray<FPage> Pages;
	TSharedPtr<SBox> Details;
	int32 DetailsFigure = INDEX_NONE;
	float DetailsShown = 0.f;
	FVector2f LastSize = FVector2f(1920.f, 1080.f);
};
