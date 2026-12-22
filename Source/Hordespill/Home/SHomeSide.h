#pragma once

#include "CoreMinimal.h"
#include "../Meny/RundeTegning.h"
#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

/** Ytterst paa en side, saa den faar tastene fra menyen. */
class SHomeSide : public SCompoundWidget
{
public:
	/** true naar tasten er brukt. */
	using FKeys = TFunction<bool(const FKeyEvent&)>;

	SLATE_BEGIN_ARGS(SHomeSide) {}
		SLATE_ARGUMENT(FKeys, Keys)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Keys = Args._Keys;
		ChildSlot [ Args._Content.Widget ];
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override { return Keys && Keys(Event) ? FReply::Handled() : FReply::Unhandled(); }

private:
	FKeys Keys;
};

/** En flate som tegnes av en funksjon og kan klikkes paa. Tar aldri tastaturet. */
class SHomeFlate : public SLeafWidget
{
public:
	using FDraw = TFunction<void(const RundeTegning::FPen&)>;
	/** Nummeret paa det som ligger der, eller INDEX_NONE. */
	using FFind = TFunction<int32(const FVector2f&)>;
	using FPress = TFunction<void(int32)>;

	SLATE_BEGIN_ARGS(SHomeFlate) : _Size(FVector2D::ZeroVector) {}
		SLATE_ARGUMENT(FVector2D, Size)
		SLATE_ARGUMENT(FDraw, Draw)
		SLATE_ARGUMENT(FFind, Find)
		SLATE_ARGUMENT(FPress, Press)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Size = Args._Size;
		Draw = Args._Draw;
		Find = Args._Find;
		Press = Args._Press;
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return Size; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		const FVector2f Whole(Geometry.GetLocalSize());
		if (Draw) { Draw(RundeTegning::FPen{ Out, Layer, Geometry, Whole.X, Whole.Y, Style.GetColorAndOpacityTint().A }); }
		return Layer + 10;
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		const int32 Hit = Event.GetEffectingButton() == EKeys::LeftMouseButton ? FindUnder(Geometry, Event) : INDEX_NONE;
		if (Hit != INDEX_NONE && Press) { Press(Hit); }
		// SMenyRot tar resten, saa menyen beholder tastaturet.
		return FReply::Unhandled();
	}

	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
	{
		return FindUnder(Geometry, Event) != INDEX_NONE ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
	}

private:
	int32 FindUnder(const FGeometry& Geometry, const FPointerEvent& Event) const { return Find ? Find(FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()))) : INDEX_NONE; }

	FVector2D Size = FVector2D::ZeroVector;
	FDraw Draw;
	FFind Find;
	FPress Press;
};

/** Tastene sidene deler. */
namespace HomeKeys
{
	inline bool IsAny(const FKey& Key, std::initializer_list<FKey> Keys)
	{
		for (const FKey& Each : Keys) { if (Key == Each) { return true; } }
		return false;
	}
	inline bool IsUp(const FKey& Key) { return IsAny(Key, { EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up }); }
	inline bool IsDown(const FKey& Key) { return IsAny(Key, { EKeys::S, EKeys::Down, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down }); }
	inline bool IsLeft(const FKey& Key) { return IsAny(Key, { EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left }); }
	inline bool IsRight(const FKey& Key) { return IsAny(Key, { EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right }); }
	inline bool IsConfirm(const FKey& Key) { return IsAny(Key, { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }); }
}
