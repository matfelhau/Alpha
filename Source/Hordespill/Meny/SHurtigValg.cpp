#include "../GameText.h"
#include "Containers/Ticker.h"
#include "HurtigValg.h"
#include "InnstillingLagring.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "SMenySkyver.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	/** Mellom listen til venstre og build-panelet til hoeyre. */
	constexpr float PanelLeft = 636.f;
	constexpr float PanelWidth = 390.f;
	constexpr float PanelEdge = 28.f;

	/** Alt gjelder med en gang. Filen skrives foerst naar spilleren har sluppet skyveren, ogsaa om pausen er lukket. */
	void SaveSoon()
	{
		static FTSTicker::FDelegateHandle Waiting;
		if (Waiting.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(Waiting); }
		Waiting = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
		{
			Waiting.Reset();
			if (UInnstillingLagring* Storage = UInnstillingLagring::Get()) { Storage->SaveSettings(); }
			return false;
		}), 0.4f);
	}

	const TCHAR* GetRowName(int32 Index)
	{
		switch (FHurtigValg::GetRow(Index))
		{
		case EMenyinnstilling::Music: return GameText::MusicVolume;
		case EMenyinnstilling::Effects: return GameText::Run::Sound;
		case EMenyinnstilling::ScreenShake: return GameText::ScreenShake;
		default: return GameText::DamageNumbers;
		}
	}
}

