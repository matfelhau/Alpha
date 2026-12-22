#include "GoalDrawing.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "GoalSim.h"
#include "RunQuest.h"
#include "SecretGoal.h"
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
	else if (Icon == FName(TEXT("Lock")))
	{
		Path({ P(-0.8f, -0.05f), P(0.8f, -0.05f), P(0.8f, 1.f), P(-0.8f, 1.f), P(-0.8f, -0.05f) });
		Path({ P(-0.5f, -0.05f), P(-0.5f, -0.5f), P(-0.36f, -0.84f), P(0.f, -1.f), P(0.36f, -0.84f), P(0.5f, -0.5f), P(0.5f, -0.05f) });
	}
	else if (Icon == FName(TEXT("Thread")))
	{
		// En traad som er klippet over.
		Path({ P(-1.f, 0.85f), P(-0.16f, 0.14f) });
		Path({ P(0.16f, -0.14f), P(1.f, -0.85f) });
		Path({ P(-0.55f, -0.75f), P(-0.2f, -0.35f) });
		Path({ P(0.2f, 0.35f), P(0.55f, 0.75f) });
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

namespace GoalDrawingPriv
{
	/** Der tegnet og teksten staar i oppdragene ved venstre kant. */
	constexpr float SignX = 90.f;
	constexpr float TextLeft = 154.f;
	constexpr float TextWidth = 340.f;

	/** Sloer i stedet for en boks, saa horden synes bak. Pen.Layer er laget over sloeret. */
	void DrawVeil(const FPen& Pen, float Height, float Edge)
	{
		constexpr float Solid = 400.f;
		constexpr float Width = GoalDrawing::QuestWidth;
		DrawBox(Pen.Out, Pen.Layer - 1, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Solid, Height), Ink(0.78f * Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer - 1, Pen.Geometry, FVector2f(Solid, 0.f), FVector2f(Width - Solid, Height), Ink(0.78f * Pen.Fade), Ink(0.f), true);
		for (const float Y : { 0.f, Height - 1.5f }) { DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Y), FVector2f(Width - 40.f, 1.5f), Gold(Edge * Pen.Fade), Gold(0.f), true); }
	}
}

using namespace GoalDrawingPriv;

void GoalDrawing::DrawQuest(const FPen& Screen, const FGoalQuest& Quest, const FSlateBrush& Starlight, float Top, const FString& Sender)
{
	const FGoal* Goal = Quest.GetGoal();
	if (!Goal) { return; }
		const bool bDone = Quest.IsDone();
	const FGeometry Place = Screen.Geometry.MakeChild(FVector2f(QuestWidth, QuestHeight), FSlateLayoutTransform(FVector2f(0.f, Top)));
	const FPen Pen{ Screen.Out, Screen.Layer + 1, Place, QuestWidth, QuestHeight, Screen.Fade * Quest.GetShown() };

	DrawVeil(Pen, QuestHeight, bDone ? 1.f : 0.5f);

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
	if (!Sender.IsEmpty())
	{
		const FString From = GoalText::GetSender(Sender);
		Put(Pen, From, Fit(From, Body(15.f), TextWidth - 120.f), TextLeft, 110.f, EAlign::Left, Cream(0.75f));
	}
}

