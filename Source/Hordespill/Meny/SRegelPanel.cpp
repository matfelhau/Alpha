#include "SRegelPanel.h"

#include "../GameText.h"
#include "../Shop/HordeProgress.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyStil.h"
#include "ValutaDeler.h"

using namespace MenyStil;
using namespace RundeTegning;

/** Eget navnerom, saa korte navn ikke kolliderer naar Unreal bygger flere filer sammen. */
namespace RegelTegning
{
	constexpr float TitleHeight = 62.f;
	constexpr float SumHeight = 64.f;
	constexpr float Gap = 10.f;

	const FLinearColor& Red()
	{
		static const FLinearColor Tint(FColor(0xF0, 0x6A, 0x72));
		return Tint;
	}

	const TCHAR* GetName(EChallenge Rule)
	{
		switch (Rule)
		{
		case EChallenge::TwiceHorde: return GameText::TwiceTheHorde;
		case EChallenge::NoHealing: return GameText::NoHealing;
		case EChallenge::EarlyBosses: return GameText::BossesComeEarly;
		default: return GameText::EveryoneIsFaster;
		}
	}

	void Symbol(const FPen& Pen, EChallenge Rule, const FVector2f& Center, float Radius, const FLinearColor& Tint)
	{
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Tint, 1.5f);
		const float Half = Radius * 0.42f;
		if (Rule == EChallenge::TwiceHorde) { DrawIcon(Pen, TEXT("Skull"), Center, Half, Tint, 2.f); return; }
		if (Rule == EChallenge::EarlyBosses) { DrawIcon(Pen, TEXT("Bell"), Center, Half, Tint, 2.f); return; }
		auto Path = [&](std::initializer_list<FVector2f> Points)
		{
			TArray<FVector2f> Placed;
			for (const FVector2f& Point : Points) { Placed.Add(Center + Point * Half); }
			Stroke(Pen, Placed, Tint, 2.f);
		};
		using P = FVector2f;
		if (Rule == EChallenge::NoHealing)
		{
			Path({ P(0.f, 0.9f), P(-0.9f, 0.f), P(-0.95f, -0.45f), P(-0.6f, -0.8f), P(-0.2f, -0.7f), P(0.f, -0.35f), P(0.2f, -0.7f), P(0.6f, -0.8f), P(0.95f, -0.45f), P(0.9f, 0.f), P(0.f, 0.9f) });
			return;
		}
		for (const float X : { -0.8f, -0.1f, 0.6f }) { Path({ P(X, -0.6f), P(X + 0.45f, 0.f), P(X, 0.6f) }); }
	}

	void Border(const FPen& Pen, float Y, const FVector2f& Size, const FLinearColor& Tint, float Thick)
	{
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Y), FVector2f(Size.X, Thick), Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Y + Size.Y - Thick), FVector2f(Size.X, Thick), Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Y), FVector2f(Thick, Size.Y), Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Size.X - Thick, Y), FVector2f(Thick, Size.Y), Tint);
	}
}

void SRegelPanel::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	Width = Args._Width;
	RowHeight = Args._RowHeight;
	Star = ValutaDeler::GetBrush(TEXT("starlight_80"));
}

FChallenges SRegelPanel::GetChosen() const
{
	const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	return Progress ? Progress->GetChallenges() : FChallenges();
}

bool SRegelPanel::Move(int32 Step)
{
	const int32 Next = Marked + Step;
	const bool bInside = IsMarked() && Next >= 0 && Next < ChallengeRules::Num;
	Marked = bInside ? Next : INDEX_NONE;
	return bInside;
}

void SRegelPanel::Enter(bool bFromBelow) { Marked = bFromBelow ? ChallengeRules::Num - 1 : 0; }

void SRegelPanel::Toggle()
{
	UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	if (!Progress || !IsMarked()) { return; }
	const EChallenge Rule = static_cast<EChallenge>(Marked);
	Progress->SetChallenge(Rule, !Progress->GetChallenges().Has(Rule));
}

float SRegelPanel::GetTop(int32 Index) const { return RegelTegning::TitleHeight + (RowHeight + RegelTegning::Gap) * Index; }

FVector2D SRegelPanel::ComputeDesiredSize(float) const { return FVector2D(Width, GetTop(ChallengeRules::Num) + RegelTegning::SumHeight); }

int32 SRegelPanel::Find(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	for (int32 Index = 0; Index < ChallengeRules::Num; ++Index)
	{
		const float Y = Place.Y - GetTop(Index);
		if (Place.X >= 0.f && Place.X <= Width && Y >= 0.f && Y <= RowHeight) { return Index; }
	}
	return INDEX_NONE;
}

