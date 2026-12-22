#include "HomeDrawing.h"

#include "../Goals/GoalDrawing.h"
#include "HomeText.h"
#include "../Meny/MenyStil.h"
#include "Rendering/DrawElements.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace HomeDrawingPriv
{
	constexpr float TitleLeft = 660.f;
	constexpr float TitleStep = 118.f;
	constexpr float TitleY = 540.f;
	constexpr float TitleRadius = 48.f;
	constexpr float PictureHeight = 360.f;
	constexpr float SceneStep = 310.f;
	constexpr float SceneSize = 280.f;

	/** Der teksten paa kortet begynner. */
	float GetVersionTop(bool bPicture) { return bPicture ? PictureHeight : 110.f; }

	/** Like stor skrift paa alle linjene. Er en for lang, deles den i to omtrent like lange. */
	void DrawPoint(const FPen& Pen, const FString& Line, float X, float Y, float Width)
	{
		const FSlateFontInfo Font = Body(19.5f);
		float Height = 0.f;
		if (Measure(Line, Font, Height) <= Width) { Put(Pen, Line, Font, X, Y, EAlign::Left, Cream(0.95f)); return; }
		int32 Split = INDEX_NONE;
		const int32 Half = Line.Len() / 2;
		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			if (Line[Index] == TEXT(' ') && (Split == INDEX_NONE || FMath::Abs(Index - Half) < FMath::Abs(Split - Half))) { Split = Index; }
		}
		if (Split == INDEX_NONE) { Put(Pen, Line, GoalDrawing::Fit(Line, Font, Width), X, Y, EAlign::Left, Cream(0.95f)); return; }
		const FString Upper = Line.Left(Split);
		const FString Lower = Line.Mid(Split + 1);
		Put(Pen, Upper, GoalDrawing::Fit(Upper, Font, Width), X, Y - 14.f, EAlign::Left, Cream(0.95f));
		Put(Pen, Lower, GoalDrawing::Fit(Lower, Font, Width), X, Y + 14.f, EAlign::Left, Cream(0.95f));
	}

	void DrawPicture(const FPen& Pen, int32 Layer, const FSlateBrush* Picture, const FVector2f& Offset, const FVector2f& Size)
	{
		if (!Picture) { return; }
		FSlateDrawElement::MakeBox(Pen.Out, Layer, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Offset)), Picture, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Pen.Fade));
	}

	void DrawKey(const FPen& Pen, const FString& Key, const FVector2f& Center, float Size)
	{
		const FVector2f Corner = Center - FVector2f(Size, Size) * 0.5f;
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner, FVector2f(Size, Size), Gold(0.9f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Corner + FVector2f(1.5f, 1.5f), FVector2f(Size - 3.f, Size - 3.f), Ink(Pen.Fade));
		Put(Pen, Key, GoalDrawing::Fit(Key, Body(Size * 0.36f, EWeight::SemiBold), Size - 10.f), Center.X, Center.Y, EAlign::Center, Gold());
	}

	/** Krystallen med EXP, i samme blaafarge som i runden. */
	void DrawCrystal(const FPen& Pen, const FVector2f& Center)
	{
		const FLinearColor Blue(FColor(0x6F, 0xB4, 0xFF));
		auto At = [&](float X, float Y) { return Center + FVector2f(X, Y); };
		Stroke(Pen, { At(0.f, -46.f), At(22.f, -4.f), At(0.f, 46.f), At(-22.f, -4.f), At(0.f, -46.f) }, Blue.CopyWithNewOpacity(Pen.Fade), 2.6f);
		Stroke(Pen, { At(-22.f, -4.f), At(0.f, 6.f), At(22.f, -4.f) }, Blue.CopyWithNewOpacity(Pen.Fade), 2.f);
		Stroke(Pen, { At(0.f, 6.f), At(0.f, 46.f) }, Blue.CopyWithNewOpacity(0.7f * Pen.Fade), 2.f);
	}

	void DrawCards(const FPen& Pen, const FVector2f& Center)
	{
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector2f Middle = Center + FVector2f(84.f * (Index - 1), 0.f);
			const FVector2f Half(30.f, 42.f);
			const float Strong = Index == 1 ? 1.f : 0.55f;
			Stroke(Pen, { Middle - Half, Middle + FVector2f(Half.X, -Half.Y), Middle + Half, Middle + FVector2f(-Half.X, Half.Y), Middle - Half }, Gold(Strong * Pen.Fade), 2.f);
			DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Middle, 13.f, Gold(Strong * Pen.Fade), 1.8f);
		}
	}
}

