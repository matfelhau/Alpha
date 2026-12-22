#pragma once

#include "Figurside.h"

struct FEvnetall
{
	FString Name;
	FString Value;
};

/** En evne med film, tekst og tall. */
struct FFilmevne
{
	/** Fra figurlisten, f.eks. Burst. */
	FName Id;
	FString Name;
	FString Text;
	TArray<FEvnetall> Numbers;
	bool bReady = true;
};

/** Watch the Ability: evnene til venstre, og en liten film av den valgte i loekke. */
class HORDESPILL_API FFilmside : public FFigurside
{
public:
	FFilmside(const FSidefigur& InFigure, const TArray<FFilmevne>& InAbilities) : Figure(InFigure), Abilities(InAbilities) {}

	virtual void Tick(float DeltaSeconds) override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override { Show(Field.Index); }
	virtual bool Key(ESidetast Pressed) override;

	int32 GetShown() const { return Shown; }
	float GetTime() const { return Time; }

private:
	void Show(int32 Index);

	FSidefigur Figure;
	TArray<FFilmevne> Abilities;
	int32 Shown = 0;
	float Time = 0.f;
};
