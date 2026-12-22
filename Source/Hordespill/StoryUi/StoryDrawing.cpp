#include "StoryDrawing.h"

#include "../Goals/GoalDrawing.h"
#include "../Meny/MenyStil.h"
#include "Rendering/DrawElements.h"
#include "StoryText.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace StoryDrawingPriv
{
	constexpr float Edge = 100.f;
	constexpr float RoundTop = 390.f;
	constexpr float RoundStep = 132.f;
	constexpr float RoundWidth = 980.f;
	constexpr float RoundHeight = 116.f;
	constexpr float StartWidth = 460.f;
	constexpr float ButtonHeight = 92.f;
	constexpr float EndlessWidth = 800.f;
	constexpr float EndlessStartY = 940.f;
	constexpr float DoneButtonY = 860.f;
	constexpr float ContinueWidth = 420.f;
	constexpr float HomeLeft = 550.f;
	constexpr float HomeWidth = 300.f;
	constexpr float RoomRight = 110.f;

	FLinearColor Green(float Alpha = 1.f) { return FLinearColor(FColor(0x8C, 0xE0, 0x8F)).CopyWithNewOpacity(Alpha); }
	/** Der start-knappen staar under rundene. */
	float GetStartTop(int32 NumRounds) { return RoundTop + RoundStep * NumRounds + 20.f; }
	/** Venstre kant paa det som staar til hoeyre i Endless. */
	float GetEndlessLeft(float Wide) { return Wide - RoomRight - EndlessWidth; }
	bool IsInside(const FVector2f& Place, float X, float Y, float Wide, float Tall) { return Place.X >= X && Place.X <= X + Wide && Place.Y >= Y && Place.Y <= Y + Tall; }

	FPen Above(const FPen& Pen, int32 Layers) { return FPen{ Pen.Out, Pen.Layer + Layers, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }; }

	void DrawPicture(const FPen& Pen, const FSlateBrush* Picture, const FVector2f& Offset, const FVector2f& Size, float Strong = 1.f)
	{
		if (Picture) { FSlateDrawElement::MakeBox(Pen.Out, Pen.Layer, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Offset)), Picture, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Strong * Pen.Fade)); }
	}

	/** Bildet er 16:9 og dekker hele skjermen, ogsaa paa brede skjermer. */
	void DrawBackdrop(const FPen& Pen, const FSlateBrush* Picture)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(Pen.Fade));
		const float Scale = FMath::Max(Pen.W / 1920.f, Pen.H / 1080.f);
		const FVector2f Size(1920.f * Scale, 1080.f * Scale);
		DrawPicture(Above(Pen, 1), Picture, FVector2f((Pen.W - Size.X) * 0.5f, (Pen.H - Size.Y) * 0.5f), Size);
	}

	void Shade(const FPen& Pen, float X, float Y, float Wide, float Tall, float From, float To, bool bAcross)
	{
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(X, Y), FVector2f(Wide, Tall), Ink(From * Pen.Fade), Ink(To * Pen.Fade), bAcross);
	}

	void DrawFrame(const FPen& Pen, const FVector2f& Offset, const FVector2f& Size, float Thick, const FLinearColor& Tint)
	{
		const FLinearColor Line = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset, FVector2f(Size.X, Thick), Line);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset + FVector2f(0.f, Size.Y - Thick), FVector2f(Size.X, Thick), Line);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset, FVector2f(Thick, Size.Y), Line);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset + FVector2f(Size.X - Thick, 0.f), FVector2f(Thick, Size.Y), Line);
	}

	void DrawButton(const FPen& Pen, const FString& Name, const FVector2f& Offset, const FVector2f& Size, bool bMarked)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Offset, Size, Ink(0.85f * Pen.Fade));
		if (bMarked) { DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Offset, Size, Gold(0.55f * Pen.Fade), Gold(0.15f * Pen.Fade), true); }
		DrawFrame(Above(Pen, 2), Offset, Size, bMarked ? 3.f : 1.5f, Gold(bMarked ? 1.f : 0.45f));
		Put(Above(Pen, 3), Name, GoalDrawing::Fit(Name, Heading(31.f, 20), Size.X - 40.f), Offset.X + Size.X * 0.5f, Offset.Y + Size.Y * 0.5f, EAlign::Center, Cream());
	}

	void DrawRound(const FPen& Pen, const FStoryRoundView& Round, bool bMarked)
	{
		const float Strong = Round.bOpen ? 1.f : 0.55f;
		constexpr float Middle = RoundHeight * 0.5f;
		GoalDrawing::DrawPanel(Pen, FVector2f(RoundWidth, RoundHeight), bMarked ? 1.f : 0.f);
		const FPen Over = Above(Pen, 3);
		GoalDrawing::DrawBadge(Over, Round.bOpen ? Round.Icon : FName(TEXT("Lock")), FVector2f(75.f, Middle), 44.f, Gold(Strong), false);
		Put(Over, Round.Name, GoalDrawing::Fit(Round.Name, Heading(32.f, 10), 600.f), 146.f, 40.f, EAlign::Left, bMarked ? Gold() : Cream(Strong));
		Put(Over, Round.Goal, GoalDrawing::Fit(Round.Goal, Body(19.5f), 600.f), 147.f, 84.f, EAlign::Left, Cream(0.85f * Strong));
		if (!Round.bOpen) { return; }
		for (int32 Index = 0; Index < 3; ++Index)
		{
			DrawStar(Over.Out, Over.Layer, Over.Geometry, FVector2f(787.f + 62.f * Index, Middle), 20.f, (Round.Stars & (1 << Index)) != 0 ? Gold(Over.Fade) : Cream(0.22f * Over.Fade));
		}
	}

	float GetWidth(const FString& Line, const FSlateFontInfo& Font)
	{
		float Tall = 0.f;
		return Measure(Line, Font, Tall);
	}

	/** En eller to linjer. Den andre faar resten. */
	TArray<FString> SplitTitle(const FString& Title, const FSlateFontInfo& Font, float Wide)
	{
		if (GetWidth(Title, Font) <= Wide) { return { Title }; }
		int32 Cut = INDEX_NONE;
		for (int32 Index = 0; Index < Title.Len(); ++Index) { if (Title[Index] == TEXT(' ') && GetWidth(Title.Left(Index), Font) <= Wide) { Cut = Index; } }
		if (Cut == INDEX_NONE) { return { Title }; }
		return { Title.Left(Cut), Title.Mid(Cut + 1) };
	}

	constexpr float ModeLeft = StoryDrawing::StoryWidth + 40.f;
	constexpr float ModeHeight = 230.f;
	constexpr float TrainingTop = ModeHeight + 40.f;

	/** Et av de smaa feltene til hoeyre paa Play. */
	void DrawMode(const FPen& Pen, float Top, const FString& Name, const FString& Line, bool bOpen, bool bMarked, const FSlateBrush* Picture)
	{
		const FVector2f Corner(ModeLeft, Top);
		const FVector2f Size(StoryDrawing::PlayWidth - ModeLeft, ModeHeight);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Corner, Size, Ink(0.9f * Pen.Fade));
		DrawPicture(Above(Pen, 1), Picture, Corner, Size, bOpen ? 1.f : 0.3f);
		Shade(Above(Pen, 2), Corner.X, Corner.Y, Size.X * 0.7f, Size.Y, 0.95f, 0.f, true);
		DrawFrame(Above(Pen, 3), Corner, Size, bMarked ? 4.f : 1.5f, Gold(bMarked ? 1.f : 0.5f));
		const FPen Over = Above(Pen, 4);
		Put(Over, Name, Heading(47.f, 10), Corner.X + 42.f, Corner.Y + 88.f, EAlign::Left, bMarked ? Gold() : Cream(bOpen ? 1.f : 0.75f));
		Put(Over, Line, Body(22.5f, EWeight::Medium), Corner.X + 43.f, Corner.Y + 160.f, EAlign::Left, bOpen ? Gold() : Cream(0.75f));
		if (!bOpen) { GoalDrawing::DrawBadge(Over, TEXT("Lock"), FVector2f(Corner.X + Size.X - 100.f, Corner.Y + Size.Y * 0.5f), 60.f, Gold(), false); }
	}

	/** Portrettet er kvadratisk, saa det vises i en ramme. Uten bilde staar bare navnet der. */
	void DrawJoins(const FPen& Pen, const FStoryChapterView& View, const FSlateBrush* Portrait)
	{
		const FVector2f Size(580.f, 230.f);
		GoalDrawing::DrawPanel(Pen, Size, 0.f);
		const FPen Over = Above(Pen, 3);
		const float TextLeft = Portrait ? 230.f : 40.f;
		if (Portrait)
		{
			DrawPicture(Over, Portrait, FVector2f(28.f, 28.f), FVector2f(174.f, 174.f));
			DrawFrame(Above(Over, 1), FVector2f(28.f, 28.f), FVector2f(174.f, 174.f), 2.f, View.RewardTint);
		}
		const FString Name = StoryText::Joins(View.RewardName);
		Put(Over, StoryText::FinishTheChapter, Body(18.f, EWeight::Medium), TextLeft, 54.f, EAlign::Left, Gold());
		Put(Over, Name, GoalDrawing::Fit(Name, Heading(36.f, 10), Size.X - TextLeft - 30.f), TextLeft, 106.f, EAlign::Left, Cream());
		Put(Over, StoryText::YoursToKeep(View.RewardElement), Body(20.f), TextLeft, 166.f, EAlign::Left, Cream(0.9f));
	}
}

