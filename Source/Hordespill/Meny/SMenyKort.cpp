#include "SMenyKort.h"

#include "../GameText.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Portrett.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	/** Saa lenge maa musa holdes foer kortet snus, i stedet for aa bli valgt. */
	constexpr float HoldToFlip = 0.28f;
	/** Forbi midten, saa kortet er smalest naar siden byttes. */
	constexpr float Half = 0.5f;
	const FLinearColor Good(FColor(0x8F, 0xE8, 0x8A));
}

void SMenyKort::Construct(const FArguments& Args, const FMenyKort& InCard)
{
	Card = InCard;
	Marked = Args._Marked;
	Flipped = Args._Flipped;
	Turned = Args._Turned;
	Dim = Args._Dim;
	OnMark = Args._OnMark;
	OnPress = Args._OnPress;
	SetCanTick(true);
	SetRenderTransformPivot(FVector2D(0.5, 0.5));
	const TSharedRef<SOverlay> Faces = SNew(SOverlay)
		+ SOverlay::Slot() [ SNew(SBox).Visibility(ShownOn(EFace::Front)) [ BuildFront(Args._Number) ] ];
	if (Card.LevelTexts.Num() > 0) { Faces->AddSlot() [ SNew(SBox).Visibility(ShownOn(EFace::Levels)) [ BuildLevels() ] ]; }
	if (!Card.Tag.IsEmpty())
	{
		Faces->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, -20.f, 0.f, 0.f) [ SNew(SBox).Visibility(ShownOn(EFace::Front)) [ BuildTag(Card.Tag, NAME_None, Gold()) ] ];
	}
	else if (!Card.GoodWith.IsEmpty())
	{
		// Merket ligger over kanten paa kortet.
		Faces->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, -20.f, 0.f, 0.f) [ SNew(SBox).Visibility(ShownOn(EFace::Front)) [ BuildTag(GameText::GoodWith(Card.GoodWith), TEXT("Check"), Good) ] ];
	}
	if (Card.bFavourite)
	{
		Faces->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, -20.f) [ SNew(SBox).Visibility(ShownOn(EFace::Front)) [ BuildTag(GameText::YourFavourite, NAME_None, Gold()) ] ];
	}
	ChildSlot [ Faces ];
}

SMenyKort::EFace SMenyKort::GetFace() const
{
	if (Turned.Get() < Half) { return EFace::Cover; }
	return Flip > Half ? EFace::Levels : EFace::Front;
}

TAttribute<EVisibility> SMenyKort::ShownOn(EFace Face) const
{
	return TAttribute<EVisibility>::CreateLambda([this, Face] { return GetFace() == Face ? EVisibility::HitTestInvisible : EVisibility::Hidden; });
}

