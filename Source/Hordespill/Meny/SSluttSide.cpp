#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../Shop/HordeProgress.h"
#include "Framework/Application/SlateApplication.h"
#include "HoldSim.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"
#include "ValutaDeler.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"

using namespace MenyStil;

namespace
{
	const FName EndRunId(TEXT("end-run"));
}

/** End the run: spoerringen fra pausen. Knappen til hoeyre maa holdes inne, og Keep playing er alltid markert foerst. */
class SSluttSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSluttSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner)
	{
		Owner = InOwner;
		const AHordeGameMode* GameMode = AHordeGameMode::Get(InOwner);
		const int32 Reward = GameMode ? GameMode->GetReward() : 0;
		const TSharedRef<SHorizontalBox> Earned = SNew(SHorizontalBox);
		if (Reward > 0)
		{
			Earned->AddSlot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("starlight_80"), 80.f) ];
			Earned->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(20.f, 0.f, 0.f, 0.f) [ MenyDeler::Text(GameText::Reward(Reward), Heading(42.f, 20), Gold()) ];
		}
		const UHordeProgress* Progress = UHordeProgress::Get(InOwner);
		if (Progress && Progress->GetRunBonus() > 0)
		{
			Earned->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(28.f, 0.f, 0.f, 0.f) [ MenyDeler::Text(GameText::QuestReward(Progress->GetRunBonus()), Body(21.f), Gold()) ];
		}
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					const FVector2f Size = Geometry.GetLocalSize();
					Draw(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade });
				})
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(Width).HeightOverride(Height)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 54.f, 0.f, 0.f) [ MenyDeler::Text(GameText::Run::EndAsk, Heading(48.f, 40), Cream()) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f) [ MenyDeler::Text(GameText::Run::EndKeep, Body(21.f), Cream(0.85f)) ]
					+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 0.f, 0.f, ButtonHeight + Edge) [ Earned ]
				]
			]
		];
	}

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override
	{
		SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
		// Tasten kan slippes mens et annet vindu har tastaturet.
		if (!FSlateApplication::Get().IsActive()) { Choice.Release(); }
		if (!Choice.Tick(FMath::Min(DeltaSeconds, 0.1f)) || !Owner.IsValid()) { return; }
		if (AHordeGameMode* GameMode = AHordeGameMode::Get(Owner.Get())) { GameMode->EndRunEarly(); }
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		const FKey Key = Event.GetKey();
		const bool bBefore = Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
		const bool bAfter = Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
		if (bBefore || bAfter)
		{
			Choice.Mark(bAfter);
			return FReply::Handled();
		}
		if (!IsConfirm(Key)) { return FReply::Unhandled(); }
		// Enter som ble holdt inne da siden aapnet seg, teller ikke.
		if (Event.IsRepeat()) { return FReply::Handled(); }
		if (Choice.IsEnd()) { Choice.Press(); }
		else if (Owner.IsValid()) { Owner->Back(); }
		return FReply::Handled();
	}

	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		if (!IsConfirm(Event.GetKey())) { return FReply::Unhandled(); }
		Choice.Release();
		return FReply::Handled();
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		const int32 Button = FindButton(Geometry, Event);
		if (Button != INDEX_NONE) { Choice.Mark(Button == 1); }
		if (Button != 1 && HasMouseCapture()) { Choice.Release(); }
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		const int32 Button = FindButton(Geometry, Event);
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton || Button == INDEX_NONE) { return FReply::Unhandled(); }
		if (Button == 0)
		{
			if (Owner.IsValid()) { Owner->Back(); }
			return FReply::Handled();
		}
		Choice.Mark(true);
		Choice.Press();
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !HasMouseCapture()) { return FReply::Unhandled(); }
		Choice.Release();
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override { Choice.Release(); }

