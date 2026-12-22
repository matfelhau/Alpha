#include "SMenyRot.h"

#include "../GameText.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "SMenyKnapp.h"
#include "SMenyTegning.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	FText T(const FString& Line) { return FText::FromString(Line); }

	FString GetLabel(EMenyvalg Choice, EMenyside Side)
	{
		switch (Choice)
		{
		case EMenyvalg::Play: return GameText::Play;
		case EMenyvalg::Characters: return GameText::Characters;
		case EMenyvalg::Settings: return GameText::Settings;
		case EMenyvalg::Quit: return GameText::Quit;
		case EMenyvalg::Resume: return GameText::Resume;
		case EMenyvalg::Restart: return Side == EMenyside::Result ? GameText::PlayAgain : GameText::Restart;
		default: return GameText::MainMenu;
		}
	}

	TSharedRef<STextBlock> Text(const FString& Line, const FSlateFontInfo& Font, const FLinearColor& Tint)
	{
		return SNew(STextBlock).Text(T(Line)).Font(Font).ColorAndOpacity(Tint).ShadowOffset(FVector2D(0.0, 1.5)).ShadowColorAndOpacity(Ink(0.55f * Tint.A));
	}

	/** Tynn gyllen strek med en ruter. Midtstilt toner begge ender ut. */
	TSharedRef<SWidget> Rule(float Width, bool bCentered)
	{
		return SNew(SMenyTegning).Size(FVector2D(Width, 20.0)).Draw([bCentered](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const float Y = Size.Y * 0.5f;
			if (bCentered)
			{
				const float Half = Size.X * 0.5f;
				DrawGradient(Out, Layer, Geometry, FVector2f(0.f, Y - 0.75f), FVector2f(Half - 18.f, 1.5f), Gold(0.f), Gold(0.9f * Fade), true);
				DrawGradient(Out, Layer, Geometry, FVector2f(Half + 18.f, Y - 0.75f), FVector2f(Half - 18.f, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
				DrawDiamond(Out, Layer + 1, Geometry, FVector2f(Half, Y), 5.f, Gold(Fade));
				DrawDiamondLine(Out, Layer + 1, Geometry, FVector2f(Half, Y), 10.f, Gold(0.8f * Fade), 1.2f);
				return;
			}
			DrawDiamond(Out, Layer + 1, Geometry, FVector2f(6.f, Y), 5.f, Gold(Fade));
			DrawGradient(Out, Layer, Geometry, FVector2f(18.f, Y - 0.75f), FVector2f(Size.X - 18.f, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
		});
	}

	/** Moerkt sloer fra venstre, hoeyre, bunn og topp, saa teksten kan leses uten at bildet dekkes av en boks. */
	TSharedRef<SWidget> Veil(float Left, float Right, float Bottom, float Everywhere, float Top = 0.f)
	{
		return SNew(SMenyTegning).Draw([=](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			if (Everywhere > 0.f) { DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(Everywhere * Fade)); }
			if (Left > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X * 0.48f, Size.Y), Ink(Left * Fade), Ink(0.f), true); }
			if (Right > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.5f, 0.f), FVector2f(Size.X * 0.32f, Size.Y), Ink(0.f), Ink(Right * Fade), true); DrawBox(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.82f, 0.f), FVector2f(Size.X * 0.18f, Size.Y), Ink(Right * Fade)); }
			if (Top > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.38f), Ink(Top * Fade), Ink(0.f), false); }
			if (Bottom > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y * 0.62f), FVector2f(Size.X, Size.Y * 0.38f), Ink(0.f), Ink(Bottom * Fade), false); }
		});
	}

	FString Clock(float Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::FloorToInt32(Seconds));
		return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
	}
}