using namespace StoryDrawingPriv;

void StoryDrawing::DrawPlay(const FPen& Pen, const FPlayView& View, const FSlateBrush* StoryPicture, const FSlateBrush* EndlessPicture, const FSlateBrush* TrainingPicture)
{
	// Story
	const FVector2f Big(StoryWidth, PlayHeight);
	const bool bStory = View.Marked == 0;
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, Big, Ink(0.9f * Pen.Fade));
	DrawPicture(Above(Pen, 1), StoryPicture, FVector2f::ZeroVector, Big, bStory ? 1.f : 0.8f);
	Shade(Above(Pen, 2), 0.f, 300.f, Big.X, 260.f, 0.f, 0.94f, false);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, 560.f), FVector2f(Big.X, Big.Y - 560.f), Ink(0.94f * Pen.Fade));
	DrawFrame(Above(Pen, 3), FVector2f::ZeroVector, Big, bStory ? 4.f : 1.5f, Gold(bStory ? 1.f : 0.5f));
	const FPen Over = Above(Pen, 4);
	const FString Chapter = StoryText::ChapterTitle(View.Chapter.Number, View.Chapter.Title);
	Put(Over, StoryText::Story, Heading(66.f, 10), 48.f, 520.f, EAlign::Left, bStory ? Gold() : Cream());
	Put(Over, Chapter, GoalDrawing::Fit(Chapter, Body(28.f, EWeight::Medium), Big.X - 96.f), 49.f, 616.f, EAlign::Left, Cream());
	GoalDrawing::DrawProgress(Over, FVector2f(48.f, 662.f), FVector2f(Big.X - 96.f, 12.f), View.Chapter.GetProgress(), Gold());

	const FString Best = !View.bEndlessOpen ? FString(StoryText::FinishFirst) : View.Best > 0.f ? StoryText::Best(View.Best) : FString(StoryText::NoBest);
	DrawMode(Pen, 0.f, StoryText::Endless, Best, View.bEndlessOpen, View.Marked == 1, EndlessPicture);
	DrawMode(Pen, TrainingTop, StoryText::Training, StoryText::TrainingLine, true, View.Marked == 2, TrainingPicture);
}

