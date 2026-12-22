#include "SKisteKort.h"

#include "InputCoreTypes.h"
#include "KisteBilde.h"
#include "KortTegning.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	/** Hvor delene staar paa kortet, ovenfra. */
	struct FKisteMaal
	{
		float Stars, Icon, Name, Text, Level, Pips;
		float IconSize, StarRadius, StarStep, NameFont, TextFont, PipStep;
	};
	constexpr FKisteMaal BestMaal = { 38.f, 56.f, 182.f, 246.f, 310.f, 356.f, 124.f, 14.f, 37.f, 50.f, 24.f, 32.f };
	constexpr FKisteMaal OtherMaal = { 32.f, 56.f, 166.f, 226.f, 299.f, 350.f, 108.f, 10.f, 27.f, 38.f, 21.f, 26.f };

	/** Lang tekst blir mindre i stedet for aa gaa utenfor kortet. */
	TSharedRef<SWidget> Fitted(const TSharedRef<SWidget>& Content, float Width, float Height, EVerticalAlignment Align)
	{
		return SNew(SBox).WidthOverride(Width).HeightOverride(Height).VAlign(Align).HAlign(HAlign_Center)
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly) [ Content ]
		];
	}
}

void SKisteKort::Construct(const FArguments& Args, const FMenyKort& InCard, const FVector2f& Size)
{
	Card = InCard;
	bBest = Args._Best;
	OnPress = Args._OnPress;
	const FKisteMaal& Maal = bBest ? BestMaal : OtherMaal;
	// Det ytterste kortet er litt lavere enn de andre. Da rykker det nederste opp.
	const float Up = bBest ? 0.f : 380.f - Size.Y;
	const float Inside = Size.X - 40.f;
	const FLinearColor Tint = Card.Stars > 0 ? Rarity(Card.Stars) : Gold();

	const KisteBilde::FLevelLine Line = KisteBilde::GetLevelLine(Card.Level, Card.Gain, Card.MaxLevel);
	const TSharedRef<SHorizontalBox> Levels = SNew(SHorizontalBox);
	auto Add = [&Levels, &Maal](const FString& Part, const FLinearColor& Color, float Before)
	{
		if (Part.IsEmpty()) { return; }
		Levels->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Before, 0.f, 0.f, 0.f)
		[
			SNew(STextBlock).Text(FText::FromString(Part)).Font(Scaled(Body(Maal.TextFont, EWeight::SemiBold))).ColorAndOpacity(Color)
		];
	};
	Add(Line.Gain, FLinearColor::White, 0.f);
	Add(Line.From, Tint, Line.Gain.IsEmpty() ? 0.f : 12.f);
	Add(Line.To.IsEmpty() ? FString() : FString(TEXT("\u203A")), Tint.CopyWithNewOpacity(0.75f), 10.f);
	Add(Line.To, FLinearColor::White, 10.f);

	ChildSlot
	[
		SNew(SBox).WidthOverride(Size.X).HeightOverride(Size.Y).Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, Maal.Icon, 0.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(Maal.IconSize, Maal.IconSize)).Draw([Shown = Card](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					const FVector2f Full = Geometry.GetLocalSize();
					KortTegning::DrawCardIcon(RundeTegning::FPen{ Out, Layer, Geometry, Full.X, Full.Y, Fade }, Shown, Full * 0.5f, Full.X * 0.5f - 2.f);
				})
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, Maal.Name - Up * 0.5f, 0.f, 0.f)
			[
				Fitted(SNew(STextBlock).Text(FText::FromString(Card.Name)).Font(Scaled(Heading(Maal.NameFont, 20))).ColorAndOpacity(Cream()), Inside, Maal.NameFont * 1.35f, VAlign_Center)
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, Maal.Text - Up * 0.5f, 0.f, 0.f)
			[
				Fitted(SNew(STextBlock).Text(FText::FromString(Card.Text)).Font(Scaled(Body(Maal.TextFont))).ColorAndOpacity(Cream(0.9f)).Justification(ETextJustify::Center).WrapTextAt(Inside), Inside, Maal.Level - Maal.Text - 4.f - Up * 0.5f, VAlign_Top)
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, Maal.Level - Up, 0.f, 0.f) [ Levels ]
		]
	];
}

