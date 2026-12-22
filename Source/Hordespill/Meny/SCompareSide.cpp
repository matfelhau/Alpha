#include "SCompareSide.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "Engine/World.h"
#include "FigurRekke.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "RundeTegning.h"
#include "SMenyKnapp.h"
#include "SMenyTegning.h"
#include "StatSide.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace
{
	const FName CompareId(TEXT("compare"));
}

// --- Fanen ---

void SStatFane::Construct(const FArguments& Args, AMenyActor* InOwner, int32 Figure)
{
	Owner = InOwner;
	UHordeSelection* Selection = UHordeSelection::Get(InOwner);
	const TArray<FHordeStatLine> Lines = StatSide::Read(Selection, Figure);
	const FString Weapon = MenyFigurer::GetEquipped(Selection, Figure).Name;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SMenyTegning).Size(FVector2D(540.0, 58.0 * Lines.Num() + 40.0)).Draw([Lines, Weapon](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				StatSide::DrawStats(RundeTegning::FPen{ Out, Layer, Geometry, 540.f, Size.Y, Fade }, Lines, Weapon);
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 10.f, 0.f, 8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(320.f).HeightOverride(60.f)
				[
					SNew(SMenyKnapp)
					.Centered(true)
					.Size(20.f)
					.Text(MenyDeler::T(GameText::Compare))
					.OnPress_Lambda([this] { OpenCompare(); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(24.f, 0.f, 0.f, 0.f) [ MenyDeler::Hint(GameText::KeyCompare, GameText::Compare) ]
		]
	];
}

void SStatFane::OpenCompare()
{
	if (Owner.IsValid()) { Owner->OpenPage(CompareId); }
}

FReply SStatFane::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key != EKeys::C && Key != EKeys::Gamepad_FaceButton_Top) { return FReply::Unhandled(); }
	OpenCompare();
	return FReply::Handled();
}

// --- Siden ---

void SCompareSide::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	// En figur uten bestemte tall har ingen kolonne.
	const TArray<int32> Comparable = StatSide::GetComparable();
	if (!Comparable.Contains(InOwner->GetShownFigure())) { InOwner->ShowFigure(StatSide::Step(Comparable, InOwner->GetShownFigure(), 1)); }
	SyncModels();

	// Usynlige flater over kolonnene, saa de kan klikkes.
	const TSharedRef<SHorizontalBox> Columns = SNew(SHorizontalBox);
	for (int32 Column = 0; Column < StatSide::NumColumns; ++Column)
	{
		Columns->AddSlot().AutoWidth().Padding(0.f, 0.f, StatSide::ColumnStep - StatSide::ColumnWidth, 0.f)
		[
			MenyDeler::Clickable(SNew(SBox).WidthOverride(StatSide::ColumnWidth).HeightOverride(860.f), [this, Column]
			{
				if (!Owner.IsValid()) { return; }
				const TArray<int32> Figures = StatSide::GetColumns(StatSide::GetComparable(), Owner->GetShownFigure());
				if (Figures.IsValidIndex(Column)) { Mark(Figures[Column]); }
			})
		];
	}
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				if (!Owner.IsValid()) { return; }
				const FVector2f Size = Geometry.GetLocalSize();
				StatSide::DrawCompare(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, UHordeSelection::Get(Owner.Get()), Owner->GetShownFigure());
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(StatSide::FirstColumn - StatSide::ColumnWidth * 0.5f, 120.f, 0.f, 0.f) [ Columns ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(100.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeysTabs, GameText::HintMove) ]
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEnter, GameText::Select), [this] { if (Owner.IsValid()) { Owner->SelectShownFigure(); } }) ]
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEscape, GameText::Back), [this] { if (Owner.IsValid()) { Owner->Back(); } }) ]
		]
	];
}

SCompareSide::~SCompareSide()
{
	if (Models.IsValid()) { Models->Destroy(); }
}

void SCompareSide::Mark(int32 Figure)
{
	if (!Owner.IsValid()) { return; }
	Owner->ShowFigure(Figure);
	SyncModels();
}

void SCompareSide::SyncModels()
{
	if (!Owner.IsValid() || !Owner->GetWorld()) { return; }
	if (!Models.IsValid()) { Models = Owner->GetWorld()->SpawnActor<AFigurRekke>(); }
	if (!Models.IsValid()) { return; }
	double Sides[StatSide::NumColumns];
	for (int32 Column = 0; Column < StatSide::NumColumns; ++Column) { Sides[Column] = StatSide::GetPlace(Column); }
	Models->SetFigures(StatSide::GetColumns(StatSide::GetComparable(), Owner->GetShownFigure()), Sides);
}

FReply SCompareSide::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Owner.IsValid()) { return FReply::Unhandled(); }
	const FKey Key = Event.GetKey();
	int32 Step = 0;
	if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Step = -1; }
	else if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_RightShoulder || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Step = 1; }
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		Owner->SelectShownFigure();
		return FReply::Handled();
	}
	else if (Key == EKeys::C || Key == EKeys::Gamepad_FaceButton_Top)
	{
		Owner->Back();
		return FReply::Handled();
	}
	else { return FReply::Unhandled(); }
	Mark(StatSide::Step(StatSide::GetComparable(), Owner->GetShownFigure(), Step));
	return FReply::Handled();
}

namespace
{
	const TMeldt<FMenyFane> Tab(FMenyFane{ .Id = TEXT("stats"), .Title = GameText::Stats, .Order = 15,
		.Build = [](AMenyActor& Menu, int32 Figure) -> TSharedRef<SWidget> { return SNew(SStatFane, &Menu, Figure); } });

	const TMeldt<FMenySide> Page(FMenySide{ .Id = CompareId, .Title = GameText::Compare,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SCompareSide, &Menu); },
		.View = [](AMenyActor&)
		{
			FMenyUtsnitt View;
			View.Shot = StatSide::Shot;
			View.bEmpty = true;
			return View;
		} });

	const TMeldt<FMenyBilde> Photo1(FMenyBilde{ .Id = TEXT("21_compare"), .After = TEXT("21_tab_stats"), .Wait = 4.f, .Before = [](AMenyActor& Menu) { Menu.OpenPage(CompareId); return true; } });
	// Den siste figuren markert, saa kolonnene er fulle ogsaa der.
	const TMeldt<FMenyBilde> Photo2(FMenyBilde{ .Id = TEXT("21_compare_last"), .After = TEXT("21_compare"), .Wait = 2.f, .Before = [](AMenyActor& Menu)
		{
			Menu.Back();
			const TArray<int32> Comparable = StatSide::GetComparable();
			if (Comparable.Num() > 0) { Menu.ShowFigure(Comparable.Last()); }
			Menu.OpenPage(CompareId);
			return true;
		} });
}
