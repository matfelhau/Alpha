#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Upgrades/CardPlanStore.h"
#include "../Upgrades/HordeUpgrades.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

using namespace MenyStil;

/** Bryteren for Auto Pick, og kortene under i den rekkefoelgen spilleren vil ha dem. */
class SKortplanListe : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKortplanListe) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* Menu)
	{
		UHordeSelection* Selection = UHordeSelection::Get(Menu);
		const EHordeElement Element = MenyFigurer::GetElement(Selection, MenyFigurer::GetSelected(Menu));
		for (int32 Index = 0; Index < FCardPlan::Num; ++Index) { Cards.Add(UHordeUpgrades::MakeCard(static_cast<EHordeUpgrade>(Index), Element, 0)); }
		Plan = UCardPlanStore::Get().GetPlan();
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width, ListTop + RowStep * FCardPlan::Num); }

	bool HandleKey(const FKey& Key, bool bRepeat)
	{
		const bool bUp = Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;
		const bool bDown = Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;
		if (bUp || bDown)
		{
			Marked = (Marked + (bDown ? 1 : FCardPlan::Num)) % (FCardPlan::Num + 1);
			return true;
		}
		const bool bEarlier = Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder;
		const bool bLater = Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder;
		if (bEarlier || bLater)
		{
			const int32 To = Marked - 1 + (bLater ? 1 : -1);
			if (Marked > 0 && To >= 0 && To < FCardPlan::Num)
			{
				Plan.Move(Marked - 1, To);
				Marked = To + 1;
				Save();
			}
			return true;
		}
		if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
		{
			if (!bRepeat) { Use(Marked); }
			return true;
		}
		return false;
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
		const FVector2f Place = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
		const int32 Row = FindRow(Place.Y);
		if (Row == INDEX_NONE) { return FReply::Handled(); }
		Marked = Row;
		if (Row == 0 || Place.X > StarLeft) { Use(Row); return FReply::Handled(); }
		bDragging = true;
		DragY = Place.Y;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetCursorDelta().IsNearlyZero()) { return FReply::Unhandled(); }
		const float Y = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).Y;
		if (!bDragging)
		{
			const int32 Row = FindRow(Y);
			if (Row != INDEX_NONE) { Marked = Row; }
			return FReply::Unhandled();
		}
		DragY = Y;
		const int32 To = FMath::Clamp(FMath::FloorToInt32((Y - ListTop) / RowStep), 0, FCardPlan::Num - 1);
		Plan.Move(Marked - 1, To);
		Marked = To + 1;
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!bDragging) { return FReply::Unhandled(); }
		bDragging = false;
		Save();
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
	{
		return FCursorReply::Cursor(bDragging ? EMouseCursor::GrabHandClosed : EMouseCursor::Hand);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		const float Fade = Style.GetColorAndOpacityTint().A;
		const RundeTegning::FPen Pen{ Out, Layer, Geometry, Width, ListTop, Fade };
		using RundeTegning::EAlign;
		using RundeTegning::Put;
		const bool bAuto = UCardPlanStore::Get().IsAutoPick();
		DrawRow(Pen, 0.f, Marked == 0);
		Put(Pen, GameText::AutoPick, Heading(27.f, 20), 26.f, 24.f, EAlign::Left, Cream());
		Put(Pen, GameText::AutoPickText, Body(15.f), 26.f, 50.f, EAlign::Left, Cream(0.7f));
		// Bryteren
		const FVector2f Switch(Width - 92.f, 22.f);
		DrawBox(Out, Layer + 2, Geometry, Switch, FVector2f(64.f, 28.f), Gold((bAuto ? 0.55f : 0.18f) * Fade));
		DrawDiamond(Out, Layer + 3, Geometry, Switch + FVector2f(bAuto ? 48.f : 16.f, 14.f), 9.f, bAuto ? Gold(Fade) : Cream(0.6f * Fade));

		Put(Pen, GameText::Favourites(Plan.GetNumFavourites(), FCardPlan::MaxFavourites), Body(16.f, EWeight::SemiBold), Width - 28.f, ListTop - 20.f, EAlign::Right, Gold(0.9f));
		for (int32 Index = 0; Index < FCardPlan::Num; ++Index)
		{
			const EHordeUpgrade Card = Plan.GetOrder()[Index];
			const bool bMarked = Marked == Index + 1;
			const float Top = bMarked && bDragging ? FMath::Clamp(DragY - 0.5f * RowHeight, ListTop, ListTop + RowStep * (FCardPlan::Num - 1)) : ListTop + RowStep * Index;
			const float Middle = Top + 0.5f * RowHeight;
			const RundeTegning::FPen RowPen{ Out, Layer + (bMarked ? 6 : 0), Geometry, Width, ListTop, Fade };
			DrawRow(RowPen, Top, bMarked);
			Put(RowPen, FString::FromInt(Index + 1), Body(24.f, EWeight::SemiBold), 34.f, Middle, EAlign::Center, Gold(bAuto ? 1.f : 0.5f));
			const FMenyKort& Shown = Cards[static_cast<int32>(Card)];
			const FVector2f Icon(98.f, Middle);
			if (Shown.Element.IsSet()) { DrawElement(Out, RowPen.Layer + 2, Geometry, Icon, 28.f, MenyFigurer::GetElementName(*Shown.Element), MenyFigurer::GetTint(*Shown.Element).CopyWithNewOpacity(Fade)); }
			else { DrawUpgrade(Out, RowPen.Layer + 2, Geometry, Icon, 28.f, Shown.Icon, Gold(Fade)); }
			Put(RowPen, Shown.Name, Heading(25.f, 20), 148.f, Middle, EAlign::Left, Cream());
			const bool bFavourite = Plan.IsFavourite(Card);
			DrawStar(Out, RowPen.Layer + 3, Geometry, FVector2f(Width - 92.f, Middle), 14.f, bFavourite ? Gold(Fade) : Cream(0.18f * Fade));
			for (const float Y : { -6.f, 0.f, 6.f }) { DrawBox(Out, RowPen.Layer + 2, Geometry, FVector2f(Width - 46.f, Middle + Y - 1.f), FVector2f(18.f, 2.f), Cream(0.5f * Fade)); }
		}
		return Layer + 12;
	}

