#include "SRekordSide.h"

#include "../GameText.h"
#include "../Shop/HordeProgress.h"
#include "Engine/World.h"
#include "FiendeModell.h"
#include "FiendeRamme.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RekordSide.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"
#include "SRundeDetaljer.h"
#include "StatistikkSide.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	TWeakPtr<SRekordSide> ShownRecords;

	bool IsAny(const FKey& Key, std::initializer_list<FKey> Keys)
	{
		for (const FKey& Each : Keys) { if (Key == Each) { return true; } }
		return false;
	}
}

TSharedPtr<SRekordSide> SRekordSide::GetShown()
{
	return ShownRecords.Pin();
}

void SRekordSide::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	ShownRecords = SharedThis(this);
	if (const UHordeProgress* Progress = UHordeProgress::Get(InOwner))
	{
		Records = FRekordVisning::Read(Progress->GetRecords());
		Statistics = FStatVisning::Read(Progress->GetStats(), Progress->GetRecords());
		History = RundeHistorie::Read(Progress->GetStats(), FDateTime::Now());
	}
	else { Records = FRekordVisning::Read(FRecordBook()); }
	Choice.NumFigures = Records.Figures.Num();
	Choice.NumRuns = History.Num();

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				const RundeTegning::FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
				switch (Choice.GetTab())
				{
				case ERekordfane::Records: RekordSide::DrawRecords(Pen, Records, Choice.GetMarked()); break;
				case ERekordfane::Statistics: StatistikkSide::Draw(Pen, Statistics, Choice.GetMarked()); break;
				case ERekordfane::History: RundeHistorie::Draw(Pen, History, Choice.GetMarked()); break;
				default: RekordSide::DrawFieldGuide(Pen, Records, Choice.GetMarked()); break;
				}
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(600.f, 84.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f) [ BuildTab(GameText::Records, ERekordfane::Records) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f) [ BuildTab(GameText::Statistics, ERekordfane::Statistics) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f) [ BuildTab(GameText::Run::History, ERekordfane::History) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildTab(GameText::FieldGuide, ERekordfane::FieldGuide) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(RekordSide::Left, RekordSide::RowTop, 0.f, 0.f) [ BuildAreas(ERekordfane::Records) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(StatistikkSide::Left, StatistikkSide::Top, 0.f, 0.f) [ BuildAreas(ERekordfane::Statistics) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(RundeHistorie::Left, RundeHistorie::Top, 0.f, 0.f) [ BuildAreas(ERekordfane::History) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(RekordSide::Left, RekordSide::CardTop, 0.f, 0.f) [ BuildAreas(ERekordfane::FieldGuide) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(RekordSide::Left, 0.f, 0.f, 48.f) [ BuildHints(ERekordfane::Records) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(RekordSide::Left, 0.f, 0.f, 48.f) [ BuildHints(ERekordfane::Statistics) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(RekordSide::Left, 0.f, 0.f, 48.f) [ BuildHints(ERekordfane::History) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(RekordSide::Left, 0.f, 0.f, 48.f) [ BuildHints(ERekordfane::FieldGuide) ]
	];
}

SRekordSide::~SRekordSide()
{
	if (Model.IsValid()) { Model->Destroy(); }
}

TAttribute<EVisibility> SRekordSide::ShownOn(ERekordfane Tab, EVisibility Visible) const
{
	return TAttribute<EVisibility>::CreateLambda([this, Tab, Visible] { return Choice.GetTab() == Tab ? Visible : EVisibility::Collapsed; });
}

TSharedRef<SWidget> SRekordSide::BuildTab(const TCHAR* Name, ERekordfane Tab)
{
	return MenyDeler::TabLabel(Name, [this, Tab] { return Choice.GetTab() == Tab; }, [this, Tab] { ShowTab(Tab); });
}

TSharedRef<SWidget> SRekordSide::BuildAreas(ERekordfane Tab)
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	auto Area = [](float Width, float Height, TFunction<void()> OnPress) { return MenyDeler::Clickable(SNew(SBox).WidthOverride(Width).HeightOverride(Height), MoveTemp(OnPress)); };
	if (Tab == ERekordfane::Records)
	{
		for (int32 Row = 0; Row < RekordSide::NumRows; ++Row)
		{
			Rows->AddSlot().AutoHeight()
			[
				Area(RekordSide::RowWidth, RekordSide::RowHeight, [this, Row]
				{
					// Foerste klikk markerer, og det neste aapner figuren.
					const int32 Index = RekordSide::GetFirstRow(Choice.GetMarked(), Records.Figures.Num()) + Row;
					if (Choice.GetMarked() == Index) { ViewCharacter(); }
					else { Mark(Index); }
				})
			];
		}
	}
	else if (Tab == ERekordfane::History)
	{
		for (int32 Row = 0; Row < RekordSide::NumRows; ++Row)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, RundeHistorie::RowGap)
			[
				Area(RundeHistorie::RowWidth, RundeHistorie::RowHeight, [this, Row]
				{
					const int32 Index = RekordSide::GetFirstRow(Choice.GetMarked(), History.Num()) + Row;
					if (Choice.GetMarked() == Index) { ViewRun(); }
					else { Mark(Index); }
				})
			];
		}
	}
	else if (Tab == ERekordfane::Statistics)
	{
		for (int32 Index = 0; Index < FStatVisning::NumGroups; ++Index)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, StatistikkSide::RowGap) [ Area(StatistikkSide::RowWidth, StatistikkSide::RowHeight, [this, Index] { Mark(Index); }) ];
		}
	}
	else
	{
		const TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
		{
			Cards->AddSlot().AutoWidth().Padding(0.f, 0.f, RekordSide::CardGap, 0.f) [ Area(RekordSide::GetCardWidth(EnemyKinds::Num), RekordSide::CardHeight, [this, Index] { Mark(Index); }) ];
		}
		Rows->AddSlot().AutoHeight() [ Cards ];
	}
	return SNew(SBox).Visibility(ShownOn(Tab, EVisibility::SelfHitTestInvisible)) [ Rows ];
}

TSharedRef<SWidget> SRekordSide::BuildHints(ERekordfane Tab)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	if (Tab == ERekordfane::FieldGuide) { Row->AddSlot().AutoWidth() [ MenyDeler::Hint(GameText::KeysTabs, GameText::HintMove) ]; }
	else { Row->AddSlot().AutoWidth() [ MenyDeler::Hint(GameText::KeysUpDown, Tab == ERekordfane::Statistics ? GameText::Stat::Group : GameText::HintMove) ]; }
	Row->AddSlot().AutoWidth() [ MenyDeler::Hint(GameText::KeysOption, GameText::HintTabs) ];
	if (Tab == ERekordfane::Records && Records.Figures.Num() > 0) { Row->AddSlot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEnter, GameText::ViewCharacter) ]; }
	if (Tab == ERekordfane::History && History.Num() > 0) { Row->AddSlot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEnter, GameText::Run::Details) ]; }
	Row->AddSlot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEscape, GameText::Back), [this] { if (Owner.IsValid()) { Owner->Back(); } }) ];
	return SNew(SBox).Visibility(ShownOn(Tab, EVisibility::SelfHitTestInvisible)) [ Row ];
}

