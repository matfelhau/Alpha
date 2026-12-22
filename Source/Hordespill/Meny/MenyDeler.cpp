#include "MenyDeler.h"

#include "../GameText.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyStil.h"
#include "SMenyTegning.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace MenyDeler
{
	FText T(const FString& Line) { return FText::FromString(Line); }

	TSharedRef<STextBlock> Text(const FString& Line, const FSlateFontInfo& Font, const FLinearColor& Tint)
	{
		return SNew(STextBlock).Text(T(Line)).Font(Scaled(Font)).ColorAndOpacity(Tint).ShadowOffset(FVector2D(0.0, 1.5)).ShadowColorAndOpacity(Ink(0.55f * Tint.A));
	}

	TSharedRef<SWidget> Rule(float Width, bool bCentered)
	{
		return SNew(SMenyTegning).Size(FVector2D(Width, 20.0)).Draw([bCentered](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const float Y = Size.Y * 0.5f;
			if (bCentered)
			{
				const float Half = Size.X * 0.5f;
				DrawGradient(Out, Layer, Geometry, FVector2f(0.f, Y - 0.75f), FVector2f(Half - 18.f, 1.5f), Gold(0.f), Gold(0.9f * Fade), true);
				DrawGradient(Out, Layer, Geometry, FVector2f(Half + 18.f, Y - 0.75f), FVector2f(Half - 18.f, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
				DrawDiamond(Out, Layer + 1, Geometry, FVector2f(Half, Y), 5.f, Gold(Fade));
				DrawDiamondLine(Out, Layer + 1, Geometry, FVector2f(Half, Y), 10.f, Gold(0.8f * Fade), 1.2f);
				return;
			}
			DrawDiamond(Out, Layer + 1, Geometry, FVector2f(6.f, Y), 5.f, Gold(Fade));
			DrawGradient(Out, Layer, Geometry, FVector2f(18.f, Y - 0.75f), FVector2f(Size.X - 18.f, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
		});
	}

	TSharedRef<SWidget> Veil(float Left, float Right, float Bottom, float Everywhere, float Top)
	{
		return SNew(SMenyTegning).Draw([=](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			if (Everywhere > 0.f) { DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(Everywhere * Fade)); }
			if (Left > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X * 0.48f, Size.Y), Ink(Left * Fade), Ink(0.f), true); }
			if (Right > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.5f, 0.f), FVector2f(Size.X * 0.32f, Size.Y), Ink(0.f), Ink(Right * Fade), true); DrawBox(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.82f, 0.f), FVector2f(Size.X * 0.18f, Size.Y), Ink(Right * Fade)); }
			if (Top > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.38f), Ink(Top * Fade), Ink(0.f), false); }
			if (Bottom > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y * 0.62f), FVector2f(Size.X, Size.Y * 0.38f), Ink(0.f), Ink(Bottom * Fade), false); }
		});
	}

	TSharedRef<SWidget> ReadingVeil()
	{
		return SNew(SMenyTegning).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			constexpr float Solid = 940.f;
			constexpr float Soft = 320.f;
			const float High = Geometry.GetLocalSize().Y;
			DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, FVector2f(Solid, High), Ink(0.8f * Fade));
			DrawGradient(Out, Layer, Geometry, FVector2f(Solid, 0.f), FVector2f(Soft, High), Ink(0.8f * Fade), Ink(0.f), true);
		});
	}

	TSharedRef<SWidget> Hint(const TCHAR* Key, const TCHAR* Meaning)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Key, Body(15.f, EWeight::SemiBold, 40), Gold()) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(9.f, 0.f, 34.f, 0.f) [ Text(Meaning, Body(15.f), Cream(0.85f)) ];
	}

	TSharedRef<SWidget> TabLabel(const FString& Name, TFunction<bool()> IsShown, TFunction<void()> OnPress)
	{
		const TSharedRef<STextBlock> Label = Text(Name, Body(19.f, EWeight::Medium), Cream());
		Label->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([IsShown] { return FSlateColor(IsShown() ? Gold() : Cream(0.7f)); }));
		return Clickable(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 4.f) [ Label ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SMenyTegning).Size(FVector2D(1.0, 14.0)).Draw([IsShown](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					if (!IsShown()) { return; }
					const FVector2f Size = Geometry.GetLocalSize();
					const FVector2f Middle = Size * 0.5f;
					DrawGradient(Out, Layer, Geometry, FVector2f(0.f, Middle.Y - 0.75f), FVector2f(Middle.X, 1.5f), Gold(0.f), Gold(0.9f * Fade), true);
					DrawGradient(Out, Layer, Geometry, FVector2f(Middle.X, Middle.Y - 0.75f), FVector2f(Middle.X, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
					DrawDiamond(Out, Layer + 1, Geometry, Middle, 5.f, Gold(Fade));
				})
			],
			MoveTemp(OnPress));
	}

	TSharedRef<SWidget> Clickable(const TSharedRef<SWidget>& Content, TFunction<void()> OnPress)
	{
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
			.Padding(0.f)
			.Cursor(EMouseCursor::Hand)
			.OnMouseButtonDown_Lambda([OnPress](const FGeometry&, const FPointerEvent& Event)
			{
				if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
				OnPress();
				return FReply::Handled();
			})
			[ Content ];
	}

	TSharedRef<SWidget> Frame(AMenyActor& Menu, const FString& Title, const TSharedRef<SWidget>& Content, const TArray<FHint>& Hints)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (const FHint& Each : Hints) { Row->AddSlot().AutoWidth() [ Hint(Each.Key, Each.Meaning) ]; }
		Row->AddSlot().AutoWidth()
		[
			Clickable(Hint(GameText::KeyEscape, GameText::Back), [Owner = TWeakObjectPtr<AMenyActor>(&Menu)] { if (Owner.IsValid()) { Owner->Back(); } })
		];
		return SNew(SOverlay)
			+ SOverlay::Slot() [ Veil(0.9f, 0.f, 0.35f, 0.35f) ]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ Text(Title, Heading(48.f, 60), Cream()) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 26.f) [ Rule(700.f, false) ]
				+ SVerticalBox::Slot().AutoHeight() [ Content ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f) [ Row ];
	}
}
