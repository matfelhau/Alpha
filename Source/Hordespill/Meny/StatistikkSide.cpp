#include "StatistikkSide.h"

#include "../GameText.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "StatVisning.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

namespace
{
	constexpr float BarStep = 50.f;
	constexpr float FactStep = 45.f;
	constexpr float ColumnHeight = 186.f;
	constexpr float WeekStep = 26.f;
	constexpr float TitleHeight = 40.f;
	constexpr float Air = 36.f;

	FSlateFontInfo Fit(const FString& Line, float Size, float Width)
	{
		float Tall = 0.f;
		const float Wide = RundeTegning::Measure(Line, Heading(Size, 0), Tall);
		return Heading(Wide > Width ? Size * Width / Wide : Size, 0);
	}

	void DrawColumns(const FPen& Pen, const FStatDel& Part, float From, float Width, float Y)
	{
		const float Floor = Y + 24.f + ColumnHeight;
		float Most = 0.f;
		int32 Best = 0;
		for (int32 Index = 0; Index < Part.Values.Num(); ++Index)
		{
			if (Part.Values[Index] > Most)
			{
				Most = Part.Values[Index];
				Best = Index;
			}
		}
		if (Most <= 0.f) { return; }
		constexpr float Between = 6.f;
		// Faa runder skal ikke gi brede blokker.
		const float Bar = FMath::Min(48.f, (Width + Between) / Part.Values.Num() - Between);
		for (int32 Index = 0; Index < Part.Values.Num(); ++Index)
		{
			const float X = From + (Bar + Between) * Index;
			const float Height = FMath::Max(2.f, (ColumnHeight - 24.f) * Part.Values[Index] / Most);
			const float Light = Index == Best ? 1.f : 0.6f;
			DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Floor - Height), FVector2f(Bar, Height), Gold(Light * Pen.Fade), Gold(0.35f * Light * Pen.Fade), false);
			if (Index == Best) { Put(Pen, Part.Top, Body(14.5f, EWeight::SemiBold), X + 0.5f * Bar, Floor - Height - 15.f, EAlign::Center, Gold()); }
		}
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Floor + 2.f), FVector2f(Width, 1.5f), Gold(0.5f * Pen.Fade));
	}

	void DrawWeek(const FPen& Pen, const FStatDel& Part, float From, float Width, float Y)
	{
		constexpr int32 NumDays = 7;
		constexpr int32 NumHours = 24;
		if (Part.Values.Num() != NumDays * NumHours) { return; }
		static const TCHAR* const Names[NumDays] = { TEXT("Mon"), TEXT("Tue"), TEXT("Wed"), TEXT("Thu"), TEXT("Fri"), TEXT("Sat"), TEXT("Sun") };
		const float Most = FMath::Max(1.f, FMath::Max(Part.Values));
		constexpr float Names0 = 52.f;
		const float Step = (Width - Names0) / NumHours;
		const float Start = Y + TitleHeight;
		for (int32 Day = 0; Day < NumDays; ++Day)
		{
			const float Top = Start + WeekStep * Day;
			Put(Pen, Names[Day], Body(13.5f), From, Top + 0.5f * WeekStep - 1.f, EAlign::Left, Cream(0.8f));
			for (int32 Hour = 0; Hour < NumHours; ++Hour)
			{
				const float Share = Part.Values[Day * NumHours + Hour] / Most;
				const FLinearColor Tint = Share > 0.f ? Gold((0.25f + 0.75f * FMath::Sqrt(Share)) * Pen.Fade) : Cream(0.06f * Pen.Fade);
				DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From + Names0 + Step * Hour, Top), FVector2f(Step - 3.f, WeekStep - 4.f), Tint);
			}
		}
		for (const int32 Hour : { 0, 6, 12, 18 }) { Put(Pen, FString::Printf(TEXT("%02d"), Hour), Body(13.f), From + Names0 + Step * Hour, Start + WeekStep * NumDays + 12.f, EAlign::Left, Cream(0.75f)); }
	}

	void DrawPart(const FPen& Pen, const FStatDel& Part, float From, float Width, float Y)
	{
		Put(Pen, Part.Title, Heading(19.f, 30), From, Y, EAlign::Left, Gold());
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Y + 24.f), FVector2f(Width, 1.5f), Gold(0.55f * Pen.Fade), Gold(0.15f * Pen.Fade), true);
		if (Part.Kind == EStatDel::Columns) { DrawColumns(Pen, Part, From, Width, Y); return; }
		if (Part.Kind == EStatDel::Week) { DrawWeek(Pen, Part, From, Width, Y); return; }
		const bool bBars = Part.Kind == EStatDel::Bars;
		for (int32 Index = 0; Index < Part.Rows.Num(); ++Index)
		{
			const FStatRad& Row = Part.Rows[Index];
			const float Line = Y + 54.f + (bBars ? BarStep : FactStep) * Index;
			Put(Pen, Row.Name, Body(15.f), From, Line, EAlign::Left, Cream(bBars ? 1.f : 0.82f));
			Put(Pen, Row.Value, Body(15.5f, EWeight::SemiBold), From + Width, Line, EAlign::Right, Cream());
			if (bBars)
			{
				DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Line + 19.f), FVector2f(Width, 5.f), Cream(0.14f * Pen.Fade));
				DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(From, Line + 19.f), FVector2f(FMath::Max(3.f, Width * Row.Share), 5.f), Row.Tint.CopyWithNewOpacity(Row.Tint.A * Pen.Fade));
			}
			else { DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Line + 22.f), FVector2f(Width, 1.f), Gold(0.4f * Pen.Fade), Gold(0.12f * Pen.Fade), true); }
		}
	}
}