FReply SRegelPanel::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Bare ekte bevegelse markerer, saa en musepeker som ligger stille ikke tar over for tastene.
	if (!Event.GetCursorDelta().IsNearlyZero()) { Marked = Find(Geometry, Event); }
	return FReply::Unhandled();
}

FReply SRegelPanel::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const int32 Row = Event.GetEffectingButton() == EKeys::LeftMouseButton ? Find(Geometry, Event) : INDEX_NONE;
	if (Row != INDEX_NONE)
	{
		Marked = Row;
		Toggle();
	}
	// SMenyRot tar imot klikket etterpaa, saa menyen beholder tastaturet.
	return FReply::Unhandled();
}

FCursorReply SRegelPanel::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return Find(Geometry, Event) != INDEX_NONE ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}

void SRegelPanel::DrawRow(const FPen& Pen, int32 Index, const FChallenges& Chosen) const
{
	using namespace RegelTegning;
	const EChallenge Rule = static_cast<EChallenge>(Index);
	const bool bOn = Chosen.Has(Rule);
	const bool bMarked = Marked == Index;
	const float Y = GetTop(Index);
	const float Middle = Y + RowHeight * 0.5f;
	const FVector2f Size(Width, RowHeight);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Y), Size, Ink(0.8f * Pen.Fade));
	if (bOn || bMarked) { DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Y), Size, Gold((bMarked ? 0.34f : 0.2f) * Pen.Fade), Gold(0.f), false); }
	const FLinearColor Edge = bOn ? Red() : Gold(bMarked ? 0.9f : 0.35f);
	Border(Pen, Y, Size, Edge.CopyWithNewOpacity(Edge.A * Pen.Fade), bMarked ? 2.5f : 1.5f);
	if (bMarked) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Middle), 9.f, Gold(Pen.Fade)); }

	const FLinearColor Sign = bOn ? Red() : Gold();
	Symbol(Pen, Rule, FVector2f(RowHeight * 0.72f, Middle), RowHeight * 0.42f, Sign.CopyWithNewOpacity(Pen.Fade));
	Put(Pen, GetName(Rule), Heading(23.f, 10), RowHeight * 1.4f, Middle, EAlign::Left, Cream());
	Put(Pen, GameText::BonusPercent(ChallengeRules::Bonus[Index]), Body(21.f, EWeight::SemiBold), Width - 122.f, Middle, EAlign::Right, bOn ? Gold() : Cream(0.5f));

	// Bryteren staar til hoeyre naar regelen er paa, saa den ikke bare skilles paa farge.
	const FVector2f Box(64.f, 28.f);
	const FVector2f Corner(Width - 90.f, Middle - Box.Y * 0.5f);
	const FLinearColor Line = (bOn ? Gold() : Cream(0.45f)).CopyWithNewOpacity((bOn ? 1.f : 0.45f) * Pen.Fade);
	if (bOn) { DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner, Box, Gold(0.35f * Pen.Fade)); }
	Stroke(Pen, { Corner, Corner + FVector2f(Box.X, 0.f), Corner + Box, Corner + FVector2f(0.f, Box.Y), Corner }, Line, 1.5f);
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Corner.X + (bOn ? Box.X - 16.f : 16.f), Middle), 9.f, Line);
}

int32 SRegelPanel::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace RegelTegning;
	const FPen Pen{ Out, Layer, Geometry, Width, static_cast<float>(Geometry.GetLocalSize().Y), Style.GetColorAndOpacityTint().A };
	const FChallenges Chosen = GetChosen();
	Put(Pen, GameText::MakeItHarder, Heading(33.f, 20), 0.f, 26.f, EAlign::Left, Cream());
	for (int32 Index = 0; Index < ChallengeRules::Num; ++Index) { DrawRow(Pen, Index, Chosen); }

	const float Y = GetTop(ChallengeRules::Num) + 32.f;
	const int32 Bonus = Chosen.GetBonus();
	const FVector2f Side(44.f, 44.f);
	FSlateDrawElement::MakeBox(Out, Layer + 2, Geometry.ToPaintGeometry(Side, FSlateLayoutTransform(FVector2f(4.f, Y - 22.f))), Star.Get(), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Pen.Fade * (Bonus > 0 ? 1.f : 0.5f)));
	Put(Pen, GameText::BonusStarlight(Bonus), Body(28.f, EWeight::SemiBold), 62.f, Y, EAlign::Left, Bonus > 0 ? Gold() : Cream(0.6f));
	return Layer + 4;
}
