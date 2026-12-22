#include "SRundeDetaljer.h"

#include "../GameText.h"
#include "../Shop/HordeProgress.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "RundeTegning.h"
#include "SDelekort.h"
#include "SMenyTegning.h"
#include "SRundeShow.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace
{
	const FName DetailsId(TEXT("run-details"));
	/** Runden siden skal vise naar den bygges. */
	int32 WantedRun = INDEX_NONE;
	TWeakPtr<SRundeDetaljer> ShownDetails;

	/** Karakteren og navnet paa resultatet. Runden er ferdig foert foer skjermen bygges. */
	class SRundeMerke : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SRundeMerke) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, AMenyActor* InOwner)
		{
			Owner = InOwner;
			const UHordeProgress* Progress = UHordeProgress::Get(InOwner);
			Index = Progress ? Progress->GetLastRun() : INDEX_NONE;
			if (Index == INDEX_NONE) { return; }
			View = FRundeDetaljer::Read(Progress->GetStats(), Index, FDateTime::Now());
			constexpr float Width = 260.f;
			ChildSlot
			[
				SNew(SOverlay)
				.Visibility_Lambda([this] { return IsShown() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				+ SOverlay::Slot()
				[
					SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
					{
						const FVector2f Size = Geometry.GetLocalSize();
						RundeDetaljer::DrawBadge(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, View);
					})
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(RundeDetaljer::BadgeX - Width * 0.5f, 70.f, 0.f, 0.f)
				[
					MenyDeler::Clickable(
						SNew(SBox).WidthOverride(Width).HeightOverride(222.f).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(34.f, 0.f, 0.f, 4.f))
						[ MenyDeler::Hint(GameText::Run::KeyDetails, GameText::Run::Details) ],
						[this] { Open(); })
				]
			];
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			if (Index == INDEX_NONE || SRundeShow::IsCovering() || (Key != EKeys::F && Key != EKeys::Gamepad_FaceButton_Top)) { return FReply::Unhandled(); }
			if (!Event.IsRepeat()) { Open(); }
			return FReply::Handled();
		}

	private:
		/** Side to har grafene over hele bredden. */
		bool IsShown() const { return Owner.IsValid() && !Owner->GetFlow().IsShowingRun() && !SRundeShow::IsCovering(); }
		void Open() { if (Owner.IsValid()) { SRundeDetaljer::Open(*Owner, Index); } }

		TWeakObjectPtr<AMenyActor> Owner;
		int32 Index = INDEX_NONE;
		FRundeDetaljer View;
	};
}

TSharedPtr<SRundeDetaljer> SRundeDetaljer::GetShown()
{
	return ShownDetails.Pin();
}

void SRundeDetaljer::Open(AMenyActor& Menu, int32 Index)
{
	WantedRun = Index;
	Menu.OpenPage(DetailsId);
}

void SRundeDetaljer::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	ShownDetails = SharedThis(this);
	Index = WantedRun;
	if (const UHordeProgress* Progress = UHordeProgress::Get(InOwner)) { View = FRundeDetaljer::Read(Progress->GetStats(), Index, FDateTime::Now()); }

	const TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	const TPair<const TCHAR*, EDetaljfane> Names[] = { { GameText::Run::Rank, EDetaljfane::Rank }, { GameText::Run::Highlights, EDetaljfane::Highlights }, { GameText::Run::BestCard, EDetaljfane::Card }, { GameText::Run::Team, EDetaljfane::Team }, { GameText::Run::Compare, EDetaljfane::Compare }, { GameText::Run::YourPath, EDetaljfane::Path } };
	for (const TPair<const TCHAR*, EDetaljfane>& Name : Names)
	{
		Tabs->AddSlot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f)
		[
			MenyDeler::TabLabel(Name.Key, [this, Tab = Name.Value] { return Choice.Tab == Tab; }, [this, Tab = Name.Value] { ShowTab(Tab); })
		];
	}
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				RundeDetaljer::Draw(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, View, Choice);
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(600.f, 84.f, 0.f, 0.f) [ Tabs ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(RundeDetaljer::Left, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeysOption, GameText::HintTabs) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).Visibility_Lambda([this] { return Choice.Tab == EDetaljfane::Compare && View.Best.Num() > 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
				[ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeysUpDown, GameText::Run::HintSwitch), [this] { Choice.bPrevious = !Choice.bPrevious; }) ]
			]
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::Run::KeyShare, GameText::Run::Share), [this] { Share(); }) ]
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEscape, GameText::Back), [this] { if (Owner.IsValid()) { Owner->Back(); } }) ]
		]
	];
}

