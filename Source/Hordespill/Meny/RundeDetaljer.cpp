#include "RundeDetaljer.h"

#include "../GameText.h"
#include "../Records/RecordBook.h"
#include "Framework/Application/SlateApplication.h"
#include "MenyStil.h"
#include "RekordVisning.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "RundeHistorie.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "StatVisning.h"
#include "Styling/CoreStyle.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

namespace
{
	const FLinearColor DangerRed(FColor(0xF0, 0x70, 0x5F));
	const FLinearColor BetterGreen(FColor(0x8F, 0xE0, 0x8B));

	FString Clock(float Seconds) { return RundeTekst::Countdown(FMath::FloorToInt32(Seconds)); }

	/** En lang tekst faar mindre skrift, saa den aldri gaar utenfor Width. */
	FSlateFontInfo Fit(const FString& Line, float Size, float Width, int32 Spacing = 0)
	{
		float Tall = 0.f;
		const float Wide = RundeTegning::Measure(Line, Heading(Size, Spacing), Tall);
		return Heading(Wide > Width ? Size * Width / Wide : Size, Spacing);
	}

	/** Myk flekk som er sterkest i midten. */
	void DrawGlow(const FPen& Pen, int32 Layer, const FVector2f& Center, float Radius, const FLinearColor& Tint)
	{
		const FSlateResourceHandle White = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("GenericWhiteBox"));
		const FSlateShaderResourceProxy* Proxy = White.GetResourceProxy();
		if (!Proxy) { return; }
		// Bildet kan ligge sammen med andre i en stoerre tekstur.
		const FVector2f Spot = FVector2f(Proxy->StartUV) + FVector2f(Proxy->SizeUV) * 0.5f;
		const FSlateRenderTransform& Place = Pen.Geometry.GetAccumulatedRenderTransform();
		constexpr int32 Corners = 24;
		constexpr int32 Rings = 4;
		TArray<FSlateVertex> Points;
		TArray<SlateIndex> Triangles;
		Points.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Place, Center, Spot, Tint.ToFColorSRGB()));
		for (int32 Ring = 1; Ring <= Rings; ++Ring)
		{
			const float Out = static_cast<float>(Ring) / Rings;
			const FColor Color = Tint.CopyWithNewOpacity(Tint.A * (1.f - FMath::SmoothStep(0.f, 1.f, Out))).ToFColorSRGB();
			for (int32 Corner = 0; Corner < Corners; ++Corner)
			{
				const float Angle = UE_TWO_PI * Corner / Corners;
				Points.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Place, Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius * Out, Spot, Color));
				const int32 Next = (Corner + 1) % Corners;
				const int32 Outer = 1 + (Ring - 1) * Corners;
				if (Ring == 1)
				{
					for (const int32 Index : { 0, Outer + Corner, Outer + Next }) { Triangles.Add(static_cast<SlateIndex>(Index)); }
					continue;
				}
				const int32 Inner = Outer - Corners;
				for (const int32 Index : { Inner + Corner, Outer + Corner, Outer + Next, Inner + Corner, Outer + Next, Inner + Next }) { Triangles.Add(static_cast<SlateIndex>(Index)); }
			}
		}
		FSlateDrawElement::MakeCustomVerts(Pen.Out, Layer, White, Points, Triangles, nullptr, 0, 0);
	}

	void DrawFrame(const FPen& Pen, int32 Layer, const FVector2f& Corner, const FVector2f& Size, float Line, const FLinearColor& Tint)
	{
		DrawBox(Pen.Out, Layer, Pen.Geometry, Corner, FVector2f(Size.X, Line), Tint);
		DrawBox(Pen.Out, Layer, Pen.Geometry, Corner + FVector2f(0.f, Size.Y - Line), FVector2f(Size.X, Line), Tint);
		DrawBox(Pen.Out, Layer, Pen.Geometry, Corner, FVector2f(Line, Size.Y), Tint);
		DrawBox(Pen.Out, Layer, Pen.Geometry, Corner + FVector2f(Size.X - Line, 0.f), FVector2f(Line, Size.Y), Tint);
	}

	/** Tegn i en ruter, som paa kartet og i Highlights. */
	void DrawSign(const FPen& Pen, int32 Layer, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint)
	{
		DrawDiamond(Pen.Out, Layer, Pen.Geometry, Center, Radius, Ink(0.92f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Layer + 1, Pen.Geometry, Center, Radius, Tint, 2.f);
		const FPen Above{ Pen.Out, Layer, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
		RundeTegning::DrawIcon(Above, Icon, Center, Radius * 0.4f, Tint, FMath::Max(1.8f, Radius * 0.055f));
	}

	void DrawRank(const FPen& Pen, const FRundeDetaljer& View)
	{
		const FVector2f Center(420.f, 620.f);
		constexpr float Radius = 262.f;
		if (View.Ranks.Total >= ERunRank::A) { DrawRays(Pen.Out, Pen.Layer, Pen.Geometry, Center, 460.f, 0.11f, Gold(0.1f * Pen.Fade)); }
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Ink(Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Gold(0.12f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Gold(Pen.Fade), 4.f);
		Put(Pen, RunRank::GetLetter(View.Ranks.Total), Heading(230.f, 0), Center.X, Center.Y, EAlign::Center, Gold());

		struct FRow
		{
			const TCHAR* Name;
			ERunRank Rank;
			FString Value;
			FString Next;
		};
		auto Next = [](ERunRank Rank, TFunctionRef<FString(int32)> Limit)
		{
			return Rank == ERunRank::S ? FString() : GameText::Run::Needed(Limit(static_cast<int32>(Rank)), RunRank::GetLetter(static_cast<ERunRank>(static_cast<int32>(Rank) + 1)));
		};
		const float Hits = RunRank::GetHitsPerMinute(View.Run);
		const FRow Rows[] = {
			{ GameText::Time, View.Ranks.Time, Clock(View.Run.Seconds), Next(View.Ranks.Time, [](int32 Rank) { return Clock(RunRank::Seconds[Rank]); }) },
			{ GameText::Kills, View.Ranks.Kills, RundeTekst::Grouped(View.Run.Kills), Next(View.Ranks.Kills, [](int32 Rank) { return RundeTekst::Grouped(FMath::RoundToInt32(RunRank::Kills[Rank])); }) },
			{ GameText::HitsTaken, View.Ranks.Hits, GameText::Run::PerMinute(Hits), Next(View.Ranks.Hits, [](int32 Rank) { return FString::Printf(TEXT("%.1f"), RunRank::HitsPerMinute[Rank]); }) } };
		constexpr float From = 780.f;
		constexpr float To = 1150.f;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Rows); ++Index)
		{
			const FRow& Row = Rows[Index];
			const float Y = 470.f + 142.f * Index;
			Put(Pen, Row.Name, Heading(28.f, 20), From, Y - 14.f, EAlign::Left, Cream());
			const float Wide = Put(Pen, Row.Value, Body(16.f, EWeight::Medium), From + 1.f, Y + 26.f, EAlign::Left, Cream(0.9f));
			if (!Row.Next.IsEmpty()) { Put(Pen, Row.Next, Body(16.f), From + Wide + 24.f, Y + 26.f, EAlign::Left, Cream(0.6f)); }
			Put(Pen, RunRank::GetLetter(Row.Rank), Heading(50.f, 0), To, Y, EAlign::Right, Gold());
			DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(From, Y + 60.f), FVector2f(To - From, 1.5f), Gold(0.7f * Pen.Fade), Gold(0.15f * Pen.Fade), true);
		}
	}

	void DrawHighlights(const FPen& Pen, const FRundeDetaljer& View)
	{
		if (View.Highlights.Num() == 0) { Put(Pen, GameText::Run::NoHighlights, Body(21.f), RundeDetaljer::Left, 340.f, EAlign::Left, Cream(0.85f)); }
		const FVector2f Size(1050.f, 190.f);
		for (int32 Index = 0; Index < View.Highlights.Num(); ++Index)
		{
			const FDetaljpunkt& Entry = View.Highlights[Index];
			const FVector2f Corner(RundeDetaljer::Left, 290.f + 214.f * Index);
			const float Middle = Corner.Y + Size.Y * 0.5f;
			const FLinearColor Tint = Entry.bDanger ? DangerRed : Gold();
			DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Corner, Size, Ink(0.8f * Pen.Fade));
			if (Index == 0) { DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner, FVector2f(Size.X, Size.Y * 0.7f), Gold(0.24f * Pen.Fade), Gold(0.f), false); }
			DrawFrame(Pen, Pen.Layer + 2, Corner, Size, Index == 0 ? 2.5f : 1.5f, Gold((Index == 0 ? 1.f : 0.4f) * Pen.Fade));
			DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Corner.X + 120.f, Middle), 72.f, Entry.Icon, Tint.CopyWithNewOpacity(Pen.Fade));
			Put(Pen, Entry.Name, Body(20.f), Corner.X + 238.f, Middle - 42.f, EAlign::Left, Cream(0.85f));
			Put(Pen, Entry.Value, Heading(56.f, 10), Corner.X + 236.f, Middle + 20.f, EAlign::Left, Tint);
			Put(Pen, Entry.Time, Body(25.f, EWeight::Medium), Corner.X + Size.X - 40.f, Middle, EAlign::Right, Cream());
		}
	}

	void DrawCompare(const FPen& Pen, const FRundeDetaljer& View, bool bPrevious)
	{
		const TArray<FDetaljrad>& Rows = bPrevious ? View.Previous : View.Best;
		if (View.Best.Num() == 0 || Rows.Num() == 0)
		{
			Put(Pen, GameText::Run::NoOther, Body(21.f), RundeDetaljer::Left, 340.f, EAlign::Left, Cream(0.85f));
			if (View.Best.Num() == 0) { return; }
		}
		constexpr float Width = 1050.f;
		constexpr float Height = 100.f;
		constexpr float Top = 340.f;
		constexpr float AtMine = RundeDetaljer::Left + 610.f;
		constexpr float AtOther = RundeDetaljer::Left + Width - 24.f;
		Put(Pen, GameText::Run::ThisRun, Body(20.f, EWeight::Medium), AtMine, Top - 36.f, EAlign::Right, Cream());
		Put(Pen, bPrevious ? GameText::Run::Previous : GameText::Run::Best, Body(20.f, EWeight::Medium), AtOther, Top - 36.f, EAlign::Right, Gold());
		for (int32 Index = 0; Index < Rows.Num(); ++Index)
		{
			const FDetaljrad& Row = Rows[Index];
			const float Middle = Top + Height * (Index + 0.5f);
			if (Index % 2 == 0) { DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(RundeDetaljer::Left, Top + Height * Index), FVector2f(Width, Height), Gold(0.13f * Pen.Fade)); }
			Put(Pen, Row.Name, Heading(27.f, 20), RundeDetaljer::Left + 30.f, Middle, EAlign::Left, Cream());
			Put(Pen, Row.Mine, Body(33.f, EWeight::SemiBold), AtMine, Middle, EAlign::Right, Row.bBetter ? BetterGreen : Cream());
			Put(Pen, Row.Other, Body(33.f, EWeight::SemiBold), AtOther, Middle, EAlign::Right, Gold());
		}
	}

	void DrawPath(const FPen& Pen, const FRundeDetaljer& View)
	{
		const FPastRun& Run = View.Run;
		if (!Run.HasPath())
		{
			Put(Pen, GameText::Run::NoPath, Body(21.f), RundeDetaljer::Left, 340.f, EAlign::Left, Cream(0.85f));
			return;
		}
		const FVector2f Corner(RundeDetaljer::Left, 270.f);
		const FVector2f Size(1220.f, 690.f);
		const FRundeKart Map = FRundeKart::Fit(Run.Path, Corner, Size, 80.f);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Corner, Size, FLinearColor(FColor(0x25, 0x38, 0x2C)).CopyWithNewOpacity(0.95f * Pen.Fade));
		// Ti meter mellom strekene, eller mer paa et stort kart.
		float Grid = 1000.f * Map.Scale;
		while (Grid < 60.f) { Grid *= 2.f; }
		for (float X = FMath::Fmod(Size.X * 0.5f, Grid); X < Size.X; X += Grid) { DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner + FVector2f(X, 0.f), FVector2f(1.f, Size.Y), Cream(0.05f * Pen.Fade)); }
		for (float Y = FMath::Fmod(Size.Y * 0.5f, Grid); Y < Size.Y; Y += Grid) { DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner + FVector2f(0.f, Y), FVector2f(Size.X, 1.f), Cream(0.05f * Pen.Fade)); }

		int32 Most = 1;
		for (const int32 Count : Run.PathKills) { Most = FMath::Max(Most, Count); }
		const FLinearColor Heat(FColor(0xFF, 0x7A, 0x3C));
		for (int32 Index = 0; Index < Run.Path.Num(); ++Index)
		{
			const float Share = static_cast<float>(Run.PathKills[Index]) / Most;
			if (Share > 0.1f) { DrawGlow(Pen, Pen.Layer + 1, Map.Place(Run.Path[Index]), 74.f, Heat.CopyWithNewOpacity(0.3f * Share * Pen.Fade)); }
		}
		for (const FVector2f& Dot : Map.GetDots(Run.Path, 13.f)) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Dot - FVector2f(2.f, 2.f), FVector2f(4.f, 4.f), Cream(0.9f * Pen.Fade)); }
		DrawFrame(Pen, Pen.Layer + 2, Corner, Size, 2.f, Gold(Pen.Fade));

		const FLinearColor Mark = Gold(Pen.Fade);
		const FLinearColor End = (Run.bDied ? DangerRed : Gold()).CopyWithNewOpacity(Pen.Fade);
		const FName EndIcon = Run.bDied ? TEXT("Skull") : TEXT("Flag");
		constexpr float Legend = 1400.f;
		float Y = 330.f;
		auto Explain = [&](FName Icon, const FString& Line, const FLinearColor& Tint)
		{
			DrawSign(Pen, Pen.Layer + 2, Icon, FVector2f(Legend, Y), 44.f, Tint);
			Put(Pen, Line, Body(22.f, EWeight::Medium), Legend + 70.f, Y, EAlign::Left, Cream());
			Y += 108.f;
		};
		DrawSign(Pen, Pen.Layer + 2, TEXT("Flag"), Map.Place(Run.Path[0]), 34.f, Mark);
		Explain(TEXT("Flag"), GameText::Run::Start, Mark);
		for (int32 Index = 0; Index < Run.ChestTimes.Num(); ++Index)
		{
			DrawSign(Pen, Pen.Layer + 2, TEXT("Chest"), Map.Place(Run.GetPlace(Run.ChestTimes[Index])), 34.f, Mark);
			// Flere enn tre faar ikke plass ved siden av.
			if (Index < 3) { Explain(TEXT("Chest"), GameText::Run::ChestAt(Clock(Run.ChestTimes[Index])), Mark); }
		}
		DrawSign(Pen, Pen.Layer + 2, EndIcon, Map.Place(Run.Path.Last()), 42.f, End);
		Explain(EndIcon, GameText::Run::EndAt(Clock(Run.Seconds)), End);
		DrawGlow(Pen, Pen.Layer + 1, FVector2f(Legend, Y), 44.f, Heat.CopyWithNewOpacity(0.9f * Pen.Fade));
		Put(Pen, GameText::Run::MostKills, Body(22.f, EWeight::Medium), Legend + 70.f, Y, EAlign::Left, Cream());
	}
}

