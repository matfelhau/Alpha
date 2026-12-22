#include "SInnstillingSide.h"

#include "../GameText.h"
#include "InnstillingLagring.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyStil.h"
#include "SMenyKnapp.h"
#include "SMenyKort.h"
#include "SMenySkyver.h"
#include "SMenyTegning.h"
#include "SRundeEksempel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyDeler;
using namespace MenyStil;

namespace InnstillingSidePriv
{
	const TCHAR* GetTabTitle(EMenyinnstillingsfane Tab)
	{
		switch (Tab)
		{
		case EMenyinnstillingsfane::Audio: return GameText::Audio;
		case EMenyinnstillingsfane::Display: return GameText::Display;
		case EMenyinnstillingsfane::Controls: return GameText::Controls;
		default: return GameText::Gameplay;
		}
	}

	FString GetRowName(EMenyinnstilling Row)
	{
		switch (Row)
		{
		case EMenyinnstilling::Master: return GameText::MasterVolume;
		case EMenyinnstilling::Music: return GameText::MusicVolume;
		case EMenyinnstilling::Effects: return GameText::EffectsVolume;
		case EMenyinnstilling::Window: return GameText::WindowMode;
		case EMenyinnstilling::Resolution: return GameText::Resolution;
		case EMenyinnstilling::Quality: return GameText::Quality;
		case EMenyinnstilling::VSync: return GameText::VSync;
		case EMenyinnstilling::FrameLimit: return GameText::FrameLimit;
		case EMenyinnstilling::TextSize: return GameText::TextSize;
		case EMenyinnstilling::Compare: return GameText::CompareGraphics;
		case EMenyinnstilling::DamageNumbers: return GameText::DamageNumbers;
		case EMenyinnstilling::ScreenShake: return GameText::ScreenShake;
		case EMenyinnstilling::CameraDistance: return GameText::CameraDistance;
		case EMenyinnstilling::AutoPause: return GameText::AutoPause;
		case EMenyinnstilling::KillStreak: return GameText::KillStreak;
		case EMenyinnstilling::Countdown: return GameText::Countdown;
		case EMenyinnstilling::PickupFeed: return GameText::PickupFeed;
		case EMenyinnstilling::Minimap: return GameText::Minimap;
		case EMenyinnstilling::Callouts: return GameText::Callouts;
		case EMenyinnstilling::Rings: return GameText::Rings;
		case EMenyinnstilling::QuietHud: return GameText::QuietHud;
		case EMenyinnstilling::Reactions: return GameText::Reactions;
		case EMenyinnstilling::BigPull: return GameText::BigPull;
		case EMenyinnstilling::NearMiss: return GameText::NearMiss;
		case EMenyinnstilling::MoveHud: return GameText::MoveHud;
		case EMenyinnstilling::Move: return GameText::MoveKeys;
		case EMenyinnstilling::Ability1: return GameText::AbilityNumber(1);
		case EMenyinnstilling::Ability2: return GameText::AbilityNumber(2);
		case EMenyinnstilling::Helper1: return GameText::HelperNumber(1);
		case EMenyinnstilling::Helper2: return GameText::HelperNumber(2);
		case EMenyinnstilling::Training: return GameText::TrainingGroundKey;
		case EMenyinnstilling::Pause: return GameText::PauseKey;
		case EMenyinnstilling::Restart: return GameText::RestartKey;
		case EMenyinnstilling::ResetKeys: return GameText::ResetKeys;
		default: return FString();
		}
	}

