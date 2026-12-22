#include "SMenyKortvalg.h"

#include "../GameText.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyStil.h"
#include "RundeTegning.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace
{
	constexpr float ChoiceWidth = 304.f;
	constexpr float ChoiceHeight = 64.f;
	constexpr float ChoiceStep = ChoiceWidth + 24.f;
	constexpr int32 NumChoices = static_cast<int32>(EKortvalg::Count);

	struct FChoiceLook
	{
		const TCHAR* Key;
		const TCHAR* Icon;
		const TCHAR* Name;
	};
	const FChoiceLook Looks[NumChoices] = {
		{ TEXT("R"), TEXT("Reroll"), GameText::Reroll },
		{ TEXT("B"), TEXT("Banish"), GameText::Banish },
		{ TEXT("H"), TEXT("Hold"), GameText::Hold },
	};

	/** Linja under navnet: hva valget gjoer med det markerte kortet. */
	FString GetNote(EKortvalg Choice, const FMenyKortvalg& View, const FMenyKort* Card)
	{
		switch (Choice)
		{
		case EKortvalg::Reroll: return GameText::RerollNote;
		case EKortvalg::Banish: return Card && Card->bLeveled ? GameText::BanishNote(Card->Name) : FString(GameText::CannotBanish);
		default: return !View.Held.IsEmpty() ? GameText::HeldNote(View.Held) : Card && Card->bLeveled ? FString(GameText::HoldNote) : FString(GameText::CannotHold);
		}
	}
}

void SMenyKortvalg::Construct(const FArguments& Args)
{
	OnRead = Args._OnRead;
	OnReadCard = Args._OnReadCard;
	OnPress = Args._OnPress;
}

FVector2D SMenyKortvalg::ComputeDesiredSize(float) const
{
	return FVector2D(ChoiceStep * (NumChoices - 1) + ChoiceWidth, ChoiceHeight);
}

int32 SMenyKortvalg::FindButton(const FVector2f& Place)
{
	if (Place.X < 0.f || Place.Y < 0.f || Place.Y > ChoiceHeight) { return INDEX_NONE; }
	const int32 Index = FMath::FloorToInt32(Place.X / ChoiceStep);
	return Index < NumChoices && Place.X - Index * ChoiceStep <= ChoiceWidth ? Index : INDEX_NONE;
}

int32 SMenyKortvalg::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	if (!OnRead.IsBound()) { return Layer; }
	const FMenyKortvalg View = OnRead.Execute();
	const FMenyKort* Card = OnReadCard.IsBound() ? OnReadCard.Execute() : nullptr;
	const FVector2f Size = FVector2f(Geometry.GetLocalSize());
	const float Fade = Style.GetColorAndOpacityTint().A;
	for (int32 Index = 0; Index < NumChoices; ++Index)
	{
		const EKortvalg Choice = static_cast<EKortvalg>(Index);
		const FChoiceLook& Look = Looks[Index];
		const bool bCan = View.CanUse(Choice, Card);
		const FPen Pen{ Out, Layer + 2, Geometry, Size.X, Size.Y, Fade * (bCan ? 1.f : 0.45f) };
		const float Left = Index * ChoiceStep;
		DrawBox(Out, Layer, Geometry, FVector2f(Left, 0.f), FVector2f(ChoiceWidth, ChoiceHeight), Ink(0.86f * Fade));
		const FLinearColor Line = Gold(0.55f * Pen.Fade);
		DrawBox(Out, Layer + 1, Geometry, FVector2f(Left, 0.f), FVector2f(ChoiceWidth, 1.5f), Line);
		DrawBox(Out, Layer + 1, Geometry, FVector2f(Left, ChoiceHeight - 1.5f), FVector2f(ChoiceWidth, 1.5f), Line);
		DrawBox(Out, Layer + 1, Geometry, FVector2f(Left, 0.f), FVector2f(1.5f, ChoiceHeight), Line);
		DrawBox(Out, Layer + 1, Geometry, FVector2f(Left + ChoiceWidth - 1.5f, 0.f), FVector2f(1.5f, ChoiceHeight), Line);
		const float Middle = ChoiceHeight * 0.5f;
		Put(Pen, Look.Key, Body(20.f, EWeight::SemiBold), Left + 22.f, Middle, EAlign::Center, Gold());
		DrawIcon(Pen, Look.Icon, FVector2f(Left + 54.f, Middle), 13.f, Gold(Pen.Fade), 2.f);
		Put(Pen, Look.Name, Heading(23.f, 20), Left + 82.f, 21.f, EAlign::Left, Cream());
		Put(Pen, GetNote(Choice, View, Card), Body(16.f), Left + 82.f, 45.f, EAlign::Left, Cream(0.75f));
		Put(Pen, FString::FromInt(View.GetLeft(Choice)), Body(23.f, EWeight::SemiBold), Left + ChoiceWidth - 24.f, Middle, EAlign::Center, Gold());
	}
	return Layer + 6;
}

FReply SMenyKortvalg::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const int32 Index = FindButton(FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())));
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton && Index != INDEX_NONE) { OnPress.ExecuteIfBound(static_cast<EKortvalg>(Index)); }
	// SMenyRot tar resten, saa menyen beholder tastaturet.
	return FReply::Unhandled();
}

FCursorReply SMenyKortvalg::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return FindButton(FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()))) != INDEX_NONE ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}
