#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeRoster.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "KortTegning.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "SMenyKnapp.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

/** Fusion-skjermen. Ligger over kortene naar Fusion er i tilbudet, til den er tatt eller spilleren velger «Not now». Da ligger den som et vanlig kort. */
class SFusjonSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFusjonSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner)
	{
		Owner = InOwner;
		SetCanTick(true);
		SetVisibility(TAttribute<EVisibility>::CreateSP(this, &SFusjonSide::GetShown));
		const TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).WidthOverride(380.f).HeightOverride(FuseHeight) [ SAssignNew(FuseButton, SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) { DrawFuse(Out, Layer, Geometry, Fade); }) ] ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(24.f, 0.f, 0.f, 0.f) [ BuildButton(GameText::FusionPreview, [this] { bPreview = !bPreview; }) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(24.f, 0.f, 0.f, 0.f) [ BuildButton(GameText::NotNow, [this] { Close(); }) ];
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot() [ SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) { DrawPage(Out, Layer, Geometry, Fade); }) ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 40.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ MenyDeler::Text(GameText::Fusion, Heading(66.f, 40), Cream()) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f) [ MenyDeler::Rule(480.f, true) ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, PanelTop, 0.f, 0.f)
			[
				SNew(SHorizontalBox).Visibility_Lambda([this] { return bPreview ? EVisibility::Hidden : EVisibility::HitTestInvisible; })
				+ SHorizontalBox::Slot().AutoWidth() [ BuildPanel(0) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(PanelGap, 0.f, 0.f, 0.f) [ BuildPanel(1) ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 116.f) [ Buttons ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(34.f, 0.f, 0.f, 48.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeySides, GameText::ChooseFusion) ]
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEnter, GameText::HoldToFuse) ]
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyPreview, GameText::FusionPreview) ]
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEscape, GameText::NotNow) ]
			]
		];
	}

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override
	{
		SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
		Clock += DeltaSeconds;
		const bool bHeld = bHolding && FSlateApplication::Get().IsActive();
		Held = bHeld ? Held + DeltaSeconds : FMath::Max(0.f, Held - 3.f * DeltaSeconds);
		if (Held < HoldSeconds) { return; }
		Held = 0.f;
		bHolding = false;
		const int32 Index = FindCard();
		if (Index != INDEX_NONE) { Owner->PickCard(Index); }
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		if (!IsOpen()) { return FReply::Unhandled(); }
		const FKey Key = Event.GetKey();
		if (!Event.IsRepeat())
		{
			if (IsFuseKey(Key)) { bHolding = true; }
			else if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Mark(0); }
			else if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Mark(1); }
			else if (Key == EKeys::E || Key == EKeys::Gamepad_FaceButton_Top) { bPreview = !bPreview; }
			else if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { Close(); }
		}
		// Kortene ligger under, og skal ikke faa noen taster.
		return FReply::Handled();
	}

	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		if (!IsOpen() || !IsFuseKey(Event.GetKey())) { return FReply::Unhandled(); }
		bHolding = false;
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		for (int32 Index = 0; Index < NumPanels && !bPreview; ++Index)
		{
			if (Event.GetEffectingButton() == EKeys::LeftMouseButton && Panels[Index]->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) { Mark(Index); }
		}
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !FuseButton->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) { return FReply::Handled(); }
		bHolding = true;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		bHolding = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override { return FReply::Handled(); }