void SRundeDetaljer::Share()
{
	if (Owner.IsValid() && View.bFound) { SDelekort::Open(*Owner, Index); }
}

FReply SRundeDetaljer::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	auto IsAny = [&Key](std::initializer_list<FKey> Keys)
	{
		for (const FKey& Each : Keys) { if (Key == Each) { return true; } }
		return false;
	};
	if (IsAny({ EKeys::C, EKeys::Gamepad_FaceButton_Left }))
	{
		if (!Event.IsRepeat()) { Share(); }
		return FReply::Handled();
	}
	const bool bBefore = IsAny({ EKeys::Q, EKeys::A, EKeys::Left, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left });
	const bool bAfter = IsAny({ EKeys::E, EKeys::D, EKeys::Right, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right });
	const bool bSwitch = IsAny({ EKeys::W, EKeys::S, EKeys::Up, EKeys::Down, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down });
	if (!bBefore && !bAfter && !bSwitch) { return FReply::Unhandled(); }
	if (Event.IsRepeat()) { return FReply::Handled(); }
	if (bSwitch)
	{
		if (Choice.Tab == EDetaljfane::Compare) { Choice.bPrevious = !Choice.bPrevious; }
	}
	else { Choice.MoveTab(bAfter ? 1 : -1); }
	return FReply::Handled();
}

namespace
{
	const TMeldt<FMenySide> Page(FMenySide{ .Id = DetailsId, .Title = GameText::Run::Details,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SRundeDetaljer, &Menu); },
		.View = [](AMenyActor&)
		{
			// Paa resultatet staar figuren der fra foer.
			FMenyUtsnitt Shown;
			Shown.Shot = FVector(610.0, 0.62, 106.0);
			if (const TSharedPtr<SRundeDetaljer> Details = SRundeDetaljer::GetShown()) { Shown.Subject = Details->GetCharacter(); }
			return Shown;
		} });

	const TMeldt<FMenyTillegg> Badge(FMenyTillegg{ .Id = TEXT("run-rank"), .Side = EMenyside::Result, .Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SRundeMerke, &Menu); } });

	/** Den lengste av eksempelrundene, med en fane om gangen. */
	FMenyBilde MakePhoto(const TCHAR* Id, const TCHAR* After, EDetaljfane Tab)
	{
		return FMenyBilde{ .Id = Id, .After = After, .Wait = 2.5f, .Before = [Tab](AMenyActor& Menu)
			{
				if (Menu.GetFlow().GetSide() != MenyMelding::GetSide(DetailsId).Get(EMenyside::Title))
				{
					const UHordeProgress* Progress = UHordeProgress::Get(&Menu);
					if (!Progress) { return false; }
					const TArray<FPastRun>& Past = Progress->GetStats().Past;
					int32 Longest = INDEX_NONE;
					for (int32 Index = 0; Index < Past.Num(); ++Index)
					{
						if (Longest == INDEX_NONE || Past[Index].Seconds > Past[Longest].Seconds) { Longest = Index; }
					}
					SRundeDetaljer::Open(Menu, Longest);
				}
				// Siden bygges naar menyen oppdateres etterpaa.
				const TSharedPtr<SRundeDetaljer> Details = SRundeDetaljer::GetShown();
				if (!Details) { return false; }
				Details->ShowTab(Tab);
				return true;
			} };
	}
	const TMeldt<FMenyBilde> Photo1(MakePhoto(TEXT("23_details_rank"), TEXT(""), EDetaljfane::Rank));
	const TMeldt<FMenyBilde> Photo2(MakePhoto(TEXT("23_details_highlights"), TEXT("23_details_rank"), EDetaljfane::Highlights));
	const TMeldt<FMenyBilde> PhotoCard(MakePhoto(TEXT("23_details_card"), TEXT("23_details_highlights"), EDetaljfane::Card));
	const TMeldt<FMenyBilde> PhotoTeam(MakePhoto(TEXT("23_details_team"), TEXT("23_details_card"), EDetaljfane::Team));
	const TMeldt<FMenyBilde> Photo3(MakePhoto(TEXT("23_details_compare"), TEXT("23_details_team"), EDetaljfane::Compare));
	const TMeldt<FMenyBilde> Photo4(MakePhoto(TEXT("23_details_path"), TEXT("23_details_compare"), EDetaljfane::Path));
}
