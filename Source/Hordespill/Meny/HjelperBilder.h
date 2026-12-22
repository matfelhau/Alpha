#pragma once

#include "CoreMinimal.h"
#include "RundeTegning.h"

struct FRundeHjelper;

/** Hjelperne paa laget, til hoeyre under runden. Kanten fylles til evnen er klar, og bildet lyser mens hun hjelper til. */
namespace HjelperBilder
{
	void Draw(const RundeTegning::FPen& Pen, TConstArrayView<FRundeHjelper> Helpers);
}
