#include "Figurside.h"

#include "../MenyStil.h"
#include "../RundeTegning.h"

void FFigurside::DrawBehind(const RundeTegning::FPen& Pen) const
{
	using namespace MenyStil;
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Ink(0.72f * Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Pen.H * 0.62f), FVector2f(Pen.W, Pen.H * 0.38f), Ink(0.f), Ink(0.6f * Pen.Fade), false);
}

const FSidefelt* FFigurside::FindField(const TArray<FSidefelt>& Fields, const FVector2f& Point) const
{
	for (int32 Index = Fields.Num() - 1; Index >= 0; --Index)
	{
		if (Fields[Index].Contains(Point)) { return &Fields[Index]; }
	}
	return nullptr;
}
