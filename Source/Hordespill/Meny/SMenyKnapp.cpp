#include "SMenyKnapp.h"

#include "../Home/MainPlaces.h"
#include "MenyStil.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Luften til hoeyre for den lille teksten. */
	constexpr float NoteRoom = 24.f;
}

void SMenyKnapp::Construct(const FArguments& Args)
{
	Usable = Args._Usable;
	Marked = Args._Marked;
	OnMark = Args._OnMark;
	OnPress = Args._OnPress;
	bCentered = Args._Centered;
	bLead = Args._Lead;
	if (Args._Large) { Inset = MainPlaces::TextAt; }
	SetCanTick(true);

	const TSharedRef<STextBlock> Label = SNew(STextBlock)
		.Text(Args._Text)
		.Font(MenyStil::Scaled(bCentered ? MenyStil::Body(Args._Size, MenyStil::EWeight::SemiBold, 80) : MenyStil::Heading(Args._Size, 30)))
		.ColorAndOpacity(this, &SMenyKnapp::GetTextColor);
	Name = Label;
	const float NoteSize = bLead ? 20.f : 14.f;
	const TSharedRef<STextBlock> Note = SNew(STextBlock)
		.Text(Args._Note)
		.Font(MenyStil::Scaled(MenyStil::Body(NoteSize, MenyStil::EWeight::Medium, 40)))
		.ColorAndOpacity(MenyStil::Cream(bLead ? 0.95f : Args._Large ? 0.8f : 0.6f));
	Side = Note;
	if (Args._Large)
	{
		for (const TSharedRef<STextBlock>& Block : { Label, Note })
		{
			Block->SetShadowOffset(FVector2D(0.0, 2.0));
			Block->SetShadowColorAndOpacity(MenyStil::Ink(0.6f));
		}
	}
	if (bCentered)
	{
		ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(28.f, 0.f) [ Label ];
		return;
	}
	ChildSlot.VAlign(VAlign_Center)
	[
		SNew(SBox)
		.Padding_Lambda([this] { return FMargin(Inset + 10.f * Glow, 0.f, NoteRoom, 0.f); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Label ]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
			[ Note ]
		]
	];
}

float SMenyKnapp::GetTextEnd() const
{
	return Inset + 10.f * Glow + (Name ? static_cast<float>(Name->GetDesiredSize().X) : 0.f);
}

float SMenyKnapp::GetNoteStart(float Width) const
{
	return Width - NoteRoom - (Side ? static_cast<float>(Side->GetDesiredSize().X) : 0.f);
}

FSlateColor SMenyKnapp::GetTextColor() const
{
	if (!Usable.Get()) { return MenyStil::Cream(bCentered ? 0.75f : 0.38f); }
	if (bLead) { return MenyStil::Gold(); }
	return bCentered ? MenyStil::Ink() : FMath::Lerp(MenyStil::Cream(0.88f), MenyStil::Gold(), Glow);
}

void SMenyKnapp::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	Glow = FMath::Lerp(Glow, IsLit() ? 1.f : 0.f, 1.f - FMath::Exp(-16.f * DeltaSeconds));
}

int32 SMenyKnapp::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace MenyStil;
	const FVector2f Size = Geometry.GetLocalSize();
	// Foreldrenes toning gjelder ogsaa det som tegnes her.
	const float Fade = Style.GetColorAndOpacityTint().A;
	if (bCentered)
	{
		const float Strength = Usable.Get() ? 1.f : 0.22f;
		const FLinearColor Face = FMath::Lerp(Gold(), Cream(), Glow);
		DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Face.CopyWithNewOpacity(0.95f * Strength * Fade));
		// Tynn kant utenfor, med en ruter i hver ende.
		const FLinearColor Line = Gold((0.35f + 0.65f * Glow) * Strength * Fade);
		const float Gap = 5.f + 2.f * Glow;
		DrawBox(Out, Layer, Geometry, FVector2f(0.f, -Gap), FVector2f(Size.X, 1.5f), Line);
		DrawBox(Out, Layer, Geometry, FVector2f(0.f, Size.Y + Gap - 1.5f), FVector2f(Size.X, 1.5f), Line);
		DrawDiamond(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y * 0.5f), 7.f, Face.CopyWithNewOpacity(Strength * Fade));
		DrawDiamond(Out, Layer + 1, Geometry, FVector2f(Size.X, Size.Y * 0.5f), 7.f, Face.CopyWithNewOpacity(Strength * Fade));
	}
	else
	{
		// Det viktigste valget lyser svakt ogsaa naar et annet er markert.
		const float Shine = bLead ? 0.4f + 0.6f * Glow : Glow;
		const float Scale = bLead ? 1.6f : 1.f;
		if (Shine > 0.01f)
		{
			const float Reach = Size.X * (0.7f + 0.3f * Shine);
			DrawGradient(Out, Layer, Geometry, FVector2f(18.f, 0.f), FVector2f(Reach - 18.f, Size.Y), Gold((bLead ? 0.42f : 0.30f) * Shine * Fade), Gold(0.f), true);
			DrawGradient(Out, Layer, Geometry, FVector2f(18.f, 0.f), FVector2f(Reach - 18.f, 1.5f), Gold(0.9f * Shine * Fade), Gold(0.f), true);
			DrawGradient(Out, Layer, Geometry, FVector2f(18.f, Size.Y - 1.5f), FVector2f(Reach - 18.f, 1.5f), Gold(0.9f * Shine * Fade), Gold(0.f), true);
			DrawDiamond(Out, Layer + 1, Geometry, FVector2f(18.f, Size.Y * 0.5f), 7.f * Scale * Glow, Gold(Fade));
		}
		DrawDiamondLine(Out, Layer + 1, Geometry, FVector2f(18.f, Size.Y * 0.5f), (7.f + 6.f * Glow) * Scale, Gold((Usable.Get() ? 0.55f : 0.2f) * Fade), 1.2f);
	}
	return SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 2, Style, bParentEnabled);
}

FReply SMenyKnapp::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Bare ekte bevegelse markerer, ellers stjeler en musepeker som ligger stille markeringen fra tastene.
	if (!Event.GetCursorDelta().IsNearlyZero()) { OnMark.ExecuteIfBound(); }
	return FReply::Unhandled();
}

FReply SMenyKnapp::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Usable.Get()) { return FReply::Unhandled(); }
	bDown = true;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SMenyKnapp::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !bDown) { return FReply::Unhandled(); }
	bDown = false;
	if (Geometry.IsUnderLocation(Event.GetScreenSpacePosition())) { OnPress.ExecuteIfBound(); }
	return FReply::Handled().ReleaseMouseCapture();
}

FCursorReply SMenyKnapp::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return FCursorReply::Cursor(Usable.Get() ? EMouseCursor::Hand : EMouseCursor::Default);
}
