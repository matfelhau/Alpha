#pragma once

#include "CoreMinimal.h"
#include "Figurside.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;

struct FFigurradvalg
{
	FName Page;
	const TCHAR* Label = TEXT("");
	/** Tegnet i SideTegning. */
	FName Icon;
};

/** Raden under figuren paa Characters som aapner sidene om henne. Tallene paa tastaturet gjoer det samme. */
class HORDESPILL_API FFigurrad : public FFigurside
{
public:
	/** InRead leses hver gang, for raden foelger figuren som er bladd fram. */
	FFigurrad(TFunction<TArray<FFigurradvalg>()> InRead, TFunction<void(FName)> InOpen) : Read(MoveTemp(InRead)), OnOpen(MoveTemp(InOpen)) {}

	static const FVector2f Size;
	virtual void DrawBehind(const RundeTegning::FPen&) const override {}
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override { OpenPage(Field.Index); }
	/** Nummeret fra 0. false naar det ikke finnes. */
	bool OpenPage(int32 Index);

private:
	/** Aatte skal faa plass mellom listen og Select. */
	static constexpr float Spacing = 77.f;
	static float GetX(int32 Index, int32 Count) { return Size.X * 0.5f + Spacing * (Index - 0.5f * (Count - 1)); }

	TFunction<TArray<FFigurradvalg>()> Read;
	TFunction<void(FName)> OnOpen;
};

/** Holder raden nederst paa skjermen, uten aa dekke resten for musa. */
class SFigurrad : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFigurrad) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const TSharedRef<FFigurrad>& InRow);
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	TSharedPtr<FFigurrad> Row;
};
