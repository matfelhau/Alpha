#include "GoalDrawing.h"

#include "Brushes/SlateDynamicImageBrush.h"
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