	const TCHAR* GetAbout(EMenyinnstilling Row, const FMenyInnstillinger& Settings)
	{
		switch (Row)
		{
		case EMenyinnstilling::TextSize: return GameText::AboutTextSize;
		case EMenyinnstilling::Compare: return GameText::AboutCompare;
		case EMenyinnstilling::DamageNumbers: return Settings.DamageNumbers == EMenyskadetall::All ? GameText::AboutAllHits : Settings.DamageNumbers == EMenyskadetall::Big ? GameText::AboutBigHits : GameText::AboutNoHits;
		case EMenyinnstilling::ScreenShake: return GameText::AboutShake;
		case EMenyinnstilling::CameraDistance: return GameText::AboutCamera;
		case EMenyinnstilling::AutoPause: return GameText::AboutAutoPause;
		case EMenyinnstilling::KillStreak: return GameText::AboutKillStreak;
		case EMenyinnstilling::Countdown: return GameText::AboutCountdown;
		case EMenyinnstilling::PickupFeed: return GameText::AboutPickupFeed;
		case EMenyinnstilling::Minimap: return GameText::AboutMinimap;
		case EMenyinnstilling::Callouts: return GameText::AboutCallouts;
		case EMenyinnstilling::Rings: return GameText::AboutRings;
		case EMenyinnstilling::QuietHud: return GameText::AboutQuietHud;
		case EMenyinnstilling::Reactions: return GameText::AboutReactions;
		case EMenyinnstilling::BigPull: return GameText::AboutBigPull;
		case EMenyinnstilling::NearMiss: return GameText::AboutNearMiss;
		case EMenyinnstilling::MoveHud: return GameText::AboutMoveHud;
		case EMenyinnstilling::Move: return GameText::AboutMove;
		case EMenyinnstilling::Ability1:
		case EMenyinnstilling::Ability2: return GameText::AboutAbility;
		case EMenyinnstilling::Helper1:
		case EMenyinnstilling::Helper2: return GameText::AboutHelper;
		case EMenyinnstilling::Training: return GameText::AboutTraining;
		case EMenyinnstilling::Pause: return GameText::AboutPause;
		case EMenyinnstilling::Restart: return GameText::AboutRestart;
		case EMenyinnstilling::ResetKeys: return GameText::AboutResetKeys;
		default: return TEXT("");
		}
	}

	constexpr float KeyboardWidth = 270.f;
	constexpr float ControllerWidth = 190.f;
}

