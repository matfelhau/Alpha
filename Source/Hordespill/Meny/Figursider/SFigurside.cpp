#include "SFigurside.h"

#include "InputCoreTypes.h"
#include "../RundeTegning.h"

namespace
{
	/** Kortere enn dette er et trykk og ikke et drag. */
	constexpr float ClickReach = 8.f;
}

void SFigurside::Construct(const FArguments& Args, const TSharedRef<FFigurside>& InPage)
{
	Page = InPage;
	Stage = Args._Stage;
	SetCanTick(true);
	Page->Open();
}

FVector2f SFigurside::GetPlace(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) - (FVector2f(Geometry.GetLocalSize()) - Stage) * 0.5f;
}

TOptional<FSidefelt> SFigurside::FindField(const FVector2f& Place) const
{
	const TArray<FSidefelt> Fields = Page->GetFields();
	const FSidefelt* Field = Page->FindField(Fields, Place);
	return Field ? TOptional<FSidefelt>(*Field) : TOptional<FSidefelt>();
}

void SFigurside::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SLeafWidget::Tick(Geometry, Time, DeltaSeconds);
	Page->Tick(FMath::Min(DeltaSeconds, 0.1f));
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 SFigurside::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FVector2f Size = FVector2f(Geometry.GetLocalSize());
	const float Fade = Style.GetColorAndOpacityTint().A;
	Page->DrawBehind(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade });
	const FGeometry Inner = Geometry.MakeChild(Stage, FSlateLayoutTransform((Size - Stage) * 0.5f));
	Page->Draw(RundeTegning::FPen{ Out, Layer + 8, Inner, Stage.X, Stage.Y, Fade });
	return Layer + 70;
}

TOptional<ESidetast> SFigurside::FindKey(const FKey& Key)
{
	if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { return ESidetast::Left; }
	if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { return ESidetast::Right; }
	if (Key == EKeys::W || Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { return ESidetast::Up; }
	if (Key == EKeys::S || Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { return ESidetast::Down; }
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) { return ESidetast::Previous; }
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) { return ESidetast::Next; }
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { return ESidetast::Confirm; }
	if (Key == EKeys::One || Key == EKeys::NumPadOne || Key == EKeys::Gamepad_LeftTrigger) { return ESidetast::One; }
	if (Key == EKeys::Two || Key == EKeys::NumPadTwo || Key == EKeys::Gamepad_RightTrigger) { return ESidetast::Two; }
	if (Key == EKeys::B || Key == EKeys::Gamepad_FaceButton_Top) { return ESidetast::Boon; }
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { return ESidetast::Back; }
	return {};
}

FReply SFigurside::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const TOptional<ESidetast> Key = FindKey(Event.GetKey());
	if (!Key.IsSet()) { return FReply::Unhandled(); }
	const TSharedPtr<FFigurside> Alive = Page;
	const bool bMoves = Key.GetValue() <= ESidetast::Right;
	if (Event.IsRepeat() && !bMoves) { return FReply::Handled(); }
	return Alive->Key(Key.GetValue()) ? FReply::Handled() : FReply::Unhandled();
}

FReply SFigurside::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	LastPlace = GetPlace(Geometry, Event);
	Down = FindField(LastPlace);
	Moved = 0.f;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SFigurside::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !HasMouseCapture()) { return FReply::Unhandled(); }
	const TOptional<FSidefelt> Field = FindField(GetPlace(Geometry, Event));
	const TOptional<FSidefelt> Start = Down;
	Down.Reset();
	// Trykket kan lukke siden, saa den holdes i live til svaret er gitt.
	const TSharedPtr<FFigurside> Alive = Page;
	if (Moved < ClickReach && Start.IsSet() && Field.IsSet() && Field->Is(Start->Action, Start->Index)) { Alive->Press(Field.GetValue()); }
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SFigurside::OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton && !FindField(GetPlace(Geometry, Event)).IsSet())
	{
		Page->DoublePress();
		return FReply::Handled();
	}
	// Raske trykk paa en knapp er bare flere trykk.
	return OnMouseButtonDown(Geometry, Event);
}

FReply SFigurside::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2f Place = GetPlace(Geometry, Event);
	Page->SetHover(FindField(Place));
	if (!HasMouseCapture()) { return FReply::Unhandled(); }
	const FVector2f Delta = Place - LastPlace;
	LastPlace = Place;
	Moved += Delta.Size();
	if (!Down.IsSet() || Moved >= ClickReach) { Page->Drag(Delta); }
	return FReply::Handled();
}

FReply SFigurside::OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Page->Scroll(Event.GetWheelDelta());
	return FReply::Handled();
}

void SFigurside::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	Page->SetHover({});
}

FCursorReply SFigurside::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return FindField(GetPlace(Geometry, Event)).IsSet() ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}