TSharedRef<SWidget> SMenyKort::BuildIcon(float Size) const
{
	return SNew(SMenyTegning).Size(FVector2D(Size, Size)).Draw([Icon = Card.Icon, Element = Card.Element, Portrait = Card.Portrait, Pair = Card.Pair, bSpecial = Card.bSpecial](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
	{
		const FVector2f Center = Geometry.GetLocalSize() * 0.5f;
		const float Radius = Center.X - 4.f;
		if (Pair.Num() == 2)
		{
			// Ett tegn til hver side, i hver sin farge.
			for (int32 Side = 0; Side < 2; ++Side) { DrawElement(Out, Layer, Geometry, Center + FVector2f(Radius * (Side - 0.5f), 0.f), Radius * 0.55f, MenyFigurer::GetElementName(Pair[Side]), MenyFigurer::GetTint(Pair[Side]).CopyWithNewOpacity(Fade)); }
		}
		else if (bSpecial)
		{
			if (!Portrait.IsNone() && Portrett::Draw(Out, Layer, Geometry, Portrait, Center, Radius, 1.f, Fade))
			{
				DrawDiamondLine(Out, Layer + 1, Geometry, Center, Radius, Gold(Fade), 2.f);
				return;
			}
			DrawDiamondLine(Out, Layer, Geometry, Center, Radius, Gold(Fade), 2.f);
			const FVector2f Size = Geometry.GetLocalSize();
			RundeTegning::DrawIcon(RundeTegning::FPen{ Out, Layer + 1, Geometry, Size.X, Size.Y, Fade }, Icon, Center, Radius * 0.42f, Gold(Fade), 3.f);
		}
		else if (Element.IsSet()) { DrawElement(Out, Layer, Geometry, Center, Radius, MenyFigurer::GetElementName(*Element), MenyFigurer::GetTint(*Element).CopyWithNewOpacity(Fade)); }
		else { DrawUpgrade(Out, Layer, Geometry, Center, Radius, Icon, Gold(Fade)); }
	});
}

TSharedRef<SWidget> SMenyKort::BuildTag(const FString& Line, FName Icon, const FLinearColor& Tint) const
{
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([Tint](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Tint.CopyWithNewOpacity(0.55f * Fade));
				DrawBox(Out, Layer + 1, Geometry, FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(Fade));
			})
		]
		+ SOverlay::Slot().Padding(FMargin(14.f, 7.f, 16.f, 7.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SMenyTegning).Size(Icon.IsNone() ? FVector2D::ZeroVector : FVector2D(18.0, 18.0)).Draw([Icon, Tint](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					if (Icon.IsNone()) { return; }
					const FVector2f Size = Geometry.GetLocalSize();
					const RundeTegning::FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
					RundeTegning::DrawIcon(Pen, Icon, Size * 0.5f, 8.f, Tint.CopyWithNewOpacity(Fade), 2.5f);
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Icon.IsNone() ? 0.f : 9.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Line)).Font(Body(18.f, EWeight::SemiBold)).ColorAndOpacity(Tint)
			]
		];
}

TSharedRef<SWidget> SMenyKort::BuildLevels() const
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 26.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ BuildIcon(84.f) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Card.Name)).Font(Heading(32.f, 20)).ColorAndOpacity(Cream())
			]
		];
	for (int32 Index = 0; Index < Card.LevelTexts.Num(); ++Index)
	{
		const int32 Level = Index + 1;
		// Gull for det spilleren har, lyst for det kortet gir, og svakt for resten.
		const FLinearColor Tint = Level <= Card.Level ? Gold() : Cream(Level <= Card.Level + Card.Gain ? 1.f : 0.5f);
		List->AddSlot().AutoHeight()
		[
			SNew(SBox).HeightOverride(72.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(0.f, 6.f)
				[
					SNew(SMenyTegning).Draw([bNow = Level == Card.Level](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
					{
						if (bNow) { DrawGradient(Out, Layer, Geometry, FVector2f::ZeroVector, Geometry.GetLocalSize(), Gold(0.4f * Fade), Gold(0.08f * Fade), true); }
					})
				]
				+ SOverlay::Slot().VAlign(VAlign_Center).Padding(16.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(GameText::LevelNumber(Level))).Font(Body(21.f, EWeight::Medium)).ColorAndOpacity(Tint) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ SNew(STextBlock).Text(FText::FromString(Card.LevelTexts[Index])).Font(Body(23.f, EWeight::SemiBold)).ColorAndOpacity(Tint) ]
				]
			]
		];
	}
	return SNew(SBox).WidthOverride(360.f).HeightOverride(540.f).Padding(FMargin(26.f, 34.f, 26.f, 20.f)) [ List ];
}

TSharedRef<SWidget> SMenyKort::BuildFront(int32 Number) const
{
	return SNew(SBox).WidthOverride(360.f).HeightOverride(540.f).Padding(FMargin(34.f, 40.f, 34.f, 26.f))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			BuildIcon(136.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 24.f, 0.f, 0.f)
		[
			SNew(STextBlock).Text(FText::FromString(Card.Name)).Font(Heading(36.f, 20)).ColorAndOpacity(Cream())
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
			SNew(STextBlock).Text(FText::FromString(Card.Text)).Font(Body(20.f)).ColorAndOpacity(Cream(0.85f)).Justification(ETextJustify::Center).WrapTextAt(290.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Card.MaxLevel <= 0 ? FString() : Card.Level > 0 || Card.Gain > 1 ? GameText::LevelNumber(Card.Level + Card.Gain) : FString(GameText::NewUpgrade))).Font(Body(18.f, EWeight::SemiBold)).ColorAndOpacity(Gold())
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
			SNew(STextBlock).Text(Number > 0 ? FText::AsNumber(Number) : FText::GetEmpty()).Font(Body(16.f, EWeight::Medium)).ColorAndOpacity(Cream(0.6f))
		]
	];
}