TArray<FDetaljrad> FRundeDetaljer::Compare(const FPastRun& Mine, const FPastRun& Other)
{
	return {
		{ GameText::Time, Clock(Mine.Seconds), Clock(Other.Seconds), FMath::FloorToInt32(Mine.Seconds) > FMath::FloorToInt32(Other.Seconds) },
		{ GameText::Kills, RundeTekst::Grouped(Mine.Kills), RundeTekst::Grouped(Other.Kills), Mine.Kills > Other.Kills },
		{ GameText::Level, FString::FromInt(Mine.Level), FString::FromInt(Other.Level), Mine.Level > Other.Level },
		{ GameText::Damage, Statistikktekst::Number(Mine.Damage), Statistikktekst::Number(Other.Damage), Mine.Damage > Other.Damage },
		{ GameText::Bosses, FString::FromInt(Mine.Bosses.Num()), FString::FromInt(Other.Bosses.Num()), Mine.Bosses.Num() > Other.Bosses.Num() },
		{ GameText::HitsTaken, FString::FromInt(Mine.Hits), FString::FromInt(Other.Hits), Mine.Hits < Other.Hits } };
}

FRundeDetaljer FRundeDetaljer::Read(const FStatBook& Book, int32 Index, const FDateTime& Now)
{
	FRundeDetaljer View;
	if (!Book.Past.IsValidIndex(Index)) { return View; }
	View.bFound = true;
	View.Run = Book.Past[Index];
	View.Ranks = RunRank::Get(View.Run);
	View.Name = RunRank::GetName(View.Run);
	View.Text = RunRank::GetText(View.Run);
	const FString Played = Rekordtekst::GetCharacter(View.Run.Character);
	const FString Day = RundeHistorie::GetDay(View.Run.When, Now);
	View.Card = RundeDetaljer::ReadCard(View.Run);
	View.Team = RundeDetaljer::ReadTeam(View.Run);
	View.Who = Played.IsEmpty() ? Day : FString::Printf(TEXT("%s   \u2022   %s"), *Played, *Day);

	const FPastRun& Mine = View.Run;
	if (Mine.BiggestHit.Value >= 1.0) { View.Highlights.Add({ TEXT("Power"), GameText::Run::BiggestHit, RundeTekst::Grouped(FMath::RoundToInt32(Mine.BiggestHit.Value)), Clock(Mine.BiggestHit.Time) }); }
	if (Mine.Streak.Value >= 2.0) { View.Highlights.Add({ TEXT("Swift"), GameText::Run::LongestStreak, GameText::Run::KillsIn(RundeTekst::Grouped(FMath::RoundToInt32(Mine.Streak.Value))), Clock(Mine.Streak.Time) }); }
	if (Mine.Closest.Value > 0.0) { View.Highlights.Add({ TEXT("Vitality"), GameText::Run::ClosestCall, GameText::HealthLeft(FMath::Max(1, FMath::CeilToInt32(Mine.Closest.Value))), Clock(Mine.Closest.Time), true }); }

	int32 Longest = INDEX_NONE;
	for (int32 Other = 0; Other < Book.Past.Num(); ++Other)
	{
		if (Other != Index && (Longest == INDEX_NONE || Book.Past[Other].Seconds > Book.Past[Longest].Seconds)) { Longest = Other; }
	}
	if (Longest != INDEX_NONE) { View.Best = Compare(Mine, Book.Past[Longest]); }
	if (Index > 0) { View.Previous = Compare(Mine, Book.Past[Index - 1]); }
	return View;
}

