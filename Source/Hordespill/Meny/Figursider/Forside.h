#pragma once

#include "Figurside.h"

/** To farger bak en figur paa forsiden hennes. */
struct FForsidefarger
{
	FLinearColor Left;
	FLinearColor Right;
};

/**
 * Character Splash: den store forsiden til en figur. Fornavnet gaar over hele skjermen bak henne, og ett trykk viser neste.
 */
class HORDESPILL_API FForside : public FFigurside
{
public:
	/** InShow kalles naar en annen figur vises, og InPlay naar man vil se hvordan hun spilles. */
	FForside(const TArray<FSidefigur>& InFigures, int32 InShown, TFunction<void(int32)> InShow, TFunction<void()> InPlay);

	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;

	enum EAction { Move, Play };
	int32 GetShown() const { return Shown; }
	/** Figurene med eget sett farger faar det. Andre faar fargen til elementet sitt, moerk og lys. */
	static FForsidefarger GetColors(const FSidefigur& Figure);
	/** Skriftstoerrelsen som fyller bredden, uansett hvor langt navnet er. */
	static float GetNameSize(const FString& Name, float Width);

private:
	void Step(int32 Way);
	/** 0 naar figuren nettopp er byttet, 1 naar hun er paa plass. */
	float GetArrival() const;

	TArray<FSidefigur> Figures;
	int32 Shown = 0;
	TFunction<void(int32)> OnShow;
	TFunction<void()> OnPlay;
	float Since = 0.f;
	float Way = 1.f;
};
