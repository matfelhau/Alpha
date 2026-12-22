#pragma once

#include "Figurside.h"

/** Character Story: sitat, det hun liker og ikke, og kapitler som aapnes ved aa spille henne. */
class HORDESPILL_API FHistorieside : public FFigurside
{
public:
	FHistorieside(const FSidefigur& InFigure, int32 InRuns);

	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override { Chapter = Field.Index; }
	virtual bool Key(ESidetast Pressed) override;

	int32 GetChapter() const { return Chapter; }

private:
	FSidefigur Figure;
	int32 Runs = 0;
	int32 Chapter = 0;
};
