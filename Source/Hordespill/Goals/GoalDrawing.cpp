#include "GoalDrawing.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "GoalSim.h"
#include "GoalText.h"
#include "../Meny/MenyStil.h"
#include "../Meny/RundeVisning.h"
#include "Misc/Paths.h"

using namespace MenyStil;
using namespace RundeTegning;

void GoalDrawing::DrawSign(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	auto Path = [&](std::initializer_list<FVector2f> Points)
	{
		TArray<FVector2f> Placed;
		for (const FVector2f& Point : Points) { Placed.Add(Center + Point * Radius); }
		Stroke(Pen, Placed, Tint, Thickness);
	};
	/** Lukket kurve rundt midten. Reach gir avstanden for hver vinkel. */
	auto Loop = [&](int32 Steps, TFunctionRef<float(int32 Step, float Angle)> Reach)
	{
		TArray<FVector2f> Placed;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			Placed.Add(Center + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * (Reach(Step, Angle) * Radius));
		}
		Stroke(Pen, Placed, Tint, Thickness);
	};
	using P = FVector2f;
	if (Icon == FName(TEXT("Clock")))
	{
		Loop(40, [](int32, float) { return 0.95f; });
		Path({ P(0.f, -0.55f), P(0.f, 0.f), P(0.4f, 0.24f) });
	}
	else if (Icon == FName(TEXT("Star")))
	{
		Loop(10, [](int32 Step, float) { return Step % 2 == 0 ? 1.05f : 0.47f; });
	}
	else if (Icon == FName(TEXT("Flower")))
	{
		Loop(80, [](int32, float Angle) { return 0.42f + 0.62f * FMath::Abs(FMath::Cos(Angle * 2.5f)); });
		Loop(16, [](int32, float) { return 0.2f; });
	}
	else if (Icon == FName(TEXT("Flag")))
	{
		Path({ P(-0.55f, 1.f), P(-0.55f, -0.95f), P(0.75f, -0.5f), P(-0.55f, 0.f) });
	}
	else if (Icon == FName(TEXT("Pin")))
	{
		Path({ P(-0.4f, -0.95f), P(0.4f, -0.95f) });
		Path({ P(-0.25f, -0.95f), P(-0.25f, -0.2f), P(-0.6f, 0.2f), P(0.6f, 0.2f), P(0.25f, -0.2f), P(0.25f, -0.95f) });
		Path({ P(0.f, 0.2f), P(0.f, 1.f) });
	}
	else
	{
		DrawIcon(Pen, Icon, Center, Radius, Tint, Thickness);
	}
}

void GoalDrawing::DrawBadge(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled)
{
	DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Radius, Ink(0.75f * Pen.Fade));
	if (bFilled) { DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.35f * Tint.A * Pen.Fade)); }
	const FLinearColor Line = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
	DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Line, bFilled ? 2.4f : 1.6f);
	DrawSign(Pen, Icon, Center, Radius * 0.38f, Line, FMath::Max(1.8f, Radius * 0.05f));
}

void GoalDrawing::DrawPanel(const FPen& Pen, const FVector2f& Size, float Glow)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, Size, Ink(0.86f * Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.6f), Gold((0.08f + 0.2f * Glow) * Pen.Fade), Gold(0.f), false);
	const FLinearColor Line = Gold((0.4f + 0.6f * Glow) * Pen.Fade);
	const float Thick = 1.5f + Glow;
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Thick), Line);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Size.Y - Thick), FVector2f(Size.X, Thick), Line);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Thick, Size.Y), Line);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Size.X - Thick, 0.f), FVector2f(Thick, Size.Y), Line);
}

void GoalDrawing::DrawProgress(const FPen& Pen, const FVector2f& Offset, const FVector2f& Size, float Progress, const FLinearColor& Tint)
{
	const FLinearColor Frame = Tint.CopyWithNewOpacity(0.4f * Tint.A * Pen.Fade);
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Offset, Size, Ink(0.8f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Offset, FVector2f(Size.X, 1.f), Frame);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Offset + FVector2f(0.f, Size.Y - 1.f), FVector2f(Size.X, 1.f), Frame);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Offset + FVector2f(Size.X - 1.f, 0.f), FVector2f(1.f, Size.Y), Frame);
	const float Filled = Size.X * FMath::Clamp(Progress, 0.f, 1.f);
	if (Filled > 0.f) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Offset, FVector2f(Filled, Size.Y), Tint.CopyWithNewOpacity(Tint.A * Pen.Fade)); }
}