FRundeKart FRundeKart::Fit(const TArray<FVector2f>& Path, const FVector2f& Corner, const FVector2f& Size, float Margin)
{
	FRundeKart Map;
	Map.Middle = Corner + Size * 0.5f;
	if (Path.Num() == 0) { return Map; }
	FVector2f Low = Path[0];
	FVector2f High = Path[0];
	for (const FVector2f& Point : Path)
	{
		Low = FVector2f::Min(Low, Point);
		High = FVector2f::Max(High, Point);
	}
	Map.World = (Low + High) * 0.5f;
	const FVector2f Room = Size - FVector2f(2.f * Margin, 2.f * Margin);
	// Y i verdenen gaar bortover paa skjermen, og X gaar oppover.
	Map.Scale = FMath::Min(Room.X / FMath::Max(MinWide, High.Y - Low.Y), Room.Y / FMath::Max(MinWide, High.X - Low.X));
	return Map;
}

TArray<FVector2f> FRundeKart::GetDots(const TArray<FVector2f>& Path, float Gap) const
{
	TArray<FVector2f> Dots;
	float Length = 0.f;
	for (int32 Index = 1; Index < Path.Num(); ++Index) { Length += FVector2f::Distance(Place(Path[Index - 1]), Place(Path[Index])); }
	const float Step = FMath::Max3(Gap, 1.f, Length / MaxDots);
	float Left = Step;
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		const FVector2f From = Place(Path[Index - 1]);
		const FVector2f To = Place(Path[Index]);
		const float Part = FVector2f::Distance(From, To);
		float At = Left;
		for (; At <= Part && Dots.Num() < MaxDots; At += Step) { Dots.Add(FMath::Lerp(From, To, At / Part)); }
		Left = At - Part;
	}
	return Dots;
}