float StatistikkSide::GetHeight(const FStatDel& Part)
{
	switch (Part.Kind)
	{
	case EStatDel::Bars: return TitleHeight + BarStep * Part.Rows.Num() + Air;
	case EStatDel::Columns: return 24.f + ColumnHeight + Air + 10.f;
	case EStatDel::Week: return TitleHeight + WeekStep * 7 + 26.f + Air;
	default: return TitleHeight + FactStep * Part.Rows.Num() + Air;
	}
}

void StatistikkSide::Draw(const FPen& Pen, const FStatVisning& View, int32 Marked)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.9f * Pen.Fade));
	Put(Pen, GameText::Statistics, Heading(48.f, 40), Left, 102.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 7.f, 156.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 22.f, 155.f), FVector2f(1698.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	if (View.bEmpty)
	{
		Put(Pen, GameText::Stat::NothingYet, Body(21.f), Left, 260.f, EAlign::Left, Cream(0.85f));
		return;
	}
	for (int32 Index = 0; Index < View.Groups.Num(); ++Index)
	{
		const float Y = Top + (RowHeight + RowGap) * Index;
		const bool bMarked = Index == Marked;
		if (bMarked)
		{
			DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left, Y), FVector2f(RowWidth, RowHeight), Gold(0.4f * Pen.Fade), Gold(0.03f * Pen.Fade), true);
			for (const float Edge : { Y, Y + RowHeight - 1.5f }) { DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Edge), FVector2f(RowWidth, 1.5f), Gold(0.8f * Pen.Fade), Gold(0.2f * Pen.Fade), true); }
		}
		Put(Pen, View.Groups[Index].Name, Heading(22.f, 10), Left + 24.f, Y + 0.5f * RowHeight, EAlign::Left, bMarked ? Gold() : Cream(0.85f));
	}
	Put(Pen, View.Since, Body(13.5f), Left + 24.f, Top + (RowHeight + RowGap) * View.Groups.Num() + 20.f, EAlign::Left, Cream(0.6f));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(440.f, 200.f), FVector2f(1.5f, 770.f), Gold(0.5f * Pen.Fade), Gold(0.05f * Pen.Fade), false);
	if (!View.Groups.IsValidIndex(Marked)) { return; }

	const FStatGruppe& Group = View.Groups[Marked];
	constexpr float First = 480.f;
	constexpr float Step = 345.f;
	for (int32 Index = 0; Index < Group.Numbers.Num(); ++Index)
	{
		const float X = First + Step * Index;
		Put(Pen, Group.Numbers[Index].Key, Fit(Group.Numbers[Index].Key, 50.f, Step - 35.f), X, 240.f, EAlign::Left, Gold());
		Put(Pen, Group.Numbers[Index].Value, Body(15.f), X + 2.f, 298.f, EAlign::Left, Cream(0.82f));
	}
	struct FColumn
	{
		const TArray<FStatDel>& Parts;
		float From;
		float Width;
	};
	for (const FColumn& Column : { FColumn{ Group.Left, First, 620.f }, FColumn{ Group.Right, 1180.f, 640.f } })
	{
		float Y = PartsTop;
		for (const FStatDel& Part : Column.Parts)
		{
			DrawPart(Pen, Part, Column.From, Column.Width, Y);
			Y += GetHeight(Part);
		}
	}
}