/** Quick settings ved siden av listen i pausen. D eller hoeyre gaar inn, og Esc gaar tilbake til listen. */
class SHurtigValg : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHurtigValg) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		// Listen under skal fortsatt kunne klikkes.
		SetVisibility(EVisibility::SelfHitTestInvisible);
		if (const UInnstillingLagring* Storage = UInnstillingLagring::Get()) { Settings = Storage->Read(); }
		else { return; }

		const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		Rows->AddSlot().AutoHeight().Padding(PanelEdge, 24.f, PanelEdge, 12.f) [ MenyDeler::Text(GameText::Run::QuickSettings, Heading(27.f, 30), Gold()) ];
		for (int32 Index = 0; Index < FHurtigValg::NumRows; ++Index) { Rows->AddSlot().AutoHeight() [ BuildRow(Index) ]; }
		Rows->AddSlot().AutoHeight().Padding(PanelEdge, 14.f, 0.f, 20.f) [ BuildHints() ];
		ChildSlot.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(PanelLeft, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(PanelWidth)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
					{
						const FVector2f Size = Geometry.GetLocalSize();
						const float Line = Choice.IsInside() ? 2.f : 1.f;
						DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Gold((Choice.IsInside() ? 0.9f : 0.4f) * Fade));
						DrawBox(Out, Layer + 1, Geometry, FVector2f(Line, Line), Size - FVector2f(2.f * Line, 2.f * Line), Ink(Fade));
					})
				]
				+ SOverlay::Slot() [ Rows ]
			]
		];
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		const FKey Key = Event.GetKey();
		const bool bLess = Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
		const bool bMore = Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
		if (!Choice.IsInside())
		{
			if (!bMore || !UInnstillingLagring::Get()) { return FReply::Unhandled(); }
			if (!Event.IsRepeat()) { Choice.Enter(); }
			return FReply::Handled();
		}
		const bool bUp = Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;
		const bool bDown = Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;
		if (bUp || bDown)
		{
			Choice.Move(bDown ? 1 : -1);
			return FReply::Handled();
		}
		if (bLess || bMore)
		{
			Choice.Change(Settings, bMore ? 1 : -1);
			Use();
			return FReply::Handled();
		}
		if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
		{
			if (!Event.IsRepeat() && FHurtigValg::GetRow(Choice.GetMarked()) == EMenyinnstilling::DamageNumbers)
			{
				Choice.Toggle(Settings);
				Use();
			}
			return FReply::Handled();
		}
		if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right)
		{
			if (!Event.IsRepeat()) { Choice.Leave(); }
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

private:
	void Use()
	{
		UInnstillingLagring* Storage = UInnstillingLagring::Get();
		if (!Storage) { return; }
		const FMenyInnstillinger Before = Storage->Read();
		const bool bVolume = !Before.HasSameVolume(Settings);
		if (!bVolume && Before.ScreenShake == Settings.ScreenShake && Before.DamageNumbers == Settings.DamageNumbers) { return; }
		if (bVolume) { Storage->SetVolumes(Settings); }
		Storage->SetGameplay(Settings);
		SaveSoon();
	}

	TSharedRef<SWidget> BuildRow(int32 Index)
	{
		const EMenyinnstilling Row = FHurtigValg::GetRow(Index);
		const bool bSlider = FMenyInnstillinger::IsPercent(Row);
		const TSharedRef<STextBlock> Value = MenyDeler::Text(FString(), Body(18.f, EWeight::Medium), Cream(bSlider ? 1.f : 0.75f));
		Value->SetText(TAttribute<FText>::CreateLambda([this, Row, bSlider] { return FText::FromString(bSlider ? FString::FromInt(Settings.GetVolume(Row)) : Settings.GetValue(Row)); }));

		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center) [ MenyDeler::Text(GetRowName(Index), Body(19.f), Cream()) ];
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Value ];
		if (!bSlider) { Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f) [ BuildSwitch() ]; }

		const TSharedRef<SVerticalBox> Content = SNew(SVerticalBox);
		Content->AddSlot().AutoHeight() [ Line ];
		if (bSlider)
		{
			// Skyveren har plass til ruteren i endene, saa den stikker litt ut for aa staa rett under navnet.
			Content->AddSlot().AutoHeight().Padding(-10.f, 0.f, -10.f, 0.f)
			[
				SNew(SMenySkyver)
				.Percent_Lambda([this, Row] { return Settings.GetVolume(Row); })
				.OnChange_Lambda([this, Row](int32 Percent)
				{
					Settings.SetVolume(Row, Percent);
					Use();
				})
			];
		}
		return SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SMenyTegning).Draw([this, Index](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					if (Choice.GetMarked() != Index) { return; }
					const FVector2f Size = Geometry.GetLocalSize();
					DrawGradient(Out, Layer, Geometry, FVector2f(2.f, 0.f), Size - FVector2f(4.f, 0.f), Gold(0.3f * Fade), Gold(0.04f * Fade), true);
					DrawDiamond(Out, Layer + 1, Geometry, FVector2f(14.f, 24.f), 5.f, Gold(Fade));
				})
			]
			+ SOverlay::Slot().Padding(PanelEdge, 10.f, PanelEdge, bSlider ? 2.f : 12.f) [ Content ];
	}

	TSharedRef<SWidget> BuildSwitch()
	{
		const TSharedRef<SWidget> Switch = SNew(SMenyTegning).Size(FVector2D(52.0, 26.0)).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const bool bOn = Settings.DamageNumbers != EMenyskadetall::Off;
			DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Gold((bOn ? 1.f : 0.4f) * Fade));
			DrawBox(Out, Layer + 1, Geometry, FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(Fade));
			if (bOn) { DrawBox(Out, Layer + 2, Geometry, FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Gold(0.35f * Fade)); }
			DrawDiamond(Out, Layer + 3, Geometry, FVector2f(bOn ? Size.X - 13.f : 13.f, Size.Y * 0.5f), 7.f, bOn ? Gold(Fade) : Cream(0.5f * Fade));
		});
		return MenyDeler::Clickable(Switch, [this]
		{
			Choice.Toggle(Settings);
			Use();
		});
	}

	TSharedRef<SWidget> BuildHints()
	{
		auto Shown = [this](bool bInside) { return Choice.IsInside() == bInside ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; };
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).Visibility_Lambda([Shown] { return Shown(false); }) [ MenyDeler::Hint(GameText::Run::KeyInto, GameText::HintChange) ] ]
			+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).Visibility_Lambda([Shown] { return Shown(true); }) [ MenyDeler::Hint(GameText::KeysTabs, GameText::HintChange) ] ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).Visibility_Lambda([Shown] { return Shown(true); })
				[ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEscape, GameText::Back), [this] { Choice.Leave(); }) ]
			];
	}

	FHurtigValg Choice;
	FMenyInnstillinger Settings;
};

namespace
{
	const TMeldt<FMenyTillegg> QuickPanel(FMenyTillegg{ .Id = TEXT("quick-settings"), .Side = EMenyside::Paused, .Build = [](AMenyActor&) -> TSharedRef<SWidget> { return SNew(SHurtigValg); } });
}