void RundeDetaljer::Draw(const FPen& Pen, const FRundeDetaljer& View, const FDetaljvalg& Choice)
{
	constexpr float Solid = 1080.f;
	if (Choice.Tab == EDetaljfane::Path || Choice.Tab == EDetaljfane::Team) { DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.93f * Pen.Fade)); }
	else
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Solid, Pen.H), Ink(0.88f * Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Solid, 0.f), FVector2f(360.f, Pen.H), Ink(0.88f * Pen.Fade), Ink(0.f), true);
	}
	const FString Title = View.bFound ? View.Name : FString(GameText::Run::Details);
	Put(Pen, Title, Fit(Title, 48.f, 440.f, 40), Left, 102.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 7.f, 156.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 22.f, 155.f), FVector2f(1028.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	if (!View.bFound)
	{
		Put(Pen, GameText::Run::NoHistory, Body(21.f), Left, 260.f, EAlign::Left, Cream(0.85f));
		return;
	}
	Put(Pen, View.Text, Body(19.f), Left, 204.f, EAlign::Left, Cream(0.9f));
	Put(Pen, View.Who, Body(17.f), Left + 1050.f, 204.f, EAlign::Right, Cream(0.7f));
	switch (Choice.Tab)
	{
	case EDetaljfane::Highlights: DrawHighlights(Pen, View); break;
	case EDetaljfane::Card: DrawCard(Pen, View.Card); break;
	case EDetaljfane::Team: DrawTeam(Pen, View.Team); break;
	case EDetaljfane::Compare: DrawCompare(Pen, View, Choice.bPrevious); break;
	case EDetaljfane::Path: DrawPath(Pen, View); break;
	default: DrawRank(Pen, View); break;
	}
}

void RundeDetaljer::DrawBadge(const FPen& Pen, const FRundeDetaljer& View)
{
	const FVector2f Center(BadgeX, 136.f);
	DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, 64.f, Ink(0.9f * Pen.Fade));
	DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 64.f, Gold(Pen.Fade), 2.5f);
	Put(Pen, RunRank::GetLetter(View.Ranks.Total), Heading(56.f, 0), Center.X, Center.Y, EAlign::Center, Gold());
	Put(Pen, View.Name, Fit(View.Name, 23.f, 250.f, 10), Center.X, 232.f, EAlign::Center, Cream());
}
