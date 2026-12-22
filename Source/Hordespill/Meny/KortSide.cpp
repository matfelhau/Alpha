#include "KortSide.h"

#include "../GameText.h"
#include "KortVisning.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

namespace
{
	FLinearColor GetIconTint(const FSamlekort& Card)
	{
		return Card.bElement ? MenyFigurer::GetTint(Card.Element) : Gold();
	}

	void DrawStars(const FPen& Pen, int32 Stars, float Left, float Y, float Radius)
	{
		for (int32 Index = 0; Index < Stars; ++Index) { DrawStar(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left + Radius + 2.1f * Radius * Index, Y), Radius, Rarity(Stars, Pen.Fade)); }
	}

	void DrawHidden(const FPen& Pen, const FVector2f& Center, float Radius)
	{
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Cream(0.25f * Pen.Fade), 1.5f);
		Put(Pen, TEXT("?"), Heading(Radius * 0.65f, 0), Center.X, Center.Y, EAlign::Center, Cream(0.4f));
	}

	void DrawSmall(const FPen& Pen, const FSamlekort& Card, const FVector2f& Place, bool bMarked)
	{
		const FVector2f Size(KortSide::CardWidth, KortSide::CardHeight);
		const float Middle = Place.X + 0.5f * Size.X;
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, Size, Cream((Card.bFound ? 0.05f : 0.02f) * Pen.Fade));
		if (bMarked) { DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, Size, Gold(0.36f * Pen.Fade), Gold(0.03f * Pen.Fade), false); }
		const float Line = bMarked ? 2.f : 1.f;
		const FLinearColor Border = bMarked ? Gold(Pen.Fade) : Card.bFound && Card.Stars > 0 ? Rarity(Card.Stars, 0.8f * Pen.Fade) : Cream((Card.bFound ? 0.4f : 0.18f) * Pen.Fade);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place, FVector2f(Size.X, Line), Border);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place + FVector2f(0.f, Size.Y - Line), FVector2f(Size.X, Line), Border);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place, FVector2f(Line, Size.Y), Border);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place + FVector2f(Size.X - Line, 0.f), FVector2f(Line, Size.Y), Border);

		const FVector2f Icon(Middle, Place.Y + 64.f);
		if (Card.bFound) { DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Icon, 42.f, Card.Icon, GetIconTint(Card).CopyWithNewOpacity(Pen.Fade)); }
		else { DrawHidden(Pen, Icon, 40.f); }
		Put(Pen, Card.Name, Heading(19.f, 10), Middle, Place.Y + 132.f, EAlign::Center, !Card.bFound ? Cream(0.45f) : bMarked ? Gold() : Cream());
		if (!Card.bFound) { return; }
		DrawStars(Pen, Card.Stars, Middle - 8.f * (1.f + 1.05f * (Card.Stars - 1)), Place.Y + 162.f, 8.f);
		float Tall = 0.f;
		const FString Count = RundeTekst::Grouped(Card.Picked);
		const FSlateFontInfo Bold = Body(16.f, EWeight::SemiBold);
		const FSlateFontInfo Thin = Body(12.5f);
		const float CountWide = RundeTegning::Measure(Count, Bold, Tall);
		const float Start = Middle - 0.5f * (CountWide + 6.f + RundeTegning::Measure(GameText::Stat::Picked, Thin, Tall));
		Put(Pen, Count, Bold, Start, Place.Y + 199.f, EAlign::Left, Cream());
		Put(Pen, GameText::Stat::Picked, Thin, Start + CountWide + 6.f, Place.Y + 201.f, EAlign::Left, Cream(0.75f));
	}

	void DrawDetails(const FPen& Pen, const FSamlekort& Card)
	{
		constexpr float From = 1190.f;
		constexpr float Wide = 630.f;
		constexpr float To = From + Wide;
		const FVector2f Icon(From + 75.f, 165.f);
		constexpr float Beside = From + 180.f;
		if (!Card.bFound)
		{
			DrawHidden(Pen, Icon, 75.f);
			Put(Pen, Card.Name, Heading(44.f, 10), Beside, 137.f, EAlign::Left, Cream(0.6f));
			Put(Pen, GameText::Stat::CardHidden, Body(17.f), Beside, 195.f, EAlign::Left, Cream(0.85f));
			Put(Pen, Card.Text, Body(17.f), Beside, 224.f, EAlign::Left, Cream(0.7f));
			return;
		}
		const FLinearColor Tint = GetIconTint(Card);
		DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Icon, 75.f, Card.Icon, Tint.CopyWithNewOpacity(Pen.Fade));
		Put(Pen, Card.Name, Heading(44.f, 10), Beside, 137.f, EAlign::Left, Cream());
		DrawStars(Pen, Card.Stars, Beside, 190.f, 11.f);
		Put(Pen, Card.Text, Body(15.5f), Beside, 224.f, EAlign::Left, Cream(0.8f));

		const float CountWide = Put(Pen, RundeTekst::Grouped(Card.Picked), Heading(64.f, 0), From, 326.f, EAlign::Left, Gold());
		const float Count = From + FMath::Max(CountWide, 90.f) + 40.f;
		Put(Pen, Card.Picked == 1 ? GameText::Stat::TimePicked : GameText::Stat::TimesPicked, Body(18.f, EWeight::SemiBold), Count, Card.Rate >= 0 ? 312.f : 328.f, EAlign::Left, Cream());
		if (Card.Rate >= 0) { Put(Pen, GameText::Stat::TakenOften(Card.Rate), Body(15.f), Count, 345.f, EAlign::Left, Cream(0.8f)); }

		float Y = 422.f;
		if (Card.Effect.Num() > 0)
		{
			Put(Pen, GameText::Stat::EffectPerLevel, Heading(19.f, 30), From, Y, EAlign::Left, Gold());
			constexpr float Floor = 528.f;
			constexpr float Between = 16.f;
			const float Bar = (Wide - Between * (Card.Effect.Num() - 1)) / Card.Effect.Num();
			for (int32 Index = 0; Index < Card.Effect.Num(); ++Index)
			{
				const float X = From + (Bar + Between) * Index;
				const float Height = 62.f * Card.Effect[Index] / FMath::Max(1, Card.Effect.Last());
				DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Floor - Height), FVector2f(Bar, Height), Tint.CopyWithNewOpacity(0.9f * Pen.Fade), Tint.CopyWithNewOpacity(0.25f * Pen.Fade), false);
				Put(Pen, GameText::Stat::Plus(Card.Effect[Index]), Body(15.f, EWeight::SemiBold), X + 0.5f * Bar, Floor + 22.f, EAlign::Center, Cream());
			}
			Y = 606.f;
		}
		for (const TPair<FString, FString>& Fact : Card.Facts)
		{
			Put(Pen, Fact.Key, Body(15.5f), From, Y, EAlign::Left, Cream(0.85f));
			Put(Pen, Fact.Value, Body(16.f, EWeight::SemiBold), To, Y, EAlign::Right, Cream());
			DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Y + 23.f), FVector2f(Wide, 1.5f), Gold(0.4f * Pen.Fade), Gold(0.12f * Pen.Fade), true);
			Y += 46.f;
		}
	}
}