using namespace HomeDrawingPriv;

void HomeDrawing::DrawNews(const FPen& Pen, const FVector2f& Center, const FString& Line)
{
	const FLinearColor Warm(FColor(0xFF, 0x8E, 0x4D));
	DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, 14.f, Cream(Pen.Fade));
	DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, 11.f, Warm.CopyWithNewOpacity(Pen.Fade));
	if (!Line.IsEmpty()) { Put(Pen, Line, Body(16.5f, EWeight::Medium), Center.X + 28.f, Center.Y, EAlign::Left, FMath::Lerp(Warm, Cream(), 0.45f)); }
}

float HomeDrawing::GetVersionHeight(bool bPicture, int32 NumPoints) { return GetVersionTop(bPicture) + 254.f + 74.f * NumPoints; }

void HomeDrawing::DrawVersion(const FPen& Pen, const FVersionCard& Card, const FSlateBrush* Picture)
{
	GoalDrawing::DrawPanel(Pen, FVector2f(VersionWidth, GetVersionHeight(Picture != nullptr, Card.Points.Num())), 1.f);
	DrawPicture(Pen, Pen.Layer + 1, Picture, FVector2f(2.5f, 2.5f), FVector2f(VersionWidth - 5.f, PictureHeight));
	// Uten bilde flyttes teksten opp, saa det ikke staar et tomt felt.
	const float Top = GetVersionTop(Picture != nullptr);
	const FPen Over{ Pen.Out, Pen.Layer + 2, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };

	const FString Version = HomeText::GetVersion(Card.Version);
	const FSlateFontInfo VersionFont = Body(18.f, EWeight::SemiBold);
	float Height = 0.f;
	const float Wide = Measure(Version, VersionFont, Height);
	DrawBox(Over.Out, Over.Layer, Over.Geometry, FVector2f(58.f, 34.f), FVector2f(Wide + 36.f, 54.f), Gold(0.8f * Pen.Fade));
	DrawBox(Over.Out, Over.Layer + 1, Over.Geometry, FVector2f(59.5f, 35.5f), FVector2f(Wide + 33.f, 51.f), Ink(Pen.Fade));
	Put(Over, Version, VersionFont, 76.f, 61.f, EAlign::Left, Gold());

	Put(Over, Card.Title, GoalDrawing::Fit(Card.Title, Heading(38.f, 20), VersionWidth - 120.f), 60.f, Top + 72.f, EAlign::Left, Cream());
	for (int32 Index = 0; Index < Card.Points.Num(); ++Index)
	{
		const float Y = Top + 164.f + 74.f * Index;
		const FVector2f Sign(82.f, Y);
		DrawDiamondLine(Over.Out, Over.Layer + 2, Over.Geometry, Sign, 23.f, Gold(Pen.Fade), 1.6f);
		DrawIcon(Over, TEXT("Check"), Sign, 9.f, Gold(Pen.Fade), 2.f);
		DrawPoint(Over, Card.Points[Index], 134.f, Y, VersionWidth - 200.f);
	}
}

void HomeDrawing::DrawScenes(const FPen& Pen, EMenuScene Chosen)
{
	for (int32 Index = 0; Index < MenuScene::Num; ++Index)
	{
		const EMenuScene Scene = static_cast<EMenuScene>(Index);
		const bool bChosen = Scene == Chosen;
		const FSceneLight Light = MenuScene::GetLight(Scene);
		const FVector2f Corner(SceneStep * Index, 0.f);
		const FVector2f Size(SceneSize, SceneHeight);
		const float Edge = bChosen ? 3.f : 1.5f;
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Corner, Size, Gold((bChosen ? 1.f : 0.45f) * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner + FVector2f(Edge, Edge), Size - FVector2f(2.f * Edge, 2.f * Edge), Ink(Pen.Fade));
		// Himmelen i fargen til lyset, ned mot navnet.
		const FLinearColor Glow = (Light.Color * Light.Strength).CopyWithNewOpacity((bChosen ? 0.75f : 0.4f) * Pen.Fade);
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, Corner + FVector2f(Edge, Edge), FVector2f(SceneSize - 2.f * Edge, SceneHeight * 0.6f), Glow, Glow.CopyWithNewOpacity(0.f), false);
		const FString Name = HomeText::GetName(Scene);
		Put(FPen{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }, Name, Heading(28.f, 10), Corner.X + SceneSize * 0.5f, SceneHeight - 48.f, EAlign::Center, bChosen ? Gold() : Cream(0.85f));
	}
}