void SMenyKort::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	Glow = FMath::Lerp(Glow, Marked.Get() ? 1.f : 0.f, 1.f - FMath::Exp(-14.f * DeltaSeconds));
	if (bDown) { DownTime += DeltaSeconds; }
	const bool bFlip = Card.LevelTexts.Num() > 0 && (Flipped.Get() || (bDown && DownTime >= HoldToFlip));
	Flip = FMath::FInterpConstantTo(Flip, bFlip ? 1.f : 0.f, FMath::Min(DeltaSeconds, 0.05f), 5.f);
	const float Turn = Flip + 1.f - Turned.Get();
	// Aldri helt uten bredde, for da kan ikke Slate regne tilbake til musa.
	const float Width = FMath::Max(FMath::Abs(FMath::Cos(UE_PI * Turn)), 0.02f);
	SetRenderTransform(FSlateRenderTransform(FScale2f(Width, 1.f), FVector2f(0.f, -14.f * Glow)));
	SetRenderOpacity(1.f - Dim.Get());
}

int32 SMenyKort::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Size = Geometry.GetLocalSize();
	const float Fade = Style.GetColorAndOpacityTint().A;
	const int32 Stars = Card.Stars;
	const FLinearColor Wash = Card.Element.IsSet() ? MenyFigurer::GetTint(*Card.Element) : Gold();
	if (Card.bFavourite && GetFace() != EFace::Cover)
	{
		// Mykt gyllent skinn rundt kanten.
		for (const float Wide : { 22.f, 14.f, 7.f }) { DrawBox(Out, Layer, Geometry, FVector2f(-Wide, -Wide), Size + FVector2f(2.f * Wide, 2.f * Wide), Gold(0.13f * Fade)); }
	}
	DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink((Card.bFavourite ? 0.97f : 0.86f) * Fade));
	DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.6f), Wash.CopyWithNewOpacity(((Card.Element.IsSet() ? 0.42f : 0.08f) + 0.2f * Glow) * Fade), Wash.CopyWithNewOpacity(0.f), false);
	for (int32 Side = 0; Side < Card.Pair.Num() && GetFace() != EFace::Cover; ++Side)
	{
		// To halvdeler, en i fargen til hvert element.
		const FLinearColor Tint = MenyFigurer::GetTint(Card.Pair[Side]);
		DrawGradient(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.5f * Side, 0.f), FVector2f(Size.X * 0.5f, Size.Y * 0.6f), Tint.CopyWithNewOpacity((0.4f + 0.2f * Glow) * Fade), Tint.CopyWithNewOpacity(0.f), false);
	}
	// Kort til elementet har fargen til det. Stjernene viser fortsatt sjeldenheten.
	const FLinearColor Edge = Card.Element.IsSet() ? Wash : Stars > 0 ? Rarity(Stars) : Gold();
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
	if (GetFace() == EFace::Cover)
	{
		const FVector2f Center = Size * 0.5f;
		for (const float Radius : { 96.f, 78.f, 34.f }) { DrawDiamondLine(Out, Layer + 3, Geometry, Center, Radius, Gold(0.75f * Fade), 2.f); }
		DrawDiamond(Out, Layer + 3, Geometry, Center, 20.f, Gold(Fade));
	}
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
	DownTime = 0.f;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SMenyKort::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !bDown) { return FReply::Unhandled(); }
	bDown = false;
	// Holdt musa kortet snudd, var det for aa lese og ikke for aa velge.
	if (DownTime < HoldToFlip && Geometry.IsUnderLocation(Event.GetScreenSpacePosition())) { OnPress.ExecuteIfBound(); }
	return FReply::Handled().ReleaseMouseCapture();
}
