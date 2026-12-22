#include "Samlingside.h"

#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	const FVector2f Card(400.f, 368.f);
	const FVector2f Step(440.f, 400.f);
	const FVector2f First(100.f, 200.f);
	const FLinearColor& GetTint(const FSidefigur& Figure)
	{
		static const FLinearColor None = Gold();
		return Figure.Element.IsEmpty() ? None : Figure.Tint;
	}
}

FSamlingside::FSamlingside(const TArray<FSidefigur>& InFigures, int32 InMarked, TFunction<void(int32)> InOpen) : Figures(InFigures), OnOpen(MoveTemp(InOpen))
{
	Grid = { Figures.Num(), Columns, FMath::Clamp(InMarked, 0, FMath::Max(0, Figures.Num() - 1)) };
	ShowRow(Grid.Marked / Columns - RowsShown + 1);
}


int32 FSamlingside::GetOwned() const
{
	int32 Count = 0;
	for (const FSidefigur& Figure : Figures) { Count += Figure.bOwned ? 1 : 0; }
	return Count;
}

FVector2f FSamlingside::GetPlace(int32 Index) const
{
	return First + FVector2f(Step.X * (Index % Columns), Step.Y * (Index / Columns - FirstRow));
}

void FSamlingside::Draw(const RundeTegning::FPen& Pen) const
{
	DrawTitle(Pen, SideTekst::Collection, Gold());
	RundeTegning::Put(Pen, SideTekst::Count(GetOwned(), Figures.Num()), Body(36.f, EWeight::SemiBold), 1820.f, 126.f, EAlign::Right, Gold());
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		if (!IsShown(Index)) { continue; }
		const FSidefigur& Figure = Figures[Index];
		const FVector2f Place = GetPlace(Index);
		const FVector2f Center = Place + Card * 0.5f;
		const bool bMarked = Index == Grid.Marked;
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Card, Ink(0.92f * Pen.Fade));
		const FSlateBrush* Portrait = SideBilder::FindPortrait(Figure.Id);
		if (Portrait) { DrawPicture(Above(Pen, 1), *Portrait, Place, Card, FVector2f(0.5f, 0.34f), Figure.bOwned ? 1.f : 0.06f); }
		else { DrawElementSign(Above(Pen, 1), Figure.Element, Center - FVector2f(0.f, 20.f), 92.f, GetTint(Figure).CopyWithNewOpacity(Figure.bOwned ? 1.f : 0.3f), Figure.bOwned); }
		DrawGradient(Pen.Out, Pen.Layer + 5, Pen.Geometry, Place + FVector2f(0.f, Card.Y * 0.62f), FVector2f(Card.X, Card.Y * 0.38f), Ink(0.f), Ink(0.94f * Pen.Fade), false);
		const FPen Up = Above(Pen, 6);
		if (Figure.bOwned)
		{
			RundeTegning::Put(Up, Figure.GetShortName(), Heading(30.f, 20), Place.X + 24.f, Place.Y + Card.Y - 36.f, EAlign::Left, Cream());
			// Tegnet ligger over bildet naar det er et bilde.
			if (Portrait && !Figure.Element.IsEmpty()) { DrawElementSign(Up, Figure.Element, Place + FVector2f(Card.X - 44.f, Card.Y - 44.f), 32.f, Figure.Tint); }
		}
		else
		{
			const float Since = Clock - ShakeTime;
			const float Shake = bMarked && Since < 0.4f ? 9.f * FMath::Sin(Since * 48.f) * (1.f - Since / 0.4f) : 0.f;
			DrawMark(Up, TEXT("Lock"), Center + FVector2f(Shake, 0.f), 32.f, Gold(bMarked ? 1.f : 0.75f), 4.f);
		}
		DrawFrame(Up, Place, Card, bMarked ? 3.f : 1.5f, bMarked ? Gold() : IsHovered(0, Index) ? Gold(0.9f) : Gold(Figure.bOwned ? 0.55f : 0.22f));
	}
	for (int32 Row = 0; GetNumRows() > RowsShown && Row < GetNumRows(); ++Row)
	{
		const bool bHere = Row >= FirstRow && Row < FirstRow + RowsShown;
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(1856.f, 570.f + 28.f * Row), bHere ? 8.f : 5.f, Gold((bHere ? 1.f : 0.45f) * Pen.Fade));
	}
	DrawKeys(Pen, { TEXT("W A S D"), SideTekst::Select, TEXT("Enter"), SideTekst::Open, TEXT("Esc"), SideTekst::Back });
}

TArray<FSidefelt> FSamlingside::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		if (IsShown(Index)) { Fields.Add({ GetPlace(Index), Card, 0, Index }); }
	}
	return Fields;
}

void FSamlingside::OpenFigure(int32 Index)
{
	if (!Figures.IsValidIndex(Index)) { return; }
	Grid.Marked = Index;
	if (Figures[Index].bOwned) { OnOpen(Index); }
	else { ShakeTime = Clock; }
}

void FSamlingside::Press(const FSidefelt& Field) { OpenFigure(Field.Index); }

bool FSamlingside::Key(ESidetast Pressed)
{
	if (Pressed == ESidetast::Confirm) { OpenFigure(Grid.Marked); return true; }
	if (!Grid.Move(Pressed)) { return false; }
	const int32 Row = Grid.Marked / Columns;
	if (Row < FirstRow) { ShowRow(Row); }
	else if (Row >= FirstRow + RowsShown) { ShowRow(Row - RowsShown + 1); }
	return true;
}

void FSamlingside::Scroll(float Steps) { ShowRow(FirstRow + (Steps < 0.f ? 1 : -1)); }
