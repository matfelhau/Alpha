#include "StoryMap.h"

#include "../Goals/GoalDrawing.h"
#include "../Meny/Figursider/SideTegning.h"
#include "../Meny/MenyStil.h"
#include "../Story/StoryBook.h"
#include "StoryText.h"
#include "Styling/SlateBrush.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace StoryMapPriv
{
	constexpr float PathStart = 260.f;
	constexpr float PathEnd = 1660.f;
	/** Hoeyden paa stien, som gaar opp og ned. */
	const float PathHeights[] = { 640.f, 410.f, 650.f, 430.f, 320.f };

	FPen Lift(const FPen& Pen, int32 Layers) { return FPen{ Pen.Out, Pen.Layer + Layers, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }; }

	TArray<FVector2f> GetCorners(const FVector2f& Center, float Reach)
	{
		return { Center - FVector2f(0.f, Reach), Center + FVector2f(Reach, 0.f), Center + FVector2f(0.f, Reach), Center - FVector2f(Reach, 0.f) };
	}

	/** Prikker mellom to steder. De begynner og slutter litt utenfor ruterne. */
	void DrawPath(const FPen& Pen, const StoryMap::FSpot& From, const StoryMap::FSpot& To, bool bWalked)
	{
		constexpr float Step = 24.f;
		const FVector2f Way = To.Center - From.Center;
		const float Length = Way.Size();
		if (Length < 1.f) { return; }
		const FVector2f Along = Way / Length;
		// Avstanden fra midten til kanten av ruteren i denne retningen.
		const float Lean = FMath::Abs(Along.X) + FMath::Abs(Along.Y);
		for (float At = From.Reach / Lean + 20.f; At < Length - To.Reach / Lean - 14.f; At += Step)
		{
			DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, From.Center + Along * At, bWalked ? 5.5f : 4.5f, bWalked ? Gold(Pen.Fade) : Cream(0.5f * Pen.Fade));
		}
	}
}

using namespace StoryMapPriv;

FStoryMapView FStoryMapView::Make(const FStoryBook& Book)
{
	FStoryMapView View;
	const TArray<FStoryChapter>& Chapters = StoryData::GetChapters();
	const int32 Count = FMath::Max(LeastPlaces, Chapters.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FMapPlaceView& Place = View.Places.AddDefaulted_GetRef();
		Place.Number = Index + 1;
		if (!Chapters.IsValidIndex(Index)) { continue; }
		const FStoryChapter& Chapter = Chapters[Index];
		Place.Title = Chapter.Name;
		Place.bOpen = Book.IsOpen(Index, 0);
		Place.bDone = Book.IsChapterDone(Index);
		Place.Stars = Book.CountStars(Index);
		Place.MostStars = Chapter.Runs.Num() * StoryStars::PerRun;
		const int32 Next = Book.GetNextRun(Index);
		if (Place.bOpen && Chapter.Runs.IsValidIndex(Next)) { Place.Next = Chapter.Runs[Next].Name; }
	}
	View.Current = FMath::Max(0, Book.GetCurrentChapter());
	return View;
}

FString FStoryMapView::GetLine(int32 Place) const
{
	if (!Places.IsValidIndex(Place)) { return FString(); }
	const FMapPlaceView& Here = Places[Place];
	if (!Here.IsMade()) { return StoryText::ComesLater; }
	if (!Here.bOpen) { return StoryText::FinishChapter(Here.Number - 1); }
	return Here.Next.IsEmpty() ? FString(StoryText::ChapterCleared) : StoryText::NextRound(Here.Next);
}

StoryMap::FSpot StoryMap::GetSpot(int32 Place, int32 Count, bool bMarked, float Width)
{
	const float Step = (PathEnd - PathStart) / FMath::Max(1, Count - 1);
	// Flere enn fem steder staar tettere, og blir mindre.
	const float Fit = FMath::Min(1.f, Step / 350.f);
	return { FVector2f(0.5f * (Width - 1920.f) + PathStart + Step * Place, PathHeights[Place % UE_ARRAY_COUNT(PathHeights)]), (bMarked ? 172.f : 126.f) * Fit };
}

int32 StoryMap::Find(const FVector2f& Point, int32 Count, int32 Marked, float Width)
{
	auto IsOver = [&](int32 Place)
	{
		const FSpot Spot = GetSpot(Place, Count, Place == Marked, Width);
		return FMath::Abs(Point.X - Spot.Center.X) + FMath::Abs(Point.Y - Spot.Center.Y) <= Spot.Reach;
	};
	for (int32 Place = 0; Place < Count; ++Place) { if (IsOver(Place)) { return Place; } }
	return INDEX_NONE;
}

int32 StoryMap::Move(int32 From, int32 Across, int32 Down, int32 Count)
{
	if (Across != 0) { return FMath::Clamp(From + (Across > 0 ? 1 : -1), 0, FMath::Max(0, Count - 1)); }
	if (Down == 0) { return From; }
	const float Here = GetSpot(From, Count, false, 1920.f).Center.Y;
	// Videre paa stien foer tilbake.
	for (const int32 To : { From + 1, From - 1 })
	{
		if (To < 0 || To >= Count) { continue; }
		const float There = GetSpot(To, Count, false, 1920.f).Center.Y;
		if (Down > 0 ? There > Here : There < Here) { return To; }
	}
	return From;
}

