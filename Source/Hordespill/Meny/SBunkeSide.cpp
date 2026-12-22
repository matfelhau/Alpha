#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Upgrades/CardPlanStore.h"
#include "../Upgrades/HordeUpgrades.h"
#include "InputCoreTypes.h"
#include "KortTegning.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

using namespace MenyStil;

/** Rutene i Your Deck. Kortene som er tatt ut, er moerke med et kryss. */
class SBunkeRuter : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBunkeRuter) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* Menu)
	{
		UHordeSelection* Selection = UHordeSelection::Get(Menu);
		const EHordeElement Element = MenyFigurer::GetElement(Selection, MenyFigurer::GetSelected(Menu));
		Character = Selection ? Selection->GetSelected().Id : FName();
		Cards = FCardDeck::GetCards(Character);
		for (const FDeckCard& Card : Cards) { Shown.Add(Card.IsLeveled() ? UHordeUpgrades::MakeCard(Card.Card, Element, 0) : UHordeUpgrades::MakeSpecialCard(Card.Special)); }
		Deck = UCardPlanStore::Get().GetDeck();
		ReadDeck();
		SetCanTick(true);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(StepX * Columns, StepY * GetRows() + 50.f); }

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override
	{
		SLeafWidget::Tick(Geometry, Time, DeltaSeconds);
		Refused = FMath::Max(0.f, Refused - DeltaSeconds);
	}

	bool HandleKey(const FKey& Key, bool bRepeat)
	{
		const int32 Right = Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right ? 1 : 0;
		const int32 Left = Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left ? 1 : 0;
		const int32 Down = Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down ? 1 : 0;
		const int32 Up = Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up ? 1 : 0;
		if (Right + Left + Down + Up > 0)
		{
			const int32 Next = Marked + Right - Left + Columns * (Down - Up);
			if (Cards.IsValidIndex(Next)) { Marked = Next; }
			return true;
		}
		if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
		{
			if (!bRepeat) { Toggle(); }
			return true;
		}
		return false;
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetCursorDelta().IsNearlyZero()) { return FReply::Unhandled(); }
		const int32 Under = FindCard(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
		if (Under != INDEX_NONE) { Marked = Under; }
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
		const int32 Under = FindCard(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
		if (Under != INDEX_NONE)
		{
			Marked = Under;
			Toggle();
		}
		return FReply::Handled();
	}

	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
	{
		return FCursorReply::Cursor(FindCard(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) != INDEX_NONE ? EMouseCursor::Hand : EMouseCursor::Default);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		const float Fade = Style.GetColorAndOpacityTint().A;
		const FVector2f Size = Geometry.GetLocalSize();
		const RundeTegning::FPen Pen{ Out, Layer + 4, Geometry, Size.X, Size.Y, Fade };
		using RundeTegning::EAlign;
		using RundeTegning::Put;
		// Paa hoeyde med overskriften.
		Put(Pen, GameText::DeckCount(NumIn, Cards.Num()), Body(44.f, EWeight::SemiBold), StepX * Columns - Gap, -72.f, EAlign::Right, Refused > 0.f ? Red() : Gold());
		for (int32 Index = 0; Index < Shown.Num(); ++Index)
		{
			const FVector2f Place(StepX * (Index % Columns), StepY * (Index / Columns));
			const FVector2f Card(StepX - Gap, StepY - Gap);
			const bool bMarked = Index == Marked;
			const float Bright = In[Index] ? 1.f : 0.28f;
			const float Edge = bMarked ? 3.f : 1.5f;
			DrawBox(Out, Layer, Geometry, Place, Card, Gold((bMarked ? 1.f : In[Index] ? 0.85f : 0.3f) * Fade));
			DrawBox(Out, Layer + 1, Geometry, Place + FVector2f(Edge, Edge), Card - FVector2f(2.f * Edge, 2.f * Edge), Ink(Fade));
			DrawGradient(Out, Layer + 2, Geometry, Place + FVector2f(Edge, Edge), FVector2f(Card.X - 2.f * Edge, Card.Y * 0.6f), Gold(((In[Index] ? 0.2f : 0.04f) + (bMarked ? 0.14f : 0.f)) * Fade), Gold(0.f), false);
			KortTegning::DrawCardIcon(RundeTegning::FPen{ Out, Layer + 3, Geometry, Size.X, Size.Y, Fade * Bright }, Shown[Index], Place + Card * 0.5f, 74.f);
			if (!In[Index])
			{
				const FVector2f Cross = Place + FVector2f(Card.X - 26.f, 26.f);
				for (const float Side : { -1.f, 1.f }) { RundeTegning::Stroke(Pen, { Cross + FVector2f(-8.f * Side, -8.f), Cross + FVector2f(8.f * Side, 8.f) }, Red().CopyWithNewOpacity(Fade), 2.5f); }
			}
		}
		// Hva kortet gjoer, eller hvorfor det maa bli.
		const float Bottom = StepY * GetRows() + 22.f;
		if (Refused > 0.f) { Put(Pen, GameText::DeckFull(FCardDeck::MinCards, FCardDeck::MinLeveled), Body(22.f, EWeight::SemiBold), 0.f, Bottom, EAlign::Left, Red()); }
		else if (Shown.IsValidIndex(Marked))
		{
			const float Wide = Put(Pen, Shown[Marked].Name, Heading(27.f, 20), 0.f, Bottom, EAlign::Left, Gold());
			Put(Pen, Shown[Marked].Text, Body(21.f), Wide + 26.f, Bottom + 1.f, EAlign::Left, Cream(0.85f));
		}
		return Layer + 10;
	}

private:
	static constexpr int32 Columns = 6;
	static constexpr float Gap = 26.f;
	static constexpr float StepX = 278.f;
	static constexpr float StepY = 222.f;
	static constexpr float RefuseSeconds = 2.5f;

	static FLinearColor Red() { return FLinearColor(FColor(0xFF, 0x6B, 0x6B)); }
	int32 GetRows() const { return FMath::DivideAndRoundUp(Cards.Num(), Columns); }

	int32 FindCard(const FVector2f& Place) const
	{
		if (Place.X < 0.f || Place.Y < 0.f || Place.X >= StepX * Columns) { return INDEX_NONE; }
		if (FMath::Fmod(Place.X, StepX) > StepX - Gap || FMath::Fmod(Place.Y, StepY) > StepY - Gap) { return INDEX_NONE; }
		const int32 Index = FMath::FloorToInt32(Place.Y / StepY) * Columns + FMath::FloorToInt32(Place.X / StepX);
		return Cards.IsValidIndex(Index) ? Index : INDEX_NONE;
	}

	void Toggle()
	{
		if (!Cards.IsValidIndex(Marked)) { return; }
		if (!Deck.Toggle(Character, Cards[Marked])) { Refused = RefuseSeconds; return; }
		Refused = 0.f;
		UCardPlanStore::Get().SetDeck(Deck);
		ReadDeck();
	}

	void ReadDeck()
	{
		In.Reset();
		for (const FDeckCard& Card : Cards) { In.Add(Deck.IsIn(Character, Card)); }
		NumIn = Deck.GetNumIn(Character);
	}

	FName Character;
	TArray<FDeckCard> Cards;
	/** Slik de vises, i samme rekkefoelge som Cards. */
	TArray<FMenyKort> Shown;
	TArray<bool> In;
	FCardDeck Deck;
	int32 NumIn = 0;
	int32 Marked = 0;
	/** Sekunder igjen av beskjeden om at kortet maa bli. */
	float Refused = 0.f;
};

class SBunkeSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBunkeSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* Menu)
	{
		ChildSlot
		[
			MenyDeler::Frame(*Menu, GameText::YourDeck, SAssignNew(Cards, SBunkeRuter, Menu),
			{
				{ GameText::KeysAll, GameText::HintMove },
				{ GameText::KeyEnter, GameText::HintDeck },
			})
		];
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		return Cards->HandleKey(Event.GetKey(), Event.IsRepeat()) ? FReply::Handled() : FReply::Unhandled();
	}

private:
	TSharedPtr<SBunkeRuter> Cards;
};

namespace
{
	// Bunken gjelder fra neste runde, saa den staar ikke i pausen.
	const TMeldt<FMenySide> DeckPage(FMenySide{ .Id = TEXT("deck"), .Title = GameText::YourDeck, .In = { EMenyside::Main }, .Order = 26,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SBunkeSide, &Menu); } });
}