int32 SKisteKort::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Size = Geometry.GetLocalSize();
	const float Fade = Style.GetColorAndOpacityTint().A;
	const FKisteMaal& Maal = bBest ? BestMaal : OtherMaal;
	const FLinearColor Tint = Card.Stars > 0 ? Rarity(Card.Stars) : Gold();
	auto Frame = [&](float Gap, float Thick, float Alpha)
	{
		const FLinearColor Line = Tint.CopyWithNewOpacity(Alpha * Fade);
		const FVector2f Inner(Size.X - 2.f * Gap, Size.Y - 2.f * Gap);
		DrawBox(Out, Layer + 2, Geometry, FVector2f(Gap, Gap), FVector2f(Inner.X, Thick), Line);
		DrawBox(Out, Layer + 2, Geometry, FVector2f(Gap, Size.Y - Gap - Thick), FVector2f(Inner.X, Thick), Line);
		DrawBox(Out, Layer + 2, Geometry, FVector2f(Gap, Gap + Thick), FVector2f(Thick, Inner.Y - 2.f * Thick), Line);
		DrawBox(Out, Layer + 2, Geometry, FVector2f(Size.X - Gap - Thick, Gap + Thick), FVector2f(Thick, Inner.Y - 2.f * Thick), Line);
	};
	if (Card.Stars >= 4)
	{
		// Mykt skinn rundt de beste kortene.
		for (const float Wide : { 24.f, 15.f, 7.f }) { DrawBox(Out, Layer, Geometry, FVector2f(-Wide, -Wide), Size + FVector2f(2.f * Wide, 2.f * Wide), Tint.CopyWithNewOpacity((Card.Stars == 5 ? 0.09f : 0.05f) * Fade)); }
	}
	DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(Fade));
	DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.62f), Tint.CopyWithNewOpacity((Card.Stars == 5 ? 0.44f : Card.Stars == 4 ? 0.34f : 0.2f) * Fade), Tint.CopyWithNewOpacity(0.f), false);
	Frame(0.f, bBest ? 3.f : 1.5f, bBest ? 1.f : 0.65f);
	if (bBest) { Frame(9.f, 1.f, 0.5f); }
	for (const float Edge : { 0.f, Size.Y }) { DrawDiamond(Out, Layer + 3, Geometry, FVector2f(Size.X * 0.5f, Edge), bBest ? 12.f : 8.f, Tint.CopyWithNewOpacity(Fade)); }
	const float Middle = Size.X * 0.5f;
	for (int32 Number = 0; Number < Card.Stars; ++Number)
	{
		DrawStar(Out, Layer + 3, Geometry, FVector2f(Middle + (Number - 0.5f * (Card.Stars - 1)) * Maal.StarStep, Maal.Stars), Maal.StarRadius, Tint.CopyWithNewOpacity(Fade));
	}
	const float Pips = Maal.Pips - (bBest ? 0.f : 380.f - Size.Y);
	for (int32 Number = 0; Number < Card.MaxLevel; ++Number)
	{
		// Fylt for det spilleren har, og hvitt for det kortet ga.
		const FVector2f Center(Middle + (Number - 0.5f * (Card.MaxLevel - 1)) * Maal.PipStep, Pips);
		if (Number < Card.Level + Card.Gain) { DrawDiamond(Out, Layer + 3, Geometry, Center, bBest ? 7.5f : 6.5f, Number < Card.Level ? Tint.CopyWithNewOpacity(Fade) : FLinearColor(1.f, 1.f, 1.f, Fade)); }
		DrawDiamondLine(Out, Layer + 3, Geometry, Center, bBest ? 10.5f : 9.f, Tint.CopyWithNewOpacity(0.75f * Fade), 1.3f);
	}
	return SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 4, Style, bParentEnabled);
}

FReply SKisteKort::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	bDown = true;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SKisteKort::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !bDown) { return FReply::Unhandled(); }
	bDown = false;
	if (Geometry.IsUnderLocation(Event.GetScreenSpacePosition())) { OnPress.ExecuteIfBound(); }
	return FReply::Handled().ReleaseMouseCapture();
}