int32 StoryDrawing::FindPlay(const FVector2f& Place)
{
	if (IsInside(Place, 0.f, 0.f, StoryWidth, PlayHeight)) { return 0; }
	if (IsInside(Place, ModeLeft, 0.f, PlayWidth - ModeLeft, ModeHeight)) { return 1; }
	return IsInside(Place, ModeLeft, TrainingTop, PlayWidth - ModeLeft, ModeHeight) ? 2 : INDEX_NONE;
}

int32 StoryDrawing::MovePlay(int32 From, int32 Across, int32 Down)
{
	if (Across != 0) { return Across < 0 ? 0 : FMath::Max(From, 1); }
	return FMath::Clamp(From + Down, 0, 2);
}

void StoryDrawing::DrawChapter(const FPen& Pen, const FStoryChapterView& View, int32 Marked, const FSlateBrush* Picture, const FSlateBrush* Portrait)
{
	DrawBackdrop(Pen, Picture);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f::ZeroVector, FVector2f(560.f, Pen.H), Ink(0.94f * Pen.Fade));
	Shade(Above(Pen, 2), 560.f, 0.f, 760.f, Pen.H, 0.94f, 0.f, true);
	Shade(Above(Pen, 2), 0.f, Pen.H - 360.f, Pen.W, 360.f, 0.f, 0.85f, false);
	const FPen Over = Above(Pen, 3);
	Put(Over, StoryText::Chapter(View.Number), Body(27.f, EWeight::SemiBold), Edge + 5.f, 108.f, EAlign::Left, Gold());
	Put(Over, View.Title, GoalDrawing::Fit(View.Title, Heading(66.f, 10), RoundWidth), Edge, 186.f, EAlign::Left, Cream());
	for (int32 Index = 0; Index < View.About.Num(); ++Index) { Put(Over, View.About[Index], Body(25.f), Edge + 5.f, 286.f + 48.f * Index, EAlign::Left, Cream(0.95f)); }

	for (int32 Index = 0; Index < View.Rounds.Num(); ++Index)
	{
		const FGeometry Place = Pen.Geometry.MakeChild(FVector2f(RoundWidth, RoundHeight), FSlateLayoutTransform(FVector2f(Edge, RoundTop + RoundStep * Index)));
		DrawRound(FPen{ Pen.Out, Pen.Layer + 3, Place, RoundWidth, RoundHeight, Pen.Fade }, View.Rounds[Index], Index == Marked);
	}
	if (View.Rounds.IsValidIndex(Marked))
	{
		const FStoryRoundView& Round = View.Rounds[Marked];
		const float Top = GetStartTop(View.Rounds.Num());
		DrawButton(Over, Round.IsCleared() ? StoryText::PlayAgain : StoryText::Start, FVector2f(Edge, Top), FVector2f(StartWidth, ButtonHeight), true);
		const float Beside = Edge + StartWidth + 42.f;
		if (Round.Minutes > 0) { Put(Over, StoryText::About(Round.Minutes), Body(22.f), Beside, Top + 28.f, EAlign::Left, Cream(0.9f)); }
		// Det den siste stjernen krever staar bare her.
		DrawStar(Over.Out, Over.Layer, Over.Geometry, FVector2f(Beside + 11.f, Top + 66.f), 11.f, Gold(Over.Fade));
		Put(Over, Round.ThirdStar, Body(20.f, EWeight::Medium), Beside + 34.f, Top + 66.f, EAlign::Left, Gold());
	}
	if (!View.RewardId.IsNone() && !View.IsComplete())
	{
		const FVector2f Size(580.f, 230.f);
		const FGeometry Place = Pen.Geometry.MakeChild(Size, FSlateLayoutTransform(FVector2f(Pen.W - Edge - Size.X, 770.f)));
		DrawJoins(FPen{ Pen.Out, Pen.Layer + 3, Place, Size.X, Size.Y, Pen.Fade }, View, Portrait);
	}
}