int32 HomeDrawing::FindScene(const FVector2f& Place)
{
	const int32 Index = FMath::FloorToInt32(Place.X / SceneStep);
	return Index >= 0 && Index < MenuScene::Num && Place.X - SceneStep * Index <= SceneSize && Place.Y >= 0.f && Place.Y <= SceneHeight ? Index : INDEX_NONE;
}

void HomeDrawing::DrawStep(const FPen& Screen, const FFirstSteps& Steps, const FStepKeys& Keys)
{
	if (Steps.GetStep() == EFirstStep::Count || Steps.GetShown() <= 0.f) { return; }
	const FPen Pen{ Screen.Out, Screen.Layer, Screen.Geometry, Screen.W, Screen.H, Screen.Fade * Steps.GetShown() };
	const bool bDone = Steps.IsStepDone();
	GoalDrawing::DrawPanel(Pen, FVector2f(StepWidth, StepHeight), bDone ? 1.f : 0.5f);
	const FPen Over{ Pen.Out, Pen.Layer + 1, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
	const FString Title = HomeText::GetTitle(Steps.GetStep());
	Put(Over, HomeText::GetStepNumber(Steps.GetNumber(), Steps.GetTotal()), Body(14.f, EWeight::Medium), 28.f, 32.f, EAlign::Left, Gold());
	Put(Over, Title, GoalDrawing::Fit(Title, Heading(27.f, 10), StepWidth - 56.f), 28.f, 72.f, EAlign::Left, Cream());
	constexpr float Middle = StepWidth * 0.5f;
	constexpr float SignY = 170.f;
	if (bDone)
	{
		GoalDrawing::DrawBadge(Over, TEXT("Check"), FVector2f(Middle, SignY), 48.f, Gold(), true);
		return;
	}
	switch (Steps.GetStep())
	{
	case EFirstStep::Move:
		DrawKey(Over, Keys.Up, FVector2f(Middle, SignY - 27.f), 48.f);
		DrawKey(Over, Keys.Left, FVector2f(Middle - 54.f, SignY + 27.f), 48.f);
		DrawKey(Over, Keys.Down, FVector2f(Middle, SignY + 27.f), 48.f);
		DrawKey(Over, Keys.Right, FVector2f(Middle + 54.f, SignY + 27.f), 48.f);
		break;
	case EFirstStep::Collect: DrawCrystal(Over, FVector2f(Middle, SignY)); break;
	case EFirstStep::PickCard: DrawCards(Over, FVector2f(Middle, SignY)); break;
	default: DrawKey(Over, Keys.Ability, FVector2f(Middle, SignY), 72.f); break;
	}
	Put(Over, HomeText::GetDetail(Steps.GetStep()), Body(15.75f), Middle, StepHeight - 38.f, EAlign::Center, Cream(0.85f));
}

void HomeDrawing::DrawLoading(const FPen& Pen, const FLoading& View, const FSlateBrush* Portrait)
{
	if (View.bFigureShown)
	{
		// Bare nederst, og til venstre for "Press any key to skip".
		constexpr float Tall = 150.f;
		const float Wide = Pen.W - 500.f;
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H - Tall), FVector2f(Pen.W, Tall), Ink(0.f), Ink(0.8f * Pen.Fade), false);
		const FPen Low{ Pen.Out, Pen.Layer + 1, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
		const FString Tip = View.Tip.Replace(TEXT("\n"), TEXT(" "));
		Put(Low, Tip, GoalDrawing::Fit(Tip, Body(21.f), Wide), 100.f, Pen.H - 92.f, EAlign::Left, Cream(0.9f));
		GoalDrawing::DrawProgress(Low, FVector2f(100.f, Pen.H - 56.f), FVector2f(Wide, 10.f), View.Progress, Gold());
		return;
	}
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(Pen.Fade));
	const float Left = Pen.W - Pen.H;
	DrawPicture(Pen, Pen.Layer + 1, Portrait, FVector2f(Left, 0.f), FVector2f(Pen.H, Pen.H));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, 0.f), FVector2f(320.f, Pen.H), Ink(Pen.Fade), Ink(0.f), true);
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Pen.H - 260.f), FVector2f(Pen.W, 260.f), Ink(0.f), Ink(0.9f * Pen.Fade), false);

	const FPen Over{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
	const float Middle = Pen.H * 0.5f;
	const FVector2f Sign(180.f, Middle - 250.f);
	if (View.Element.IsEmpty()) { DrawDiamondLine(Over.Out, Over.Layer, Over.Geometry, Sign, 76.f, Gold(Pen.Fade), 2.f); }
	else { DrawElement(Over.Out, Over.Layer, Over.Geometry, Sign, 76.f, View.Element, View.Tint.CopyWithNewOpacity(Pen.Fade)); }
	Put(Over, View.Name, GoalDrawing::Fit(View.Name, Heading(54.f, 20), Left - 60.f), 100.f, Middle - 70.f, EAlign::Left, Cream());
	TArray<FString> Lines;
	View.Tip.ParseIntoArray(Lines, TEXT("\n"));
	for (int32 Index = 0; Index < Lines.Num(); ++Index) { Put(Over, Lines[Index], Body(22.5f), 100.f, Middle + 40.f + 50.f * Index, EAlign::Left, Cream(0.9f)); }
	Put(Over, HomeText::Entering, Heading(22.f, 20), 100.f, Pen.H - 136.f, EAlign::Left, Cream());
	GoalDrawing::DrawProgress(Over, FVector2f(100.f, Pen.H - 96.f), FVector2f(Pen.W - 200.f, 14.f), View.Progress, Gold());
}