void SInnstillingSide::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	const TSharedRef<STextBlock> Note = Text(FString(), Body(17.f), Cream(0.85f));
	Note->SetText(TAttribute<FText>::CreateLambda([this] { return T(GetNote()); }));
	const FMenyKort Card{ .Icon = TEXT("Power"), .Name = GameText::Power, .Text = GameText::PowerText(20), .Level = 2, .MaxLevel = 5 };
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.35f, 0.35f) ]
		+ SOverlay::Slot() [ ReadingVeil() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Settings, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 8.f, 0.f, 10.f) [ Rule(700.f, false) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f) [ BuildTabs() ]
			+ SVerticalBox::Slot().AutoHeight() [ SAssignNew(Content, SBox) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 18.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				.Visibility_Lambda([this] { return GetNote().IsEmpty() ? EVisibility::Hidden : EVisibility::HitTestInvisible; })
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SMenyTegning).Size(FVector2D(14.0, 14.0)).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) { DrawDiamond(Out, Layer, Geometry, Geometry.GetLocalSize() * 0.5f, 5.f, Gold(0.8f * Fade)); })
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f) [ Note ]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(990.f, 250.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this] { return GetTab() == EMenyinnstillingsfane::Gameplay ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(1.5f) [ SAssignNew(Preview, SBox).WidthOverride(820.f).HeightOverride(461.f) ]
				+ SOverlay::Slot()
				[
					SNew(SMenyTegning).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
					{
						const FVector2f Size = Geometry.GetLocalSize();
						for (const float Y : { 0.f, Size.Y - 1.5f }) { DrawBox(Out, Layer, Geometry, FVector2f(0.f, Y), FVector2f(Size.X, 1.5f), Gold(0.8f * Fade)); }
						for (const float X : { 0.f, Size.X - 1.5f }) { DrawBox(Out, Layer, Geometry, FVector2f(X, 0.f), FVector2f(1.5f, Size.Y), Gold(0.8f * Fade)); }
						for (const float Y : { 0.f, Size.Y }) { DrawDiamond(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.5f, Y), 7.f, Gold(Fade)); }
					})
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 14.f, 0.f, 0.f) [ Text(GameText::LivePreview, Body(15.f), Cream(0.65f)) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(1160.f, 250.f, 0.f, 0.f)
		[
			// Et kort, saa stoerrelsen paa teksten kan sammenlignes.
			SNew(SBox)
			.Visibility_Lambda([this] { return GetRow() == EMenyinnstilling::TextSize ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[ SNew(SMenyKort, Card).Number(0) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f) [ SAssignNew(Hints, SBox) ]
	];
}

EMenyinnstillingsfane SInnstillingSide::GetTab() const
{
	return Owner.IsValid() ? Owner->GetFlow().GetSettingsTab() : EMenyinnstillingsfane::Audio;
}

EMenyinnstilling SInnstillingSide::GetRow() const
{
	if (!Owner.IsValid() || Owner->GetFlow().GetSide() != EMenyside::Settings) { return EMenyinnstilling::Count; }
	const TArray<EMenyinnstilling> Rows = FMenyInnstillinger::GetRows(GetTab());
	const int32 Marked = Owner->GetFlow().GetMarked();
	return Rows.IsValidIndex(Marked) ? Rows[Marked] : EMenyinnstilling::Count;
}

void SInnstillingSide::Refresh(bool bOpen)
{
	if (!bOpen)
	{
		Waiting.Reset();
		bRefused = false;
		return;
	}
	if (ContentTab == GetTab()) { return; }
	ContentTab = GetTab();
	Waiting.Reset();
	bRefused = false;
	Content->SetContent(BuildRows());
	Hints->SetContent(BuildHints());
	// Foerst naar den trengs: da er verdenen klar, saa delene finner bildene sine.
	const bool bPreview = ContentTab == EMenyinnstillingsfane::Gameplay;
	Preview->SetContent(bPreview ? StaticCastSharedRef<SWidget>(SNew(SRundeEksempel, Owner.Get())) : SNullWidget::NullWidget);
}

// --- Inndata ---

bool SInnstillingSide::HandleKey(const FKeyEvent& Event)
{
	if (!Owner.IsValid()) { return false; }
	const FKey Key = Event.GetKey();
	if (Waiting.Num() > 0)
	{
		if (Event.IsRepeat()) { return true; }
		if (Key == EKeys::Escape)
		{
			Waiting.Reset();
			bRefused = false;
			return true;
		}
		// En knapp paa den andre enheten er et uhell.
		if (Key.IsGamepadKey() != bPad) { return true; }
		FMenyTaster Keys = UInnstillingLagring::GetCurrentKeys();
		bRefused = !Keys.Set(Waiting[0], bPad, Key);
		if (bRefused) { return true; }
		Owner->SetKeys(Keys);
		Waiting.RemoveAt(0);
		return true;
	}

	const EMenyinnstilling Row = GetRow();
	const bool bControls = GetTab() == EMenyinnstillingsfane::Controls;
	const bool bLess = Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
	const bool bMore = Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
	if (bLess || bMore)
	{
		if (bControls)
		{
			bPad = bMore;
			bRefused = false;
		}
		// Skyverne kan holdes inne, resten tar ett steg per trykk.
		else if (!Event.IsRepeat() || FMenyInnstillinger::IsPercent(Row)) { Owner->ChangeSetting(Row, bMore ? 1 : -1); }
		return true;
	}
	if (Event.IsRepeat()) { return false; }
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) { Owner->MoveTab(-1); return true; }
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) { Owner->MoveTab(1); return true; }
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (Row == EMenyinnstilling::ResetKeys) { ResetKeys(); }
		else if (bControls) { Listen(GetActions(Row), bPad); }
		else if (GetTab() == EMenyinnstillingsfane::Display && Owner->HasPendingVideo()) { Owner->ApplyVideo(); }
		else if (!FMenyInnstillinger::IsPercent(Row)) { Owner->ChangeSetting(Row, 1); }
		return true;
	}
	return false;
}

void SInnstillingSide::Listen(const TArray<EMenytast>& Actions, bool bForPad)
{
	bRefused = false;
	bPad = bForPad;
	Waiting = Actions.FilterByPredicate([bForPad](EMenytast Action) { return FMenyTaster::CanRebind(Action, bForPad); });
}