int32 StoryDrawing::FindChapter(const FVector2f& Place, int32 NumRounds)
{
	for (int32 Index = 0; Index < NumRounds; ++Index) { if (IsInside(Place, Edge, RoundTop + RoundStep * Index, RoundWidth, RoundHeight)) { return Index; } }
	return IsInside(Place, Edge, GetStartTop(NumRounds), StartWidth, ButtonHeight) ? StartPart : INDEX_NONE;
}

void StoryDrawing::DrawEndless(const FPen& Pen, const FEndlessView& View, const FSlateBrush* Picture, const FSlateBrush& Starlight)
{
	DrawBackdrop(Pen, Picture);
	const float Left = GetEndlessLeft(Pen.W);
	Shade(Above(Pen, 2), 0.f, 0.f, Pen.W, 420.f, 0.7f, 0.f, false);
	Shade(Above(Pen, 2), Left - 420.f, 0.f, 420.f, Pen.H, 0.f, 0.93f, true);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, 0.f), FVector2f(Pen.W - Left, Pen.H), Ink(0.93f * Pen.Fade));
	const FPen Over = Above(Pen, 3);
	Put(Over, StoryText::Endless, Heading(76.f, 10), Edge, 124.f, EAlign::Left, Cream());
	Put(Over, StoryText::EndlessLine, Body(27.f), Edge + 5.f, 216.f, EAlign::Left, Cream());

	// Reglene for en vanskeligere runde trenger plassen mellom beloenningen og Start.
	const bool bTight = View.bRules;
	Put(Over, StoryText::YourBest, Body(25.f, EWeight::Medium), Left, bTight ? 76.f : 112.f, EAlign::Left, Gold());
	if (View.Best > 0.f) { Put(Over, StoryText::Clock(View.Best), Body(bTight ? 100.f : 126.f, EWeight::SemiBold), Left - 6.f, bTight ? 166.f : 226.f, EAlign::Left, Gold()); }
	else { Put(Over, StoryText::NoBest, Heading(48.f, 10), Left, bTight ? 166.f : 226.f, EAlign::Left, Gold(0.8f)); }

	const float LineY = bTight ? 300.f : 440.f;
	constexpr float Reach = 28.f;
	constexpr float LineWidth = EndlessWidth - Reach;
	GoalDrawing::DrawProgress(Over, FVector2f(Left, LineY - 8.f), FVector2f(LineWidth, 16.f), View.GetFill(), Gold());
	for (int32 Index = 0; Index < View.Marks.Num(); ++Index)
	{
		const FEndlessMark& Mark = View.Marks[Index];
		const FVector2f Place(Left + LineWidth * (Index + 1) / View.Marks.Num(), LineY);
		const FPen Top = Above(Over, 3);
		DrawDiamond(Top.Out, Top.Layer, Top.Geometry, Place, Reach, Ink(Pen.Fade));
		DrawDiamondLine(Top.Out, Top.Layer + 1, Top.Geometry, Place, Reach, Mark.bReached ? Green(Pen.Fade) : Gold(Pen.Fade), 2.4f);
		if (Mark.bReached) { DrawIcon(Above(Top, 1), TEXT("Check"), Place, 9.f, Green(Pen.Fade), 2.2f); }
		Put(Top, StoryText::Clock(static_cast<float>(Mark.Seconds)), Body(20.f, EWeight::Medium), Place.X, LineY + 56.f, EAlign::Center, Mark.bReached ? Cream() : Cream(0.8f));
	}

	const FVector2f Card(EndlessWidth, 140.f);
	const FGeometry CardPlace = Pen.Geometry.MakeChild(Card, FSlateLayoutTransform(FVector2f(Left, bTight ? 400.f : 590.f)));
	const FPen Reward{ Pen.Out, Pen.Layer + 3, CardPlace, Card.X, Card.Y, Pen.Fade };
	const FEndlessMark* Next = View.GetNext();
	GoalDrawing::DrawPanel(Reward, Card, Next ? 0.8f : 0.2f);
	if (Next)
	{
		Put(Above(Reward, 3), StoryText::NextReward(Next->Seconds), Body(20.f, EWeight::Medium), 40.f, 42.f, EAlign::Left, Gold());
		Put(Above(Reward, 3), StoryText::Starlight(Next->Starlight), Heading(35.f, 10), 38.f, 94.f, EAlign::Left, Cream());
		DrawPicture(Above(Reward, 3), &Starlight, FVector2f(Card.X - 122.f, 28.f), FVector2f(84.f, 84.f));
	}
	else { Put(Above(Reward, 3), StoryText::AllReached, Heading(30.f, 10), Card.X * 0.5f, Card.Y * 0.5f, EAlign::Center, Cream()); }
	DrawButton(Over, StoryText::Start, FVector2f(Left, EndlessStartY), FVector2f(EndlessWidth, ButtonHeight), true);
}