void SMenyRot::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	SetCanTick(true);
	SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return GetSide() == EMenyside::Playing ? EVisibility::HitTestInvisible : EVisibility::Visible; }));

	const TSharedRef<SOverlay> Stack = SNew(SOverlay);
	AddPage(Stack, EMenyside::Title, BuildTitle());
	AddPage(Stack, EMenyside::Main, BuildMain());
	AddPage(Stack, EMenyside::Characters, BuildCharacters());
	AddPage(Stack, EMenyside::Entering, BuildEntering());
	AddPage(Stack, EMenyside::Paused, BuildPaused());
	AddPage(Stack, EMenyside::Result, BuildResult());
	Stack->AddSlot()
	[
		SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float)
		{
			const float Dark = Owner.IsValid() ? Owner->GetCurtain() : 0.f;
			if (Dark > 0.f) { DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Geometry.GetLocalSize(), FLinearColor(0.f, 0.f, 0.f, Dark)); }
		})
	];
	ChildSlot
	[
		SNew(SDPIScaler).DPIScale(this, &SMenyRot::GetScale) [ Stack ]
	];
}

EMenyside SMenyRot::GetSide() const
{
	return Owner.IsValid() ? Owner->GetFlow().GetSide() : EMenyside::Playing;
}

bool SMenyRot::IsSelected(int32 Index) const
{
	return Owner.IsValid() && Owner->IsSelected(Index);
}

float SMenyRot::GetScale() const
{
	return FMath::Clamp(FMath::Min(LastSize.X / 1920.f, LastSize.Y / 1080.f), 0.3f, 4.f);
}

void SMenyRot::AddPage(const TSharedRef<SOverlay>& Stack, EMenyside Side, const TSharedRef<SWidget>& Content)
{
	Content->SetVisibility(EVisibility::Collapsed);
	FPage& Page = Pages.AddDefaulted_GetRef();
	Page.Side = Side;
	Page.Widget = Content;
	Stack->AddSlot() [ Content ];
}

void SMenyRot::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	LastSize = Geometry.GetLocalSize();
	if (!Owner.IsValid()) { return; }
	const EMenyside Side = GetSide();
	for (FPage& Page : Pages)
	{
		bool bShow = Page.Side == Side;
		// Resultatet venter til hun har falt.
		if (Side == EMenyside::Result && Owner->GetSideTime() < 0.9f) { bShow = false; }
		// «Survive» toner ut foer kameraet er framme.
		if (Side == EMenyside::Entering && Owner->GetSideTime() > 1.3f) { bShow = false; }
		Page.Shown = FMath::FInterpConstantTo(Page.Shown, bShow ? 1.f : 0.f, FMath::Min(DeltaSeconds, 0.05f), bShow ? 3.2f : 6.f);
		const float Soft = FMath::InterpEaseOut(0.f, 1.f, Page.Shown, 2.5f);
		Page.Widget->SetRenderOpacity(Soft);
		Page.Widget->SetVisibility(Page.Shown <= 0.f ? EVisibility::Collapsed : bShow ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible);
	}
	if (DetailsFigure != Owner->GetShownFigure())
	{
		DetailsFigure = Owner->GetShownFigure();
		Details->SetContent(BuildDetails(DetailsFigure));
		DetailsShown = 0.f;
	}
	DetailsShown = FMath::FInterpConstantTo(DetailsShown, 1.f, FMath::Min(DeltaSeconds, 0.05f), 3.5f);
	const float Soft = FMath::InterpEaseOut(0.f, 1.f, DetailsShown, 2.5f);
	Details->SetRenderOpacity(Soft);
	Details->SetRenderTransform(FSlateRenderTransform(FVector2f(40.f * (1.f - Soft), 0.f)));
}

// --- Inndata ---

