#include "SMenyVare.h"

#include "MenyStil.h"
#include "Styling/SlateBrush.h"
#include "ValutaDeler.h"
#include "VareTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace SMenyVareMaal
{
	const FVector2f CardSize(385.f, 580.f);
	constexpr float TextSide = 28.f;
	/** Navnet starter her, under bildet. */
	constexpr float TextTop = 274.f;
}

void SMenyVare::Construct(const FArguments& Args)
{
	using namespace SMenyVareMaal;
	Marked = Args._Marked;
	Usable = Args._Usable;
	OnMark = Args._OnMark;
	OnPress = Args._OnPress;
	bReady = Args._Ready;
	Sign = Args._Sign;
	Tint = Args._Tint;
	if (!Args._Image.IsEmpty()) { Image = ValutaDeler::GetBrush(Args._Image); }
	SetCanTick(true);
	const VareTegning::FPrice Price = VareTegning::GetPrice(CardSize, 0.f);
	ChildSlot
	[
		SNew(SBox).WidthOverride(CardSize.X).HeightOverride(CardSize.Y).Padding(FMargin(TextSide, TextTop, TextSide, CardSize.Y - Price.Place.Y - Price.Size.Y))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SAssignNew(Title, STextBlock).Text(FText::FromString(Args._Name)).Font(Heading(31.f, 20)).ColorAndOpacity(Cream()).RenderTransformPivot(FVector2D(0.5, 0.5))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Args._Amount)).Font(Body(19.f, EWeight::SemiBold)).ColorAndOpacity(Gold())
			]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Args._Description)).Font(Body(17.f)).ColorAndOpacity(Cream(0.88f)).Justification(ETextJustify::Center).WrapTextAt(290.f)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 14.f)
			[
				SNew(STextBlock).Text(Args._Status).Font(Body(15.f)).ColorAndOpacity(Cream(0.7f))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(PriceRow, SBox).HeightOverride(Price.Size.Y).HAlign(HAlign_Center).VAlign(VAlign_Center).RenderTransformPivot(FVector2D(0.5, 0.5)) [ Args._Price.Widget ]
			]
		]
	];
}

void SMenyVare::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	Glow = FMath::Lerp(Glow, Marked.Get() ? 1.f : 0.f, 1.f - FMath::Exp(-14.f * DeltaSeconds));
	Title->SetRenderTransform(FSlateRenderTransform(FScale2f(1.f + 0.1f * Glow), FVector2f::ZeroVector));
	PriceRow->SetRenderTransform(FSlateRenderTransform(FScale2f(1.f + 0.13f * Glow), FVector2f(0.f, 8.f * Glow)));
}

int32 SMenyVare::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Card = Geometry.GetLocalSize();
	const float Fade = Style.GetColorAndOpacityTint().A;
	// Kortet vokser utenfor sin egen plass, saa naboene staar stille.
	const FVector2f Place(-8.f * Glow, -26.f * Glow);
	const FVector2f Size = Card + FVector2f(16.f, 40.f) * Glow;
	if (Glow > 0.01f) { VareTegning::DrawHalo(Out, Layer, Geometry, Place, Size, Gold(0.3f * Glow * Fade)); }
	VareTegning::DrawFrame(Out, Layer + 1, Geometry, Place, Size, Tint, 0.13f + 0.23f * Glow, Gold(0.45f + 0.55f * Glow), 1.f + 2.f * Glow, Fade);
	if (Glow > 0.01f)
	{
		const FLinearColor Inner = Gold(0.45f * Glow * Fade);
		const FVector2f Corner = Place + FVector2f(10.f, 10.f);
		const FVector2f Inside = Size - FVector2f(20.f, 20.f);
		DrawBox(Out, Layer + 3, Geometry, Corner, FVector2f(Inside.X, 1.f), Inner);
		DrawBox(Out, Layer + 3, Geometry, Corner + FVector2f(0.f, Inside.Y - 1.f), FVector2f(Inside.X, 1.f), Inner);
		DrawBox(Out, Layer + 3, Geometry, Corner, FVector2f(1.f, Inside.Y), Inner);
		DrawBox(Out, Layer + 3, Geometry, Corner + FVector2f(Inside.X - 1.f, 0.f), FVector2f(1.f, Inside.Y), Inner);
	}
	const float Nub = 8.f + 4.f * Glow;
	DrawDiamond(Out, Layer + 4, Geometry, FVector2f(Card.X * 0.5f, Place.Y), Nub, Gold(Fade));
	DrawDiamond(Out, Layer + 4, Geometry, FVector2f(Card.X * 0.5f, Place.Y + Size.Y), Nub, Gold(Fade));

	const FVector2f Center(Card.X * 0.5f, 140.f - 14.f * Glow);
	const float Radius = 122.f + 12.f * Glow;
	if (Image.IsValid())
	{
		VareTegning::DrawMotif(Out, Layer + 4, Geometry, Center, Radius, Tint, Fade);
		VareTegning::DrawPicture(Out, Layer + 6, Geometry, *Image, Center, 256.f + 20.f * Glow, FLinearColor(1.f, 1.f, 1.f, Fade));
	}
	else
	{
		DrawUpgrade(Out, Layer + 4, Geometry, Center, Radius, Sign, Gold(Fade));
		DrawDiamondLine(Out, Layer + 5, Geometry, Center, Radius * 0.88f, Gold(0.35f * Fade), 1.f);
	}

	const VareTegning::FPrice Price = VareTegning::GetPrice(Card, Glow);
	if (!bReady)
	{
		const float Half = Price.Size.X * 0.4f;
		const FVector2f Middle(Card.X * 0.5f, Price.Place.Y);
		DrawGradient(Out, Layer + 4, Geometry, Middle - FVector2f(Half, 0.f), FVector2f(Half, 1.f), Gold(0.f), Gold(0.35f * Fade), true);
		DrawGradient(Out, Layer + 4, Geometry, Middle, FVector2f(Half, 1.f), Gold(0.35f * Fade), Gold(0.f), true);
	}
	else
	{
		const float Lit = Usable.Get() ? Glow : 0.f;
		DrawBox(Out, Layer + 4, Geometry, Price.Place, Price.Size, Cream(0.08f * Fade));
		if (Lit > 0.01f) { DrawBox(Out, Layer + 5, Geometry, Price.Place, Price.Size, FLinearColor(FColor(0xE8, 0xC7, 0x83)).CopyWithNewOpacity(Lit * Fade)); }
		const FLinearColor Line = Gold((Usable.Get() ? 0.6f : 0.25f) * Fade);
		DrawBox(Out, Layer + 5, Geometry, Price.Place, FVector2f(Price.Size.X, 1.5f), Line);
		DrawBox(Out, Layer + 5, Geometry, Price.Place + FVector2f(0.f, Price.Size.Y - 1.5f), FVector2f(Price.Size.X, 1.5f), Line);
	}
	return SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 7, Style, bParentEnabled);
}

bool SMenyVare::IsOverPrice(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const FVector2f Local = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	const VareTegning::FPrice Price = VareTegning::GetPrice(Geometry.GetLocalSize(), Glow);
	const FVector2f End = Price.Place + Price.Size;
	return bReady && Local.X >= Price.Place.X && Local.X <= End.X && Local.Y >= Price.Place.Y && Local.Y <= End.Y;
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
