#include "STalentSide.h"

#include "../GameText.h"
#include "InputCoreTypes.h"
#include "MenyStil.h"
#include "RundeTegning.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace
{
	constexpr float RowStep = 88.f;
	constexpr float RowHeight = 72.f;
	/** Der den gylne raden begynner og alt slutter. */
	constexpr float RowLeft = 92.f;
	constexpr float Right = 540.f;
	constexpr float TextTop = 282.f;
	constexpr float PathY = 346.f;
	constexpr float ButtonTop = 510.f;
	constexpr float ButtonHeight = 68.f;

	/** Deler teksten i linjer som faar plass. */
	TArray<FString> Wrap(const FString& Line, const FSlateFontInfo& Font, float Width)
	{
		TArray<FString> Words;
		Line.ParseIntoArray(Words, TEXT(" "));
		TArray<FString> Lines;
		for (const FString& Word : Words)
		{
			const FString Longer = Lines.Num() > 0 ? Lines.Last() + TEXT(" ") + Word : Word;
			float Height = 0.f;
			if (Lines.Num() > 0 && Measure(Longer, Font, Height) <= Width) { Lines.Last() = Longer; }
			else { Lines.Add(Word); }
		}
		return Lines;
	}

	void DrawPath(const FPen& Pen, int32 Level)
	{
		auto Place = [](int32 Number) { return FVector2f(16.f + 124.f * (Number - 1), PathY); };
		const FVector2f First = Place(1);
		const float Owned = Place(Level).X - First.X;
		const float Whole = Place(TalentRules::MaxLevel).X - First.X;
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(First.X, PathY - 0.75f), FVector2f(Whole, 1.5f), Gold(0.35f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(First.X, PathY - 1.f), FVector2f(Owned, 2.f), Gold(Pen.Fade));
		for (int32 Number = 1; Number <= TalentRules::MaxLevel; ++Number)
		{
			const bool bOwned = Number <= Level;
			const bool bNext = Number == Level + 1;
			const bool bLit = bOwned || bNext;
			const bool bBig = TalentRules::ChangesAbility(Number);
			const float Radius = bBig ? 30.f : 11.f;
			const FVector2f Center = Place(Number);
			DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Ink(Pen.Fade));
			if (bNext) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Gold(0.22f * Pen.Fade)); }
			DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Gold((bLit ? 1.f : 0.5f) * Pen.Fade), bNext ? 2.5f : 1.5f);
			if (bBig)
			{
				if (bOwned) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 24.f, Gold(Pen.Fade)); }
				Put(Pen, FString::FromInt(Number), Body(18.f, EWeight::SemiBold), Center.X, PathY, EAlign::Center, bOwned ? Ink() : Cream(bNext ? 1.f : 0.6f), !bOwned);
				continue;
			}
			if (bOwned) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 7.f, Gold(Pen.Fade)); }
			if (Number > 1) { Put(Pen, GameText::MoreDamage(FMath::RoundToInt32(TalentRules::DamageStep * 100.f)), Body(14.25f), Center.X, PathY + 40.f, EAlign::Center, bOwned ? Gold() : Cream(bNext ? 1.f : 0.65f)); }
		}
	}

	void DrawChange(const FPen& Pen, int32 Number, const FString& Line, int32 Level, float Y)
	{
		const bool bLit = Number <= Level + 1;
		const float Wide = Put(Pen, GameText::LevelNumber(Number), Body(18.f, EWeight::SemiBold), 2.f, Y, EAlign::Left, bLit ? Gold() : Cream(0.62f));
		Put(Pen, Line, Body(18.f), 2.f + Wide + 12.f, Y, EAlign::Left, Cream(bLit ? 1.f : 0.62f));
	}

	void DrawButton(const FPen& Pen, const FTalentVisning& View)
	{
		constexpr float Middle = ButtonTop + ButtonHeight * 0.5f;
		if (View.Answer == ETalentAnswer::MaxLevel)
		{
			Put(Pen, GameText::MaxLevel, Heading(27.f, 20), 2.f, Middle, EAlign::Left, Gold());
			return;
		}
		const bool bReady = View.Answer == ETalentAnswer::Ready;
		const float Strong = bReady ? 1.f : 0.4f;
		constexpr float Width = Right - 2.f;
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(2.f, ButtonTop), FVector2f(Width, ButtonHeight), Gold(0.42f * Strong * Pen.Fade), Gold(0.16f * Strong * Pen.Fade), true);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(2.f, ButtonTop), FVector2f(Width, 1.5f), Gold(0.8f * Strong * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(2.f, ButtonTop + ButtonHeight - 1.5f), FVector2f(Width, 1.5f), Gold(0.8f * Strong * Pen.Fade));
		if (bReady)
		{
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(2.f, Middle), 10.f, Gold(Pen.Fade));
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Right, Middle), 10.f, Gold(Pen.Fade));
		}
		if (bReady) { Put(Pen, GameText::Upgrade, Heading(27.f, 20), 32.f, Middle, EAlign::Left, Gold()); }
		else { Put(Pen, GameText::NotEnoughEmbers, Body(18.f), 32.f, Middle, EAlign::Left, Cream(0.7f)); }
		Put(Pen, GameText::EmbersCount(View.Price), Body(18.f, EWeight::SemiBold), Right - 30.f, Middle, EAlign::Right, Cream(bReady ? 1.f : 0.7f));
	}
}