FReply SMenyRot::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Owner.IsValid() || GetSide() == EMenyside::Playing) { return FReply::Unhandled(); }
	const FKey Key = Event.GetKey();
	// Alt+Enter og liknende er vinduets egne.
	if (Event.IsAltDown()) { return FReply::Unhandled(); }
	if (GetSide() == EMenyside::Title && Key != EKeys::Escape)
	{
		if (!Event.IsRepeat()) { Owner->Confirm(); }
		return FReply::Handled();
	}
	if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { Owner->Move(-1); return FReply::Handled(); }
	if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { Owner->Move(1); return FReply::Handled(); }
	if (Event.IsRepeat()) { return FReply::Handled(); }
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Owner->Confirm(); return FReply::Handled(); }
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { Owner->Back(); return FReply::Handled(); }
	return FReply::Unhandled();
}

FReply SMenyRot::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Owner.IsValid() && GetSide() == EMenyside::Title) { Owner->Confirm(); }
	// Et klikk utenfor knappene skal ikke ta tastaturet fra menyen.
	return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

// --- Skjermene ---

TSharedRef<SWidget> SMenyRot::BuildHint(const TCHAR* Key, const TCHAR* Meaning)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Key, Body(15.f, EWeight::SemiBold, 40), Gold()) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(9.f, 0.f, 34.f, 0.f) [ Text(Meaning, Body(15.f), Cream(0.85f)) ];
}

TSharedRef<SWidget> SMenyRot::BuildHints(bool bCanGoBack)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysUpDown, GameText::HintMove) ]
		+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeyEnter, GameText::Select) ];
	if (!bCanGoBack) { return Row; }
	Row->AddSlot().AutoWidth()
	[
		// Ser ut som de andre, men kan ogsaa klikkes.
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
		.Padding(0.f)
		.Cursor(EMouseCursor::Hand)
		.OnMouseButtonDown_Lambda([this](const FGeometry&, const FPointerEvent& Event)
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			if (Owner.IsValid()) { Owner->Back(); }
			// Etter pausen har runden tatt tastaturet, og da skal menyen ikke ta det tilbake.
			return GetSide() == EMenyside::Playing ? FReply::Handled() : FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
		})
		[ BuildHint(GameText::KeyEscape, GameText::Back) ]
	];
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildList(EMenyside Side, float Width)
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TConstArrayView<EMenyvalg> Choices = FMenyFlyt::GetChoices(Side);
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const EMenyvalg Choice = Choices[Index];
		List->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			SNew(SBox).WidthOverride(Width).HeightOverride(64.f)
			[
				SNew(SMenyKnapp)
				.Text(T(GetLabel(Choice, Side)))
				.Note_Lambda([this, Choice]
				{
					if (!FMenyFlyt::IsEnabled(Choice)) { return T(GameText::ComingSoon); }
					return Choice == EMenyvalg::Play ? T(MenyFigurer::All()[MenyFigurer::GetSelected(Owner.Get())].Name) : FText::GetEmpty();
				})
				.Usable(FMenyFlyt::IsEnabled(Choice))
				.Marked_Lambda([this, Index, Side] { return Owner.IsValid() && Owner->GetFlow().GetSide() == Side && Owner->GetFlow().GetMarked() == Index; })
				.OnMark_Lambda([this, Index] { if (Owner.IsValid()) { Owner->Mark(Index); } })
				.OnPress_Lambda([this, Choice] { if (Owner.IsValid()) { Owner->Choose(Choice); } })
			]
		];
	}
	return List;
}

TSharedRef<SWidget> SMenyRot::BuildTitle()
{
	const TSharedRef<STextBlock> Prompt = Text(GameText::PressAnyKey, Body(20.f, EWeight::Medium, 320), Cream());
	Prompt->SetRenderOpacity(1.f);
	Prompt->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this]
	{
		const float Time = Owner.IsValid() ? Owner->GetSideTime() : 0.f;
		return FSlateColor(Cream(0.78f + 0.22f * FMath::Cos(Time * 2.6f)));
	}));
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.85f, 0.f, 0.7f) ]
		// Tittelen staar over hodet hennes og tasten under foettene, saa ingenting dekker figuren.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::GameTitle, Heading(92.f, 160), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f) [ Rule(760.f, true) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 56.f) [ Prompt ];
}

