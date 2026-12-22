#pragma once

#include "Figurside.h"

/** Bond Level: hvor godt spilleren kjenner figuren, og hva det har gitt. */
class HORDESPILL_API FBondside : public FFigurside
{
public:
	FBondside(const FSidefigur& InFigure, int32 InRuns) : Figure(InFigure), Runs(InRuns) {}

	virtual void Draw(const RundeTegning::FPen& Pen) const override;

private:
	FSidefigur Figure;
	int32 Runs = 0;
};