void GoalDrawing::DrawRunQuests(const FPen& Screen, const FRunQuests& Quests, const FSlateBrush& Starlight, float Top)
{
	if (!Quests.IsStarted()) { return; }
	constexpr float Header = 48.f;
	constexpr float RowStep = 82.f;
	const FGeometry Place = Screen.Geometry.MakeChild(FVector2f(QuestWidth, RunQuestsHeight), FSlateLayoutTransform(FVector2f(0.f, Top)));
	const FPen Pen{ Screen.Out, Screen.Layer + 1, Place, QuestWidth, RunQuestsHeight, Screen.Fade };
	DrawVeil(Pen, RunQuestsHeight, 0.5f);
	Put(Pen, GoalText::Quests, Heading(22.f, 20), SignX - 32.f, 30.f, EAlign::Left, Gold());
	for (int32 Index = 0; Index < FRunQuests::Num; ++Index)
	{
		const FRunQuests::FRow& Row = Quests.GetRow(Index);
		const float Middle = Header + (Index + 0.5f) * RowStep;
		// Et loest oppdrag trer tilbake naar beloenningen er vist.
		const float Shown = Row.bDone ? FMath::Clamp((FRunQuests::RewardSeconds - Row.DoneTime) / 0.5f, 0.f, 1.f) : 0.f;
		const float Strong = Row.bDone ? FMath::Lerp(0.6f, 1.f, Shown) : 1.f;
		const FLinearColor Tint = (Row.bDone ? FLinearColor(FColor(0x8C, 0xE0, 0x8F)) : Gold()).CopyWithNewOpacity(Strong);
		const FString Name = GoalText::GetName(*Row.Quest);
		DrawBadge(Pen, Row.bDone ? FName(TEXT("Check")) : GoalText::GetIcon(*Row.Quest), FVector2f(SignX, Middle), 30.f, Tint, Row.bDone);
		Put(Pen, Name, Fit(Name, Heading(19.f, 10), TextWidth), TextLeft, Middle - 15.f, EAlign::Left, Row.bDone ? Tint : Cream());
		constexpr float BarWidth = 220.f;
		constexpr float CountLeft = TextLeft + BarWidth + 16.f;
		DrawProgress(Pen, FVector2f(TextLeft, Middle + 12.f), FVector2f(BarWidth, 8.f), Row.GetProgress(), Tint);
		if (Shown > 0.f) { DrawReward(FPen{ Pen.Out, Pen.Layer, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * Shown }, Starlight, Row.Quest->Starlight, CountLeft, Middle + 16.f, 32.f, 1.f); }
		else { Put(Pen, Row.bDone ? FString(GoalText::Done) : GoalText::GetCount(*Row.Quest, Row.Value), Body(15.f, EWeight::SemiBold), CountLeft, Middle + 16.f, EAlign::Left, Row.bDone ? Tint : Cream()); }
	}
}

void GoalDrawing::DrawSecrets(const FPen& Screen, const FSecretFacts& Facts)
{
	constexpr float StepX = 832.f;
	constexpr float StepY = 184.f;
	constexpr float CardWidth = SecretsWidth - StepX;
	constexpr float CardHeight = 168.f;
	const TConstArrayView<FSecretGoal> Secrets = SecretGoals::GetAll();
	for (int32 Index = 0; Index < Secrets.Num(); ++Index)
	{
		const FSecretGoal& Secret = Secrets[Index];
		const bool bFound = SecretGoals::IsFound(Secret, Facts);
		const FGeometry Place = Screen.Geometry.MakeChild(FVector2f(CardWidth, CardHeight), FSlateLayoutTransform(FVector2f(StepX * (Index % 2), StepY * (Index / 2))));
		const FPen Pen{ Screen.Out, Screen.Layer, Place, CardWidth, CardHeight, Screen.Fade };
		DrawPanel(Pen, FVector2f(CardWidth, CardHeight), bFound ? 0.75f : 0.f);
		const FPen Over{ Pen.Out, Pen.Layer + 3, Place, CardWidth, CardHeight, Screen.Fade };
		const FVector2f Sign(116.f, CardHeight * 0.5f);
		// Skinnet rundt et funnet maal.
		if (bFound) { for (const float Reach : { 76.f, 70.f, 64.f }) { DrawDiamond(Pen.Out, Pen.Layer + 2, Place, Sign, Reach, Gold(0.12f * Pen.Fade)); } }
		DrawBadge(Over, bFound ? TEXT("Star") : TEXT("Lock"), Sign, 58.f, Gold(bFound ? 1.f : 0.45f), bFound);
		constexpr float LineLeft = 212.f;
		constexpr float LineWidth = CardWidth - LineLeft - 32.f;
		const FString Line = bFound ? Secret.Text : Secret.Hint;
		Put(Over, bFound ? Secret.Name : SecretGoals::Hidden, Heading(30.f, 10), LineLeft, 62.f, EAlign::Left, bFound ? Gold() : Cream(0.7f));
		Put(Over, Line, Fit(Line, Body(19.5f), LineWidth), LineLeft, 108.f, EAlign::Left, Cream(bFound ? 0.95f : 0.7f));
	}
}
