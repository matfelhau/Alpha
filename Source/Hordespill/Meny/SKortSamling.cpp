#include "SKortSamling.h"

#include "../GameText.h"
#include "../Shop/HordeProgress.h"
#include "InputCoreTypes.h"
#include "KortSide.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace
{
	TWeakPtr<SKortSamling> ShownCards;
}

TSharedPtr<SKortSamling> SKortSamling::GetShown()
{
	return ShownCards.Pin();
}

void SKortSamling::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	ShownCards = SharedThis(this);
	const UHordeProgress* Progress = UHordeProgress::Get(InOwner);
	View = FKortsamling::Read(Progress ? Progress->GetStats() : FStatBook());

	// Usynlige flater over kortene, saa de kan klikkes.
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Row = 0; Row < KortSide::NumRows; ++Row)
	{
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		for (int32 Column = 0; Column < KortSide::Columns; ++Column)
		{
			Line->AddSlot().AutoWidth().Padding(0.f, 0.f, KortSide::Gap, KortSide::Gap)
			[
				MenyDeler::Clickable(SNew(SBox).WidthOverride(KortSide::CardWidth).HeightOverride(KortSide::CardHeight), [this, Row, Column]
				{
					Mark((KortSide::GetFirstRow(Marked, View.Cards.Num()) + Row) * KortSide::Columns + Column);
				})
			];
		}
		Rows->AddSlot().AutoHeight() [ Line ];
	}
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				KortSide::Draw(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, View, Marked);
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(KortSide::Left, KortSide::Top, 0.f, 0.f) [ Rows ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(KortSide::Left, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeysMove, GameText::HintMove) ]
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEscape, GameText::Back), [this] { if (Owner.IsValid()) { Owner->Back(); } }) ]
		]
	];
}

void SKortSamling::Mark(int32 Index)
{
	if (View.Cards.IsValidIndex(Index)) { Marked = Index; }
}

FReply SKortSamling::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	int32 Across = 0;
	int32 Down = 0;
	if (Key == EKeys::W || Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { Down = -1; }
	else if (Key == EKeys::S || Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { Down = 1; }
	else if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Across = -1; }
	else if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Across = 1; }
	else { return FReply::Unhandled(); }
	Marked = KortSide::Step(Marked, View.Cards.Num(), Across, Down);
	return FReply::Handled();
}

namespace
{
	const TMeldt<FMenySide> Meldt(FMenySide{ .Id = TEXT("cards"), .Title = GameText::Cards, .In = { EMenyside::Main }, .Order = 23,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SKortSamling, &Menu); },
		.View = [](AMenyActor&)
		{
			FMenyUtsnitt Empty;
			Empty.bEmpty = true;
			return Empty;
		} });

	FMenyBilde MakePhoto(const TCHAR* Id, const TCHAR* After, int32 Marked)
	{
		return FMenyBilde{ .Id = Id, .After = After, .Wait = 1.f, .Before = [Marked](AMenyActor&)
			{
				const TSharedPtr<SKortSamling> Page = SKortSamling::GetShown();
				if (Page) { Page->Mark(Marked); }
				return true;
			} };
	}
	// Kortet til Fire er funnet i eksemplet, og kortet til Sound er det ikke.
	const TMeldt<FMenyBilde> Photo1(MakePhoto(TEXT("20_cards_element"), TEXT("20_cards"), 6));
	const TMeldt<FMenyBilde> Photo2(MakePhoto(TEXT("20_cards_unknown"), TEXT("20_cards_element"), 7));
}