int32 KortSide::GetFirstRow(int32 Marked, int32 Count)
{
	const int32 Rows = FMath::DivideAndRoundUp(Count, Columns);
	return FMath::Clamp(Marked / Columns - NumRows + 1, 0, FMath::Max(0, Rows - NumRows));
}

int32 KortSide::Step(int32 Marked, int32 Count, int32 Across, int32 Down)
{
	if (Count <= 0) { return 0; }
	int32 Next = FMath::Clamp(Marked, 0, Count - 1);
	if (Across != 0) { Next = (Next + FMath::Sign(Across) + Count) % Count; }
	if (Down == 0) { return Next; }
	const int32 Column = Next % Columns;
	// Den siste raden er ofte kortere, saa kolonnene kan ha ulik hoeyde.
	const int32 Rows = (Count - 1 - Column) / Columns + 1;
	return Column + Columns * ((Next / Columns + FMath::Sign(Down) + Rows) % Rows);
}

void KortSide::Draw(const FPen& Pen, const FKortsamling& View, int32 Marked)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.88f * Pen.Fade));
	constexpr float Right = Left + Columns * CardWidth + (Columns - 1) * Gap;
	Put(Pen, GameText::Cards, Heading(48.f, 40), Left, 102.f, EAlign::Left, Cream());
	Put(Pen, GameText::Stat::Found(View.Found, View.Cards.Num()), Body(17.f), Right, 104.f, EAlign::Right, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 7.f, 156.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 22.f, 155.f), FVector2f(Right - Left - 22.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);

	const int32 First = GetFirstRow(Marked, View.Cards.Num()) * Columns;
	for (int32 Index = First; Index < FMath::Min(First + NumRows * Columns, View.Cards.Num()); ++Index)
	{
		const int32 Shown = Index - First;
		DrawSmall(Pen, View.Cards[Index], FVector2f(Left + (CardWidth + Gap) * (Shown % Columns), Top + (CardHeight + Gap) * (Shown / Columns)), Index == Marked);
	}
	if (View.Cards.IsValidIndex(Marked)) { DrawDetails(Pen, View.Cards[Marked]); }
}