bool StoryDrawing::IsOverEndlessStart(float Width, const FVector2f& Place) { return IsInside(Place, GetEndlessLeft(Width), EndlessStartY, EndlessWidth, ButtonHeight); }

void StoryDrawing::DrawTitle(const FPen& Pen, const FStoryChapterView& View, const FSlateBrush* Picture, float Time)
{
	DrawBackdrop(Pen, Picture);
	Shade(Above(Pen, 2), 0.f, 0.f, Pen.W, 260.f, 0.45f, 0.f, false);
	Shade(Above(Pen, 2), 0.f, Pen.H * 0.42f, Pen.W, Pen.H * 0.58f, 0.f, 0.97f, false);
	// Teksten kommer litt etter bildet.
	const FPen Over{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * FMath::Clamp((Time - 0.3f) / 0.6f, 0.f, 1.f) };
	const float Middle = Pen.W * 0.5f;
	Put(Over, StoryText::ChapterInWords(View.Number), Body(34.f, EWeight::SemiBold), Middle, 720.f, EAlign::Center, Gold());
	Put(Over, View.Title, GoalDrawing::Fit(View.Title, Heading(102.f, 10), Pen.W - 240.f), Middle, 834.f, EAlign::Center, Cream());
	DrawGradient(Over.Out, Over.Layer, Over.Geometry, FVector2f(Middle - 380.f, 933.f), FVector2f(364.f, 1.5f), Gold(0.f), Gold(0.9f * Over.Fade), true);
	DrawGradient(Over.Out, Over.Layer, Over.Geometry, FVector2f(Middle + 16.f, 933.f), FVector2f(364.f, 1.5f), Gold(0.9f * Over.Fade), Gold(0.f), true);
	DrawDiamondLine(Over.Out, Over.Layer, Over.Geometry, FVector2f(Middle, 934.f), 9.f, Gold(Over.Fade), 1.6f);
	const int32 Next = View.GetNext();
	for (int32 Index = 0; Index < View.Rounds.Num(); ++Index)
	{
		const FVector2f Place(Middle + 80.f * (Index - (View.Rounds.Num() - 1) * 0.5f), 990.f);
		const bool bFilled = View.Rounds[Index].IsCleared() || Index == Next;
		DrawDiamond(Over.Out, Over.Layer, Over.Geometry, Place, bFilled ? 29.f : 22.f, bFilled ? Gold(Over.Fade) : Ink(0.8f * Over.Fade));
		if (!bFilled) { DrawDiamondLine(Over.Out, Over.Layer + 1, Over.Geometry, Place, 22.f, Gold(0.6f * Over.Fade), 1.6f); }
	}
}