void SInnstillingSide::ResetKeys()
{
	Waiting.Reset();
	bRefused = false;
	if (Owner.IsValid()) { Owner->SetKeys(FMenyTaster()); }
}

TArray<EMenytast> SInnstillingSide::GetActions(EMenyinnstilling Row)
{
	switch (Row)
	{
	case EMenyinnstilling::Move: return { EMenytast::Up, EMenytast::Left, EMenytast::Down, EMenytast::Right };
	case EMenyinnstilling::Ability1: return { EMenytast::Ability1 };
	case EMenyinnstilling::Ability2: return { EMenytast::Ability2 };
	case EMenyinnstilling::Helper1: return { EMenytast::Helper1 };
	case EMenyinnstilling::Helper2: return { EMenytast::Helper2 };
	case EMenyinnstilling::Training: return { EMenytast::Training };
	case EMenyinnstilling::Pause: return { EMenytast::Pause };
	case EMenyinnstilling::Restart: return { EMenytast::Restart };
	default: return {};
	}
}

FString SInnstillingSide::GetNote() const
{
	if (bRefused) { return GameText::KeyRefused; }
	if (Waiting.Num() > 0) { return bPad ? GameText::PressButton : GameText::PressKey; }
	return Owner.IsValid() ? InnstillingSidePriv::GetAbout(GetRow(), Owner->GetSettings()) : TEXT("");
}

// --- Oppsett ---

TSharedRef<SWidget> SInnstillingSide::BuildTabs()
{
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < static_cast<int32>(EMenyinnstillingsfane::Count); ++Index)
	{
		const EMenyinnstillingsfane Tab = static_cast<EMenyinnstillingsfane>(Index);
		Line->AddSlot().AutoWidth().Padding(0.f, 0.f, 48.f, 0.f)
		[
			TabLabel(InnstillingSidePriv::GetTabTitle(Tab), [this, Tab] { return GetTab() == Tab; }, [this, Tab] { if (Owner.IsValid()) { Owner->ShowSettingsTab(Tab); } })
		];
	}
	return Line;
}

TSharedRef<SWidget> SInnstillingSide::BuildRows()
{
	using namespace InnstillingSidePriv;
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	const EMenyinnstillingsfane Tab = GetTab();
	const bool bControls = Tab == EMenyinnstillingsfane::Controls;
	if (bControls)
	{
		Column->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).WidthOverride(KeyboardWidth).HAlign(HAlign_Center) [ Text(GameText::Keyboard, Heading(20.f, 30), Gold()) ] ]
			+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).WidthOverride(ControllerWidth).HAlign(HAlign_Center) [ Text(GameText::Controller, Heading(20.f, 30), Gold()) ] ]
		];
	}
	const TArray<EMenyinnstilling> Rows = FMenyInnstillinger::GetRows(Tab);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const EMenyinnstilling Row = Rows[Index];
		Column->AddSlot().AutoHeight().Padding(-12.f, Row == EMenyinnstilling::ResetKeys ? 22.f : 2.f, 0.f, 2.f) [ BuildRow(Index, GetRowName(Row), bControls ? BuildKeys(Row, Index) : BuildValue(Row, Index)) ];
	}
	if (Tab == EMenyinnstillingsfane::Display)
	{
		Column->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 30.f, 0.f, 0.f)
		[
			// Beholder plassen, saa siden ikke hopper naar knappen kommer.
			SNew(SBox).WidthOverride(320.f).HeightOverride(60.f)
			.Visibility_Lambda([this] { return Owner.IsValid() && Owner->HasPendingVideo() ? EVisibility::SelfHitTestInvisible : EVisibility::Hidden; })
			[
				SNew(SMenyKnapp)
				.Centered(true)
				.Size(20.f)
				.Text(T(GameText::Apply))
				.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->ApplyVideo(); } })
			]
		];
	}
	return Column;
}

