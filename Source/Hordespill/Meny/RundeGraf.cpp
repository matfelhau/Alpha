#include "RundeGraf.h"

#include "../GameText.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeResultat.h"
#include "RundeTegning.h"

using namespace MenyStil;

float RundeGraf::GetScaleTop(float Highest)
{
	float Power = 10.f;
	while (true)
	{
		for (const float Step : { 1.f, 2.f, 5.f })
		{
			if (Step * Power >= Highest) { return Step * Power; }
		}
		Power *= 10.f;
	}
}

float RundeGraf::GetTimeStep(float Seconds)
{
	for (const float Step : { 10.f, 30.f, 60.f, 120.f, 300.f }) { if (Seconds / Step <= 8.f) { return Step; } }
	return 600.f * FMath::Max(1, FMath::CeilToInt32(Seconds / 4800.f));
}

TArray<float> RundeGraf::GetPlaces(TConstArrayView<float> Wanted, float Width, float Gap)
{
	TArray<float> Places(Wanted.GetData(), Wanted.Num());
	if (Places.Num() < 2) { return Places; }
	const float Room = FMath::Min(Gap, Width / (Places.Num() - 1));
	for (int32 Index = 1; Index < Places.Num(); ++Index) { Places[Index] = FMath::Max(Places[Index], Places[Index - 1] + Room); }
	// Det som havnet utenfor, skyves tilbake.
	float Limit = Width;
	for (int32 Index = Places.Num() - 1; Index >= 0 && Places[Index] > Limit; --Index)
	{
		Places[Index] = Limit;
		Limit -= Room;
	}
	return Places;
}