void HomeDrawing::DrawProfile(const FPen& Pen, const FProfile& View, const FSlateBrush* Portrait)
{
	constexpr float Side = 580.f;
	GoalDrawing::DrawPanel(Pen, FVector2f(ProfileWidth, ProfileHeight), 0.6f);
	const FPen Over{ Pen.Out, Pen.Layer + 2, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
	if (Portrait) { DrawPicture(Pen, Over.Layer, Portrait, FVector2f(30.f, 30.f), FVector2f(Side, Side)); }
	else
	{
		DrawBox(Over.Out, Over.Layer, Over.Geometry, FVector2f(30.f, 30.f), FVector2f(Side, Side), Ink(0.6f * Pen.Fade));
		GoalDrawing::DrawBadge(Over, TEXT("Star"), FVector2f(30.f + Side * 0.5f, 30.f + Side * 0.5f), 110.f, Gold(0.6f), false);
	}

	const float Written = Put(Over, View.Name, Heading(48.f, 20), TitleLeft, 92.f, EAlign::Left, Cream());
	if (View.bTyping) { DrawBox(Over.Out, Over.Layer, Over.Geometry, FVector2f(TitleLeft + Written + 6.f, 62.f), FVector2f(3.f, 60.f), Gold(Pen.Fade)); }
	Put(Over, View.Title, Body(21.f, EWeight::Medium), TitleLeft + 2.f, 162.f, EAlign::Left, Gold());
	DrawGradient(Over.Out, Over.Layer, Over.Geometry, FVector2f(TitleLeft, 206.f), FVector2f(ProfileWidth - TitleLeft - 60.f, 1.5f), Gold(0.7f * Pen.Fade), Gold(0.f), true);
	const FString* const Numbers[] = { &View.BestTime, &View.Runs, &View.Bosses };
	const TCHAR* const Names[] = { HomeText::BestTime, HomeText::Runs, HomeText::Bosses };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float X = TitleLeft + 310.f * Index;
		Put(Over, *Numbers[Index], Heading(44.f, 10), X, 282.f, EAlign::Left, Cream());
		Put(Over, Names[Index], Body(16.5f), X + 2.f, 342.f, EAlign::Left, Cream(0.75f));
	}
	if (View.Favorite.IsEmpty()) { Put(Over, HomeText::NoFavorite, Body(16.5f), TitleLeft + 2.f, 420.f, EAlign::Left, Cream(0.75f)); }
	else
	{
		const float Wide = Put(Over, HomeText::Favorite, Body(16.5f), TitleLeft + 2.f, 420.f, EAlign::Left, Cream(0.75f));
		Put(Over, View.Favorite, Heading(21.f, 10), TitleLeft + Wide + 18.f, 419.f, EAlign::Left, Cream());
	}
	for (int32 Index = 0; Index < View.Titles.Num(); ++Index)
	{
		const FTitleMark& Mark = View.Titles[Index];
		GoalDrawing::DrawBadge(Over, Mark.Icon, FVector2f(TitleLeft + TitleRadius + TitleStep * Index, TitleY), TitleRadius, Gold(Mark.bUnlocked ? 1.f : 0.25f), Mark.bChosen);
	}
}

int32 HomeDrawing::FindTitle(const FVector2f& Place, int32 NumTitles)
{
	for (int32 Index = 0; Index < NumTitles; ++Index)
	{
		if (FMath::Abs(Place.X - (TitleLeft + TitleRadius + TitleStep * Index)) + FMath::Abs(Place.Y - TitleY) <= TitleRadius) { return Index; }
	}
	return INDEX_NONE;
}
