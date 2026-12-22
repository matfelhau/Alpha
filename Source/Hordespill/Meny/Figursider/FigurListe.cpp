#include "FigurListe.h"

#include "../MenyStil.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace FigurListePriv
{
	/** Skriften i stoerrelsen fra Settings. */
	FSlateFontInfo Chosen(const FSlateFontInfo& Font) { return Scaled(Font).Get(); }

	void DrawLineUnder(const FPen& Pen)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H - 1.f), FVector2f(Pen.W, 1.f), Gold(0.24f * Pen.Fade));
	}
}

FigurListe::FRow FigurListe::GetRow(int32 Count)
{
	constexpr float Most = 120.f;
	constexpr float Least = 72.f;
	const float Pitch = FMath::Clamp((ListEnd - ListTop) / FMath::Max(1, Count), Least, Most);
	const float Large = (Pitch - Least) / (Most - Least);
	const float Gap = FMath::Lerp(2.f, 16.f, Large);
	return { .Height = Pitch - Gap, .Gap = Gap, .Name = FMath::Lerp(24.f, 31.5f, Large), .Status = FMath::Lerp(13.f, 16.5f, Large), .Sign = FMath::Lerp(33.f, 41.f, Large) };
}

FigurListe::FCell FigurListe::GetCell(int32 Count)
{
	if (Count <= 3) { return { .Width = (Width - LabelWidth) / 3.f, .Height = 152.f, .Sign = 48.f, .Text = 18.f, .bLabelBeside = true }; }
	const float Cell = FMath::Min(130.f, Width / Count);
	// Det lengste navnet, Magnetism, skal ogsaa faa plass.
	const float Sign = FMath::Min(44.f, Cell * 0.43f);
	return { .Width = Cell, .Height = 2.4f * Sign + 32.f, .Sign = Sign, .Text = FMath::Clamp(0.145f * Cell, 11.5f, 17.f), .bLabelBeside = false };
}

float FigurListe::GetNameSize(const FString& Name)
{
	constexpr float Largest = 74.f;
	float Height = 0.f;
	const float Wide = Measure(Name, Heading(Largest, 20), Height);
	return Wide <= Width ? Largest : Largest * Width / Wide;
}

void FigurListe::DrawVeil(const FPen& Pen)
{
	const FVector2f Size = Pen.Geometry.GetLocalSize();
	struct FStep { float X; float Strength; };
	auto Across = [&](const TArray<FStep>& Steps)
	{
		for (int32 Index = 1; Index < Steps.Num(); ++Index)
		{
			const FStep& From = Steps[Index - 1];
			const FStep& To = Steps[Index];
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(From.X * Size.X, 0.f), FVector2f((To.X - From.X) * Size.X, Size.Y), Ink(From.Strength * Pen.Fade), Ink(To.Strength * Pen.Fade), true);
		}
	};
	Across({ { 0.f, 0.6f }, { 0.22f, 0.5f }, { 0.38f, 0.f } });
	Across({ { 0.57f, 0.f }, { 0.665f, 0.72f }, { 0.94f, 0.72f }, { 1.f, 0.6f } });
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, 0.86f * Size.Y), FVector2f(Size.X, 0.14f * Size.Y), Ink(0.f), Ink(0.7f * Pen.Fade), false);
}

void FigurListe::DrawName(const FPen& Pen, const FString& Name)
{
	Put(Pen, Name, Heading(GetNameSize(Name), 20), -4.f, 0.5f * Pen.H, EAlign::Left, Cream());
}

void FigurListe::DrawFigure(const FPen& Pen, const FRow& Row, const FString& Name, const FString& Status, const FString& Element, const FLinearColor& Tint, float Marked)
{
	if (Marked > 0.01f)
	{
		const float Reach = Pen.W * (0.7f + 0.3f * Marked);
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Reach, Pen.H), Gold(0.36f * Marked * Pen.Fade), Gold(0.f), true);
		for (const float Y : { 0.f, Pen.H - 2.f }) { DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Y), FVector2f(Reach, 2.f), Gold(0.9f * Marked * Pen.Fade), Gold(0.f), true); }
	}
	const float Middle = 0.5f * Pen.H;
	const FVector2f Sign(56.f, Middle);
	if (Element.IsEmpty()) { DrawUpgrade(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Row.Sign, NAME_None, Gold(0.5f * Pen.Fade)); }
	else { DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Row.Sign, Element, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade)); }

	constexpr float X = 124.f;
	const FLinearColor Face = FMath::Lerp(Cream(), Gold(), Marked);
	const FSlateFontInfo NameFont = FigurListePriv::Chosen(Heading(Row.Name, 20));
	if (Status.IsEmpty()) { Put(Pen, Name, NameFont, X, Middle, EAlign::Left, Face); return; }
	Put(Pen, Name, NameFont, X, Middle - 0.15f * Pen.H, EAlign::Left, Face);
	Put(Pen, Status, FigurListePriv::Chosen(Body(Row.Status)), X + 1.f, Middle + 0.26f * Pen.H, EAlign::Left, Cream(FMath::Lerp(0.72f, 1.f, Marked)));
}

void FigurListe::DrawElementCell(const FPen& Pen, const FCell& Cell, const FString& Element, const FLinearColor& Tint, bool bCurrent)
{
	const FVector2f Sign(0.5f * Pen.W, 1.2f * Cell.Sign);
	if (bCurrent)
	{
		DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Sign, 1.2f * Cell.Sign, Gold(0.16f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer, Pen.Geometry, Sign, 1.2f * Cell.Sign, Gold(Pen.Fade), 2.f);
	}
	DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Cell.Sign * (bCurrent ? 1.f : 0.88f), Element, Tint.CopyWithNewOpacity((bCurrent ? 1.f : 0.75f) * Pen.Fade));
	// Navnet kan ikke vokse med Settings her, for cellene staar tett.
	Put(Pen, Element, Body(Cell.Text, EWeight::Medium), 0.5f * Pen.W, Pen.H - 14.f, EAlign::Center, bCurrent ? Gold() : Cream(0.78f));
}

void FigurListe::DrawFact(const FPen& Pen, const FString& Label, const FString& Value, const FLinearColor& Tint)
{
	FigurListePriv::DrawLineUnder(Pen);
	Put(Pen, Label, FigurListePriv::Chosen(Body(18.f)), 0.f, 0.5f * Pen.H, EAlign::Left, Cream(0.72f));
	Put(Pen, Value, FigurListePriv::Chosen(Body(21.f, EWeight::SemiBold)), Pen.W, 0.5f * Pen.H, EAlign::Right, Tint);
}

void FigurListe::DrawAbility(const FPen& Pen, const FString& Name, const FString& Note, bool bReady)
{
	FigurListePriv::DrawLineUnder(Pen);
	Put(Pen, Name, FigurListePriv::Chosen(Body(21.f, EWeight::SemiBold)), 0.f, 0.5f * Pen.H, EAlign::Left, Cream(bReady ? 1.f : 0.82f));
	if (!bReady) { Put(Pen, Note, FigurListePriv::Chosen(Body(16.5f)), Pen.W, 0.5f * Pen.H, EAlign::Right, Gold()); }
}
