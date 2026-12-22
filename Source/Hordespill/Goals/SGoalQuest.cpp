#include "SGoalQuest.h"

#include "GoalDrawing.h"
#include "GoalText.h"
#include "../Meny/MenyStil.h"

using namespace MenyStil;
using namespace RundeTegning;

void SGoalQuest::Construct(const FArguments& Args)
{
	OnRead = Args._OnRead;
	Starlight = GoalDrawing::MakeStarlight();
	SetVisibility(EVisibility::HitTestInvisible);
}

int32 SGoalQuest::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FGoalQuest* Quest = OnRead.IsBound() ? OnRead.Execute() : nullptr;
	const FGoal* Goal = Quest ? Quest->GetGoal() : nullptr;
	if (!Goal) { return Layer; }
	constexpr float Width = 560.f;
	constexpr float Height = 150.f;
	constexpr float TextLeft = 176.f;
	constexpr float TextWidth = Width - TextLeft - 40.f;
	const float Fade = Style.GetColorAndOpacityTint().A * Quest->GetShown();
	const FPen Pen{ Out, Layer + 1, Geometry, Width, Height, Fade };

	// Sloer i stedet for en boks, saa horden synes bak.
	DrawGradient(Out, Layer, Geometry, FVector2f::ZeroVector, FVector2f(200.f, Height), Ink(0.f), Ink(0.78f * Fade), true);
	DrawBox(Out, Layer, Geometry, FVector2f(200.f, 0.f), FVector2f(Width - 200.f, Height), Ink(0.78f * Fade));
	const bool bDone = Quest->IsDone();
	for (const float Y : { 0.f, Height - 1.5f }) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(60.f, Y), FVector2f(Width - 60.f, 1.5f), Gold(0.f), Gold((bDone ? 1.f : 0.5f) * Fade), true); }

	const FString Name = GoalText::GetName(*Goal);
	GoalDrawing::DrawBadge(Pen, bDone ? FName(TEXT("Check")) : GoalText::GetIcon(*Goal), FVector2f(112.f, Height * 0.5f), 42.f, Gold(), bDone);
	if (bDone)
	{
		Put(Pen, GoalText::GoalReached, Heading(23.f, 20), TextLeft, 38.f, EAlign::Left, Gold());
		Put(Pen, Name, GoalDrawing::Fit(Name, Body(15.f), TextWidth), TextLeft, 74.f, EAlign::Left, Cream());
		GoalDrawing::DrawReward(Pen, *Starlight, Goal->Starlight, TextLeft - 4.f, 112.f, 36.f, 1.f);
		const float RewardWidth = 104.f;
		Put(Pen, GoalText::ClaimInMenu, GoalDrawing::Fit(GoalText::ClaimInMenu, Body(13.5f), TextWidth - RewardWidth), TextLeft + RewardWidth, 112.f, EAlign::Left, Cream(0.75f));
		return Layer + 6;
	}
	Put(Pen, Name, GoalDrawing::Fit(Name, Heading(20.f, 10), TextWidth), TextLeft, 40.f, EAlign::Left, Cream());
	const float Progress = static_cast<float>(Quest->GetValue()) / Goal->Target;
	GoalDrawing::DrawProgress(Pen, FVector2f(TextLeft, 70.f), FVector2f(TextWidth, 10.f), Progress, Gold());
	Put(Pen, GoalText::GetCount(*Goal, Quest->GetValue()), Body(16.5f, EWeight::SemiBold), TextLeft + TextWidth, 110.f, EAlign::Right, Gold());
	return Layer + 6;
}