private:
	static constexpr float HoldSeconds = 0.8f;
	static constexpr float FuseHeight = 66.f;
	static constexpr int32 NumPanels = 2;
	static constexpr float PanelTop = 500.f;
	static constexpr float PanelGap = 100.f;
	static constexpr float PanelWidth = 780.f;
	static constexpr float PanelHeight = 290.f;

	static bool IsFuseKey(const FKey& Key) { return Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom; }

	int32 FindCard() const { return Owner.IsValid() ? Owner->GetOffer().IndexOfByPredicate([](const FMenyKort& Card) { return Card.bFusion; }) : INDEX_NONE; }
	bool IsOpen() const { return FindCard() != INDEX_NONE && !Owner->IsFusionHidden() && !Owner->GetMaxed().IsOn(); }
	EVisibility GetShown() const { return IsOpen() ? EVisibility::Visible : EVisibility::Collapsed; }

	UHordeUpgrades* GetUpgrades() const
	{
		const AHordeGameMode* GameMode = Owner.IsValid() ? AHordeGameMode::Get(Owner.Get()) : nullptr;
		return GameMode ? GameMode->GetUpgrades() : nullptr;
	}

	/** Null naar plassen er tom. */
	const FFusionRecipe* GetChoice(int32 Index) const
	{
		const UHordeUpgrades* Upgrades = GetUpgrades();
		return Upgrades && Upgrades->GetFusionChoices().IsValidIndex(Index) ? Upgrades->GetFusionChoices()[Index] : nullptr;
	}

	/** Bytter mellom de to. Et paabegynt hold gjelder den som sto der. */
	void Mark(int32 Index)
	{
		if (!GetChoice(Index) || GetChoice(Index) == GetPath().Recipe) { return; }
		GetUpgrades()->ChooseFusion(Index);
		bHolding = false;
		Held = 0.f;
	}

	void Close()
	{
		Owner->HideFusion();
		// Kortet under skal vise den som er markert.
		if (GetUpgrades()) { GetUpgrades()->RefreshOffer(); }
		bHolding = false;
		bPreview = false;
		Held = 0.f;
	}

	FFusionPath GetPath() const
	{
		const UHordeUpgrades* Upgrades = GetUpgrades();
		return Upgrades ? Upgrades->GetFusionPath() : FFusionPath();
	}

	TSharedRef<SWidget> BuildPanel(int32 Index)
	{
		return SNew(SBox).WidthOverride(PanelWidth).HeightOverride(PanelHeight)
		[
			SNew(SOverlay)
			+ SOverlay::Slot() [ SAssignNew(Panels[Index], SMenyTegning).Draw([this, Index](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) { DrawPanel(Index, Out, Layer, Geometry, Fade); }) ]
			+ SOverlay::Slot().Padding(300.f, 134.f, 40.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this, Index] { const FFusionRecipe* Choice = GetChoice(Index); return MenyDeler::T(Choice ? Choice->Text : TEXT("")); })
				.Font(Body(26.f)).ColorAndOpacity(Cream(0.92f)).WrapTextAt(430.f)
			]
		];
	}

	void DrawPanel(int32 Index, FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) const
	{
		const FFusionRecipe* Choice = GetChoice(Index);
		if (!Choice) { return; }
		const bool bMarked = Choice == GetPath().Recipe;
		const float Done = bMarked ? FMath::Clamp(Held / HoldSeconds, 0.f, 1.f) : 0.f;
		// Den ene i fargen til elementet, den andre i gull.
		const FLinearColor Tint = Index == 0 ? KortTegning::GetFusionTint(Choice->Fusion) : Gold();
		const float Strength = bMarked ? 1.f : 0.45f;
		const FVector2f Size = Geometry.GetLocalSize();
		const float Edge = bMarked ? 3.f : 1.5f;
		if (bMarked)
		{
			for (const float Wide : { 18.f, 9.f }) { DrawBox(Out, Layer, Geometry, FVector2f(-Wide, -Wide), Size + FVector2f(2.f * Wide, 2.f * Wide), Tint.CopyWithNewOpacity((0.12f + 0.2f * Done) * Fade)); }
		}
		DrawBox(Out, Layer + 1, Geometry, FVector2f::ZeroVector, Size, Tint.CopyWithNewOpacity(Strength * Fade));
		DrawBox(Out, Layer + 2, Geometry, FVector2f(Edge, Edge), Size - FVector2f(2.f * Edge, 2.f * Edge), Ink(Fade));
		DrawGradient(Out, Layer + 3, Geometry, FVector2f(Edge, Edge), FVector2f(Size.X - 2.f * Edge, Size.Y * 0.6f), Tint.CopyWithNewOpacity((0.1f + 0.14f * Strength + 0.3f * Done) * Fade), Tint.CopyWithNewOpacity(0.f), false);
		const FVector2f Icon(156.f, Size.Y * 0.5f);
		DrawDiamond(Out, Layer + 4, Geometry, Icon, 108.f, Tint.CopyWithNewOpacity((0.18f + 0.25f * Strength) * Fade));
		DrawDiamondLine(Out, Layer + 4, Geometry, Icon, 108.f, Tint.CopyWithNewOpacity(Strength * Fade), 2.f);
		const RundeTegning::FPen Pen{ Out, Layer + 5, Geometry, Size.X, Size.Y, Fade };
		KortTegning::DrawFusion(Pen, Choice->Fusion, Icon, 46.f, Tint.CopyWithNewOpacity((0.4f + 0.6f * Strength) * Fade), 4.f);
		RundeTegning::Put(Pen, Choice->Name, Heading(54.f, 20), 300.f, 92.f, RundeTegning::EAlign::Left, Tint.CopyWithNewOpacity(0.5f + 0.5f * Strength));
	}

	TSharedRef<SWidget> BuildButton(const TCHAR* Label, TFunction<void()> OnPress)
	{
		return SNew(SBox).WidthOverride(220.f).HeightOverride(FuseHeight)
		[
			SNew(SMenyKnapp).Centered(true).Size(20.f).Text(MenyDeler::T(Label)).OnPress_Lambda([OnPress] { OnPress(); })
		];
	}

	void DrawFuse(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) const
	{
		const FVector2f Size = Geometry.GetLocalSize();
		const RundeTegning::FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
		DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Gold(Fade));
		DrawBox(Out, Layer + 1, Geometry, FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(Fade));
		DrawGradient(Out, Layer + 2, Geometry, FVector2f::ZeroVector, Size, Gold(0.5f * Fade), Gold(0.1f * Fade), true);
		// Fylles mens den holdes.
		DrawBox(Out, Layer + 2, Geometry, FVector2f::ZeroVector, FVector2f(Size.X * FMath::Clamp(Held / HoldSeconds, 0.f, 1.f), Size.Y), Gold(0.75f * Fade));
		RundeTegning::Put(Pen, GameText::Fuse, Heading(29.f, 30), Size.X * 0.5f - 24.f, Size.Y * 0.5f, RundeTegning::EAlign::Center, Cream());
		RundeTegning::Put(Pen, GameText::HoldKey, Body(17.f, EWeight::Medium), Size.X * 0.5f + 34.f, Size.Y * 0.5f + 2.f, RundeTegning::EAlign::Left, Cream(0.8f));
	}

	void DrawPage(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) const
	{
		const FFusionPath Path = GetPath();
		if (!Path.Recipe) { return; }
		const FMenyKort Card = UHordeUpgrades::MakeCard(Path.Recipe->Needs, EHordeElement::Fire, Path.Level);
		const FVector2f Size = Geometry.GetLocalSize();
		const FVector2f Center(Size.X * 0.5f, 432.f);
		const RundeTegning::FPen Pen{ Out, Layer + 3, Geometry, Size.X, Size.Y, Fade };
		using RundeTegning::EAlign;
		using RundeTegning::Put;
		const float Done = FMath::Clamp(Held / HoldSeconds, 0.f, 1.f);

		DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(0.94f * Fade));
		DrawRays(Out, Layer + 1, Geometry, Center, 900.f + 200.f * Done, Clock * 0.05f, Gold((0.16f + 0.3f * Done) * Fade));

		if (bPreview)
		{
			for (const bool bFused : { false, true })
			{
				const FVector2f Middle(Center.X + (bFused ? 330.f : -330.f), Center.Y);
				DrawDiamondLine(Out, Layer + 3, Geometry, Middle, 258.f, Gold((bFused ? 0.8f : 0.35f) * Fade), 1.5f);
				KortTegning::DrawPreview(Pen, Path.Recipe->Fusion, bFused, Middle, 180.f, Clock);
				Put(Pen, bFused ? Path.Recipe->Name : GameText::PreviewNow, Heading(34.f, 20), Middle.X, Center.Y + 292.f, EAlign::Center, bFused ? Gold() : Cream(0.8f));
			}
			return;
		}

		// Kortet paa topp oeverst, og en strek ned til hver av de to.
		const FVector2f Top(Center.X, 264.f);
		const float Radius = 104.f;
		DrawDiamond(Out, Layer + 2, Geometry, Top, Radius, Ink(Fade));
		DrawDiamondLine(Out, Layer + 3, Geometry, Top, Radius, Gold(Fade), 2.f);
		// Bare tegnet: ruteren rundt er alt der.
		DrawUpgrade(Out, Layer + 3, Geometry, Top, 88.f, Card.Icon, Gold(Fade));
		Put(Pen, GameText::PowerupAtLevel(Card.Name, FMath::Min(Path.Level, UpgradeRules::MaxLevel)), Body(27.f, EWeight::SemiBold), Center.X, 396.f, EAlign::Center, Gold());
		for (int32 Index = 0; Index < NumPanels; ++Index)
		{
			const FFusionRecipe* Choice = GetChoice(Index);
			if (!Choice) { continue; }
			const float Side = Index == 0 ? -1.f : 1.f;
			const bool bMarked = Choice == Path.Recipe;
			RundeTegning::Stroke(Pen, { FVector2f(Center.X + 150.f * Side, 412.f), FVector2f(Center.X + 0.5f * (PanelGap + PanelWidth) * Side, PanelTop - 14.f) }, Gold((bMarked ? 1.f : 0.4f) * Fade), bMarked ? 4.f + 3.f * Done : 2.f);
		}
		Put(Pen, GameText::ChooseOne, Body(21.f, EWeight::Medium), Center.X, PanelTop + PanelHeight + 40.f, EAlign::Center, Cream(0.8f));
	}

	TWeakObjectPtr<AMenyActor> Owner;
	TSharedPtr<SMenyTegning> FuseButton;
	TSharedPtr<SMenyTegning> Panels[NumPanels];
	float Clock = 0.f;
	float Held = 0.f;
	bool bHolding = false;
	bool bPreview = false;
};

namespace
{
	const TMeldt<FMenyTillegg> FusionScreen(FMenyTillegg{ .Id = TEXT("fusion-screen"), .Side = EMenyside::Upgrade, .Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SFusjonSide, &Menu); } });
}