TSharedRef<SWidget> SMenyRot::BuildMain()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.86f, 0.f, 0.35f, 0.f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(130.f, 0.f, 0.f, 40.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::GameTitle, Heading(54.f, 120), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 14.f, 0.f, 44.f) [ Rule(560.f, false) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(-12.f, 0.f, 0.f, 0.f) [ BuildList(EMenyside::Main, 520.f) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			BuildHints(true)
		];
}

TSharedRef<SWidget> SMenyRot::BuildCharacters()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		const FMenyFigur& Figure = Figures[Index];
		List->AddSlot().AutoHeight().Padding(0.f, 6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SMenyTegning).Size(FVector2D(76.0, 76.0)).Draw([&Figure](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					DrawElement(Out, Layer, Geometry, Geometry.GetLocalSize() * 0.5f, 35.f, Figure.Element, Figure.Tint.CopyWithNewOpacity((Figure.bPlayable ? 1.f : 0.75f) * Fade));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(480.f).HeightOverride(72.f)
				[
					SNew(SMenyKnapp)
					.Text(T(Figure.Name))
					.Note_Lambda([this, Index, &Figure] { return !Figure.bPlayable ? T(GameText::ComingSoon) : IsSelected(Index) ? T(GameText::Selected) : FText::GetEmpty(); })
					.Marked_Lambda([this, Index] { return Owner.IsValid() && Owner->GetShownFigure() == Index; })
					.OnPress_Lambda([this, Index] { if (Owner.IsValid()) { Owner->ShowFigure(Index); } })
				]
			]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.86f, 0.86f, 0.3f, 0.f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(100.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Characters, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 40.f) [ Rule(500.f, false) ]
			+ SVerticalBox::Slot().AutoHeight() [ List ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 180.f, 110.f, 0.f)
		[
			SAssignNew(Details, SBox).WidthOverride(560.f)
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(100.f, 0.f, 0.f, 48.f)
		[
			BuildHints(true)
		];
}

TSharedRef<SWidget> SMenyRot::BuildDetails(int32 Index)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	if (!Figures.IsValidIndex(Index)) { return SNullWidget::NullWidget; }
	const FMenyFigur& Figure = Figures[Index];
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Text(Figure.Name, Heading(58.f, 20), Cream()) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 8.f, 0.f, 0.f) [ Text(Figure.Tagline, Body(21.f), Cream(0.85f)) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 18.f) [ Rule(540.f, false) ];

	auto AddFact = [&Column](const TCHAR* Label, const FString& Value, const FLinearColor& Tint)
	{
		Column->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ SNew(SBox).WidthOverride(130.f) [ Text(Label, Body(17.f), Cream(0.65f)) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Value, Body(20.f, EWeight::SemiBold), Tint) ]
		];
	};
	AddFact(GameText::Element, Figure.Element, Figure.Tint);
	if (!Figure.Weapon.IsEmpty()) { Column->AddSlot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f) [ BuildWeapon(Figure) ]; }

	Column->AddSlot().AutoHeight().Padding(0.f, 26.f, 0.f, 4.f) [ Text(GameText::Abilities, Heading(27.f, 30), Gold()) ];
	for (const FMenyEvne& Ability : Figure.Abilities)
	{
		const float Strength = Ability.bReady ? 1.f : 0.62f;
		Column->AddSlot().AutoHeight().Padding(0.f, 10.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, 6.f, 14.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(20.0, 20.0)).Draw([Tint = Figure.Tint, bReady = Ability.bReady](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					const FVector2f Middle = Geometry.GetLocalSize() * 0.5f;
					if (bReady) { DrawDiamond(Out, Layer, Geometry, Middle, 6.f, Tint.CopyWithNewOpacity(Fade)); }
					DrawDiamondLine(Out, Layer + 1, Geometry, Middle, 9.f, Tint.CopyWithNewOpacity(Fade), 1.3f);
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom) [ Text(Ability.Name, Body(21.f, EWeight::SemiBold), Cream(FMath::Max(Strength, 0.8f))) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(12.f, 0.f, 0.f, 2.f) [ Text(Ability.bReady ? FString() : FString(GameText::InDevelopment), Body(14.f, EWeight::Medium), Gold(0.85f)) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
				[
					SNew(STextBlock).Text(T(Ability.Text)).Font(Body(17.f)).ColorAndOpacity(Cream(0.78f)).WrapTextAt(524.f)
				]
			]
		];
	}
	Column->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 34.f, 0.f, 8.f)
	[
		SNew(SBox).WidthOverride(320.f).HeightOverride(60.f)
		[
			SNew(SMenyKnapp)
			.Centered(true)
			.Size(20.f)
			.Text_Lambda([this, Index, bPlayable = Figure.bPlayable] { return T(!bPlayable ? GameText::ComingSoon : IsSelected(Index) ? GameText::Selected : GameText::Select); })
			.Usable_Lambda([this, Index, bPlayable = Figure.bPlayable] { return bPlayable && !IsSelected(Index); })
			.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->SelectShownFigure(); } })
		]
	];
	return Column;
}