void StoryMap::Draw(const FPen& Pen, const FStoryMapView& View, int32 Marked, const FSlateBrush* Backdrop, TFunctionRef<const FSlateBrush*(int32 Number)> FindPicture, float Glow)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(Pen.Fade));
	if (Backdrop) { SideTegning::DrawPicture(Lift(Pen, 1), *Backdrop, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), FVector2f(0.5f, 0.5f), 1.f, 1.f); }
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, 330.f), Ink(0.7f * Pen.Fade), Ink(0.f), false);
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Pen.H - 300.f), FVector2f(Pen.W, 300.f), Ink(0.f), Ink(0.8f * Pen.Fade), false);

	const int32 Count = View.Places.Num();
	const FPen Path = Lift(Pen, 3);
	for (int32 Index = 1; Index < Count; ++Index)
	{
		DrawPath(Path, GetSpot(Index - 1, Count, Index - 1 == Marked, Pen.W), GetSpot(Index, Count, Index == Marked, Pen.W), View.Places[Index].bOpen);
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FMapPlaceView& Place = View.Places[Index];
		const bool bMarked = Index == Marked;
		const FSpot Spot = GetSpot(Index, Count, bMarked, Pen.W);
		if (bMarked) { SideTegning::DrawGlow(Lift(Pen, 4), Spot.Center, FVector2f(Spot.Reach, Spot.Reach) * 1.45f, Gold(0.2f + 0.12f * Glow)); }
		DrawDiamond(Pen.Out, Pen.Layer + 5, Pen.Geometry, Spot.Center, Spot.Reach, Ink((Place.bOpen ? 1.f : 0.82f) * Pen.Fade));
		if (const FSlateBrush* Picture = Place.bOpen ? FindPicture(Place.Number) : nullptr)
		{
			// Bildet beholder formen og dekker ruteren.
			const FVector2f Own(Picture->ImageSize);
			const float Shape = FMath::Max(1.f, Own.X / FMath::Max(1.f, Own.Y));
			const FVector2f Size(2.f * Spot.Reach * Shape, 2.f * Spot.Reach);
			const FLinearColor Clear = FLinearColor::White;
			SideTegning::DrawSlice(Lift(Pen, 6), Picture, Spot.Center - Size * 0.5f, Size, GetCorners(Spot.Center, Spot.Reach), { Clear, Clear, Clear, Clear });
		}
		DrawDiamondLine(Pen.Out, Pen.Layer + 7, Pen.Geometry, Spot.Center, Spot.Reach, Gold((bMarked ? 1.f : Place.bOpen ? 0.7f : 0.4f) * Pen.Fade), bMarked ? 5.f : 2.f);
		if (!Place.bOpen) { GoalDrawing::DrawSign(Lift(Pen, 8), TEXT("Lock"), Spot.Center, 0.24f * Spot.Reach, Gold(bMarked ? 1.f : 0.6f), 3.f); }
		const FVector2f Foot = Spot.Center + FVector2f(0.f, Spot.Reach);
		if (Place.bDone) { GoalDrawing::DrawBadge(Lift(Pen, 8), TEXT("Check"), Foot, 30.f, FLinearColor(FColor(0x8C, 0xE0, 0x8F)), false); }

		const FPen Text = Lift(Pen, 9);
		const float Wide = bMarked ? 440.f : 330.f;
		float Y = Foot.Y + (Place.bDone ? 54.f : 34.f);
		if (Place.IsMade())
		{
			Put(Text, StoryText::Chapter(Place.Number), Body(20.f, EWeight::SemiBold), Foot.X, Y, EAlign::Center, Gold(Place.bOpen ? 1.f : 0.75f));
			Y += 44.f;
		}
		const FString Title = Place.IsMade() ? Place.Title : FString(StoryText::NotKnown);
		Put(Text, Title, GoalDrawing::Fit(Title, Heading(bMarked ? 35.f : 28.f, 10), Wide), Foot.X, Y, EAlign::Center, Cream(Place.bOpen ? 1.f : 0.7f));
		if (Place.bOpen)
		{
			Y += 46.f;
			const FString Stars = StoryText::DoneOf(Place.Stars, Place.MostStars);
			float Tall = 0.f;
			const float Row = 34.f + Measure(Stars, Body(20.f, EWeight::SemiBold), Tall);
			DrawStar(Text.Out, Text.Layer + 1, Text.Geometry, FVector2f(Foot.X - 0.5f * Row + 12.f, Y), 13.f, Gold(Text.Fade));
			Put(Text, Stars, Body(20.f, EWeight::SemiBold), Foot.X + 0.5f * Row, Y, EAlign::Right, Cream());
		}
		if (bMarked)
		{
			const FString Line = View.GetLine(Index);
			Put(Text, Line, GoalDrawing::Fit(Line, Body(20.f), Wide), Foot.X, Y + 42.f, EAlign::Center, Cream(0.85f));
		}
	}

	Put(Lift(Pen, 9), StoryText::Story, Heading(60.f, 10), 100.f, 108.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 9, Pen.Geometry, FVector2f(107.f, 181.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 9, Pen.Geometry, FVector2f(122.f, 180.f), FVector2f(780.f, 2.f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
}