private:
	static constexpr float Width = 700.f;
	static constexpr float RowHeight = 70.f;
	static constexpr float RowStep = 78.f;
	static constexpr float ListTop = 124.f;
	/** Til hoeyre for denne er stjernen. */
	static constexpr float StarLeft = Width - 120.f;

	static void DrawRow(const RundeTegning::FPen& Pen, float Top, bool bMarked)
	{
		const FVector2f Size(Width, RowHeight);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Top), Size, Gold((bMarked ? 0.95f : 0.25f) * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(1.5f, Top + 1.5f), Size - FVector2f(3.f, 3.f), Ink(Pen.Fade));
		if (bMarked) { DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Top), Size, Gold(0.28f * Pen.Fade), Gold(0.04f * Pen.Fade), true); }
	}

	/** 0 er bryteren, og 1 og opp er kortene. */
	static int32 FindRow(float Y)
	{
		if (Y < 0.f) { return INDEX_NONE; }
		if (Y < RowHeight) { return 0; }
		const int32 Index = FMath::FloorToInt32((Y - ListTop) / RowStep);
		return Index >= 0 && Index < FCardPlan::Num ? Index + 1 : INDEX_NONE;
	}

	void Use(int32 Row)
	{
		if (Row == 0) { UCardPlanStore::Get().SetAutoPick(!UCardPlanStore::Get().IsAutoPick()); }
		else if (Plan.ToggleFavourite(Plan.GetOrder()[Row - 1])) { Save(); }
	}

	void Save() { UCardPlanStore::Get().SetPlan(Plan); }

	/** Slik de vises, etter nummeret i EHordeUpgrade. */
	TArray<FMenyKort> Cards;
	FCardPlan Plan;
	int32 Marked = 0;
	float DragY = 0.f;
	bool bDragging = false;
};

class SKortplanSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKortplanSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* Menu)
	{
		ChildSlot
		[
			MenyDeler::Frame(*Menu, GameText::CardPlan, SAssignNew(List, SKortplanListe, Menu),
			{
				{ GameText::KeysUpDown, GameText::HintMove },
				{ GameText::KeysOption, GameText::HintReorder },
				{ GameText::KeyEnter, GameText::HintFavourite },
			})
		];
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		return List->HandleKey(Event.GetKey(), Event.IsRepeat()) ? FReply::Handled() : FReply::Unhandled();
	}

private:
	TSharedPtr<SKortplanListe> List;
};

namespace
{
	const TMeldt<FMenySide> CardPlanPage(FMenySide{ .Id = TEXT("card-plan"), .Title = GameText::CardPlan, .In = { EMenyside::Main, EMenyside::Paused }, .Order = 25,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SKortplanSide, &Menu); } });
}
