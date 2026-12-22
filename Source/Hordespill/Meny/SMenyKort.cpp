#include "SMenyKort.h"

#include "../GameText.h"
#include "MenyActor.h"
#include "MenyStil.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

void SMenyKort::Construct(const FArguments& Args, const FMenyKort& Card)
{
	Marked = Args._Marked;
	OnMark = Args._OnMark;
	OnPress = Args._OnPress;
	Stars = Card.Stars;
	SetCanTick(true);
	ChildSlot
	[
		// Plass til tre linjer tekst under stjernene.
		SNew(SBox).WidthOverride(360.f).HeightOverride(540.f).Padding(FMargin(34.f, 40.f, 34.f, 26.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SMenyTegning).Size(FVector2D(136.0, 136.0)).Draw([Icon = Card.Icon](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					DrawUpgrade(Out, Layer, Geometry, Geometry.GetLocalSize() * 0.5f, 64.f, Icon, Gold(Fade));
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 24.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Card.Name)).Font(Scaled(Heading(36.f, 20))).ColorAndOpacity(Cream())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f, 0.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(26.0 * Card.Stars, Card.Stars > 0 ? 24.0 : 0.0)).Draw([Count = Card.Stars](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					for (int32 Number = 0; Number < Count; ++Number) { DrawStar(Out, Layer, Geometry, FVector2f(13.f + 26.f * Number, 12.f), 11.f, Rarity(Count, Fade)); }
				})
			]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Card.Text)).Font(Scaled(Body(20.f))).ColorAndOpacity(Cream(0.85f)).Justification(ETextJustify::Center).WrapTextAt(290.f)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Card.MaxLevel <= 0 ? FString() : Card.Level > 0 || Card.Gain > 1 ? GameText::LevelNumber(Card.Level + Card.Gain) : FString(GameText::NewUpgrade))).Font(Scaled(Body(18.f, EWeight::SemiBold))).ColorAndOpacity(Gold())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 0.f)
			[
				// En ruter per nivaa: fylt for det spilleren har, lyse for dem kortet gir.
				SNew(SMenyTegning).Size(FVector2D(24.0 * Card.MaxLevel, 20.0)).Draw([Level = Card.Level, Gain = Card.Gain, MaxLevel = Card.MaxLevel](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					for (int32 Number = 0; Number < MaxLevel; ++Number)
					{
						const FVector2f Center(12.f + 24.f * Number, 10.f);
						if (Number < Level + Gain) { DrawDiamond(Out, Layer, Geometry, Center, 6.f, Number >= Level ? Cream(Fade) : Gold(Fade)); }
						DrawDiamondLine(Out, Layer + 1, Geometry, Center, 8.f, Gold(0.6f * Fade), 1.2f);
					}
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(Args._Number > 0 ? FText::AsNumber(Args._Number) : FText::GetEmpty()).Font(Scaled(Body(16.f, EWeight::Medium))).ColorAndOpacity(Cream(0.6f))
			]
		]
	];
}

void SMenyKort::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	Glow = FMath::Lerp(Glow, Marked.Get() ? 1.f : 0.f, 1.f - FMath::Exp(-14.f * DeltaSeconds));
	SetRenderTransform(FSlateRenderTransform(FVector2f(0.f, -14.f * Glow)));
}

int32 SMenyKort::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Size = Geometry.GetLocalSize();
	const float Fade = Style.GetColorAndOpacityTint().A;
	DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(0.86f * Fade));
	DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.6f), Gold((0.08f + 0.2f * Glow) * Fade), Gold(0.f), false);
	const FLinearColor Edge = Stars > 0 ? Rarity(Stars) : Gold();
	const FLinearColor Line = Edge.CopyWithNewOpacity((0.55f + 0.45f * Glow) * Fade);
	const float Thick = (Stars == 5 ? 3.f : 2.f) + Glow;
	DrawBox(Out, Layer + 2, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Thick), Line);
	DrawBox(Out, Layer + 2, Geometry, FVector2f(0.f, Size.Y - Thick), FVector2f(Size.X, Thick), Line);
	DrawBox(Out, Layer + 2, Geometry, FVector2f::ZeroVector, FVector2f(Thick, Size.Y), Line);
	DrawBox(Out, Layer + 2, Geometry, FVector2f(Size.X - Thick, 0.f), FVector2f(Thick, Size.Y), Line);
	DrawDiamond(Out, Layer + 3, Geometry, FVector2f(Size.X * 0.5f, 0.f), 6.f + 3.f * Glow, Edge.CopyWithNewOpacity(Fade));
	DrawDiamond(Out, Layer + 3, Geometry, FVector2f(Size.X * 0.5f, Size.Y), 6.f + 3.f * Glow, Edge.CopyWithNewOpacity(Fade));
	// Et kort med 5 stjerner lyser hele tiden.
	if (Stars == 5) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y * 0.55f), FVector2f(Size.X, Size.Y * 0.45f), Gold(0.f), Gold(0.18f * Fade), false); }
	return SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 4, Style, bParentEnabled);
}

FReply SMenyKort::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Bare ekte bevegelse markerer, saa en musepeker som ligger stille ikke tar over for tastene.
	if (!Event.GetCursorDelta().IsNearlyZero()) { OnMark.ExecuteIfBound(); }
	return FReply::Unhandled();
}

FReply SMenyKort::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	bDown = true;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SMenyKort::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !bDown) { return FReply::Unhandled(); }
	bDown = false;
	if (Geometry.IsUnderLocation(Event.GetScreenSpacePosition())) { OnPress.ExecuteIfBound(); }
	return FReply::Handled().ReleaseMouseCapture();
}
