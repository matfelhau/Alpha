#pragma once

#include "Figurside.h"

/** Et element paa hjulet, og det det gjoer med fiendene. */
struct FElementvalg
{
	FString Name;
	FLinearColor Tint = FLinearColor::White;
	FString Effect;
	FString Text;
};

/** Element Wheel: det valgte elementet staar oeverst, og hele siden tar fargen dets. */
class HORDESPILL_API FElementside : public FFigurside
{
public:
	FElementside(const FString& InName, const TArray<FElementvalg>& InElements, int32 InChosen, TFunction<bool(int32)> InChoose);

	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override { Choose(Field.Index); }
	virtual bool Key(ESidetast Pressed) override;

	int32 GetChosen() const { return Chosen; }
	/** Midten av tegnet. Det valgte ender oeverst. */
	FVector2f GetPlace(int32 Index) const;
	/** 1 oeverst, 0 naar det er minst en plass unna. */
	float GetFocus(int32 Index) const;

private:
	void Choose(int32 Index);

	FString Name;
	TArray<FElementvalg> Elements;
	TFunction<bool(int32)> OnChoose;
	int32 Chosen = 0;
	/** Hvor langt hjulet er dreid, i plasser. Vokser uten grense. */
	float Turn = 0.f;
	float TargetTurn = 0.f;
	FLinearColor Tint;
};