void StoryDrawing::DrawDone(const FPen& Pen, const FStoryDoneView& View, int32 Marked, const FSlateBrush* Picture, const FSlateBrush* Portrait, const FSlateBrush& Starlight, float Time)
{
	DrawBackdrop(Pen, Picture);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.45f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f::ZeroVector, FVector2f(420.f, Pen.H), Ink(0.94f * Pen.Fade));
	Shade(Above(Pen, 2), 420.f, 0.f, 730.f, Pen.H, 0.94f, 0.f, true);
	Shade(Above(Pen, 2), 0.f, Pen.H - 420.f, Pen.W, 420.f, 0.f, 0.95f, false);
	const FPen Over = Above(Pen, 3);
	Put(Over, View.Label, Body(32.f, EWeight::Medium), Edge + 5.f, 150.f, EAlign::Left, Gold());
	const TArray<FString> Lines = SplitTitle(View.Title, Heading(80.f, 10), 860.f);
	for (int32 Index = 0; Index < Lines.Num(); ++Index) { Put(Over, Lines[Index], GoalDrawing::Fit(Lines[Index], Heading(80.f, 10), 900.f), Edge, (Lines.Num() > 1 ? 252.f : 316.f) + 118.f * Index, EAlign::Left, Cream()); }

	const FString Reasons[] = { StoryText::Cleared, StoryText::NoOneFell, View.ThirdStar };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		// Stjernene tennes en etter en.
		const bool bHas = (View.Stars & (1 << Index)) != 0 && Time >= 0.5f + 0.35f * Index;
		const float Y = 522.f + 72.f * Index;
		DrawStar(Over.Out, Over.Layer, Over.Geometry, FVector2f(126.f, Y), 24.f, bHas ? Gold(Over.Fade) : Cream(0.22f * Over.Fade));
		Put(Over, Reasons[Index], Body(26.f), 180.f, Y, EAlign::Left, Cream(bHas ? 1.f : 0.6f));
	}
	float Right = Edge;
	if (View.Starlight > 0)
	{
		GoalDrawing::DrawReward(Over, Starlight, View.Starlight, Edge - 4.f, 765.f, 84.f, 1.f);
		Right += 300.f;
	}
	if (!View.Unlocked.IsEmpty()) { Put(Over, StoryText::NewMode(View.Unlocked), Body(27.f, EWeight::Medium), Right, 768.f, EAlign::Left, Cream()); }
	DrawButton(Over, StoryText::Continue, FVector2f(Edge, DoneButtonY), FVector2f(ContinueWidth, 96.f), Marked == 0);
	DrawButton(Over, StoryText::Home, FVector2f(HomeLeft, DoneButtonY), FVector2f(HomeWidth, 96.f), Marked == 1);

	if (View.RewardId.IsNone()) { return; }
	const FVector2f Center(Pen.W - 480.f, 470.f);
	const FVector2f Size(620.f, 620.f);
	DrawRays(Over.Out, Over.Layer, Over.Geometry, Center, 900.f, Time * 0.06f, View.RewardTint.CopyWithNewOpacity(0.28f * Pen.Fade));
	if (Portrait)
	{
		DrawPicture(Above(Over, 1), Portrait, Center - Size * 0.5f, Size);
		DrawFrame(Above(Over, 2), Center - Size * 0.5f, Size, 3.f, View.RewardTint);
	}
	const FString Line = View.bAlreadyOwned ? StoryText::AlreadyWithYou(View.RewardName) : StoryText::Joined(View.RewardName);
	Put(Above(Over, 3), Line, GoalDrawing::Fit(Line, Heading(50.f, 10), 820.f), Center.X, 860.f, EAlign::Center, FMath::Lerp(View.RewardTint, Cream(), 0.2f));
}

