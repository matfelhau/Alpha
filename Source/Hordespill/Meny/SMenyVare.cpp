#include "SMenyVare.h"

#include "MenyStil.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	const FVector2f CardSize(385.f, 560.f);
	/** Stripen med prisen, fra bunnen av kortet. */
	constexpr float PriceBottom = 30.f;
	constexpr float PriceHeight = 64.f;
	constexpr float PriceSide = 30.f;
}

void SMenyVare::Construct(const FArguments& Args)
{
	Marked = Args._Marked;
	Usable = Args._Usable;
	OnMark = Args._OnMark;
	OnPress = Args._OnPress;
	SetCanTick(true);
	ChildSlot
	[
		SNew(SBox).WidthOverride(CardSize.X).HeightOverride(CardSize.Y).Padding(FMargin(PriceSide, 26.f, PriceSide, PriceBottom))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox).HeightOverride(180.f).VAlign(VAlign_Center) [ Args._Picture.Widget ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Args._Name)).Font(Heading(29.f, 20)).ColorAndOpacity(Cream())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Args._Amount)).Font(Body(18.f, EWeight::SemiBold)).ColorAndOpacity(Gold())
			]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Args._Description)).Font(Body(17.f)).ColorAndOpacity(Cream(0.85f)).Justification(ETextJustify::Center).WrapTextAt(270.f)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 14.f)
			[
				SNew(STextBlock).Text(Args._Status).Font(Body(15.f)).ColorAndOpacity(Cream(0.7f))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(PriceHeight).HAlign(HAlign_Center).VAlign(VAlign_Center) [ Args._Price.Widget ]
			]
		]
	];
}

void SMenyVare::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	Glow = FMath::Lerp(Glow, Marked.Get() ? 1.f : 0.f, 1.f - FMath::Exp(-14.f * DeltaSeconds));
	SetRenderTransform(FSlateRenderTransform(FVector2f(0.f, -14.f * Glow)));
}

int32 SMenyVare::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Size = Geometry.GetLocalSize();
	const float Fade = Style.GetColorAndOpacityTint().A;
	DrawCard(Out, Layer, Geometry, Size, Glow, Fade);
	const float Lit = Usable.Get() ? Glow : 0.f;
	const FVector2f Place(PriceSide, Size.Y - PriceBottom - PriceHeight);
	const float Width = Size.X - 2.f * PriceSide;
	if (Lit > 0.01f) { DrawGradient(Out, Layer + 1, Geometry, Place, FVector2f(Width, PriceHeight), Gold(0.4f * Lit * Fade), Gold(0.1f * Lit * Fade), true); }
	const FLinearColor Line = Gold((Usable.Get() ? 0.35f + 0.55f * Lit : 0.18f) * Fade);
	DrawBox(Out, Layer + 2, Geometry, Place, FVector2f(Width, 1.5f), Line);
	DrawBox(Out, Layer + 2, Geometry, Place + FVector2f(0.f, PriceHeight - 1.5f), FVector2f(Width, 1.5f), Line);
	return SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 4, Style, bParentEnabled);
}

bool SMenyVare::IsOverPrice(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const FVector2f Local = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	const FVector2f Size = Geometry.GetLocalSize();
	return Local.X >= PriceSide && Local.X <= Size.X - PriceSide && Local.Y >= Size.Y - PriceBottom - PriceHeight && Local.Y <= Size.Y - PriceBottom;
}

FReply SMenyVare::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Bare ekte bevegelse markerer, saa en musepeker som ligger stille ikke tar over for tastene.
	if (!Event.GetCursorDelta().IsNearlyZero()) { OnMark.ExecuteIfBound(); }
	return FReply::Unhandled();
}

FReply SMenyVare::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	OnMark.ExecuteIfBound();
	// Resten av kortet slipper klikket videre, saa menyen beholder tastaturet.
	if (!Usable.Get() || !IsOverPrice(Geometry, Event)) { return FReply::Unhandled(); }
	bDown = true;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SMenyVare::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !bDown) { return FReply::Unhandled(); }
	bDown = false;
	if (IsOverPrice(Geometry, Event)) { OnPress.ExecuteIfBound(); }
	return FReply::Handled().ReleaseMouseCapture();
}

FCursorReply SMenyVare::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return FCursorReply::Cursor(Usable.Get() && IsOverPrice(Geometry, Event) ? EMouseCursor::Hand : EMouseCursor::Default);
}