private:
	static constexpr float Width = 1100.f;
	static constexpr float Height = 700.f;
	static constexpr float ButtonWidth = 440.f;
	static constexpr float ButtonHeight = 110.f;
	static constexpr float Edge = 80.f;

	static bool IsConfirm(const FKey& Key) { return Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom; }

	/** Hjoernet til knappen: 0 er Keep playing, 1 er den som avslutter. */
	static FVector2f GetCorner(const FVector2f& Size, int32 Button)
	{
		const FVector2f Card = (Size - FVector2f(Width, Height)) * 0.5f;
		return Card + FVector2f(Button == 0 ? Edge : Width - Edge - ButtonWidth, Height - Edge - ButtonHeight);
	}

	static int32 FindButton(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
		for (int32 Button = 0; Button < 2; ++Button)
		{
			const FVector2f Inside = Place - GetCorner(FVector2f(Geometry.GetLocalSize()), Button);
			if (Inside.X >= 0.f && Inside.Y >= 0.f && Inside.X <= ButtonWidth && Inside.Y <= ButtonHeight) { return Button; }
		}
		return INDEX_NONE;
	}

	static void DrawFrame(const RundeTegning::FPen& Pen, const FVector2f& Corner, const FVector2f& Size, const FLinearColor& Tint, float Thickness)
	{
		RundeTegning::Stroke(Pen, { Corner, Corner + FVector2f(Size.X, 0.f), Corner + Size, Corner + FVector2f(0.f, Size.Y), Corner }, Tint, Thickness);
	}

	void Draw(const RundeTegning::FPen& Pen) const
	{
		const FVector2f Size(Pen.W, Pen.H);
		const FVector2f Card = (Size - FVector2f(Width, Height)) * 0.5f;
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, Size, Ink(0.55f * Pen.Fade));
		RundeTegning::FPen Front = Pen;
		Front.Layer = Pen.Layer + 1;
		DrawBox(Pen.Out, Front.Layer, Pen.Geometry, Card, FVector2f(Width, Height), Ink(0.95f * Pen.Fade));
		DrawGradient(Pen.Out, Front.Layer, Pen.Geometry, Card, FVector2f(Width, Height * 0.6f), Gold(0.16f * Pen.Fade), Gold(0.f), false);
		DrawFrame(Front, Card, FVector2f(Width, Height), Gold(0.9f * Pen.Fade), 2.f);

		const TCHAR* const Names[] = { GameText::Run::KeepPlaying, GameText::Run::HoldToEnd };
		const FVector2f Button(ButtonWidth, ButtonHeight);
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const bool bLit = Choice.IsEnd() == (Index == 1);
			const FVector2f Corner = GetCorner(Size, Index);
			if (bLit) { DrawGradient(Pen.Out, Front.Layer + 1, Pen.Geometry, Corner, Button, Gold(0.45f * Pen.Fade), Gold(0.12f * Pen.Fade), true); }
			RundeTegning::FPen Top = Front;
			Top.Layer = Front.Layer + 2;
			DrawFrame(Top, Corner, Button, Gold((bLit ? 1.f : 0.35f) * Pen.Fade), bLit ? 2.f : 1.f);
			if (Index == 1 && Choice.GetShare() > 0.f) { DrawBox(Pen.Out, Top.Layer, Pen.Geometry, Corner + FVector2f(0.f, ButtonHeight - 10.f), FVector2f(ButtonWidth * Choice.GetShare(), 10.f), Gold(Pen.Fade)); }
			RundeTegning::Put(Top, Names[Index], Heading(25.f, 30), Corner.X + ButtonWidth * 0.5f, Corner.Y + ButtonHeight * 0.5f, RundeTegning::EAlign::Center, Cream(Pen.Fade));
		}
	}

	TWeakObjectPtr<AMenyActor> Owner;
	FSluttValg Choice;
};

namespace
{
	const TMeldt<FMenySide> EndRunPage(FMenySide{ .Id = EndRunId, .Title = GameText::Run::End, .In = { EMenyside::Paused }, .Order = 35,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SSluttSide, &Menu); } });

	const TMeldt<FMenyBilde> EndRunPhoto(FMenyBilde{ .Id = TEXT("08_paused_end"), .After = TEXT("08_paused"), .Wait = 1.5f, .Before = [](AMenyActor& Menu) { Menu.OpenPage(EndRunId); return true; } });
}