TSharedRef<SWidget> SInnstillingSide::BuildRow(int32 Index, const FString& Name, const TSharedRef<SWidget>& Control)
{
	return SNew(SBox).WidthOverride(812.f).HeightOverride(GetTab() == EMenyinnstillingsfane::Gameplay ? 41.f : 56.f) // femten rader maa faa plass
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyKnapp)
			.Size(22.f)
			.Text(T(Name))
			.Marked_Lambda([this, Index] { return Owner.IsValid() && Owner->GetFlow().GetMarked() == Index; })
			// Markeringen staar stille mens den venter paa en tast.
			.OnMark_Lambda([this, Index] { if (Owner.IsValid() && Waiting.Num() == 0) { Owner->Mark(Index); } })
			.OnPress_Lambda([this] { if (GetRow() == EMenyinnstilling::ResetKeys) { ResetKeys(); } })
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center) [ Control ]
	];
}

TSharedRef<SWidget> SInnstillingSide::BuildValue(EMenyinnstilling Row, int32 Index)
{
	auto IsUsable = [this, Row] { return Owner.IsValid() && Owner->GetSettings().IsEnabled(Row); };
	const TSharedRef<STextBlock> Value = Text(FString(), Body(20.f, EWeight::Medium), Cream());
	Value->SetText(TAttribute<FText>::CreateLambda([this, Row] { return Owner.IsValid() ? T(Owner->GetSettings().GetValue(Row)) : FText::GetEmpty(); }));
	Value->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([IsUsable] { return FSlateColor(Cream(IsUsable() ? 1.f : 0.5f)); }));

	const TSharedRef<SHorizontalBox> Control = SNew(SHorizontalBox);
	if (FMenyInnstillinger::IsPercent(Row))
	{
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SMenySkyver)
			.Percent_Lambda([this, Row] { return Owner.IsValid() ? Owner->GetSettings().GetVolume(Row) : 0; })
			.OnChange_Lambda([this, Row, Index](int32 Percent) { if (Owner.IsValid()) { Owner->Mark(Index); Owner->SetVolume(Row, Percent); } })
		];
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 20.f, 0.f) [ SNew(SBox).WidthOverride(80.f).HAlign(HAlign_Right) [ Value ] ];
		return Control;
	}
	auto Arrow = [this, Row, Index, IsUsable](const TCHAR* Sign, int32 Step)
	{
		const TSharedRef<STextBlock> Glyph = Text(Sign, Heading(34.f, 0), Gold());
		Glyph->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([IsUsable] { return FSlateColor(Gold(IsUsable() ? 1.f : 0.25f)); }));
		return Clickable(SNew(SBox).WidthOverride(44.f).HeightOverride(48.f).HAlign(HAlign_Center).VAlign(VAlign_Center) [ Glyph ],
			[this, Row, Index, Step] { if (Owner.IsValid()) { Owner->Mark(Index); Owner->ChangeSetting(Row, Step); } });
	};
	Control->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Arrow(TEXT("\u2039"), -1) ];
	Control->AddSlot().AutoWidth().VAlign(VAlign_Center) [ SNew(SBox).WidthOverride(262.f).HAlign(HAlign_Center) [ Value ] ];
	Control->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 20.f, 0.f) [ Arrow(TEXT("\u203a"), 1) ];
	return Control;
}

TSharedRef<SWidget> SInnstillingSide::BuildKeys(EMenyinnstilling Row, int32 Index)
{
	using namespace InnstillingSidePriv;
	if (Row == EMenyinnstilling::ResetKeys)
	{
		const TSharedRef<STextBlock> Status = Text(GameText::NoChanges, Body(16.f), Cream(0.65f));
		Status->SetVisibility(TAttribute<EVisibility>::CreateLambda([] { return UInnstillingLagring::GetCurrentKeys().IsDefault() ? EVisibility::HitTestInvisible : EVisibility::Hidden; }));
		return SNew(SBox).Padding(FMargin(0.f, 0.f, 34.f, 0.f)) [ Status ];
	}
	const TSharedRef<SHorizontalBox> Board = SNew(SHorizontalBox);
	for (const EMenytast Action : GetActions(Row)) { Board->AddSlot().AutoWidth().Padding(4.f, 0.f) [ BuildKey(Action, false, Index) ]; }
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).MinDesiredWidth(KeyboardWidth).HAlign(HAlign_Center) [ Board ] ]
		+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).WidthOverride(ControllerWidth).HAlign(HAlign_Center) [ BuildKey(GetActions(Row)[0], true, Index) ] ];
}