void SRekordSide::ShowTab(ERekordfane Tab)
{
	Choice.ShowTab(Tab);
	SyncModel();
}

void SRekordSide::Mark(int32 Index)
{
	Choice.Mark(Index);
	SyncModel();
}

void SRekordSide::SyncModel()
{
	EHordeKind Wanted = EHordeKind::Count;
	if (Choice.GetTab() == ERekordfane::FieldGuide && Records.Enemies.IsValidIndex(Choice.GetMarked()))
	{
		const FRekordFiende& Enemy = Records.Enemies[Choice.GetMarked()];
		if (Enemy.bMet) { Wanted = Enemy.Kind; }
	}
	if (!Model.IsValid() && Wanted != EHordeKind::Count && Owner.IsValid() && Owner->GetWorld())
	{
		Model = Owner->GetWorld()->SpawnActor<AFiendeModell>();
		if (Model.IsValid()) { Model->SetShownWhile([Menu = Owner] { return Menu.IsValid() && Menu->GetFlow().GetSide() == MenyMelding::GetSide(TEXT("records")).Get(EMenyside::Title); }); }
	}
	if (Model.IsValid()) { Model->SetKind(Wanted); }
}

FMenyUtsnitt SRekordSide::GetView() const
{
	FMenyUtsnitt View;
	if (Choice.GetTab() == ERekordfane::Records)
	{
		// Foettene staar over navnet. Uten rekorder staar den valgte figuren der.
		View.Shot = FVector(720.0, 0.6, 96.0);
		if (Records.Figures.IsValidIndex(Choice.GetMarked())) { View.Subject = MenyFigurer::All()[Records.Figures[Choice.GetMarked()].Figure].Id; }
		return View;
	}
	// Fienden i Field Guide staar midt i rammen til venstre.
	if (Choice.GetTab() == ERekordfane::FieldGuide) { View.Shot = FiendeRamme::Shot; }
	View.bEmpty = true;
	return View;
}

void SRekordSide::ViewCharacter()
{
	if (!Owner.IsValid() || Choice.GetTab() != ERekordfane::Records || !Records.Figures.IsValidIndex(Choice.GetMarked())) { return; }
	// Siden kan vaere borte naar vi er tilbake i hovedmenyen.
	const TWeakObjectPtr<AMenyActor> Menu = Owner;
	const int32 Figure = Records.Figures[Choice.GetMarked()].Figure;
	Menu->Back();
	Menu->Choose(EMenyvalg::Characters);
	Menu->ShowFigure(Figure);
}

