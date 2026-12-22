#include "Rekordtid.h"

#include "../GameText.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

bool Rekordtid::IsBeaten(float Time, float Best)
{
	return Best > 0.f && FMath::FloorToInt32(Time) > FMath::FloorToInt32(Best);
}

int32 Rekordtid::GetMissing(float Time, float Best)
{
	return FMath::Max(0, FMath::FloorToInt32(Best) - FMath::FloorToInt32(Time));
}

Rekordtid::FLinje Rekordtid::MakeLine(float Time, float Best, const TArray<FRundeBosskamp>& Fights)
{
	const float Whole = FMath::Max(1.f, FMath::Max(Time, Best));
	auto Along = [Whole](float Seconds) { return FMath::Clamp(Seconds / Whole, 0.f, 1.f); };
	FLinje Line;
	Line.Run = Along(Time);
	Line.Best = Along(Best);
	for (const FRundeBosskamp& Fight : Fights) { Line.Bosses.Add({ Fight.Name, Fight.From, Along(Fight.From), Fight.bDefeated }); }
	return Line;
}

void Rekordtid::Draw(const RundeTegning::FPen& Pen, const FVector2f& Place, float Width, float Time, float Best, const TArray<FRundeBosskamp>& Fights)
{
	using namespace MenyStil;
	using namespace RundeTegning;
	if (Best <= 0.f) { return; }
	const bool bBeaten = IsBeaten(Time, Best);
	const int32 Missing = GetMissing(Time, Best);
	const float Right = Place.X + Width;
	const FString OldBest = RundeTekst::Countdown(FMath::FloorToInt32(Best));
	if (bBeaten)
	{
		Put(Pen, GameText::NewBestTime, Heading(27.f, 20), Right, Place.Y - 119.f, EAlign::Right, Gold());
		Put(Pen, GameText::LongerBy(RundeTekst::Countdown(FMath::FloorToInt32(Time) - FMath::FloorToInt32(Best))), Body(16.5f), Right, Place.Y - 79.f, EAlign::Right, Cream());
	}
	else if (Missing > 0)
	{
		Put(Pen, RundeTekst::Countdown(Missing), Body(28.f, EWeight::SemiBold), Right, Place.Y - 119.f, EAlign::Right, Gold());
		Put(Pen, GameText::FromBestTime, Body(16.5f), Right, Place.Y - 79.f, EAlign::Right, Cream());
	}
	else { Put(Pen, GameText::SameAsBest, Body(16.5f), Right, Place.Y - 79.f, EAlign::Right, Gold()); }

	const FLinje Line = MakeLine(Time, Best, Fights);
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place - FVector2f(0.f, 0.75f), FVector2f(Width, 1.5f), Gold(0.5f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place - FVector2f(0.f, 2.f), FVector2f(Width * Line.Run, 4.f), Gold(Pen.Fade));

	auto Mark = [&](float At, bool bFull, const FLinearColor& Tint, float Radius)
	{
		const FVector2f Center(Place.X + Width * At, Place.Y);
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Ink(Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(Pen.Fade), 1.8f);
		if (bFull) { DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius * 0.55f, Tint.CopyWithNewOpacity(Pen.Fade)); }
	};
	// De viktigste foerst. Et navn som ikke faar plass, utelates, men merket staar.
	TArray<FVector2f> Taken;
	auto Label = [&](const FString& Text, float At, const FLinearColor& Tint)
	{
		const FSlateFontInfo Font = Body(14.f, EWeight::Medium);
		float Tall = 0.f;
		const float Wide = Measure(Text, Font, Tall);
		const float From = FMath::Clamp(Place.X + Width * At - 0.5f * Wide, Place.X, Right - Wide);
		constexpr float Gap = 14.f;
		if (Taken.ContainsByPredicate([&](const FVector2f& Span) { return From < Span.Y + Gap && From + Wide > Span.X - Gap; })) { return; }
		Taken.Add(FVector2f(From, From + Wide));
		Put(Pen, Text, Font, From, Place.Y + 28.f, EAlign::Left, Tint);
	};
	Mark(Line.Best, false, Gold(), 10.f);
	// Staar runden og rekorden paa samme sted, er det lyse merket oeverst.
	DrawDiamond(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(Place.X + Width * Line.Run, Place.Y), 7.f, Cream(Pen.Fade));
	Label(bBeaten ? GameText::OldBest(OldBest) : GameText::Best(OldBest), Line.Best, Gold());
	Label(RundeTekst::Countdown(FMath::FloorToInt32(Time)), Line.Run, Cream());
	for (const FLinje::FBoss& Boss : Line.Bosses)
	{
		Mark(Boss.At, Boss.bDefeated, Gold(), 10.f);
		Label(GameText::NameAt(Boss.Name, RundeTekst::Countdown(FMath::FloorToInt32(Boss.Time))), Boss.At, Cream());
	}
}

void FRekordvarsel::Update(float Time, float Best, float DeltaSeconds, bool bBusy)
{
	// Klokken gikk bakover: ny runde. Kommer vi inn midt i en runde der den alt er slaatt, er det ikke noe nytt.
	if (Time < LastTime || LastTime < 0.f)
	{
		bTold = Rekordtid::IsBeaten(Time, Best);
		Left = 0.f;
		Shown = 0.f;
	}
	LastTime = Time;
	if (!bTold && Rekordtid::IsBeaten(Time, Best))
	{
		bTold = true;
		Beaten = Best;
		Left = ShowSeconds;
	}
	const bool bShow = Left > 0.f && !bBusy;
	if (bShow) { Left = FMath::Max(0.f, Left - DeltaSeconds); }
	Shown = FMath::Clamp(Shown + (bShow ? DeltaSeconds : -DeltaSeconds) / 0.3f, 0.f, 1.f);
}