void STalentSide::Construct(const FArguments& Args)
{
	Element = Args._Element;
	Tint = Args._Tint;
	OnRead = Args._OnRead;
	OnMark = Args._OnMark;
	OnUpgrade = Args._OnUpgrade;
}

int32 STalentSide::FindRow(const FTalentVisning& View, const FVector2f& Place)
{
	const int32 Row = FMath::FloorToInt32(Place.Y / RowStep);
	return Place.Y >= 0.f && View.Rows.IsValidIndex(Row) && Place.Y - Row * RowStep <= RowHeight ? Row : INDEX_NONE;
}

bool STalentSide::IsOverButton(const FTalentVisning& View, const FVector2f& Place)
{
	return View.Answer == ETalentAnswer::Ready && Place.Y >= ButtonTop && Place.Y <= ButtonTop + ButtonHeight && Place.X <= Right;
}

int32 STalentSide::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	// Put ganger selv med Fade. De andre tegnefunksjonene faar den med i fargen.
	const FVector2f Size = Geometry.GetLocalSize();
	const float Fade = Style.GetColorAndOpacityTint().A;
	const FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
	const FTalentVisning View = OnRead.IsBound() ? OnRead.Execute() : FTalentVisning();
	if (!View.Rows.IsValidIndex(View.Marked)) { return Layer; }

	for (int32 Index = 0; Index < View.Rows.Num(); ++Index)
	{
		const FTalentRad& Row = View.Rows[Index];
		const bool bMarked = Index == View.Marked;
		const float Top = RowStep * Index;
		const float Middle = Top + RowHeight * 0.5f;
		if (bMarked)
		{
			DrawGradient(Out, Layer, Geometry, FVector2f(RowLeft, Top), FVector2f(Right - RowLeft, RowHeight), Gold(0.42f * Fade), Gold(0.08f * Fade), true);
			DrawGradient(Out, Layer + 1, Geometry, FVector2f(RowLeft, Top), FVector2f(Right - RowLeft, 1.5f), Gold(0.8f * Fade), Gold(0.25f * Fade), true);
			DrawGradient(Out, Layer + 1, Geometry, FVector2f(RowLeft, Top + RowHeight - 1.5f), FVector2f(Right - RowLeft, 1.5f), Gold(0.8f * Fade), Gold(0.25f * Fade), true);
			DrawDiamond(Out, Layer + 2, Geometry, FVector2f(RowLeft, Middle), 7.f, Gold(Fade));
		}
		DrawDiamondLine(Out, Layer + 2, Geometry, FVector2f(RowLeft, Middle), bMarked ? 13.f : 7.f, Gold((bMarked ? 0.7f : 0.5f) * Fade), 1.2f);

		const FVector2f Sign(36.f, Middle);
		const FLinearColor Color = Tint.CopyWithNewOpacity((Row.bAbility ? 1.f : 0.6f) * Fade);
		if (Row.Icon.IsNone()) { DrawElement(Out, Layer, Geometry, Sign, 36.f, Element, Color); }
		else
		{
			DrawDiamond(Out, Layer, Geometry, Sign, 36.f, Ink(0.75f * Fade));
			DrawDiamondLine(Out, Layer + 1, Geometry, Sign, 36.f, Color, 1.6f);
			DrawIcon(Pen, Row.Icon, Sign, 15.f, Color, 2.4f);
		}
		Put(Pen, Row.Name, Heading(27.f, 20), bMarked ? 130.f : 120.f, Middle, EAlign::Left, bMarked ? Gold() : Cream(Row.bAbility ? 0.9f : 0.7f));
		if (!Row.bAbility) { Put(Pen, GameText::InDevelopment, Body(14.f, EWeight::Medium), Right - 14.f, Middle, EAlign::Right, Gold(0.85f)); }
		if (!Row.bReady) { continue; }
		for (int32 Number = 0; Number < TalentRules::MaxLevel; ++Number)
		{
			const FVector2f Center(428.f + 24.f * Number, Middle);
			if (Number < Row.Level) { DrawDiamond(Out, Layer + 2, Geometry, Center, 5.5f, Gold(Fade)); }
			DrawDiamondLine(Out, Layer + 2, Geometry, Center, 8.f, Gold(0.6f * Fade), 1.2f);
		}
	}

	const FTalentRad& Shown = View.Rows[View.Marked];
	const FSlateFontInfo TextFont = Body(18.f);
	const TArray<FString> Lines = Wrap(Shown.Text, TextFont, Right);
	// To linjer rykker litt opp, saa de ikke naar ned i veien.
	const float First = Lines.Num() > 1 && Shown.bReady ? TextTop - 4.f : TextTop;
	for (int32 Index = 0; Index < Lines.Num(); ++Index) { Put(Pen, Lines[Index], TextFont, 2.f, First + 26.f * Index, EAlign::Left, Cream(0.82f)); }
	if (!Shown.bReady)
	{
		Put(Pen, GameText::TalentsSoon, TextFont, 2.f, First + 26.f * Lines.Num() + 18.f, EAlign::Left, Gold(0.85f));
		return Layer + 5;
	}
	DrawPath(Pen, Shown.Level);
	DrawChange(Pen, 3, Shown.LevelThree, Shown.Level, 436.f);
	DrawChange(Pen, 5, Shown.LevelFive, Shown.Level, 472.f);
	DrawButton(Pen, View);
	if (View.bSaveFailed) { Put(Pen, GameText::SaveFailed, Body(18.f, EWeight::SemiBold), 2.f, ButtonTop + ButtonHeight + 22.f, EAlign::Left, Gold()); }
	return Layer + 5;
}

FReply STalentSide::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton && OnRead.IsBound())
	{
		const FTalentVisning View = OnRead.Execute();
		const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
		const int32 Row = FindRow(View, Place);
		if (Row != INDEX_NONE) { OnMark.ExecuteIfBound(Row); }
		else if (IsOverButton(View, Place)) { OnUpgrade.ExecuteIfBound(); }
	}
	// SMenyRot tar resten, saa menyen beholder tastaturet.
	return FReply::Unhandled();
}

FCursorReply STalentSide::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const FTalentVisning View = OnRead.IsBound() ? OnRead.Execute() : FTalentVisning();
	const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	return FindRow(View, Place) != INDEX_NONE || IsOverButton(View, Place) ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}