void RundeGraf::Draw(const RundeTegning::FPen& Pen, const FRundeResultat& Result)
{
	using namespace RundeTegning;
	const FRundeLogg& Log = Result.Log;
	constexpr float Left = 120.f;
	const float Right = Pen.W - 120.f;
	constexpr float Top = 340.f;
	constexpr float Bottom = 596.f;
	const float Length = FMath::Max(Log.GetTime(), 1.f);
	auto AtTime = [&](float Time) { return FMath::Lerp(Left, Right, FMath::Clamp(Time / Length, 0.f, 1.f)); };
	const FLinearColor Tint = MenyFigurer::GetTint(Result.Element);

	Put(Pen, GameText::KillsPerMinute, Heading(21.f, 30), 100.f, 246.f, EAlign::Left, Gold());
	const TArray<FRundeStolpe> Bars = Log.GetKills(24);
	float Highest = 0.f;
	for (const FRundeStolpe& Bar : Bars) { Highest = FMath::Max(Highest, Bar.GetPerMinute()); }
	const float Scale = GetScaleTop(Highest);
	auto AtRate = [&](float Rate) { return FMath::Lerp(Bottom, Top, Rate / Scale); };
	for (const float Part : { 0.5f, 1.f })
	{
		const float Y = AtRate(Scale * Part);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left, Y), FVector2f(Right - Left, 1.f), Cream(0.14f * Pen.Fade));
		Put(Pen, RundeTekst::Grouped(FMath::RoundToInt32(Scale * Part)), Body(13.5f), Left - 14.f, Y, EAlign::Right, Cream(0.65f));
	}
	for (const FRundeStolpe& Bar : Bars)
	{
		const float From = AtTime(Bar.From) + 2.f;
		const float Wide = FMath::Max(1.f, AtTime(Bar.To) - 2.f - From);
		const float Y = AtRate(Bar.GetPerMinute());
		if (Bottom - Y < 1.f) { continue; }
		DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(From, Y), FVector2f(Wide, Bottom - Y), Tint.CopyWithNewOpacity(0.6f * Pen.Fade), Tint.CopyWithNewOpacity(0.12f * Pen.Fade), false);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Y), FVector2f(Wide, 3.f), Tint.CopyWithNewOpacity(Pen.Fade));
	}
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Bottom), FVector2f(Right - Left, 1.5f), Gold(0.6f * Pen.Fade));

	// Bossene som et felt over grafen. Navnet utelates naar det ikke er plass etter det forrige.
	float NameEnd = 360.f;
	for (const FRundeBosskamp& Boss : Log.GetBosses())
	{
		constexpr float Roof = 232.f;
		const float From = AtTime(Boss.From);
		const float To = FMath::Max(AtTime(Boss.To), From + 3.f);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(From, Roof), FVector2f(To - From, Bottom - Roof), Gold(0.13f * Pen.Fade));
		for (const float Edge : { From, To }) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Edge, Roof), FVector2f(1.5f, Bottom - Roof), Gold(0.7f * Pen.Fade)); }
		const FString Note = Boss.bDefeated ? GameText::DefeatedIn(RundeTekst::Countdown(FMath::RoundToInt32(Boss.To - Boss.From))) : FString(GameText::StillStanding);
		const FSlateFontInfo NameFont = Heading(20.f, 20);
		const FSlateFontInfo NoteFont = Body(15.f, EWeight::Medium);
		float Tall = 0.f;
		const float Wide = FMath::Max(Measure(Boss.Name, NameFont, Tall), Measure(Note, NoteFont, Tall));
		const bool bBefore = To + 14.f + Wide > Right;
		const float Start = bBefore ? From - 14.f - Wide : To + 14.f;
		if (Start < NameEnd) { continue; }
		Put(Pen, Boss.Name, NameFont, bBefore ? From - 14.f : Start, 250.f, bBefore ? EAlign::Right : EAlign::Left, Cream());
		Put(Pen, Note, NoteFont, bBefore ? From - 14.f : Start, 280.f, bBefore ? EAlign::Right : EAlign::Left, Gold());
		NameEnd = bBefore ? To : Start + Wide + 14.f;
	}

	const float Step = GetTimeStep(Length);
	for (float Mark = 0.f; AtTime(Mark) < Right - 80.f && Mark < Length; Mark += Step) { Put(Pen, RundeTekst::Countdown(FMath::RoundToInt32(Mark)), Body(15.f), AtTime(Mark), Bottom + 22.f, EAlign::Center, Cream(0.75f)); }
	Put(Pen, RundeTekst::Countdown(FMath::FloorToInt32(Log.GetTime())), Body(15.f, EWeight::SemiBold), Right, Bottom + 22.f, EAlign::Center, Cream());

	if (Log.GetPicks().Num() > 0)
	{
		constexpr float Line = 732.f;
		constexpr float Edge = 34.f;
		Put(Pen, GameText::PowerupsPicked, Heading(21.f, 30), 100.f, 670.f, EAlign::Left, Gold());
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left, Line), FVector2f(Right - Left, 1.5f), Gold(0.35f * Pen.Fade));
		TArray<float> Wanted;
		for (const FRundeKortvalg& Pick : Log.GetPicks()) { Wanted.Add(FMath::Clamp(AtTime(Pick.Time) - Left - Edge, 0.f, Right - Left - 2.f * Edge)); }
		const float Room = Right - Left - 2.f * Edge;
		const TArray<float> Places = GetPlaces(Wanted, Room, 60.f);
		const float Tight = Places.Num() > 1 ? FMath::Min(60.f, Room / (Places.Num() - 1)) : 60.f;
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			const FRundeKortvalg& Pick = Log.GetPicks()[Index];
			const FVector2f Center(Left + Edge + Places[Index], Line);
			const float Radius = FMath::Max(12.f, Tight * (Pick.Stars == 5 ? 0.57f : 0.47f));
			const FLinearColor Color = Pick.bElement ? Tint : Gold();
			// Moerkt bak, saa linja ikke gaar gjennom tegnet.
			DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Ink(Pen.Fade));
			DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Pick.Icon, Color.CopyWithNewOpacity(Pen.Fade));
			if (Pick.Stars == 5)
			{
				DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Gold(0.22f * Pen.Fade));
				DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius, Gold(Pen.Fade), 3.f);
			}
		}
	}

	struct FNumber
	{
		FString Value;
		const TCHAR* Label;
	};
	const float Distance = Log.GetDistance();
	const FNumber Numbers[] = {
		{ RundeTekst::Grouped(Result.Kills), GameText::Kills },
		{ FString::FromInt(Result.Level), GameText::Level },
		{ FString::FromInt(Log.GetHits()), GameText::HitsTaken },
		{ Distance < 1000.f ? FString::Printf(TEXT("%.0f m"), Distance) : FString::Printf(TEXT("%.1f km"), Distance / 1000.f), GameText::Distance } };
	constexpr float Row = 822.f;
	float X = 100.f;
	for (const FNumber& Number : Numbers)
	{
		X += Put(Pen, Number.Value, Heading(34.f, 0), X, Row, EAlign::Left, Cream()) + 14.f;
		X += Put(Pen, Number.Label, Body(16.5f), X, Row + 5.f, EAlign::Left, Cream(0.78f)) + 64.f;
	}
	const int32 Change = FMath::FloorToInt32(Log.GetTime()) - FMath::FloorToInt32(Log.GetPreviousTime());
	if (Log.GetPreviousTime() > 0.f && Change != 0)
	{
		Put(Pen, GameText::ThanLastRun(RundeTekst::Countdown(FMath::Abs(Change)), Change > 0), Body(18.f, EWeight::Medium), Right + 20.f, Row + 4.f, EAlign::Right, Change > 0 ? Gold() : Cream(0.78f));
	}
}