int32 StoryDrawing::FindDone(const FVector2f& Place)
{
	if (IsInside(Place, Edge, DoneButtonY, ContinueWidth, 96.f)) { return 0; }
	return IsInside(Place, HomeLeft, DoneButtonY, HomeWidth, 96.f) ? 1 : INDEX_NONE;
}

void StoryDrawing::DrawRunGoal(const FPen& Screen, const FRunGoalView& View, float Top)
{
	constexpr float Solid = 340.f;
	const FGeometry Place = Screen.Geometry.MakeChild(FVector2f(GoalWidth, GoalHeight), FSlateLayoutTransform(FVector2f(0.f, Top)));
	const FPen Pen{ Screen.Out, Screen.Layer + 1, Place, GoalWidth, GoalHeight, Screen.Fade };
	const bool bRow = View.Total > 0 || View.Left >= 0.f;
	const float Height = bRow ? GoalHeight : 130.f;
	DrawBox(Pen.Out, Pen.Layer - 1, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Solid, Height), Ink(0.88f * Pen.Fade));
	Shade(FPen{ Pen.Out, Pen.Layer - 1, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }, Solid, 0.f, GoalWidth - Solid, Height, 0.88f, 0.f, true);
	Put(Pen, View.Name, GoalDrawing::Fit(View.Name, Body(20.f, EWeight::SemiBold), 460.f), 44.f, 36.f, EAlign::Left, Gold());
	Put(Pen, View.Goal, GoalDrawing::Fit(View.Goal, Heading(33.f, 10), 460.f), 42.f, 82.f, EAlign::Left, Cream());
	if (!bRow) { return; }
	constexpr float RowY = 172.f;
	constexpr float Reach = 33.f;
	float Right = 44.f;
	// Mange av dem skrives bare som tall.
	const int32 Signs = View.Total <= 4 ? View.Total : 0;
	for (int32 Index = 0; Index < Signs; ++Index)
	{
		const bool bDone = Index < View.Done;
		const FVector2f Center(80.f + 84.f * Index, RowY);
		DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Reach, Ink(0.8f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Reach, bDone ? Green(Pen.Fade) : Gold(Pen.Fade), 2.2f);
		if (bDone) { DrawIcon(Above(Pen, 1), TEXT("Check"), Center, 11.f, Green(Pen.Fade), 2.4f); }
		Right = Center.X + Reach + 24.f;
	}
	const FString Count = View.Total > 0 ? StoryText::DoneOf(View.Done, View.Total) : StoryText::Left(View.Left);
	Put(Pen, Count, Body(22.5f, EWeight::SemiBold), Right, View.Total > 0 && View.Left >= 0.f ? RowY - 16.f : RowY, EAlign::Left, Cream());
	if (View.Total > 0 && View.Left >= 0.f) { Put(Pen, StoryText::Left(View.Left), Body(16.5f, EWeight::Medium), Right, RowY + 18.f, EAlign::Left, View.Left < 30.f ? FLinearColor(FColor(0xFF, 0x8E, 0x4D)) : Gold()); }
}

void StoryDrawing::DrawStayHere(const FPen& Pen, const FVector2f& Center)
{
	const FVector2f Size(154.f, 48.f);
	const FVector2f Corner = Center - Size * 0.5f;
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Corner, Size, Ink(0.88f * Pen.Fade));
	DrawFrame(Above(Pen, 1), Corner, Size, 1.5f, Gold(0.7f));
	Put(Above(Pen, 2), StoryText::StayHere, Body(20.f, EWeight::SemiBold), Center.X, Center.Y, EAlign::Center, Gold());
}