TSharedRef<SWidget> SMenyRot::BuildWeapon(const FMenyFigur& Figure)
{
	return SNew(SBox).WidthOverride(540.f).HeightOverride(84.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([Tint = Figure.Tint](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				DrawGradient(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Tint.CopyWithNewOpacity(0.22f * Fade), Tint.CopyWithNewOpacity(0.04f * Fade), true);
				DrawBox(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(3.f, Size.Y), Tint.CopyWithNewOpacity(0.9f * Fade));
			})
		]
		+ SOverlay::Slot().VAlign(VAlign_Center).Padding(22.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Weapon, Body(15.f), Cream(0.65f)) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f) [ Text(Figure.Weapon, Body(22.f, EWeight::SemiBold), Cream()) ]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 3.f) [ Text(Figure.WeaponKind, Body(17.f), Cream(0.78f)) ]
		]
	];
}

TSharedRef<SWidget> SMenyRot::BuildEntering()
{
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 0.f, 0.f, 420.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::Survive, Heading(56.f, 100), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f) [ Rule(620.f, true) ]
		];
}

TSharedRef<SWidget> SMenyRot::BuildPaused()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.8f, 0.f, 0.f, 0.45f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(130.f, 0.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Paused, Heading(54.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 14.f, 0.f, 34.f) [ Rule(500.f, false) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(-12.f, 0.f, 0.f, 0.f) [ BuildList(EMenyside::Paused, 480.f) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f) [ BuildHints(true) ];
}

TSharedRef<SWidget> SMenyRot::BuildNumber(const TCHAR* Label, TFunction<FString(const AMenyActor&)> Value)
{
	return SNew(SBox).WidthOverride(290.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Font(Heading(50.f, 20)).ColorAndOpacity(Cream())
			.Text_Lambda([this, Value] { return Owner.IsValid() ? T(Value(*Owner)) : FText::GetEmpty(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f) [ Text(Label, Body(18.f), Gold()) ]
	];
}

TSharedRef<SWidget> SMenyRot::BuildResult()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.3f, 0.86f) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::Defeat, Heading(74.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 36.f) [ Rule(720.f, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth() [ BuildNumber(GameText::Time, [](const AMenyActor& Menu) { return Clock(Menu.GetRunTime()); }) ]
				+ SHorizontalBox::Slot().AutoWidth() [ BuildNumber(GameText::Level, [](const AMenyActor& Menu) { return FString::FromInt(Menu.GetLevel()); }) ]
				+ SHorizontalBox::Slot().AutoWidth() [ BuildNumber(GameText::Kills, [](const AMenyActor& Menu) { return FString::FromInt(Menu.GetKills()); }) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 50.f, 0.f, 0.f) [ BuildList(EMenyside::Result, 420.f) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(34.f, 0.f, 0.f, 48.f) [ BuildHints(false) ];
}