FSlateFontInfo GoalDrawing::Fit(const FString& Line, FSlateFontInfo Font, float Width)
{
	float Height = 0.f;
	const float Wide = Measure(Line, Font, Height);
	if (Wide > Width) { Font.Size *= Width / Wide; }
	return Font;
}

TSharedRef<FSlateBrush> GoalDrawing::MakeStarlight()
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Meny/Ikoner/starlight_80.png"));
	return MakeShared<FSlateDynamicImageBrush>(FName(*Path), FVector2f(80.f, 80.f));
}

void GoalDrawing::DrawReward(const FPen& Pen, const FSlateBrush& Starlight, int32 Amount, float X, float Y, float Size, float Strong)
{
	const FPaintGeometry Place = Pen.Geometry.ToPaintGeometry(FVector2f(Size, Size), FSlateLayoutTransform(FVector2f(X, Y - Size * 0.5f)));
	FSlateDrawElement::MakeBox(Pen.Out, Pen.Layer + 3, Place, &Starlight, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Strong * Pen.Fade));
	Put(Pen, TEXT("+") + RundeTekst::Grouped(Amount), Body(Size * 0.42f, EWeight::SemiBold), X + Size * 1.12f, Y, EAlign::Left, Gold(Strong));
}

void GoalDrawing::DrawQuest(const FPen& Screen, const FGoalQuest& Quest, const FSlateBrush& Starlight, float Top)
{
	const FGoal* Goal = Quest.GetGoal();
	if (!Goal) { return; }
	constexpr float SignX = 90.f;
	constexpr float TextLeft = 154.f;
	constexpr float TextWidth = 340.f;
	constexpr float Solid = 400.f;
	const bool bDone = Quest.IsDone();
	const FGeometry Place = Screen.Geometry.MakeChild(FVector2f(QuestWidth, QuestHeight), FSlateLayoutTransform(FVector2f(0.f, Top)));
	const FPen Pen{ Screen.Out, Screen.Layer + 1, Place, QuestWidth, QuestHeight, Screen.Fade * Quest.GetShown() };

	// Sloer i stedet for en boks, saa horden synes bak.
	DrawBox(Pen.Out, Screen.Layer, Place, FVector2f::ZeroVector, FVector2f(Solid, QuestHeight), Ink(0.78f * Pen.Fade));
	DrawGradient(Pen.Out, Screen.Layer, Place, FVector2f(Solid, 0.f), FVector2f(QuestWidth - Solid, QuestHeight), Ink(0.78f * Pen.Fade), Ink(0.f), true);
	for (const float Y : { 0.f, QuestHeight - 1.5f }) { DrawGradient(Pen.Out, Pen.Layer, Place, FVector2f(0.f, Y), FVector2f(QuestWidth - 40.f, 1.5f), Gold((bDone ? 1.f : 0.5f) * Pen.Fade), Gold(0.f), true); }

	const FString Name = GoalText::GetName(*Goal);
	DrawBadge(Pen, bDone ? FName(TEXT("Check")) : GoalText::GetIcon(*Goal), FVector2f(SignX, QuestHeight * 0.5f), 42.f, Gold(), bDone);
	if (bDone)
	{
		constexpr float RewardWidth = 104.f;
		Put(Pen, GoalText::GoalReached, Heading(23.f, 20), TextLeft, 38.f, EAlign::Left, Gold());
		Put(Pen, Name, Fit(Name, Body(15.f), TextWidth), TextLeft, 74.f, EAlign::Left, Cream());
		DrawReward(Pen, Starlight, Goal->Starlight, TextLeft - 4.f, 112.f, 36.f, 1.f);
		Put(Pen, GoalText::ClaimInMenu, Fit(GoalText::ClaimInMenu, Body(13.5f), TextWidth - RewardWidth), TextLeft + RewardWidth, 112.f, EAlign::Left, Cream(0.75f));
		return;
	}
	Put(Pen, Name, Fit(Name, Heading(20.f, 10), TextWidth), TextLeft, 40.f, EAlign::Left, Cream());
	DrawProgress(Pen, FVector2f(TextLeft, 70.f), FVector2f(TextWidth, 10.f), static_cast<float>(Quest.GetValue()) / Goal->Target, Gold());
	Put(Pen, GoalText::GetCount(*Goal, Quest.GetValue()), Body(16.5f, EWeight::SemiBold), TextLeft + TextWidth, 110.f, EAlign::Right, Gold());
}