void SRekordSide::ViewRun()
{
	if (Owner.IsValid() && Choice.GetTab() == ERekordfane::History && History.IsValidIndex(Choice.GetMarked())) { SRundeDetaljer::Open(*Owner, History[Choice.GetMarked()].Index); }
}

FReply SRekordSide::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	const bool bUp = IsAny(Key, { EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up });
	const bool bDown = IsAny(Key, { EKeys::S, EKeys::Down, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down });
	const bool bLeft = IsAny(Key, { EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left });
	const bool bRight = IsAny(Key, { EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right });
	const bool bBefore = IsAny(Key, { EKeys::Q, EKeys::Gamepad_LeftShoulder });
	const bool bAfter = IsAny(Key, { EKeys::E, EKeys::Gamepad_RightShoulder });
	if (bUp || bDown || bLeft || bRight) { Choice.Move(bDown || bRight ? 1 : -1); }
	else if (bBefore || bAfter)
	{
		if (!Event.IsRepeat()) { Choice.MoveTab(bAfter ? 1 : -1); }
	}
	else if (IsAny(Key, { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }))
	{
		if (Event.IsRepeat()) { return FReply::Handled(); }
		if (Choice.GetTab() == ERekordfane::History) { ViewRun(); }
		else { ViewCharacter(); }
		return FReply::Handled();
	}
	else { return FReply::Unhandled(); }
	SyncModel();
	return FReply::Handled();
}

namespace
{
	const TMeldt<FMenySide> Meldt(FMenySide{ .Id = TEXT("records"), .Title = GameText::Records, .In = { EMenyside::Main }, .Order = 26,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SRekordSide, &Menu); },
		.View = [](AMenyActor&)
		{
			const TSharedPtr<SRekordSide> Page = SRekordSide::GetShown();
			return Page ? Page->GetView() : FMenyUtsnitt();
		} });

	/** Bildene tas ovenfra og ned, med siden oppe fra det foerste. */
	FMenyBilde MakePhoto(const TCHAR* Id, const TCHAR* After, ERekordfane Tab, int32 Marked)
	{
		return FMenyBilde{ .Id = Id, .After = After, .Wait = 2.5f, .Before = [Tab, Marked](AMenyActor& Menu)
			{
				if (Menu.GetFlow().GetSide() != MenyMelding::GetSide(TEXT("records")).Get(EMenyside::Title)) { Menu.OpenPage(TEXT("records")); }
				const TSharedPtr<SRekordSide> Page = SRekordSide::GetShown();
				if (!Page) { return false; }
				Page->ShowTab(Tab);
				Page->Mark(Marked);
				return true;
			} };
	}
	const TMeldt<FMenyBilde> Photo1(MakePhoto(TEXT("22_records_2"), TEXT("20_records"), ERekordfane::Records, 1));
	const TMeldt<FMenyBilde> Photo2(MakePhoto(TEXT("22_statistics_1_overview"), TEXT("22_records_2"), ERekordfane::Statistics, 0));
	const TMeldt<FMenyBilde> Photo3(MakePhoto(TEXT("22_statistics_2_combat"), TEXT("22_statistics_1_overview"), ERekordfane::Statistics, 1));
	const TMeldt<FMenyBilde> Photo4(MakePhoto(TEXT("22_statistics_3_survival"), TEXT("22_statistics_2_combat"), ERekordfane::Statistics, 2));
	const TMeldt<FMenyBilde> Photo5(MakePhoto(TEXT("22_statistics_4_cards"), TEXT("22_statistics_3_survival"), ERekordfane::Statistics, 3));
	const TMeldt<FMenyBilde> Photo6(MakePhoto(TEXT("22_statistics_5_characters"), TEXT("22_statistics_4_cards"), ERekordfane::Statistics, 4));
	const TMeldt<FMenyBilde> Photo7(MakePhoto(TEXT("22_statistics_6_curiosities"), TEXT("22_statistics_5_characters"), ERekordfane::Statistics, 5));
	const TMeldt<FMenyBilde> PhotoHistory(MakePhoto(TEXT("22_history"), TEXT("22_statistics_6_curiosities"), ERekordfane::History, 1));
	const TMeldt<FMenyBilde> Photo8(MakePhoto(TEXT("22_guide_gloamling"), TEXT("22_history"), ERekordfane::FieldGuide, static_cast<int32>(EHordeKind::Gloamling)));
	const TMeldt<FMenyBilde> Photo9(MakePhoto(TEXT("22_guide_unknown"), TEXT("22_guide_gloamling"), ERekordfane::FieldGuide, static_cast<int32>(EHordeKind::Lampwisp)));
	const TMeldt<FMenyBilde> Photo10(MakePhoto(TEXT("22_guide_bellwether"), TEXT("22_guide_unknown"), ERekordfane::FieldGuide, static_cast<int32>(EHordeKind::Bellwether)));
}
