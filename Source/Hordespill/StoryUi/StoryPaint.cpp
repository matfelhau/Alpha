#include "StoryPaint.h"

#include "../Goals/GoalDrawing.h"
#include "../Meny/MenyStil.h"
#include "Rendering/DrawElements.h"

using namespace MenyStil;
using namespace RundeTegning;

FLinearColor StoryPaint::Green(float Alpha) { return FLinearColor(FColor(0x8C, 0xE0, 0x8F)).CopyWithNewOpacity(Alpha); }
bool StoryPaint::IsInside(const FVector2f& Place, float X, float Y, float Wide, float Tall) { return Place.X >= X && Place.X <= X + Wide && Place.Y >= Y && Place.Y <= Y + Tall; }

FPen StoryPaint::Above(const FPen& Pen, int32 Layers) { return FPen{ Pen.Out, Pen.Layer + Layers, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }; }

void StoryPaint::DrawPicture(const FPen& Pen, const FSlateBrush* Picture, const FVector2f& Offset, const FVector2f& Size, float Strong)
{
	if (Picture) { FSlateDrawElement::MakeBox(Pen.Out, Pen.Layer, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Offset)), Picture, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Strong * Pen.Fade)); }
}

/** Bildet er 16:9 og dekker hele skjermen, ogsaa paa brede skjermer. */
void StoryPaint::DrawBackdrop(const FPen& Pen, const FSlateBrush* Picture)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(Pen.Fade));
	const float Scale = FMath::Max(Pen.W / 1920.f, Pen.H / 1080.f);
	const FVector2f Size(1920.f * Scale, 1080.f * Scale);
	DrawPicture(Above(Pen, 1), Picture, FVector2f((Pen.W - Size.X) * 0.5f, (Pen.H - Size.Y) * 0.5f), Size);
}

void StoryPaint::Shade(const FPen& Pen, float X, float Y, float Wide, float Tall, float From, float To, bool bAcross)
{
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(X, Y), FVector2f(Wide, Tall), Ink(From * Pen.Fade), Ink(To * Pen.Fade), bAcross);
}

void StoryPaint::DrawFrame(const FPen& Pen, const FVector2f& Offset, const FVector2f& Size, float Thick, const FLinearColor& Tint)
{
	const FLinearColor Line = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset, FVector2f(Size.X, Thick), Line);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset + FVector2f(0.f, Size.Y - Thick), FVector2f(Size.X, Thick), Line);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset, FVector2f(Thick, Size.Y), Line);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset + FVector2f(Size.X - Thick, 0.f), FVector2f(Thick, Size.Y), Line);
}

void StoryPaint::DrawButton(const FPen& Pen, const FString& Name, const FVector2f& Offset, const FVector2f& Size, bool bMarked)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset, Size, Ink(0.85f * Pen.Fade));
	if (bMarked) { DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Offset, Size, Gold(0.55f * Pen.Fade), Gold(0.15f * Pen.Fade), true); }
	DrawFrame(Above(Pen, 2), Offset, Size, bMarked ? 3.f : 1.5f, Gold(bMarked ? 1.f : 0.45f));
	Put(Above(Pen, 3), Name, GoalDrawing::Fit(Name, Heading(31.f, 20), Size.X - 40.f), Offset.X + Size.X * 0.5f, Offset.Y + Size.Y * 0.5f, EAlign::Center, Cream());
}

float StoryPaint::GetWidth(const FString& Line, const FSlateFontInfo& Font)
{
	float Tall = 0.f;
	return Measure(Line, Font, Tall);
}

/** En eller to linjer. Den andre faar resten. */
TArray<FString> StoryPaint::SplitTitle(const FString& Title, const FSlateFontInfo& Font, float Wide)
{
	if (GetWidth(Title, Font) <= Wide) { return { Title }; }
	int32 Cut = INDEX_NONE;
	for (int32 Index = 0; Index < Title.Len(); ++Index) { if (Title[Index] == TEXT(' ') && GetWidth(Title.Left(Index), Font) <= Wide) { Cut = Index; } }
	if (Cut == INDEX_NONE) { return { Title }; }
	return { Title.Left(Cut), Title.Mid(Cut + 1) };
}