TSharedRef<SWidget> SInnstillingSide::BuildKey(EMenytast Action, bool bForPad, int32 Index)
{
	const bool bFixed = !FMenyTaster::CanRebind(Action, bForPad);
	auto IsWaiting = [this, Action, bForPad] { return Waiting.Num() > 0 && Waiting[0] == Action && bPad == bForPad; };
	const TSharedRef<STextBlock> Name = Text(FString(), Body(17.f, EWeight::Medium), Cream(bFixed ? 0.65f : 1.f));
	Name->SetText(TAttribute<FText>::CreateLambda([Action, bForPad, bFixed, IsWaiting]
	{
		return T(bFixed ? FString(GameText::LeftStick) : IsWaiting() ? FString(TEXT("...")) : UInnstillingLagring::GetCurrentKeys().GetName(Action, bForPad));
	}));
	const TSharedRef<SWidget> Key = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this, Index, bForPad, bFixed, IsWaiting](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				const bool bLit = IsWaiting() || (!bFixed && bPad == bForPad && Owner.IsValid() && Owner->GetFlow().GetMarked() == Index);
				const float Edge = bLit ? 2.f : 1.2f;
				DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, IsWaiting() ? Gold(Fade) : Gold((bLit ? 1.f : 0.4f) * Fade));
				DrawBox(Out, Layer + 1, Geometry, FVector2f(Edge, Edge), Size - FVector2f(2.f * Edge, 2.f * Edge), Ink(Fade));
				if (IsWaiting()) { DrawBox(Out, Layer + 2, Geometry, FVector2f(Edge, Edge), Size - FVector2f(2.f * Edge, 2.f * Edge), Gold(0.25f * Fade)); }
			})
		]
		+ SOverlay::Slot() [ SNew(SBox).MinDesiredWidth(50.f).HeightOverride(46.f).Padding(FMargin(14.f, 0.f)).HAlign(HAlign_Center).VAlign(VAlign_Center) [ Name ] ];
	if (bFixed) { return Key; }
	return Clickable(Key, [this, Action, bForPad, Index]
	{
		if (!Owner.IsValid()) { return; }
		Owner->Mark(Index);
		Listen({ Action }, bForPad);
	});
}

TSharedRef<SWidget> SInnstillingSide::BuildHints()
{
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	const EMenyinnstillingsfane Tab = GetTab();
	const bool bControls = Tab == EMenyinnstillingsfane::Controls;
	Line->AddSlot().AutoWidth() [ Hint(GameText::KeysUpDown, GameText::HintMove) ];
	Line->AddSlot().AutoWidth() [ Hint(GameText::KeysTabs, bControls ? GameText::HintColumn : GameText::HintChange) ];
	Line->AddSlot().AutoWidth() [ Hint(GameText::KeysOption, GameText::HintTabs) ];
	if (bControls) { Line->AddSlot().AutoWidth() [ Hint(GameText::KeyEnter, GameText::HintRebind) ]; }
	if (Tab == EMenyinnstillingsfane::Display)
	{
		Line->AddSlot().AutoWidth()
		[
			SNew(SBox)
			.Visibility_Lambda([this] { return Owner.IsValid() && Owner->HasPendingVideo() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[ Hint(GameText::KeyEnter, GameText::Apply) ]
		];
	}
	auto Escape = [this](bool bWhileWaiting, const TCHAR* Meaning)
	{
		return SNew(SBox)
			.Visibility_Lambda([this, bWhileWaiting] { return (Waiting.Num() > 0) == bWhileWaiting ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
			[
				Clickable(Hint(GameText::KeyEscape, Meaning), [this, bWhileWaiting]
				{
					if (bWhileWaiting) { Waiting.Reset(); }
					else if (Owner.IsValid()) { Owner->Back(); }
				})
			];
	};
	Line->AddSlot().AutoWidth() [ Escape(false, GameText::Back) ];
	Line->AddSlot().AutoWidth() [ Escape(true, GameText::HintCancel) ];
	return Line;
}
